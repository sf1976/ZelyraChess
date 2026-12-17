#include "analysis/move_quality.h"

#include <cmath>
#include <iostream>

using namespace zelyrachess::analysis;

int main() {
    const Evaluation equal{EvaluationType::Centipawns, 0, EvaluationBound::Exact};
    const Evaluation whiteAdvantage{EvaluationType::Centipawns, 250, EvaluationBound::Exact};
    const Evaluation blackAdvantage{EvaluationType::Centipawns, -250, EvaluationBound::Exact};
    const auto equalExpected = expectedScore(equal);
    if (std::abs(equalExpected - 0.5) > 1e-9) return 1;
    if (classifyMove(whiteAdvantage, equal, 'w') != MoveQuality::Blunder) return 2;
    if (classifyMove(blackAdvantage, equal, 'b') != MoveQuality::Blunder) return 3;
    if (classifyMove(equal, whiteAdvantage, 'w') != MoveQuality::Best) return 4;
    const WdlScore won{800, 100, 100}, drawn{0, 1000, 0};
    if (std::abs(expectedScore(equal, &won) - 0.85) > 1e-9) return 5;
    if (expectedScoreLoss(equal, equal, 'w', &won, nullptr) != 0.0) return 10;
    if (classifyMove(equal, equal, 'x') != MoveQuality::Unknown) return 6;
    auto bounded = equal;
    bounded.bound = EvaluationBound::LowerBound;
    if (classifyMove(bounded, equal, 'w') != MoveQuality::Unknown) return 7;
    if (classifyMove(equal, equal, 'w', &drawn, &drawn) != MoveQuality::Best) return 8;
    const WdlScore expected80{800, 0, 200}, expected79{790, 0, 210};
    const WdlScore expected77{770, 0, 230}, expected70{700, 0, 300}, expected60{600, 0, 400};
    if (classifyMove(equal, equal, 'w', &expected80, &expected79) != MoveQuality::Good) return 11;
    if (classifyMove(equal, equal, 'w', &expected80, &expected77) != MoveQuality::Inaccuracy) return 12;
    if (classifyMove(equal, equal, 'w', &expected80, &expected70) != MoveQuality::Mistake) return 13;
    if (classifyMove(equal, equal, 'w', &expected80, &expected60) != MoveQuality::Blunder) return 14;
    const Evaluation mateWin{EvaluationType::Mate, 3, EvaluationBound::Exact};
    const Evaluation mateLoss{EvaluationType::Mate, -3, EvaluationBound::Exact};
    if (expectedScore(mateWin) != 1.0 || expectedScore(mateLoss) != 0.0) return 9;
    std::cout << "Expected-score move-quality tests passed\n";
    return 0;
}
