#include "tournament/tournament_plan.h"

#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>
#include <tuple>
#include <utility>

namespace zelyrachess::tournament {
namespace {
constexpr unsigned swissSearchBudget = 100'000;
using ParticipantIndex = std::map<ParticipantId, std::size_t>;

ParticipantIndex participantIndex(const Settings& settings) {
    ParticipantIndex index;
    for (std::size_t i = 0; i < settings.participants.size(); ++i)
        index.emplace(settings.participants[i], i);
    return index;
}

bool complete(const Round& round) {
    return std::ranges::all_of(round.games, [](const auto& game) { return game.result.has_value(); });
}

std::pair<unsigned, unsigned> halfPoints(Result result) {
    switch (result) {
    case Result::WhiteWin: return {2, 0};
    case Result::BlackWin: return {0, 2};
    case Result::Draw: return {1, 1};
    }
    return {0, 0};
}

bool validFormat(Format format) {
    switch (format) {
    case Format::RoundRobin:
    case Format::Gauntlet:
    case Format::Knockout:
    case Format::Swiss:
        return true;
    }
    return false;
}

struct SwissPlayer {
    ParticipantId participant;
    int score = 0;
    int colorBalance = 0;
    int colorStreak = 0;
    bool hadBye = false;
    std::bitset<TournamentPlan::maxSwissParticipants> opponents;
};

void addColor(SwissPlayer& player, int color) {
    player.colorBalance += color;
    player.colorStreak = player.colorStreak * color > 0 ? player.colorStreak + color : color;
}

int colorCost(const SwissPlayer& player, int color) {
    const int streakPenalty = player.colorStreak * color >= 2 ? 8 : 0;
    return std::abs(player.colorBalance + color) + streakPenalty;
}

int orientationCost(const SwissPlayer& white, const SwissPlayer& black) {
    return colorCost(white, 1) + colorCost(black, -1);
}

struct SwissHistory {
    std::vector<SwissPlayer> players;
    std::vector<std::size_t> ranking;
};

SwissHistory swissHistory(const Settings& settings, std::span<const Round> rounds) {
    SwissHistory history;
    const auto index = participantIndex(settings);
    for (const auto participant : settings.participants) {
        history.ranking.push_back(history.players.size());
        history.players.push_back(SwissPlayer{.participant = participant, .opponents = {}});
    }
    for (const auto& round : rounds) {
        for (const auto id : round.byes) {
            auto& player = history.players[index.at(id)];
            player.hadBye = true;
            player.score += 2;
        }
        for (const auto& game : round.games) {
            const auto wi = index.at(game.white);
            const auto bi = index.at(game.black);
            auto& white = history.players[wi];
            auto& black = history.players[bi];
            const auto [whitePoints, blackPoints] = halfPoints(game.result.value());
            white.score += static_cast<int>(whitePoints);
            black.score += static_cast<int>(blackPoints);
            white.opponents.set(bi);
            black.opponents.set(wi);
            addColor(white, 1);
            addColor(black, -1);
        }
    }
    std::ranges::stable_sort(history.ranking, std::greater{}, [&](const auto i) {
        return history.players[i].score;
    });
    return history;
}

using SwissPair = std::pair<std::size_t, std::size_t>;
using PairedPlayers = std::bitset<TournamentPlan::maxSwissParticipants>;

class SwissSearch {
public:
    explicit SwissSearch(const SwissHistory& history) : history_(history) {
        for (std::size_t rank = 0; rank < history.ranking.size(); ++rank)
            rankOf_[history.ranking[rank]] = static_cast<int>(rank);
    }

    bool pair(PairedPlayers used, std::vector<SwissPair>& pairs) {
        if (used.count() == history_.players.size()) return true;
        if (remaining_ == 0) return false;
        --remaining_;
        const auto first = *std::ranges::find_if(history_.ranking, [&](const auto i) { return !used[i]; });
        used.set(first);
        auto available = opponents(first, used);
        for (const auto second : available) {
            used.set(second);
            pairs.emplace_back(first, second);
            if (pair(used, pairs)) return true;
            pairs.pop_back();
            used.reset(second);
            if (remaining_ == 0) break;
        }
        return false;
    }

