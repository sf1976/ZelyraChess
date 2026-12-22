#include "database/database_maintenance.h"
#include "database/duplicate_detector.h"
#include "database/position_search.h"
#include "core/notation/pgn.h"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <system_error>

namespace zelyrachess::database {
namespace {

DatabaseError makeError(ErrorCode code, std::string message, int sqliteCode = 0) {
    return DatabaseError{code, sqliteCode, std::move(message)};
}

DatabaseError sqliteErr(sqlite3* db, std::string_view context) {
    return makeError(ErrorCode::Sqlite,
                     std::string(context) + ": " + (db ? sqlite3_errmsg(db) : "SQLite error"),
                     db ? sqlite3_errcode(db) : SQLITE_ERROR);
}

std::optional<std::string> columnText(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_NULL) return std::nullopt;
    const auto* raw = sqlite3_column_text(stmt, col);
    const int len = sqlite3_column_bytes(stmt, col);
    return std::string(reinterpret_cast<const char*>(raw), static_cast<std::size_t>(std::max(len, 0)));
}

std::optional<int> columnInt(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_NULL) return std::nullopt;
    return sqlite3_column_int(stmt, col);
}

void bindOptionalText(sqlite3_stmt* stmt, int index, const std::optional<std::string>& value) {
    if (!value) {
        sqlite3_bind_null(stmt, index);
    } else {
        sqlite3_bind_text(stmt, index, value->data(), static_cast<int>(value->size()), SQLITE_TRANSIENT);
    }
}

void bindOptionalInt(sqlite3_stmt* stmt, int index, const std::optional<int>& value) {
    if (!value) {
        sqlite3_bind_null(stmt, index);
    } else {
        sqlite3_bind_int(stmt, index, *value);
    }
}

std::optional<std::int64_t> ensurePlayer(sqlite3* targetDb, const std::optional<std::string>& name,
                                         std::optional<DatabaseError>& errorOut) {
    if (!name || name->empty()) return std::nullopt;
    sqlite3_stmt* findStmt = nullptr;
    if (sqlite3_prepare_v2(targetDb, "SELECT id FROM players WHERE name=?1 COLLATE NOCASE LIMIT 1", -1, &findStmt, nullptr) != SQLITE_OK) {
        errorOut = sqliteErr(targetDb, "Could not query target players");
        return std::nullopt;
    }
    sqlite3_bind_text(findStmt, 1, name->data(), static_cast<int>(name->size()), SQLITE_TRANSIENT);
    if (sqlite3_step(findStmt) == SQLITE_ROW) {
        const auto id = sqlite3_column_int64(findStmt, 0);
        sqlite3_finalize(findStmt);
        return id;
    }
    sqlite3_finalize(findStmt);

    sqlite3_stmt* insStmt = nullptr;
    if (sqlite3_prepare_v2(targetDb, "INSERT INTO players(name) VALUES(?1)", -1, &insStmt, nullptr) != SQLITE_OK) {
        errorOut = sqliteErr(targetDb, "Could not insert target player");
        return std::nullopt;
    }
    sqlite3_bind_text(insStmt, 1, name->data(), static_cast<int>(name->size()), SQLITE_TRANSIENT);
    const int rc = sqlite3_step(insStmt);
    sqlite3_finalize(insStmt);
    if (rc != SQLITE_DONE) {
        errorOut = sqliteErr(targetDb, "Could not insert target player");
        return std::nullopt;
    }
    return sqlite3_last_insert_rowid(targetDb);
}

std::optional<std::int64_t> ensureEvent(sqlite3* targetDb, const std::optional<std::string>& name,
                                        const std::optional<std::string>& site,
                                        const std::optional<std::string>& startDate,
                                        std::optional<DatabaseError>& errorOut) {
    if (!name || name->empty()) return std::nullopt;
    sqlite3_stmt* findStmt = nullptr;
    if (sqlite3_prepare_v2(targetDb,
                           "SELECT id FROM events WHERE name=?1 COLLATE NOCASE AND site IS ?2 AND start_date IS ?3 LIMIT 1",
                           -1, &findStmt, nullptr) != SQLITE_OK) {
        errorOut = sqliteErr(targetDb, "Could not query target events");
        return std::nullopt;
    }
    sqlite3_bind_text(findStmt, 1, name->data(), static_cast<int>(name->size()), SQLITE_TRANSIENT);
    bindOptionalText(findStmt, 2, site);
    bindOptionalText(findStmt, 3, startDate);
    if (sqlite3_step(findStmt) == SQLITE_ROW) {
        const auto id = sqlite3_column_int64(findStmt, 0);
        sqlite3_finalize(findStmt);
        return id;
    }
    sqlite3_finalize(findStmt);

    sqlite3_stmt* insStmt = nullptr;
    if (sqlite3_prepare_v2(targetDb, "INSERT INTO events(name, site, start_date) VALUES(?1, ?2, ?3)", -1, &insStmt, nullptr) != SQLITE_OK) {
        errorOut = sqliteErr(targetDb, "Could not insert target event");
        return std::nullopt;
    }
    sqlite3_bind_text(insStmt, 1, name->data(), static_cast<int>(name->size()), SQLITE_TRANSIENT);
    bindOptionalText(insStmt, 2, site);
    bindOptionalText(insStmt, 3, startDate);
    const int rc = sqlite3_step(insStmt);
    sqlite3_finalize(insStmt);
    if (rc != SQLITE_DONE) {
        errorOut = sqliteErr(targetDb, "Could not insert target event");
        return std::nullopt;
    }
    return sqlite3_last_insert_rowid(targetDb);
}

