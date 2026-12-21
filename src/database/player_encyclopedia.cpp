#include "database/player_encyclopedia.h"

#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <map>
#include <set>

namespace zelyrachess::database {
namespace {

DatabaseError makeErr(ErrorCode code, std::string msg, int sqlCode = 0) {
    return DatabaseError{code, sqlCode, std::move(msg)};
}

DatabaseError sqlErr(sqlite3* db, std::string_view ctx) {
    return makeErr(ErrorCode::Sqlite,
                   std::string(ctx) + ": " + (db ? sqlite3_errmsg(db) : "SQLite error"),
                   db ? sqlite3_errcode(db) : SQLITE_ERROR);
}

std::optional<std::string> colText(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_NULL) return std::nullopt;
    const auto* raw = sqlite3_column_text(stmt, col);
    const int len = sqlite3_column_bytes(stmt, col);
    return std::string(reinterpret_cast<const char*>(raw), static_cast<std::size_t>(std::max(len, 0)));
}

std::optional<int> colInt(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_NULL) return std::nullopt;
    return sqlite3_column_int(stmt, col);
}

std::string eloGroupLabel(int elo) {
    if (elo < 1800) return "< 1800";
    if (elo < 2000) return "1800-1999";
    if (elo < 2200) return "2000-2199";
    if (elo < 2400) return "2200-2399";
    if (elo < 2600) return "2400-2599";
    return "2600+";
}

} // namespace

PlayerDirectoryReport listPlayerDirectory(
    const Database& database, std::string_view nameFilter,
    std::size_t limit, std::size_t offset) {
    PlayerDirectoryReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    const bool hasV8 = database.schemaVersion() >= 8;
    const std::string activeCond = hasV8 ? "g.deleted_at IS NULL" : "1=1";
    const std::string fideSelect = hasV8 ? "p.fide_id" : "NULL";

    const std::string countSql = nameFilter.empty()
        ? "SELECT count(*) FROM players"
        : "SELECT count(*) FROM players WHERE name LIKE ?1 COLLATE NOCASE";
    sqlite3_stmt* countStmt = nullptr;
    if (sqlite3_prepare_v2(db, countSql.c_str(), -1, &countStmt, nullptr) != SQLITE_OK) {
        report.error = sqlErr(db, "Could not count players");
        return report;
    }
    const std::string pattern = "%" + std::string(nameFilter) + "%";
    if (!nameFilter.empty()) {
        sqlite3_bind_text(countStmt, 1, pattern.data(), static_cast<int>(pattern.size()), SQLITE_TRANSIENT);
    }
    if (sqlite3_step(countStmt) == SQLITE_ROW) {
        report.totalPlayers = sqlite3_column_int64(countStmt, 0);
    }
    sqlite3_finalize(countStmt);

    const std::string sql =
        "SELECT p.id, p.name, " + fideSelect + ", "
        "COUNT(g.id) AS total_games, "
        "SUM(CASE WHEN (g.white_player_id=p.id AND g.result='1-0') OR (g.black_player_id=p.id AND g.result='0-1') THEN 1 ELSE 0 END) AS wins, "
        "SUM(CASE WHEN g.result='1/2-1/2' THEN 1 ELSE 0 END) AS draws, "
        "SUM(CASE WHEN (g.white_player_id=p.id AND g.result='0-1') OR (g.black_player_id=p.id AND g.result='1-0') THEN 1 ELSE 0 END) AS losses, "
        "MAX(CASE WHEN g.white_player_id=p.id THEN g.white_elo ELSE g.black_elo END) AS peak_elo "
        "FROM players p "
        "LEFT JOIN games g ON (g.white_player_id=p.id OR g.black_player_id=p.id) AND " + activeCond + " " +
        (nameFilter.empty() ? std::string() : std::string("WHERE p.name LIKE ?1 COLLATE NOCASE ")) +
        "GROUP BY p.id "
        "ORDER BY total_games DESC, p.name COLLATE NOCASE ASC "
        "LIMIT ?2 OFFSET ?3";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = sqlErr(db, "Could not query player directory");
        return report;
    }
    if (!nameFilter.empty()) {
        sqlite3_bind_text(stmt, 1, pattern.data(), static_cast<int>(pattern.size()), SQLITE_TRANSIENT);
    }
    sqlite3_bind_int64(stmt, 2, static_cast<std::int64_t>(limit));
    sqlite3_bind_int64(stmt, 3, static_cast<std::int64_t>(offset));

    while (true) {
        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) {
            report.error = sqlErr(db, "Could not read player directory");
            report.players.clear();
            break;
        }
        PlayerDirectoryEntry e;
        e.playerId = sqlite3_column_int64(stmt, 0);
        e.name = colText(stmt, 1).value_or("");
        e.fideId = colText(stmt, 2);
        e.games = sqlite3_column_int64(stmt, 3);
        e.wins = sqlite3_column_int64(stmt, 4);
        e.draws = sqlite3_column_int64(stmt, 5);
        e.losses = sqlite3_column_int64(stmt, 6);
        e.peakElo = colInt(stmt, 7);
        report.players.push_back(std::move(e));
    }
    sqlite3_finalize(stmt);
    return report;
}

