#pragma once

namespace zelyrachess::analysis {

enum class MoveQuality { Best, Good, Inaccuracy, Mistake, Blunder, Unknown };
enum class EvaluationType { Centipawns, Mate };
enum class EvaluationBound { Exact, LowerBound, UpperBound };
struct Evaluation {
    EvaluationType type = EvaluationType::Centipawns;
    int whiteValue = 0;
    EvaluationBound bound = EvaluationBound::Exact;
};
struct WdlScore {
    int whiteWinPerMille = 0;
    int drawPerMille = 0;
    int blackWinPerMille = 0;
};

// Expected score is a documented heuristic. WDL is preferred when supplied;
// otherwise centipawns are mapped with a logistic curve and mate is bounded.
[[nodiscard]] double expectedScore(const Evaluation& score, const WdlScore* wdl = nullptr);
[[nodiscard]] MoveQuality classifyMove(const Evaluation& before,
                                       const Evaluation& after,
                                       char mover,
                                       const WdlScore* beforeWdl = nullptr,
                                       const WdlScore* afterWdl = nullptr);
[[nodiscard]] double expectedScoreLoss(const Evaluation& before,
                                       const Evaluation& after,
                                       char mover,
                                       const WdlScore* beforeWdl = nullptr,
                                       const WdlScore* afterWdl = nullptr);

} // namespace zelyrachess::analysis
