#pragma once

#include "core/chess/position.h"
#include "core/game/game.h"
#include "ui/board/captured_material_bar.h"
#include <QCoreApplication>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <string>

namespace zelyrachess::ui {

// Custom-painted visual White vs. Black balance / evaluation gauge bar
class AdvantageGaugeWidget final : public QWidget {
public:
    explicit AdvantageGaugeWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("positionAdvantageGauge"));
        setFixedHeight(28);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setBalance(double whiteShare01, const QString& centerText) {
        whiteShare_ = std::clamp(whiteShare01, 0.06, 0.94);
        centerText_ = centerText;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF r = QRectF(rect()).adjusted(1.0, 2.0, -1.0, -2.0);
        const qreal radius = 9.0;

        QPainterPath clip;
        clip.addRoundedRect(r, radius, radius);
        p.save();
        p.setClipPath(clip);

        // Resolve active theme accent (adapts automatically when user changes theme/accent color; defaults to Zelyra green)
        QColor accent;
        if (auto* app = QCoreApplication::instance()) {
            accent = app->property("zelyraActiveAccent").value<QColor>();
        }
        if (!accent.isValid()) {
            const QColor hl = palette().color(QPalette::Highlight);
            accent = (hl.isValid() && hl.saturation() > 25) ? hl : QColor(QStringLiteral("#287a50"));
        }
        // Derive harmonious deep theme-colored dark side (green in default theme — no blue slate!)
        QColor darkTop = accent.lightness() > 140 ? accent.darker(210) : accent.darker(145);
        QColor darkBottom = darkTop.darker(135);
        QColor lightTop = QColor::fromRgbF(
            0.96 * 0.94 + accent.redF() * 0.06,
            0.97 * 0.94 + accent.greenF() * 0.06,
            0.96 * 0.94 + accent.blueF() * 0.06);
        QColor lightBottom = QColor::fromRgbF(
            0.89 * 0.90 + accent.redF() * 0.10,
            0.91 * 0.90 + accent.greenF() * 0.10,
            0.89 * 0.90 + accent.blueF() * 0.10);

        // Dark side (Black) background in active theme tone
        QLinearGradient blackGrad(r.topLeft(), r.bottomLeft());
        blackGrad.setColorAt(0.0, darkTop);
        blackGrad.setColorAt(1.0, darkBottom);
        p.fillRect(r, blackGrad);

        // Light side (White) fill
        const qreal splitX = r.left() + r.width() * whiteShare_;
        QRectF whiteRect(r.left(), r.top(), splitX - r.left(), r.height());
        QLinearGradient whiteGrad(whiteRect.topLeft(), whiteRect.bottomLeft());
        whiteGrad.setColorAt(0.0, lightTop);
        whiteGrad.setColorAt(1.0, lightBottom);
        p.fillRect(whiteRect, whiteGrad);

        // Theme-accent divider at split position
        p.setPen(QPen(accent, 2.0));
        p.drawLine(QPointF(splitX, r.top()), QPointF(splitX, r.bottom()));

        // Subtle 50% equilibrium tick mark
        const qreal midX = r.center().x();
        QColor tickColor = accent;
        tickColor.setAlpha(150);
        p.setPen(QPen(tickColor, 1.0, Qt::DashLine));
        p.drawLine(QPointF(midX, r.top() + 3), QPointF(midX, r.bottom() - 3));

        p.restore();

        // Outer frame border in muted theme accent
        QColor borderCol = accent;
        borderCol.setAlpha(135);
        p.setPen(QPen(borderCol, 1.0));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r, radius, radius);

        // Centered crisp badge pill with score/balance text in deep theme tone
        if (!centerText_.isEmpty()) {
            QFont f = font();
            f.setBold(true);
            f.setPointSizeF(8.5);
            p.setFont(f);
            const QFontMetrics fm(f);
            const qreal pillW = std::min(r.width() - 12.0, static_cast<qreal>(fm.horizontalAdvance(centerText_)) + 18.0);
            const QRectF pill(r.center().x() - pillW / 2.0, r.top() + 3.0, pillW, r.height() - 6.0);
            p.setPen(Qt::NoPen);
            QColor pillBg = darkBottom.darker(125);
            pillBg.setAlpha(228);
            p.setBrush(pillBg);
            p.drawRoundedRect(pill, 7.0, 7.0);
            p.setPen(QColor(QStringLiteral("#f8fafc")));
            p.drawText(pill, Qt::AlignCenter, centerText_);
        }
    }

