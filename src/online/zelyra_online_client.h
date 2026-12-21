#pragma once

#include "core/chess/position.h"
#include "core/game/game.h"
#include "core/notation/san.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <functional>
#include <optional>
#include <vector>

namespace zelyrachess::online {

struct ZelyraOnlineState {
    QString roomCode;
    QString shareUrl;
    QString status;          // "waiting", "active", "finished"
    QString fen;
    QStringList movesSan;
    QString turn;            // "white", "black"
    QString seat;            // "white", "black", or ""
    bool canMove = false;
    bool pinProtected = false;
    bool blackJoined = false;
    QString whiteName;
    QString blackName;
    QString drawOfferBy;
    QString result;
    QString termination;
    int version = 0;
    int whiteTimeMs = 600000;
    int blackTimeMs = 600000;
    int timeControlSeconds = 600;
};

class ZelyraOnlineClient : public QObject {
public:
    static constexpr const char* kDefaultBaseUrl = "https://zelyra.eu";

    std::function<void(const QString&)> onStatusChanged;
    std::function<void(const QString&)> onErrorOccurred;
    std::function<void(const QString&, const QString&, const QString&)> onRoomCreated;
    std::function<void(const ZelyraOnlineState&)> onStateUpdated;

    explicit ZelyraOnlineClient(QObject* parent = nullptr)
        : QObject(parent)
        , nam_(new QNetworkAccessManager(this))
        , pollTimer_(new QTimer(this))
        , matchTimer_(new QTimer(this)) {
        pollTimer_->setInterval(1500);
        connect(pollTimer_, &QTimer::timeout, this, [this] { pollGameState(); });
        matchTimer_->setInterval(2000);
        connect(matchTimer_, &QTimer::timeout, this, [this] { pollMatchmaking(); });
    }

    void setBaseUrl(const QString& url) {
        baseUrl_ = url.trimmed();
        while (baseUrl_.endsWith(QLatin1Char('/'))) baseUrl_.chop(1);
        if (baseUrl_.isEmpty()) baseUrl_ = QString::fromLatin1(kDefaultBaseUrl);
    }

    [[nodiscard]] bool isActive() const {
        return pollTimer_->isActive() || matchTimer_->isActive();
    }

    [[nodiscard]] const ZelyraOnlineState& currentState() const { return state_; }
    [[nodiscard]] QString activeRoomCode() const { return roomCode_; }
    [[nodiscard]] QString activeShareUrl() const { return shareUrl_; }
    [[nodiscard]] QString lastCreatedPin() const { return lastPin_; }

    static QString extractRoomCode(QString input) {
        input = input.trimmed();
        const int slash = input.lastIndexOf(QLatin1Char('/'));
        if (slash >= 0) input = input.mid(slash + 1);
        const int q = input.indexOf(QLatin1Char('?'));
        if (q >= 0) input = input.left(q);
        const int h = input.indexOf(QLatin1Char('#'));
        if (h >= 0) input = input.left(h);
        return input.trimmed();
    }

    void stopAll() {
        pollTimer_->stop();
        matchTimer_->stop();
        queueCode_.clear();
        queueToken_.clear();
        emitStatus(QObject::tr("Disconnected from zelyra.eu"));
    }

