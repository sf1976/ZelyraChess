#include "database/duplicate_detector.h"

#include "core/chess/position.h"
#include "core/notation/pgn.h"
#include "core/notation/uci.h"
#include "database/database_maintenance.h"

#include <openssl/sha.h>
#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>

namespace zelyrachess::database {
namespace {

DatabaseError makeErr(ErrorCode code, std::string msg, int sqlCode = 0) {
    return DatabaseError{code, sqlCode, std::move(msg)};
}

std::string sha256Hex(std::string_view data) {
    std::array<unsigned char, SHA256_DIGEST_LENGTH> digest{};
    SHA256(reinterpret_cast<const unsigned char*>(data.data()), data.size(), digest.data());
    std::string hex;
    hex.resize(SHA256_DIGEST_LENGTH * 2);
    for (std::size_t i = 0; i < digest.size(); ++i) {
        std::snprintf(hex.data() + i * 2, 3, "%02x", static_cast<unsigned>(digest[i]));
    }
    return hex;
}

std::string colStr(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_NULL) return {};
    const auto* raw = sqlite3_column_text(stmt, col);
    const int len = sqlite3_column_bytes(stmt, col);
    return std::string(reinterpret_cast<const char*>(raw), static_cast<std::size_t>(std::max(len, 0)));
}

std::string normalizeMetaToken(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    bool prevSpace = true;
    for (unsigned char ch : raw) {
        if (std::isspace(ch)) {
            if (!prevSpace) { out.push_back(' '); prevSpace = true; }
        } else {
            out.push_back(static_cast<char>(std::tolower(ch)));
            prevSpace = false;
        }
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

bool isGenericPlaceholder(const std::string& norm) {
    return norm.empty() || norm == "?" || norm == "????.??.??" || norm == "unknown" || norm == "n/a";
}

std::optional<std::string> computeMainlineMoveHash(const notation::PgnGame& game, chess::Position& finalPositionOut) {
    chess::Position pos = game.initialPosition;
    std::string canonical = pos.toFen();
    canonical.push_back('|');
    for (const auto& item : game.mainline.plies) {
        const auto uci = notation::formatUci(pos, item.move);
        if (!uci) return std::nullopt;
        canonical += *uci;
        canonical.push_back(' ');
        const auto next = pos.played(item.move);
        if (!next) return std::nullopt;
        pos = *next;
    }
    finalPositionOut = pos;
    return sha256Hex(canonical);
}

} // namespace

std::size_t populateMissingMoveHashes(
    Database& database, const std::atomic_bool* stop, std::optional<DatabaseError>* errorOut) {
    sqlite3* db = database.rawHandle();
    if (!db || database.schemaVersion() < 8) return 0;

    sqlite3_stmt* sel = nullptr;
    if (sqlite3_prepare_v2(db, "SELECT id, pgn FROM games WHERE deleted_at IS NULL AND move_hash IS NULL", -1, &sel, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = makeErr(ErrorCode::Sqlite, sqlite3_errmsg(db), sqlite3_errcode(db));
        return 0;
    }
    std::vector<std::pair<std::int64_t, std::string>> rows;
    while (sqlite3_step(sel) == SQLITE_ROW) {
        if (stop && stop->load(std::memory_order_relaxed)) break;
        rows.emplace_back(sqlite3_column_int64(sel, 0), colStr(sel, 1));
    }
    sqlite3_finalize(sel);
    if (rows.empty()) return 0;

    if (const auto err = database.executeSql("BEGIN IMMEDIATE")) {
        if (errorOut) *errorOut = err;
        return 0;
    }
    sqlite3_stmt* upd = nullptr;
    if (sqlite3_prepare_v2(db, "UPDATE games SET move_hash=?1 WHERE id=?2", -1, &upd, nullptr) != SQLITE_OK) {
        if (errorOut) *errorOut = makeErr(ErrorCode::Sqlite, sqlite3_errmsg(db), sqlite3_errcode(db));
        (void)database.executeSql("ROLLBACK");
        return 0;
    }
    std::size_t updated = 0;
    for (const auto& [id, pgn] : rows) {
        if (stop && stop->load(std::memory_order_relaxed)) break;
        const auto parsed = notation::parsePgn(pgn);
        if (!parsed) continue;
        chess::Position finalPos = parsed.game->initialPosition;
        const auto hash = computeMainlineMoveHash(*parsed.game, finalPos);
        if (!hash) continue;
        sqlite3_reset(upd);
        sqlite3_bind_text(upd, 1, hash->data(), static_cast<int>(hash->size()), SQLITE_TRANSIENT);
        sqlite3_bind_int64(upd, 2, id);
        if (sqlite3_step(upd) == SQLITE_DONE) ++updated;
    }
    sqlite3_finalize(upd);
    if (const auto err = database.executeSql("COMMIT")) {
        if (errorOut) *errorOut = err;
        (void)database.executeSql("ROLLBACK");
        return 0;
    }
    return updated;
}

DatabaseQualityReport scanDatabaseQuality(Database& database, const std::atomic_bool* stop) {
    DatabaseQualityReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }

    std::optional<DatabaseError> hashErr;
    report.hashesPopulated = populateMissingMoveHashes(database, stop, &hashErr);
    if (hashErr) {
        report.error = hashErr;
        return report;
    }

    const bool hasV8 = database.schemaVersion() >= 8;
    const std::string sql =
        "SELECT g.id, wp.name, bp.name, e.name, g.played_on, g.result, g.ply_count, g.pgn, " +
        std::string(hasV8 ? "g.move_hash" : "NULL") +
        " FROM games g "
        "LEFT JOIN players wp ON wp.id=g.white_player_id "
        "LEFT JOIN players bp ON bp.id=g.black_player_id "
        "LEFT JOIN events e ON e.id=g.event_id " +
        std::string(hasV8 ? "WHERE g.deleted_at IS NULL " : "") +
        "ORDER BY g.id ASC";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = makeErr(ErrorCode::Sqlite, sqlite3_errmsg(db), sqlite3_errcode(db));
        return report;
    }

    std::map<std::string, std::vector<DuplicateGameEntry>> byMoveHash;
    std::map<std::string, std::vector<DuplicateGameEntry>> byMetadataKey;

    while (true) {
        if (stop && stop->load(std::memory_order_relaxed)) {
            report.cancelled = true;
            break;
        }
        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) {
            report.error = makeErr(ErrorCode::Sqlite, sqlite3_errmsg(db), sqlite3_errcode(db));
            break;
        }
        ++report.gamesScanned;

        const auto id = sqlite3_column_int64(stmt, 0);
        const auto white = colStr(stmt, 1);
        const auto black = colStr(stmt, 2);
        const auto event = colStr(stmt, 3);
        const auto playedOn = colStr(stmt, 4);
        const auto result = colStr(stmt, 5);
        const auto storedPlyCount = sqlite3_column_int64(stmt, 6);
        const auto pgn = colStr(stmt, 7);
        auto moveHash = colStr(stmt, 8);

        const auto parsed = notation::parsePgn(pgn);
        const auto effectivePlies = parsed
            ? static_cast<std::int64_t>(parsed.game->mainline.plies.size())
            : storedPlyCount;

        if (effectivePlies == 0 || result == "*") {
            report.incompleteGames.push_back(QualityIssueEntry{
                id, white, black, playedOn, result,
                effectivePlies == 0 ? "No moves recorded (0 plies)" : "Unfinished result (*)"});
        }

        const std::string normW = normalizeMetaToken(white);
        const std::string normB = normalizeMetaToken(black);
        const std::string normD = normalizeMetaToken(playedOn);
        const std::string normR = normalizeMetaToken(result);
        if (!isGenericPlaceholder(normW) && !isGenericPlaceholder(normB) && !isGenericPlaceholder(normD)) {
            const std::string metaKey = normW + "|" + normB + "|" + normD + "|" + normR;
            byMetadataKey[metaKey].push_back(DuplicateGameEntry{id, white, black, event, playedOn, result, effectivePlies});
        }

        if (!parsed) {
            report.malformedPgnGames.push_back(QualityIssueEntry{
                id, white, black, playedOn, result, "Malformed or illegal PGN record"});
            continue;
        }

        chess::Position finalPos = parsed.game->initialPosition;
        const auto computedHash = computeMainlineMoveHash(*parsed.game, finalPos);
        if (moveHash.empty() && computedHash) moveHash = *computedHash;

        if (!moveHash.empty() && effectivePlies > 0) {
            byMoveHash[moveHash].push_back(DuplicateGameEntry{id, white, black, event, playedOn, result, effectivePlies});
        }

        // Check for conflicting checkmate results
        if (finalPos.inCheck(finalPos.sideToMove()) && finalPos.legalMoves().empty()) {
            const std::string expected = (finalPos.sideToMove() == 'b') ? "1-0" : "0-1";
            if (result != expected) {
                report.conflictingResultGames.push_back(QualityIssueEntry{
                    id, white, black, playedOn, result,
                    "Final position is checkmate (" + expected + ") but recorded result is " + result});
            }
        }
    }
    sqlite3_finalize(stmt);