bool hasPgnExtension(const std::filesystem::path& p) {
    auto ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return ext == ".pgn";
}

} // namespace

DatabaseStatisticsReport computeDatabaseStatistics(const Database& database) {
    DatabaseStatisticsReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }

    const bool hasV8 = database.schemaVersion() >= 8;
    const std::string activeClause = hasV8 ? " WHERE deleted_at IS NULL" : "";

    auto runInt = [&](const std::string& sql, std::int64_t& out) -> bool {
        if (const auto err = database.scalarInt64(sql, out)) {
            report.error = err;
            return false;
        }
        return true;
    };

    if (!runInt("SELECT count(*) FROM games" + activeClause, report.stats.activeGames)) return report;
    if (hasV8) {
        if (!runInt("SELECT count(*) FROM games WHERE deleted_at IS NOT NULL", report.stats.deletedGames)) return report;
    }
    if (!runInt("SELECT count(*) FROM players", report.stats.playerCount)) return report;
    if (!runInt("SELECT count(*) FROM events", report.stats.eventCount)) return report;
    if (!runInt("SELECT count(*) FROM games" + activeClause + (hasV8 ? " AND" : " WHERE") + " result='1-0'", report.stats.whiteWins)) return report;
    if (!runInt("SELECT count(*) FROM games" + activeClause + (hasV8 ? " AND" : " WHERE") + " result='0-1'", report.stats.blackWins)) return report;
    if (!runInt("SELECT count(*) FROM games" + activeClause + (hasV8 ? " AND" : " WHERE") + " result='1/2-1/2'", report.stats.draws)) return report;
    if (!runInt("SELECT count(*) FROM games" + activeClause + (hasV8 ? " AND" : " WHERE") + " result='*'", report.stats.unfinishedGames)) return report;
    if (!runInt("SELECT count(*) FROM games" + activeClause + (hasV8 ? " AND" : " WHERE") + " eco IS NOT NULL AND length(eco) >= 3", report.stats.gamesWithEco)) return report;
    if (database.schemaVersion() >= 5) {
        if (!runInt("SELECT count(*) FROM pending_position_index", report.stats.pendingPositionIndexGames)) return report;
    }
    if (database.schemaVersion() >= 3) {
        if (!runInt("SELECT count(*) FROM game_positions", report.stats.indexedPositionRows)) return report;
    }

    const std::string aggSql =
        "SELECT min(played_on), max(played_on), "
        "avg(CASE WHEN white_elo IS NOT NULL AND black_elo IS NOT NULL THEN (white_elo + black_elo) / 2.0 "
        "         WHEN white_elo IS NOT NULL THEN white_elo "
        "         WHEN black_elo IS NOT NULL THEN black_elo ELSE NULL END) "
        "FROM games" + activeClause;
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, aggSql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            report.stats.earliestDate = columnText(stmt, 0);
            report.stats.latestDate = columnText(stmt, 1);
            if (sqlite3_column_type(stmt, 2) != SQLITE_NULL) {
                report.stats.averageElo = sqlite3_column_double(stmt, 2);
            }
        }
        sqlite3_finalize(stmt);
    }

    std::error_code ec;
    const auto sz = std::filesystem::file_size(database.path(), ec);
    if (!ec) report.stats.fileSizeBytes = sz;
    return report;
}

