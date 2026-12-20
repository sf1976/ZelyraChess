#include "core/notation/uci.h"
#include "training/studio.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

using namespace zelyrachess;
using namespace training;

#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << __FILE__ << ':' << __LINE__ << ": " #condition "\n"; return EXIT_FAILURE; \
} } while (false)

int main() {
    const auto exercises = builtInExercises();
    CHECK(exercises.size() == 507);
    CHECK(std::ranges::count_if(exercises, [](const auto& entry) {
        return entry.id.starts_with("lichess-") && entry.topic == Topic::Tactics;
    }) == 500);
    CHECK(std::ranges::all_of(exercises, validExercise));
    const auto mate = std::ranges::find(exercises, "mate-two", &Exercise::id);
    CHECK(mate != exercises.end());
    CHECK(matingMoves(mate->position, 1).empty());
    const auto alternatives = matingMoves(mate->position, 2);
    CHECK(alternatives.size() >= 2);
    for (const auto& move : alternatives) {
        const auto after = mate->position.played(move);
        CHECK(after);
        for (const auto& reply : after->legalMoves()) {
            const auto response = after->played(reply);
            CHECK(response && !matingMoves(*response, 1).empty());
        }
        const auto defence = mateDefense(*after, 1);
        CHECK(defence);
        const auto response = after->played(*defence);
        CHECK(response && !matingMoves(*response, 1).empty());
    }
    const auto claim = chess::Position::fromValidatedFen("8/8/8/8/8/3K4/3Q4/k7 w - - 98 1");
    CHECK(claim && matingMoves(*claim, 2).empty());

    const auto pg = notation::parsePgn("1. e4 (1. d4 d5) e5 2. Nf3 Nc6 *");
    CHECK(pg);
    const auto openings = openingExercises(*pg.game, 'w');
    CHECK(openings.size() == 2 && openings.front().answers.size() == 2);
    CHECK(openingExercises(*pg.game, 'b').size() == 2);
    CHECK(openingExercises(*pg.game, 'x').empty());
    const auto position = pg.game->initialPosition;
    const auto a = notation::parseUci(position, "e2e4");
    const auto b = notation::parseUci(position, "d2d4");
    const auto c = notation::parseUci(position, "f2f3");
    CHECK(a && b && c);
    using Type = analysis::EvaluationType;
    using Bound = analysis::EvaluationBound;
    const std::vector<Candidate> ranking{{*a, {Type::Centipawns, 87}}, {*b, {Type::Centipawns, 82}},
        {*c, {Type::Centipawns, 200, Bound::UpperBound}}, {{-1, 123, 0}, {Type::Mate, 1}}};
    CHECK(!reviewedExercise(position, 0, *c, ranking, {Type::Centipawns, 75}, "fixture"));
    CHECK(!reviewedExercise(position, 0, *c, ranking, {Type::Centipawns, -300, Bound::LowerBound}, "fixture"));
    const auto generated = reviewedExercise(position, 0, *c, ranking, {Type::Centipawns, -130}, "fixture");
    CHECK(generated && generated->answers.size() == 2 && generated->phase == Phase::Opening);

    const std::int64_t start = 1730000000;
    std::vector<Attempt> history{{"mate-two", Topic::Mate, Phase::Endgame, true, false, false, start, 12500},
        {"mate-two", Topic::Mate, Phase::Endgame, true, false, false, start + 86400, 18500},
        {"first-pawn", Topic::Opening, Phase::Opening, false, true, true, start, 40000}};
    const auto review = reviewDue(history, "mate-two");
    CHECK(review.streak == 2 && review.nextUtc == start + 4 * 86400);
    CHECK(reviewDue(history, "first-pawn").nextUtc == start + 600);
    const auto plan = studyPlan(exercises, history, Topic::Opening, start + 600, 1);
    CHECK(plan == std::vector<std::string>{"first-pawn"});
    const auto filled = studyPlan(exercises, history, Topic::Mate, start + 2 * 86400, 6, 6, start + 2 * 86400);
    CHECK(filled == (std::vector<std::string>{"mate-corner", "mate-two"}));
    const auto withoutRepeat = studyPlan(exercises, history, Topic::Mate, start + 86401, 6, 6, start + 86400);
    CHECK(withoutRepeat == std::vector<std::string>{"mate-corner"});
    const auto results = summarize(history, Phase::Endgame);
    CHECK(results.correct == 2 && results.total == 2 && results.averageSeconds == 15.5);
    for (int i = 0; i < 8; ++i) history.push_back({"open-bishop", Topic::Opening, Phase::Opening,
                                                 true, false, false, start + i, 1000});
    CHECK(adaptiveDifficulty(history, Topic::Opening) == 4);
    for (int i = 0; i < 9; ++i) history.push_back({"open-bishop", Topic::Opening, Phase::Opening,
                                                 false, true, true, start + i + 8, 45000});
    CHECK(adaptiveDifficulty(history, Topic::Opening) == 1);
    for (int i = 0; i < 8; ++i) history.push_back({"engine-practice", Topic::Practice, Phase::Opening,
                                                 true, false, false, start + i, 1000});
    CHECK(adaptiveElo(1600, history) == 1700);
    for (int i = 0; i < 8; ++i) history.push_back({"engine-practice", Topic::Practice, Phase::Opening,
                                                 false, false, false, start + i + 8, 1000});
    CHECK(adaptiveElo(1600, history) == 1500);
}
