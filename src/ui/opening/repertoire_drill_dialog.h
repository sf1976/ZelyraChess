#pragma once

#include "core/game/game.h"
#include "core/notation/san.h"
#include "opening/repertoire.h"
#include "ui/board/board.h"
#include "ui/themes/board_appearance.h"

#include <QComboBox>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QTimer>
#include <QVBoxLayout>
#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace zelyrachess::ui {

class RepertoireDrillDialog : public QDialog {
public:
    explicit RepertoireDrillDialog(
        const BoardAppearance& appearance,
        const QString& currentBoardPgn,
        QWidget* parent = nullptr)
        : QDialog(parent), currentBoardPgn_(currentBoardPgn) {
        setWindowTitle(QObject::tr("Opening Repertoire Drill Trainer"));
        setObjectName(QStringLiteral("repertoireDrillDialog"));
        resize(820, 620);

        auto* root = new QVBoxLayout(this);

        // Top controls
        auto* topRow = new QHBoxLayout();
        presetCombo_ = new QComboBox(this);
        presetCombo_->setObjectName(QStringLiteral("repertoireDrillPresetCombo"));
        presetCombo_->addItem(QObject::tr("Starter White: Italian & Queen's Gambit"), QStringLiteral("white_starter"));
        presetCombo_->addItem(QObject::tr("Starter Black: Sicilian & Caro-Kann"), QStringLiteral("black_starter"));
        if (!currentBoardPgn_.trimmed().isEmpty()) {
            presetCombo_->addItem(QObject::tr("Current Main Board Game (as White)"), QStringLiteral("board_white"));
            presetCombo_->addItem(QObject::tr("Current Main Board Game (as Black)"), QStringLiteral("board_black"));
        }
        auto* loadPgnBtn = new QPushButton(QObject::tr("Load repertoire PGN…"), this);
        loadPgnBtn->setObjectName(QStringLiteral("repertoireDrillLoadPgnButton"));
        auto* restartBtn = new QPushButton(QObject::tr("Restart line"), this);
        topRow->addWidget(new QLabel(QObject::tr("Repertoire:"), this));
        topRow->addWidget(presetCombo_, 1);
        topRow->addWidget(loadPgnBtn);
        topRow->addWidget(restartBtn);
        root->addLayout(topRow);

        // Board + right status panel
        auto* bodyRow = new QHBoxLayout();
        board_ = new ::Board(this);
        board_->setObjectName(QStringLiteral("repertoireDrillBoard"));
        board_->setMinimumSize(420, 420);
        board_->setBoardAppearance(appearance);
        board_->setHumanInputAllowed(true);
        board_->setMoveRequestHandler([this](chess::Move move) { return handleUserMove(move); });
        bodyRow->addWidget(board_, 1);

        auto* side = new QVBoxLayout();
        statsLabel_ = new QLabel(this);
        statsLabel_->setObjectName(QStringLiteral("repertoireDrillStatsLabel"));
        statsLabel_->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 13px;"));
        statsLabel_->setWordWrap(true);
        side->addWidget(statsLabel_);

        statusLabel_ = new QLabel(this);
        statusLabel_->setObjectName(QStringLiteral("repertoireDrillStatusLabel"));
        statusLabel_->setWordWrap(true);
        statusLabel_->setStyleSheet(QStringLiteral("padding: 8px; border-radius: 6px; background: rgba(15, 118, 110, 0.12);"));
        side->addWidget(statusLabel_);

        lineLabel_ = new QLabel(this);
        lineLabel_->setWordWrap(true);
        side->addWidget(lineLabel_);

        auto* hintBtn = new QPushButton(QObject::tr("Show hint arrow"), this);
        hintBtn->setObjectName(QStringLiteral("repertoireDrillHintButton"));
        auto* nextBtn = new QPushButton(QObject::tr("Next line / review due"), this);
        auto* closeBtn = new QPushButton(QObject::tr("Close"), this);

        side->addWidget(hintBtn);
        side->addWidget(nextBtn);
        side->addStretch();
        side->addWidget(closeBtn);
        bodyRow->addLayout(side);
        root->addLayout(bodyRow, 1);

        connect(presetCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { loadSelectedPreset(); });
        connect(loadPgnBtn, &QPushButton::clicked, this, [this] { loadPgnFile(); });
        connect(restartBtn, &QPushButton::clicked, this, [this] { startNewLine(false); });
        connect(hintBtn, &QPushButton::clicked, this, [this] { showHintArrow(); });
        connect(nextBtn, &QPushButton::clicked, this, [this] { startNewLine(true); });
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

        loadSelectedPreset();
    }