DatabaseOperationReport softDeleteGames(Database& database, std::span<const std::int64_t> gameIds) {
    DatabaseOperationReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    if (database.schemaVersion() < 8) {
        report.error = makeError(ErrorCode::UnsupportedSchema, "Soft delete requires schema version 8 or newer.");
        return report;
    }
    if (gameIds.empty()) return report;

    if (const auto err = database.executeSql("BEGIN IMMEDIATE")) {
        report.error = err;
        return report;
    }
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, "UPDATE games SET deleted_at = strftime('%Y-%m-%dT%H:%M:%fZ','now') WHERE id = ?1 AND deleted_at IS NULL",
                           -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = sqliteErr(db, "Could not prepare soft-delete statement");
        (void)database.executeSql("ROLLBACK");
        return report;
    }
    for (const auto id : gameIds) {
        sqlite3_reset(stmt);
        sqlite3_bind_int64(stmt, 1, id);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            report.error = sqliteErr(db, "Could not soft-delete game");
            sqlite3_finalize(stmt);
            (void)database.executeSql("ROLLBACK");
            return report;
        }
        report.affectedRows += static_cast<std::size_t>(std::max(0, sqlite3_changes(db)));
    }
    sqlite3_finalize(stmt);
    if (const auto err = database.executeSql("COMMIT")) {
        report.error = err;
        (void)database.executeSql("ROLLBACK");
    }
    return report;
}

DatabaseOperationReport restoreDeletedGames(Database& database, std::span<const std::int64_t> gameIds) {
    DatabaseOperationReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    if (database.schemaVersion() < 8) {
        report.error = makeError(ErrorCode::UnsupportedSchema, "Restoring deleted games requires schema version 8 or newer.");
        return report;
    }
    if (const auto err = database.executeSql("BEGIN IMMEDIATE")) {
        report.error = err;
        return report;
    }
    if (gameIds.empty()) {
        if (const auto err = database.executeSql("UPDATE games SET deleted_at = NULL WHERE deleted_at IS NOT NULL")) {
            report.error = err;
            (void)database.executeSql("ROLLBACK");
            return report;
        }
        report.affectedRows = static_cast<std::size_t>(std::max(0, sqlite3_changes(db)));
    } else {
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, "UPDATE games SET deleted_at = NULL WHERE id = ?1 AND deleted_at IS NOT NULL",
                               -1, &stmt, nullptr) != SQLITE_OK) {
            report.error = sqliteErr(db, "Could not prepare restore statement");
            (void)database.executeSql("ROLLBACK");
            return report;
        }
        for (const auto id : gameIds) {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, id);
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                report.error = sqliteErr(db, "Could not restore deleted game");
                sqlite3_finalize(stmt);
                (void)database.executeSql("ROLLBACK");
                return report;
            }
            report.affectedRows += static_cast<std::size_t>(std::max(0, sqlite3_changes(db)));
        }
        sqlite3_finalize(stmt);
    }
    if (const auto err = database.executeSql("COMMIT")) {
        report.error = err;
        (void)database.executeSql("ROLLBACK");
    }
    return report;
}

DatabaseOperationReport purgeDeletedGames(Database& database, std::span<const std::int64_t> gameIds) {
    DatabaseOperationReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    if (database.schemaVersion() < 8) {
        report.error = makeError(ErrorCode::UnsupportedSchema, "Purging deleted games requires schema version 8 or newer.");
        return report;
    }
    if (const auto err = database.executeSql("BEGIN IMMEDIATE")) {
        report.error = err;
        return report;
    }
    if (gameIds.empty()) {
        if (const auto err = database.executeSql("DELETE FROM games WHERE deleted_at IS NOT NULL")) {
            report.error = err;
            (void)database.executeSql("ROLLBACK");
            return report;
        }
        report.affectedRows = static_cast<std::size_t>(std::max(0, sqlite3_changes(db)));
    } else {
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, "DELETE FROM games WHERE id = ?1 AND deleted_at IS NOT NULL", -1, &stmt, nullptr) != SQLITE_OK) {
            report.error = sqliteErr(db, "Could not prepare purge statement");
            (void)database.executeSql("ROLLBACK");
            return report;
        }
        for (const auto id : gameIds) {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, id);
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                report.error = sqliteErr(db, "Could not purge deleted game");
                sqlite3_finalize(stmt);
                (void)database.executeSql("ROLLBACK");
                return report;
            }
            report.affectedRows += static_cast<std::size_t>(std::max(0, sqlite3_changes(db)));
        }
        sqlite3_finalize(stmt);
    }
    if (const auto err = database.executeSql("COMMIT")) {
        report.error = err;
        (void)database.executeSql("ROLLBACK");
    }
    return report;
}

