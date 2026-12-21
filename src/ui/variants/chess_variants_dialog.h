#pragma once

#include "ui/board/game_sounds.h"
#include "ui/themes/board_appearance.h"
#include "variants/chess_variants.h"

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
#include <QMouseEvent>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QPixmap>
#include <QPushButton>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace zelyrachess::ui {

class VariantBoardWidget : public QWidget {
public:
    explicit VariantBoardWidget(const BoardAppearance& appearance, QWidget* parent = nullptr)
        : QWidget(parent), appearance_(appearance) {
        setMinimumSize(440, 440);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        loadPieces();
    }

    void setPosition(const variants::VariantPosition& pos) {
        pos_ = pos;
        selected_ = -1;
        legalTargets_.clear();
        update();
    }
    void setLastMove(std::optional<variants::Move> m) { lastMove_ = m; update(); }
    void setAppearance(const BoardAppearance& appearance) {
        appearance_ = appearance;
        pieces_.clear();
        loadPieces();
        update();
    }
    void setFlipped(bool flipped) { flipped_ = flipped; update(); }
    void setInputAllowed(bool allowed) { inputAllowed_ = allowed; if (!allowed) { selected_ = -1; legalTargets_.clear(); } update(); }
    void setMoveHandler(std::function<void(variants::Move)> handler) { onMove_ = std::move(handler); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int cell = std::max(28, (std::min(width(), height()) - 24) / 8);
        const int side = cell * 8;
        ox_ = (width() - side) / 2;
        oy_ = (height() - side) / 2;
        cell_ = cell;

        const QColor light = appearance_.lightSquare();
        const QColor dark = appearance_.darkSquare();

        for (int row = 0; row < 8; ++row) {
            for (int col = 0; col < 8; ++col) {
                const int f = flipped_ ? 7 - col : col;
                const int r = flipped_ ? row : 7 - row;
                const int sq = r * 8 + f;
                const QRect rect(ox_ + col * cell, oy_ + row * cell, cell, cell);
                p.fillRect(rect, (f + r) % 2 ? light : dark);

                // Special variant square markers
                if (pos_.kind() == variants::VariantKind::KingOfTheHill && (f == 3 || f == 4) && (r == 3 || r == 4)) {
                    p.fillRect(rect, QColor(234, 179, 8, 65));
                } else if (pos_.kind() == variants::VariantKind::RacingKings && r == 7) {
                    p.fillRect(rect, QColor(15, 118, 110, 65));
                }

                if (lastMove_ && (lastMove_->from == sq || lastMove_->to == sq)) {
                    p.fillRect(rect, QColor(232, 185, 54, 120));
                }
                if (sq == selected_) {
                    p.fillRect(rect, QColor(246, 202, 71, 155));
                }
                const char piece = pos_.atSq(sq);
                const char king = pos_.sideToMove() == 'w' ? 'K' : 'k';
                if (piece == king && pos_.inCheck(pos_.sideToMove())) {
                    p.fillRect(rect, QColor(199, 55, 55, 175));
                }
                if (selected_ >= 0 && std::any_of(legalTargets_.begin(), legalTargets_.end(), [sq](variants::Move m) { return m.to == sq; })) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(piece == '.' ? QColor(30, 60, 42, 115) : QColor(185, 28, 28, 130));
                    p.drawEllipse(rect.center(), piece == '.' ? cell / 8 : cell / 3, piece == '.' ? cell / 8 : cell / 3);
                }
                if (piece != '.') {
                    if (const auto it = pieces_.find(piece); it != pieces_.end()) {
                        it->second->render(&p, QRectF(rect).adjusted(cell * 0.05, cell * 0.05, -cell * 0.05, -cell * 0.05));
                    }
                }
            }
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (!inputAllowed_ || event->button() != Qt::LeftButton || cell_ <= 0) return;
        const int col = (static_cast<int>(event->position().x()) - ox_) / cell_;
        const int row = (static_cast<int>(event->position().y()) - oy_) / cell_;
        if (col < 0 || col >= 8 || row < 0 || row >= 8) return;
        const int f = flipped_ ? 7 - col : col;
        const int r = flipped_ ? row : 7 - row;
        const int sq = r * 8 + f;

        if (selected_ >= 0) {
            for (const auto& m : legalTargets_) {
                if (m.to == sq) {
                    // Prefer Queen promotion (or first available)
                    variants::Move chosen = m;
                    for (const auto& cand : legalTargets_) {
                        if (cand.to == sq && cand.promotion == 'q') { chosen = cand; break; }
                    }
                    selected_ = -1;
                    legalTargets_.clear();
                    update();
                    if (onMove_) onMove_(chosen);
                    return;
                }
            }
        }

        if (variants::VariantPosition::isSide(pos_.atSq(sq), pos_.sideToMove())) {
            selected_ = sq;
            legalTargets_.clear();
            for (const auto& m : pos_.legalMoves()) {
                if (m.from == sq) legalTargets_.push_back(m);
            }
        } else {
            selected_ = -1;
            legalTargets_.clear();
        }
        update();
    }

private:
    void loadPieces() {
        pieces_.clear();
        for (const char ch : std::string_view("KQRBNPkqrbnp")) {
            auto r = std::make_unique<QSvgRenderer>(pieceResource(appearance_.pieces, ch));
            if (r->isValid()) pieces_.emplace(ch, std::move(r));
        }
    }

