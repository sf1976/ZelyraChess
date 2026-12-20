#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

namespace zelyrachess::tournament {

enum class ParticipantId : std::uint32_t {};
enum class GameId : std::uint32_t {};
enum class Format { RoundRobin, Gauntlet, Knockout, Swiss };
enum class Result { WhiteWin, Draw, BlackWin };

enum class PlanError {
    InvalidParticipants,
    InvalidOptions,
    UnknownGame,
    InvalidResult,
    ResultAlreadyRecorded,
    RoundIncomplete,
    NoSwissPairing,
    SwissSearchLimit,
    NoMoreRounds,
};

struct Settings {
    Format format = Format::RoundRobin;
    // The order is the seeding. An ID is stable for the lifetime of the plan.
    std::vector<ParticipantId> participants;
    std::optional<ParticipantId> gauntletAnchor;
    bool returnGames = false;
    unsigned cycles = 1;
    unsigned swissRounds = 0;
};

struct ScheduledGame {
    GameId id;
    ParticipantId white;
    ParticipantId black;
    std::optional<Result> result;
    std::optional<GameId> replayOf;

    bool operator==(const ScheduledGame&) const = default;
};

struct Round {
    std::vector<ScheduledGame> games;
    std::vector<ParticipantId> byes;

    bool operator==(const Round&) const = default;
};

struct Standing {
    ParticipantId participant;
    unsigned halfPoints = 0;
    unsigned gamesPlayed = 0;
    unsigned byes = 0;

    bool operator==(const Standing&) const = default;
};

class TournamentPlan {
public:
    static constexpr std::size_t maxParticipants = 128;
    static constexpr std::size_t maxSwissParticipants = 64;

    [[nodiscard]] static std::expected<TournamentPlan, PlanError> create(Settings settings);

    [[nodiscard]] const Settings& settings() const { return settings_; }
    // Rounds are in schedule order from index zero. Obtain a fresh view after mutations.
    [[nodiscard]] std::span<const Round> rounds() const { return rounds_; }
    [[nodiscard]] std::vector<Standing> standings() const;
    [[nodiscard]] std::optional<ParticipantId> knockoutWinner() const;
    [[nodiscard]] bool finished() const;

    // Fixed formats are fully scheduled by create(). Swiss and knockout use advanceRound().
    [[nodiscard]] std::expected<void, PlanError> advanceRound();
    // Only completed games are reported. Results cannot be overwritten.
    [[nodiscard]] std::expected<void, PlanError> recordResult(GameId id, Result result);

private:
    explicit TournamentPlan(Settings settings);

    void addGame(Round& round, ParticipantId white, ParticipantId black,
                 std::optional<GameId> replayOf = std::nullopt);
    void planRoundRobin();
    void planGauntlet();
    void repeatFixedSchedule();
    void seedKnockout();
    void addKnockoutRound();
    [[nodiscard]] std::vector<std::optional<ParticipantId>> knockoutAdvancers() const;
    [[nodiscard]] std::expected<void, PlanError> addSwissRound();

    Settings settings_;
    std::vector<Round> rounds_;
    std::vector<std::optional<ParticipantId>> knockoutSlots_;
    std::uint32_t nextGameId_ = 1;
};

} // namespace zelyrachess::tournament
