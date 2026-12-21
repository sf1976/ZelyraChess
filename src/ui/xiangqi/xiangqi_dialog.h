#pragma once

#include "xiangqi/xiangqi_engine.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>

namespace zelyrachess::ui {

class XiangqiBoardWidget : public QWidget {
public:
    explicit XiangqiBoardWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(420, 470);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setPosition(const xiangqi::Position& pos) {
        position_ = pos;
        selected_.reset();
        legalTargets_.clear();
        update();
    }
    void setLastMove(std::optional<xiangqi::Move> m) { lastMove_ = m; update(); }
    void setFlipped(bool flipped) { flipped_ = flipped; update(); }
    void setTraditionalLabels(bool trad) { traditional_ = trad; update(); }
    void setInputAllowed(bool allowed) { inputAllowed_ = allowed; if (!allowed) { selected_.reset(); legalTargets_.clear(); } update(); }
    void setMoveHandler(std::function<void(xiangqi::Move)> handler) { onMove_ = std::move(handler); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int margin = 34;
        const double cellW = static_cast<double>(width() - 2 * margin) / (xiangqi::kCols - 1);
        const double cellH = static_cast<double>(height() - 2 * margin) / (xiangqi::kRows - 1);
        const double cell = std::max(24.0, std::min(cellW, cellH));
        const double boardW = cell * (xiangqi::kCols - 1);
        const double boardH = cell * (xiangqi::kRows - 1);
        const double ox = (width() - boardW) * 0.5;
        const double oy = (height() - boardH) * 0.5;
        ox_ = ox; oy_ = oy; cell_ = cell;

        auto pt = [&](int r, int c) -> QPointF {
            const int dr = flipped_ ? (xiangqi::kRows - 1 - r) : r;
            const int dc = flipped_ ? (xiangqi::kCols - 1 - c) : c;
            return QPointF(ox + dc * cell, oy + dr * cell);
        };

        // Warm wood board background
        const QRectF frame(ox - cell * 0.55, oy - cell * 0.55, boardW + cell * 1.1, boardH + cell * 1.1);
        p.setPen(QPen(QColor("#5b3a1f"), 2.5));
        p.setBrush(QColor("#e9c78f"));
        p.drawRoundedRect(frame, 10, 10);

        // Grid lines
        p.setPen(QPen(QColor("#4e341e"), 1.5));
        for (int r = 0; r < xiangqi::kRows; ++r) {
            p.drawLine(pt(r, 0), pt(r, xiangqi::kCols - 1));
        }
        for (int c = 0; c < xiangqi::kCols; ++c) {
            if (c == 0 || c == xiangqi::kCols - 1) {
                p.drawLine(pt(0, c), pt(xiangqi::kRows - 1, c));
            } else {
                p.drawLine(pt(0, c), pt(4, c));
                p.drawLine(pt(5, c), pt(9, c));
            }
        }

        // Palaces (3x3 diagonals)
        p.drawLine(pt(0, 3), pt(2, 5));
        p.drawLine(pt(0, 5), pt(2, 3));
        p.drawLine(pt(7, 3), pt(9, 5));
        p.drawLine(pt(7, 5), pt(9, 3));

        // River text (楚河 漢界)
        const QPointF riverLeft = pt(4, 0);
        const QPointF riverRight = pt(5, 8);
        const QRectF riverRect(
            std::min(riverLeft.x(), riverRight.x()),
            std::min(riverLeft.y(), riverRight.y()),
            std::abs(riverRight.x() - riverLeft.x()),
            std::abs(riverRight.y() - riverLeft.y()));
        QFont riverFont(QStringLiteral("Noto Serif"), std::max(11, static_cast<int>(cell * 0.34)), QFont::Bold);
        p.setFont(riverFont);
        p.setPen(QColor("#6b4628"));
        p.drawText(riverRect, Qt::AlignCenter,
                   traditional_ ? QStringLiteral("楚  河       漢  界") : QStringLiteral("R I V E R   ·   楚 河 漢 界"));

        // Last move highlight
        if (lastMove_) {
            p.setPen(QPen(QColor(217, 119, 6, 200), 2.5));
            p.setBrush(QColor(251, 191, 36, 75));
            const double rad = cell * 0.44;
            p.drawEllipse(pt(lastMove_->fromRow, lastMove_->fromCol), rad, rad);
            p.drawEllipse(pt(lastMove_->toRow, lastMove_->toCol), rad, rad);
        }

        // Selected piece & legal target dots
        if (selected_) {
            p.setPen(QPen(QColor(15, 118, 110), 3.0));
            p.setBrush(QColor(15, 118, 110, 55));
            p.drawEllipse(pt(selected_->first, selected_->second), cell * 0.45, cell * 0.45);
            for (const auto& m : legalTargets_) {
                const bool isCap = !position_.at(m.toRow, m.toCol).empty();
                p.setPen(isCap ? QPen(QColor(185, 28, 28), 2.5) : Qt::NoPen);
                p.setBrush(isCap ? QColor(185, 28, 28, 70) : QColor(15, 118, 110, 155));
                p.drawEllipse(pt(m.toRow, m.toCol), isCap ? cell * 0.44 : cell * 0.14, isCap ? cell * 0.44 : cell * 0.14);
            }
        }

        // Pieces
        QFont pieceFont(QStringLiteral("Noto Sans"), std::max(10, static_cast<int>(cell * 0.38)), QFont::Bold);
        p.setFont(pieceFont);
        const double pieceRad = cell * 0.42;
        for (int r = 0; r < xiangqi::kRows; ++r) {
            for (int c = 0; c < xiangqi::kCols; ++c) {
                const auto piece = position_.at(r, c);
                if (piece.empty()) continue;
                const QPointF center = pt(r, c);
                const bool isRed = (piece.side == xiangqi::Side::Red);
                const QColor ink = isRed ? QColor("#b91c1c") : QColor("#1e293b");

                // Soft shadow
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(0, 0, 0, 55));
                p.drawEllipse(center + QPointF(1.5, 2.5), pieceRad, pieceRad);

                // Disc
                p.setPen(QPen(ink, 2.2));
                p.setBrush(QColor("#fbf6e9"));
                p.drawEllipse(center, pieceRad, pieceRad);

                // Inner decorative ring
                p.setPen(QPen(ink, 1.0));
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(center, pieceRad * 0.80, pieceRad * 0.80);

                // Label
                p.setPen(ink);
                p.drawText(QRectF(center.x() - pieceRad, center.y() - pieceRad, pieceRad * 2, pieceRad * 2),
                           Qt::AlignCenter, pieceLabel(piece, traditional_));
            }
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (!inputAllowed_ || event->button() != Qt::LeftButton || cell_ <= 0.0) return;
        const int dc = static_cast<int>(std::lround((event->position().x() - ox_) / cell_));
        const int dr = static_cast<int>(std::lround((event->position().y() - oy_) / cell_));
        const int r = flipped_ ? (xiangqi::kRows - 1 - dr) : dr;
        const int c = flipped_ ? (xiangqi::kCols - 1 - dc) : dc;
        if (!xiangqi::Position::inBounds(r, c)) return;

        if (selected_) {
            for (const auto& m : legalTargets_) {
                if (m.toRow == r && m.toCol == c) {
                    selected_.reset();
                    legalTargets_.clear();
                    update();
                    if (onMove_) onMove_(m);
                    return;
                }
            }
        }

        const auto p = position_.at(r, c);
        if (!p.empty() && p.side == position_.sideToMove()) {
            selected_ = {r, c};
            legalTargets_.clear();
            for (const auto& m : position_.legalMoves()) {
                if (m.fromRow == r && m.fromCol == c) legalTargets_.push_back(m);
            }
        } else {
            selected_.reset();
            legalTargets_.clear();
        }
        update();
    }

private:
    static QString pieceLabel(xiangqi::Piece p, bool traditional) {
        if (!traditional) {
            switch (p.type) {
            case xiangqi::PieceType::General: return QStringLiteral("G");
            case xiangqi::PieceType::Advisor: return QStringLiteral("A");
            case xiangqi::PieceType::Elephant: return QStringLiteral("E");
            case xiangqi::PieceType::Horse: return QStringLiteral("H");
            case xiangqi::PieceType::Chariot: return QStringLiteral("R");
            case xiangqi::PieceType::Cannon: return QStringLiteral("C");
            case xiangqi::PieceType::Soldier: return QStringLiteral("S");
            case xiangqi::PieceType::None: break;
            }
            return {};
        }
        if (p.side == xiangqi::Side::Red) {
            switch (p.type) {
            case xiangqi::PieceType::General: return QStringLiteral("帅");
            case xiangqi::PieceType::Advisor: return QStringLiteral("仕");
            case xiangqi::PieceType::Elephant: return QStringLiteral("相");
            case xiangqi::PieceType::Horse: return QStringLiteral("傌");
            case xiangqi::PieceType::Chariot: return QStringLiteral("俥");
            case xiangqi::PieceType::Cannon: return QStringLiteral("炮");
            case xiangqi::PieceType::Soldier: return QStringLiteral("兵");
            case xiangqi::PieceType::None: break;
            }
        } else {
            switch (p.type) {
            case xiangqi::PieceType::General: return QStringLiteral("将");
            case xiangqi::PieceType::Advisor: return QStringLiteral("士");
            case xiangqi::PieceType::Elephant: return QStringLiteral("象");
            case xiangqi::PieceType::Horse: return QStringLiteral("馬");
            case xiangqi::PieceType::Chariot: return QStringLiteral("車");
            case xiangqi::PieceType::Cannon: return QStringLiteral("砲");
            case xiangqi::PieceType::Soldier: return QStringLiteral("卒");
            case xiangqi::PieceType::None: break;
            }
        }
        return {};
    }