GameSearchReport listDeletedGames(const Database& database, std::size_t limit, std::size_t offset) {
    GameSearchReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    if (database.schemaVersion() < 8) return report;

    if (const auto err = database.scalarInt64("SELECT count(*) FROM games WHERE deleted_at IS NOT NULL", report.totalMatches)) {
        report.error = err;
        return report;
    }
    const char* sql =
        "SELECT g.id, g.played_on, wp.name, bp.name, g.white_elo, g.black_elo, g.eco, e.name, g.round, g.result, e.site, g.ply_count "
        "FROM games g "
        "LEFT JOIN players wp ON wp.id = g.white_player_id "
        "LEFT JOIN players bp ON bp.id = g.black_player_id "
        "LEFT JOIN events e ON e.id = g.event_id "
        "WHERE g.deleted_at IS NOT NULL "
        "ORDER BY g.deleted_at DESC, g.id DESC LIMIT ?1 OFFSET ?2";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = sqliteErr(db, "Could not list deleted games");
        return report;
    }
    sqlite3_bind_int64(stmt, 1, static_cast<std::int64_t>(limit));
    sqlite3_bind_int64(stmt, 2, static_cast<std::int64_t>(offset));
    while (true) {
        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) {
            report.error = sqliteErr(db, "Could not read deleted games");
            report.games.clear();
            break;
        }
        GameSummary s;
        s.id = sqlite3_column_int64(stmt, 0);
        s.playedOn = columnText(stmt, 1);
        s.white = columnText(stmt, 2);
        s.black = columnText(stmt, 3);
        s.whiteElo = columnInt(stmt, 4);
        s.blackElo = columnInt(stmt, 5);
        s.eco = columnText(stmt, 6);
        s.event = columnText(stmt, 7);
        s.round = columnText(stmt, 8);
        s.result = columnText(stmt, 9).value_or("*");
        s.site = columnText(stmt, 10);
        s.plyCount = sqlite3_column_int64(stmt, 11);
        report.games.push_back(std::move(s));
    }
    sqlite3_finalize(stmt);
    return report;
}

