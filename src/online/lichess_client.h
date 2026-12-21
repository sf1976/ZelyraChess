#pragma once

#include "core/chess/position.h"
#include "core/game/game.h"
#include "core/notation/uci.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QUrlQuery>
#include <QVector>
#include <functional>
#include <optional>

namespace zelyrachess::online {

struct LichessOngoingGame {
    QString gameId;
    QString opponentName;
    QString myColor; // "white" or "black"
    QString speed;
    bool isMyTurn = false;
};

struct LichessGameState {
    QString gameId;
    QString initialFen = QStringLiteral("startpos");
    QString whiteName;
    QString blackName;
    QString movesUci;
    QString status = QStringLiteral("started");
    QString winner;
    QString speed;
    bool rated = false;
    qint64 whiteTimeMs = 0;
    qint64 blackTimeMs = 0;
    game::Game game{*chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")};
    chess::Position position = *chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    [[nodiscard]] bool isFinished() const {
        return status != QStringLiteral("created") && status != QStringLiteral("started");
    }
};

[[nodiscard]] inline bool rebuildLichessPositionFromMoves(LichessGameState& state) {
    chess::Position startPos = *chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    if (!state.initialFen.isEmpty() && state.initialFen != QStringLiteral("startpos")) {
        const auto parsed = chess::Position::fromFen(state.initialFen.toStdString());
        if (!parsed) return false;
        startPos = *parsed;
    }
    game::Game rebuilt(startPos);
    const QStringList tokens = state.movesUci.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString& token : tokens) {
        const auto move = notation::parseUci(rebuilt.position(), token.toStdString());
        if (!move) return false;
        if (!rebuilt.play(*move)) return false;
    }
    state.position = rebuilt.position();
    state.game = std::move(rebuilt);
    return true;
}

[[nodiscard]] inline QString formatLichessPlayerLabel(const QJsonObject& obj) {
    if (obj.contains(QStringLiteral("aiLevel"))) {
        return QStringLiteral("Stockfish AI (Level %1)").arg(obj.value(QStringLiteral("aiLevel")).toInt());
    }
    const QString name = obj.value(QStringLiteral("name")).toString(obj.value(QStringLiteral("id")).toString(QStringLiteral("?")));
    const int rating = obj.value(QStringLiteral("rating")).toInt(0);
    return rating > 0 ? QStringLiteral("%1 (%2)").arg(name).arg(rating) : name;
}

[[nodiscard]] inline bool parseLichessGameJson(const QByteArray& jsonLine, LichessGameState& state) {
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonLine, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return false;
    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("gameFull")) {
        state.gameId = obj.value(QStringLiteral("id")).toString(state.gameId);
        state.initialFen = obj.value(QStringLiteral("initialFen")).toString(QStringLiteral("startpos"));
        state.whiteName = formatLichessPlayerLabel(obj.value(QStringLiteral("white")).toObject());
        state.blackName = formatLichessPlayerLabel(obj.value(QStringLiteral("black")).toObject());
        state.speed = obj.value(QStringLiteral("speed")).toString();
        state.rated = obj.value(QStringLiteral("rated")).toBool(false);
        const QJsonObject st = obj.value(QStringLiteral("state")).toObject();
        state.movesUci = st.value(QStringLiteral("moves")).toString();
        state.whiteTimeMs = static_cast<qint64>(st.value(QStringLiteral("wtime")).toDouble(0));
        state.blackTimeMs = static_cast<qint64>(st.value(QStringLiteral("btime")).toDouble(0));
        state.status = st.value(QStringLiteral("status")).toString(QStringLiteral("started"));
        state.winner = st.value(QStringLiteral("winner")).toString();
        return rebuildLichessPositionFromMoves(state);
    }

    if (type == QStringLiteral("gameState")) {
        state.movesUci = obj.value(QStringLiteral("moves")).toString();
        state.whiteTimeMs = static_cast<qint64>(obj.value(QStringLiteral("wtime")).toDouble(0));
        state.blackTimeMs = static_cast<qint64>(obj.value(QStringLiteral("btime")).toDouble(0));
        state.status = obj.value(QStringLiteral("status")).toString(QStringLiteral("started"));
        state.winner = obj.value(QStringLiteral("winner")).toString();
        return rebuildLichessPositionFromMoves(state);
    }

    return false;
}