    BoardAppearance appearance_;
    std::map<char, std::unique_ptr<QSvgRenderer>> pieces_;
    variants::VariantPosition pos_;
    int selected_ = -1;
    std::vector<variants::Move> legalTargets_;
    std::optional<variants::Move> lastMove_;
    bool flipped_ = false;
    bool inputAllowed_ = true;
    int ox_ = 0, oy_ = 0, cell_ = 0;
    std::function<void(variants::Move)> onMove_;
};

class ChessVariantsDialog : public QDialog {
public:
    explicit ChessVariantsDialog(
        const BoardAppearance& appearance,
        QWidget* parent = nullptr,
        std::function<void(GameSound)> playSound = {},
        std::function<void()> onReturnToStandard = {})
        : QDialog(parent), playSound_(std::move(playSound)), onReturnToStandard_(std::move(onReturnToStandard)) {
        setWindowTitle(QObject::tr("Chess Variants Studio (8 Modes)"));
        setObjectName(QStringLiteral("chessVariantsDialog"));
        resize(980, 720);

        auto* outer = new QVBoxLayout(this);

        // Top action bar: Return (when embedded), PGN, PNG, PDF, Local Variants DB
        auto* toolRow = new QHBoxLayout();
        if (onReturnToStandard_) {
            auto* backBtn = new QPushButton(QObject::tr("← Standard chess"), this);
            backBtn->setObjectName(QStringLiteral("chessVariantBackToStandardButton"));
            connect(backBtn, &QPushButton::clicked, this, [this] { onReturnToStandard_(); });
            toolRow->addWidget(backBtn);
        }
        auto* savePgnBtn = new QPushButton(QObject::tr("Save PGN…"), this);
        auto* exportPngBtn = new QPushButton(QObject::tr("Export PNG…"), this);
        auto* exportPdfBtn = new QPushButton(QObject::tr("Export PDF…"), this);
        auto* saveDbBtn = new QPushButton(QObject::tr("Save to Variants DB"), this);
        auto* openDbBtn = new QPushButton(QObject::tr("Variants Database…"), this);
        connect(savePgnBtn, &QPushButton::clicked, this, [this] { savePgn(); });
        connect(exportPngBtn, &QPushButton::clicked, this, [this] { exportPng(); });
        connect(exportPdfBtn, &QPushButton::clicked, this, [this] { exportPdf(); });
        connect(saveDbBtn, &QPushButton::clicked, this, [this] { saveToDb(); });
        connect(openDbBtn, &QPushButton::clicked, this, [this] { openDb(); });
        toolRow->addWidget(savePgnBtn);
        toolRow->addWidget(exportPngBtn);
        toolRow->addWidget(exportPdfBtn);
        toolRow->addWidget(saveDbBtn);
        toolRow->addWidget(openDbBtn);
        toolRow->addStretch();
        outer->addLayout(toolRow);

        auto* root = new QHBoxLayout();
        outer->addLayout(root, 1);

        // Left: Board + Navigation
        auto* leftCol = new QVBoxLayout();
        board_ = new VariantBoardWidget(appearance, this);
        board_->setObjectName(QStringLiteral("chessVariantBoard"));
        board_->setMoveHandler([this](variants::Move m) { applyMove(m, true); });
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

        // Right: Variant selector, Rule explanation, AI mode, Move list
        auto* side = new QVBoxLayout();
        variantCombo_ = new QComboBox(this);
        variantCombo_->setObjectName(QStringLiteral("chessVariantCombo"));
        variantCombo_->addItem(QObject::tr("King of the Hill"), static_cast<int>(variants::VariantKind::KingOfTheHill));
        variantCombo_->addItem(QObject::tr("Three-Check"), static_cast<int>(variants::VariantKind::ThreeCheck));
        variantCombo_->addItem(QObject::tr("Racing Kings"), static_cast<int>(variants::VariantKind::RacingKings));
        variantCombo_->addItem(QObject::tr("Horde Chess"), static_cast<int>(variants::VariantKind::Horde));
        variantCombo_->addItem(QObject::tr("Antichess (Losing Chess)"), static_cast<int>(variants::VariantKind::Antichess));
        variantCombo_->addItem(QObject::tr("Atomic Chess"), static_cast<int>(variants::VariantKind::Atomic));
        variantCombo_->addItem(QObject::tr("No Castling Chess"), static_cast<int>(variants::VariantKind::NoCastling));
        variantCombo_->addItem(QObject::tr("Double Fischer Random"), static_cast<int>(variants::VariantKind::DoubleFischerRandom));
        side->addWidget(variantCombo_);

        rulesBox_ = new QLabel(this);
        rulesBox_->setObjectName(QStringLiteral("chessVariantRulesLabel"));
        rulesBox_->setWordWrap(true);
        rulesBox_->setStyleSheet(QStringLiteral("padding: 8px; border-radius: 6px; background: rgba(15, 118, 110, 0.12); font-size: 12px;"));
        side->addWidget(rulesBox_);

        statusLabel_ = new QLabel(this);
        statusLabel_->setObjectName(QStringLiteral("chessVariantStatusLabel"));
        statusLabel_->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px; padding: 4px;"));
        statusLabel_->setWordWrap(true);
        side->addWidget(statusLabel_);

        modeCombo_ = new QComboBox(this);
        modeCombo_->addItem(QObject::tr("Play vs. AI (Easy — White)"), 1);
        modeCombo_->addItem(QObject::tr("Play vs. AI (Medium — White)"), 2);
        modeCombo_->addItem(QObject::tr("Play vs. AI (Medium — Black)"), -2);
        modeCombo_->addItem(QObject::tr("Local 2 Players"), 0);
        modeCombo_->setCurrentIndex(1);
        side->addWidget(modeCombo_);

        auto* btnRow = new QHBoxLayout();
        auto* newBtn = new QPushButton(QObject::tr("New game"), this);
        auto* undoBtn = new QPushButton(QObject::tr("Undo"), this);
        auto* flipBtn = new QPushButton(QObject::tr("Flip"), this);
        connect(newBtn, &QPushButton::clicked, this, [this] { startNewGame(); });
        connect(undoBtn, &QPushButton::clicked, this, [this] { undoMove(); });
        connect(flipBtn, &QPushButton::clicked, this, [this] { flipped_ = !flipped_; board_->setFlipped(flipped_); });
        btnRow->addWidget(newBtn);
        btnRow->addWidget(undoBtn);
        btnRow->addWidget(flipBtn);
        side->addLayout(btnRow);

        moveList_ = new QListWidget(this);
        connect(moveList_, &QListWidget::currentRowChanged, this, [this](int row) {
            if (row >= 0 && static_cast<std::size_t>(row + 1) < history_.size()) goToPly(static_cast<std::size_t>(row + 1));
        });
        side->addWidget(moveList_, 1);

        auto* closeBtn = new QPushButton(QObject::tr("Close"), this);
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
        if (onReturnToStandard_) closeBtn->hide();
        side->addWidget(closeBtn);

        root->addLayout(side);

        connect(variantCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { startNewGame(); });
        startNewGame();
    }

