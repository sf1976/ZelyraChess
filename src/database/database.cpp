#include "database/database.h"

#include "database_migrations.h"

#include <sqlite3.h>

#include <atomic>
#include <chrono>
#include <system_error>
#include <thread>
#include <utility>
#include <unistd.h>

namespace zelyrachess::database {
namespace {
constexpr int kApplicationId = 0x5A434846; // "ZCHF"
constexpr int kMaxValueBytes = 64 * 1024 * 1024;
constexpr auto kBusyRetryLimit = std::chrono::seconds(5);

DatabaseError error(ErrorCode code, std::string message, int sqliteCode = 0) {
    return DatabaseError{code, sqliteCode, std::move(message)};
}

DatabaseError sqliteError(sqlite3* db, ErrorCode code = ErrorCode::Sqlite) {
    return error(code, db ? sqlite3_errmsg(db) : "SQLite operation failed", db ? sqlite3_errcode(db) : SQLITE_ERROR);
}

std::optional<DatabaseError> execute(sqlite3* db, std::string_view sql) {
    if (sql.find('\0') != std::string_view::npos)
        return error(ErrorCode::Sqlite, "SQL contains an embedded NUL byte.", SQLITE_MISUSE);
    std::string terminated(sql);
    char* message = nullptr;
    const int result = sqlite3_exec(db, terminated.c_str(), nullptr, nullptr, &message);
    if (result == SQLITE_OK) return std::nullopt;
    const std::string detail = message ? message : sqlite3_errmsg(db);
    sqlite3_free(message);
    return error(ErrorCode::Sqlite, detail, result);
}

std::optional<DatabaseError> scalar(sqlite3* db, const char* sql, std::int64_t& value) {
    sqlite3_stmt* statement = nullptr;
    const int prepared = sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
    if (prepared != SQLITE_OK) return sqliteError(db);
    const int stepped = sqlite3_step(statement);
    if (stepped != SQLITE_ROW) {
        sqlite3_finalize(statement);
        return sqliteError(db);
    }
    value = sqlite3_column_int64(statement, 0);
    const int finished = sqlite3_step(statement);
    sqlite3_finalize(statement);
    if (finished != SQLITE_DONE) return sqliteError(db);
    return std::nullopt;
}

std::optional<DatabaseError> countUserTables(sqlite3* db, std::int64_t& count) {
    return scalar(db,
        "SELECT count(*) FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%'", count);
}

std::optional<DatabaseError> checkIntegrity(sqlite3* db) {
    sqlite3_stmt* statement = nullptr;
    const int prepared = sqlite3_prepare_v2(db, "PRAGMA quick_check", -1, &statement, nullptr);
    if (prepared != SQLITE_OK) return sqliteError(db, ErrorCode::CorruptDatabase);
    const int stepped = sqlite3_step(statement);
    const auto* text = stepped == SQLITE_ROW ? sqlite3_column_text(statement, 0) : nullptr;
    const bool valid = text && std::string_view(reinterpret_cast<const char*>(text)) == "ok" &&
                       sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    if (!valid) return error(ErrorCode::CorruptDatabase, "SQLite quick_check found database damage.");
    return std::nullopt;
}

std::optional<DatabaseError> checkSchema(sqlite3* db, int version) {
    std::int64_t tables = 0;
    auto result = scalar(db,
        version >= 4
            ? "SELECT count(*) FROM sqlite_master WHERE type='table' AND name IN "
              "('database_metadata','players','events','games','game_positions','saved_game_filters','game_analysis')"
        : version >= 3
            ? "SELECT count(*) FROM sqlite_master WHERE type='table' AND name IN "
              "('database_metadata','players','events','games','game_positions')"
            : "SELECT count(*) FROM sqlite_master WHERE type='table' AND name IN "
              "('database_metadata','players','events','games')", tables);
    if (result) return result;
    std::int64_t indexes = 0;
    result = scalar(db,
        version >= 4
            ? "SELECT count(*) FROM sqlite_master WHERE type='index' AND name IN "
              "('games_played_on_idx','games_white_player_date_idx','games_black_player_date_idx',"
              "'games_event_round_idx','games_result_idx','games_eco_idx','games_source_sha256_idx',"
              "'players_name_nocase_idx','events_identity_idx','game_positions_hash_idx','game_positions_material_idx',"
              "'game_analysis_lookup_idx')"
        : version >= 3
            ? "SELECT count(*) FROM sqlite_master WHERE type='index' AND name IN "
              "('games_played_on_idx','games_white_player_date_idx','games_black_player_date_idx',"
              "'games_event_round_idx','games_result_idx','games_eco_idx','games_source_sha256_idx',"
              "'players_name_nocase_idx','events_identity_idx','game_positions_hash_idx','game_positions_material_idx')"
            : version >= 2
            ? "SELECT count(*) FROM sqlite_master WHERE type='index' AND name IN "
              "('games_played_on_idx','games_white_player_date_idx','games_black_player_date_idx',"
              "'games_event_round_idx','games_result_idx','games_eco_idx','games_source_sha256_idx',"
              "'players_name_nocase_idx','events_identity_idx')"
            : "SELECT count(*) FROM sqlite_master WHERE type='index' AND name IN "
              "('games_played_on_idx','games_white_player_date_idx','games_black_player_date_idx',"
              "'games_event_round_idx','games_result_idx','games_eco_idx','games_source_sha256_idx')",
        indexes);
    if (result) return result;
    if (tables != (version >= 4 ? 7 : version >= 3 ? 5 : 4) ||
        indexes != (version >= 4 ? 12 : version >= 3 ? 11 : version >= 2 ? 9 : 7))
        return error(ErrorCode::CorruptDatabase, "Database is missing required schema objects.");
    if (version >= 5) {
        std::int64_t queueObjects = 0;
        result = scalar(db, "SELECT count(*) FROM sqlite_master WHERE "
            "(type='table' AND name='pending_position_index') OR (type='trigger' AND name IN "
            "('games_enqueue_position_index','games_invalidate_position_index','game_positions_requeue_on_delete'))",
            queueObjects);
        if (result) return result;
        if (queueObjects != 4) return error(ErrorCode::CorruptDatabase, "The position-index queue is incomplete.");
    }
    if (version >= 6) {
        std::int64_t importTables = 0;
        result = scalar(db, "SELECT count(*) FROM sqlite_master WHERE type='table' AND name='pgn_import_progress'", importTables);
        if (result) return result;
        if (importTables != 1) return error(ErrorCode::CorruptDatabase, "PGN import progress storage is missing.");
    }
    if (version >= 7) {
        std::int64_t revisionColumn = 0;
        result = scalar(db, "SELECT count(*) FROM pragma_table_info('pgn_import_progress') WHERE name='parser_revision'",
                        revisionColumn);
        if (result) return result;
        if (revisionColumn != 1) return error(ErrorCode::CorruptDatabase, "PGN import parser revision storage is missing.");
    }
    if (version >= 8) {
        std::int64_t scidColumns = 0;
        result = scalar(db, "SELECT count(*) FROM pragma_table_info('games') WHERE name IN "
                            "('deleted_at','time_control','source_name','arbiter','opening_name','custom_fields_json','move_hash')",
                        scidColumns);
        if (result) return result;
        std::int64_t aliasTable = 0;
        result = scalar(db, "SELECT count(*) FROM sqlite_master WHERE type='table' AND name='player_aliases'", aliasTable);
        if (result) return result;
        if (scidColumns != 7 || aliasTable != 1)
            return error(ErrorCode::CorruptDatabase, "SCID database extension schema objects are incomplete.");
    }
    return std::nullopt;
}

std::optional<DatabaseError> migrate(sqlite3* db, int& version) {
    while (version < Database::kSchemaVersion) {
        const int nextVersion = version + 1;
        if (auto result = execute(db, "BEGIN IMMEDIATE")) return result;
        std::optional<DatabaseError> failure;
        if (nextVersion == 1) {
            failure = execute(db, migrations::kMigration0001);
            if (!failure) failure = execute(db, "PRAGMA application_id=1514358854");
        } else if (nextVersion == 2) {
            failure = execute(db, migrations::kMigration0002);
        } else if (nextVersion == 3) {
            failure = execute(db, migrations::kMigration0003);
        } else if (nextVersion == 4) {
            failure = execute(db, migrations::kMigration0004);
        } else if (nextVersion == 5) {
            failure = execute(db, migrations::kMigration0005);
        } else if (nextVersion == 6) {
            failure = execute(db, migrations::kMigration0006);
        } else if (nextVersion == 7) {
            failure = execute(db, migrations::kMigration0007);
        } else if (nextVersion == 8) {
            failure = execute(db, migrations::kMigration0008);
        } else {
            failure = error(ErrorCode::UnsupportedSchema, "No migration is available for the requested schema version.");
        }
        if (!failure) failure = execute(db, "PRAGMA user_version=" + std::to_string(nextVersion));
        if (!failure) failure = execute(db, "COMMIT");
        if (failure) {
            (void)execute(db, "ROLLBACK");
            return failure;
        }
        version = nextVersion;
    }
    return std::nullopt;
}

bool samePath(const std::filesystem::path& left, const std::filesystem::path& right) {
    std::error_code ec;
    if (std::filesystem::exists(left, ec) && !ec && std::filesystem::exists(right, ec) && !ec)
        return std::filesystem::equivalent(left, right, ec) && !ec;
    ec.clear();
    const auto absoluteLeft = std::filesystem::absolute(left, ec).lexically_normal();
    if (ec) return left.lexically_normal() == right.lexically_normal();
    const auto absoluteRight = std::filesystem::absolute(right, ec).lexically_normal();
    if (ec) return absoluteLeft == right.lexically_normal();
    return absoluteLeft == absoluteRight;
}

std::optional<DatabaseError> validateFile(const std::filesystem::path& path) {
    sqlite3* db = nullptr;
    const auto nativePath = path.string();
    const int opened = sqlite3_open_v2(nativePath.c_str(), &db, SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (opened != SQLITE_OK) {
        const auto result = sqliteError(db, ErrorCode::CorruptDatabase);
        if (db) sqlite3_close_v2(db);
        return result;
    }
    sqlite3_busy_timeout(db, 5000);
    std::int64_t applicationId = 0;
    std::int64_t version = 0;
    auto result = scalar(db, "PRAGMA application_id", applicationId);
    if (!result) result = scalar(db, "PRAGMA user_version", version);
    if (!result && applicationId != kApplicationId)
        result = error(ErrorCode::ForeignDatabase, "File is not a ZelyraChess database.");
    if (!result && (version < 1 || version > Database::kSchemaVersion))
        result = error(ErrorCode::UnsupportedSchema, "Backup schema version is not supported.");
    if (!result) result = checkIntegrity(db);
    if (!result) result = checkSchema(db, static_cast<int>(version));
    sqlite3_close_v2(db);
    return result;
}

std::filesystem::path temporarySibling(const std::filesystem::path& destination) {
    static std::atomic<std::uint64_t> sequence{0};
    for (int attempt = 0; attempt < 100; ++attempt) {
        const auto suffix = std::string(".zelyra-tmp-") + std::to_string(static_cast<long long>(::getpid())) +
                            "-" + std::to_string(sequence.fetch_add(1, std::memory_order_relaxed));
        auto temporary = destination;
        temporary += suffix;
        std::error_code ec;
        if (!std::filesystem::exists(temporary, ec) && !ec) return temporary;
    }
    return {};
}

std::optional<DatabaseError> createBackup(sqlite3* source, const std::filesystem::path& destination) {
    if (destination.empty()) return error(ErrorCode::InvalidPath, "Backup destination is empty.");
    const auto parent = destination.has_parent_path() ? destination.parent_path() : std::filesystem::current_path();
    std::error_code ec;
    if (!std::filesystem::is_directory(parent, ec) || ec)
        return error(ErrorCode::InvalidPath, "Backup destination directory does not exist.");
    const auto temporary = temporarySibling(destination);
    if (temporary.empty()) return error(ErrorCode::Backup, "Could not allocate a temporary backup path.");

    sqlite3* output = nullptr;
    const auto nativePath = temporary.string();
    const int opened = sqlite3_open_v2(nativePath.c_str(), &output,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_EXCLUSIVE | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (opened != SQLITE_OK) {
        auto failure = sqliteError(output, ErrorCode::Backup);
        if (output) sqlite3_close_v2(output);
        std::filesystem::remove(temporary, ec);
        return failure;
    }

    auto* backup = sqlite3_backup_init(output, "main", source, "main");
    if (!backup) {
        auto failure = sqliteError(output, ErrorCode::Backup);
        sqlite3_close_v2(output);
        std::filesystem::remove(temporary, ec);
        return failure;
    }
    const auto started = std::chrono::steady_clock::now();
    int step = SQLITE_OK;
    do {
        step = sqlite3_backup_step(backup, -1);
        if (step == SQLITE_BUSY || step == SQLITE_LOCKED) {
            if (std::chrono::steady_clock::now() - started >= kBusyRetryLimit) break;
            sqlite3_sleep(10);
        }
    } while (step == SQLITE_OK || step == SQLITE_BUSY || step == SQLITE_LOCKED);
    const int finished = sqlite3_backup_finish(backup);
    std::optional<DatabaseError> failure;
    if (step != SQLITE_DONE || finished != SQLITE_OK)
        failure = sqliteError(output, ErrorCode::Backup);
    const int closed = sqlite3_close(output);
    if (!failure && closed != SQLITE_OK) {
        sqlite3_close_v2(output);
        failure = error(ErrorCode::Backup, "Could not close the temporary backup.", closed);
    }
    if (!failure) {
        std::filesystem::permissions(temporary,
            std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
            std::filesystem::perm_options::replace, ec);
        if (ec) failure = error(ErrorCode::Backup, "Could not restrict backup file permissions: " + ec.message());
    }
    if (!failure) failure = validateFile(temporary);
    if (!failure) {
        std::filesystem::rename(temporary, destination, ec);
        if (ec) failure = error(ErrorCode::Backup, "Could not atomically install backup: " + ec.message());
    }
    if (failure) {
        std::filesystem::remove(temporary, ec);
        auto journal = temporary;
        journal += "-journal";
        std::filesystem::remove(journal, ec);
    }
    return failure;
}
}

Database::~Database() { close(); }

Database::Database(Database&& other) noexcept
    : handle_(std::exchange(other.handle_, nullptr)), path_(std::move(other.path_)),
      schemaVersion_(std::exchange(other.schemaVersion_, 0)) {}

Database& Database::operator=(Database&& other) noexcept {
    if (this == &other) return *this;
    close();
    handle_ = std::exchange(other.handle_, nullptr);
    path_ = std::move(other.path_);
    schemaVersion_ = std::exchange(other.schemaVersion_, 0);
    return *this;
}

std::optional<DatabaseError> Database::open(const std::filesystem::path& path) {
    if (path.empty()) return error(ErrorCode::InvalidPath, "Database path is empty.");
    sqlite3* candidate = nullptr;
    const auto nativePath = path.string();
    const int opened = sqlite3_open_v2(nativePath.c_str(), &candidate,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (opened != SQLITE_OK) {
        auto failure = sqliteError(candidate);
        if (candidate) sqlite3_close_v2(candidate);
        return failure;
    }
    sqlite3_extended_result_codes(candidate, 1);
    sqlite3_busy_timeout(candidate, 5000);
    sqlite3_limit(candidate, SQLITE_LIMIT_LENGTH, kMaxValueBytes);

    std::optional<DatabaseError> failure = execute(candidate, "PRAGMA foreign_keys=ON");
    if (!failure) failure = execute(candidate, "PRAGMA trusted_schema=OFF");
    if (!failure) failure = execute(candidate, "PRAGMA synchronous=FULL");
    std::int64_t applicationId = 0;
    std::int64_t version = 0;
    if (!failure) failure = scalar(candidate, "PRAGMA application_id", applicationId);
    if (!failure) failure = scalar(candidate, "PRAGMA user_version", version);
    if (!failure && applicationId != 0 && applicationId != kApplicationId)
        failure = error(ErrorCode::ForeignDatabase, "File belongs to another SQLite application.");
    if (!failure && applicationId == 0 && version != 0)
        failure = error(ErrorCode::ForeignDatabase, "Unmarked SQLite file has a schema version.");
    if (!failure && version > kSchemaVersion)
        failure = error(ErrorCode::UnsupportedSchema, "Database was created by a newer ZelyraChess version.");
    if (!failure && version < 0)
        failure = error(ErrorCode::UnsupportedSchema, "Database schema version is invalid.");
    if (!failure && version == 0 && applicationId == 0) {
        std::int64_t tableCount = 0;
        failure = countUserTables(candidate, tableCount);
        if (!failure && tableCount != 0)
            failure = error(ErrorCode::ForeignDatabase, "Unmarked SQLite file already contains application tables.");
    }
    // Validate an existing schema before changing any persistent journal setting.
    // A malformed or foreign file must remain untouched when open() rejects it.
    if (!failure && version > 0) failure = checkIntegrity(candidate);
    if (!failure && version > 0) failure = checkSchema(candidate, static_cast<int>(version));
    if (!failure) failure = execute(candidate, "PRAGMA journal_mode=DELETE");
    int currentVersion = static_cast<int>(version);
    if (!failure && currentVersion < kSchemaVersion) failure = migrate(candidate, currentVersion);
    if (!failure) failure = checkIntegrity(candidate);
    if (!failure) failure = checkSchema(candidate, currentVersion);
    if (!failure) failure = execute(candidate, "PRAGMA temp_store=MEMORY");
    if (!failure) failure = execute(candidate, "PRAGMA cache_size=-32768");
    if (!failure) {
        const int defensive = sqlite3_db_config(candidate, SQLITE_DBCONFIG_DEFENSIVE, 1, nullptr);
        if (defensive != SQLITE_OK) failure = sqliteError(candidate);
    }
    if (failure) {
        sqlite3_close_v2(candidate);
        return failure;
    }

    close();
    handle_ = candidate;
    path_ = path;
    schemaVersion_ = currentVersion;
    return std::nullopt;
}

std::optional<DatabaseError> Database::openReadOnly(const std::filesystem::path& path) {
    if (path.empty()) return error(ErrorCode::InvalidPath, "Database path is empty.");
    sqlite3* candidate = nullptr;
    const int opened = sqlite3_open_v2(path.c_str(), &candidate, SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (opened != SQLITE_OK) {
        const auto failure = sqliteError(candidate);
        if (candidate) sqlite3_close_v2(candidate);
        return failure;
    }
    sqlite3_busy_timeout(candidate, 5000);
    sqlite3_limit(candidate, SQLITE_LIMIT_LENGTH, kMaxValueBytes);
    auto failure = execute(candidate, "PRAGMA trusted_schema=OFF");
    std::int64_t applicationId = 0, version = 0;
    if (!failure) failure = scalar(candidate, "PRAGMA application_id", applicationId);
    if (!failure) failure = scalar(candidate, "PRAGMA user_version", version);
    if (!failure && applicationId != kApplicationId)
        failure = error(ErrorCode::ForeignDatabase, "File is not a ZelyraChess database.");
    if (!failure && (version < 1 || version > kSchemaVersion))
        failure = error(ErrorCode::UnsupportedSchema, "Database schema version is not supported.");
    if (!failure) failure = checkSchema(candidate, static_cast<int>(version));
    if (!failure) failure = execute(candidate, "PRAGMA temp_store=MEMORY");
    if (!failure) failure = execute(candidate, "PRAGMA cache_size=-32768");
    if (failure) {
        sqlite3_close_v2(candidate);
        return failure;
    }
    close();
    handle_ = candidate;
    path_ = path;
    schemaVersion_ = static_cast<int>(version);
    return std::nullopt;
}

void Database::close() noexcept {
    if (handle_) sqlite3_close_v2(std::exchange(handle_, nullptr));
    path_.clear();
    schemaVersion_ = 0;
}

std::optional<DatabaseError> Database::executeSql(std::string_view sql) {
    if (!handle_) return error(ErrorCode::InvalidState, "Database is not open.");
    return execute(handle_, sql);
}

std::optional<DatabaseError> Database::scalarInt64(std::string_view sql, std::int64_t& value) const {
    if (!handle_) return error(ErrorCode::InvalidState, "Database is not open.");
    if (sql.find('\0') != std::string_view::npos)
        return error(ErrorCode::Sqlite, "SQL contains an embedded NUL byte.", SQLITE_MISUSE);
    sqlite3_stmt* statement = nullptr;
    const std::string terminated(sql);
    const int prepared = sqlite3_prepare_v2(handle_, terminated.c_str(), -1, &statement, nullptr);
    if (prepared != SQLITE_OK) return sqliteError(handle_);
    const int stepped = sqlite3_step(statement);
    if (stepped != SQLITE_ROW) {
        sqlite3_finalize(statement);
        return sqliteError(handle_);
    }
    value = sqlite3_column_int64(statement, 0);
    const int finished = sqlite3_step(statement);
    sqlite3_finalize(statement);
    if (finished != SQLITE_DONE) return sqliteError(handle_);
    return std::nullopt;
}

std::optional<DatabaseError> Database::verifyIntegrity() const {
    if (!handle_) return error(ErrorCode::InvalidState, "Database is not open.");
    return checkIntegrity(handle_);
}

std::optional<DatabaseError> Database::backupTo(const std::filesystem::path& destination) const {
    if (!handle_) return error(ErrorCode::InvalidState, "Database is not open.");
    if (samePath(path_, destination)) return error(ErrorCode::InvalidPath, "Backup must use a different file.");
    return createBackup(handle_, destination);
}

std::optional<DatabaseError> Database::restoreFrom(
    const std::filesystem::path& backup, const std::filesystem::path& destination) {
    if (backup.empty() || destination.empty() || samePath(backup, destination))
        return error(ErrorCode::InvalidPath, "Backup and database must be distinct, non-empty paths.");
    if (auto result = validateFile(backup)) return result;
    sqlite3* source = nullptr;
    const auto nativeBackup = backup.string();
    const int opened = sqlite3_open_v2(nativeBackup.c_str(), &source,
        SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (opened != SQLITE_OK) {
        auto failure = sqliteError(source, ErrorCode::Backup);
        if (source) sqlite3_close_v2(source);
        return failure;
    }
    sqlite3_busy_timeout(source, 5000);
    const auto result = createBackup(source, destination);
    sqlite3_close_v2(source);
    return result;
}

} // namespace zelyrachess::database