    void createPrivateGame(int timeControlSeconds, const QString& joinPin, const QString& playerName) {
        stopAll();
        lastPin_ = joinPin.trimmed();
        QJsonObject body{
            {QStringLiteral("time_control_seconds"), timeControlSeconds},
        };
        if (!lastPin_.isEmpty()) body[QStringLiteral("join_pin")] = lastPin_;
        if (!playerName.trimmed().isEmpty()) body[QStringLiteral("player_name")] = playerName.trimmed();

        emitStatus(QObject::tr("Creating private room on zelyra.eu…"));
        auto* reply = postJson(QStringLiteral("/api/zelyrachess/online/games"), body, QString());
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            reply->deleteLater();
            const auto doc = QJsonDocument::fromJson(reply->readAll());
            const auto obj = doc.object();
            if (reply->error() != QNetworkReply::NoError) {
                emitError(extractError(obj, reply->errorString()));
                return;
            }
            roomCode_ = obj.value(QStringLiteral("room_code")).toString();
            shareUrl_ = obj.value(QStringLiteral("share_url")).toString();
            seatToken_ = obj.value(QStringLiteral("seat_token")).toString();
            if (obj.value(QStringLiteral("state")).isObject()) {
                applyStateObject(obj.value(QStringLiteral("state")).toObject());
            }
            if (onRoomCreated) onRoomCreated(roomCode_, shareUrl_, lastPin_);
            pollTimer_->start();
        });
    }

    void joinPrivateGame(const QString& roomInput, const QString& joinPin, const QString& playerName) {
        const QString code = extractRoomCode(roomInput);
        if (code.isEmpty()) {
            emitError(QObject::tr("Please enter a valid room code or invite link."));
            return;
        }
        stopAll();
        roomCode_ = code;
        shareUrl_ = baseUrl_ + QStringLiteral("/zelyrachess/online/") + code;
        lastPin_ = joinPin.trimmed();
        seatToken_.clear();

        QJsonObject body;
        if (!lastPin_.isEmpty()) body[QStringLiteral("join_pin")] = lastPin_;
        if (!playerName.trimmed().isEmpty()) body[QStringLiteral("player_name")] = playerName.trimmed();

        emitStatus(QObject::tr("Joining private room %1…").arg(code));
        auto* reply = postJson(QStringLiteral("/api/zelyrachess/online/%1/join").arg(code), body, QString());
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            reply->deleteLater();
            const auto doc = QJsonDocument::fromJson(reply->readAll());
            const auto obj = doc.object();
            if (reply->error() != QNetworkReply::NoError) {
                emitError(extractError(obj, reply->errorString()));
                return;
            }
            const QString tok = obj.value(QStringLiteral("seat_token")).toString();
            if (!tok.isEmpty()) seatToken_ = tok;
            applyStateObject(obj);
            if (state_.seat.isEmpty()) {
                emitStatus(QObject::tr("Room is already full (spectator mode)."));
            } else {
                emitStatus(QObject::tr("Joined room %1 as %2.").arg(roomCode_, state_.seat));
            }
            pollTimer_->start();
        });
    }

    void enterMatchmaking(int timeControlSeconds) {
        stopAll();
        QJsonObject body{{QStringLiteral("time_control_seconds"), timeControlSeconds}};
        emitStatus(QObject::tr("Searching for an opponent on zelyra.eu…"));
        auto* reply = postJson(QStringLiteral("/api/zelyrachess/online/matchmaking"), body, QString());
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            reply->deleteLater();
            const auto doc = QJsonDocument::fromJson(reply->readAll());
            const auto obj = doc.object();
            if (reply->error() != QNetworkReply::NoError) {
                emitError(extractError(obj, reply->errorString()));
                return;
            }
            queueCode_ = obj.value(QStringLiteral("queue_code")).toString();
            queueToken_ = obj.value(QStringLiteral("queue_token")).toString();
            const QString st = obj.value(QStringLiteral("status")).toString();
            if (st == QStringLiteral("matched")) {
                handleMatchFound(obj);
            } else {
                emitStatus(QObject::tr("Waiting for opponent on zelyra.eu…"));
                matchTimer_->start();
            }
        });
    }

    void leaveMatchmaking() {
        matchTimer_->stop();
        if (queueCode_.isEmpty() || queueToken_.isEmpty()) return;
        const QString code = queueCode_;
        const QString tok = queueToken_;
        queueCode_.clear();
        queueToken_.clear();
        auto* reply = postJson(QStringLiteral("/api/zelyrachess/online/matchmaking/%1/leave").arg(code), {}, tok);
        connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
        emitStatus(QObject::tr("Matchmaking cancelled."));
    }

    void sendMove(const QString& from, const QString& to, const QString& promotion = {}) {
        if (roomCode_.isEmpty() || seatToken_.isEmpty()) return;
        QJsonObject body{
            {QStringLiteral("from"), from},
            {QStringLiteral("to"), to},
            {QStringLiteral("version"), state_.version},
        };
        if (!promotion.isEmpty()) body[QStringLiteral("promotion")] = promotion.toLower();

        auto* reply = postJson(QStringLiteral("/api/zelyrachess/online/%1/move").arg(roomCode_), body, seatToken_);
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            reply->deleteLater();
            const auto doc = QJsonDocument::fromJson(reply->readAll());
            const auto obj = doc.object();
            if (reply->error() != QNetworkReply::NoError) {
                emitError(extractError(obj, reply->errorString()));
                pollGameState();
                return;
            }
            applyStateObject(obj);
        });
    }

    void offerOrAcceptDraw() {
        sendSimpleAction(QStringLiteral("draw"));
    }

    void resign() {
        sendSimpleAction(QStringLiteral("resign"));
    }

    void pollGameState() {
        if (roomCode_.isEmpty() || pollInFlight_) return;
        pollInFlight_ = true;
        QNetworkRequest req(QUrl(baseUrl_ + QStringLiteral("/api/zelyrachess/online/%1/state").arg(roomCode_)));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ZelyraChess/2.5"));
        req.setRawHeader("Accept", "application/json");
        if (!seatToken_.isEmpty()) req.setRawHeader("X-Seat-Token", seatToken_.toUtf8());
        auto* reply = nam_->get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            pollInFlight_ = false;
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) return;
            const auto doc = QJsonDocument::fromJson(reply->readAll());
            if (doc.isObject()) applyStateObject(doc.object());
        });
    }

    [[nodiscard]] std::optional<game::Game> buildCurrentGame() const {
        const auto start = chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        if (!start) return std::nullopt;
        game::Game g(*start);
        (void)g.setPlayerNames(
            state_.whiteName.isEmpty() ? "Weiß" : state_.whiteName.toStdString(),
            state_.blackName.isEmpty() ? "Schwarz" : state_.blackName.toStdString());
        for (const auto& san : state_.movesSan) {
            const auto mv = notation::parseSan(g.position(), san.toStdString());
            if (!mv || !g.play(*mv)) break;
        }
        return g;
    }