DatabaseTransferReport copyGamesToDatabase(
    const Database& source, Database& target, std::span<const std::int64_t> gameIds,
    bool skipDuplicates, const std::atomic_bool* stop) {
    DatabaseTransferReport report;
    sqlite3* srcDb = source.rawHandle();
    sqlite3* dstDb = target.rawHandle();
    if (!srcDb || !dstDb) {
        report.error = makeError(ErrorCode::InvalidState, "Both source and target databases must be open.", SQLITE_MISUSE);
        return report;
    }
    if (srcDb == dstDb) {
        report.error = makeError(ErrorCode::InvalidArgument, "Source and target databases must be different.");
        return report;
    }

    const bool srcHasV8 = source.schemaVersion() >= 8;
    const bool dstHasV8 = target.schemaVersion() >= 8;

    const std::string selectSql = srcHasV8
        ? "SELECT g.id, wp.name, bp.name, e.name, e.site, e.start_date, "
          "g.played_on, g.round, g.result, g.white_elo, g.black_elo, g.eco, g.variant, g.start_fen, g.ply_count, g.pgn, g.source_sha256, "
          "g.time_control, g.source_name, g.arbiter, g.opening_name, g.custom_fields_json, g.move_hash "
          "FROM games g "
          "LEFT JOIN players wp ON wp.id = g.white_player_id "
          "LEFT JOIN players bp ON bp.id = g.black_player_id "
          "LEFT JOIN events e ON e.id = g.event_id "
          "WHERE g.id = ?1"
        : "SELECT g.id, wp.name, bp.name, e.name, e.site, e.start_date, "
          "g.played_on, g.round, g.result, g.white_elo, g.black_elo, g.eco, g.variant, g.start_fen, g.ply_count, g.pgn, g.source_sha256 "
          "FROM games g "
          "LEFT JOIN players wp ON wp.id = g.white_player_id "
          "LEFT JOIN players bp ON bp.id = g.black_player_id "
          "LEFT JOIN events e ON e.id = g.event_id "
          "WHERE g.id = ?1";

    const char* insertSql = dstHasV8
        ? "INSERT INTO games(event_id, white_player_id, black_player_id, played_on, round, result, white_elo, black_elo, eco, variant, start_fen, ply_count, pgn, source_sha256, time_control, source_name, arbiter, opening_name, custom_fields_json, move_hash) "
          "VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14,?15,?16,?17,?18,?19,?20)"
        : "INSERT INTO games(event_id, white_player_id, black_player_id, played_on, round, result, white_elo, black_elo, eco, variant, start_fen, ply_count, pgn, source_sha256) "
          "VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14)";

    sqlite3_stmt* selStmt = nullptr;
    sqlite3_stmt* insStmt = nullptr;
    sqlite3_stmt* dupStmt = nullptr;

    if (sqlite3_prepare_v2(srcDb, selectSql.c_str(), -1, &selStmt, nullptr) != SQLITE_OK) {
        report.error = sqliteErr(srcDb, "Could not prepare source game query");
        return report;
    }
    if (sqlite3_prepare_v2(dstDb, insertSql, -1, &insStmt, nullptr) != SQLITE_OK) {
        sqlite3_finalize(selStmt);
        report.error = sqliteErr(dstDb, "Could not prepare target game insert");
        return report;
    }
    if (sqlite3_prepare_v2(dstDb, "SELECT 1 FROM games WHERE source_sha256 = ?1 LIMIT 1", -1, &dupStmt, nullptr) != SQLITE_OK) {
        sqlite3_finalize(selStmt);
        sqlite3_finalize(insStmt);
        report.error = sqliteErr(dstDb, "Could not prepare duplicate check");
        return report;
    }

    if (const auto err = target.executeSql("BEGIN IMMEDIATE")) {
        sqlite3_finalize(selStmt);
        sqlite3_finalize(insStmt);
        sqlite3_finalize(dupStmt);
        report.error = err;
        return report;
    }

    for (const auto id : gameIds) {
        if (stop && stop->load(std::memory_order_relaxed)) {
            report.cancelled = true;
            break;
        }
        sqlite3_reset(selStmt);
        sqlite3_bind_int64(selStmt, 1, id);
        const int rc = sqlite3_step(selStmt);
        if (rc == SQLITE_DONE) continue;
        if (rc != SQLITE_ROW) {
            report.error = sqliteErr(srcDb, "Could not read source game");
            break;
        }
        ++report.gamesScanned;

        const auto sha256 = columnText(selStmt, 16);
        if (skipDuplicates && sha256) {
            sqlite3_reset(dupStmt);
            sqlite3_bind_text(dupStmt, 1, sha256->data(), static_cast<int>(sha256->size()), SQLITE_TRANSIENT);
            if (sqlite3_step(dupStmt) == SQLITE_ROW) {
                ++report.duplicatesSkipped;
                continue;
            }
        }

        std::optional<DatabaseError> lookupErr;
        const auto whiteId = ensurePlayer(dstDb, columnText(selStmt, 1), lookupErr);
        if (lookupErr) { report.error = lookupErr; break; }
        const auto blackId = ensurePlayer(dstDb, columnText(selStmt, 2), lookupErr);
        if (lookupErr) { report.error = lookupErr; break; }
        const auto eventId = ensureEvent(dstDb, columnText(selStmt, 3), columnText(selStmt, 4), columnText(selStmt, 5), lookupErr);
        if (lookupErr) { report.error = lookupErr; break; }

        sqlite3_reset(insStmt);
        if (eventId) sqlite3_bind_int64(insStmt, 1, *eventId); else sqlite3_bind_null(insStmt, 1);
        if (whiteId) sqlite3_bind_int64(insStmt, 2, *whiteId); else sqlite3_bind_null(insStmt, 2);
        if (blackId) sqlite3_bind_int64(insStmt, 3, *blackId); else sqlite3_bind_null(insStmt, 3);
        bindOptionalText(insStmt, 4, columnText(selStmt, 6));
        bindOptionalText(insStmt, 5, columnText(selStmt, 7));
        const auto resStr = columnText(selStmt, 8).value_or("*");
        sqlite3_bind_text(insStmt, 6, resStr.data(), static_cast<int>(resStr.size()), SQLITE_TRANSIENT);
        bindOptionalInt(insStmt, 7, columnInt(selStmt, 9));
        bindOptionalInt(insStmt, 8, columnInt(selStmt, 10));
        bindOptionalText(insStmt, 9, columnText(selStmt, 11));
        const auto varStr = columnText(selStmt, 12).value_or("standard");
        sqlite3_bind_text(insStmt, 10, varStr.data(), static_cast<int>(varStr.size()), SQLITE_TRANSIENT);
        bindOptionalText(insStmt, 11, columnText(selStmt, 13));
        sqlite3_bind_int64(insStmt, 12, sqlite3_column_int64(selStmt, 14));
        const auto pgnStr = columnText(selStmt, 15).value_or("");
        sqlite3_bind_text(insStmt, 13, pgnStr.data(), static_cast<int>(pgnStr.size()), SQLITE_TRANSIENT);
        bindOptionalText(insStmt, 14, sha256);

        if (dstHasV8) {
            bindOptionalText(insStmt, 15, srcHasV8 ? columnText(selStmt, 17) : std::nullopt);
            bindOptionalText(insStmt, 16, srcHasV8 ? columnText(selStmt, 18) : std::nullopt);
            bindOptionalText(insStmt, 17, srcHasV8 ? columnText(selStmt, 19) : std::nullopt);
            bindOptionalText(insStmt, 18, srcHasV8 ? columnText(selStmt, 20) : std::nullopt);
            bindOptionalText(insStmt, 19, srcHasV8 ? columnText(selStmt, 21) : std::nullopt);
            bindOptionalText(insStmt, 20, srcHasV8 ? columnText(selStmt, 22) : std::nullopt);
        }

        const int insRc = sqlite3_step(insStmt);
        if (insRc == SQLITE_CONSTRAINT_UNIQUE && skipDuplicates) {
            ++report.duplicatesSkipped;
            continue;
        }
        if (insRc != SQLITE_DONE) {
            report.error = sqliteErr(dstDb, "Could not insert copied game");
            break;
        }
        ++report.gamesCopied;
    }

    sqlite3_finalize(selStmt);
    sqlite3_finalize(insStmt);
    sqlite3_finalize(dupStmt);

    if (report.error || report.cancelled) {
        (void)target.executeSql("ROLLBACK");
        if (report.cancelled) report.gamesCopied = 0;
    } else if (const auto commitErr = target.executeSql("COMMIT")) {
        report.error = commitErr;
        (void)target.executeSql("ROLLBACK");
        report.gamesCopied = 0;
    }
    return report;
}

