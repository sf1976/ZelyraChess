#pragma once

#include "core/game/game.h"
#include "ui/board/board.h"
#include "ui/board/game_accuracy_report.h"

#include <QDate>
#include <QFont>
#include <QObject>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QPixmap>
#include <QString>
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
    const GameAccuracySummary* accuracy = nullptr) {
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

    // Collect mainline SANs
    std::vector<QString> sans;
    auto children = game.childrenOf(0);
    while (!children.empty()) {
        const std::size_t node = children.front();
        const auto san = game.sanAt(node);
        sans.push_back(san ? QString::fromStdString(*san) : QStringLiteral("?"));
        children = game.childrenOf(node);
    }

    p.setPen(QColor(15, 23, 42));
    QFont moveFont(QStringLiteral("Sans"), 10);
    p.setFont(moveFont);
    const int rowH = 66;
    const int colW = contentW / 2;
    int col = 0;

    for (std::size_t i = 0; i < sans.size(); i += 2) {
        if (y + rowH > pageH - margin) {
            if (col == 0) {
                col = 1;
                y = margin + 120;
            } else {
                writer.newPage();
                col = 0;
                y = margin;
            }
        }
        const int moveNum = static_cast<int>(i / 2) + 1;
        const QString wMove = sans[i];
        const QString bMove = (i + 1 < sans.size()) ? sans[i + 1] : QString();
        const QString line = QStringLiteral("%1.  %2   %3").arg(moveNum, 3).arg(wMove, -9).arg(bMove);
        p.drawText(QRect(margin + col * colW, y, colW - 20, rowH), Qt::AlignLeft | Qt::AlignVCenter, line);
        y += rowH;
    }

    p.end();
    return true;
}

} // namespace zelyrachess::ui
