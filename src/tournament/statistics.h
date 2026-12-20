#pragma once

#include <cstdint>
#include <optional>
#include <span>

namespace zelyrachess::tournament {

struct MatchCounts {
    std::uint32_t wins = 0;
    std::uint32_t draws = 0;
    std::uint32_t losses = 0;
};

struct SprtSettings {
    double elo0 = 0;
    double elo1 = 10;
    double drawRate = 0.35;
    double alpha = 0.05;
    double beta = 0.05;
};

enum class SprtDecision { Continue, AcceptNull, AcceptAlternative };
enum class MatchOutcome { Win, Draw, Loss };

struct SprtResult {
    double logLikelihoodRatio;
    double lowerBoundary;
    double upperBoundary;
    SprtDecision decision;
    std::size_t gamesUsed = 0;
};

struct MatchStatistics {
    std::optional<double> score;
    std::optional<double> elo;
    std::optional<double> eloLower95;
    std::optional<double> eloUpper95;
    std::optional<double> superiorityProbability;
};

[[nodiscard]] MatchStatistics estimateMatch(MatchCounts counts);
[[nodiscard]] std::optional<SprtResult> evaluateSprt(MatchCounts counts, const SprtSettings& settings);
// Evaluate the actual result order and retain the first boundary crossing.
[[nodiscard]] std::optional<SprtResult> sequentialSprt(std::span<const MatchOutcome> outcomes,
                                                        const SprtSettings& settings);

} // namespace zelyrachess::tournament