class LichessClient : public QObject {
public:
    std::function<void(const QString&, bool, const QString&)> onAccountVerified;
    std::function<void(const QString&)> onStatusMessage;
    std::function<void(const QVector<LichessOngoingGame>&)> onOngoingGamesReceived;
    std::function<void(const LichessGameState&)> onGameStateUpdated;
    std::function<void(const QString& url, const QString& gameId)> onOpenChallengeCreated;
    std::function<void(const chess::Position& pos, const QString& label)> onTvPositionReceived;

    explicit LichessClient(QObject* parent = nullptr)
        : QObject(parent), network_(new QNetworkAccessManager(this)) {}

    ~LichessClient() override { stopStreams(); }

    void setApiToken(const QString& token) { apiToken_ = token.trimmed(); }
    [[nodiscard]] bool hasToken() const { return !apiToken_.isEmpty(); }
    [[nodiscard]] QString username() const { return username_; }
    [[nodiscard]] const LichessGameState& currentGame() const { return currentGame_; }

    void stopStreams() {
        if (eventStream_) {
            eventStream_->abort();
            eventStream_->deleteLater();
            eventStream_ = nullptr;
        }
        if (gameStream_) {
            gameStream_->abort();
            gameStream_->deleteLater();
            gameStream_ = nullptr;
        }
        if (seekReply_) {
            seekReply_->abort();
            seekReply_->deleteLater();
            seekReply_ = nullptr;
        }
        if (tvStream_) {
            tvStream_->abort();
            tvStream_->deleteLater();
            tvStream_ = nullptr;
        }
        eventBuffer_.clear();
        gameBuffer_.clear();
        tvBuffer_.clear();
    }

    // Watch live Lichess TV top game — works even without a Lichess API token!
    void startLichessTvStream() {
        if (tvStream_) {
            tvStream_->abort();
            tvStream_->deleteLater();
            tvStream_ = nullptr;
        }
        tvBuffer_.clear();
        QNetworkRequest req(QUrl(QStringLiteral("https://lichess.org/api/tv/feed")));
        req.setRawHeader("Accept", "application/x-ndjson");
        req.setRawHeader("User-Agent", "ZelyraChess/1.9.0");
        tvStream_ = network_->get(req);
        if (onStatusMessage) onStatusMessage(QObject::tr("Connecting to live Lichess TV feed…"));
        connect(tvStream_, &QNetworkReply::readyRead, this, [this] {
            if (!tvStream_) return;
            tvBuffer_.append(tvStream_->readAll());
            while (true) {
                const int nl = tvBuffer_.indexOf('\n');
                if (nl < 0) break;
                const QByteArray line = tvBuffer_.left(nl).trimmed();
                tvBuffer_.remove(0, nl + 1);
                if (line.isEmpty()) continue;
                const QJsonObject obj = QJsonDocument::fromJson(line).object();
                const QString type = obj.value(QStringLiteral("t")).toString();
                const QJsonObject d = obj.value(QStringLiteral("d")).toObject();
                const QString fen = d.value(QStringLiteral("fen")).toString();
                if (type == QStringLiteral("featured")) {
                    const QJsonArray players = d.value(QStringLiteral("players")).toArray();
                    QString wName = QStringLiteral("White"), bName = QStringLiteral("Black");
                    for (const QJsonValue& pv : players) {
                        const QJsonObject po = pv.toObject();
                        const QString name = po.value(QStringLiteral("user")).toObject().value(QStringLiteral("name")).toString(QStringLiteral("GM"));
                        const int rating = po.value(QStringLiteral("rating")).toInt(0);
                        const QString lbl = rating > 0 ? QStringLiteral("%1 (%2)").arg(name).arg(rating) : name;
                        if (po.value(QStringLiteral("color")).toString() == QStringLiteral("white")) wName = lbl;
                        else bName = lbl;
                    }
                    tvLabel_ = QObject::tr("Lichess TV Live: %1 vs %2").arg(wName, bName);
                }
                if (!fen.isEmpty()) {
                    const QString fullFen = fen.contains(QLatin1Char(' ')) ? fen : (fen + QStringLiteral(" w - - 0 1"));
                    if (const auto parsed = chess::Position::fromFen(fullFen.toStdString())) {
                        if (onTvPositionReceived) onTvPositionReceived(*parsed, tvLabel_.isEmpty() ? QObject::tr("Lichess TV Live") : tvLabel_);
                    }
                }
            }
        });
    }