    void selectVariantAndMode(variants::VariantKind kind, bool vsAi, bool humanPlaysWhite) {
        if (variantCombo_) {
            const int vIdx = variantCombo_->findData(static_cast<int>(kind));
            if (vIdx >= 0) variantCombo_->setCurrentIndex(vIdx);
        }
        if (modeCombo_) {
            const int targetMode = !vsAi ? 3 : (humanPlaysWhite ? 1 : 2);
            if (targetMode < modeCombo_->count()) modeCombo_->setCurrentIndex(targetMode);
        }
        startNewGame();
    }

    void setAppearance(const BoardAppearance& appearance) {
        if (board_) board_->setAppearance(appearance);
    }
    void stepBack() { undoMove(); }
    void stepForward() {
        if (viewIndex_ + 1 < history_.size()) goToPly(viewIndex_ + 1);
    }
    void toggleFlip() {
        flipped_ = !flipped_;
        if (board_) board_->setFlipped(flipped_);
    }
    void triggerSavePgn() { savePgn(); }
    void triggerExportPdf() { exportPdf(); }

    static QString ruleExplanation(variants::VariantKind kind) {
        switch (kind) {
        case variants::VariantKind::KingOfTheHill:
            return QObject::tr("King of the Hill: Standard chess plus a second win condition — bring your King legally to any of the four center squares (d4, e4, d5, e5) to win immediately.");
        case variants::VariantKind::ThreeCheck:
            return QObject::tr("Three-Check: Standard chess, plus the first player to deliver 3 checks to the opponent's King wins immediately.");
        case variants::VariantKind::RacingKings:
            return QObject::tr("Racing Kings: Checks are strictly forbidden. Race your King to the 8th rank! If White reaches the 8th rank first and Black immediately follows on the next move, the game is a draw.");
        case variants::VariantKind::Horde:
            return QObject::tr("Horde Chess: 36 White pawns (with no King) battle Black's standard army. White wins by checkmating Black; Black wins by capturing every White piece.");
        case variants::VariantKind::Antichess:
            return QObject::tr("Antichess (Losing Chess): Capturing is mandatory whenever possible. There is no check or castling, and Kings may be captured. Win by losing all your pieces or reaching stalemate.");
        case variants::VariantKind::Atomic:
            return QObject::tr("Atomic Chess: Every capture triggers an explosion removing the target square and all adjacent non-pawn pieces. Moves that explode your own King are illegal; exploding the enemy King wins immediately.");
        case variants::VariantKind::NoCastling:
            return QObject::tr("No Castling Chess: Classical chess rules with all castling rights removed for both sides, encouraging fresh hand-crafted King safety.");
        case variants::VariantKind::DoubleFischerRandom:
            return QObject::tr("Double Fischer Random: Both White and Black receive independently randomized Chess960 back ranks, creating asymmetric positions from move 1.");
        case variants::VariantKind::Count:
            break;
        }
        return {};
    }

private:
    static QString dbPath() {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        return QDir(dir).filePath(QStringLiteral("variants_games.json"));
    }

