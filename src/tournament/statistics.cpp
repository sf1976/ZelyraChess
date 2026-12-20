#include "tournament/statistics.h"

#include <algorithm>
#include <cmath>

namespace zelyrachess::tournament {
namespace {
double expectedScore(double elo) {
    return 1.0 / (1.0 + std::pow(10.0, -elo / 400.0));
}

std::optional<double> toElo(double score) {
    if (score <= 0.0 || score >= 1.0) return std::nullopt;
    return 400.0 * std::log10(score / (1.0 - score));
}
} // namespace

MatchStatistics estimateMatch(MatchCounts counts) {
    const double n = static_cast<double>(counts.wins) + counts.draws + counts.losses;
    if (n == 0) return {};

    const double score = (counts.wins + counts.draws / 2.0) / n;
    constexpr double z = 1.959963984540054;
    const double z2 = z * z;
    const double center = (score + z2 / (2 * n)) / (1 + z2 / n);
    const double half = z * std::sqrt(score * (1 - score) / n + z2 / (4 * n * n)) / (1 + z2 / n);

    // Normal approximation to the one-sided probability on the decisive games.
    const double decisive = static_cast<double>(counts.wins) + counts.losses;
    std::optional<double> los;
    if (decisive > 0) {
        const double difference = static_cast<double>(counts.wins) - counts.losses;
        los = 0.5 * (1 + std::erf(difference / std::sqrt(2 * decisive)));
    }
    const auto lo = counts.wins == 0 && counts.draws == 0 ? std::nullopt : toElo(std::max(0.0, center - half));
    const auto hi = counts.losses == 0 && counts.draws == 0 ? std::nullopt : toElo(std::min(1.0, center + half));
    return {score, toElo(score), lo, hi, los};
}

std::optional<SprtResult> evaluateSprt(MatchCounts counts, const SprtSettings& settings) {
    const auto [elo0, elo1, drawRate, alpha, beta] = settings;
    if (!std::isfinite(elo0) || !std::isfinite(elo1) || !(elo0 < elo1)
        || !(drawRate >= 0 && drawRate < 1)
        || !(alpha > 0 && alpha < 0.5 && beta > 0 && beta < 0.5)
        || (drawRate == 0 && counts.draws > 0)) return std::nullopt;

    const double score0 = expectedScore(elo0);
    const double score1 = expectedScore(elo1);
    const double win0 = score0 - drawRate / 2;
    const double win1 = score1 - drawRate / 2;
    const double loss0 = 1 - score0 - drawRate / 2;
    const double loss1 = 1 - score1 - drawRate / 2;
    if (!(win0 > 0 && win1 > 0 && loss0 > 0 && loss1 > 0)) return std::nullopt;

    const double llr = counts.wins * (std::log(win1) - std::log(win0))
        + counts.losses * (std::log(loss1) - std::log(loss0));
    const double lower = std::log(beta / (1 - alpha));
    const double upper = std::log((1 - beta) / alpha);
    auto decision = SprtDecision::Continue;
    if (llr <= lower) decision = SprtDecision::AcceptNull;
    if (llr >= upper) decision = SprtDecision::AcceptAlternative;
    return SprtResult{llr, lower, upper, decision,
                      static_cast<std::size_t>(counts.wins) + counts.draws + counts.losses};
}

std::optional<SprtResult> sequentialSprt(std::span<const MatchOutcome> outcomes,
                                        const SprtSettings& settings) {
    MatchCounts prefix;
    auto score = evaluateSprt(prefix, settings);
    if (!score) return {};
    for (const auto outcome : outcomes) {
        switch (outcome) {
        case MatchOutcome::Win: ++prefix.wins; break;
        case MatchOutcome::Draw: ++prefix.draws; break;
        case MatchOutcome::Loss: ++prefix.losses; break;
        }
        score = evaluateSprt(prefix, settings);
        if (!score || score->decision != SprtDecision::Continue) return score;
    }
    return score;
}

} // namespace zelyrachess::tournament
