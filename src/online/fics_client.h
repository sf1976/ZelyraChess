#pragma once

#include "core/chess/position.h"

#include <QObject>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QTcpSocket>
#include <functional>
#include <optional>
#include <string>

namespace zelyrachess::online {

struct FicsStyle12State {
    chess::Position position = *chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    QString fen;
    QString whiteName;
    QString blackName;
    int gameNumber = 0;
    int relation = 0; // 1 = playing my move, -1 = playing opponent's move, 0 = observing, 2 = examiner
    int initialMinutes = 0;
    int incrementSeconds = 0;
    int whiteSeconds = 0;
    int blackSeconds = 0;
    int fullMoveNumber = 1;
    QString lastMoveVerbose;
    QString lastMoveSan;
    bool flipped = false;

    [[nodiscard]] bool isPlaying() const { return relation == 1 || relation == -1; }
    [[nodiscard]] bool isMyTurn() const { return relation == 1; }
    [[nodiscard]] bool userPlaysBlack() const {
        if (!isPlaying()) return flipped;
        const bool whiteToMove = position.sideToMove() == 'w';
        return relation == 1 ? !whiteToMove : whiteToMove;
    }
};

[[nodiscard]] inline std::optional<FicsStyle12State> parseFicsStyle12Line(const QString& rawLine) {
    const QString trimmed = rawLine.trimmed();
    if (!trimmed.startsWith(QStringLiteral("<12> "))) return std::nullopt;
    const QStringList tokens = trimmed.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (tokens.size() < 31) return std::nullopt;

    QStringList fenRanks;
    fenRanks.reserve(8);
    for (int r = 1; r <= 8; ++r) {
        const QString& rankStr = tokens[r];
        if (rankStr.size() != 8) return std::nullopt;
        QString fenRank;
        int empty = 0;
        for (const QChar ch : rankStr) {
            if (ch == QLatin1Char('-')) {
                ++empty;
            } else {
                if (empty > 0) {
                    fenRank.append(QString::number(empty));
                    empty = 0;
                }
                fenRank.append(ch);
            }
        }
        if (empty > 0) fenRank.append(QString::number(empty));
        fenRanks.append(fenRank);
    }

    const QString sideToken = tokens[9].toUpper();
    if (sideToken != QStringLiteral("W") && sideToken != QStringLiteral("B")) return std::nullopt;
    const QString sideFen = (sideToken == QStringLiteral("W")) ? QStringLiteral("w") : QStringLiteral("b");

    QString castling;
    if (tokens[11] == QStringLiteral("1")) castling.append(QLatin1Char('K'));
    if (tokens[12] == QStringLiteral("1")) castling.append(QLatin1Char('Q'));
    if (tokens[13] == QStringLiteral("1")) castling.append(QLatin1Char('k'));
    if (tokens[14] == QStringLiteral("1")) castling.append(QLatin1Char('q'));
    if (castling.isEmpty()) castling = QStringLiteral("-");

    bool epOk = false;
    const int epFile = tokens[10].toInt(&epOk);
    QString epSquare = QStringLiteral("-");
    if (epOk && epFile >= 0 && epFile <= 7) {
        const QChar fileChar(static_cast<char>('a' + epFile));
        const QChar rankChar = (sideFen == QStringLiteral("w")) ? QLatin1Char('6') : QLatin1Char('3');
        epSquare = QString(fileChar) + rankChar;
    }

    const int halfmove = std::max(0, tokens[15].toInt());
    const int fullmove = std::max(1, tokens[26].toInt());
    const QString fen = QStringLiteral("%1 %2 %3 %4 %5 %6")
                            .arg(fenRanks.join(QLatin1Char('/')), sideFen, castling, epSquare)
                            .arg(halfmove)
                            .arg(fullmove);

    const auto parsedPos = chess::Position::fromFen(fen.toStdString());
    if (!parsedPos) return std::nullopt;

    FicsStyle12State state;
    state.position = *parsedPos;
    state.fen = fen;
    state.gameNumber = tokens[16].toInt();
    state.whiteName = tokens[17];
    state.blackName = tokens[18];
    state.relation = tokens[19].toInt();
    state.initialMinutes = tokens[20].toInt();
    state.incrementSeconds = tokens[21].toInt();
    state.whiteSeconds = tokens[24].toInt();
    state.blackSeconds = tokens[25].toInt();
    state.fullMoveNumber = fullmove;
    state.lastMoveVerbose = tokens[27];
    state.lastMoveSan = tokens[29];
    state.flipped = tokens[30] == QStringLiteral("1");
    return state;
}

class FicsClient : public QObject {
public:
    std::function<void(bool)> onConnectedChanged;
    std::function<void(const QString&)> onStatusMessage;
    std::function<void(const QString&)> onConsoleLine;
    std::function<void(const FicsStyle12State&)> onBoardStateReceived;
    std::function<void(const QString&)> onGameEnded;

