#include "database/database.h"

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
        check("new database migrates to schema version 1", !result && database.schemaVersion() == 1,
              result ? result->message : "schema version mismatch");
        std::int64_t tables = 0;
        result = database.scalarInt64("SELECT count(*) FROM sqlite_master WHERE type='table' AND name IN ('players','events','games','database_metadata')", tables);
        check("initial schema creates its required tables", !result && tables == 4,
              result ? result->message : "missing table");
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
        check("database reopens without another migration", !result && reopened.schemaVersion() == 1,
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
        "PRAGMA journal_mode=WAL; PRAGMA application_id=1514358854; PRAGMA user_version=1;");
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
    const auto migration = readFile(sourceDir / "upgrades" / "0001_initial.sql");
    check("schema reference DDL matches the version 1 migration", schema == migration);

    return failures == 0 ? 0 : 1;
}