PlayerProfileReport buildPlayerProfile(const Database& database, std::string_view playerName) {
    PlayerProfileReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }
    if (playerName.empty()) return report;
    const bool hasV8 = database.schemaVersion() >= 8;

    // 1. Resolve canonical player ID (either via alias or direct players.name match)
    std::int64_t canonicalId = 0;
    if (hasV8) {
        sqlite3_stmt* aliasStmt = nullptr;
        if (sqlite3_prepare_v2(db, "SELECT canonical_player_id FROM player_aliases WHERE alias_name=?1 COLLATE NOCASE LIMIT 1",
                               -1, &aliasStmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(aliasStmt, 1, playerName.data(), static_cast<int>(playerName.size()), SQLITE_TRANSIENT);
            if (sqlite3_step(aliasStmt) == SQLITE_ROW) {
                canonicalId = sqlite3_column_int64(aliasStmt, 0);
            }
            sqlite3_finalize(aliasStmt);
        }
    }
    if (canonicalId == 0) {
        sqlite3_stmt* pStmt = nullptr;
        if (sqlite3_prepare_v2(db, "SELECT id FROM players WHERE name=?1 COLLATE NOCASE LIMIT 1", -1, &pStmt, nullptr) != SQLITE_OK) {
            report.error = sqlErr(db, "Could not lookup player");
            return report;
        }
        sqlite3_bind_text(pStmt, 1, playerName.data(), static_cast<int>(playerName.size()), SQLITE_TRANSIENT);
        if (sqlite3_step(pStmt) == SQLITE_ROW) {
            canonicalId = sqlite3_column_int64(pStmt, 0);
        }
        sqlite3_finalize(pStmt);
    }
    if (canonicalId == 0) return report;

    report.found = true;
    report.profile.canonicalPlayerId = canonicalId;

    // Fetch canonical player name + FIDE ID
    {
        const std::string sql = hasV8
            ? "SELECT name, fide_id FROM players WHERE id=?1"
            : "SELECT name, NULL FROM players WHERE id=?1";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int64(stmt, 1, canonicalId);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                report.profile.name = colText(stmt, 0).value_or(std::string(playerName));
                report.profile.fideId = colText(stmt, 1);
            }
            sqlite3_finalize(stmt);
        }
    }

    // Collect all player IDs that belong to this canonical profile (direct + aliased player rows)
    std::set<std::int64_t> playerIds{canonicalId};
    if (hasV8) {
        sqlite3_stmt* aStmt = nullptr;
        if (sqlite3_prepare_v2(db, "SELECT alias_name FROM player_aliases WHERE canonical_player_id=?1 ORDER BY alias_name COLLATE NOCASE",
                               -1, &aStmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int64(aStmt, 1, canonicalId);
            while (sqlite3_step(aStmt) == SQLITE_ROW) {
                if (const auto alias = colText(aStmt, 0)) {
                    report.profile.aliases.push_back(*alias);
                }
            }
            sqlite3_finalize(aStmt);
        }
        sqlite3_stmt* idStmt = nullptr;
        if (sqlite3_prepare_v2(db,
                               "SELECT p.id FROM players p JOIN player_aliases a ON p.name = a.alias_name COLLATE NOCASE "
                               "WHERE a.canonical_player_id=?1",
                               -1, &idStmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int64(idStmt, 1, canonicalId);
            while (sqlite3_step(idStmt) == SQLITE_ROW) {
                playerIds.insert(sqlite3_column_int64(idStmt, 0));
            }
            sqlite3_finalize(idStmt);
        }
    }

    std::string idList;
    for (const auto id : playerIds) {
        if (!idList.empty()) idList += ',';
        idList += std::to_string(id);
    }

    const std::string sql =
        "SELECT g.white_player_id, g.black_player_id, wp.name, bp.name, g.white_elo, g.black_elo, "
        "g.played_on, g.result, g.eco, e.name, e.site "
        "FROM games g "
        "LEFT JOIN players wp ON wp.id = g.white_player_id "
        "LEFT JOIN players bp ON bp.id = g.black_player_id "
        "LEFT JOIN events e ON e.id = g.event_id "
        "WHERE (g.white_player_id IN (" + idList + ") OR g.black_player_id IN (" + idList + "))" +
        (hasV8 ? " AND g.deleted_at IS NULL" : "") +
        " ORDER BY g.played_on ASC, g.id ASC";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = sqlErr(db, "Could not query player games");
        return report;
    }

    std::map<std::string, PlayerOpeningStat> openingMap;
    std::map<std::string, PlayerOpponentStat> opponentMap;
    std::map<std::string, PlayerEventStat> eventMap;

    while (true) {
        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) {
            report.error = sqlErr(db, "Could not read player games");
            break;
        }
        const auto wId = sqlite3_column_int64(stmt, 0);
        const auto bId = sqlite3_column_int64(stmt, 1);
        const bool isWhite = playerIds.contains(wId);
        const bool isBlack = playerIds.contains(bId);
        if (!isWhite && !isBlack) continue;

        const auto wName = colText(stmt, 2).value_or("?");
        const auto bName = colText(stmt, 3).value_or("?");
        const auto wElo = colInt(stmt, 4);
        const auto bElo = colInt(stmt, 5);
        const auto playedOn = colText(stmt, 6).value_or("");
        const auto result = colText(stmt, 7).value_or("*");
        const auto eco = colText(stmt, 8).value_or("");
        const auto evName = colText(stmt, 9).value_or("");
        const auto evSite = colText(stmt, 10).value_or("");

        auto recordSide = [&](bool asWhite) {
            ++report.profile.totalGames;
            if (asWhite) ++report.profile.whiteGames;
            else ++report.profile.blackGames;

            const bool won = (asWhite && result == "1-0") || (!asWhite && result == "0-1");
            const bool lost = (asWhite && result == "0-1") || (!asWhite && result == "1-0");
            const bool drew = (result == "1/2-1/2");
            if (won) { ++report.profile.wins; if (asWhite) ++report.profile.whiteWins; else ++report.profile.blackWins; }
            else if (drew) { ++report.profile.draws; if (asWhite) ++report.profile.whiteDraws; else ++report.profile.blackDraws; }
            else if (lost) { ++report.profile.losses; if (asWhite) ++report.profile.whiteLosses; else ++report.profile.blackLosses; }

            const auto myElo = asWhite ? wElo : bElo;
            if (myElo && *myElo > 0) {
                if (!report.profile.peakElo || *myElo > *report.profile.peakElo) report.profile.peakElo = *myElo;
                report.profile.latestElo = *myElo;
                if (!playedOn.empty()) {
                    report.profile.eloHistory.push_back(PlayerEloPoint{playedOn, *myElo});
                }
            }

            if (!eco.empty()) {
                auto& op = openingMap[eco];
                op.eco = eco;
                ++op.games;
                if (won) ++op.wins; else if (drew) ++op.draws; else if (lost) ++op.losses;
            }

            const std::string& oppName = asWhite ? bName : wName;
            if (!oppName.empty()) {
                auto& opp = opponentMap[oppName];
                opp.opponent = oppName;
                ++opp.games;
                if (won) ++opp.wins; else if (drew) ++opp.draws; else if (lost) ++opp.losses;
            }

            if (!evName.empty()) {
                const std::string year = playedOn.size() >= 4 ? playedOn.substr(0, 4) : "";
                const std::string key = evName + "|" + year;
                auto& ev = eventMap[key];
                ev.event = evName;
                ev.site = evSite;
                ev.year = year;
                ++ev.games;
                ev.score += won ? 1.0 : (drew ? 0.5 : 0.0);
            }
        };

        if (isWhite) recordSide(true);
        if (isBlack && !isWhite) recordSide(false);
    }
    sqlite3_finalize(stmt);

    for (auto& [_, v] : openingMap) report.profile.topOpenings.push_back(std::move(v));
    std::sort(report.profile.topOpenings.begin(), report.profile.topOpenings.end(),
              [](const auto& a, const auto& b) { return a.games > b.games; });
    if (report.profile.topOpenings.size() > 25) report.profile.topOpenings.resize(25);

    for (auto& [_, v] : opponentMap) report.profile.topOpponents.push_back(std::move(v));
    std::sort(report.profile.topOpponents.begin(), report.profile.topOpponents.end(),
              [](const auto& a, const auto& b) { return a.games > b.games; });
    if (report.profile.topOpponents.size() > 25) report.profile.topOpponents.resize(25);

    for (auto& [_, v] : eventMap) report.profile.tournaments.push_back(std::move(v));
    std::sort(report.profile.tournaments.begin(), report.profile.tournaments.end(),
              [](const auto& a, const auto& b) { return a.year > b.year; });
    if (report.profile.tournaments.size() > 40) report.profile.tournaments.resize(40);

    return report;
}

