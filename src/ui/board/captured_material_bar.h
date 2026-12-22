#pragma once

#include "core/chess/position.h"
#include "ui/themes/board_appearance.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>
#include <QWidget>
#include <algorithm>
#include <array>
#include <vector>

namespace zelyrachess::ui {

struct CapturedMaterialSnapshot {
    // Pieces captured BY White (i.e. missing Black pieces: 'q', 'r', 'b', 'n', 'p')
    std::vector<char> capturedByWhite;
    // Pieces captured BY Black (i.e. missing White pieces: 'Q', 'R', 'B', 'N', 'P')
    std::vector<char> capturedByBlack;
    int whiteAdvantage = 0; // Positive = White ahead, negative = Black ahead
};

inline CapturedMaterialSnapshot computeCapturedMaterial(const chess::Position& pos) {
    // Parse piece placement field of FEN (first space-delimited field)
    const std::string fen = pos.toFen();
    const std::size_t spacePos = fen.find(' ');
    const std::string boardPart = (spacePos == std::string::npos) ? fen : fen.substr(0, spacePos);

    int wQ = 0, wR = 0, wB = 0, wN = 0, wP = 0;
    int bQ = 0, bR = 0, bB = 0, bN = 0, bP = 0;
    for (const char c : boardPart) {
        switch (c) {
            case 'Q': ++wQ; break;
            case 'R': ++wR; break;
            case 'B': ++wB; break;
            case 'N': ++wN; break;
            case 'P': ++wP; break;
            case 'q': ++bQ; break;
            case 'r': ++bR; break;
            case 'b': ++bB; break;
            case 'n': ++bN; break;
            case 'p': ++bP; break;
            default: break;
        }
    }

    CapturedMaterialSnapshot snap;
    auto pushN = [](std::vector<char>& vec, char piece, int count) {
        for (int i = 0; i < count; ++i) vec.push_back(piece);
    };

    // Missing Black pieces = captured by White (ordered Q, R, B, N, P)
    pushN(snap.capturedByWhite, 'q', std::max(0, 1 - bQ));
    pushN(snap.capturedByWhite, 'r', std::max(0, 2 - bR));
    pushN(snap.capturedByWhite, 'b', std::max(0, 2 - bB));
    pushN(snap.capturedByWhite, 'n', std::max(0, 2 - bN));
    pushN(snap.capturedByWhite, 'p', std::max(0, 8 - bP));

    // Missing White pieces = captured by Black (ordered Q, R, B, N, P)
    pushN(snap.capturedByBlack, 'Q', std::max(0, 1 - wQ));
    pushN(snap.capturedByBlack, 'R', std::max(0, 2 - wR));
    pushN(snap.capturedByBlack, 'B', std::max(0, 2 - wB));
    pushN(snap.capturedByBlack, 'N', std::max(0, 2 - wN));
    pushN(snap.capturedByBlack, 'P', std::max(0, 8 - wP));

    const int whiteVal = wQ * 9 + wR * 5 + wB * 3 + wN * 3 + wP;
    const int blackVal = bQ * 9 + bR * 5 + bB * 3 + bN * 3 + bP;
    snap.whiteAdvantage = whiteVal - blackVal;
    return snap;
}

class CapturedMaterialBar final : public QWidget {
public:
    static constexpr int kBarHeight = 44;
    static constexpr int kPieceIconSize = 32;

    explicit CapturedMaterialBar(const QString& objectName, QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(objectName);
        setFixedHeight(kBarHeight);
        layout_ = new QHBoxLayout(this);
        layout_->setContentsMargins(10, 4, 10, 4);
        layout_->setSpacing(8);

        sideLabel_ = new QLabel(this);
        sideLabel_->setObjectName(objectName + QStringLiteral("SideLabel"));
        sideLabel_->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 12pt; opacity: 0.92;"));
        layout_->addWidget(sideLabel_);

        piecesContainer_ = new QWidget(this);
        piecesLayout_ = new QHBoxLayout(piecesContainer_);
        piecesLayout_->setContentsMargins(6, 0, 6, 0);
        piecesLayout_->setSpacing(2);
        layout_->addWidget(piecesContainer_);

        advantageLabel_ = new QLabel(this);
        advantageLabel_->setObjectName(objectName + QStringLiteral("Advantage"));
        advantageLabel_->setStyleSheet(QStringLiteral(
            "background: #247a63; color: #ffffff; border-radius: 11px; padding: 2px 9px; font-weight: 700; font-size: 11pt;"));
        advantageLabel_->hide();
        layout_->addWidget(advantageLabel_);

        layout_->addStretch(1);
    }