    [[nodiscard]] int correctCount() const { return correctMoves_; }
    [[nodiscard]] int mistakeCount() const { return mistakes_; }

private:
    static QString whiteStarterPgn() {
        return QStringLiteral(
            "[Event \"White Starter 1\"]\n[White \"Repertoire\"]\n[Black \"Opponent\"]\n\n"
            "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O *\n\n"
            "[Event \"White Starter 2\"]\n[White \"Repertoire\"]\n[Black \"Opponent\"]\n\n"
            "1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5 Be7 5. e3 O-O *\n");
    }

    static QString blackStarterPgn() {
        return QStringLiteral(
            "[Event \"Black Starter 1\"]\n[White \"Opponent\"]\n[Black \"Repertoire\"]\n\n"
            "1. e4 c5 2. Nf3 d6 3. d4 cxd4 4. Nxd4 Nf6 5. Nc3 a6 *\n\n"
            "[Event \"Black Starter 2\"]\n[White \"Opponent\"]\n[Black \"Repertoire\"]\n\n"
            "1. e4 c6 2. d4 d5 3. Nc3 dxe4 4. Nxe4 Bf5 5. Ng3 Bg6 *\n");
    }

    void loadSelectedPreset() {
        const QString key = presetCombo_->currentData().toString();
        opening::RepertoireSide side = opening::RepertoireSide::White;
        QString pgn;
        if (key == QStringLiteral("black_starter")) {
            side = opening::RepertoireSide::Black;
            pgn = blackStarterPgn();
        } else if (key == QStringLiteral("board_white")) {
            side = opening::RepertoireSide::White;
            pgn = currentBoardPgn_;
        } else if (key == QStringLiteral("board_black")) {
            side = opening::RepertoireSide::Black;
            pgn = currentBoardPgn_;
        } else {
            side = opening::RepertoireSide::White;
            pgn = whiteStarterPgn();
        }
        loadRepertoireFromPgn(QObject::tr("Repertoire Drill"), side, pgn);
    }