    std::set<std::pair<std::int64_t, std::int64_t>> exactPairs;
    for (auto& [hash, entries] : byMoveHash) {
        if (entries.size() < 2) continue;
        DuplicateMoveGroup group;
        group.moveHash = hash;
        for (std::size_t i = 0; i < entries.size(); ++i) {
            for (std::size_t j = i + 1; j < entries.size(); ++j) {
                exactPairs.insert({std::min(entries[i].gameId, entries[j].gameId),
                                   std::max(entries[i].gameId, entries[j].gameId)});
            }
        }
        for (std::size_t i = 1; i < entries.size(); ++i) {
            if (entries[i].white != entries[0].white || entries[i].black != entries[0].black) {
                group.differsInPlayers = true;
            }
            if (entries[i].event != entries[0].event || entries[i].playedOn != entries[0].playedOn ||
                entries[i].result != entries[0].result) {
                group.differsInMetadata = true;
            }
        }
        group.games = std::move(entries);
        report.duplicateMoveGroups.push_back(std::move(group));
    }

    for (auto& [metaKey, entries] : byMetadataKey) {
        if (entries.size() < 2) continue;
        // Keep only entries that aren't already completely covered by an exact-move duplicate group
        std::vector<DuplicateGameEntry> probable;
        probable.push_back(entries.front());
        for (std::size_t i = 1; i < entries.size(); ++i) {
            const auto pairKey = std::make_pair(
                std::min(entries.front().gameId, entries[i].gameId),
                std::max(entries.front().gameId, entries[i].gameId));
            if (!exactPairs.contains(pairKey)) {
                probable.push_back(entries[i]);
            }
        }
        if (probable.size() < 2) continue;
        ProbableDuplicateGroup group;
        group.matchKey = metaKey;
        group.reason = "Same players, date & result (different move count or moves)";
        group.games = std::move(probable);
        report.probableDuplicateGroups.push_back(std::move(group));
    }
    return report;
}

