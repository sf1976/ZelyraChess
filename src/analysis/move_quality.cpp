#include "analysis/move_quality.h"

#include <algorithm>
#include <cmath>

namespace zelyrachess::analysis {

double expectedScore(const Evaluation& score, const WdlScore* wdl) {
    if (wdl) {
        const auto total = wdl->whiteWinPerMille + wdl->drawPerMille + wdl->blackWinPerMille;
        if (total > 0) return std::clamp((wdl->whiteWinPerMille + 0.5 * wdl->drawPerMille) / total, 0.0, 1.0);
    }
    if (score.type == EvaluationType::Mate) {
        if (score.whiteValue > 0) return 1.0;
        if (score.whiteValue < 0) return 0.0;
        return 0.5;
    }
    const auto pawns = std::clamp(score.whiteValue / 100.0, -20.0, 20.0);
    return 1.0 / (1.0 + std::pow(10.0, -pawns / 4.0));
}

double expectedScoreLoss(const Evaluation& before,
                         const Evaluation& after,
                         char mover,
                         const WdlScore* beforeWdl,
                         const WdlScore* afterWdl) {
    if (mover != 'w' && mover != 'b') return 0.0;
    const auto useWdl = beforeWdl && afterWdl;
    const auto prior = expectedScore(before, useWdl ? beforeWdl : nullptr);
    const auto next = expectedScore(after, useWdl ? afterWdl : nullptr);
    return std::max(0.0, mover == 'w' ? prior - next : next - prior);
}

MoveQuality classifyMove(const Evaluation& before,
                         const Evaluation& after,
                         char mover,
                         const WdlScore* beforeWdl,
                         const WdlScore* afterWdl) {
    if ((mover != 'w' && mover != 'b') || before.bound != EvaluationBound::Exact ||
        after.bound != EvaluationBound::Exact) return MoveQuality::Unknown;
    const auto loss = expectedScoreLoss(before, after, mover, beforeWdl, afterWdl);
    if (loss >= 0.20) return MoveQuality::Blunder;
    if (loss >= 0.10) return MoveQuality::Mistake;
    if (loss >= 0.03) return MoveQuality::Inaccuracy;
    if (loss >= 0.01) return MoveQuality::Good;
    return MoveQuality::Best;
}

} // namespace zelyrachess::analysis
