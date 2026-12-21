#include "database/database.h"
#include "database/database_maintenance.h"
#include "database/duplicate_detector.h"
#include "database/engine_analysis.h"
#include "database/player_encyclopedia.h"
#include "database/position_search.h"

#include <sqlite3.h>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <unistd.h>

using zelyrachess::database::Database;

namespace {
class TemporaryDirectory final {
public:
    TemporaryDirectory() {
        static std::atomic<unsigned> sequence{0};
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-database-tests-" + std::to_string(static_cast<long long>(::getpid())) +
                 "-" + std::to_string(sequence.fetch_add(1)));
        std::filesystem::create_directories(path_);
    }
    ~TemporaryDirectory() { std::error_code ec; std::filesystem::remove_all(path_, ec); }
    const std::filesystem::path& path() const { return path_; }
private:
    std::filesystem::path path_;
};

int failures = 0;
void check(std::string_view name, bool passed, std::string_view detail = {}) {
    std::cout << (passed ? "PASS: " : "FAIL: ") << name;
    if (!passed && !detail.empty()) std::cout << " — " << detail;
    std::cout << '\n';
    if (!passed) ++failures;
}

bool rawExec(const std::filesystem::path& path, const char* sql) {
    sqlite3* db = nullptr;
    if (sqlite3_open(path.c_str(), &db) != SQLITE_OK) {
        if (db) sqlite3_close_v2(db);
        return false;
    }
    char* message = nullptr;
    const bool success = sqlite3_exec(db, sql, nullptr, nullptr, &message) == SQLITE_OK;
    sqlite3_free(message);
    sqlite3_close_v2(db);
    return success;
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}
}