std::optional<DatabaseError> mergeDuplicatePair(
    Database& database, std::int64_t keepGameId, std::int64_t duplicateGameId) {
    sqlite3* db = database.rawHandle();
    if (!db) return makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
    if (keepGameId <= 0 || duplicateGameId <= 0 || keepGameId == duplicateGameId) {
        return makeErr(ErrorCode::InvalidArgument, "Distinct positive game IDs are required.");
    }
    if (database.schemaVersion() < 8) {
        return makeErr(ErrorCode::UnsupportedSchema, "Merging duplicates requires schema version 8.");
    }

    // Backfill missing metadata on keepGameId from duplicateGameId before soft-deleting duplicateGameId.
    const char* mergeSql =
        "UPDATE games SET "
        "played_on = COALESCE(played_on, (SELECT played_on FROM games WHERE id=?2)), "
        "white_elo = COALESCE(white_elo, (SELECT white_elo FROM games WHERE id=?2)), "
        "black_elo = COALESCE(black_elo, (SELECT black_elo FROM games WHERE id=?2)), "
        "eco = COALESCE(eco, (SELECT eco FROM games WHERE id=?2)), "
        "time_control = COALESCE(time_control, (SELECT time_control FROM games WHERE id=?2)), "
        "source_name = COALESCE(source_name, (SELECT source_name FROM games WHERE id=?2)), "
        "arbiter = COALESCE(arbiter, (SELECT arbiter FROM games WHERE id=?2)), "
        "opening_name = COALESCE(opening_name, (SELECT opening_name FROM games WHERE id=?2)) "
        "WHERE id=?1";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, mergeSql, -1, &stmt, nullptr) != SQLITE_OK) {
        return makeErr(ErrorCode::Sqlite, sqlite3_errmsg(db), sqlite3_errcode(db));
    }
    sqlite3_bind_int64(stmt, 1, keepGameId);
    sqlite3_bind_int64(stmt, 2, duplicateGameId);
    const int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) return makeErr(ErrorCode::Sqlite, sqlite3_errmsg(db), sqlite3_errcode(db));

    const std::array<std::int64_t, 1> toDelete{duplicateGameId};
    const auto delRep = softDeleteGames(database, toDelete);
    return delRep.error;
}

} // namespace zelyrachess::database