    void updateDisplay(bool isWhiteCapturer,
                       const std::vector<char>& capturedPieces,
                       int advantageForSide,
                       PieceSet pieceSet,
                       const QString& playerName = {}) {
        const QString cleanName = playerName.trimmed();
        const bool hasName = !cleanName.isEmpty() && cleanName != QStringLiteral("?");
        if (hasName) {
            sideLabel_->setText(QStringLiteral("%1 %2").arg(
                isWhiteCapturer ? QStringLiteral("●") : QStringLiteral("○"),
                cleanName));
        } else {
            sideLabel_->setText(isWhiteCapturer ? QObject::tr("● White") : QObject::tr("○ Black"));
        }
        sideLabel_->setToolTip(isWhiteCapturer
            ? QObject::tr("Material captured by White")
            : QObject::tr("Material captured by Black"));

        // Rebuild piece icons only when changed
        if (lastPieces_ != capturedPieces || lastPieceSet_ != pieceSet) {
            lastPieces_ = capturedPieces;
            lastPieceSet_ = pieceSet;
            while (QLayoutItem* item = piecesLayout_->takeAt(0)) {
                delete item->widget();
                delete item;
            }
            if (capturedPieces.empty()) {
                auto* dash = new QLabel(QStringLiteral("—"), piecesContainer_);
                dash->setStyleSheet(QStringLiteral("color: #6b7280; font-size: 12pt;"));
                piecesLayout_->addWidget(dash);
            } else {
                char prev = '\0';
                for (const char piece : capturedPieces) {
                    if (prev != '\0' && prev != piece) {
                        piecesLayout_->addSpacing(8);
                    }
                    auto* iconLabel = new QLabel(piecesContainer_);
                    iconLabel->setFixedSize(kPieceIconSize, kPieceIconSize);
                    iconLabel->setPixmap(renderPiecePixmap(pieceSet, piece, kPieceIconSize));
                    piecesLayout_->addWidget(iconLabel);
                    prev = piece;
                }
            }
        }

        if (advantageForSide > 0) {
            advantageLabel_->setText(QStringLiteral("+%1").arg(advantageForSide));
            advantageLabel_->show();
        } else {
            advantageLabel_->hide();
        }
    }

    [[nodiscard]] int capturedCount() const { return static_cast<int>(lastPieces_.size()); }
    [[nodiscard]] QString advantageText() const { return !advantageLabel_->isHidden() ? advantageLabel_->text() : QString(); }
    [[nodiscard]] int pieceIconSize() const { return kPieceIconSize; }

private:
    static QPixmap renderPiecePixmap(PieceSet pieceSet, char piece, int logicalSize) {
        const qreal dpr = 2.0;
        QPixmap pm(static_cast<int>(logicalSize * dpr), static_cast<int>(logicalSize * dpr));
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QSvgRenderer renderer(pieceResource(pieceSet, piece));
        if (renderer.isValid()) {
            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing, true);
            renderer.render(&p, QRectF(0, 0, logicalSize, logicalSize));
        }
        return pm;
    }

    QHBoxLayout* layout_ = nullptr;
    QLabel* sideLabel_ = nullptr;
    QWidget* piecesContainer_ = nullptr;
    QHBoxLayout* piecesLayout_ = nullptr;
    QLabel* advantageLabel_ = nullptr;
    std::vector<char> lastPieces_;
    PieceSet lastPieceSet_ = PieceSet::ZelyraChess;
};

} // namespace zelyrachess::ui
