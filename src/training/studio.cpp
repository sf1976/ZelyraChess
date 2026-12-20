#include "training/studio.h"
#include "core/notation/epd.h"
#include "training_puzzles.h"

#include "core/game/game.h"
#include "core/notation/uci.h"

#include <algorithm>
#include <array>
#include <limits>
#include <tuple>
#include <unordered_map>

namespace zelyrachess::training {
namespace {
constexpr std::int64_t day = 86400;
constexpr unsigned maxOpeningPlies = 36;
constexpr auto startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

bool mateAfter(const chess::Position& position, const chess::Move& move) {
    const auto next = position.played(move);
    return next && next->inCheck(next->sideToMove()) && next->legalMoves().empty();
}

bool winsAfter(const chess::Position& next, unsigned moves) {
    const auto replies = next.legalMoves();
    if (replies.empty()) return next.inCheck(next.sideToMove());
    if (moves <= 1 || next.halfmoveClock() >= 150) return false;
    // A defender with a present 50-move claim can decline to play on.
    if (next.halfmoveClock() >= 100) return false;
    return std::ranges::all_of(replies, [&](const auto& reply) {
        const auto defended = next.played(reply);
        if (!defended || defended->halfmoveClock() >= 100) return false;
        return std::ranges::any_of(defended->legalMoves(), [&](const auto& move) { return mateAfter(*defended, move); });
    });
}

void pushUnique(std::vector<chess::Move>& moves, const chess::Move& move) {
    if (std::ranges::find(moves, move) == moves.end()) moves.push_back(move);
}

double moverScore(const analysis::Evaluation& score, char mover) {
    const auto white = analysis::expectedScore(score);
    return mover == 'w' ? white : 1 - white;
}

void updateReview(ReviewDue& review, const Attempt& attempt) {
    constexpr std::array<std::int64_t, 6> intervals{1, 3, 7, 14, 30, 60};
    if (!attempt.correct || attempt.usedHint) {
        review.streak = 0;
        ++review.lapses;
        review.nextUtc = attempt.completedUtc + (attempt.correct ? day : 600);
    } else {
        const auto index = std::min<std::size_t>(review.streak, intervals.size() - 1);
        ++review.streak;
        review.nextUtc = attempt.completedUtc + intervals[index] * day;
    }
}

bool supportsReview(const Candidate& candidate, const std::vector<chess::Move>& legal) {
    return candidate.evaluation.bound == analysis::EvaluationBound::Exact
        && std::ranges::find(legal, candidate.move) != legal.end();
}
} // namespace

Phase classifyPhase(const chess::Position& position, std::optional<unsigned> ply) {
    unsigned count = 0;
    for (int rank = 0; rank < 8; ++rank) for (int file = 0; file < 8; ++file) {
        const auto piece = position.at(file, rank);
        if (piece != '.' && piece != '\0') ++count;
    }
    if (count <= 10) return Phase::Endgame;
    return ply && *ply < 20 ? Phase::Opening : Phase::Middlegame;
}

bool validExercise(const Exercise& e) {
    if (e.difficulty < 1 || e.difficulty > 5 || e.title.empty() || e.title.size() > 200
        || e.source.size() > 512 || !e.position.structurallyValid() || e.position.isChess960()
        || e.answers.size() > 64 || e.mateMoves > 2 || e.topic == Topic::Practice) return false;
    if (e.mateMoves) return e.answers.empty() && !matingMoves(e.position, e.mateMoves).empty();
    const auto legal = e.position.legalMoves();
    auto unique = std::vector<chess::Move>{};
    for (const auto& move : e.answers) {
        if (std::ranges::find(legal, move) == legal.end() || std::ranges::find(unique, move) != unique.end())
            return false;
        unique.push_back(move);
    }
    return !e.answers.empty();
}

std::vector<chess::Move> matingMoves(const chess::Position& position, unsigned moves) {
    std::vector<chess::Move> correct;
    if (moves == 0 || moves > 2 || position.halfmoveClock() >= 150) return correct;
    for (const auto& move : position.legalMoves()) {
        const auto next = position.played(move);
        if (next && winsAfter(*next, moves)) correct.push_back(move);
    }
    return correct;
}

std::optional<chess::Move> mateDefense(const chess::Position& position, unsigned movesLeft) {
    std::optional<chess::Move> selected;
    std::size_t leastMates = std::numeric_limits<std::size_t>::max();
    for (const auto& reply : position.legalMoves()) {
        const auto next = position.played(reply);
        if (!next) continue;
        const auto count = matingMoves(*next, movesLeft).size();
        if (count < leastMates) {
            leastMates = count;
            selected = reply;
        }
    }
    return selected;
}

std::vector<chess::Move> solutions(const Exercise& exercise) {
    return exercise.mateMoves ? matingMoves(exercise.position, exercise.mateMoves) : exercise.answers;
}

std::vector<Exercise> builtInExercises() {
    std::vector<Exercise> entries;
    const auto add = [&](std::string id, Topic topic, Phase phase, unsigned difficulty,
                         std::string_view fen, std::string title, unsigned mate,
                         std::initializer_list<std::string_view> moves = {}) {
        const auto position = chess::Position::fromValidatedFen(fen);
        if (!position) return;
        Exercise entry{std::move(id), topic, phase, difficulty, *position, {}, mate, std::move(title), {}};
        for (const auto uci : moves) {
            const auto move = notation::parseUci(*position, uci);
            if (!move) return;
            entry.answers.push_back(*move);
        }
        if (validExercise(entry)) entries.push_back(std::move(entry));
    };
    add("mate-corner", Topic::Mate, Phase::Endgame, 1, "k7/2Q5/2K5/8/8/8/8/8 w - - 0 1", "Mate in one", 1);
    add("mate-two", Topic::Mate, Phase::Endgame, 3, "8/8/8/8/8/3K4/3Q4/k7 w - - 0 1", "Mate in two", 2);
    add("rook-mate", Topic::Endgame, Phase::Endgame, 2, "k7/8/1K6/8/8/8/8/2R5 w - - 0 1", "Mate with a rook", 1);
    add("take-queen", Topic::Tactics, Phase::Middlegame, 1, "4k3/8/8/2q5/1B6/8/8/4K3 w - - 0 1", "Capture the undefended queen", 0, {"b4c5"});
    add("promotion", Topic::Endgame, Phase::Endgame, 1, "8/P7/8/8/4k3/8/2K5/8 w - - 0 1", "Promote to a queen or rook", 0, {"a7a8q", "a7a8r"});
    add("first-pawn", Topic::Opening, Phase::Opening, 1, startFen, "Advance a central pawn two squares", 0, {"d2d4", "e2e4"});
    add("open-bishop", Topic::Opening, Phase::Opening, 2,
        "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3",
        "Start the Italian or Spanish Game", 0, {"f1c4", "f1b5"});
    if (auto records = notation::parseEpd(lichessPuzzles)) {
        for (auto& record : *records) {
            if (!record.id || record.bestMoves.empty()) continue;
            const auto code = record.id->substr(record.id->find_last_of(' ') + 1);
            const auto phase = classifyPhase(record.position);
            Exercise entry{"lichess-" + code, Topic::Tactics, phase, 2, std::move(record.position),
                           std::move(record.bestMoves), 0, std::move(*record.id), "https://lichess.org/training/" + code};
            if (validExercise(entry)) entries.push_back(std::move(entry));
        }
    }
    return entries;
}

std::vector<Exercise> openingExercises(const notation::PgnGame& game, char side) {
    if (game.initialPosition.isChess960() || (side != 'w' && side != 'b')) return {};
    std::vector<Exercise> exercises;
    auto position = game.initialPosition;
    unsigned index = 0;
    for (const auto& ply : game.mainline.plies) {
        if (index >= maxOpeningPlies) break;
        if (position.sideToMove() == side) {
            Exercise exercise{{}, Topic::Opening, Phase::Opening, index < 12 ? 2u : 3u,
                              position, {ply.move}, 0, "Recall your opening continuation", {}};
            for (const auto& alternative : ply.variations)
                if (!alternative.plies.empty()) pushUnique(exercise.answers, alternative.plies.front().move);
            if (validExercise(exercise)) exercises.push_back(std::move(exercise));
        }
        const auto next = position.played(ply.move);
        if (!next) break;
        position = *next;
        ++index;
    }
    return exercises;
}

std::optional<Exercise> reviewedExercise(const chess::Position& root, unsigned ply,
    const chess::Move& played, std::span<const Candidate> before,
    const analysis::Evaluation& after, std::string provenance) {
    if (after.bound != analysis::EvaluationBound::Exact || provenance.empty()) return std::nullopt;
    const auto legal = root.legalMoves();
    if (std::ranges::find(legal, played) == legal.end()) return std::nullopt;

    const auto side = root.sideToMove();
    double best = -1;
    for (const auto& candidate : before)
        if (supportsReview(candidate, legal)) best = std::max(best, moverScore(candidate.evaluation, side));
    if (best - moverScore(after, side) < 0.10) return std::nullopt;

    Exercise exercise{{}, Topic::Review, classifyPhase(root, ply), 3, root, {}, 0,
                      "Find a better move from your game", std::move(provenance)};
    for (const auto& candidate : before) {
        if (candidate.move != played && supportsReview(candidate, legal)
            && best - moverScore(candidate.evaluation, side) <= 0.025)
            pushUnique(exercise.answers, candidate.move);
    }
    return validExercise(exercise) ? std::optional(std::move(exercise)) : std::nullopt;
}

Summary summarize(std::span<const Attempt> attempts, std::optional<Phase> phase) {
    Summary summary;
    std::uint64_t totalMs = 0;
    for (const auto& attempt : attempts) {
        if (phase && attempt.phase != *phase) continue;
        ++summary.total;
        if (attempt.correct) ++summary.correct;
        if (attempt.overtime) ++summary.overtime;
        totalMs += attempt.durationMs;
    }
    if (summary.total) summary.averageSeconds = static_cast<double>(totalMs) / 1000 / summary.total;
    return summary;
}

ReviewDue reviewDue(std::span<const Attempt> attempts, std::string_view id) {
    ReviewDue review;
    for (const auto& attempt : attempts)
        if (attempt.exerciseId == id) updateReview(review, attempt);
    return review;
}

unsigned adaptiveDifficulty(std::span<const Attempt> attempts, Topic topic) {
    unsigned seen = 0, clean = 0;
    for (auto it = attempts.rbegin(); it != attempts.rend() && seen < 12; ++it) {
        if (it->topic != topic) continue;
        ++seen;
        if (it->correct && !it->usedHint && !it->overtime) ++clean;
    }
    if (seen < 4) return 2;
    if (clean * 4 >= seen * 3) return seen >= 8 ? 4 : 3;
    if (clean * 2 < seen) return 1;
    return 2;
}

std::vector<std::string> studyPlan(std::span<const Exercise> exercises, std::span<const Attempt> attempts,
                                  std::optional<Topic> topic, std::int64_t now, std::size_t limit,
                                  std::size_t dailyRemaining, std::int64_t todayStart) {
    struct Choice {
        const Exercise* exercise;
        ReviewDue due;
        unsigned distance;
    };
    struct Review {
        ReviewDue due;
        std::int64_t lastAttempt = 0;
    };
    std::unordered_map<std::string_view, Review> reviews;
    for (const auto& attempt : attempts) {
        if (attempt.topic == Topic::Practice || (topic && attempt.topic != *topic)) continue;
        auto& review = reviews[attempt.exerciseId];
        updateReview(review.due, attempt);
        review.lastAttempt = attempt.completedUtc;
    }
    const std::array<unsigned, 5> targets{
        adaptiveDifficulty(attempts, Topic::Tactics), adaptiveDifficulty(attempts, Topic::Mate),
        adaptiveDifficulty(attempts, Topic::Opening), adaptiveDifficulty(attempts, Topic::Endgame),
        adaptiveDifficulty(attempts, Topic::Review)};
    std::vector<Choice> choices, earlyReviews;
    for (const auto& exercise : exercises) {
        if ((topic && exercise.topic != *topic) || exercise.topic < Topic::Tactics || exercise.topic > Topic::Review)
            continue;
        const auto review = reviews.find(exercise.id);
        const auto due = review == reviews.end() ? ReviewDue{} : review->second.due;
        const auto target = targets[static_cast<std::size_t>(exercise.topic)];
        const auto distance = target > exercise.difficulty ? target - exercise.difficulty : exercise.difficulty - target;
        if (due.nextUtc <= now) choices.push_back({&exercise, due, distance});
        else if (dailyRemaining > 0 && review->second.lastAttempt < todayStart)
            earlyReviews.push_back({&exercise, due, distance});
    }
    std::ranges::stable_sort(choices, {}, [](const Choice& c) {
        return std::tuple{c.due.nextUtc == 0, -static_cast<int>(c.due.lapses), c.distance, c.due.nextUtc};
    });
    std::vector<std::string> result;
    for (const auto& choice : choices) {
        if (result.size() == limit) break;
        result.push_back(choice.exercise->id);
    }
    if (result.size() < std::min(limit, dailyRemaining)) {
        std::ranges::stable_sort(earlyReviews, {}, [](const Choice& c) { return c.due.nextUtc; });
        for (const auto& choice : earlyReviews) {
            if (result.size() >= std::min(limit, dailyRemaining)) break;
            result.push_back(choice.exercise->id);
        }
    }
    return result;
}

int adaptiveElo(int target, std::span<const Attempt> history) {
    unsigned n = 0, good = 0;
    for (auto it = history.rbegin(); it != history.rend() && n < 8; ++it) {
        if (it->topic != Topic::Practice || it->usedHint) continue;
        ++n;
        if (it->correct && !it->overtime) ++good;
    }
    if (n < 4) return target;
    if (good * 4 >= n * 3) return target + 100;
    if (good * 2 < n) return target - 100;
    return target;
}

} // namespace zelyrachess::training