DatabaseTransferReport moveGamesToDatabase(
    Database& source, Database& target, std::span<const std::int64_t> gameIds,
    bool skipDuplicates, const std::atomic_bool* stop) {
    auto report = copyGamesToDatabase(source, target, gameIds, skipDuplicates, stop);
    if (report.error || report.cancelled) return report;
    const auto delReport = softDeleteGames(source, gameIds);
    if (delReport.error) {
        report.error = delReport.error;
    } else {
        report.sourceMarkedDeleted = delReport.affectedRows;
    }
    return report;
}

DatabaseTransferReport mergeDatabase(
    const Database& source, Database& target, bool skipDuplicates,
    const std::atomic_bool* stop) {
    DatabaseTransferReport report;
    sqlite3* srcDb = source.rawHandle();
    if (!srcDb || !target.rawHandle()) {
        report.error = makeError(ErrorCode::InvalidState, "Both source and target databases must be open.", SQLITE_MISUSE);
        return report;
    }
    const char* sql = source.schemaVersion() >= 8
        ? "SELECT id FROM games WHERE deleted_at IS NULL ORDER BY id"
        : "SELECT id FROM games ORDER BY id";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(srcDb, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = sqliteErr(srcDb, "Could not enumerate source games for merge");
        return report;
    }
    std::vector<std::int64_t> ids;
    while (true) {
        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) {
            report.error = sqliteErr(srcDb, "Could not read source game IDs");
            sqlite3_finalize(stmt);
            return report;
        }
        ids.push_back(sqlite3_column_int64(stmt, 0));
    }
    sqlite3_finalize(stmt);
    return copyGamesToDatabase(source, target, ids, skipDuplicates, stop);
}

DirectoryPgnImportReport importPgnDirectory(
    Database& target, const std::filesystem::path& directory,
    const PgnImportOptions& options, bool recursive) {
    DirectoryPgnImportReport report;
    if (!target.isOpen()) {
        report.fatalError = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    std::error_code ec;
    if (!std::filesystem::exists(directory, ec) || !std::filesystem::is_directory(directory, ec)) {
        report.fatalError = makeError(ErrorCode::InvalidPath, "PGN import directory does not exist.");
        return report;
    }

    std::vector<std::filesystem::path> files;
    if (recursive) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(directory, ec)) {
            if (ec) break;
            if (entry.is_regular_file(ec) && hasPgnExtension(entry.path())) {
                files.push_back(entry.path());
            }
        }
    } else {
        for (const auto& entry : std::filesystem::directory_iterator(directory, ec)) {
            if (ec) break;
            if (entry.is_regular_file(ec) && hasPgnExtension(entry.path())) {
                files.push_back(entry.path());
            }
        }
    }
    std::sort(files.begin(), files.end());
    report.filesDiscovered = files.size();

    for (const auto& file : files) {
        if (options.shouldCancel && options.shouldCancel(report.gamesSeen)) {
            report.cancelled = true;
            break;
        }
        const auto single = target.importPgnFile(file, options);
        ++report.filesProcessed;
        report.gamesSeen += single.gamesSeen;
        report.gamesImported += single.gamesImported;
        report.duplicates += single.duplicates;
        report.gamesRejected += single.gamesRejected;
        report.gamesClassifiedEco += single.gamesClassifiedEco;
        for (const auto& err : single.errors) {
            if (report.errors.size() < options.maxErrorEntries) {
                report.errors.push_back(err);
            }
        }
        if (single.fatalError) {
            report.failedFiles.push_back(file.string() + ": " + single.fatalError->message);
        }
        if (single.cancelled) {
            report.cancelled = true;
            break;
        }
    }
    return report;
}