std::optional<DatabaseError> addPlayerAlias(
    Database& database, std::string_view aliasName, std::int64_t canonicalPlayerId) {
    sqlite3* db = database.rawHandle();
    if (!db) return makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
    if (database.schemaVersion() < 8) return makeErr(ErrorCode::UnsupportedSchema, "Player aliases require schema version 8.");
    if (aliasName.empty() || canonicalPlayerId <= 0) return makeErr(ErrorCode::InvalidArgument, "Alias name and canonical player ID are required.");

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, "INSERT OR REPLACE INTO player_aliases(alias_name, canonical_player_id) VALUES(?1, ?2)",
                           -1, &stmt, nullptr) != SQLITE_OK) {
        return sqlErr(db, "Could not prepare player alias insert");
    }
    sqlite3_bind_text(stmt, 1, aliasName.data(), static_cast<int>(aliasName.size()), SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, canonicalPlayerId);
    const int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) return sqlErr(db, "Could not add player alias");
    return std::nullopt;
}

std::optional<DatabaseError> removePlayerAlias(Database& database, std::string_view aliasName) {
    sqlite3* db = database.rawHandle();
    if (!db) return makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
    if (database.schemaVersion() < 8) return makeErr(ErrorCode::UnsupportedSchema, "Player aliases require schema version 8.");
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, "DELETE FROM player_aliases WHERE alias_name=?1 COLLATE NOCASE", -1, &stmt, nullptr) != SQLITE_OK) {
        return sqlErr(db, "Could not prepare alias delete");
    }
    sqlite3_bind_text(stmt, 1, aliasName.data(), static_cast<int>(aliasName.size()), SQLITE_TRANSIENT);
    const int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) return sqlErr(db, "Could not remove player alias");
    return std::nullopt;
}