private:
    void emitStatus(const QString& t) { if (onStatusChanged) onStatusChanged(t); }
    void emitError(const QString& t) { if (onErrorOccurred) onErrorOccurred(t); }

    QNetworkReply* postJson(const QString& path, const QJsonObject& body, const QString& token) {
        QNetworkRequest req(QUrl(baseUrl_ + path));
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ZelyraChess/2.5"));
        req.setRawHeader("Accept", "application/json");
        if (!token.isEmpty()) req.setRawHeader("X-Seat-Token", token.toUtf8());
        return nam_->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    }

    void sendSimpleAction(const QString& action) {
        if (roomCode_.isEmpty() || seatToken_.isEmpty()) return;
        auto* reply = postJson(QStringLiteral("/api/zelyrachess/online/%1/%2").arg(roomCode_, action), {}, seatToken_);
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            reply->deleteLater();
            const auto doc = QJsonDocument::fromJson(reply->readAll());
            const auto obj = doc.object();
            if (reply->error() != QNetworkReply::NoError) {
                emitError(extractError(obj, reply->errorString()));
                return;
            }
            applyStateObject(obj);
        });
    }

    void pollMatchmaking() {
        if (queueCode_.isEmpty() || queueToken_.isEmpty()) {
            matchTimer_->stop();
            return;
        }
        QNetworkRequest req(QUrl(baseUrl_ + QStringLiteral("/api/zelyrachess/online/matchmaking/%1").arg(queueCode_)));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ZelyraChess/2.5"));
        req.setRawHeader("Accept", "application/json");
        req.setRawHeader("X-Seat-Token", queueToken_.toUtf8());
        auto* reply = nam_->get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) return;
            const auto obj = QJsonDocument::fromJson(reply->readAll()).object();
            const QString st = obj.value(QStringLiteral("status")).toString();
            if (st == QStringLiteral("matched")) {
                handleMatchFound(obj);
            } else if (st == QStringLiteral("expired") || st == QStringLiteral("cancelled")) {
                matchTimer_->stop();
                emitStatus(QObject::tr("Matchmaking ended (%1).").arg(st));
            }
        });
    }

    void handleMatchFound(const QJsonObject& obj) {
        matchTimer_->stop();
        roomCode_ = obj.value(QStringLiteral("room_code")).toString();
        shareUrl_ = obj.value(QStringLiteral("url")).toString();
        seatToken_ = obj.value(QStringLiteral("seat_token")).toString();
        queueCode_.clear();
        queueToken_.clear();
        emitStatus(QObject::tr("Opponent found! Connected to room %1.").arg(roomCode_));
        pollGameState();
        pollTimer_->start();
    }

    void applyStateObject(const QJsonObject& obj) {
        const QString incomingRoom = obj.value(QStringLiteral("code")).toString(roomCode_);
        const int incomingVersion = obj.value(QStringLiteral("version")).toInt(0);
        if (!state_.roomCode.isEmpty() && incomingRoom == state_.roomCode && incomingVersion < state_.version) {
            return;
        }
        state_.roomCode = incomingRoom;
        state_.shareUrl = baseUrl_ + QStringLiteral("/zelyrachess/online/") + state_.roomCode;
        state_.status = obj.value(QStringLiteral("status")).toString();
        state_.fen = obj.value(QStringLiteral("fen")).toString();
        state_.movesSan.clear();
        for (const auto& m : obj.value(QStringLiteral("moves")).toArray()) {
            if (m.isString()) state_.movesSan.push_back(m.toString());
        }
        state_.turn = obj.value(QStringLiteral("turn")).toString();
        state_.seat = obj.value(QStringLiteral("seat")).toString();
        state_.canMove = obj.value(QStringLiteral("can_move")).toBool(false);
        state_.pinProtected = obj.value(QStringLiteral("pin_protected")).toBool(false);
        state_.blackJoined = obj.value(QStringLiteral("black_joined")).toBool(false);
        state_.whiteName = obj.value(QStringLiteral("white_name")).toString(QStringLiteral("Weiß"));
        state_.blackName = obj.value(QStringLiteral("black_name")).toString(QStringLiteral("Schwarz"));
        state_.drawOfferBy = obj.value(QStringLiteral("draw_offer_by")).toString();
        state_.result = obj.value(QStringLiteral("result")).toString();
        state_.termination = obj.value(QStringLiteral("termination")).toString();
        state_.version = obj.value(QStringLiteral("version")).toInt(0);
        state_.timeControlSeconds = obj.value(QStringLiteral("time_control_seconds")).toInt(600);
        const auto clk = obj.value(QStringLiteral("clock")).toObject();
        state_.whiteTimeMs = clk.value(QStringLiteral("white_ms")).toInt(state_.timeControlSeconds * 1000);
        state_.blackTimeMs = clk.value(QStringLiteral("black_ms")).toInt(state_.timeControlSeconds * 1000);
        if (state_.status == QStringLiteral("finished")) {
            pollTimer_->stop();
        }
        if (onStateUpdated) onStateUpdated(state_);
    }

    static QString extractError(const QJsonObject& obj, const QString& fallback) {
        const QString msg = obj.value(QStringLiteral("message")).toString().trimmed();
        return msg.isEmpty() ? fallback : msg;
    }

    QNetworkAccessManager* nam_ = nullptr;
    QTimer* pollTimer_ = nullptr;
    QTimer* matchTimer_ = nullptr;
    QString baseUrl_ = QString::fromLatin1(kDefaultBaseUrl);
    QString roomCode_;
    QString shareUrl_;
    QString seatToken_;
    QString lastPin_;
    QString queueCode_;
    QString queueToken_;
    bool pollInFlight_ = false;
    ZelyraOnlineState state_;
};

} // namespace zelyrachess::online