int main() {
    TemporaryDirectory temporary;
    const auto databasePath = temporary.path() / "games.sqlite";
    {
        Database database;
        auto result = database.open(databasePath);
        check("new database migrates to schema version 6", !result && database.schemaVersion() == Database::kSchemaVersion,
              result ? result->message : "schema version mismatch");
        std::int64_t tables = 0;
        result = database.scalarInt64("SELECT count(*) FROM sqlite_master WHERE type='table' AND name IN ('players','events','games','database_metadata','game_positions')", tables);
        check("current schema creates its required tables", !result && tables == 5,
              result ? result->message : "missing table");
        result = database.scalarInt64("SELECT count(*) FROM sqlite_master WHERE type='table' AND name='saved_game_filters'", tables);
        check("schema v4 adds the saved-filter table", !result && tables == 1,
              result ? result->message : "missing saved-filter table");
        result = database.executeSql("INSERT INTO players(name) VALUES ('Ada Lovelace')");
        check("trusted SQL operation succeeds", !result, result ? result->message : "");
        result = database.verifyIntegrity();
        check("new schema passes SQLite quick_check", !result, result ? result->message : "");
        result = database.executeSql("INSERT INTO games(result) VALUES ('invalid')");
        check("schema rejects invalid game results", result.has_value());
    }
    {
        Database reopened;
        const auto result = reopened.open(databasePath);
        check("database reopens without another migration", !result && reopened.schemaVersion() == Database::kSchemaVersion,
              result ? result->message : "schema version mismatch");
    }

    const auto foreignPath = temporary.path() / "foreign.sqlite";
    const bool foreignCreated = rawExec(foreignPath, "CREATE TABLE unrelated(value TEXT);");
    Database held;
    auto heldResult = held.open(databasePath);
    auto foreignResult = held.open(foreignPath);
    std::int64_t playerCount = 0;
    const auto heldQuery = held.scalarInt64("SELECT count(*) FROM players", playerCount);
    check("foreign SQLite database is rejected without replacing the open handle",
          foreignCreated && !heldResult && foreignResult && !heldQuery && held.isOpen() && playerCount == 1,
          foreignResult ? foreignResult->message : "unexpected database state");
    held.close();

    const auto interruptedMigrationPath = temporary.path() / "migration-failure.sqlite";
    const bool setupMigrationFailure = rawExec(interruptedMigrationPath,
        "CREATE TABLE games(id INTEGER PRIMARY KEY); PRAGMA application_id=1514358854; PRAGMA user_version=0;");
    Database failedMigration;
    const auto migrationResult = failedMigration.open(interruptedMigrationPath);
    sqlite3* migrationDb = nullptr;
    std::int64_t versionAfterFailure = -1;
    if (sqlite3_open(interruptedMigrationPath.c_str(), &migrationDb) == SQLITE_OK) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(migrationDb, "PRAGMA user_version", -1, &statement, nullptr) == SQLITE_OK &&
            sqlite3_step(statement) == SQLITE_ROW) versionAfterFailure = sqlite3_column_int64(statement, 0);
        if (statement) sqlite3_finalize(statement);
        sqlite3_close_v2(migrationDb);
    }
    check("failed schema migration rolls back atomically",
          setupMigrationFailure && migrationResult && versionAfterFailure == 0 && !failedMigration.isOpen(),
          migrationResult ? migrationResult->message : "migration unexpectedly succeeded");

    const auto newerPath = temporary.path() / "newer.sqlite";
    const bool newerCreated = rawExec(newerPath,
        "PRAGMA application_id=1514358854; PRAGMA user_version=999;");
    Database newer;
    const auto newerResult = newer.open(newerPath);
    check("newer schema version is rejected", newerCreated && newerResult &&
          newerResult->code == zelyrachess::database::ErrorCode::UnsupportedSchema);

    const auto incompletePath = temporary.path() / "incomplete.sqlite";
    const bool incompleteCreated = rawExec(incompletePath,
        "PRAGMA journal_mode=WAL; PRAGMA application_id=1514358854; PRAGMA user_version=2;");
    Database incomplete;
    const auto incompleteResult = incomplete.open(incompletePath);
    std::string journalModeAfterReject;
    sqlite3* incompleteDb = nullptr;
    if (sqlite3_open(incompletePath.c_str(), &incompleteDb) == SQLITE_OK) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(incompleteDb, "PRAGMA journal_mode", -1, &statement, nullptr) == SQLITE_OK &&
            sqlite3_step(statement) == SQLITE_ROW) {
            const auto* mode = sqlite3_column_text(statement, 0);
            if (mode) journalModeAfterReject = reinterpret_cast<const char*>(mode);
        }
        if (statement) sqlite3_finalize(statement);
        sqlite3_close_v2(incompleteDb);
    }
    check("schema version marker cannot hide missing required tables",
          incompleteCreated && incompleteResult &&
          incompleteResult->code == zelyrachess::database::ErrorCode::CorruptDatabase &&
          journalModeAfterReject == "wal",
          "rejected file must retain its prior journal mode");

    const auto backupPath = temporary.path() / "games-backup.sqlite";
    const auto destinationPath = temporary.path() / "restored.sqlite";
    Database source;
    auto backupResult = source.open(databasePath);
    if (!backupResult) backupResult = source.backupTo(backupPath);
    check("SQLite online backup creates a validated backup", !backupResult, backupResult ? backupResult->message : "");
    check("backup refuses to overwrite the live source path",
          source.backupTo(databasePath).has_value());
    source.close();

    Database destination;
    auto destinationResult = destination.open(destinationPath);
    if (!destinationResult) destinationResult = destination.executeSql("INSERT INTO players(name) VALUES ('Grace Hopper')");
    destination.close();
    const auto restoreResult = Database::restoreFrom(backupPath, destinationPath);
    Database restored;
    auto restoredResult = restored.open(destinationPath);
    if (!restoredResult) restoredResult = restored.scalarInt64("SELECT count(*) FROM players", playerCount);
    check("restore atomically replaces a database from its backup",
          !restoreResult && !restoredResult && playerCount == 1,
          restoreResult ? restoreResult->message : (restoredResult ? restoredResult->message : "restored data mismatch"));

    const auto corruptBackup = temporary.path() / "corrupt.sqlite";
    {
        std::ofstream output(corruptBackup, std::ios::binary);
        output << "not a SQLite database";
    }
    const auto rejectedRestore = Database::restoreFrom(corruptBackup, destinationPath);
    std::int64_t preservedCount = 0;
    const auto preservedQuery = restored.scalarInt64("SELECT count(*) FROM players", preservedCount);
    check("corrupt backup is rejected without changing the existing database",
          rejectedRestore && !preservedQuery && preservedCount == 1);

    const auto sourceDir = std::filesystem::path(ZELYRACHESS_SOURCE_DIR) / "database";
    auto schema = readFile(sourceDir / "schema.sql");
    const auto firstSql = schema.find("CREATE TABLE");
    if (firstSql != std::string::npos) schema.erase(0, firstSql);
    const auto migration1 = readFile(sourceDir / "upgrades" / "0001_initial.sql");
    const auto migration2 = readFile(sourceDir / "upgrades" / "0002_import_lookup_indexes.sql");
    const auto migration3 = readFile(sourceDir / "upgrades" / "0003_position_index.sql");
    const auto migration4 = readFile(sourceDir / "upgrades" / "0004_saved_filters.sql");
    const auto migration5 = readFile(sourceDir / "upgrades" / "0005_pending_position_index.sql");
    const auto migration6 = readFile(sourceDir / "upgrades" / "0006_pgn_import_progress.sql");
    check("schema reference DDL matches the complete migration chain", schema == migration1 + "\n" + migration2 +
          "\n" + migration3 + "\n" + migration4 + "\n" + migration5 + "\n" + migration6);

    const auto v1Path = temporary.path() / "existing-v1.sqlite";
    const auto v1Migration = readFile(sourceDir / "upgrades" / "0001_initial.sql");
    const bool v1Created = rawExec(v1Path, (v1Migration +
        "PRAGMA application_id=1514358854; PRAGMA user_version=1; INSERT INTO players(name) VALUES ('Existing Player');").c_str());
    Database upgraded;
    auto upgradeResult = upgraded.open(v1Path);
    std::int64_t preservedPlayers = 0;
    if (!upgradeResult) upgradeResult = upgraded.scalarInt64("SELECT count(*) FROM players WHERE name='Existing Player'", preservedPlayers);
    check("schema v1 is upgraded transactionally while preserving data",
          v1Created && !upgradeResult && upgraded.schemaVersion() == Database::kSchemaVersion && preservedPlayers == 1,
          upgradeResult ? upgradeResult->message : "schema upgrade or data preservation failed");
    upgraded.close();

    const auto legacyBackupPath = temporary.path() / "legacy-v1-backup.sqlite";
    const auto legacyRestorePath = temporary.path() / "legacy-v1-restored.sqlite";
    const bool legacyCreated = rawExec(legacyBackupPath, (v1Migration +
        "PRAGMA application_id=1514358854; PRAGMA user_version=1; INSERT INTO players(name) VALUES ('Legacy Backup Player');").c_str());
    const auto legacyRestoreResult = legacyCreated
        ? Database::restoreFrom(legacyBackupPath, legacyRestorePath)
        : std::optional<zelyrachess::database::DatabaseError>{};
    Database legacyRestored;
    auto legacyOpenResult = legacyCreated && !legacyRestoreResult ? legacyRestored.open(legacyRestorePath)
        : legacyRestoreResult;
    std::int64_t legacyRows = 0;
    if (!legacyOpenResult)
        legacyOpenResult = legacyRestored.scalarInt64("SELECT count(*) FROM players WHERE name='Legacy Backup Player'", legacyRows);
    check("a schema v1 backup restores and upgrades while preserving rows",
          legacyCreated && !legacyRestoreResult && !legacyOpenResult && legacyRestored.schemaVersion() == Database::kSchemaVersion && legacyRows == 1,
          legacyRestoreResult ? legacyRestoreResult->message : (legacyOpenResult ? legacyOpenResult->message : "legacy row missing"));

    const auto failedV2Path = temporary.path() / "upgrade-v2-failure.sqlite";
    const bool v1WithConflict = rawExec(failedV2Path, (v1Migration +
        "CREATE TABLE events_identity_idx(value TEXT); PRAGMA application_id=1514358854; PRAGMA user_version=1;").c_str());
    Database failedUpgrade;
    const auto failedUpgradeResult = failedUpgrade.open(failedV2Path);
    sqlite3* failedUpgradeDb = nullptr;
    std::int64_t failedUpgradeVersion = -1;
    if (sqlite3_open(failedV2Path.c_str(), &failedUpgradeDb) == SQLITE_OK) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(failedUpgradeDb, "PRAGMA user_version", -1, &statement, nullptr) == SQLITE_OK &&
            sqlite3_step(statement) == SQLITE_ROW) failedUpgradeVersion = sqlite3_column_int64(statement, 0);
        if (statement) sqlite3_finalize(statement);
        sqlite3_close_v2(failedUpgradeDb);
    }
    check("failed v1-to-v2 migration rolls back and retains version 1",
          v1WithConflict && failedUpgradeResult && failedUpgradeVersion == 1 && !failedUpgrade.isOpen());

    const auto v2Path = temporary.path() / "existing-v2.sqlite";
    const bool v2Created = rawExec(v2Path, (v1Migration + migration2 +
        "PRAGMA application_id=1514358854; PRAGMA user_version=2; INSERT INTO players(name) VALUES ('Schema Two Player');").c_str());
    Database upgradedV2;
    auto v2Upgrade = upgradedV2.open(v2Path);
    std::int64_t v2PlayerCount = 0, positionIndexTableCount = 0;
    if (!v2Upgrade) v2Upgrade = upgradedV2.scalarInt64("SELECT count(*) FROM players WHERE name='Schema Two Player'", v2PlayerCount);
    if (!v2Upgrade) v2Upgrade = upgradedV2.scalarInt64("SELECT count(*) FROM sqlite_master WHERE type='table' AND name='game_positions'", positionIndexTableCount);
    check("schema v2 gains an empty position index while preserving data",
          v2Created && !v2Upgrade && upgradedV2.schemaVersion() == Database::kSchemaVersion && v2PlayerCount == 1 && positionIndexTableCount == 1,
          v2Upgrade ? v2Upgrade->message : "schema v2 upgrade failed");

    const auto failedV3Path = temporary.path() / "upgrade-v3-failure.sqlite";
    const bool v2ConflictCreated = rawExec(failedV3Path, (v1Migration + migration2 +
        "CREATE TABLE game_positions(unexpected TEXT); PRAGMA application_id=1514358854; PRAGMA user_version=2;").c_str());
    Database failedV3;
    const auto failedV3Result = failedV3.open(failedV3Path);
    sqlite3* failedV3Db = nullptr;
    std::int64_t failedV3Version = -1;
    if (sqlite3_open(failedV3Path.c_str(), &failedV3Db) == SQLITE_OK) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(failedV3Db, "PRAGMA user_version", -1, &statement, nullptr) == SQLITE_OK &&
            sqlite3_step(statement) == SQLITE_ROW) failedV3Version = sqlite3_column_int64(statement, 0);
        if (statement) sqlite3_finalize(statement);
        sqlite3_close_v2(failedV3Db);
    }
    check("failed v2-to-v3 migration rolls back and retains version 2",
          v2ConflictCreated && failedV3Result && failedV3Version == 2 && !failedV3.isOpen());

    const auto v3Path = temporary.path() / "existing-v3.sqlite";
    const bool v3Created = rawExec(v3Path, (v1Migration + migration2 + migration3 +
        "PRAGMA application_id=1514358854; PRAGMA user_version=3; INSERT INTO players(name) VALUES ('Schema Three Player');").c_str());
    Database upgradedV3;
    auto v3Upgrade = upgradedV3.open(v3Path);
    std::int64_t v3PlayerCount = 0, filterTableCount = 0;
    if (!v3Upgrade) v3Upgrade = upgradedV3.scalarInt64("SELECT count(*) FROM players WHERE name='Schema Three Player'", v3PlayerCount);
    if (!v3Upgrade) v3Upgrade = upgradedV3.scalarInt64("SELECT count(*) FROM sqlite_master WHERE type='table' AND name='saved_game_filters'", filterTableCount);
    check("schema v3 gains saved filters while preserving game archive data",
          v3Created && !v3Upgrade && upgradedV3.schemaVersion() == Database::kSchemaVersion && v3PlayerCount == 1 && filterTableCount == 1,
          v3Upgrade ? v3Upgrade->message : "schema v3 upgrade failed");

    const auto failedV4Path = temporary.path() / "upgrade-v4-failure.sqlite";
    const bool v3ConflictCreated = rawExec(failedV4Path, (v1Migration + migration2 + migration3 +
        "CREATE TABLE saved_game_filters(unexpected TEXT); PRAGMA application_id=1514358854; PRAGMA user_version=3;").c_str());
    Database failedV4;
    const auto failedV4Result = failedV4.open(failedV4Path);
    sqlite3* failedV4Db = nullptr;
    std::int64_t failedV4Version = -1;
    if (sqlite3_open(failedV4Path.c_str(), &failedV4Db) == SQLITE_OK) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(failedV4Db, "PRAGMA user_version", -1, &statement, nullptr) == SQLITE_OK &&
            sqlite3_step(statement) == SQLITE_ROW) failedV4Version = sqlite3_column_int64(statement, 0);
        if (statement) sqlite3_finalize(statement);
        sqlite3_close_v2(failedV4Db);
    }
    check("failed v3-to-v4 migration rolls back and retains version 3",
          v3ConflictCreated && failedV4Result && failedV4Version == 3 && !failedV4.isOpen());

    const auto v4Path = temporary.path() / "existing-v4.sqlite";
    const bool v4Created = rawExec(v4Path, (v1Migration + migration2 + migration3 + migration4 +
        "PRAGMA application_id=1514358854; PRAGMA user_version=4;"
        "INSERT INTO games(id,pgn) VALUES (10,'1. e4 *'),(20,'1. d4 *');"
        "INSERT INTO game_positions VALUES (10,'0000000000000000','existing key','000000000000000000000000',0);").c_str());
    Database upgradedV4;
    const auto v4Upgrade = upgradedV4.open(v4Path);
    std::int64_t queuedId = 0, indexedRows = 0, archivedGames = 0;
    check("schema v5 queues only unindexed legacy games and preserves existing rows",
          v4Created && !v4Upgrade && upgradedV4.schemaVersion() == Database::kSchemaVersion &&
          !upgradedV4.scalarInt64("SELECT sum(game_id) FROM pending_position_index", queuedId) && queuedId == 20 &&
          !upgradedV4.scalarInt64("SELECT count(*) FROM game_positions WHERE game_id=10", indexedRows) && indexedRows == 1 &&
          !upgradedV4.scalarInt64("SELECT count(*) FROM games", archivedGames) && archivedGames == 2,
          v4Upgrade ? v4Upgrade->message : "schema v5 migration did not preserve the expected state");

    // --- Phase 1 SCID Database Management Tests ---
    const auto pgnDir = temporary.path() / "pgn_batch";
    std::filesystem::create_directories(pgnDir / "sub");
    {
        std::ofstream f1(pgnDir / "a.pgn");
        f1 << "[Event \"Berlin Open\"]\n[Site \"Berlin\"]\n[Date \"2025.04.10\"]\n[Round \"1\"]\n"
              "[White \"Alpha\"]\n[Black \"Beta\"]\n[Result \"1-0\"]\n[WhiteElo \"2400\"]\n[BlackElo \"2300\"]\n[ECO \"C50\"]\n\n"
              "1. e4 e5 {Main line comment} 2. Nf3 Nc6 3. Bc4 (3. Bb5 a6) 3... Bc5 1-0\n\n";
        std::ofstream f2(pgnDir / "sub" / "b.pgn");
        f2 << "[Event \"Munich Cup\"]\n[Site \"Munich\"]\n[Date \"2026.01.15\"]\n[Round \"2\"]\n"
              "[White \"Gamma\"]\n[Black \"Alpha\"]\n[Result \"1/2-1/2\"]\n[WhiteElo \"2500\"]\n[BlackElo \"2420\"]\n[ECO \"B20\"]\n\n"
              "1. e4 c5 2. Nf3 d6 1/2-1/2\n\n";
    }

    Database scidA;
    const auto scidAPath = temporary.path() / "scid-a.sqlite";
    const auto openA = scidA.open(scidAPath);
    check("scidA opens at schema version 8", !openA && scidA.schemaVersion() == 8);

    const auto dirReport = zelyrachess::database::importPgnDirectory(scidA, pgnDir, zelyrachess::database::PgnImportOptions{}, true);
    check("directory PGN import discovers and imports nested PGN files",
          !dirReport.fatalError && dirReport.filesDiscovered == 2 && dirReport.filesProcessed == 2 && dirReport.gamesImported == 2);

    const auto statsA = zelyrachess::database::computeDatabaseStatistics(scidA);
    check("database statistics accurately summarize games, results, ECO, dates, and Elo",
          !statsA.error && statsA.stats.activeGames == 2 && statsA.stats.deletedGames == 0 &&
          statsA.stats.whiteWins == 1 && statsA.stats.draws == 1 && statsA.stats.gamesWithEco == 2 &&
          statsA.stats.playerCount == 3 && statsA.stats.eventCount == 2 &&
          statsA.stats.averageElo.has_value() && *statsA.stats.averageElo > 2350.0);

    // Extended metadata roundtrip
    zelyrachess::database::GameExtendedMetadata meta;
    meta.timeControl = "90+30";
    meta.sourceName = "FIDE Archive";
    meta.arbiter = "IA Mueller";
    meta.openingName = "Italian Game";
    meta.customFieldsJson = R"({"board":"1","category":"XII"})";
    const auto metaUpdateErr = zelyrachess::database::updateGameExtendedMetadata(scidA, 1, meta);
    const auto metaRead = zelyrachess::database::readGameExtendedMetadata(scidA, 1);
    check("extended game metadata persists and reloads intact",
          !metaUpdateErr && !metaRead.error && metaRead.metadata.timeControl == "90+30" &&
          metaRead.metadata.arbiter == "IA Mueller" && metaRead.metadata.openingName == "Italian Game" &&
          metaRead.metadata.customFieldsJson == R"({"board":"1","category":"XII"})");

    // Soft-delete hides game from normal search, shows in trash, and restores cleanly
    const std::vector<std::int64_t> oneId{1};
    const auto softDel = zelyrachess::database::softDeleteGames(scidA, oneId);
    const auto searchAfterDel = scidA.searchGames(zelyrachess::database::GameSearchOptions{});
    const auto trashList = zelyrachess::database::listDeletedGames(scidA);
    check("soft delete removes game from active search and moves it to trash",
          !softDel.error && softDel.affectedRows == 1 &&
          !searchAfterDel.error && searchAfterDel.totalMatches == 1 &&
          !trashList.error && trashList.totalMatches == 1 && trashList.games.size() == 1 && trashList.games[0].id == 1);

    const auto restoredRep = zelyrachess::database::restoreDeletedGames(scidA, oneId);
    const auto searchAfterRestore = scidA.searchGames(zelyrachess::database::GameSearchOptions{});
    check("restore brings soft-deleted game back into active search",
          !restoredRep.error && restoredRep.affectedRows == 1 && searchAfterRestore.totalMatches == 2);

    // Merge & deduplication into second database
    Database scidB;
    const auto openB = scidB.open(temporary.path() / "scid-b.sqlite");
    const auto merge1 = zelyrachess::database::mergeDatabase(scidA, scidB, true);
    const auto merge2 = zelyrachess::database::mergeDatabase(scidA, scidB, true);
    check("merge copies all active games and skips duplicates on second merge",
          !openB && !merge1.error && merge1.gamesCopied == 2 && merge1.duplicatesSkipped == 0 &&
          !merge2.error && merge2.gamesCopied == 0 && merge2.duplicatesSkipped == 2);

    // Move game from A to a fresh C database & purge trash + compact
    Database scidC;
    const auto openC = scidC.open(temporary.path() / "scid-c.sqlite");
    const auto moved = zelyrachess::database::moveGamesToDatabase(scidA, scidC, oneId, true);
    const auto purged = zelyrachess::database::purgeDeletedGames(scidA);
    const auto compacted = zelyrachess::database::compactDatabase(scidA);
    const auto statsAfterPurge = zelyrachess::database::computeDatabaseStatistics(scidA);
    check("move transfers game, marks source deleted, purge permanently removes it, and compact succeeds",
          !openC && !moved.error && moved.gamesCopied == 1 && moved.sourceMarkedDeleted == 1 &&
          !purged.error && purged.affectedRows == 1 && !compacted &&
          statsAfterPurge.stats.activeGames == 1 && statsAfterPurge.stats.deletedGames == 0);

    // --- Phase 2: Extended Search (Substring, White/Black/Opponent, Category, ECO Prefix, PawnStructure, PlacementOnly, ColorIndependentMoves) ---
    Database scidSearch;
    const auto openSearch = scidSearch.open(temporary.path() / "scid-search.sqlite");
    const auto pgnSearchFile = temporary.path() / "search-fixtures.pgn";
    {
        std::ofstream out(pgnSearchFile);
        out << "[Event \"SuperGM Cup\"]\n[Site \"Wijk\"]\n[Date \"2024.01.10\"]\n[Round \"1\"]\n"
               "[White \"Carlsen, Magnus\"]\n[Black \"Nakamura, Hikaru\"]\n[Result \"1-0\"]\n"
               "[WhiteElo \"2830\"]\n[BlackElo \"2790\"]\n[ECO \"C65\"]\n\n"
               "1. e4 e5 2. Nf3 Nc6 3. Bb5 Nf6 1-0\n\n"
               "[Event \"Club Match\"]\n[Site \"Hamburg\"]\n[Date \"2025.05.20\"]\n[Round \"3\"]\n"
               "[White \"Carlsen, M.\"]\n[Black \"Meier, Hans\"]\n[Result \"0-1\"]\n"
               "[WhiteElo \"2835\"]\n[BlackElo \"2100\"]\n[ECO \"B90\"]\n\n"
               "1. e4 c5 2. Nf3 d6 3. d4 cxd4 0-1\n\n"
               "[Event \"Dup Event\"]\n[Site \"Online\"]\n[Date \"2024.01.11\"]\n[Round \"1\"]\n"
               "[White \"Carlsen, M.\"]\n[Black \"Nakamura, H.\"]\n[Result \"1-0\"]\n"
               "[ECO \"C65\"]\n\n"
               "1. e4 e5 2. Nf3 Nc6 3. Bb5 Nf6 1-0\n\n"
               "[Event \"Fools Mate Bug\"]\n[Site \"Test\"]\n[Date \"2025.06.01\"]\n[Round \"1\"]\n"
               "[White \"Novice\"]\n[Black \"Shark\"]\n[Result \"1-0\"]\n\n"
               "1. f3 e5 2. g4 Qh4# 1-0\n\n";
    }
    const auto impSearch = scidSearch.importPgnFile(pgnSearchFile, zelyrachess::database::PgnImportOptions{});
    check("phase 2-5 fixture database imports all 4 games", !openSearch && !impSearch.fatalError && impSearch.gamesImported == 4);

    {
        zelyrachess::database::GameSearchOptions q;
        q.whitePlayerName = "Carlsen";
        q.playerSubstringMatch = true;
        q.ecoPrefix = "C6";
        const auto res = scidSearch.searchGames(q);
        check("phase 2 substring white player + ECO prefix search works", !res.error && res.totalMatches == 2);
    }
    {
        zelyrachess::database::GameSearchOptions q;
        q.minimumTournamentCategory = 20; // >= 2726 avg Elo -> only 2830 vs 2790 (avg 2810)
        const auto res = scidSearch.searchGames(q);
        check("phase 2 FIDE tournament category filter works", !res.error && res.totalMatches == 1);
    }
    {
        std::atomic_bool stop{false};
        zelyrachess::database::PgnPatternOptions p;
        p.kind = zelyrachess::database::PgnPatternKind::PawnStructure;
        p.fen = "4k3/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/4K3 w - - 0 1";
        p.followingMoves = {"g1f3"};
        const auto res = zelyrachess::database::searchPgnPatterns(scidSearch, p, stop);
        check("phase 2 pawn structure + following moves search matches e4 e5 followed by Nf3", !res.error && res.totalMatches == 2);
    }
    {
        std::atomic_bool stop{false};
        zelyrachess::database::PgnPatternOptions p;
        p.kind = zelyrachess::database::PgnPatternKind::ColorIndependentMoves;
        p.moves = {"e7e5", "e2e4"}; // mirrored version of e2e4 e7e5!
        const auto res = zelyrachess::database::searchPgnPatterns(scidSearch, p, stop);
        check("phase 2 color-independent move sequence search matches mirrored sequence", !res.error && res.totalMatches >= 2);
    }

    // --- Phase 3: Player Encyclopedia, Non-Destructive Aliases & Filtered Statistics ---
    {
        const auto dir = zelyrachess::database::listPlayerDirectory(scidSearch, "Carlsen");
        check("phase 3 player directory filters by name", !dir.error && dir.players.size() == 2);
        const auto profBefore = zelyrachess::database::buildPlayerProfile(scidSearch, "Carlsen, Magnus");
        check("phase 3 player profile before alias has 1 game", profBefore.found && profBefore.profile.totalGames == 1);
        const auto aliasErr = zelyrachess::database::addPlayerAlias(scidSearch, "Carlsen, M.", profBefore.profile.canonicalPlayerId);
        const auto fideErr = zelyrachess::database::setPlayerFideId(scidSearch, profBefore.profile.canonicalPlayerId, "1503014");
        const auto profAfter = zelyrachess::database::buildPlayerProfile(scidSearch, "Carlsen, Magnus");
        check("phase 3 alias merges alternate spellings without altering PGNs and sets FIDE ID",
              !aliasErr && !fideErr && profAfter.found && profAfter.profile.totalGames == 3 &&
              profAfter.profile.fideId == "1503014" && profAfter.profile.eloHistory.size() >= 2 &&
              !profAfter.profile.topOpenings.empty() && !profAfter.profile.topOpponents.empty());
        const auto fStats = zelyrachess::database::computeFilteredStatistics(scidSearch);
        check("phase 3 filtered statistics aggregate years, Elo groups, and top ECOs",
              !fStats.error && fStats.totalGames == 4 && !fStats.byYear.empty() && !fStats.byEloGroup.empty() && !fStats.topEcos.empty());
    }

    // --- Phase 4: Database Engine Analysis Load & Multi-Engine Comparison ---
    {
        zelyrachess::database::EngineAnalysisRecord r1;
        r1.gameId = 1; r1.ply = 2;
        r1.positionFen = "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2";
        r1.engineFingerprint = std::string(64, 'a');
        r1.depth = 20; r1.multiPv = 1; r1.scoreWhite = 35;
        r1.principalVariationJson = R"(["g1f3","b8c6"])";
        r1.infoJson = "[]"; r1.provenanceJson = R"({"engine":"Stockfish"})";

        zelyrachess::database::EngineAnalysisRecord r2 = r1;
        r2.engineFingerprint = std::string(64, 'b');
        r2.scoreWhite = 10;
        r2.provenanceJson = R"({"engine":"Ethereal"})";

        const auto wr = scidSearch.storeEngineAnalysis({r1, r2});
        const auto rd = zelyrachess::database::loadEngineAnalysisForGame(scidSearch, 1);
        const auto cmp = zelyrachess::database::compareEngineAnalysesForGame(scidSearch, 1);
        check("phase 4 engine analysis stores, reloads, and compares multiple engines per ply",
              wr.error.empty() && wr.recordsWritten == 2 && rd.error.empty() && rd.records.size() == 2 &&
              cmp.size() == 1 && cmp[0].bestPerEngine.size() == 2 && cmp[0].maxScoreSpreadCp == 25);
    }

    // --- Phase 5: Duplicate Detection, Conflicting Results & Safe Merge ---
    {
        const auto qual = zelyrachess::database::scanDatabaseQuality(scidSearch);
        check("phase 5 quality scan detects identical move sequences with different players/metadata and conflicting mate result",
              !qual.error && qual.duplicateMoveGroups.size() == 1 && qual.duplicateMoveGroups[0].differsInPlayers &&
              qual.duplicateMoveGroups[0].differsInMetadata && qual.conflictingResultGames.size() == 1);
        const auto keepId = qual.duplicateMoveGroups[0].games[0].gameId;
        const auto dupId = qual.duplicateMoveGroups[0].games[1].gameId;
        const auto mergeErr = zelyrachess::database::mergeDuplicatePair(scidSearch, keepId, dupId);
        const auto qualAfter = zelyrachess::database::scanDatabaseQuality(scidSearch);
        check("phase 5 manual merge moves duplicate safely to trash and clears duplicate group",
              !mergeErr && qualAfter.duplicateMoveGroups.empty());
    }

    return failures == 0 ? 0 : 1;
}
