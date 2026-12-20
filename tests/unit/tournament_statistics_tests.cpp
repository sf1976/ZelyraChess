#include "tournament/statistics.h"

#include <cmath>
#include <iostream>
#include <vector>

using namespace zelyrachess::tournament;

int main() {
    const auto empty = estimateMatch({});
    if (empty.score || empty.elo || empty.superiorityProbability) return 1;

    const auto equal = estimateMatch({40, 20, 40});
    if (equal.score != .5 || equal.elo != 0 || equal.superiorityProbability != .5) return 2;
    if (!equal.eloLower95 || !equal.eloUpper95 || std::abs(*equal.eloLower95 + *equal.eloUpper95) > 1e-8) return 3;

    const auto advantage = estimateMatch({60, 20, 20});
    if (!advantage.elo || std::abs(*advantage.elo - 147.19071411783776) > 1e-8) return 4;
    if (!advantage.eloLower95 || !advantage.eloUpper95 || *advantage.eloLower95 > *advantage.elo
        || *advantage.eloUpper95 < *advantage.elo) return 5;

    const auto sweep = estimateMatch({20, 0, 0});
    if (sweep.elo || sweep.eloUpper95 || !sweep.eloLower95 || *sweep.eloLower95 <= 0) return 6;
    if (estimateMatch({0, 20, 0}).superiorityProbability) return 7;

    const auto neutral = evaluateSprt({0, 100, 0}, {});
    if (!neutral || neutral->logLikelihoodRatio != 0 || neutral->decision != SprtDecision::Continue) return 8;
    if (std::abs(neutral->upperBoundary - std::log(19.0)) > 1e-10) return 9;
    const auto positive = evaluateSprt({200, 0, 0}, {});
    const auto negative = evaluateSprt({0, 0, 200}, {});
    if (!positive || positive->decision != SprtDecision::AcceptAlternative
        || !negative || negative->decision != SprtDecision::AcceptNull) return 10;
    if (evaluateSprt({1, 0, 0}, {.elo0 = 5, .elo1 = 0})
        || evaluateSprt({1, 1, 0}, {.drawRate = 0})
        || evaluateSprt({1, 0, 0}, {.elo0 = -500, .elo1 = 500, .drawRate = 0.9})) return 11;
    std::vector<MatchOutcome> history(200, MatchOutcome::Win);
    history.insert(history.end(), 400, MatchOutcome::Loss);
    const auto firstCrossing = sequentialSprt(history, {});
    if (!firstCrossing || firstCrossing->decision != SprtDecision::AcceptAlternative
        || firstCrossing->gamesUsed >= 200) return 12;
    std::cout << "Reference Elo, interval, LOS and SPRT cases passed\n";
}