    void loadPgnFile() {
        const QString path = QFileDialog::getOpenFileName(
            this, QObject::tr("Open repertoire PGN"), {}, QObject::tr("PGN files (*.pgn);;All files (*)"));
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) {
            QMessageBox::warning(this, QObject::tr("Repertoire Drill"), QObject::tr("Could not read repertoire PGN."));
            return;
        }
        const auto sideChoice = QMessageBox::question(
            this, QObject::tr("Repertoire color"),
            QObject::tr("Train this repertoire as White? (Click No for Black)"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        const auto side = sideChoice == QMessageBox::Yes ? opening::RepertoireSide::White : opening::RepertoireSide::Black;
        loadRepertoireFromPgn(QFileInfo(path).fileName(), side, QString::fromUtf8(file.readAll()));
    }

    void loadRepertoireFromPgn(const QString& name, opening::RepertoireSide side, const QString& pgnText) {
        auto rep = std::make_unique<opening::Repertoire>(name.toStdString(), side);
        opening::RepertoireError err;
        const QByteArray utf8 = pgnText.toUtf8();
        if (!rep->addPgn(std::string_view(utf8.constData(), static_cast<std::size_t>(utf8.size())), &err) ||
            rep->positionCount() == 0) {
            statusLabel_->setText(QObject::tr("Could not load repertoire: %1").arg(QString::fromStdString(err.message)));
            return;
        }
        repertoire_ = std::move(rep);
        userSide_ = (side == opening::RepertoireSide::White) ? 'w' : 'b';
        reviewQueue_.clear();
        correctMoves_ = 0;
        mistakes_ = 0;
        completedLines_ = 0;
        board_->setFlipped(userSide_ == 'b');
        startNewLine(false);
    }

    void startNewLine(bool preferReview) {
        if (!repertoire_) return;
        board_->clearEngineArrows();
        playedSans_.clear();

        if (preferReview && !reviewQueue_.empty()) {
            const std::string fen = reviewQueue_.front();
            reviewQueue_.pop_front();
            if (const auto pos = chess::Position::fromFen(fen)) {
                board_->loadPosition(*pos);
                statusLabel_->setText(QObject::tr("Spaced-repetition review! Play your prepared repertoire move."));
                updateStats();
                maybePlayOpponentMove();
                return;
            }
        }

        const auto initial = chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        if (initial) board_->loadPosition(*initial);
        statusLabel_->setText(userSide_ == 'w'
            ? QObject::tr("Your move (White): play your prepared opening move.")
            : QObject::tr("Training as Black — waiting for opponent's move…"));
        updateStats();
        maybePlayOpponentMove();
    }

    bool handleUserMove(chess::Move move) {
        if (!repertoire_) return false;
        const auto pos = board_->currentPosition();
        if (pos.sideToMove() != userSide_) return false;

        if (repertoire_->contains(pos, move)) {
            board_->clearEngineArrows();
            const auto san = notation::formatSan(pos, move);
            if (san) playedSans_.push_back(QString::fromStdString(*san));
            ++correctMoves_;
            // Let Board apply the move normally by returning true, then schedule opponent reply.
            QTimer::singleShot(180, this, [this] {
                updateStats();
                maybePlayOpponentMove();
            });
            return true;
        }

        ++mistakes_;
        const std::string fen = pos.toFen();
        if (std::find(reviewQueue_.begin(), reviewQueue_.end(), fen) == reviewQueue_.end()) {
            reviewQueue_.push_back(fen);
        }
        statusLabel_->setText(QObject::tr("Not in your repertoire — try again (added to spaced repetition review)."));
        showHintArrow();
        updateStats();
        return false;
    }

    void maybePlayOpponentMove() {
        if (!repertoire_) return;
        const auto pos = board_->currentPosition();
        const auto candidates = repertoire_->moves(pos);
        if (candidates.empty()) {
            ++completedLines_;
            statusLabel_->setText(QObject::tr("Line completed! Click \"Next line\" to continue practicing."));
            updateStats();
            return;
        }
        if (pos.sideToMove() == userSide_) {
            statusLabel_->setText(QObject::tr("Your turn: play your prepared repertoire move."));
            updateStats();
            return;
        }

        // Weighted/random opponent move from repertoire
        const auto idx = static_cast<std::size_t>(
            QRandomGenerator::global()->bounded(static_cast<quint32>(candidates.size())));
        const auto reply = candidates[idx].move;
        if (const auto next = pos.played(reply)) {
            const auto san = notation::formatSan(pos, reply);
            if (san) playedSans_.push_back(QString::fromStdString(*san));
            board_->loadPosition(*next);
            const auto followUps = repertoire_->moves(*next);
            if (followUps.empty()) {
                ++completedLines_;
                statusLabel_->setText(QObject::tr("Line completed! Click \"Next line\" to continue practicing."));
            } else {
                statusLabel_->setText(QObject::tr("Opponent played %1. Your prepared response?").arg(san ? QString::fromStdString(*san) : QString()));
            }
            updateStats();
        }
    }

    void showHintArrow() {
        if (!repertoire_) return;
        const auto pos = board_->currentPosition();
        const auto moves = repertoire_->moves(pos);
        if (moves.empty()) return;
        const auto m = moves.front().move;
        board_->setEngineArrows({::Board::BoardArrow{m.from, m.to, QColor(22, 163, 74, 210), 1.05}});
    }

    void updateStats() {
        const std::size_t positions = repertoire_ ? repertoire_->positionCount() : 0;
        statsLabel_->setText(
            QObject::tr("Positions: %1  •  Correct: %2  •  Mistakes: %3  •  Lines done: %4  •  Due review: %5")
                .arg(positions)
                .arg(correctMoves_)
                .arg(mistakes_)
                .arg(completedLines_)
                .arg(reviewQueue_.size()));
        lineLabel_->setText(playedSans_.isEmpty()
            ? QObject::tr("Line: (start position)")
            : QObject::tr("Line: %1").arg(playedSans_.join(QLatin1Char(' '))));
    }

    QString currentBoardPgn_;
    std::unique_ptr<opening::Repertoire> repertoire_;
    char userSide_ = 'w';
    std::deque<std::string> reviewQueue_;
    QStringList playedSans_;
    int correctMoves_ = 0;
    int mistakes_ = 0;
    int completedLines_ = 0;

    QComboBox* presetCombo_ = nullptr;
    ::Board* board_ = nullptr;
    QLabel* statsLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* lineLabel_ = nullptr;
};

} // namespace zelyrachess::ui
