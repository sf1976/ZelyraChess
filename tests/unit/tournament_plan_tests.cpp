#include "tournament/tournament_plan.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <source_location>
#include <string_view>

using namespace zelyrachess::tournament;

namespace {
void require(bool condition, std::string_view message,
             std::source_location location = std::source_location::current()) {
    if (condition) return;
    std::cerr << location.line() << ": " << message << '\n';
    std::exit(1);
}

template <typename T>
bool hasError(const std::expected<T, PlanError>& result, PlanError error) {
    return !result && result.error() == error;
}

Settings settingsFor(Format format, unsigned count) {
    Settings settings;
    settings.format = format;
    for (unsigned id = 1; id <= count; ++id) settings.participants.push_back(ParticipantId{id});
    return settings;
}

using Encounter = std::pair<ParticipantId, ParticipantId>;

Encounter encounter(const ScheduledGame& game) {
    return std::minmax(game.white, game.black);
}

void verifyRound(const Round& round, std::size_t participants) {
    std::set<ParticipantId> present;
    for (const auto& game : round.games) {
        require(present.insert(game.white).second, "white plays only once");
        require(present.insert(game.black).second, "black plays only once and has an opponent");
    }
    for (const auto bye : round.byes)
        require(present.insert(bye).second, "a bye is not also a game");
    require(present.size() == participants, "all participants are accounted for");
}

void finishRound(TournamentPlan& plan, Result result) {
    std::vector<GameId> games;
    for (const auto& game : plan.rounds().back().games) games.push_back(game.id);
    for (const auto id : games) require(plan.recordResult(id, result).has_value(), "record result");
}

void roundRobin() {
    for (unsigned n = 2; n <= 14; ++n) {
        auto settings = settingsFor(Format::RoundRobin, n);
        settings.returnGames = true;
        auto plan = TournamentPlan::create(settings).value();
        const auto rounds = plan.rounds();
        const auto leg = n % 2 == 0 ? n - 1 : n;
        require(rounds.size() == 2 * leg, "number of rounds with return games");
        std::set<GameId> gameIds;
        std::set<Encounter> encounters;
        std::map<ParticipantId, int> colors;
        for (std::size_t i = 0; i < leg; ++i) {
            const auto& round = rounds[i];
            const auto& returnRound = rounds[i + leg];
            verifyRound(round, n);
            require(round.byes.size() == n % 2 && round.byes == returnRound.byes, "correct byes");
            require(round.games.size() == returnRound.games.size(), "same number of games");
            for (std::size_t board = 0; board < round.games.size(); ++board) {
                const auto& first = round.games[board];
                const auto& second = returnRound.games[board];
                require(encounters.insert(encounter(first)).second, "no repeated first-leg encounter");
                require(gameIds.insert(first.id).second && gameIds.insert(second.id).second, "stable unique game IDs");
                require(first.white == second.black && first.black == second.white, "return games reverse colors");
                ++colors[first.white];
                --colors[first.black];
            }
        }
        require(encounters.size() == n * (n - 1) / 2, "complete round robin");
        for (const auto& [id, balance] : colors) {
            (void)id;
            require(std::abs(balance) <= 1, "colors balanced in the first leg");
        }
        auto duplicate = TournamentPlan::create(settings).value();
        require(std::ranges::equal(plan.rounds(), duplicate.rounds()), "deterministic schedule");
        for (const auto& round : plan.rounds()) {
            for (const auto& game : round.games)
                require(plan.recordResult(game.id, Result::Draw).has_value(), "record without invalidating fixed schedule");
        }
        require(plan.finished(), "all games complete");
        for (const auto& row : plan.standings())
            require(row.halfPoints == (n - 1) * 2 && row.gamesPlayed == (n - 1) * 2,
                    "draws and bye-free scoring");
    }
}

void gauntlet() {
    auto settings = settingsFor(Format::Gauntlet, 5);
    settings.gauntletAnchor = ParticipantId{3};
    settings.returnGames = true;
    const auto plan = TournamentPlan::create(settings).value();
    require(plan.rounds().size() == 8, "one encounter per opponent and per leg");
    std::set<Encounter> firstLeg;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto& round = plan.rounds()[i];
        require(round.games.size() == 1 && round.byes.empty(), "gauntlet has one game");
        const auto& game = round.games.front();
        require(game.white == settings.gauntletAnchor || game.black == settings.gauntletAnchor, "anchor in every game");
        require((game.white == settings.gauntletAnchor) == (i % 2 == 0), "alternate colors");
        require(firstLeg.insert(encounter(game)).second, "different opponents");
        require(game.white == plan.rounds()[i + 4].games.front().black, "return games reverse colors");
    }
}

