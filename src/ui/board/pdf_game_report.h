#pragma once

#include "core/game/game.h"
#include "ui/board/board.h"
#include "ui/board/game_accuracy_report.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QFont>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QPixmap>
#include <QSaveFile>
#include <QString>
#include <unordered_map>
#include <vector>

namespace zelyrachess::ui {

[[nodiscard]] inline bool exportGamePdfReport(
    const QString& pdfPath,
    const QString& title,
    const QString& openingText,
    const QString& resultText,
    const game::Game& game,
    ::Board* boardWidget,
    QWidget* graphWidget,
    const GameAccuracySummary* accuracy = nullptr,
    const std::unordered_map<std::size_t, QString>* moveNotes = nullptr) {
    if (pdfPath.trimmed().isEmpty()) return false;

    QPdfWriter writer(pdfPath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Portrait);
    writer.setResolution(300);
    writer.setTitle(title.isEmpty() ? QObject::tr("ZelyraChess Game Report") : title);

    QPainter p(&writer);
    if (!p.isActive()) return false;
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const int pageW = writer.width();
    const int pageH = writer.height();
    const int margin = 150;
    const int contentW = pageW - 2 * margin;
    int y = margin;

    // Header banner
    p.fillRect(QRect(margin, y, contentW, 220), QColor(15, 23, 42));
    p.setPen(Qt::white);
    QFont titleFont(QStringLiteral("Sans"), 18, QFont::Bold);
    p.setFont(titleFont);
    p.drawText(QRect(margin + 36, y + 26, contentW - 72, 90), Qt::AlignLeft | Qt::AlignVCenter,
               title.isEmpty() ? QObject::tr("ZelyraChess — Game Analysis Report") : title);

    QFont subFont(QStringLiteral("Sans"), 10);
    p.setFont(subFont);
    p.setPen(QColor(203, 213, 225));
    const QString metaLine = QStringLiteral("%1  •  %2  •  %3")
                                 .arg(openingText.isEmpty() ? QObject::tr("Opening: —") : openingText,
                                      resultText.isEmpty() ? QStringLiteral("*") : resultText,
                                      QDate::currentDate().toString(Qt::ISODate));
    p.drawText(QRect(margin + 36, y + 120, contentW - 72, 70), Qt::AlignLeft | Qt::AlignVCenter, metaLine);
    y += 270;

    // Board snapshot + optional +5/-5 evaluation graph side-by-side
    const int diagramSize = 900;
    if (boardWidget) {
        const QPixmap boardPix = boardWidget->grab();
        if (!boardPix.isNull()) {
            const QPixmap scaled = boardPix.scaled(diagramSize, diagramSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            p.drawPixmap(margin, y, scaled);
        }
    }
    if (graphWidget && graphWidget->width() > 40 && graphWidget->height() > 40) {
        const QPixmap graphPix = graphWidget->grab();
        if (!graphPix.isNull()) {
            const int gx = margin + diagramSize + 60;
            const int gw = contentW - diagramSize - 60;
            if (gw > 300) {
                p.setPen(QColor(30, 41, 59));
                p.setFont(QFont(QStringLiteral("Sans"), 11, QFont::Bold));
                p.drawText(QRect(gx, y, gw, 70), Qt::AlignLeft | Qt::AlignVCenter, QObject::tr("Evaluation Graph (+5 / −5)"));
                const QPixmap scaledG = graphPix.scaled(gw, diagramSize - 90, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                p.drawPixmap(gx, y + 80, scaledG);
            }
        }
    }
    y += diagramSize + 60;

    // Optional Accuracy & ACPL summary table
    if (accuracy && accuracy->hasData()) {
        p.setPen(QColor(15, 118, 110));
        p.setFont(QFont(QStringLiteral("Sans"), 12, QFont::Bold));
        p.drawText(QRect(margin, y, contentW, 70), Qt::AlignLeft | Qt::AlignVCenter,
                   QObject::tr("Engine Accuracy & Mistake Summary"));
        y += 75;

        const int boxH = 195;
        p.fillRect(QRect(margin, y, contentW, boxH), QColor(241, 245, 249));
        p.setPen(QPen(QColor(203, 213, 225), 3));
        p.drawRect(QRect(margin, y, contentW, boxH));

        p.setFont(QFont(QStringLiteral("Sans"), 10, QFont::Bold));
        p.setPen(QColor(15, 23, 42));
        const QString hdr = QStringLiteral("%1          %2      ACPL     ✓     ?!     ?     ??")
                                .arg(QObject::tr("Side"), -10)
                                .arg(QObject::tr("Accuracy"), -10);
        p.drawText(QRect(margin + 30, y + 12, contentW - 60, 52), Qt::AlignLeft | Qt::AlignVCenter, hdr);

        p.setFont(QFont(QStringLiteral("Sans"), 10));
        auto fmtRow = [](const QString& label, const SideAccuracyStats& st) {
            return QStringLiteral("%1   %2%    %3    %4    %5    %6    %7")
                .arg(label, -10)
                .arg(st.accuracyPercent, 5, 'f', 1)
                .arg(st.acpl, 5, 'f', 1)
                .arg(st.goodOrBest, 4)
                .arg(st.inaccuracies, 4)
                .arg(st.mistakes, 4)
                .arg(st.blunders, 4);
        };
        p.drawText(QRect(margin + 30, y + 72, contentW - 60, 52), Qt::AlignLeft | Qt::AlignVCenter,
                   fmtRow(QObject::tr("White"), accuracy->white));
        p.drawText(QRect(margin + 30, y + 128, contentW - 60, 52), Qt::AlignLeft | Qt::AlignVCenter,
                   fmtRow(QObject::tr("Black"), accuracy->black));
        y += boxH + 50;
    }

    // Moves header
    p.setPen(QColor(15, 118, 110));
    p.setFont(QFont(QStringLiteral("Sans"), 13, QFont::Bold));
    p.drawText(QRect(margin, y, contentW, 80), Qt::AlignLeft | Qt::AlignVCenter, QObject::tr("Moves & Comments"));
    y += 85;
    p.setPen(QPen(QColor(203, 213, 225), 3));
    p.drawLine(margin, y, margin + contentW, y);
    y += 40;

    // Collect mainline SANs + node IDs (for move notes)
    struct MainlinePly {
        std::size_t nodeId = 0;
        QString san;
    };
    std::vector<MainlinePly> plies;
    auto children = game.childrenOf(0);
    while (!children.empty()) {
        const std::size_t node = children.front();
        const auto san = game.sanAt(node);
        plies.push_back({node, san ? QString::fromStdString(*san) : QStringLiteral("?")});
        children = game.childrenOf(node);
    }

    p.setPen(QColor(15, 23, 42));
    QFont moveFont(QStringLiteral("Sans"), 10);
    QFont noteFont(QStringLiteral("Sans"), 8);
    noteFont.setItalic(true);
    p.setFont(moveFont);
    const int rowH = 66;
    const int colW = contentW / 2;
    int col = 0;

    auto ensureSpace = [&](int neededH) {
        if (y + neededH > pageH - margin) {
            if (col == 0) {
                col = 1;
                y = margin + 120;
            } else {
                writer.newPage();
                col = 0;
                y = margin;
            }
        }
    };

    for (std::size_t i = 0; i < plies.size(); i += 2) {
        ensureSpace(rowH);
        const int moveNum = static_cast<int>(i / 2) + 1;
        const QString wMove = plies[i].san;
        const QString bMove = (i + 1 < plies.size()) ? plies[i + 1].san : QString();
        const QString line = QStringLiteral("%1.  %2   %3").arg(moveNum, 3).arg(wMove, -9).arg(bMove);
        p.setFont(moveFont);
        p.setPen(QColor(15, 23, 42));
        p.drawText(QRect(margin + col * colW, y, colW - 20, rowH), Qt::AlignLeft | Qt::AlignVCenter, line);
        y += rowH;

        if (moveNotes) {
            auto printNote = [&](std::size_t nodeId, const QString& prefix) {
                const auto it = moveNotes->find(nodeId);
                if (it == moveNotes->end() || it->second.trimmed().isEmpty()) return;
                ensureSpace(58);
                p.setFont(noteFont);
                p.setPen(QColor(71, 85, 105));
                p.drawText(QRect(margin + col * colW + 40, y, colW - 60, 54),
                           Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                           QStringLiteral("%1: %2").arg(prefix, it->second.trimmed()));
                y += 56;
            };
            printNote(plies[i].nodeId, wMove);
            if (i + 1 < plies.size()) printNote(plies[i + 1].nodeId, bMove);
        }
    }

    p.end();
    return true;
}

[[nodiscard]] inline bool exportGameHtmlReport(
    const QString& htmlPath,
    const QString& title,
    const QString& whitePlayer,
    const QString& blackPlayer,
    const QString& openingText,
    const QString& resultText,
    const game::Game& game,
    const GameAccuracySummary* accuracy = nullptr,
    const std::unordered_map<std::size_t, QString>* moveNotes = nullptr,
    const QString& engineProvenance = {}) {
    if (htmlPath.trimmed().isEmpty()) return false;

    struct MainlinePly {
        std::size_t nodeId = 0;
        QString san;
    };
    std::vector<MainlinePly> plies;
    auto children = game.childrenOf(0);
    while (!children.empty()) {
        const std::size_t node = children.front();
        const auto san = game.sanAt(node);
        plies.push_back({node, san ? QString::fromStdString(*san) : QStringLiteral("?")});
        children = game.childrenOf(node);
    }

    const QString safeTitle = (title.isEmpty() ? QObject::tr("ZelyraChess — Game Analysis Report") : title).toHtmlEscaped();
    const QString safeWhite = (whitePlayer.trimmed().isEmpty() ? QObject::tr("White") : whitePlayer.trimmed()).toHtmlEscaped();
    const QString safeBlack = (blackPlayer.trimmed().isEmpty() ? QObject::tr("Black") : blackPlayer.trimmed()).toHtmlEscaped();
    const QString safeOpening = (openingText.trimmed().isEmpty() ? QStringLiteral("—") : openingText.trimmed()).toHtmlEscaped();
    const QString safeResult = (resultText.trimmed().isEmpty() ? QStringLiteral("*") : resultText.trimmed()).toHtmlEscaped();
    const QString generatedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    const QString appVersion = QCoreApplication::applicationVersion().isEmpty()
        ? QStringLiteral("2.6.0")
        : QCoreApplication::applicationVersion();
    const QString currentFen = QString::fromStdString(game.position().toFen()).toHtmlEscaped();

    QString html;
    html.reserve(8192);
    html += QStringLiteral(
        "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
        "<title>%1</title>\n"
        "<style>\n"
        "body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;max-width:920px;margin:24px auto;padding:0 16px;color:#0f172a;background:#f8fafc;line-height:1.5}\n"
        "header{background:#0f172a;color:#fff;padding:20px 24px;border-radius:10px;margin-bottom:20px}\n"
        "header h1{margin:0 0 6px;font-size:1.45rem}\n"
        "header .meta{color:#cbd5e1;font-size:.92rem}\n"
        "section{background:#fff;border:1px solid #e2e8f0;border-radius:10px;padding:16px 20px;margin-bottom:16px}\n"
        "h2{margin:0 0 12px;font-size:1.1rem;color:#0f766e}\n"
        "table{width:100%;border-collapse:collapse;font-size:.95rem}\n"
        "th,td{text-align:left;padding:6px 10px;border-bottom:1px solid #e2e8f0}\n"
        "th{background:#f1f5f9;font-weight:700}\n"
        ".note{color:#475569;font-style:italic;font-size:.88rem}\n"
        ".fen{font-family:monospace;font-size:.86rem;background:#f1f5f9;padding:6px 10px;border-radius:6px;word-break:break-all}\n"
        "footer{color:#64748b;font-size:.82rem;margin-top:16px;text-align:center}\n"
        "@media print{body{background:#fff;margin:0}section{break-inside:avoid}}\n"
        "</style>\n</head>\n<body>\n").arg(safeTitle);

    html += QStringLiteral("<header><h1>%1</h1><div class=\"meta\">%2 vs. %3 &bull; %4 &bull; %5</div></header>\n")
                .arg(safeTitle, safeWhite, safeBlack, safeOpening, safeResult);

    if (accuracy && accuracy->hasData()) {
        html += QStringLiteral("<section><h2>%1</h2><table><thead><tr>"
                               "<th>%2</th><th>%3</th><th>ACPL</th><th>&#10003;</th><th>?!</th><th>?</th><th>&#63;&#63;</th>"
                               "</tr></thead><tbody>\n")
                    .arg(QObject::tr("Engine Accuracy & Mistake Summary").toHtmlEscaped(),
                         QObject::tr("Side").toHtmlEscaped(),
                         QObject::tr("Accuracy").toHtmlEscaped());
        auto addRow = [&](const QString& label, const SideAccuracyStats& st) {
            html += QStringLiteral("<tr><td>%1</td><td>%2%</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td></tr>\n")
                        .arg(label.toHtmlEscaped())
                        .arg(st.accuracyPercent, 0, 'f', 1)
                        .arg(st.acpl, 0, 'f', 1)
                        .arg(st.goodOrBest)
                        .arg(st.inaccuracies)
                        .arg(st.mistakes)
                        .arg(st.blunders);
        };
        addRow(QObject::tr("White"), accuracy->white);
        addRow(QObject::tr("Black"), accuracy->black);
        html += QStringLiteral("</tbody></table><p class=\"note\">%1</p></section>\n")
                    .arg(QObject::tr("Note: Accuracy and ACPL depend on engine version, search depth, and settings.").toHtmlEscaped());
    }

    html += QStringLiteral("<section><h2>%1</h2><table><thead><tr><th>#</th><th>%2</th><th>%3</th><th>%4</th></tr></thead><tbody>\n")
                .arg(QObject::tr("Moves & Comments").toHtmlEscaped(),
                     QObject::tr("White").toHtmlEscaped(),
                     QObject::tr("Black").toHtmlEscaped(),
                     QObject::tr("Notes").toHtmlEscaped());
    for (std::size_t i = 0; i < plies.size(); i += 2) {
        const int moveNum = static_cast<int>(i / 2) + 1;
        const QString wSan = plies[i].san.toHtmlEscaped();
        const QString bSan = (i + 1 < plies.size()) ? plies[i + 1].san.toHtmlEscaped() : QString();
        QStringList notes;
        if (moveNotes) {
            if (const auto it = moveNotes->find(plies[i].nodeId); it != moveNotes->end() && !it->second.trimmed().isEmpty())
                notes.push_back(QStringLiteral("%1: %2").arg(plies[i].san, it->second.trimmed()).toHtmlEscaped());
            if (i + 1 < plies.size()) {
                if (const auto it = moveNotes->find(plies[i + 1].nodeId); it != moveNotes->end() && !it->second.trimmed().isEmpty())
                    notes.push_back(QStringLiteral("%1: %2").arg(plies[i + 1].san, it->second.trimmed()).toHtmlEscaped());
            }
        }
        html += QStringLiteral("<tr><td>%1.</td><td>%2</td><td>%3</td><td class=\"note\">%4</td></tr>\n")
                    .arg(moveNum)
                    .arg(wSan, bSan, notes.join(QStringLiteral("<br>")));
    }
    html += QStringLiteral("</tbody></table></section>\n");

    html += QStringLiteral("<section><h2>%1</h2><div class=\"fen\">%2</div></section>\n")
                .arg(QObject::tr("Current Position (FEN)").toHtmlEscaped(), currentFen);

    QString provenance = QStringLiteral("ZelyraChess %1 &bull; %2").arg(appVersion.toHtmlEscaped(), generatedAt.toHtmlEscaped());
    if (!engineProvenance.trimmed().isEmpty()) {
        provenance += QStringLiteral(" &bull; %1: %2")
                          .arg(QObject::tr("Engine").toHtmlEscaped(), engineProvenance.trimmed().toHtmlEscaped());
    }
    html += QStringLiteral("<footer>%1</footer>\n</body>\n</html>\n").arg(provenance);

    QSaveFile file(htmlPath);
    const QByteArray bytes = html.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        return false;
    }
    return true;
}

[[nodiscard]] inline bool exportGameJsonReport(
    const QString& jsonPath,
    const QString& title,
    const QString& whitePlayer,
    const QString& blackPlayer,
    const QString& openingText,
    const QString& resultText,
    const game::Game& game,
    const GameAccuracySummary* accuracy = nullptr,
    const std::unordered_map<std::size_t, QString>* moveNotes = nullptr,
    const QString& engineProvenance = {}) {
    if (jsonPath.trimmed().isEmpty()) return false;

    QJsonObject root;
    root.insert(QStringLiteral("schema"), QStringLiteral("zelyrachess-game-report/v1"));
    root.insert(QStringLiteral("title"), title.isEmpty() ? QObject::tr("ZelyraChess — Game Analysis Report") : title);

    QJsonObject provenance;
    provenance.insert(QStringLiteral("application"), QStringLiteral("ZelyraChess"));
    provenance.insert(QStringLiteral("version"), QCoreApplication::applicationVersion().isEmpty()
        ? QStringLiteral("2.6.0")
        : QCoreApplication::applicationVersion());
    provenance.insert(QStringLiteral("generatedAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!engineProvenance.trimmed().isEmpty()) {
        provenance.insert(QStringLiteral("engine"), engineProvenance.trimmed());
    }
    root.insert(QStringLiteral("provenance"), provenance);

    QJsonObject meta;
    meta.insert(QStringLiteral("white"), whitePlayer.trimmed().isEmpty() ? QStringLiteral("White") : whitePlayer.trimmed());
    meta.insert(QStringLiteral("black"), blackPlayer.trimmed().isEmpty() ? QStringLiteral("Black") : blackPlayer.trimmed());
    meta.insert(QStringLiteral("opening"), openingText.trimmed());
    meta.insert(QStringLiteral("result"), resultText.trimmed().isEmpty() ? QStringLiteral("*") : resultText.trimmed());
    meta.insert(QStringLiteral("currentFen"), QString::fromStdString(game.position().toFen()));
    if (const auto initialPos = game.positionAt(0)) {
        meta.insert(QStringLiteral("initialFen"), QString::fromStdString(initialPos->toFen()));
    }
    root.insert(QStringLiteral("game"), meta);

    if (accuracy && accuracy->hasData()) {
        auto sideObj = [](const SideAccuracyStats& st) {
            QJsonObject obj;
            obj.insert(QStringLiteral("accuracyPercent"), st.accuracyPercent);
            obj.insert(QStringLiteral("acpl"), st.acpl);
            obj.insert(QStringLiteral("goodOrBest"), st.goodOrBest);
            obj.insert(QStringLiteral("inaccuracies"), st.inaccuracies);
            obj.insert(QStringLiteral("mistakes"), st.mistakes);
            obj.insert(QStringLiteral("blunders"), st.blunders);
            return obj;
        };
        QJsonObject accObj;
        accObj.insert(QStringLiteral("white"), sideObj(accuracy->white));
        accObj.insert(QStringLiteral("black"), sideObj(accuracy->black));
        accObj.insert(QStringLiteral("note"), QStringLiteral("Engine-dependent estimate; varies with engine version and search budget."));
        root.insert(QStringLiteral("accuracy"), accObj);
    }

    QJsonArray movesArray;
    auto children = game.childrenOf(0);
    int plyIndex = 0;
    while (!children.empty()) {
        const std::size_t node = children.front();
        ++plyIndex;
        QJsonObject moveObj;
        moveObj.insert(QStringLiteral("ply"), plyIndex);
        moveObj.insert(QStringLiteral("moveNumber"), (plyIndex + 1) / 2);
        moveObj.insert(QStringLiteral("side"), (plyIndex % 2 == 1) ? QStringLiteral("white") : QStringLiteral("black"));
        if (const auto san = game.sanAt(node)) {
            moveObj.insert(QStringLiteral("san"), QString::fromStdString(*san));
        }
        if (const auto pos = game.positionAt(node)) {
            moveObj.insert(QStringLiteral("fen"), QString::fromStdString(pos->toFen()));
        }
        if (moveNotes) {
            if (const auto it = moveNotes->find(node); it != moveNotes->end() && !it->second.trimmed().isEmpty()) {
                moveObj.insert(QStringLiteral("note"), it->second.trimmed());
            }
        }
        movesArray.push_back(moveObj);
        children = game.childrenOf(node);
    }
    root.insert(QStringLiteral("moves"), movesArray);
    root.insert(QStringLiteral("plyCount"), movesArray.size());

    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    QSaveFile file(jsonPath);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        return false;
    }
    return true;
}

} // namespace zelyrachess::ui