std::optional<DatabaseError> updateGameExtendedMetadata(
    Database& database, std::int64_t gameId, const GameExtendedMetadata& metadata) {
    sqlite3* db = database.rawHandle();
    if (!db) return makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
    if (database.schemaVersion() < 8) return makeError(ErrorCode::UnsupportedSchema, "Extended metadata requires schema version 8 or newer.");

    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "UPDATE games SET time_control=?1, source_name=?2, arbiter=?3, opening_name=?4, custom_fields_json=?5 WHERE id=?6";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return sqliteErr(db, "Could not prepare extended metadata update");
    }
    bindOptionalText(stmt, 1, metadata.timeControl);
    bindOptionalText(stmt, 2, metadata.sourceName);
    bindOptionalText(stmt, 3, metadata.arbiter);
    bindOptionalText(stmt, 4, metadata.openingName);
    bindOptionalText(stmt, 5, metadata.customFieldsJson);
    sqlite3_bind_int64(stmt, 6, gameId);
    const int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) return sqliteErr(db, "Could not update extended game metadata");
    return std::nullopt;
}

GameExtendedMetadataReport readGameExtendedMetadata(const Database& database, std::int64_t gameId) {
    GameExtendedMetadataReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    if (database.schemaVersion() < 8) return report;

    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "SELECT time_control, source_name, arbiter, opening_name, custom_fields_json FROM games WHERE id=?1";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = sqliteErr(db, "Could not prepare extended metadata query");
        return report;
    }
    sqlite3_bind_int64(stmt, 1, gameId);
    const int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        report.metadata.timeControl = columnText(stmt, 0);
        report.metadata.sourceName = columnText(stmt, 1);
        report.metadata.arbiter = columnText(stmt, 2);
        report.metadata.openingName = columnText(stmt, 3);
        report.metadata.customFieldsJson = columnText(stmt, 4);
    } else if (rc != SQLITE_DONE) {
        report.error = sqliteErr(db, "Could not read extended game metadata");
    }
    sqlite3_finalize(stmt);
    return report;
}

std::optional<DatabaseError> compactDatabase(Database& database) {
    if (!database.isOpen()) return makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
    if (const auto err = database.executeSql("PRAGMA optimize")) return err;
    return database.executeSql("VACUUM");
}