void knockout() {
    auto plan = TournamentPlan::create(settingsFor(Format::Knockout, 5)).value();
    require(plan.rounds().size() == 1, "only plan the next stage");
    const auto initial = plan.rounds().front();
    verifyRound(initial, 5);
    require(initial.byes.size() == 3 && initial.games.size() == 1, "free seeded slots instead of phantom games");
    require(encounter(initial.games.front()) == Encounter{ParticipantId{4}, ParticipantId{5}}, "seeds 4 and 5 play the first fixture");
    const auto first = initial.games.front().id;
    require(hasError(plan.advanceRound(), PlanError::RoundIncomplete), "cannot advance incomplete stage");
    require(plan.recordResult(first, Result::Draw).has_value(), "knockout draw is recorded");
    const auto replay = plan.rounds().back().games.back();
    require(replay.replayOf == first && replay.white == initial.games.front().black, "draw creates a color-reversed replay");
    require(hasError(plan.advanceRound(), PlanError::RoundIncomplete), "replay decides the match");
    require(hasError(plan.recordResult(first, Result::Draw), PlanError::ResultAlreadyRecorded), "no duplicate replay on result retry");
    require(plan.recordResult(replay.id, Result::WhiteWin).has_value(), "decisive replay");
    require(plan.advanceRound().has_value(), "advance to semifinals");
    verifyRound(plan.rounds().back(), 4);
    require(encounter(plan.rounds().back().games.front()) == Encounter{ParticipantId{1}, replay.white},
            "winner stays in correct half of seeded bracket");
    finishRound(plan, Result::BlackWin);
    require(plan.advanceRound().has_value(), "advance to final");
    require(!plan.knockoutWinner(), "no winner before final result");
    const auto finalWhite = plan.rounds().back().games.front().white;
    finishRound(plan, Result::WhiteWin);
    require(plan.finished() && plan.knockoutWinner() == finalWhite, "final determines the winner");
    require(hasError(plan.advanceRound(), PlanError::NoMoreRounds), "cannot advance beyond final");
}

void swiss() {
    auto settings = settingsFor(Format::Swiss, 7);
    settings.swissRounds = 4;
    auto plan = TournamentPlan::create(settings).value();
    auto duplicate = TournamentPlan::create(settings).value();
    std::set<Encounter> encounters;
    std::set<ParticipantId> byes;
    require(plan.rounds()[0].byes == std::vector{ParticipantId{7}}, "last seed receives the first bye on a tie");
    for (unsigned i = 0; i < settings.swissRounds; ++i) {
        require(std::ranges::equal(plan.rounds(), duplicate.rounds()), "Swiss planning is deterministic");
        const auto& current = plan.rounds().back();
        verifyRound(current, settings.participants.size());
        for (const auto& game : current.games)
            require(encounters.insert(encounter(game)).second, "Swiss pairing does not repeat an opponent");
        require(current.byes.size() == 1 && byes.insert(current.byes[0]).second, "only one bye per participant");
        require(hasError(plan.advanceRound(), PlanError::RoundIncomplete), "Swiss needs final results");
        finishRound(plan, Result::WhiteWin);
        finishRound(duplicate, Result::WhiteWin);
        if (i + 1 < settings.swissRounds) {
            require(plan.advanceRound().has_value(), "pair next Swiss round");
            require(duplicate.advanceRound().has_value(), "repeat Swiss planning with same input");
        }
    }
    require(plan.finished(), "Swiss plan finishes after requested number of rounds");
    const auto table = plan.standings();
    unsigned totalPoints = 0;
    for (const auto& row : table) {
        totalPoints += row.halfPoints;
        require(row.gamesPlayed + row.byes == settings.swissRounds, "byes are scored without phantom games");
    }
    require(totalPoints == 4 * (3 * 2 + 2), "every game and every bye awarded points once");
}

