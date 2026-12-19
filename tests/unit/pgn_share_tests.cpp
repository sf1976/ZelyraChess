#include "core/chess/position.h"
#include "core/game/game.h"
#include "core/notation/game_pgn.h"
#include "core/notation/pgn.h"
#include "core/notation/uci.h"
#include "services/pgn_share_protocol.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include <iostream>
#include <vector>

using namespace zelyrachess;

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    auto initial = chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    if (!initial) return 1;
    game::Game game(*initial);
    const auto e4 = *notation::parseUci(game.position(), "e2e4");
    if (!game.play(e4)) return 2;
    const auto e5Node = game.currentNodeId();
    const auto e5 = *notation::parseUci(game.position(), "e7e5");
    if (!game.play(e5)) return 3;
    const auto mainlineEndNode = game.currentNodeId();
    if (!game.selectNode(e5Node)) return 4;
    const auto c5 = *notation::parseUci(game.position(), "c7c5");
    if (!game.play(c5)) return 5;
    const auto c5Node = game.currentNodeId();
    if (!game.selectNode(e5Node)) return 25;
    const auto e6 = *notation::parseUci(game.position(), "e7e6");
    if (!game.play(e6)) return 26;
    if (!game.selectNode(0)) return 27;
    const auto d4 = *notation::parseUci(game.position(), "d2d4");
    if (!game.play(d4)) return 28;
    const auto pgn = notation::formatGamePgn(game);
    const auto countOccurrences = [](const std::string& value, const std::string& needle) {
        std::size_t count = 0;
        for (std::size_t at = 0; (at = value.find(needle, at)) != std::string::npos; at += needle.size()) ++count;
        return count;
    };
    if (!pgn || pgn->find("(1... c5 )") == std::string::npos ||
        pgn->find("(1... e6 )") == std::string::npos ||
        pgn->find("(1. d4 )") == std::string::npos ||
        countOccurrences(*pgn, "c5") != 1 || countOccurrences(*pgn, "e6") != 1 ||
        countOccurrences(*pgn, "d4") != 1 ||
        pgn->find("[Result \"*\"]") == std::string::npos || pgn->find("[White \"?\"]") == std::string::npos) {
        std::cerr << (pgn ? *pgn : "game serialization failed") << '\n'; return 6;
    }
    const auto roundTrip = notation::parsePgn(*pgn);
    if (!roundTrip || roundTrip.game->mainline.plies[0].variations.size() != 1 ||
        roundTrip.game->mainline.plies[1].variations.size() != 2) { if (roundTrip.error) std::cerr << roundTrip.error->message << "\n"; return 7; }
    const std::vector<notation::PgnTag> openingTags{{"ECO", "C20"}, {"Opening", "King's Pawn Game"},
                                                     {"Variation", "King's Knight Opening"}, {"Source", "must not be exported"}};
    const auto classifiedPgn = notation::formatGamePgn(game, nullptr, std::nullopt, std::nullopt, openingTags);
    if (!classifiedPgn || classifiedPgn->find("[ECO \"C20\"]") == std::string::npos ||
        classifiedPgn->find("[Opening \"King's Pawn Game\"]") == std::string::npos ||
        classifiedPgn->find("[Variation \"King's Knight Opening\"]") == std::string::npos ||
        classifiedPgn->find("[Source ") != std::string::npos) {
        if (classifiedPgn) std::cerr << *classifiedPgn << '\n';
        return 36;
    }
    const auto chess960Start = chess::Position::chess960Start(518);
    if (!chess960Start) return 37;
    game::Game chess960Game(*chess960Start);
    const auto chess960Pgn = notation::formatGamePgn(chess960Game);
    if (!chess960Pgn || chess960Pgn->find("[Variant \"Chess960\"]") == std::string::npos ||
        chess960Pgn->find("[FEN \"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\"]") == std::string::npos) {
        if (chess960Pgn) std::cerr << *chess960Pgn << '\n';
        return 38;
    }
    const auto chess960RoundTrip = notation::parsePgn(*chess960Pgn);
    if (!chess960RoundTrip || chess960RoundTrip.game->initialPosition.toFen() != chess960Start->toFen()) {
        if (chess960RoundTrip.error) std::cerr << chess960RoundTrip.error->message << '\n';
        return 39;
    }

    // Sharing always exports the mainline result, even if the user has navigated back to the start.
    game::Game mated(*initial);
    for (const auto* uci : {"f2f3", "e7e5", "g2g4", "d8h4"}) {
        const auto move = notation::parseUci(mated.position(), uci);
        if (!move || !mated.play(*move)) return 29;
    }
    const auto mateNode = mated.currentNodeId();
    if (mated.statusAt(mateNode).outcome != game::Outcome::Checkmate || !mated.selectNode(0)) return 30;
    const auto matePgn = notation::formatGamePgn(mated);
    if (!matePgn || matePgn->find("[Result \"0-1\"]") == std::string::npos ||
        matePgn->find(" 0-1") == std::string::npos) return 31;
    game::Game agreedAtStart(*initial);
    if (!agreedAtStart.finish(game::Outcome::DrawAgreed)) return 32;
    const auto agreedPgn = notation::formatGamePgn(agreedAtStart);
    if (!agreedPgn || agreedPgn->find("[Result \"1/2-1/2\"]") == std::string::npos) return 33;
    game::Game flagged(*initial);
    const auto flaggedPgn = notation::formatGamePgn(flagged, nullptr, game::Outcome::WhiteResigned, 0);
    const auto flaggedDrawPgn = notation::formatGamePgn(flagged, nullptr, game::Outcome::DrawAgreed, 0);
    if (!flaggedPgn || flaggedPgn->find("[Result \"0-1\"]") == std::string::npos ||
        !flaggedDrawPgn || flaggedDrawPgn->find("[Result \"1/2-1/2\"]") == std::string::npos) return 34;
    const auto unrelatedVariationTimeout = notation::formatGamePgn(game, nullptr, game::Outcome::WhiteResigned, c5Node);
    const auto mainlineTimeout = notation::formatGamePgn(game, nullptr, game::Outcome::WhiteResigned, mainlineEndNode);
    if (!unrelatedVariationTimeout || unrelatedVariationTimeout->find("[Result \"*\"]") == std::string::npos ||
        !mainlineTimeout || mainlineTimeout->find("[Result \"0-1\"]") == std::string::npos) return 35;

    const QByteArray encoded = QByteArray::fromStdString(*pgn);
    const auto request = services::pgnShareRequestBody(encoded);
    if (!request) return 8;
    QJsonParseError jsonError;
    const auto payload = QJsonDocument::fromJson(*request, &jsonError);
    if (jsonError.error != QJsonParseError::NoError || !payload.isObject() ||
        payload.object().keys() != QStringList{QStringLiteral("pgn")} ||
        payload.object().value(QStringLiteral("pgn")).toString().toUtf8() != encoded) return 9;
    if (services::pgnShareRequestBody(QByteArray(services::kPgnShareMaxBytes + 1, 'x'))) return 10;
    if (services::pgnShareRequestBody(QByteArray(services::kPgnShareMaxBytes, 'x'))) return 11;
    if (!services::pgnShareRequestBody(QByteArray(services::kPgnShareMaxBytes - 128, 'x'))) return 20;

    auto response = services::parsePgnShareResponse(201,
        R"({"viewer_url":"https://zelyra.eu/pgn/AbCdEf"})");
    if (response.status != services::PgnShareResponse::Status::Success) return 12;
    if (services::parsePgnShareResponse(422, "{}").status != services::PgnShareResponse::Status::InvalidPgn) return 13;
    if (services::parsePgnShareResponse(429, "{}").status != services::PgnShareResponse::Status::RateLimited) return 14;
    if (services::parsePgnShareResponse(0, {}, true).status != services::PgnShareResponse::Status::NetworkError) return 15;
    if (services::parsePgnShareResponse(200, "not json").status != services::PgnShareResponse::Status::InvalidResponse) return 16;
    if (services::parsePgnShareResponse(200, R"({"viewer_url":"http://evil.example/"})").status != services::PgnShareResponse::Status::InvalidResponse) return 17;
    if (services::parsePgnShareResponse(200, R"({"viewer_url":"https://evil.zelyra.eu/path"})").status != services::PgnShareResponse::Status::InvalidResponse) return 18;
    if (services::parsePgnShareResponse(200, "{}", false, true).status != services::PgnShareResponse::Status::TooLarge) return 19;

    QTcpServer server;
    if (!server.listen(QHostAddress::LocalHost)) return 21;
    QByteArray received;
    bool requestValidated = false;
    QObject::connect(&server, &QTcpServer::newConnection, &app, [&] {
        auto* socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
            received += socket->readAll();
            const auto headerEnd = received.indexOf("\r\n\r\n");
            if (headerEnd < 0) return;
            const auto header = received.left(headerEnd).toLower();
            const auto lengthStart = header.indexOf("content-length: ");
            if (lengthStart < 0) return;
            const auto lengthEnd = header.indexOf("\r\n", lengthStart);
            bool ok = false;
            const auto contentLength = header.mid(lengthStart + 16,
                (lengthEnd < 0 ? header.size() : lengthEnd) - lengthStart - 16).toInt(&ok);
            if (!ok || received.size() < headerEnd + 4 + contentLength) return;
            const auto requestHeader = received.left(headerEnd);
            const auto requestBody = received.mid(headerEnd + 4, contentLength);
            QJsonParseError parseError;
            const auto requestJson = QJsonDocument::fromJson(requestBody, &parseError);
            requestValidated = parseError.error == QJsonParseError::NoError && requestJson.isObject() &&
                requestJson.object().keys() == QStringList{QStringLiteral("pgn")} &&
                requestJson.object().value(QStringLiteral("pgn")).toString().toUtf8() == encoded &&
                requestHeader.toLower().startsWith("post /pgn-api/games http/1.1") &&
                requestHeader.toLower().contains("content-type: application/json");
            const QByteArray responseBody = R"({"viewer_url":"https://zelyra.eu/pgn/test-link"})";
            socket->write("HTTP/1.1 201 Created\r\nContent-Type: application/json\r\nContent-Length: " +
                QByteArray::number(responseBody.size()) + "\r\nConnection: close\r\n\r\n" + responseBody);
            socket->flush();
        });
    });
    QNetworkAccessManager manager;
    QEventLoop loop;
    auto* reply = services::postPgnShare(manager, encoded,
        QUrl(QStringLiteral("http://127.0.0.1:%1/pgn-api/games").arg(server.serverPort())));
    if (!reply) return 22;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();
    if (!reply->isFinished() || reply->error() != QNetworkReply::NoError || !requestValidated) return 23;
    const auto networkResponse = services::parsePgnShareResponse(
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(), reply->readAll());
    if (networkResponse.status != services::PgnShareResponse::Status::Success) return 24;
    return 0;
}