std::optional<DatabaseError> setPlayerFideId(
    Database& database, std::int64_t playerId, std::optional<std::string_view> fideId) {
    sqlite3* db = database.rawHandle();
    if (!db) return makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
    if (database.schemaVersion() < 8) return makeErr(ErrorCode::UnsupportedSchema, "FIDE ID requires schema version 8.");
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, "UPDATE players SET fide_id=?1 WHERE id=?2", -1, &stmt, nullptr) != SQLITE_OK) {
        return sqlErr(db, "Could not prepare FIDE ID update");
    }
    if (!fideId || fideId->empty()) {
        sqlite3_bind_null(stmt, 1);
    } else {
        sqlite3_bind_text(stmt, 1, fideId->data(), static_cast<int>(fideId->size()), SQLITE_TRANSIENT);
    }
    sqlite3_bind_int64(stmt, 2, playerId);
    const int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) return sqlErr(db, "Could not update player FIDE ID");
    return std::nullopt;
}

FilteredStatisticsReport computeFilteredStatistics(const Database& database, const GameSearchOptions& filter) {
    FilteredStatisticsReport report;
    if (!database.isOpen()) {
        report.error = makeErr(ErrorCode::InvalidState, "Database is not open.", SQLITE_MISUSE);
        return report;
    }

    std::map<std::string, YearBucketStat> yearMap;
    std::map<std::string, EloBucketStat> eloMap;
    std::map<std::string, EcoBucketStat> ecoMap;

    GameSearchOptions page = filter;
    page.limit = 5000;
    page.offset = 0;
    while (true) {
        const auto search = database.searchGames(page, nullptr, false);
        if (search.error) {
            report.error = search.error;
            return report;
        }
        if (search.games.empty()) break;
        for (const auto& g : search.games) {
            ++report.totalGames;
            const bool wWin = g.result == "1-0";
            const bool bWin = g.result == "0-1";
            const bool draw = g.result == "1/2-1/2";
            if (wWin) ++report.whiteWins;
            else if (bWin) ++report.blackWins;
            else if (draw) ++report.draws;

            if (g.playedOn && g.playedOn->size() >= 4) {
                const std::string yr = g.playedOn->substr(0, 4);
                auto& yb = yearMap[yr];
                yb.year = yr;
                ++yb.games;
                if (wWin) ++yb.whiteWins; else if (draw) ++yb.draws; else if (bWin) ++yb.blackWins;
            }
            if (g.whiteElo || g.blackElo) {
                const int avg = (g.whiteElo && g.blackElo) ? ((*g.whiteElo + *g.blackElo) / 2)
                                                           : (g.whiteElo ? *g.whiteElo : *g.blackElo);
                const std::string lbl = eloGroupLabel(avg);
                auto& eb = eloMap[lbl];
                eb.label = lbl;
                ++eb.games;
                if (wWin) ++eb.whiteWins; else if (draw) ++eb.draws; else if (bWin) ++eb.blackWins;
            }
            if (g.eco && !g.eco->empty()) {
                auto& cb = ecoMap[*g.eco];
                cb.eco = *g.eco;
                ++cb.games;
                if (wWin) ++cb.whiteWins; else if (draw) ++cb.draws; else if (bWin) ++cb.blackWins;
            }
        }
        if (search.games.size() < page.limit) break;
        page.offset += search.games.size();
    }

    for (auto& [_, v] : yearMap) report.byYear.push_back(std::move(v));
    static const std::array<std::string, 6> kEloOrder{"< 1800", "1800-1999", "2000-2199", "2200-2399", "2400-2599", "2600+"};
    for (const auto& key : kEloOrder) {
        if (const auto it = eloMap.find(key); it != eloMap.end()) report.byEloGroup.push_back(it->second);
    }
    for (auto& [_, v] : ecoMap) report.topEcos.push_back(std::move(v));
    std::sort(report.topEcos.begin(), report.topEcos.end(),
              [](const auto& a, const auto& b) { return a.games > b.games; });
    if (report.topEcos.size() > 30) report.topEcos.resize(30);

    return report;
}

} // namespace zelyrachess::database