void swissBacktracking() {
    using enum Result;
    const std::array backtracking{
        std::array{WhiteWin, BlackWin, BlackWin},
        std::array{WhiteWin, Draw, BlackWin},
        std::array{BlackWin, BlackWin, Draw},
    };
    const std::array impossible{
        std::array{BlackWin, WhiteWin, Draw},
        std::array{WhiteWin, BlackWin, Draw},
        std::array{WhiteWin, BlackWin, BlackWin},
    };
    auto play = [](const auto& results) {
        auto settings = settingsFor(Format::Swiss, 6);
        settings.swissRounds = 4;
        auto plan = TournamentPlan::create(settings).value();
        for (std::size_t round = 0; round < results.size(); ++round) {
            for (std::size_t game = 0; game < results[round].size(); ++game) {
                const auto id = plan.rounds().back().games.at(game).id;
                require(plan.recordResult(id, results[round][game]).has_value(), "fixture result");
            }
            if (round + 1 < results.size())
                require(plan.advanceRound().has_value(), "fixture round");
        }
        return plan;
    };
    auto recoverable = play(backtracking);
    require(recoverable.advanceRound().has_value(), "try alternatives when the first preferred pairing leads to a dead end");
    std::set<Encounter> pairs;
    for (const auto& round : recoverable.rounds()) for (const auto& game : round.games)
        require(pairs.insert(encounter(game)).second, "backtracked pairing has no repeat encounter");

    auto blocked = play(impossible);
    const std::vector original(blocked.rounds().begin(), blocked.rounds().end());
    require(hasError(blocked.advanceRound(), PlanError::NoSwissPairing), "explicit failure for impossible round");
    require(std::ranges::equal(original, blocked.rounds()), "failed pairing does not write a partial round");
}

void errors() {
    auto invalid = settingsFor(Format::RoundRobin, 2);
    invalid.participants[0] = invalid.participants[1];
    require(hasError(TournamentPlan::create(invalid), PlanError::InvalidParticipants), "duplicate IDs rejected");
    invalid.participants[0] = ParticipantId{};
    require(hasError(TournamentPlan::create(invalid), PlanError::InvalidParticipants), "zero ID rejected");
    require(hasError(TournamentPlan::create(settingsFor(Format::RoundRobin, 1)), PlanError::InvalidParticipants), "at least two participants");
    require(hasError(TournamentPlan::create(settingsFor(Format::Gauntlet, 2)), PlanError::InvalidOptions), "gauntlet anchor required");
    auto tooManyRounds = settingsFor(Format::Swiss, 4);
    tooManyRounds.swissRounds = 4;
    require(hasError(TournamentPlan::create(tooManyRounds), PlanError::InvalidOptions), "Swiss round limit");
    auto valid = TournamentPlan::create(settingsFor(Format::RoundRobin, 2)).value();
    require(hasError(valid.recordResult(GameId{}, Result::WhiteWin), PlanError::UnknownGame), "result must reference a scheduled game");
    require(hasError(valid.recordResult(valid.rounds()[0].games[0].id, static_cast<Result>(123)),
                     PlanError::InvalidResult), "invalid result is rejected");
    require(!valid.finished(), "errors do not finish the event");
}

} // namespace

int main() {
    roundRobin();
    gauntlet();
    knockout();
    swiss();
    swissBacktracking();
    errors();
    std::cout << "Tournament planning checks passed\n";
}