    xiangqi::Position position_;
    std::optional<std::pair<int, int>> selected_;
    std::vector<xiangqi::Move> legalTargets_;
    std::optional<xiangqi::Move> lastMove_;
    bool flipped_ = false;
    bool traditional_ = true;
    bool inputAllowed_ = true;
    double ox_ = 0.0, oy_ = 0.0, cell_ = 0.0;
    std::function<void(xiangqi::Move)> onMove_;
};

class XiangqiDialog : public QDialog {
public:
    explicit XiangqiDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle(QObject::tr("Xiangqi — Chinese Chess"));
        setObjectName(QStringLiteral("xiangqiDialog"));
        resize(880, 680);

        auto* root = new QHBoxLayout(this);

        board_ = new XiangqiBoardWidget(this);
        board_->setObjectName(QStringLiteral("xiangqiBoard"));
        board_->setMoveHandler([this](xiangqi::Move m) { applyMove(m, true); });
        root->addWidget(board_, 1);

        auto* side = new QVBoxLayout();
        statusLabel_ = new QLabel(this);
        statusLabel_->setObjectName(QStringLiteral("xiangqiStatusLabel"));
        statusLabel_->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px; padding: 6px;"));
        statusLabel_->setWordWrap(true);
        side->addWidget(statusLabel_);