    [[nodiscard]] bool exhausted() const { return remaining_ == 0; }

private:
    std::vector<std::size_t> opponents(std::size_t first, const PairedPlayers& used) const {
        const auto& player = history_.players[first];
        std::vector<std::size_t> candidates;
        for (const auto i : history_.ranking) {
            if (!used[i] && !player.opponents[i]) candidates.push_back(i);
        }
        std::ranges::sort(candidates, {}, [&](const auto i) {
            const auto& candidate = history_.players[i];
            const auto colors = std::min(orientationCost(player, candidate),
                                         orientationCost(candidate, player));
            return std::tuple{std::abs(player.score - candidate.score), colors, rankOf_[i]};
        });
        return candidates;
    }

    const SwissHistory& history_;
    std::array<int, TournamentPlan::maxSwissParticipants> rankOf_{};
    unsigned remaining_ = swissSearchBudget;
};
} // namespace

TournamentPlan::TournamentPlan(Settings settings) : settings_(std::move(settings)) {}

std::expected<TournamentPlan, PlanError> TournamentPlan::create(Settings settings) {
    const auto count = settings.participants.size();
    if (count < 2 || count > maxParticipants)
        return std::unexpected(PlanError::InvalidParticipants);
    const std::set ids(settings.participants.begin(), settings.participants.end());
    if (ids.size() != count || ids.contains(ParticipantId{}))
        return std::unexpected(PlanError::InvalidParticipants);
    if (!validFormat(settings.format))
        return std::unexpected(PlanError::InvalidOptions);

    const bool gauntlet = settings.format == Format::Gauntlet;
    const bool swiss = settings.format == Format::Swiss;
    if (gauntlet != settings.gauntletAnchor.has_value()
        || (gauntlet && !ids.contains(*settings.gauntletAnchor))
        || (settings.returnGames && !gauntlet && settings.format != Format::RoundRobin)
        || settings.cycles == 0 || settings.cycles > 4
        || (settings.cycles != 1 && !gauntlet && settings.format != Format::RoundRobin)
        || (!swiss && settings.swissRounds != 0))
        return std::unexpected(PlanError::InvalidOptions);
    if (swiss && (count > maxSwissParticipants || settings.swissRounds == 0
                  || settings.swissRounds > count - (count % 2 == 0 ? 1 : 0)))
        return std::unexpected(PlanError::InvalidOptions);

    TournamentPlan plan(std::move(settings));
    switch (plan.settings_.format) {
    case Format::RoundRobin: plan.planRoundRobin(); break;
    case Format::Gauntlet: plan.planGauntlet(); break;
    case Format::Knockout: plan.seedKnockout(); break;
    case Format::Swiss:
        if (const auto result = plan.addSwissRound(); !result) return std::unexpected(result.error());
        break;
    }
    if (plan.settings_.returnGames || plan.settings_.cycles > 1) plan.repeatFixedSchedule();
    return plan;
}

void TournamentPlan::addGame(Round& round, ParticipantId white, ParticipantId black,
                             std::optional<GameId> replayOf) {
    round.games.push_back({GameId{nextGameId_}, white, black, std::nullopt, replayOf});
    ++nextGameId_;
}

void TournamentPlan::planRoundRobin() {
    std::vector<std::optional<ParticipantId>> ring(settings_.participants.begin(),
                                                    settings_.participants.end());
    if (ring.size() % 2 != 0) ring.emplace_back(std::nullopt);
    for (std::size_t number = 0; number + 1 < ring.size(); ++number) {
        auto& round = rounds_.emplace_back();
        for (std::size_t board = 0; board < ring.size() / 2; ++board) {
            auto white = ring[board];
            auto black = ring[ring.size() - 1 - board];
            if (board == 0 && number % 2 != 0) std::swap(white, black);
            if (white && black) addGame(round, *white, *black);
            else round.byes.push_back(white ? *white : *black);
        }
        std::rotate(ring.begin() + 1, ring.end() - 1, ring.end());
    }
}

void TournamentPlan::planGauntlet() {
    const auto anchor = *settings_.gauntletAnchor;
    for (const auto opponent : settings_.participants) {
        if (opponent == anchor) continue;
        const bool anchorWhite = rounds_.size() % 2 == 0;
        auto& round = rounds_.emplace_back();
        addGame(round, anchorWhite ? anchor : opponent, anchorWhite ? opponent : anchor);
    }
}

void TournamentPlan::repeatFixedSchedule() {
    const auto firstLegRounds = rounds_.size();
    const auto legs = settings_.cycles * (settings_.returnGames ? 2 : 1);
    rounds_.reserve(firstLegRounds * legs);
    for (unsigned leg = 1; leg < legs; ++leg) {
        for (std::size_t i = 0; i < firstLegRounds; ++i) {
            const auto& first = rounds_[i];
            auto& repeat = rounds_.emplace_back(Round{.games = {}, .byes = first.byes});
            for (const auto& game : first.games) {
                if (leg % 2 == 0) addGame(repeat, game.white, game.black);
                else addGame(repeat, game.black, game.white);
            }
        }
    }
}

void TournamentPlan::seedKnockout() {
    const auto size = std::bit_ceil(settings_.participants.size());
    std::vector<std::size_t> seeds{1, 2};
    while (seeds.size() < size) {
        const auto sum = seeds.size() * 2 + 1;
        std::vector<std::size_t> expanded;
        for (const auto seed : seeds) {
            expanded.push_back(seed);
            expanded.push_back(sum - seed);
        }
        seeds = std::move(expanded);
    }
    for (const auto seed : seeds) {
        if (seed <= settings_.participants.size()) knockoutSlots_.emplace_back(settings_.participants[seed - 1]);
        else knockoutSlots_.emplace_back(std::nullopt);
    }
    addKnockoutRound();
}

void TournamentPlan::addKnockoutRound() {
    const auto number = rounds_.size();
    auto& round = rounds_.emplace_back();
    for (std::size_t slot = 0; slot < knockoutSlots_.size(); slot += 2) {
        const auto first = knockoutSlots_[slot];
        const auto second = knockoutSlots_[slot + 1];
        if (!first || !second) {
            round.byes.push_back(first ? *first : *second);
            continue;
        }
        const bool firstWhite = (number + slot / 2) % 2 == 0;
        addGame(round, firstWhite ? *first : *second, firstWhite ? *second : *first);
    }
}

std::vector<std::optional<ParticipantId>> TournamentPlan::knockoutAdvancers() const {
    std::vector<std::optional<ParticipantId>> winners;
    const auto& round = rounds_.back();
    for (std::size_t slot = 0; slot < knockoutSlots_.size(); slot += 2) {
        const auto first = knockoutSlots_[slot];
        const auto second = knockoutSlots_[slot + 1];
        if (!first || !second) {
            winners.push_back(first ? first : second);
            continue;
        }
        const auto decided = std::ranges::find_if(round.games, [&](const auto& game) {
            const bool sameMatch = (game.white == first && game.black == second)
                || (game.white == second && game.black == first);
            return sameMatch && game.result && game.result != Result::Draw;
        });
        if (decided == round.games.end()) winners.emplace_back(std::nullopt);
        else winners.emplace_back(decided->result == Result::WhiteWin ? decided->white : decided->black);
    }
    return winners;
}

std::expected<void, PlanError> TournamentPlan::addSwissRound() {
    const auto history = swissHistory(settings_, rounds_);
    SwissSearch search(history);
    std::vector<SwissPair> pairs;
    std::optional<std::size_t> bye;
    if (history.players.size() % 2 == 0) {
        if (!search.pair({}, pairs))
            return std::unexpected(search.exhausted() ? PlanError::SwissSearchLimit : PlanError::NoSwissPairing);
    } else {
        for (auto ranked = history.ranking.rbegin(); ranked != history.ranking.rend(); ++ranked) {
            const auto i = *ranked;
            if (history.players[i].hadBye) continue;
            PairedPlayers used;
            used.set(i);
            if (search.pair(used, pairs)) {
                bye = i;
                break;
            }
            if (search.exhausted()) return std::unexpected(PlanError::SwissSearchLimit);
        }
        if (!bye) return std::unexpected(PlanError::NoSwissPairing);
    }

    const auto number = rounds_.size();
    auto& round = rounds_.emplace_back();
    if (bye) round.byes.push_back(history.players[*bye].participant);
    for (std::size_t index = 0; index < pairs.size(); ++index) {
        const auto [i, j] = pairs[index];
        const auto& first = history.players[i];
        const auto& second = history.players[j];
        const int asWhite = orientationCost(first, second);
        const int asBlack = orientationCost(second, first);
        const bool firstWhite = asWhite < asBlack || (asWhite == asBlack && (number + index) % 2 == 0);
        addGame(round, firstWhite ? first.participant : second.participant,
                firstWhite ? second.participant : first.participant);
    }
    return {};
}

std::expected<void, PlanError> TournamentPlan::advanceRound() {
    if (settings_.format == Format::RoundRobin || settings_.format == Format::Gauntlet
        || finished())
        return std::unexpected(PlanError::NoMoreRounds);
    if (!complete(rounds_.back())) return std::unexpected(PlanError::RoundIncomplete);

    if (settings_.format == Format::Swiss) return addSwissRound();
    knockoutSlots_ = knockoutAdvancers();
    addKnockoutRound();
    return {};
}

std::expected<void, PlanError> TournamentPlan::recordResult(GameId id, Result result) {
    if (result != Result::WhiteWin && result != Result::BlackWin && result != Result::Draw)
        return std::unexpected(PlanError::InvalidResult);

    for (auto& round : rounds_) {
        for (std::size_t index = 0; index < round.games.size(); ++index) {
            const auto& game = round.games[index];
            if (game.id != id) continue;
            if (game.result) return std::unexpected(PlanError::ResultAlreadyRecorded);
            if (settings_.format == Format::Knockout && result == Result::Draw)
                addGame(round, game.black, game.white, game.id);
            round.games[index].result = result;
            return {};
        }
    }
    return std::unexpected(PlanError::UnknownGame);
}

std::vector<Standing> TournamentPlan::standings() const {
    std::vector<Standing> rows;
    const auto index = participantIndex(settings_);
    for (const auto participant : settings_.participants) rows.push_back({participant});
    for (const auto& round : rounds_) {
        for (const auto& game : round.games) {
            if (!game.result) continue;
            const auto [whitePoints, blackPoints] = halfPoints(*game.result);
            auto& white = rows[index.at(game.white)];
            auto& black = rows[index.at(game.black)];
            ++white.gamesPlayed;
            ++black.gamesPlayed;
            white.halfPoints += whitePoints;
            black.halfPoints += blackPoints;
        }
        for (const auto id : round.byes) {
            auto& row = rows[index.at(id)];
            ++row.byes;
            if (settings_.format == Format::Swiss) row.halfPoints += 2;
        }
    }
    std::ranges::stable_sort(rows, std::greater{}, &Standing::halfPoints);
    return rows;
}

std::optional<ParticipantId> TournamentPlan::knockoutWinner() const {
    if (settings_.format != Format::Knockout || knockoutSlots_.size() != 2 || !complete(rounds_.back()))
        return std::nullopt;
    return knockoutAdvancers().front();
}

bool TournamentPlan::finished() const {
    switch (settings_.format) {
    case Format::RoundRobin:
    case Format::Gauntlet:
        return std::ranges::all_of(rounds_, complete);
    case Format::Knockout:
        return knockoutWinner().has_value();
    case Format::Swiss:
        return rounds_.size() == settings_.swissRounds && complete(rounds_.back());
    }
    return false;
}

} // namespace zelyrachess::tournament