    // Create a shareable friend challenge link on Lichess!
    void createOpenChallenge(int clockLimitSeconds, int clockIncrementSeconds) {
        QUrlQuery form;
        form.addQueryItem(QStringLiteral("clock.limit"), QString::number(std::max(60, clockLimitSeconds)));
        form.addQueryItem(QStringLiteral("clock.increment"), QString::number(std::max(0, clockIncrementSeconds)));
        QNetworkRequest req(QUrl(QStringLiteral("https://lichess.org/api/challenge/open")));
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
        req.setRawHeader("User-Agent", "ZelyraChess/1.9.0");
        if (!apiToken_.isEmpty()) req.setRawHeader("Authorization", QByteArray("Bearer ") + apiToken_.toUtf8());
        QNetworkReply* reply = network_->post(req, form.toString(QUrl::FullyEncoded).toUtf8());
        if (onStatusMessage) onStatusMessage(QObject::tr("Creating shareable Lichess friend challenge link…"));
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            const QByteArray body = reply->readAll();
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto err = reply->error();
            reply->deleteLater();
            if (err != QNetworkReply::NoError || status < 200 || status >= 300) {
                if (onStatusMessage) onStatusMessage(QObject::tr("Could not create challenge link (HTTP %1).").arg(status));
                return;
            }
            const QJsonObject obj = QJsonDocument::fromJson(body).object();
            const QJsonObject ch = obj.value(QStringLiteral("challenge")).toObject();
            const QString url = ch.value(QStringLiteral("url")).toString();
            const QString id = ch.value(QStringLiteral("id")).toString();
            if (!url.isEmpty()) {
                if (onOpenChallengeCreated) onOpenChallengeCreated(url, id);
                if (onStatusMessage) onStatusMessage(QObject::tr("Challenge link copied to clipboard: %1").arg(url));
            }
        });
    }

    void verifyAccount(const QString& token) {
        setApiToken(token);
        if (apiToken_.isEmpty()) {
            if (onAccountVerified) onAccountVerified(QString(), false, QObject::tr("Please enter a Lichess Personal API Token (scope: board:play)."));
            return;
        }
        QNetworkReply* reply = network_->get(makeRequest(QStringLiteral("/api/account")));
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            const QByteArray body = reply->readAll();
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto err = reply->error();
            const QString errStr = reply->errorString();
            reply->deleteLater();
            if (err != QNetworkReply::NoError || status < 200 || status >= 300) {
                if (onAccountVerified) onAccountVerified(QString(), false, QObject::tr("Lichess authentication failed (HTTP %1): %2").arg(status).arg(errStr));
                return;
            }
            const QJsonObject obj = QJsonDocument::fromJson(body).object();
            username_ = obj.value(QStringLiteral("username")).toString();
            if (username_.isEmpty()) {
                if (onAccountVerified) onAccountVerified(QString(), false, QObject::tr("Unexpected Lichess response."));
                return;
            }
            if (onAccountVerified) onAccountVerified(username_, true, QObject::tr("Signed in to Lichess as %1.").arg(username_));
            startEventStream();
            fetchOngoingGames();
        });
    }

    void fetchOngoingGames() {
        if (apiToken_.isEmpty()) return;
        QNetworkReply* reply = network_->get(makeRequest(QStringLiteral("/api/account/playing")));
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            const QByteArray body = reply->readAll();
            const auto err = reply->error();
            reply->deleteLater();
            if (err != QNetworkReply::NoError) return;
            QVector<LichessOngoingGame> games;
            const QJsonArray arr = QJsonDocument::fromJson(body).object().value(QStringLiteral("nowPlaying")).toArray();
            for (const QJsonValue& val : arr) {
                const QJsonObject g = val.toObject();
                LichessOngoingGame item;
                item.gameId = g.value(QStringLiteral("gameId")).toString();
                item.opponentName = g.value(QStringLiteral("opponent")).toObject().value(QStringLiteral("username")).toString(QStringLiteral("Opponent"));
                item.myColor = g.value(QStringLiteral("color")).toString(QStringLiteral("white"));
                item.speed = g.value(QStringLiteral("speed")).toString();
                item.isMyTurn = g.value(QStringLiteral("isMyTurn")).toBool(false);
                if (!item.gameId.isEmpty()) games.append(item);
            }
            if (onOngoingGamesReceived) onOngoingGamesReceived(games);
        });
    }

    void startEventStream() {
        if (apiToken_.isEmpty()) return;
        if (eventStream_) {
            eventStream_->abort();
            eventStream_->deleteLater();
            eventStream_ = nullptr;
        }
        eventBuffer_.clear();
        QNetworkRequest req = makeRequest(QStringLiteral("/api/stream/event"));
        req.setRawHeader("Accept", "application/x-ndjson");
        eventStream_ = network_->get(req);
        connect(eventStream_, &QNetworkReply::readyRead, this, [this] {
            if (!eventStream_) return;
            eventBuffer_.append(eventStream_->readAll());
            while (true) {
                const int nl = eventBuffer_.indexOf('\n');
                if (nl < 0) break;
                const QByteArray line = eventBuffer_.left(nl).trimmed();
                eventBuffer_.remove(0, nl + 1);
                if (line.isEmpty()) continue;
                const QJsonObject obj = QJsonDocument::fromJson(line).object();
                const QString type = obj.value(QStringLiteral("type")).toString();
                if (type == QStringLiteral("gameStart")) {
                    const QString id = obj.value(QStringLiteral("game")).toObject().value(QStringLiteral("gameId")).toString(
                        obj.value(QStringLiteral("game")).toObject().value(QStringLiteral("id")).toString());
                    if (!id.isEmpty()) {
                        if (onStatusMessage) onStatusMessage(QObject::tr("Lichess game started: %1").arg(id));
                        streamGame(id);
                    }
                    fetchOngoingGames();
                } else if (type == QStringLiteral("gameFinish")) {
                    fetchOngoingGames();
                }
            }
        });
    }

    void challengeAi(int level, int clockLimitSeconds, int clockIncrementSeconds, const QString& color) {
        if (apiToken_.isEmpty()) {
            if (onStatusMessage) onStatusMessage(QObject::tr("Please sign in with your Lichess API token first."));
            return;
        }
        QUrlQuery form;
        form.addQueryItem(QStringLiteral("level"), QString::number(std::clamp(level, 1, 8)));
        form.addQueryItem(QStringLiteral("clock.limit"), QString::number(std::max(60, clockLimitSeconds)));
        form.addQueryItem(QStringLiteral("clock.increment"), QString::number(std::max(0, clockIncrementSeconds)));
        form.addQueryItem(QStringLiteral("color"), color.isEmpty() ? QStringLiteral("random") : color);

        QNetworkRequest req = makeRequest(QStringLiteral("/api/challenge/ai"));
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
        QNetworkReply* reply = network_->post(req, form.toString(QUrl::FullyEncoded).toUtf8());
        if (onStatusMessage) onStatusMessage(QObject::tr("Starting Lichess Stockfish AI game (Level %1)…").arg(level));
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            const QByteArray body = reply->readAll();
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto err = reply->error();
            reply->deleteLater();
            if (err != QNetworkReply::NoError || status < 200 || status >= 300) {
                if (onStatusMessage) onStatusMessage(QObject::tr("Could not start Lichess AI game (HTTP %1): %2").arg(status).arg(QString::fromUtf8(body).left(200)));
                return;
            }
            const QString id = QJsonDocument::fromJson(body).object().value(QStringLiteral("id")).toString();
            if (!id.isEmpty()) {
                streamGame(id);
                fetchOngoingGames();
            }
        });
    }

    void createSeek(int timeMinutes, int incrementSeconds, bool rated, const QString& color) {
        if (apiToken_.isEmpty()) {
            if (onStatusMessage) onStatusMessage(QObject::tr("Please sign in with your Lichess API token first."));
            return;
        }
        if (seekReply_) {
            seekReply_->abort();
            seekReply_->deleteLater();
            seekReply_ = nullptr;
        }
        // Lichess Board API supports Rapid/Classical real-time seeks (>= 10 min or >= 8 min with increment)
        const int safeMinutes = std::max(10, timeMinutes);
        QUrlQuery form;
        form.addQueryItem(QStringLiteral("rated"), rated ? QStringLiteral("true") : QStringLiteral("false"));
        form.addQueryItem(QStringLiteral("time"), QString::number(safeMinutes));
        form.addQueryItem(QStringLiteral("increment"), QString::number(std::max(0, incrementSeconds)));
        form.addQueryItem(QStringLiteral("variant"), QStringLiteral("standard"));
        form.addQueryItem(QStringLiteral("color"), color.isEmpty() ? QStringLiteral("random") : color);

        QNetworkRequest req = makeRequest(QStringLiteral("/api/board/seek"));
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
        seekReply_ = network_->post(req, form.toString(QUrl::FullyEncoded).toUtf8());
        if (onStatusMessage) onStatusMessage(QObject::tr("Searching for a Lichess opponent (%1+%2, %3)…")
                               .arg(safeMinutes)
                               .arg(incrementSeconds)
                               .arg(rated ? QObject::tr("rated") : QObject::tr("casual")));
        connect(seekReply_, &QNetworkReply::finished, this, [this] {
            if (!seekReply_) return;
            const int status = seekReply_->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QByteArray body = seekReply_->readAll();
            const auto err = seekReply_->error();
            seekReply_->deleteLater();
            seekReply_ = nullptr;
            if (err != QNetworkReply::NoError && err != QNetworkReply::OperationCanceledError) {
                if (onStatusMessage) onStatusMessage(QObject::tr("Lichess seek ended (HTTP %1): %2").arg(status).arg(QString::fromUtf8(body).left(200)));
            }
        });
    }

    void streamGame(const QString& gameId) {
        if (apiToken_.isEmpty() || gameId.trimmed().isEmpty()) return;
        if (gameStream_) {
            gameStream_->abort();
            gameStream_->deleteLater();
            gameStream_ = nullptr;
        }
        gameBuffer_.clear();
        currentGame_ = LichessGameState{};
        currentGame_.gameId = gameId.trimmed();

        QNetworkRequest req = makeRequest(QStringLiteral("/api/board/game/stream/%1").arg(currentGame_.gameId));
        req.setRawHeader("Accept", "application/x-ndjson");
        gameStream_ = network_->get(req);
        if (onStatusMessage) onStatusMessage(QObject::tr("Connected to Lichess game %1.").arg(currentGame_.gameId));
        connect(gameStream_, &QNetworkReply::readyRead, this, [this] {
            if (!gameStream_) return;
            gameBuffer_.append(gameStream_->readAll());
            while (true) {
                const int nl = gameBuffer_.indexOf('\n');
                if (nl < 0) break;
                const QByteArray line = gameBuffer_.left(nl).trimmed();
                gameBuffer_.remove(0, nl + 1);
                if (line.isEmpty()) continue;
                if (parseLichessGameJson(line, currentGame_)) {
                    if (onGameStateUpdated) onGameStateUpdated(currentGame_);
                }
            }
        });
        connect(gameStream_, &QNetworkReply::finished, this, [this] {
            if (!gameStream_) return;
            const auto err = gameStream_->error();
            if (err != QNetworkReply::NoError && err != QNetworkReply::OperationCanceledError) {
                if (onStatusMessage) onStatusMessage(QObject::tr("Lichess game stream closed: %1").arg(gameStream_->errorString()));
            }
        });
    }

    void sendMove(const QString& gameId, const QString& uci) {
        if (apiToken_.isEmpty() || gameId.isEmpty() || uci.isEmpty()) return;
        QNetworkReply* reply = network_->post(makeRequest(QStringLiteral("/api/board/game/%1/move/%2").arg(gameId, uci)), QByteArray());
        connect(reply, &QNetworkReply::finished, this, [this, reply, uci] {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QByteArray body = reply->readAll();
            const auto err = reply->error();
            reply->deleteLater();
            if (err != QNetworkReply::NoError || status < 200 || status >= 300) {
                if (onStatusMessage) onStatusMessage(QObject::tr("Move %1 rejected by Lichess (HTTP %2): %3").arg(uci).arg(status).arg(QString::fromUtf8(body).left(160)));
            }
        });
    }

    void resignGame(const QString& gameId) {
        if (apiToken_.isEmpty() || gameId.isEmpty()) return;
        QNetworkReply* reply = network_->post(makeRequest(QStringLiteral("/api/board/game/%1/resign").arg(gameId)), QByteArray());
        connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
    }

    void offerDraw(const QString& gameId) {
        if (apiToken_.isEmpty() || gameId.isEmpty()) return;
        QNetworkReply* reply = network_->post(makeRequest(QStringLiteral("/api/board/game/%1/draw/yes").arg(gameId)), QByteArray());
        connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
    }

private:
    [[nodiscard]] QNetworkRequest makeRequest(const QString& path) const {
        QNetworkRequest req(QUrl(QStringLiteral("https://lichess.org") + path));
        req.setRawHeader("Authorization", QByteArray("Bearer ") + apiToken_.toUtf8());
        req.setRawHeader("User-Agent", "ZelyraChess/1.6.0");
        return req;
    }

    QNetworkAccessManager* network_ = nullptr;
    QNetworkReply* eventStream_ = nullptr;
    QNetworkReply* gameStream_ = nullptr;
    QNetworkReply* seekReply_ = nullptr;
    QNetworkReply* tvStream_ = nullptr;
    QByteArray eventBuffer_;
    QByteArray gameBuffer_;
    QByteArray tvBuffer_;
    QString tvLabel_;
    QString apiToken_;
    QString username_;
    LichessGameState currentGame_;
};

} // namespace zelyrachess::online