        modeCombo_ = new QComboBox(this);
        modeCombo_->setObjectName(QStringLiteral("xiangqiModeCombo"));
        modeCombo_->addItem(QObject::tr("Play vs. AI (Easy — Red)"), 1);
        modeCombo_->addItem(QObject::tr("Play vs. AI (Medium — Red)"), 2);
        modeCombo_->addItem(QObject::tr("Play vs. AI (Strong — Red)"), 3);
        modeCombo_->addItem(QObject::tr("Local 2 Players"), 0);
        modeCombo_->setCurrentIndex(1);
        side->addWidget(modeCombo_);

        tradCheck_ = new QCheckBox(QObject::tr("Traditional Chinese characters (帅/将)"), this);
        tradCheck_->setChecked(true);
        connect(tradCheck_, &QCheckBox::toggled, this, [this](bool on) { board_->setTraditionalLabels(on); });
        side->addWidget(tradCheck_);

        auto* btnRow = new QHBoxLayout();
        auto* newBtn = new QPushButton(QObject::tr("New game"), this);
        auto* undoBtn = new QPushButton(QObject::tr("Undo"), this);
        auto* flipBtn = new QPushButton(QObject::tr("Flip"), this);
        connect(newBtn, &QPushButton::clicked, this, [this] { startNewGame(); });
        connect(undoBtn, &QPushButton::clicked, this, [this] { undoMove(); });
        connect(flipBtn, &QPushButton::clicked, this, [this] {
            flipped_ = !flipped_;
            board_->setFlipped(flipped_);
        });
        btnRow->addWidget(newBtn);
        btnRow->addWidget(undoBtn);
        btnRow->addWidget(flipBtn);
        side->addLayout(btnRow);

        moveList_ = new QListWidget(this);
        moveList_->setObjectName(QStringLiteral("xiangqiMoveList"));
        side->addWidget(moveList_, 1);