    int aiDepth() const { return std::abs(modeCombo_->currentData().toInt()); }
    bool aiPlaysWhite() const { return modeCombo_->currentData().toInt() < 0; }
    bool aiPlaysBlack() const { return modeCombo_->currentData().toInt() > 0; }

    void startNewGame() {
        const auto kind = static_cast<variants::VariantKind>(variantCombo_->currentData().toInt());
        rulesBox_->setText(ruleExplanation(kind));
        history_.clear();
        moves_.clear();
        moveList_->clear();
        const std::uint32_t seed = QRandomGenerator::global()->generate();
        variants::VariantPosition start(kind, seed);
        initialFen_ = start.toFen();
        history_.push_back(start);
        viewIndex_ = 0;
        flipped_ = aiPlaysWhite();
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
        board_->setLastMove(viewIndex_ > 0 ? std::optional<variants::Move>(moves_[viewIndex_ - 1]) : std::nullopt);
        const bool atLatest = (viewIndex_ + 1 == history_.size());
        board_->setInputAllowed(atLatest && history_.back().outcome() == variants::Outcome::Ongoing);
        updateStatus();
    }

    void undoMove() {
        if (history_.size() <= 1) return;
        const std::size_t pops = (aiDepth() > 0 && history_.size() >= 3) ? 2 : 1;
        for (std::size_t i = 0; i < pops && history_.size() > 1; ++i) {
            history_.pop_back();
            if (!moves_.empty()) moves_.pop_back();
            if (moveList_->count() > 0) delete moveList_->takeItem(moveList_->count() - 1);
        }
        goToPly(history_.size() - 1);
    }