private:
    double whiteShare_ = 0.5;
    QString centerText_;
};

// Graphical, informative real-time Position Telemetry Card for the right sidebar
class PositionInsightCard final : public QFrame {
public:
    explicit PositionInsightCard(QWidget* parent = nullptr) : QFrame(parent) {
        setObjectName(QStringLiteral("positionInsightCard"));
        setFrameShape(QFrame::StyledPanel);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 10, 12, 10);
        root->setSpacing(8);

        // Header row: Opening pill + Game phase pill
        auto* headerRow = new QHBoxLayout();
        headerRow->setSpacing(6);
        openingBadge_ = new QLabel(QObject::tr("Starting Position"), this);
        openingBadge_->setObjectName(QStringLiteral("positionOpeningBadge"));
        openingBadge_->setWordWrap(true);
        phaseBadge_ = new QLabel(QObject::tr("Opening"), this);
        phaseBadge_->setObjectName(QStringLiteral("positionPhaseBadge"));
        phaseBadge_->setStyleSheet(QStringLiteral(
            "background: rgba(100, 116, 139, 0.16); border-radius: 7px; padding: 3px 8px; font-weight: 700; font-size: 8.5pt;"));
        headerRow->addWidget(openingBadge_, 1);
        headerRow->addWidget(phaseBadge_, 0, Qt::AlignTop);
        root->addLayout(headerRow);

        // Graphical White vs. Black balance gauge
        gauge_ = new AdvantageGaugeWidget(this);
        root->addWidget(gauge_);

        // 2x2 live telemetry KPI grid
        auto* grid = new QGridLayout();
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setSpacing(6);

        auto makeKpiTile = [&](const QString& objName, const QString& caption, QLabel*& valueOut) {
            auto* tile = new QFrame(this);
            tile->setObjectName(objName);
            tile->setStyleSheet(QStringLiteral(
                "QFrame#%1 { background: rgba(148, 163, 184, 0.09); border: 1px solid rgba(148, 163, 184, 0.25); border-radius: 8px; }").arg(objName));
            auto* lay = new QVBoxLayout(tile);
            lay->setContentsMargins(8, 5, 8, 5);
            lay->setSpacing(1);
            auto* cap = new QLabel(caption, tile);
            cap->setStyleSheet(QStringLiteral("font-size: 7.5pt; font-weight: 700; color: #64748b; text-transform: uppercase;"));
            valueOut = new QLabel(QStringLiteral("—"), tile);
            valueOut->setStyleSheet(QStringLiteral("font-size: 9.5pt; font-weight: 700;"));
            lay->addWidget(cap);
            lay->addWidget(valueOut);
            return tile;
        };

