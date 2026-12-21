#pragma once

#include "analysis/move_quality.h"

#include <QObject>
#include <QString>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace zelyrachess::ui {

struct SideAccuracyStats {
    int analyzedMoves = 0;
    double totalCpLoss = 0.0;
    double acpl = 0.0;
    double accuracyPercent = 0.0;
    int goodOrBest = 0;
    int inaccuracies = 0;
    int mistakes = 0;
    int blunders = 0;
};

struct GameAccuracySummary {
    SideAccuracyStats white;
    SideAccuracyStats black;
    std::vector<std::size_t> criticalNodes; // Mistake or Blunder node IDs in move order

    [[nodiscard]] bool hasData() const {
        return white.analyzedMoves > 0 || black.analyzedMoves > 0;
    }
};

inline double computeCentipawnLoss(
    const analysis::Evaluation& before,
    const analysis::Evaluation& after,
    char mover) {
    auto toMoverCp = [mover](const analysis::Evaluation& ev) -> double {
        double whiteCp = 0.0;
        if (ev.type == analysis::EvaluationType::Mate) {
            whiteCp = ev.whiteValue >= 0 ? 1000.0 : -1000.0;
        } else {
            whiteCp = std::clamp(static_cast<double>(ev.whiteValue), -1000.0, 1000.0);
        }
        return mover == 'w' ? whiteCp : -whiteCp;
    };
    const double loss = toMoverCp(before) - toMoverCp(after);
    return std::clamp(loss, 0.0, 500.0);
}

inline void finalizeSideAccuracy(SideAccuracyStats& side) {
    if (side.analyzedMoves <= 0) {
        side.acpl = 0.0;
        side.accuracyPercent = 0.0;
        return;
    }
    side.acpl = side.totalCpLoss / static_cast<double>(side.analyzedMoves);
    const double raw = 103.1668 * std::exp(-0.004354 * side.acpl) - 3.1669;
    side.accuracyPercent = std::clamp(raw, 0.0, 100.0);
}

inline void recordAccuracyMove(
    GameAccuracySummary& summary,
    std::size_t nodeId,
    char mover,
    const analysis::Evaluation& before,
    const analysis::Evaluation& after,
    analysis::MoveQuality quality) {
    SideAccuracyStats& side = (mover == 'w') ? summary.white : summary.black;
    side.analyzedMoves++;
    side.totalCpLoss += computeCentipawnLoss(before, after, mover);
    switch (quality) {
        case analysis::MoveQuality::Inaccuracy:
            side.inaccuracies++;
            break;
        case analysis::MoveQuality::Mistake:
            side.mistakes++;
            summary.criticalNodes.push_back(nodeId);
            break;
        case analysis::MoveQuality::Blunder:
            side.blunders++;
            summary.criticalNodes.push_back(nodeId);
            break;
        case analysis::MoveQuality::Best:
        case analysis::MoveQuality::Good:
            side.goodOrBest++;
            break;
        case analysis::MoveQuality::Unknown:
            break;
    }
}

[[nodiscard]] inline QString formatAccuracySummaryHtml(const GameAccuracySummary& s) {
    if (!s.hasData()) return {};
    return QStringLiteral(
               "<table cellspacing='0' cellpadding='5' style='width:100%; border-collapse:collapse; font-size:12px;'>"
               "<tr style='background:#1e293b; color:#f8fafc;'>"
               "<th align='left'>%1</th><th align='right'>%2</th><th align='right'>ACPL</th>"
               "<th align='right'>✓</th><th align='right'>?!</th><th align='right'>?</th><th align='right'>?" "?</th></tr>"
               "<tr><td><b>%3</b></td><td align='right'><b>%4%</b></td><td align='right'>%5</td>"
               "<td align='right'>%6</td><td align='right'>%7</td><td align='right'>%8</td><td align='right'>%9</td></tr>"
               "<tr><td><b>%10</b></td><td align='right'><b>%11%</b></td><td align='right'>%12</td>"
               "<td align='right'>%13</td><td align='right'>%14</td><td align='right'>%15</td><td align='right'>%16</td></tr>"
               "</table>")
        .arg(QObject::tr("Side"), QObject::tr("Accuracy"))
        .arg(QObject::tr("White"))
        .arg(s.white.accuracyPercent, 0, 'f', 1)
        .arg(s.white.acpl, 0, 'f', 1)
        .arg(s.white.goodOrBest)
        .arg(s.white.inaccuracies)
        .arg(s.white.mistakes)
        .arg(s.white.blunders)
        .arg(QObject::tr("Black"))
        .arg(s.black.accuracyPercent, 0, 'f', 1)
        .arg(s.black.acpl, 0, 'f', 1)
        .arg(s.black.goodOrBest)
        .arg(s.black.inaccuracies)
        .arg(s.black.mistakes)
        .arg(s.black.blunders);
}

} // namespace zelyrachess::ui