    void applyMove(variants::Move m, bool triggerAi) {
        if (viewIndex_ + 1 != history_.size()) return;
        const auto& before = history_.back();
        const bool wasCap = before.isCaptureMove(m);
        const auto next = before.played(m);
        if (!next) return;

        moves_.push_back(m);
        history_.push_back(*next);
        viewIndex_ = history_.size() - 1;
        const QString prefix = (before.sideToMove() == 'w')
            ? QStringLiteral("%1. ").arg((moves_.size() + 1) / 2)
            : QStringLiteral("%1… ").arg(moves_.size() / 2);
        moveList_->addItem(prefix + QString::fromStdString(variants::VariantPosition::formatUci(m)));
        moveList_->scrollToBottom();
        board_->setLastMove(m);
        board_->setPosition(*next);

        if (playSound_) {
            const auto out = next->outcome();
            if (out == variants::Outcome::WhiteWins || out == variants::Outcome::BlackWins) playSound_(GameSound::Checkmate);
            else if (out == variants::Outcome::Draw) playSound_(GameSound::Draw);
            else if (next->inCheck(next->sideToMove())) playSound_(GameSound::Check);
            else if (m.promotion != '\0') playSound_(GameSound::Promotion);
            else if (m.isCastle) playSound_(GameSound::Castle);
            else if (wasCap) playSound_(GameSound::Capture);
            else playSound_(GameSound::Move);
        }
        updateStatus();
        if (triggerAi) maybeTriggerAi();
    }

    void maybeTriggerAi() {
        const int depth = aiDepth();
        if (depth <= 0 || history_.empty()) return;
        const auto& pos = history_.back();
        if (pos.outcome() != variants::Outcome::Ongoing) return;
        const bool aiTurn = (pos.sideToMove() == 'w' && aiPlaysWhite()) || (pos.sideToMove() == 'b' && aiPlaysBlack());
        if (!aiTurn) return;
        board_->setInputAllowed(false);
        statusLabel_->setText(QObject::tr("Variant AI is thinking…"));
        QTimer::singleShot(110, this, [this, depth] {
            if (history_.empty()) return;
            if (const auto aiMove = variants::findBestMove(history_.back(), depth)) applyMove(*aiMove, false);
            board_->setInputAllowed(history_.back().outcome() == variants::Outcome::Ongoing);
        });
    }

    void updateStatus() {
        const auto& pos = history_[viewIndex_];
        const auto out = pos.outcome();
        QString extra;
        if (pos.kind() == variants::VariantKind::ThreeCheck) {
            extra = QObject::tr("  •  Checks: W %1/3 · B %2/3").arg(pos.whiteChecksGiven()).arg(pos.blackChecksGiven());
        } else if (pos.kind() == variants::VariantKind::Horde) {
            extra = QObject::tr("  •  Horde pieces: %1").arg(pos.countPieces('w'));
        }
        if (out == variants::Outcome::WhiteWins) { statusLabel_->setText(QObject::tr("Game over — White wins!") + extra); board_->setInputAllowed(false); return; }
        if (out == variants::Outcome::BlackWins) { statusLabel_->setText(QObject::tr("Game over — Black wins!") + extra); board_->setInputAllowed(false); return; }
        if (out == variants::Outcome::Draw) { statusLabel_->setText(QObject::tr("Game over — Draw.") + extra); board_->setInputAllowed(false); return; }
        const QString turn = (pos.sideToMove() == 'w') ? QObject::tr("White to move") : QObject::tr("Black to move");
        const QString chk = pos.inCheck(pos.sideToMove()) ? QStringLiteral(" — ") + QObject::tr("Check!") : QString();
        statusLabel_->setText(turn + chk + extra);
    }