    explicit FicsClient(QObject* parent = nullptr) : QObject(parent), socket_(new QTcpSocket(this)) {
        connect(socket_, &QTcpSocket::connected, this, [this] {
            loginPhase_ = LoginPhase::WaitingLogin;
            lineBuffer_.clear();
            if (onStatusMessage) onStatusMessage(QObject::tr("Connected to %1:%2 — authenticating…").arg(host_).arg(port_));
        });
        connect(socket_, &QTcpSocket::disconnected, this, [this] {
            loggedIn_ = false;
            loginPhase_ = LoginPhase::Idle;
            if (onConnectedChanged) onConnectedChanged(false);
            if (onStatusMessage) onStatusMessage(QObject::tr("Disconnected from FICS."));
        });
        connect(socket_, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
            if (onStatusMessage) onStatusMessage(QObject::tr("FICS connection error: %1").arg(socket_->errorString()));
        });
        connect(socket_, &QTcpSocket::readyRead, this, [this] { onReadyRead(); });
    }

    [[nodiscard]] bool isConnected() const { return socket_->state() == QAbstractSocket::ConnectedState; }
    [[nodiscard]] bool isLoggedIn() const { return loggedIn_; }
    [[nodiscard]] std::optional<FicsStyle12State> lastBoardState() const { return lastState_; }

    void connectToServer(const QString& host, quint16 port, const QString& handle, const QString& password, bool asGuest) {
        disconnectFromServer();
        host_ = host.trimmed().isEmpty() ? QStringLiteral("freechess.org") : host.trimmed();
        port_ = port == 0 ? 5000 : port;
        handle_ = asGuest ? QStringLiteral("guest") : handle.trimmed();
        password_ = asGuest ? QString() : password;
        asGuest_ = asGuest;
        loggedIn_ = false;
        loginPhase_ = LoginPhase::Connecting;
        if (onStatusMessage) onStatusMessage(QObject::tr("Connecting to %1:%2…").arg(host_).arg(port_));
        socket_->connectToHost(host_, port_);
    }

    void disconnectFromServer() {
        password_.clear();
        loggedIn_ = false;
        loginPhase_ = LoginPhase::Idle;
        if (socket_->state() != QAbstractSocket::UnconnectedState) {
            socket_->abort();
        }
    }

    void sendCommand(const QString& command) {
        if (!isConnected()) return;
        const QString clean = command.trimmed();
        if (clean.isEmpty()) return;
        QByteArray bytes = clean.toUtf8();
        bytes.append("\r\n");
        socket_->write(bytes);
        socket_->flush();
    }

    void sendMoveUci(const QString& uci) {
        sendCommand(uci);
    }

    void seekGame(int minutes, int incrementSeconds, bool rated) {
        const QString mode = (asGuest_ || !rated) ? QStringLiteral("unrated") : QStringLiteral("rated");
        sendCommand(QStringLiteral("seek %1 %2 %3").arg(std::max(1, minutes)).arg(std::max(0, incrementSeconds)).arg(mode));
    }