DatabaseRepairReport repairAndReindexDatabase(
    Database& database,
    const std::filesystem::path& backupDestination,
    const DatabaseRepairOptions& options) {
    DatabaseRepairReport report;
    report.backupPath = backupDestination;
    if (!database.isOpen()) {
        report.error = makeError(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    if (backupDestination.empty()) {
        report.error = makeError(ErrorCode::InvalidArgument, "A backup destination path is required before repair can begin.");
        return report;
    }

    // 1. Mandatory unmodified pre-repair backup
    if (const auto backupErr = database.backupTo(backupDestination)) {
        report.error = backupErr;
        report.diagnostics.push_back("Aborted: pre-repair backup failed (" + backupErr->message + ").");
        return report;
    }
    report.backupCreated = true;
    report.diagnostics.push_back("Created unmodified pre-repair backup at " + backupDestination.string());

    // 2. Pre-repair SQLite integrity verification
    const auto preIntegrity = database.verifyIntegrity();
    report.preIntegrityOk = !preIntegrity.has_value();
    if (preIntegrity) {
        report.diagnostics.push_back("Pre-repair integrity warning: " + preIntegrity->message);
    } else {
        report.diagnostics.push_back("Pre-repair SQLite integrity check passed.");
    }

    // 3. Validate active game PGNs and repair stale ply_count values
    sqlite3* db = database.rawHandle();
    const bool hasSoftDelete = database.schemaVersion() >= 8;
    const std::string selectSql = hasSoftDelete
        ? "SELECT id, ply_count, pgn FROM games WHERE deleted_at IS NULL ORDER BY id ASC"
        : "SELECT id, ply_count, pgn FROM games ORDER BY id ASC";
    sqlite3_stmt* sel = nullptr;
    if (sqlite3_prepare_v2(db, selectSql.c_str(), -1, &sel, nullptr) != SQLITE_OK) {
        report.error = sqliteErr(db, "Could not scan games during repair");
        return report;
    }

    std::vector<std::pair<std::int64_t, std::int64_t>> plyFixes;
    while (true) {
        if (options.stop && options.stop->load(std::memory_order_relaxed)) {
            report.cancelled = true;
            break;
        }
        const int rc = sqlite3_step(sel);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) {
            report.error = sqliteErr(db, "Error scanning games during repair");
            break;
        }
        ++report.gamesScanned;
        const auto id = sqlite3_column_int64(sel, 0);
        const auto storedPlies = sqlite3_column_int64(sel, 1);
        const auto pgnOpt = columnText(sel, 2);
        const std::string pgn = pgnOpt.value_or(std::string{});
        const auto parsed = notation::parsePgn(pgn);
        if (!parsed) {
            report.malformedGameIds.push_back(id);
            report.diagnostics.push_back("Malformed PGN in game #" + std::to_string(id));
            continue;
        }
        const auto actualPlies = static_cast<std::int64_t>(parsed.game->mainline.plies.size());
        if (actualPlies != storedPlies) {
            plyFixes.emplace_back(id, actualPlies);
        }
    }
    sqlite3_finalize(sel);
    if (report.error || report.cancelled) return report;

    if (!plyFixes.empty()) {
        if (const auto txErr = database.executeSql("BEGIN IMMEDIATE")) {
            report.error = txErr;
            return report;
        }
        sqlite3_stmt* upd = nullptr;
        if (sqlite3_prepare_v2(db, "UPDATE games SET ply_count=?1 WHERE id=?2", -1, &upd, nullptr) != SQLITE_OK) {
            report.error = sqliteErr(db, "Could not prepare ply_count repair statement");
            (void)database.executeSql("ROLLBACK");
            return report;
        }
        for (const auto& [id, plies] : plyFixes) {
            sqlite3_reset(upd);
            sqlite3_bind_int64(upd, 1, plies);
            sqlite3_bind_int64(upd, 2, id);
            if (sqlite3_step(upd) == SQLITE_DONE) ++report.plyCountsRepaired;
        }
        sqlite3_finalize(upd);
        if (const auto commitErr = database.executeSql("COMMIT")) {
            report.error = commitErr;
            (void)database.executeSql("ROLLBACK");
            return report;
        }
        report.diagnostics.push_back("Repaired stale ply_count on " + std::to_string(report.plyCountsRepaired) + " game(s).");
    }

    // 4. Optional safe soft-delete of malformed games to Trash (only when explicitly requested)
    if (options.moveMalformedToTrash && !report.malformedGameIds.empty() && hasSoftDelete) {
        const auto trashRep = softDeleteGames(database, report.malformedGameIds);
        if (trashRep.error) {
            report.error = trashRep.error;
            return report;
        }
        report.diagnostics.push_back("Moved " + std::to_string(trashRep.affectedRows) + " malformed game(s) to Trash.");
    }

    // 5. Populate missing move hashes
    std::optional<DatabaseError> hashErr;
    report.hashesRepaired = populateMissingMoveHashes(database, options.stop, &hashErr);
    if (hashErr) {
        report.error = hashErr;
        return report;
    }
    if (report.hashesRepaired > 0) {
        report.diagnostics.push_back("Repaired " + std::to_string(report.hashesRepaired) + " missing move hash(es).");
    }

    // 6. Force a clean rebuild of the position index for all active games
    if (options.rebuildPositions) {
        if (const auto clearErr = database.executeSql("DELETE FROM game_positions")) {
            report.error = clearErr;
            return report;
        }
        if (database.schemaVersion() >= 5) {
            const char* enqueueSql = hasSoftDelete
                ? "INSERT OR IGNORE INTO pending_position_index(game_id) SELECT id FROM games WHERE deleted_at IS NULL"
                : "INSERT OR IGNORE INTO pending_position_index(game_id) SELECT id FROM games";
            if (const auto eqErr = database.executeSql(enqueueSql)) {
                report.error = eqErr;
                return report;
            }
        }
        PositionIndexOptions idxOpts;
        if (options.stop) {
            idxOpts.shouldCancel = [stop = options.stop](std::size_t) {
                return stop->load(std::memory_order_relaxed);
            };
        }
        const auto idxRep = database.rebuildPositionIndex(idxOpts);
        if (idxRep.error) {
            report.error = idxRep.error;
            return report;
        }
        if (idxRep.cancelled) {
            report.cancelled = true;
            return report;
        }
        report.positionsIndexed = idxRep.gamesIndexed;
        report.diagnostics.push_back("Reindexed positions for " + std::to_string(idxRep.gamesIndexed) + " game(s).");
    }

    // 7. Refresh query planner statistics & verify post-repair integrity
    (void)database.executeSql("ANALYZE");
    const auto postIntegrity = database.verifyIntegrity();
    report.postIntegrityOk = !postIntegrity.has_value();
    if (postIntegrity) {
        report.error = postIntegrity;
        report.diagnostics.push_back("Post-repair integrity check failed: " + postIntegrity->message);
    } else {
        report.diagnostics.push_back("Post-repair SQLite integrity check passed.");
    }
    return report;
}

} // namespace zelyrachess::database
