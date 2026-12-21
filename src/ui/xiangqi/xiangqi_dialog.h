#pragma once

#include "ui/board/game_sounds.h"
#include "xiangqi/xiangqi_engine.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QPixmap>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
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
        setMinimumSize(440, 490);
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

        const int margin = 24;
        const double availW = std::max(120.0, static_cast<double>(width() - 2 * margin));
        const double availH = std::max(140.0, static_cast<double>(height() - 2 * margin));
        // Account for outer wooden frame (+1.25 cells total) so the board never clips in fullscreen
        const double cellW = availW / (static_cast<double>(xiangqi::kCols - 1) + 1.35);
        const double cellH = availH / (static_cast<double>(xiangqi::kRows - 1) + 1.35);
        const double cell = std::clamp(std::min(cellW, cellH), 24.0, 76.0);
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

        const QRectF frame(ox - cell * 0.55, oy - cell * 0.55, boardW + cell * 1.1, boardH + cell * 1.1);
        p.setPen(QPen(QColor("#5b3a1f"), 2.5));
        p.setBrush(QColor("#e9c78f"));
        p.drawRoundedRect(frame, 10, 10);

        p.setPen(QPen(QColor("#4e341e"), 1.5));
        for (int r = 0; r < xiangqi::kRows; ++r) p.drawLine(pt(r, 0), pt(r, xiangqi::kCols - 1));
        for (int c = 0; c < xiangqi::kCols; ++c) {
            if (c == 0 || c == xiangqi::kCols - 1) p.drawLine(pt(0, c), pt(xiangqi::kRows - 1, c));
            else { p.drawLine(pt(0, c), pt(4, c)); p.drawLine(pt(5, c), pt(9, c)); }
        }

        // Palaces
        p.drawLine(pt(0, 3), pt(2, 5)); p.drawLine(pt(0, 5), pt(2, 3));
        p.drawLine(pt(7, 3), pt(9, 5)); p.drawLine(pt(7, 5), pt(9, 3));

        // River
        const QPointF riverLeft = pt(4, 0), riverRight = pt(5, 8);
        const QRectF riverRect(std::min(riverLeft.x(), riverRight.x()), std::min(riverLeft.y(), riverRight.y()),
                               std::abs(riverRight.x() - riverLeft.x()), std::abs(riverRight.y() - riverLeft.y()));
        p.setFont(QFont(QStringLiteral("Noto Serif"), std::max(11, static_cast<int>(cell * 0.34)), QFont::Bold));
        p.setPen(QColor("#6b4628"));
        p.drawText(riverRect, Qt::AlignCenter,
                   traditional_ ? QStringLiteral("楚  河       漢  界") : QStringLiteral("R I V E R   ·   楚 河 漢 界"));

        if (lastMove_) {
            p.setPen(QPen(QColor(217, 119, 6, 200), 2.5));
            p.setBrush(QColor(251, 191, 36, 75));
            const double rad = cell * 0.44;
            p.drawEllipse(pt(lastMove_->fromRow, lastMove_->fromCol), rad, rad);
            p.drawEllipse(pt(lastMove_->toRow, lastMove_->toCol), rad, rad);
        }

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

        p.setFont(QFont(QStringLiteral("Noto Sans"), std::max(10, static_cast<int>(cell * 0.38)), QFont::Bold));
        const double pieceRad = cell * 0.42;
        for (int r = 0; r < xiangqi::kRows; ++r) {
            for (int c = 0; c < xiangqi::kCols; ++c) {
                const auto piece = position_.at(r, c);
                if (piece.empty()) continue;
                const QPointF center = pt(r, c);
                const QColor ink = (piece.side == xiangqi::Side::Red) ? QColor("#b91c1c") : QColor("#1e293b");
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(0, 0, 0, 55));
                p.drawEllipse(center + QPointF(1.5, 2.5), pieceRad, pieceRad);
                p.setPen(QPen(ink, 2.2));
                p.setBrush(QColor("#fbf6e9"));
                p.drawEllipse(center, pieceRad, pieceRad);
                p.setPen(QPen(ink, 1.0));
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(center, pieceRad * 0.80, pieceRad * 0.80);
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
    explicit XiangqiDialog(QWidget* parent = nullptr,
                           std::function<void(GameSound)> playSound = {},
                           std::function<void()> onReturnToStandard = {})
        : QDialog(parent), playSound_(std::move(playSound)), onReturnToStandard_(std::move(onReturnToStandard)) {
        if (!onReturnToStandard_) {
            setWindowFlags(Qt::Window | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
        }
        setWindowTitle(QObject::tr("Xiangqi — Chinese Chess"));
        setObjectName(QStringLiteral("xiangqiDialog"));
        resize(960, 720);

        auto* outer = new QVBoxLayout(this);

        // Top ZelyraChess-style action bar (Return when embedded, PGN, PNG, PDF, Local Xiangqi Database)
        auto* toolRow = new QHBoxLayout();
        if (onReturnToStandard_) {
            auto* backBtn = new QPushButton(QObject::tr("← Standard chess"), this);
            backBtn->setObjectName(QStringLiteral("xiangqiBackToStandardButton"));
            connect(backBtn, &QPushButton::clicked, this, [this] { onReturnToStandard_(); });
            toolRow->addWidget(backBtn);
        }
        auto* openPgnBtn = new QPushButton(QObject::tr("Open PGN…"), this);
        auto* savePgnBtn = new QPushButton(QObject::tr("Save PGN…"), this);
        auto* exportPngBtn = new QPushButton(QObject::tr("Export PNG…"), this);
        exportPngBtn->setObjectName(QStringLiteral("xiangqiExportPngButton"));
        auto* exportPdfBtn = new QPushButton(QObject::tr("Export PDF…"), this);
        exportPdfBtn->setObjectName(QStringLiteral("xiangqiExportPdfButton"));
        auto* saveDbBtn = new QPushButton(QObject::tr("Save to Xiangqi DB"), this);
        saveDbBtn->setObjectName(QStringLiteral("xiangqiSaveDbButton"));
        auto* openDbBtn = new QPushButton(QObject::tr("Xiangqi Database…"), this);
        openDbBtn->setObjectName(QStringLiteral("xiangqiOpenDbButton"));
        auto* fullScreenBtn = new QPushButton(QObject::tr("Toggle fullscreen (F11)"), this);
        fullScreenBtn->setObjectName(QStringLiteral("xiangqiFullscreenButton"));
        connect(openPgnBtn, &QPushButton::clicked, this, [this] { openPgnFile(); });
        connect(savePgnBtn, &QPushButton::clicked, this, [this] { savePgnFile(); });
        connect(exportPngBtn, &QPushButton::clicked, this, [this] { exportBoardPng(); });
        connect(exportPdfBtn, &QPushButton::clicked, this, [this] { exportPdfReport(); });
        connect(saveDbBtn, &QPushButton::clicked, this, [this] { saveToDatabase(); });
        connect(openDbBtn, &QPushButton::clicked, this, [this] { openDatabaseDialog(); });
        auto toggleFs = [this] {
            if (isFullScreen()) {
                setWindowState(windowState() & ~Qt::WindowFullScreen);
                showNormal();
            } else {
                setWindowState(windowState() | Qt::WindowFullScreen);
                showFullScreen();
            }
            raise();
            activateWindow();
        };
        connect(fullScreenBtn, &QPushButton::clicked, this, toggleFs);
        auto* f11 = new QShortcut(QKeySequence(Qt::Key_F11), this);
        connect(f11, &QShortcut::activated, this, toggleFs);
        toolRow->addWidget(openPgnBtn);
        toolRow->addWidget(savePgnBtn);
        toolRow->addWidget(exportPngBtn);
        toolRow->addWidget(exportPdfBtn);
        toolRow->addWidget(saveDbBtn);
        toolRow->addWidget(openDbBtn);
        toolRow->addStretch();
        if (!onReturnToStandard_) {
            toolRow->addWidget(fullScreenBtn);
        } else {
            fullScreenBtn->hide();
        }
        outer->addLayout(toolRow);

        auto* root = new QHBoxLayout();
        outer->addLayout(root, 1);

        // Left: Board + Navigation controls
        auto* leftCol = new QVBoxLayout();
        board_ = new XiangqiBoardWidget(this);
        board_->setObjectName(QStringLiteral("xiangqiBoard"));
        board_->setMoveHandler([this](xiangqi::Move m) { applyMove(m, true); });
        leftCol->addWidget(board_, 1);

        auto* navRow = new QHBoxLayout();
        auto* firstBtn = new QPushButton(QStringLiteral("|◀"), this);
        auto* prevBtn = new QPushButton(QStringLiteral("◀"), this);
        auto* nextBtn = new QPushButton(QStringLiteral("▶"), this);
        auto* lastBtn = new QPushButton(QStringLiteral("▶|"), this);
        connect(firstBtn, &QPushButton::clicked, this, [this] { goToPly(0); });
        connect(prevBtn, &QPushButton::clicked, this, [this] { goToPly(viewIndex_ > 0 ? viewIndex_ - 1 : 0); });
        connect(nextBtn, &QPushButton::clicked, this, [this] { goToPly(std::min(history_.size() - 1, viewIndex_ + 1)); });
        connect(lastBtn, &QPushButton::clicked, this, [this] { goToPly(history_.size() - 1); });
        navRow->addStretch();
        navRow->addWidget(firstBtn);
        navRow->addWidget(prevBtn);
        navRow->addWidget(nextBtn);
        navRow->addWidget(lastBtn);
        navRow->addStretch();
        leftCol->addLayout(navRow);
        root->addLayout(leftCol, 1);

        // Right: Status, Mode, Move List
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
        modeCombo_->addItem(QObject::tr("Play vs. AI (Medium — Black)"), -2);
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
        connect(moveList_, &QListWidget::currentRowChanged, this, [this](int row) {
            if (row >= 0 && static_cast<std::size_t>(row + 1) < history_.size()) {
                goToPly(static_cast<std::size_t>(row + 1));
            }
        });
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
        if (onReturnToStandard_) closeBtn->hide();
        side->addWidget(closeBtn);

        root->addLayout(side);
        startNewGame();
    }

    void selectMode(bool vsAi, bool humanPlaysRed) {
        if (modeCombo_) {
            const int idx = !vsAi ? 4 : (humanPlaysRed ? 1 : 3);
            if (idx < modeCombo_->count()) modeCombo_->setCurrentIndex(idx);
        }
        startNewGame();
    }
    void stepBack() { undoMove(); }
    void stepForward() {
        if (viewIndex_ + 1 < history_.size()) goToPly(viewIndex_ + 1);
    }
    void toggleFlip() {
        flipped_ = !flipped_;
        if (board_) board_->setFlipped(flipped_);
    }
    void triggerSavePgn() { savePgnFile(); }
    void triggerExportPdf() { exportPdfReport(); }

    [[nodiscard]] bool exportPdfToPath(const QString& pdfPath) {
        if (pdfPath.trimmed().isEmpty()) return false;
        QPdfWriter writer(pdfPath);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageOrientation(QPageLayout::Portrait);
        writer.setResolution(300);
        writer.setTitle(QObject::tr("ZelyraChess Xiangqi Report"));

        QPainter p(&writer);
        if (!p.isActive()) return false;
        const int pageW = writer.width(), pageH = writer.height(), margin = 150, contentW = pageW - 2 * margin;
        int y = margin;

        p.fillRect(QRect(margin, y, contentW, 200), QColor(15, 23, 42));
        p.setPen(Qt::white);
        p.setFont(QFont(QStringLiteral("Sans"), 17, QFont::Bold));
        p.drawText(QRect(margin + 36, y + 26, contentW - 72, 80), Qt::AlignLeft | Qt::AlignVCenter,
                   QObject::tr("ZelyraChess — Xiangqi Game Report"));
        p.setFont(QFont(QStringLiteral("Sans"), 10));
        p.setPen(QColor(203, 213, 225));
        p.drawText(QRect(margin + 36, y + 110, contentW - 72, 60), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("%1  •  %2").arg(statusLabel_->text(), QDate::currentDate().toString(Qt::ISODate)));
        y += 250;

        const QPixmap pix = board_->grab();
        if (!pix.isNull()) {
            const QPixmap scaled = pix.scaled(1100, 1220, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            p.drawPixmap(margin + (contentW - scaled.width()) / 2, y, scaled);
            y += scaled.height() + 60;
        }

        p.setPen(QColor(15, 118, 110));
        p.setFont(QFont(QStringLiteral("Sans"), 12, QFont::Bold));
        p.drawText(QRect(margin, y, contentW, 70), Qt::AlignLeft | Qt::AlignVCenter, QObject::tr("Xiangqi Moves"));
        y += 80;
        p.setPen(QColor(15, 23, 42));
        p.setFont(QFont(QStringLiteral("Sans"), 10));
        const int colW = contentW / 2;
        int col = 0;
        for (std::size_t i = 0; i < moves_.size(); i += 2) {
            if (y + 66 > pageH - margin) {
                if (col == 0) { col = 1; y = margin + 100; }
                else { writer.newPage(); col = 0; y = margin; }
            }
            const QString rMove = QString::fromStdString(xiangqi::Position::formatMove(moves_[i]));
            const QString bMove = (i + 1 < moves_.size()) ? QString::fromStdString(xiangqi::Position::formatMove(moves_[i + 1])) : QString();
            p.drawText(QRect(margin + col * colW, y, colW - 20, 62), Qt::AlignLeft | Qt::AlignVCenter,
                       QStringLiteral("%1.  %2   %3").arg(static_cast<int>(i / 2) + 1, 3).arg(rMove, -8).arg(bMove));
            y += 62;
        }
        p.end();
        return true;
    }

private:
    static QString databaseFilePath() {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        return QDir(dir).filePath(QStringLiteral("xiangqi_games.json"));
    }

    int aiDepth() const { return std::abs(modeCombo_->currentData().toInt()); }
    bool aiPlaysRed() const { return modeCombo_->currentData().toInt() < 0; }
    bool aiPlaysBlack() const { return modeCombo_->currentData().toInt() > 0; }

    void startNewGame() {
        history_.clear();
        moves_.clear();
        xiangqi::Position start;
        history_.push_back(start);
        viewIndex_ = 0;
        moveList_->clear();
        flipped_ = aiPlaysRed();
        board_->setFlipped(flipped_);
        board_->setLastMove(std::nullopt);
        board_->setPosition(start);
        board_->setInputAllowed(true);
        if (playSound_) playSound_(GameSound::GameStart);
        updateStatus();
        maybeTriggerAi();
    }

    void goToPly(std::size_t idx) {
        if (history_.empty()) return;
        viewIndex_ = std::min(idx, history_.size() - 1);
        board_->setPosition(history_[viewIndex_]);
        board_->setLastMove(viewIndex_ > 0 ? std::optional<xiangqi::Move>(moves_[viewIndex_ - 1]) : std::nullopt);
        const bool atLatest = (viewIndex_ + 1 == history_.size());
        board_->setInputAllowed(atLatest && history_.back().status() == xiangqi::GameStatus::Ongoing);
        updateStatus();
    }

    void undoMove() {
        if (history_.size() <= 1) return;
        const std::size_t popCount = (aiDepth() > 0 && history_.size() >= 3) ? 2 : 1;
        for (std::size_t i = 0; i < popCount && history_.size() > 1; ++i) {
            history_.pop_back();
            if (!moves_.empty()) moves_.pop_back();
            if (moveList_->count() > 0) delete moveList_->takeItem(moveList_->count() - 1);
        }
        goToPly(history_.size() - 1);
    }

    void applyMove(xiangqi::Move m, bool triggerAi) {
        if (viewIndex_ + 1 != history_.size()) return;
        const auto& before = history_.back();
        const bool wasCapture = !before.at(m.toRow, m.toCol).empty();
        const auto next = before.played(m);
        if (!next) return;

        const QString sideTag = (before.sideToMove() == xiangqi::Side::Red) ? QObject::tr("Red") : QObject::tr("Black");
        moves_.push_back(m);
        history_.push_back(*next);
        viewIndex_ = history_.size() - 1;
        moveList_->addItem(QStringLiteral("%1. %2: %3")
                               .arg(moves_.size())
                               .arg(sideTag, QString::fromStdString(xiangqi::Position::formatMove(m))));
        moveList_->scrollToBottom();
        board_->setLastMove(m);
        board_->setPosition(*next);

        if (playSound_) {
            const auto st = next->status();
            if (st == xiangqi::GameStatus::RedWins || st == xiangqi::GameStatus::BlackWins) playSound_(GameSound::Checkmate);
            else if (st == xiangqi::GameStatus::Draw) playSound_(GameSound::Draw);
            else if (next->isInCheck(next->sideToMove())) playSound_(GameSound::Check);
            else if (wasCapture) playSound_(GameSound::Capture);
            else playSound_(GameSound::Move);
        }
        updateStatus();
        if (triggerAi) maybeTriggerAi();
    }

    void maybeTriggerAi() {
        const int depth = aiDepth();
        if (depth <= 0 || history_.empty()) return;
        const auto& pos = history_.back();
        if (pos.status() != xiangqi::GameStatus::Ongoing) return;
        const bool aiTurn = (pos.sideToMove() == xiangqi::Side::Red && aiPlaysRed())
                         || (pos.sideToMove() == xiangqi::Side::Black && aiPlaysBlack());
        if (!aiTurn) return;
        board_->setInputAllowed(false);
        statusLabel_->setText(QObject::tr("Xiangqi AI is thinking…"));
        QTimer::singleShot(120, this, [this, depth] {
            if (history_.empty()) return;
            if (const auto aiMove = xiangqi::findBestMove(history_.back(), depth)) {
                applyMove(*aiMove, false);
            }
            board_->setInputAllowed(history_.back().status() == xiangqi::GameStatus::Ongoing);
        });
    }

    void updateStatus() {
        const auto& pos = history_[viewIndex_];
        const auto st = pos.status();
        if (st == xiangqi::GameStatus::RedWins) { statusLabel_->setText(QObject::tr("Game over — Red wins!")); board_->setInputAllowed(false); return; }
        if (st == xiangqi::GameStatus::BlackWins) { statusLabel_->setText(QObject::tr("Game over — Black wins!")); board_->setInputAllowed(false); return; }
        if (st == xiangqi::GameStatus::Draw) { statusLabel_->setText(QObject::tr("Game over — Draw.")); board_->setInputAllowed(false); return; }
        const bool inCheck = pos.isInCheck(pos.sideToMove());
        const QString sideTxt = (pos.sideToMove() == xiangqi::Side::Red) ? QObject::tr("Red to move") : QObject::tr("Black to move");
        const QString replayNote = (viewIndex_ + 1 < history_.size())
            ? QStringLiteral("  (%1/%2)").arg(viewIndex_).arg(history_.size() - 1) : QString();
        statusLabel_->setText((inCheck ? sideTxt + QStringLiteral(" — ") + QObject::tr("Check!") : sideTxt) + replayNote);
    }

    void loadMoves(const std::vector<xiangqi::Move>& loadedMoves) {
        history_.clear();
        moves_.clear();
        moveList_->clear();
        xiangqi::Position pos;
        history_.push_back(pos);
        for (const auto& m : loadedMoves) {
            const auto next = pos.played(m);
            if (!next) break;
            const QString sideTag = (pos.sideToMove() == xiangqi::Side::Red) ? QObject::tr("Red") : QObject::tr("Black");
            moves_.push_back(m);
            history_.push_back(*next);
            moveList_->addItem(QStringLiteral("%1. %2: %3")
                                   .arg(moves_.size())
                                   .arg(sideTag, QString::fromStdString(xiangqi::Position::formatMove(m))));
            pos = *next;
        }
        goToPly(history_.size() - 1);
    }

    void savePgnFile() {
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Save Xiangqi PGN"),
            QStringLiteral("xiangqi-game.pgn"), QObject::tr("PGN files (*.pgn)"));
        if (path.isEmpty()) return;
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            const auto pgn = xiangqi::Position::exportPgn(moves_, "Red", "Black", history_.back().status());
            f.write(pgn.data(), static_cast<qint64>(pgn.size()));
        }
    }

    void openPgnFile() {
        const QString path = QFileDialog::getOpenFileName(this, QObject::tr("Open Xiangqi PGN"), {}, QObject::tr("PGN files (*.pgn);;All files (*)"));
        if (path.isEmpty()) return;
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) return;
        const QByteArray data = f.readAll();
        if (const auto parsed = xiangqi::Position::importPgn(std::string_view(data.constData(), static_cast<std::size_t>(data.size())))) {
            loadMoves(*parsed);
        } else {
            QMessageBox::warning(this, QObject::tr("Invalid Xiangqi PGN"), QObject::tr("Could not parse Xiangqi moves from this PGN file."));
        }
    }

    void exportBoardPng() {
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Export Xiangqi board as PNG"),
            QStringLiteral("xiangqi-board.png"), QObject::tr("PNG images (*.png)"));
        if (path.isEmpty()) return;
        (void)board_->grab().save(path, "PNG");
    }

    void exportPdfReport() {
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Export Xiangqi report as PDF"),
            QStringLiteral("xiangqi-report.pdf"), QObject::tr("PDF Documents (*.pdf)"));
        if (!path.isEmpty()) (void)exportPdfToPath(path);
    }

    void saveToDatabase() {
        bool ok = false;
        const QString title = QInputDialog::getText(this, QObject::tr("Save to Xiangqi Database"),
            QObject::tr("Game title:"), QLineEdit::Normal,
            QStringLiteral("Xiangqi %1").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm"))), &ok);
        if (!ok || title.trimmed().isEmpty()) return;

        QJsonArray arr;
        QFile rf(databaseFilePath());
        if (rf.open(QIODevice::ReadOnly)) arr = QJsonDocument::fromJson(rf.readAll()).array();

        QJsonObject entry;
        entry.insert(QStringLiteral("title"), title.trimmed());
        entry.insert(QStringLiteral("date"), QDateTime::currentDateTime().toString(Qt::ISODate));
        entry.insert(QStringLiteral("plies"), static_cast<int>(moves_.size()));
        entry.insert(QStringLiteral("pgn"), QString::fromStdString(xiangqi::Position::exportPgn(moves_, "Red", "Black", history_.back().status())));
        arr.prepend(entry);

        QFile wf(databaseFilePath());
        if (wf.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            wf.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        }
    }

    void openDatabaseDialog() {
        QJsonArray arr;
        QFile rf(databaseFilePath());
        if (rf.open(QIODevice::ReadOnly)) arr = QJsonDocument::fromJson(rf.readAll()).array();

        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Xiangqi Database"));
        dlg.resize(520, 420);
        auto* lay = new QVBoxLayout(&dlg);
        auto* filter = new QLineEdit(&dlg);
        filter->setPlaceholderText(QObject::tr("Filter saved Xiangqi games…"));
        lay->addWidget(filter);
        auto* list = new QListWidget(&dlg);
        lay->addWidget(list, 1);

        auto populate = [&](const QString& q) {
            list->clear();
            for (int i = 0; i < arr.size(); ++i) {
                const auto obj = arr.at(i).toObject();
                const QString label = QStringLiteral("%1  (%2 plies)").arg(obj.value(QStringLiteral("title")).toString()).arg(obj.value(QStringLiteral("plies")).toInt());
                if (!q.isEmpty() && !label.contains(q, Qt::CaseInsensitive)) continue;
                auto* it = new QListWidgetItem(label, list);
                it->setData(Qt::UserRole, i);
            }
        };
        populate(QString());
        connect(filter, &QLineEdit::textChanged, &dlg, populate);

        auto* btns = new QHBoxLayout();
        auto* loadBtn = new QPushButton(QObject::tr("Load selected"), &dlg);
        auto* delBtn = new QPushButton(QObject::tr("Delete"), &dlg);
        auto* closeBtn = new QPushButton(QObject::tr("Close"), &dlg);
        btns->addWidget(loadBtn);
        btns->addWidget(delBtn);
        btns->addStretch();
        btns->addWidget(closeBtn);
        lay->addLayout(btns);

        connect(loadBtn, &QPushButton::clicked, &dlg, [&] {
            if (auto* it = list->currentItem()) {
                const int idx = it->data(Qt::UserRole).toInt();
                const QByteArray pgn = arr.at(idx).toObject().value(QStringLiteral("pgn")).toString().toUtf8();
                if (const auto parsed = xiangqi::Position::importPgn(std::string_view(pgn.constData(), static_cast<std::size_t>(pgn.size())))) {
                    loadMoves(*parsed);
                    dlg.accept();
                }
            }
        });
        connect(delBtn, &QPushButton::clicked, &dlg, [&] {
            if (auto* it = list->currentItem()) {
                arr.removeAt(it->data(Qt::UserRole).toInt());
                QFile wf(databaseFilePath());
                if (wf.open(QIODevice::WriteOnly | QIODevice::Truncate)) wf.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
                populate(filter->text());
            }
        });
        connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
        dlg.exec();
    }

    std::function<void(GameSound)> playSound_;
    std::function<void()> onReturnToStandard_;
    XiangqiBoardWidget* board_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QComboBox* modeCombo_ = nullptr;
    QCheckBox* tradCheck_ = nullptr;
    QListWidget* moveList_ = nullptr;
    std::vector<xiangqi::Position> history_;
    std::vector<xiangqi::Move> moves_;
    std::size_t viewIndex_ = 0;
    bool flipped_ = false;
};

} // namespace zelyrachess::ui
