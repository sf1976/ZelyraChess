#pragma once

#include "core/notation/uci.h"
#include "online/fics_client.h"
#include "online/lichess_client.h"
#include "ui/board/board.h"
#include "ui/widgets/dialog_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QTabWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <functional>

namespace zelyrachess::ui {

class OnlinePlayDialog : public QDialog {
public:
    explicit OnlinePlayDialog(
        BoardAppearance appearance,
        std::function<void(const game::Game&, const QString& title)> sendToMainBoard,
        QSettings* settings = nullptr,
        QWidget* parent = nullptr)
        : QDialog(parent)
        , appearance_(std::move(appearance))
        , sendToMainBoard_(std::move(sendToMainBoard))
        , settings_(settings)
        , fics_(new online::FicsClient(this))
        , lichess_(new online::LichessClient(this)) {
        setObjectName(QStringLiteral("onlinePlayDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(tr("Online Chess — FICS & Lichess"));
        resize(1080, 720);
        enableDialogMaximizing(*this);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(8);

        auto* topBar = new QHBoxLayout();
        auto* intro = new QLabel(
            QObject::tr("Play online on FICS (freechess.org) or Lichess (Board API). "
                        "ZelyraChess stays strictly offline until you explicitly connect below."),
            this);
        intro->setWordWrap(true);
        intro->setStyleSheet(QStringLiteral("font-weight: 500;"));
        auto* fullscreenBtn = new QPushButton(QObject::tr("Toggle fullscreen (F11)"), this);
        fullscreenBtn->setObjectName(QStringLiteral("onlineToggleFullscreenBtn"));
        fullscreenBtn->setShortcut(QKeySequence(Qt::Key_F11));
        connect(fullscreenBtn, &QPushButton::clicked, this, [this] {
            if (isFullScreen()) showNormal();
            else showFullScreen();
        });
        topBar->addWidget(intro, 1);
        topBar->addWidget(fullscreenBtn);
        root->addLayout(topBar);

        tabs_ = new QTabWidget(this);
        tabs_->setObjectName(QStringLiteral("onlinePlayTabs"));
        tabs_->addTab(buildFicsTab(), tr("FICS (freechess.org)"));
        tabs_->addTab(buildLichessTab(), tr("Lichess (Board API)"));
        root->addWidget(tabs_, 1);

        wireFicsSignals();
        wireLichessSignals();
    }

    ~OnlinePlayDialog() override {
        if (fics_) fics_->disconnectFromServer();
        if (lichess_) lichess_->stopStreams();
    }

    void setBoardAppearance(const BoardAppearance& appearance) {
        appearance_ = appearance;
        if (ficsBoard_) ficsBoard_->setBoardAppearance(appearance_);
        if (lichessBoard_) lichessBoard_->setBoardAppearance(appearance_);
    }

    void selectTab(int index) {
        if (tabs_ && index >= 0 && index < tabs_->count()) tabs_->setCurrentIndex(index);
    }

    [[nodiscard]] bool isAnyNetworkActive() const {
        return (fics_ && fics_->isConnected());
    }

private:
    static QString formatClockSeconds(int totalSeconds) {
        const int clamped = std::max(0, totalSeconds);
        const int mins = clamped / 60;
        const int secs = clamped % 60;
        return QStringLiteral("%1:%2").arg(mins, 2, 10, QLatin1Char('0')).arg(secs, 2, 10, QLatin1Char('0'));
    }

    QWidget* buildFicsTab() {
        auto* page = new QWidget(this);
        page->setObjectName(QStringLiteral("ficsTabPage"));
        auto* splitter = new QSplitter(Qt::Horizontal, page);
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(4, 4, 4, 4);
        layout->addWidget(splitter);

        // Left: live board + clocks + actions
        auto* leftPane = new QWidget(splitter);
        auto* leftLayout = new QVBoxLayout(leftPane);
        leftLayout->setContentsMargins(0, 0, 6, 0);

        ficsMatchHeader_ = new QLabel(tr("Not connected to FICS"), leftPane);
        ficsMatchHeader_->setObjectName(QStringLiteral("ficsMatchHeader"));
        ficsMatchHeader_->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 13px;"));
        leftLayout->addWidget(ficsMatchHeader_);

        ficsBoard_ = new ::Board(leftPane);
        ficsBoard_->setObjectName(QStringLiteral("ficsBoard"));
        ficsBoard_->setMinimumSize(400, 400);
        ficsBoard_->setBoardAppearance(appearance_);
        ficsBoard_->setHumanInputAllowed(true);
        ficsBoard_->setMoveRequestHandler([this](chess::Move move) -> bool {
            if (!fics_ || !fics_->isConnected()) return false;
            const auto state = fics_->lastBoardState();
            if (!state || !state->isMyTurn()) return false;
            const auto uci = notation::formatUci(state->position, move);
            if (!uci) return false;
            fics_->sendMoveUci(QString::fromStdString(*uci));
            return false; // Wait for authoritative <12> confirmation from FICS
        });
        ficsBoard_->setPremoveIntentHandler([this](std::optional<game::PremoveIntent> intent) {
            ficsPremove_ = std::move(intent);
            ficsBoard_->setPremoveIntent(ficsPremove_);
        });
        leftLayout->addWidget(ficsBoard_, 1);

        auto* boardActions = new QHBoxLayout();
        auto* resignBtn = new QPushButton(tr("Resign"), leftPane);
        auto* drawBtn = new QPushButton(tr("Offer draw"), leftPane);
        auto* flipBtn = new QPushButton(tr("Flip board"), leftPane);
        auto* sendMainBtn = new QPushButton(tr("Send position to main board"), leftPane);
        connect(resignBtn, &QPushButton::clicked, this, [this] { fics_->resign(); });
        connect(drawBtn, &QPushButton::clicked, this, [this] { fics_->offerDraw(); });
        connect(flipBtn, &QPushButton::clicked, this, [this] {
            ficsFlippedManual_ = !ficsFlippedManual_;
            ficsBoard_->setFlipped(ficsFlippedManual_);
        });
        connect(sendMainBtn, &QPushButton::clicked, this, [this] {
            if (!sendToMainBoard_) return;
            if (const auto st = fics_->lastBoardState()) {
                game::Game g(st->position);
                sendToMainBoard_(g, tr("FICS: %1 vs %2").arg(st->whiteName, st->blackName));
            }
        });
        boardActions->addWidget(resignBtn);
        boardActions->addWidget(drawBtn);
        boardActions->addWidget(flipBtn);
        boardActions->addStretch();
        boardActions->addWidget(sendMainBtn);
        leftLayout->addLayout(boardActions);

        // Right: Connection, Matchmaking & Console
        auto* rightPane = new QWidget(splitter);
        auto* rightLayout = new QVBoxLayout(rightPane);
        rightLayout->setContentsMargins(6, 0, 0, 0);

        auto* connBox = new QGroupBox(tr("FICS Connection"), rightPane);
        auto* connForm = new QFormLayout(connBox);
        auto* hostRow = new QHBoxLayout();
        ficsHostEdit_ = new QLineEdit(QStringLiteral("freechess.org"), connBox);
        ficsHostEdit_->setObjectName(QStringLiteral("ficsHostEdit"));
        ficsPortSpin_ = new QSpinBox(connBox);
        ficsPortSpin_->setRange(1, 65535);
        ficsPortSpin_->setValue(5000);
        hostRow->addWidget(ficsHostEdit_, 1);
        hostRow->addWidget(new QLabel(QStringLiteral(":"), connBox));
        hostRow->addWidget(ficsPortSpin_);
        connForm->addRow(tr("Server:"), hostRow);

        ficsGuestCheck_ = new QCheckBox(tr("Login as Guest (no account required)"), connBox);
        ficsGuestCheck_->setChecked(true);
        connForm->addRow(QString(), ficsGuestCheck_);

        ficsHandleEdit_ = new QLineEdit(connBox);
        ficsHandleEdit_->setPlaceholderText(tr("FICS handle"));
        ficsHandleEdit_->setEnabled(false);
        connForm->addRow(tr("Handle:"), ficsHandleEdit_);

        ficsPasswordEdit_ = new QLineEdit(connBox);
        ficsPasswordEdit_->setEchoMode(QLineEdit::Password);
        ficsPasswordEdit_->setPlaceholderText(tr("Password"));
        ficsPasswordEdit_->setEnabled(false);
        connForm->addRow(tr("Password:"), ficsPasswordEdit_);

        connect(ficsGuestCheck_, &QCheckBox::toggled, this, [this](bool guest) {
            ficsHandleEdit_->setEnabled(!guest);
            ficsPasswordEdit_->setEnabled(!guest);
        });

        auto* connBtns = new QHBoxLayout();
        ficsConnectBtn_ = new QPushButton(tr("Connect to FICS"), connBox);
        ficsConnectBtn_->setObjectName(QStringLiteral("ficsConnectBtn"));
        ficsDisconnectBtn_ = new QPushButton(tr("Disconnect"), connBox);
        ficsDisconnectBtn_->setEnabled(false);
        connect(ficsConnectBtn_, &QPushButton::clicked, this, [this] {
            fics_->connectToServer(
                ficsHostEdit_->text(),
                static_cast<quint16>(ficsPortSpin_->value()),
                ficsHandleEdit_->text(),
                ficsPasswordEdit_->text(),
                ficsGuestCheck_->isChecked());
        });
        connect(ficsDisconnectBtn_, &QPushButton::clicked, this, [this] { fics_->disconnectFromServer(); });
        connBtns->addWidget(ficsConnectBtn_);
        connBtns->addWidget(ficsDisconnectBtn_);
        connForm->addRow(connBtns);
        rightLayout->addWidget(connBox);

        auto* playBox = new QGroupBox(tr("Seek & Observe"), rightPane);
        auto* playLayout = new QVBoxLayout(playBox);
        auto* seekRow = new QHBoxLayout();
        ficsMinutesSpin_ = new QSpinBox(playBox);
        ficsMinutesSpin_->setRange(1, 120);
        ficsMinutesSpin_->setValue(5);
        ficsMinutesSpin_->setSuffix(tr(" min"));
        ficsIncSpin_ = new QSpinBox(playBox);
        ficsIncSpin_->setRange(0, 60);
        ficsIncSpin_->setValue(3);
        ficsIncSpin_->setSuffix(tr(" s"));
        ficsRatedCheck_ = new QCheckBox(tr("Rated"), playBox);
        ficsSeekBtn_ = new QPushButton(tr("Seek game"), playBox);
        ficsSeekBtn_->setEnabled(false);
        connect(ficsSeekBtn_, &QPushButton::clicked, this, [this] {
            fics_->seekGame(ficsMinutesSpin_->value(), ficsIncSpin_->value(), ficsRatedCheck_->isChecked());
        });
        seekRow->addWidget(ficsMinutesSpin_);
        seekRow->addWidget(ficsIncSpin_);
        seekRow->addWidget(ficsRatedCheck_);
        seekRow->addWidget(ficsSeekBtn_);
        playLayout->addLayout(seekRow);

        auto* obsRow = new QHBoxLayout();
        ficsGamesBtn_ = new QPushButton(tr("List live games"), playBox);
        ficsGamesBtn_->setEnabled(false);
        ficsMastersBtn_ = new QPushButton(QObject::tr("Top games"), playBox);
        ficsMastersBtn_->setEnabled(false);
        ficsObserveSpin_ = new QSpinBox(playBox);
        ficsObserveSpin_->setRange(1, 99999);
        ficsObserveSpin_->setPrefix(QStringLiteral("#"));
        ficsObserveBtn_ = new QPushButton(tr("Observe"), playBox);
        ficsObserveBtn_->setEnabled(false);
        connect(ficsGamesBtn_, &QPushButton::clicked, this, [this] { fics_->requestGamesList(); });
        connect(ficsMastersBtn_, &QPushButton::clicked, this, [this] { fics_->sendCommand(QStringLiteral("games /b")); });
        connect(ficsObserveBtn_, &QPushButton::clicked, this, [this] { fics_->observeGame(ficsObserveSpin_->value()); });
        obsRow->addWidget(ficsGamesBtn_);
        obsRow->addWidget(ficsMastersBtn_);
        obsRow->addWidget(ficsObserveSpin_);
        obsRow->addWidget(ficsObserveBtn_);
        playLayout->addLayout(obsRow);
        rightLayout->addWidget(playBox);

        ficsConsole_ = new QPlainTextEdit(rightPane);
        ficsConsole_->setObjectName(QStringLiteral("ficsConsole"));
        ficsConsole_->setReadOnly(true);
        ficsConsole_->setMaximumBlockCount(400);
        rightLayout->addWidget(ficsConsole_, 1);

        auto* cmdRow = new QHBoxLayout();
        ficsCmdEdit_ = new QLineEdit(rightPane);
        ficsCmdEdit_->setPlaceholderText(tr("FICS command (e.g. sought, games, finger)…"));
        auto* cmdSendBtn = new QPushButton(tr("Send"), rightPane);
        auto sendFicsCmd = [this] {
            const QString txt = ficsCmdEdit_->text().trimmed();
            if (txt.isEmpty()) return;
            fics_->sendCommand(txt);
            ficsCmdEdit_->clear();
        };
        connect(cmdSendBtn, &QPushButton::clicked, this, sendFicsCmd);
        connect(ficsCmdEdit_, &QLineEdit::returnPressed, this, sendFicsCmd);
        cmdRow->addWidget(ficsCmdEdit_, 1);
        cmdRow->addWidget(cmdSendBtn);
        rightLayout->addLayout(cmdRow);

        splitter->setStretchFactor(0, 3);
        splitter->setStretchFactor(1, 2);
        return page;
    }

    QWidget* buildLichessTab() {
        auto* page = new QWidget(this);
        page->setObjectName(QStringLiteral("lichessTabPage"));
        auto* splitter = new QSplitter(Qt::Horizontal, page);
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(4, 4, 4, 4);
        layout->addWidget(splitter);

        // Left: live board + clocks + actions
        auto* leftPane = new QWidget(splitter);
        auto* leftLayout = new QVBoxLayout(leftPane);
        leftLayout->setContentsMargins(0, 0, 6, 0);

        lichessMatchHeader_ = new QLabel(tr("Not signed in to Lichess"), leftPane);
        lichessMatchHeader_->setObjectName(QStringLiteral("lichessMatchHeader"));
        lichessMatchHeader_->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 13px;"));
        leftLayout->addWidget(lichessMatchHeader_);

        lichessBoard_ = new ::Board(leftPane);
        lichessBoard_->setObjectName(QStringLiteral("lichessBoard"));
        lichessBoard_->setMinimumSize(400, 400);
        lichessBoard_->setBoardAppearance(appearance_);
        lichessBoard_->setHumanInputAllowed(true);
        lichessBoard_->setMoveRequestHandler([this](chess::Move move) -> bool {
            if (!lichess_ || !lichess_->hasToken()) return false;
            const auto& st = lichess_->currentGame();
            if (st.gameId.isEmpty() || st.isFinished()) return false;
            const auto uci = notation::formatUci(st.position, move);
            if (!uci) return false;
            lichess_->sendMove(st.gameId, QString::fromStdString(*uci));
            return false; // Wait for authoritative NDJSON gameState update
        });
        lichessBoard_->setPremoveIntentHandler([this](std::optional<game::PremoveIntent> intent) {
            lichessPremove_ = std::move(intent);
            lichessBoard_->setPremoveIntent(lichessPremove_);
        });
        leftLayout->addWidget(lichessBoard_, 1);

        auto* boardActions = new QHBoxLayout();
        auto* resignBtn = new QPushButton(tr("Resign"), leftPane);
        auto* drawBtn = new QPushButton(tr("Offer draw"), leftPane);
        auto* flipBtn = new QPushButton(tr("Flip board"), leftPane);
        auto* sendMainBtn = new QPushButton(tr("Send game to main board"), leftPane);
        connect(resignBtn, &QPushButton::clicked, this, [this] { lichess_->resignGame(lichess_->currentGame().gameId); });
        connect(drawBtn, &QPushButton::clicked, this, [this] { lichess_->offerDraw(lichess_->currentGame().gameId); });
        connect(flipBtn, &QPushButton::clicked, this, [this] {
            lichessFlippedManual_ = !lichessFlippedManual_;
            lichessBoard_->setFlipped(lichessFlippedManual_);
        });
        connect(sendMainBtn, &QPushButton::clicked, this, [this] {
            if (!sendToMainBoard_) return;
            const auto& st = lichess_->currentGame();
            if (!st.gameId.isEmpty()) {
                sendToMainBoard_(st.game, tr("Lichess: %1 vs %2").arg(st.whiteName, st.blackName));
            }
        });
        boardActions->addWidget(resignBtn);
        boardActions->addWidget(drawBtn);
        boardActions->addWidget(flipBtn);
        boardActions->addStretch();
        boardActions->addWidget(sendMainBtn);
        leftLayout->addLayout(boardActions);

        // Right: Token Auth, AI Challenge, Board API Seek & Active Games
        auto* rightPane = new QWidget(splitter);
        auto* rightLayout = new QVBoxLayout(rightPane);
        rightLayout->setContentsMargins(6, 0, 0, 0);

        auto* authBox = new QGroupBox(tr("Lichess Account (Board API)"), rightPane);
        auto* authLayout = new QVBoxLayout(authBox);
        lichessTokenEdit_ = new QLineEdit(authBox);
        lichessTokenEdit_->setObjectName(QStringLiteral("lichessTokenEdit"));
        lichessTokenEdit_->setEchoMode(QLineEdit::Password);
        lichessTokenEdit_->setPlaceholderText(tr("Personal API Token (scope: board:play)"));
        authLayout->addWidget(lichessTokenEdit_);

        lichessRememberTokenCheck_ = new QCheckBox(QObject::tr("Remember token locally (opt-in)"), authBox);
        lichessRememberTokenCheck_->setObjectName(QStringLiteral("lichessRememberTokenCheck"));
        if (settings_ && settings_->value(QStringLiteral("online/lichessRememberToken_v1"), false).toBool()) {
            lichessRememberTokenCheck_->setChecked(true);
            lichessTokenEdit_->setText(settings_->value(QStringLiteral("online/lichessToken_v1")).toString());
        }
        connect(lichessRememberTokenCheck_, &QCheckBox::toggled, this, [this](bool checked) {
            if (!settings_) return;
            settings_->setValue(QStringLiteral("online/lichessRememberToken_v1"), checked);
            if (checked) settings_->setValue(QStringLiteral("online/lichessToken_v1"), lichessTokenEdit_->text().trimmed());
            else settings_->remove(QStringLiteral("online/lichessToken_v1"));
        });
        authLayout->addWidget(lichessRememberTokenCheck_);

        auto* authBtns = new QHBoxLayout();
        lichessVerifyBtn_ = new QPushButton(tr("Sign in to Lichess"), authBox);
        lichessVerifyBtn_->setObjectName(QStringLiteral("lichessVerifyBtn"));
        auto* createTokenBtn = new QPushButton(tr("Create token on lichess.org…"), authBox);
        connect(lichessVerifyBtn_, &QPushButton::clicked, this, [this] {
            if (settings_ && lichessRememberTokenCheck_ && lichessRememberTokenCheck_->isChecked()) {
                settings_->setValue(QStringLiteral("online/lichessToken_v1"), lichessTokenEdit_->text().trimmed());
            }
            lichess_->verifyAccount(lichessTokenEdit_->text());
        });
        connect(createTokenBtn, &QPushButton::clicked, this, [] {
            QDesktopServices::openUrl(QUrl(QStringLiteral(
                "https://lichess.org/account/oauth/token/create?scopes[]=board:play&description=ZelyraChess")));
        });
        authBtns->addWidget(lichessVerifyBtn_);
        authBtns->addWidget(createTokenBtn);
        authLayout->addLayout(authBtns);

        auto* quickOnlineRow = new QHBoxLayout();
        auto* tvBtn = new QPushButton(QObject::tr("Watch Lichess TV (no login)"), authBox);
        tvBtn->setObjectName(QStringLiteral("lichessWatchTvBtn"));
        auto* friendBtn = new QPushButton(QObject::tr("Create friend challenge link"), authBox);
        friendBtn->setObjectName(QStringLiteral("lichessFriendChallengeBtn"));
        connect(tvBtn, &QPushButton::clicked, this, [this] { lichess_->startLichessTvStream(); });
        connect(friendBtn, &QPushButton::clicked, this, [this] {
            lichess_->createOpenChallenge(lichessSeekMinsSpin_->value() * 60, lichessSeekIncSpin_->value());
        });
        quickOnlineRow->addWidget(tvBtn);
        quickOnlineRow->addWidget(friendBtn);
        authLayout->addLayout(quickOnlineRow);

        lichessStatusLabel_ = new QLabel(tr("Not connected. Token is never stored on disk or logged."), authBox);
        lichessStatusLabel_->setWordWrap(true);
        authLayout->addWidget(lichessStatusLabel_);
        rightLayout->addWidget(authBox);

        auto* aiBox = new QGroupBox(tr("Play vs. Lichess Stockfish AI"), rightPane);
        auto* aiRow = new QHBoxLayout(aiBox);
        lichessAiLevelSpin_ = new QSpinBox(aiBox);
        lichessAiLevelSpin_->setRange(1, 8);
        lichessAiLevelSpin_->setValue(3);
        lichessAiLevelSpin_->setPrefix(tr("Lvl "));
        lichessAiMinsSpin_ = new QSpinBox(aiBox);
        lichessAiMinsSpin_->setRange(3, 60);
        lichessAiMinsSpin_->setValue(10);
        lichessAiMinsSpin_->setSuffix(tr(" min"));
        lichessAiIncSpin_ = new QSpinBox(aiBox);
        lichessAiIncSpin_->setRange(0, 60);
        lichessAiIncSpin_->setValue(5);
        lichessAiIncSpin_->setSuffix(tr(" s"));
        lichessAiColorCombo_ = new QComboBox(aiBox);
        lichessAiColorCombo_->addItem(tr("Random"), QStringLiteral("random"));
        lichessAiColorCombo_->addItem(tr("White"), QStringLiteral("white"));
        lichessAiColorCombo_->addItem(tr("Black"), QStringLiteral("black"));
        lichessAiBtn_ = new QPushButton(tr("Start AI game"), aiBox);
        lichessAiBtn_->setEnabled(false);
        connect(lichessAiBtn_, &QPushButton::clicked, this, [this] {
            lichess_->challengeAi(
                lichessAiLevelSpin_->value(),
                lichessAiMinsSpin_->value() * 60,
                lichessAiIncSpin_->value(),
                lichessAiColorCombo_->currentData().toString());
        });
        aiRow->addWidget(lichessAiLevelSpin_);
        aiRow->addWidget(lichessAiMinsSpin_);
        aiRow->addWidget(lichessAiIncSpin_);
        aiRow->addWidget(lichessAiColorCombo_);
        aiRow->addWidget(lichessAiBtn_);
        rightLayout->addWidget(aiBox);

        auto* seekBox = new QGroupBox(tr("Open Seek (Rapid / Classical, >= 10 min)"), rightPane);
        auto* seekRow = new QHBoxLayout(seekBox);
        lichessSeekMinsSpin_ = new QSpinBox(seekBox);
        lichessSeekMinsSpin_->setRange(10, 60);
        lichessSeekMinsSpin_->setValue(10);
        lichessSeekMinsSpin_->setSuffix(tr(" min"));
        lichessSeekIncSpin_ = new QSpinBox(seekBox);
        lichessSeekIncSpin_->setRange(0, 60);
        lichessSeekIncSpin_->setValue(5);
        lichessSeekIncSpin_->setSuffix(tr(" s"));
        lichessSeekRatedCheck_ = new QCheckBox(tr("Rated"), seekBox);
        lichessSeekBtn_ = new QPushButton(tr("Find opponent"), seekBox);
        lichessSeekBtn_->setEnabled(false);
        connect(lichessSeekBtn_, &QPushButton::clicked, this, [this] {
            lichess_->createSeek(
                lichessSeekMinsSpin_->value(),
                lichessSeekIncSpin_->value(),
                lichessSeekRatedCheck_->isChecked(),
                QStringLiteral("random"));
        });
        seekRow->addWidget(lichessSeekMinsSpin_);
        seekRow->addWidget(lichessSeekIncSpin_);
        seekRow->addWidget(lichessSeekRatedCheck_);
        seekRow->addWidget(lichessSeekBtn_);
        rightLayout->addWidget(seekBox);

        auto* gamesBox = new QGroupBox(tr("Active Lichess Games"), rightPane);
        auto* gamesLayout = new QVBoxLayout(gamesBox);
        lichessGamesList_ = new QListWidget(gamesBox);
        lichessGamesList_->setObjectName(QStringLiteral("lichessGamesList"));
        gamesLayout->addWidget(lichessGamesList_, 1);
        auto* refreshGamesBtn = new QPushButton(tr("Refresh active games"), gamesBox);
        connect(refreshGamesBtn, &QPushButton::clicked, this, [this] { lichess_->fetchOngoingGames(); });
        connect(lichessGamesList_, &QListWidget::itemActivated, this, [this](QListWidgetItem* item) {
            if (!item) return;
            const QString id = item->data(Qt::UserRole).toString();
            if (!id.isEmpty()) lichess_->streamGame(id);
        });
        gamesLayout->addWidget(refreshGamesBtn);
        rightLayout->addWidget(gamesBox, 1);

        splitter->setStretchFactor(0, 3);
        splitter->setStretchFactor(1, 2);
        return page;
    }

    void wireFicsSignals() {
        fics_->onConnectedChanged = [this](bool connected) {
            ficsConnectBtn_->setEnabled(!connected);
            ficsDisconnectBtn_->setEnabled(connected);
            ficsSeekBtn_->setEnabled(connected);
            ficsGamesBtn_->setEnabled(connected);
            if (ficsMastersBtn_) ficsMastersBtn_->setEnabled(connected);
            ficsObserveBtn_->setEnabled(connected);
            if (!connected) {
                ficsMatchHeader_->setText(QObject::tr("Not connected to FICS"));
            }
        };
        fics_->onStatusMessage = [this](const QString& msg) {
            ficsConsole_->appendPlainText(QStringLiteral("[ZelyraChess] ") + msg);
            if (!fics_->lastBoardState()) {
                ficsMatchHeader_->setText(msg);
            }
        };
        fics_->onConsoleLine = [this](const QString& line) {
            ficsConsole_->appendPlainText(line);
        };
        fics_->onBoardStateReceived = [this](const online::FicsStyle12State& st) {
            ficsBoard_->loadPosition(st.position);
            if (st.isPlaying()) {
                ficsFlippedManual_ = st.userPlaysBlack();
                ficsBoard_->setFlipped(ficsFlippedManual_);
                const char mySide = st.userPlaysBlack() ? 'b' : 'w';
                ficsBoard_->setPremoveInputEnabled(!st.isMyTurn(), mySide);
                if (st.isMyTurn() && ficsPremove_) {
                    const auto premove = *ficsPremove_;
                    ficsPremove_.reset();
                    ficsBoard_->setPremoveIntent(std::nullopt);
                    if (const auto match = findLegalPremove(st.position, premove)) {
                        if (const auto uci = notation::formatUci(st.position, *match)) {
                            fics_->sendMoveUci(QString::fromStdString(*uci));
                        }
                    }
                }
            } else {
                ficsPremove_.reset();
                ficsBoard_->setPremoveInputEnabled(false, 'w');
                ficsBoard_->setPremoveIntent(std::nullopt);
            }
            const QString turnHint = st.isPlaying()
                ? (st.isMyTurn() ? QObject::tr("Your turn") : QObject::tr("Opponent's turn (Premove ready)"))
                : QObject::tr("Observing #%1").arg(st.gameNumber);
            ficsMatchHeader_->setText(
                QObject::tr("%1 (%2) vs %3 (%4)  •  %5")
                    .arg(st.whiteName, formatClockSeconds(st.whiteSeconds), st.blackName, formatClockSeconds(st.blackSeconds), turnHint));
        };
        fics_->onGameEnded = [this](const QString& summary) {
            ficsPremove_.reset();
            ficsBoard_->setPremoveInputEnabled(false, 'w');
            ficsBoard_->setPremoveIntent(std::nullopt);
            ficsMatchHeader_->setText(summary);
        };
    }

    void wireLichessSignals() {
        lichess_->onAccountVerified = [this](const QString& user, bool ok, const QString& msg) {
            lichessStatusLabel_->setText(msg);
            lichessAiBtn_->setEnabled(ok);
            lichessSeekBtn_->setEnabled(ok);
            if (ok) {
                lichessMatchHeader_->setText(QObject::tr("Signed in as %1 — start or select a game").arg(user));
            }
        };
        lichess_->onStatusMessage = [this](const QString& msg) {
            lichessStatusLabel_->setText(msg);
        };
        lichess_->onOngoingGamesReceived = [this](const QVector<online::LichessOngoingGame>& games) {
            lichessGamesList_->clear();
            for (const auto& g : games) {
                const QString label = QObject::tr("%1 vs %2 (%3) — %4")
                                          .arg(lichess_->username(), g.opponentName, g.speed,
                                               g.isMyTurn ? QObject::tr("Your turn") : QObject::tr("Waiting"));
                auto* item = new QListWidgetItem(label, lichessGamesList_);
                item->setData(Qt::UserRole, g.gameId);
            }
        };
        lichess_->onGameStateUpdated = [this](const online::LichessGameState& st) {
            lichessBoard_->loadGame(st.game);
            char mySide = '\0';
            if (!lichess_->username().isEmpty() && st.blackName.startsWith(lichess_->username(), Qt::CaseInsensitive)) {
                lichessFlippedManual_ = true;
                lichessBoard_->setFlipped(true);
                mySide = 'b';
            } else if (!lichess_->username().isEmpty() && st.whiteName.startsWith(lichess_->username(), Qt::CaseInsensitive)) {
                lichessFlippedManual_ = false;
                lichessBoard_->setFlipped(false);
                mySide = 'w';
            }
            const bool isPlaying = mySide != '\0' && !st.isFinished() && !st.gameId.isEmpty();
            const bool isMyTurn = isPlaying && st.position.sideToMove() == mySide;
            if (isPlaying) {
                lichessBoard_->setPremoveInputEnabled(!isMyTurn, mySide);
                if (isMyTurn && lichessPremove_) {
                    const auto premove = *lichessPremove_;
                    lichessPremove_.reset();
                    lichessBoard_->setPremoveIntent(std::nullopt);
                    if (const auto match = findLegalPremove(st.position, premove)) {
                        if (const auto uci = notation::formatUci(st.position, *match)) {
                            lichess_->sendMove(st.gameId, QString::fromStdString(*uci));
                        }
                    }
                }
            } else {
                lichessPremove_.reset();
                lichessBoard_->setPremoveInputEnabled(false, 'w');
                lichessBoard_->setPremoveIntent(std::nullopt);
            }
            const QString wClock = formatClockSeconds(static_cast<int>(st.whiteTimeMs / 1000));
            const QString bClock = formatClockSeconds(static_cast<int>(st.blackTimeMs / 1000));
            const QString statusTxt = st.isFinished()
                ? QObject::tr("Finished (%1%2)").arg(st.status, st.winner.isEmpty() ? QString() : QStringLiteral(", ") + st.winner)
                : (isPlaying && !isMyTurn
                    ? QObject::tr("Opponent's turn (Premove ready)")
                    : (st.position.sideToMove() == 'w' ? QObject::tr("White to move") : QObject::tr("Black to move")));
            lichessMatchHeader_->setText(
                QObject::tr("%1 (%2) vs %3 (%4)  •  %5")
                    .arg(st.whiteName, wClock, st.blackName, bClock, statusTxt));
        };
        lichess_->onOpenChallengeCreated = [this](const QString& url, const QString&) {
            if (auto* cb = QApplication::clipboard()) cb->setText(url);
        };
        lichess_->onTvPositionReceived = [this](const chess::Position& pos, const QString& label) {
            lichessBoard_->loadPosition(pos);
            lichessMatchHeader_->setText(label);
        };
    }

    static std::optional<chess::Move> findLegalPremove(const chess::Position& pos, const game::PremoveIntent& intent) {
        std::optional<chess::Move> fallback;
        for (const auto& m : pos.legalMoves()) {
            if (m.from != intent.from || m.to != intent.to) continue;
            if (m.promotion == 'q' || m.promotion == 'Q' || m.promotion == '\0') return m;
            if (!fallback) fallback = m;
        }
        return fallback;
    }

    BoardAppearance appearance_;
    std::optional<game::PremoveIntent> ficsPremove_;
    std::optional<game::PremoveIntent> lichessPremove_;
    std::function<void(const game::Game&, const QString&)> sendToMainBoard_;
    QSettings* settings_ = nullptr;
    online::FicsClient* fics_ = nullptr;
    online::LichessClient* lichess_ = nullptr;

    QTabWidget* tabs_ = nullptr;

    // FICS widgets
    ::Board* ficsBoard_ = nullptr;
    QLabel* ficsMatchHeader_ = nullptr;
    QLineEdit* ficsHostEdit_ = nullptr;
    QSpinBox* ficsPortSpin_ = nullptr;
    QCheckBox* ficsGuestCheck_ = nullptr;
    QLineEdit* ficsHandleEdit_ = nullptr;
    QLineEdit* ficsPasswordEdit_ = nullptr;
    QPushButton* ficsConnectBtn_ = nullptr;
    QPushButton* ficsDisconnectBtn_ = nullptr;
    QSpinBox* ficsMinutesSpin_ = nullptr;
    QSpinBox* ficsIncSpin_ = nullptr;
    QCheckBox* ficsRatedCheck_ = nullptr;
    QPushButton* ficsSeekBtn_ = nullptr;
    QPushButton* ficsGamesBtn_ = nullptr;
    QPushButton* ficsMastersBtn_ = nullptr;
    QSpinBox* ficsObserveSpin_ = nullptr;
    QPushButton* ficsObserveBtn_ = nullptr;
    QPlainTextEdit* ficsConsole_ = nullptr;
    QLineEdit* ficsCmdEdit_ = nullptr;
    bool ficsFlippedManual_ = false;

    // Lichess widgets
    ::Board* lichessBoard_ = nullptr;
    QLabel* lichessMatchHeader_ = nullptr;
    QLineEdit* lichessTokenEdit_ = nullptr;
    QCheckBox* lichessRememberTokenCheck_ = nullptr;
    QPushButton* lichessVerifyBtn_ = nullptr;
    QLabel* lichessStatusLabel_ = nullptr;
    QSpinBox* lichessAiLevelSpin_ = nullptr;
    QSpinBox* lichessAiMinsSpin_ = nullptr;
    QSpinBox* lichessAiIncSpin_ = nullptr;
    QComboBox* lichessAiColorCombo_ = nullptr;
    QPushButton* lichessAiBtn_ = nullptr;
    QSpinBox* lichessSeekMinsSpin_ = nullptr;
    QSpinBox* lichessSeekIncSpin_ = nullptr;
    QCheckBox* lichessSeekRatedCheck_ = nullptr;
    QPushButton* lichessSeekBtn_ = nullptr;
    QListWidget* lichessGamesList_ = nullptr;
    bool lichessFlippedManual_ = false;
};

} // namespace zelyrachess::ui