        auto* rulesHint = new QLabel(
            QObject::tr("Xiangqi rules: 9×10 intersections, Generals & Advisors stay in the 3×3 Palace (Flying General forbidden), "
                        "Elephants cannot cross the River, Cannons capture by jumping exactly one piece, Soldiers gain sideways moves after crossing the River."),
            this);
        rulesHint->setWordWrap(true);
        rulesHint->setStyleSheet(QStringLiteral("font-size: 11px; opacity: 0.85;"));
        side->addWidget(rulesHint);

        auto* closeBtn = new QPushButton(QObject::tr("Close"), this);
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
        side->addWidget(closeBtn);

        root->addLayout(side);
        startNewGame();
    }

private:
    void startNewGame() {
        history_.clear();
        xiangqi::Position start;
        history_.push_back(start);
        moveList_->clear();
        board_->setLastMove(std::nullopt);
        board_->setPosition(start);
        board_->setInputAllowed(true);
        updateStatus();
    }

    void undoMove() {
        if (history_.size() <= 1) return;
        const int aiDepth = modeCombo_->currentData().toInt();
        const std::size_t popCount = (aiDepth > 0 && history_.size() >= 3) ? 2 : 1;
        for (std::size_t i = 0; i < popCount && history_.size() > 1; ++i) {
            history_.pop_back();
            if (moveList_->count() > 0) delete moveList_->takeItem(moveList_->count() - 1);
        }
        board_->setLastMove(std::nullopt);
        board_->setPosition(history_.back());
        board_->setInputAllowed(true);
        updateStatus();
    }

    void applyMove(xiangqi::Move m, bool triggerAi) {
        const auto next = history_.back().played(m);
        if (!next) return;
        const QString sideTag = (history_.back().sideToMove() == xiangqi::Side::Red)
            ? QObject::tr("Red") : QObject::tr("Black");
        moveList_->addItem(QStringLiteral("%1. %2: %3")
                               .arg(moveList_->count() + 1)
                               .arg(sideTag, QString::fromStdString(xiangqi::Position::formatMove(m))));
        moveList_->scrollToBottom();
        history_.push_back(*next);
        board_->setLastMove(m);
        board_->setPosition(*next);
        updateStatus();

        const int aiDepth = modeCombo_->currentData().toInt();
        if (triggerAi && aiDepth > 0 && next->status() == xiangqi::GameStatus::Ongoing &&
            next->sideToMove() == xiangqi::Side::Black) {
            board_->setInputAllowed(false);
            statusLabel_->setText(QObject::tr("Xiangqi AI is thinking…"));
            QTimer::singleShot(120, this, [this, aiDepth] {
                if (history_.empty()) return;
                if (const auto aiMove = xiangqi::findBestMove(history_.back(), aiDepth)) {
                    applyMove(*aiMove, false);
                }
                board_->setInputAllowed(history_.back().status() == xiangqi::GameStatus::Ongoing);
            });
        }
    }

    void updateStatus() {
        const auto& pos = history_.back();
        const auto st = pos.status();
        if (st == xiangqi::GameStatus::RedWins) {
            statusLabel_->setText(QObject::tr("Game over — Red wins!"));
            board_->setInputAllowed(false);
            return;
        }
        if (st == xiangqi::GameStatus::BlackWins) {
            statusLabel_->setText(QObject::tr("Game over — Black wins!"));
            board_->setInputAllowed(false);
            return;
        }
        if (st == xiangqi::GameStatus::Draw) {
            statusLabel_->setText(QObject::tr("Game over — Draw."));
            board_->setInputAllowed(false);
            return;
        }
        const bool inCheck = pos.isInCheck(pos.sideToMove());
        const QString sideTxt = (pos.sideToMove() == xiangqi::Side::Red)
            ? QObject::tr("Red to move") : QObject::tr("Black to move");
        statusLabel_->setText(inCheck ? sideTxt + QStringLiteral(" — ") + QObject::tr("Check!") : sideTxt);
    }

    XiangqiBoardWidget* board_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QComboBox* modeCombo_ = nullptr;
    QCheckBox* tradCheck_ = nullptr;
    QListWidget* moveList_ = nullptr;
    std::vector<xiangqi::Position> history_;
    bool flipped_ = false;
};

} // namespace zelyrachess::ui