    void requestGamesList() { sendCommand(QStringLiteral("games")); }
    void observeGame(int gameNumber) {
        if (gameNumber > 0) sendCommand(QStringLiteral("observe %1").arg(gameNumber));
    }
    void unobserve() { sendCommand(QStringLiteral("unobserve")); }
    void resign() { sendCommand(QStringLiteral("resign")); }
    void offerDraw() { sendCommand(QStringLiteral("draw")); }

private:
    enum class LoginPhase { Idle, Connecting, WaitingLogin, WaitingPasswordOrReturn, LoggedIn };

    void onReadyRead() {
        lineBuffer_.append(socket_->readAll());

        // Handle telnet/FICS prompts that may arrive without trailing newline
        const QString currentText = QString::fromUtf8(lineBuffer_);
        if (loginPhase_ == LoginPhase::WaitingLogin && currentText.contains(QStringLiteral("login:"), Qt::CaseInsensitive)) {
            writeRawLine(handle_.isEmpty() ? QStringLiteral("guest") : handle_);
            loginPhase_ = LoginPhase::WaitingPasswordOrReturn;
        } else if (loginPhase_ == LoginPhase::WaitingPasswordOrReturn) {
            if (currentText.contains(QStringLiteral("Press return to enter the server as"), Qt::CaseInsensitive)) {
                writeRawLine(QString());
                completeLogin();
            } else if (currentText.contains(QStringLiteral("password:"), Qt::CaseInsensitive)) {
                writeRawLine(password_);
                password_.clear();
                completeLogin();
            }
        }

        while (true) {
            const int nl = lineBuffer_.indexOf('\n');
            if (nl < 0) break;
            QByteArray raw = lineBuffer_.left(nl);
            lineBuffer_.remove(0, nl + 1);
            raw.replace('\r', "");
            const QString line = QString::fromUtf8(raw);
            processLine(line);
        }
    }

    void writeRawLine(const QString& text) {
        QByteArray bytes = text.toUtf8();
        bytes.append("\r\n");
        socket_->write(bytes);
        socket_->flush();
    }

    void completeLogin() {
        if (loggedIn_) return;
        loggedIn_ = true;
        loginPhase_ = LoginPhase::LoggedIn;
        if (onConnectedChanged) onConnectedChanged(true);
        if (onStatusMessage) onStatusMessage(QObject::tr("Logged into FICS (%1). Setting Style 12…").arg(handle_));
        sendCommand(QStringLiteral("set style 12"));
        sendCommand(QStringLiteral("set interface ZelyraChess 1.6.0"));
        sendCommand(QStringLiteral("set seek 0"));
        sendCommand(QStringLiteral("set shout 0"));
        sendCommand(QStringLiteral("set cshout 0"));
    }

    void processLine(const QString& line) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) return;

        if (!loggedIn_ && (trimmed.contains(QStringLiteral("Starting FICS session as"), Qt::CaseInsensitive) ||
                           trimmed.startsWith(QStringLiteral("fics%")))) {
            completeLogin();
        }

        if (trimmed.startsWith(QStringLiteral("<12> "))) {
            if (const auto parsed = parseFicsStyle12Line(trimmed)) {
                lastState_ = *parsed;
                if (onBoardStateReceived) onBoardStateReceived(*parsed);
            }
            return;
        }

        if (trimmed.startsWith(QStringLiteral("{Game ")) &&
            (trimmed.contains(QStringLiteral("1-0")) || trimmed.contains(QStringLiteral("0-1")) ||
             trimmed.contains(QStringLiteral("1/2-1/2")) || trimmed.contains(QStringLiteral("aborted")))) {
            if (onGameEnded) onGameEnded(trimmed);
        }

        if (onConsoleLine) onConsoleLine(line);
    }

    QTcpSocket* socket_ = nullptr;
    QByteArray lineBuffer_;
    QString host_ = QStringLiteral("freechess.org");
    quint16 port_ = 5000;
    QString handle_ = QStringLiteral("guest");
    QString password_;
    bool asGuest_ = true;
    bool loggedIn_ = false;
    LoginPhase loginPhase_ = LoginPhase::Idle;
    std::optional<FicsStyle12State> lastState_;
};

} // namespace zelyrachess::online
