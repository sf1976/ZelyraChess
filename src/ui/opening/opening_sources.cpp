#include "ui/opening/opening_sources.h"

#include "core/notation/uci.h"
#include "database/game_search.h"
#include "database/pgn_import.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QUrlQuery>

#include <algorithm>
#include <iterator>

namespace zelyrachess::ui {
namespace {
constexpr std::size_t maxImportGames = 10000;
constexpr std::size_t maxSampleGames = 20000;

QString sourceMessage(const char* key) { return QCoreApplication::translate("OpeningSources", key); }

std::optional<opening::OpeningMoveStatistics> counts(const QJsonObject& value, char side) {
    constexpr auto maxCount = 1'000'000'000'000LL;
    const auto white = value.value("white").toInteger(-1);
    const auto black = value.value("black").toInteger(-1);
    const auto draws = value.value("draws").toInteger(-1);
    if (white < 0 || black < 0 || draws < 0 || white > maxCount || black > maxCount || draws > maxCount)
        return std::nullopt;
    const auto w = static_cast<std::uint64_t>(white);
    const auto b = static_cast<std::uint64_t>(black);
    const auto d = static_cast<std::uint64_t>(draws);
    return opening::OpeningMoveStatistics{w + b + d, side == 'w' ? w : b, d, side == 'w' ? b : w, 0};
}
} // namespace

std::expected<BookImport, QString> importBookPgn(const QString& path, const std::atomic_bool& stop) {
    const QFileInfo source(path);
    if (!source.isFile() || source.size() > 64 * 1024 * 1024)
        return std::unexpected(sourceMessage("Choose a regular PGN file of at most 64 MiB."));
    QTemporaryDir directory;
    if (!directory.isValid()) return std::unexpected(directory.errorString());
    database::Database db;
    if (const auto error = db.open(directory.filePath("import.sqlite").toStdString()))
        return std::unexpected(QString::fromStdString(error->message));
    database::PgnImportOptions options;
    options.shouldCancel = [&](auto games) { return stop.load() || games > maxImportGames; };
    const auto imported = db.importPgnFile(path.toStdString(), options);
    if (imported.fatalError) return std::unexpected(QString::fromStdString(imported.fatalError->message));
    if (imported.cancelled) return std::unexpected(sourceMessage("PGN import cancelled or over the 10,000-game limit."));

    BookImport result;
    result.rejected = imported.gamesRejected;
    const auto read = db.visitGamePgns({}, [&](auto, std::string_view pgn) {
        if (stop.load()) return false;
        const auto game = notation::parsePgn(pgn);
        if (!game || game.game->initialPosition.isChess960()) { ++result.rejected; return true; }
        std::vector<chess::Move> moves;
        for (const auto& ply : game.game->mainline.plies) {
            if (moves.size() == openingImportPlies) break;
            moves.push_back(ply.move);
        }
        const auto newEntries = opening::bookLine(game.game->initialPosition, moves, openingImportPlies, 1);
        if (!newEntries || newEntries->empty()) { ++result.rejected; return true; }
        result.entries.insert(result.entries.end(), newEntries->begin(), newEntries->end());
        ++result.games;
        return true;
    });
    if (read.error) return std::unexpected(QString::fromStdString(read.error->message));
    if (stop.load()) return std::unexpected(sourceMessage("Operation cancelled."));
    if (result.entries.empty()) return std::unexpected(sourceMessage("The PGN contains no usable standard-chess moves."));
    return result;
}

std::expected<LocalOpeningStats, QString> readLocalOpeningStats(
    const QString& path, const chess::Position& position, const std::atomic_bool& stop) {
    if (!QFileInfo(path).isFile()) return std::unexpected(sourceMessage("Choose an existing chess database."));
    database::Database db;
    if (const auto error = db.openReadOnly(path.toStdString())) return std::unexpected(QString::fromStdString(error->message));
    opening::OpeningSample sample(position);
    LocalOpeningStats result;
    const auto read = db.visitGamePgns({}, [&](auto, std::string_view pgn) {
        if (stop.load()) return false;
        if (result.games == maxSampleGames) { result.limited = true; return false; }
        ++result.games;
        if (const auto game = notation::parsePgn(pgn)) sample.add(*game.game);
        return true;
    });
    if (read.error) return std::unexpected(QString::fromStdString(read.error->message));
    if (stop.load()) return std::unexpected(sourceMessage("Operation cancelled."));
    result.moves = sample.moves();
    return result;
}

QUrl onlineOpeningUrl(const chess::Position& position) {
    QUrl url(QStringLiteral("https://explorer.lichess.org/lichess"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("variant"), QStringLiteral("standard"));
    query.addQueryItem(QStringLiteral("fen"), QString::fromStdString(position.toFen()));
    query.addQueryItem(QStringLiteral("moves"), QStringLiteral("24"));
    query.addQueryItem(QStringLiteral("topGames"), QStringLiteral("0"));
    query.addQueryItem(QStringLiteral("recentGames"), QStringLiteral("0"));
    url.setQuery(query);
    return url;
}

bool validOnlineOpeningToken(const QByteArray& token) {
    return !token.isEmpty() && token.size() <= 512 && std::ranges::all_of(token, [](char byte) {
        return (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') || (byte >= '0' && byte <= '9')
            || byte == '_' || byte == '-' || byte == '.' || byte == '~' || byte == '+' || byte == '/' || byte == '=';
    });
}

std::optional<QNetworkRequest> onlineOpeningRequest(const chess::Position& position, const QByteArray& token) {
    if (position.isChess960() || !validOnlineOpeningToken(token)) return std::nullopt;
    QNetworkRequest request(onlineOpeningUrl(position));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::AuthenticationReuseAttribute, QNetworkRequest::Manual);
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("Authorization", "Bearer " + token);
    request.setRawHeader("User-Agent", "ZelyraChess opening advisor");
    request.setTransferTimeout(10000);
    return request;
}

std::expected<OnlineOpeningStats, QString> readOnlineOpeningStats(
    const QByteArray& response, const chess::Position& position) {
    const auto invalid = [] { return std::unexpected(sourceMessage("Invalid Lichess explorer response.")); };
    if (response.size() > openingResponseLimit || position.isChess960()) return invalid();
    const auto document = QJsonDocument::fromJson(response);
    if (!document.isObject()) return invalid();
    const auto root = document.object();
    const auto total = counts(root, position.sideToMove());
    const auto movesValue = root.value("moves");
    if (!total || !movesValue.isArray() || movesValue.toArray().size() > 24) return invalid();
    OnlineOpeningStats result;
    result.games = total->games;
    std::uint64_t remaining = total->games;
    for (const auto& value : movesValue.toArray()) {
        const auto entry = value.toObject();
        const auto uci = entry.value("uci").toString();
        if (uci.size() < 4 || uci.size() > 5) return invalid();
        // Lichess uses king-to-rook castling UCI, even for this endpoint's standard chess.
        auto move = notation::parseUci(position, uci.toStdString());
        if (!move) for (const auto& candidate : position.legalMoves()) {
            const auto rook = position.castlingRookFrom(candidate);
            if (!rook) continue;
            const auto standard = notation::formatUci(position, candidate);
            if (!standard) continue;
            auto castle = standard->substr(0, 2);
            castle.push_back(static_cast<char>('a' + *rook % 8));
            castle.push_back(static_cast<char>('1' + *rook / 8));
            if (uci == QString::fromStdString(castle)) { move = candidate; break; }
        }
        const auto stats = counts(entry, position.sideToMove());
        if (!move || !stats || stats->games > remaining ||
            std::ranges::find(result.moves, *move, &opening::ObservedMove::move) != result.moves.end())
            return invalid();
        remaining -= stats->games;
        result.moves.push_back({*move, *stats});
    }
    return result;
}

} // namespace zelyrachess::ui
