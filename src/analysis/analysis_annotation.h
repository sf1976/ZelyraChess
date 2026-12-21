#pragma once

#include "analysis/move_quality.h"
#include "core/chess/position.h"
#include "core/notation/uci.h"
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace zelyrachess::analysis {

enum class AnnotationConfidence { High, Moderate, Uncertain };

struct EngineJudgment {
    QString engineName;
    Evaluation score;
    std::optional<WdlScore> wdl;
    int depth = 0;
    QString budgetKind; // "depth" or "movetime_ms"
    int budgetValue = 0;
    QString bestMoveUci;
};

struct MoveAnnotation {
    MoveQuality quality = MoveQuality::Unknown;
    AnnotationConfidence confidence = AnnotationConfidence::Moderate;
    bool isMateContext = false;
    bool isLowBudget = false;
    bool enginesDisagree = false;
    QString nag;
    QString summaryText;
};

inline QString formatScoreCompact(const Evaluation& score) {
    if (score.type == EvaluationType::Mate) {
        return QStringLiteral("#%1%2")
            .arg(score.whiteValue >= 0 ? QStringLiteral("+") : QStringLiteral(""))
            .arg(score.whiteValue);
    }
    const double pawns = static_cast<double>(score.whiteValue) / 100.0;
    return QStringLiteral("%1%2")
        .arg(pawns >= 0.0 ? QStringLiteral("+") : QStringLiteral(""))
        .arg(pawns, 0, 'f', 2);
}

inline QString nagForMoveQuality(MoveQuality quality) {
    switch (quality) {
    case MoveQuality::Best: return QStringLiteral("!");
    case MoveQuality::Good: return {};
    case MoveQuality::Inaccuracy: return QStringLiteral("?!");
    case MoveQuality::Mistake: return QStringLiteral("?");
    case MoveQuality::Blunder: return QStringLiteral("??");
    case MoveQuality::Unknown: return {};
    }
    return {};
}

// 1.4.11: Classify move commentary using evaluation context, mate value,
// search budget, WDL context, uncertainty, and alternative engine judgments.
inline MoveAnnotation classifyContextualAnnotation(
    const Evaluation& before,
    const Evaluation& after,
    char mover,
    const std::optional<WdlScore>& beforeWdl,
    const std::optional<WdlScore>& afterWdl,
    const EngineJudgment& primary,
    const std::vector<EngineJudgment>& alternatives = {}) {
    MoveAnnotation out;
    out.quality = classifyMove(before, after, mover,
        beforeWdl ? &(*beforeWdl) : nullptr,
        afterWdl ? &(*afterWdl) : nullptr);
    out.nag = nagForMoveQuality(out.quality);
    out.isMateContext = (before.type == EvaluationType::Mate || after.type == EvaluationType::Mate);
    out.isLowBudget = (primary.depth > 0 && primary.depth < 12)
        || (primary.budgetKind == QStringLiteral("depth") && primary.budgetValue < 12)
        || (primary.budgetKind == QStringLiteral("movetime_ms") && primary.budgetValue < 500);

    const double primaryExp = expectedScore(primary.score, primary.wdl ? &(*primary.wdl) : nullptr);
    QStringList altSummaries;
    for (const auto& alt : alternatives) {
        const double altExp = expectedScore(alt.score, alt.wdl ? &(*alt.wdl) : nullptr);
        if (std::abs(primaryExp - altExp) >= 0.15
            || (primary.score.type == EvaluationType::Mate) != (alt.score.type == EvaluationType::Mate)) {
            out.enginesDisagree = true;
        }
        altSummaries.push_back(QStringLiteral("%1: %2 (d%3)")
            .arg(alt.engineName, formatScoreCompact(alt.score))
            .arg(alt.depth));
    }

    if (out.isLowBudget || out.enginesDisagree || out.quality == MoveQuality::Unknown) {
        out.confidence = AnnotationConfidence::Uncertain;
    } else if (out.isMateContext || (primary.depth >= 18 && afterWdl.has_value())) {
        out.confidence = AnnotationConfidence::High;
    } else {
        out.confidence = AnnotationConfidence::Moderate;
    }

    QStringList parts;
    parts.push_back(QStringLiteral("%1 %2 -> %3")
        .arg(primary.engineName, formatScoreCompact(before), formatScoreCompact(after)));
    if (afterWdl) {
        parts.push_back(QStringLiteral("WDL %1/%2/%3")
            .arg(afterWdl->whiteWinPerMille / 10.0, 0, 'f', 1)
            .arg(afterWdl->drawPerMille / 10.0, 0, 'f', 1)
            .arg(afterWdl->blackWinPerMille / 10.0, 0, 'f', 1));
    }
    if (out.isMateContext) {
        parts.push_back(QStringLiteral("Mate context"));
    }
    const QString budgetLabel = primary.budgetKind == QStringLiteral("movetime_ms")
        ? QStringLiteral("%1ms").arg(primary.budgetValue)
        : QStringLiteral("d%1").arg(primary.depth > 0 ? primary.depth : primary.budgetValue);
    parts.push_back(QStringLiteral("budget %1").arg(budgetLabel));
    if (out.confidence == AnnotationConfidence::Uncertain) {
        parts.push_back(out.enginesDisagree
            ? QStringLiteral("Uncertain (engine disagreement)")
            : QStringLiteral("Uncertain (low search budget)"));
    }
    if (!altSummaries.isEmpty()) {
        parts.push_back(QStringLiteral("Alternatives: %1").arg(altSummaries.join(QStringLiteral("; "))));
    }
    out.summaryText = parts.join(QStringLiteral(" | "));
    return out;
}

// 1.4.4: Compute legal UCI searchmoves after applying move exclusions.
inline QStringList computeAllowedSearchMoves(const chess::Position& position, const QStringList& excludedMoves) {
    if (excludedMoves.isEmpty()) return {};
    QStringList normalizedExcluded;
    for (const auto& token : excludedMoves) {
        const auto cleaned = token.trimmed().toLower();
        if (!cleaned.isEmpty()) normalizedExcluded.push_back(cleaned);
    }
    if (normalizedExcluded.isEmpty()) return {};

    QStringList allowed;
    for (const auto& move : position.legalMoves()) {
        const auto uci = notation::formatUci(position, move);
        if (!uci) continue;
        const auto qUci = QString::fromStdString(*uci);
        if (!normalizedExcluded.contains(qUci.toLower())) {
            allowed.push_back(qUci);
        }
    }
    return allowed;
}

// 1.4.4: Build a clean standalone annotated PGN export without modifying original PGN.
struct ExportedPlyComment {
    std::size_t ply = 0;
    QString san;
    QString nag;
    QString comment;
};

inline QString buildExportedAnnotatedPgn(const QString& rootFen,
                                         const std::vector<ExportedPlyComment>& plies,
                                         const QString& engineSummary) {
    QString out;
    out += QStringLiteral("[Event \"ZelyraChess Analysis Export\"]\n");
    out += QStringLiteral("[Annotator \"%1\"]\n").arg(engineSummary.isEmpty() ? QStringLiteral("ZelyraChess") : engineSummary);
    if (!rootFen.isEmpty() && rootFen != QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")) {
        out += QStringLiteral("[SetUp \"1\"]\n");
        out += QStringLiteral("[FEN \"%1\"]\n").arg(rootFen);
    }
    out += QLatin1Char('\n');
    for (const auto& item : plies) {
        if (item.ply == 0) continue;
        const bool whiteMove = (item.ply % 2) == 1;
        const std::size_t moveNo = (item.ply + 1) / 2;
        if (whiteMove) {
            out += QStringLiteral("%1. ").arg(static_cast<qulonglong>(moveNo));
        }
        out += item.san;
        if (!item.nag.isEmpty()) {
            out += item.nag;
        }
        if (!item.comment.trimmed().isEmpty()) {
            auto safeComment = item.comment.trimmed();
            safeComment.replace(QLatin1Char('{'), QLatin1Char('('));
            safeComment.replace(QLatin1Char('}'), QLatin1Char(')'));
            out += QStringLiteral(" { %1 }").arg(safeComment);
        }
        out += QLatin1Char(' ');
    }
    out += QStringLiteral("*\n");
    return out;
}

} // namespace zelyrachess::analysis