        grid->addWidget(makeKpiTile(QStringLiteral("kpiTurnTile"), QObject::tr("Turn & Status"), turnValue_), 0, 0);
        grid->addWidget(makeKpiTile(QStringLiteral("kpiMobilityTile"), QObject::tr("Mobility"), mobilityValue_), 0, 1);
        grid->addWidget(makeKpiTile(QStringLiteral("kpiMaterialTile"), QObject::tr("Material"), materialValue_), 1, 0);
        grid->addWidget(makeKpiTile(QStringLiteral("kpiCastlingTile"), QObject::tr("Castling"), castlingValue_), 1, 1);
        root->addLayout(grid);
    }

    void updateFromPosition(const chess::Position& pos,
                            const QString& openingText,
                            std::optional<double> engineEvalPawnsWhite = std::nullopt,
                            const QString& engineScoreLabel = {}) {
        const std::string fen = pos.toFen();
        const std::size_t sp1 = fen.find(' ');
        const std::string boardPart = (sp1 == std::string::npos) ? fen : fen.substr(0, sp1);

        int wMat = 0, bMat = 0, majorMinor = 0, totalPieces = 0;
        for (const char c : boardPart) {
            switch (c) {
                case 'Q': wMat += 9; ++majorMinor; ++totalPieces; break;
                case 'R': wMat += 5; ++majorMinor; ++totalPieces; break;
                case 'B': wMat += 3; ++majorMinor; ++totalPieces; break;
                case 'N': wMat += 3; ++majorMinor; ++totalPieces; break;
                case 'P': wMat += 1; ++totalPieces; break;
                case 'K': ++totalPieces; break;
                case 'q': bMat += 9; ++majorMinor; ++totalPieces; break;
                case 'r': bMat += 5; ++majorMinor; ++totalPieces; break;
                case 'b': bMat += 3; ++majorMinor; ++totalPieces; break;
                case 'n': bMat += 3; ++majorMinor; ++totalPieces; break;
                case 'p': bMat += 1; ++totalPieces; break;
                case 'k': ++totalPieces; break;
                default: break;
            }
        }

        // Opening badge
        const QString cleanOpening = openingText.trimmed();
        openingBadge_->setText(cleanOpening.isEmpty() ? QObject::tr("Starting Position") : cleanOpening);

        // Phase badge
        if (majorMinor <= 6) {
            phaseBadge_->setText(QObject::tr("Endgame · %1").arg(totalPieces));
        } else if (majorMinor >= 12 && totalPieces >= 28) {
            phaseBadge_->setText(QObject::tr("Opening · %1").arg(totalPieces));
        } else {
            phaseBadge_->setText(QObject::tr("Middlegame · %1").arg(totalPieces));
        }

        // Turn & status
        const auto legal = pos.legalMoves();
        const bool whiteToMove = (pos.sideToMove() == 'w');
        const bool inCheck = pos.inCheck(pos.sideToMove());
        QString turnStr = whiteToMove ? QObject::tr("● White") : QObject::tr("○ Black");
        if (legal.empty()) {
            turnStr = inCheck ? QObject::tr("Checkmate") : QObject::tr("Stalemate");
        } else if (inCheck) {
            turnStr += QStringLiteral(" · ") + QObject::tr("Check!");
        }
        turnValue_->setText(turnStr);

        // Mobility
        mobilityValue_->setText(QObject::tr("%1 legal moves").arg(static_cast<qulonglong>(legal.size())));

        // Material
        const int matDiff = wMat - bMat;
        QString matStr = QStringLiteral("%1 : %2").arg(wMat).arg(bMat);
        if (matDiff > 0) matStr += QStringLiteral(" (+%1 W)").arg(matDiff);
        else if (matDiff < 0) matStr += QStringLiteral(" (+%1 B)").arg(-matDiff);
        materialValue_->setText(matStr);

        // Castling rights from FEN field 3
        QString castling = QStringLiteral("—");
        const auto fenParts = QString::fromStdString(fen).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (fenParts.size() >= 3 && fenParts[2] != QStringLiteral("-")) {
            castling = fenParts[2];
        }
        castlingValue_->setText(castling);

        // Visual balance gauge (engine eval if available, otherwise material balance)
        if (engineEvalPawnsWhite.has_value()) {
            const double share = 1.0 / (1.0 + std::exp(-0.45 * (*engineEvalPawnsWhite)));
            gauge_->setBalance(share, engineScoreLabel.isEmpty()
                ? QString::asprintf("%+.2f", *engineEvalPawnsWhite)
                : engineScoreLabel);
        } else {
            const double share = 1.0 / (1.0 + std::exp(-0.32 * static_cast<double>(matDiff)));
            QString label = QObject::tr("Balanced (0)");
            if (matDiff > 0) label = QObject::tr("White +%1").arg(matDiff);
            else if (matDiff < 0) label = QObject::tr("Black +%1").arg(-matDiff);
            gauge_->setBalance(share, label);
        }
    }

    [[nodiscard]] QString phaseText() const { return phaseBadge_->text(); }
    [[nodiscard]] QString mobilityText() const { return mobilityValue_->text(); }
    [[nodiscard]] QString openingText() const { return openingBadge_->text(); }

private:
    QLabel* openingBadge_ = nullptr;
    QLabel* phaseBadge_ = nullptr;
    AdvantageGaugeWidget* gauge_ = nullptr;
    QLabel* turnValue_ = nullptr;
    QLabel* mobilityValue_ = nullptr;
    QLabel* materialValue_ = nullptr;
    QLabel* castlingValue_ = nullptr;
};

} // namespace zelyrachess::ui
