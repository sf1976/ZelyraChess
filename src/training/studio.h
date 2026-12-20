#pragma once

#include "analysis/move_quality.h"
#include "core/chess/position.h"
#include "core/notation/pgn.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::training {

enum class Topic { Tactics, Mate, Opening, Endgame, Review, Practice };
enum class Phase { Opening, Middlegame, Endgame };

struct Exercise {
    std::string id;
    Topic topic = Topic::Tactics;
    Phase phase = Phase::Middlegame;
    unsigned difficulty = 1;
    chess::Position position;
    std::vector<chess::Move> answers;
    unsigned mateMoves = 0;
    std::string title;
    std::string source;
};

struct Attempt {
    std::string exerciseId;
    Topic topic = Topic::Tactics;
    Phase phase = Phase::Middlegame;
    bool correct = false;
    bool usedHint = false;
    bool overtime = false;
    std::int64_t completedUtc = 0;
    unsigned durationMs = 0;
};

struct Summary {
    unsigned total = 0;
    unsigned correct = 0;
    unsigned overtime = 0;
    double averageSeconds = 0;
};

struct ReviewDue {
    unsigned streak = 0;
    unsigned lapses = 0;
    std::int64_t nextUtc = 0;
};

struct Candidate {
    chess::Move move;
    analysis::Evaluation evaluation;
};

[[nodiscard]] Phase classifyPhase(const chess::Position& position, std::optional<unsigned> ply = std::nullopt);
[[nodiscard]] bool validExercise(const Exercise& exercise);
[[nodiscard]] std::vector<chess::Move> matingMoves(const chess::Position& position, unsigned moves);
[[nodiscard]] std::optional<chess::Move> mateDefense(const chess::Position& position, unsigned movesLeft);
[[nodiscard]] std::vector<chess::Move> solutions(const Exercise& exercise);
[[nodiscard]] std::vector<Exercise> builtInExercises();
[[nodiscard]] std::vector<Exercise> openingExercises(const notation::PgnGame& game, char side);
[[nodiscard]] std::optional<Exercise> reviewedExercise(const chess::Position& root, unsigned ply,
    const chess::Move& played, std::span<const Candidate> before,
    const analysis::Evaluation& after, std::string provenance);
[[nodiscard]] Summary summarize(std::span<const Attempt> attempts, std::optional<Phase> phase = std::nullopt);
[[nodiscard]] ReviewDue reviewDue(std::span<const Attempt> attempts, std::string_view exerciseId);
[[nodiscard]] unsigned adaptiveDifficulty(std::span<const Attempt> attempts, Topic topic);
[[nodiscard]] std::vector<std::string> studyPlan(std::span<const Exercise> exercises,
    std::span<const Attempt> attempts, std::optional<Topic> topic, std::int64_t now, std::size_t limit,
    std::size_t dailyRemaining = 0, std::int64_t todayStart = 0);
[[nodiscard]] int adaptiveElo(int target, std::span<const Attempt> history);

} // namespace zelyrachess::training