    void savePgn() {
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Save Variant PGN"),
            QStringLiteral("zelyrachess-variant.pgn"), QObject::tr("PGN files (*.pgn)"));
        if (path.isEmpty()) return;
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            const auto pgn = variants::VariantPosition::exportPgn(history_.back().kind(), initialFen_, moves_, history_.back().outcome());
            f.write(pgn.data(), static_cast<qint64>(pgn.size()));
        }
    }

    void exportPng() {
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Export Variant Board as PNG"),
            QStringLiteral("zelyrachess-variant.png"), QObject::tr("PNG images (*.png)"));
        if (!path.isEmpty()) (void)board_->grab().save(path, "PNG");
    }

    void exportPdf() {
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Export Variant Report as PDF"),
            QStringLiteral("zelyrachess-variant-report.pdf"), QObject::tr("PDF Documents (*.pdf)"));
        if (path.isEmpty()) return;
        QPdfWriter writer(path);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setResolution(300);
        QPainter p(&writer);
        if (!p.isActive()) return;
        const int margin = 150, contentW = writer.width() - 2 * margin;
        int y = margin;
        p.fillRect(QRect(margin, y, contentW, 200), QColor(15, 23, 42));
        p.setPen(Qt::white);
        p.setFont(QFont(QStringLiteral("Sans"), 17, QFont::Bold));
        p.drawText(QRect(margin + 36, y + 26, contentW - 72, 80), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("ZelyraChess — %1").arg(variantCombo_->currentText()));
        p.setFont(QFont(QStringLiteral("Sans"), 10));
        p.setPen(QColor(203, 213, 225));
        p.drawText(QRect(margin + 36, y + 110, contentW - 72, 60), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("%1  •  %2").arg(statusLabel_->text(), QDate::currentDate().toString(Qt::ISODate)));
        y += 240;
        const QPixmap pix = board_->grab().scaled(1100, 1100, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        p.drawPixmap(margin + (contentW - pix.width()) / 2, y, pix);
        p.end();
    }

    void saveToDb() {
        bool ok = false;
        const QString title = QInputDialog::getText(this, QObject::tr("Save to Variants Database"),
            QObject::tr("Game title:"), QLineEdit::Normal,
            QStringLiteral("%1 — %2").arg(variantCombo_->currentText(), QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm"))), &ok);
        if (!ok || title.trimmed().isEmpty()) return;
        QJsonArray arr;
        QFile rf(dbPath());
        if (rf.open(QIODevice::ReadOnly)) arr = QJsonDocument::fromJson(rf.readAll()).array();
        QJsonObject obj;
        obj.insert(QStringLiteral("title"), title.trimmed());
        obj.insert(QStringLiteral("variant"), variantCombo_->currentText());
        obj.insert(QStringLiteral("plies"), static_cast<int>(moves_.size()));
        obj.insert(QStringLiteral("pgn"), QString::fromStdString(variants::VariantPosition::exportPgn(history_.back().kind(), initialFen_, moves_, history_.back().outcome())));
        arr.prepend(obj);
        QFile wf(dbPath());
        if (wf.open(QIODevice::WriteOnly | QIODevice::Truncate)) wf.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    }

    void openDb() {
        QJsonArray arr;
        QFile rf(dbPath());
        if (rf.open(QIODevice::ReadOnly)) arr = QJsonDocument::fromJson(rf.readAll()).array();
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Variants Database"));
        dlg.resize(520, 380);
        auto* lay = new QVBoxLayout(&dlg);
        auto* list = new QListWidget(&dlg);
        for (int i = 0; i < arr.size(); ++i) {
            const auto o = arr.at(i).toObject();
            list->addItem(QStringLiteral("%1  (%2 plies)").arg(o.value(QStringLiteral("title")).toString()).arg(o.value(QStringLiteral("plies")).toInt()));
        }
        lay->addWidget(list, 1);
        auto* closeBtn = new QPushButton(QObject::tr("Close"), &dlg);
        connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
        lay->addWidget(closeBtn);
        dlg.exec();
    }

    std::function<void(GameSound)> playSound_;
    std::function<void()> onReturnToStandard_;
    VariantBoardWidget* board_ = nullptr;
    QComboBox* variantCombo_ = nullptr;
    QLabel* rulesBox_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QComboBox* modeCombo_ = nullptr;
    QListWidget* moveList_ = nullptr;
    std::string initialFen_;
    std::vector<variants::VariantPosition> history_;
    std::vector<variants::Move> moves_;
    std::size_t viewIndex_ = 0;
    bool flipped_ = false;
};

} // namespace zelyrachess::ui
