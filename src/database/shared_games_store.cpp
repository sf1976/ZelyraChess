#include "database/shared_games_store.h"

#include <sqlite3.h>

#include <chrono>
#include <system_error>

namespace zelyrachess::database {
namespace {

class Connection final {
public:
    explicit Connection(const std::filesystem::path& path) {
        std::error_code ec;
        if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) { error_ = "Could not create the shared-games directory: " + ec.message(); return; }
        const auto nativePath = path.string();
        const int opened = sqlite3_open_v2(nativePath.c_str(), &db_,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
        if (opened != SQLITE_OK) { fail("Could not open the shared-games database"); return; }
        sqlite3_busy_timeout(db_, 5000);
        if (!execute("PRAGMA journal_mode=WAL") || !execute("PRAGMA synchronous=FULL") ||
            !execute("CREATE TABLE IF NOT EXISTS shared_games ("
                     "id INTEGER PRIMARY KEY, pgn TEXT NOT NULL, viewer_url TEXT NOT NULL, "
                     "shared_at_unix_ms INTEGER NOT NULL)")) return;
        if (!execute("CREATE INDEX IF NOT EXISTS shared_games_time_idx ON shared_games(shared_at_unix_ms DESC)")) return;
        sqlite3_stmt* version = nullptr;
        if (sqlite3_prepare_v2(db_, "PRAGMA user_version", -1, &version, nullptr) != SQLITE_OK) {
            fail("Could not read the shared-games database version"); return;
        }
        const int step = sqlite3_step(version);
        const int current = step == SQLITE_ROW ? sqlite3_column_int(version, 0) : -1;
        sqlite3_finalize(version);
        if (current < 0 || current > 1) { error_ = "The shared-games database uses an unsupported schema version."; return; }
        if (current == 0 && !execute("PRAGMA user_version=1")) return;
        valid_ = true;
    }
    ~Connection() { if (db_) sqlite3_close(db_); }
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
    [[nodiscard]] sqlite3* get() const { return db_; }
    [[nodiscard]] const std::string& error() const { return error_; }
    [[nodiscard]] bool valid() const { return valid_; }
    [[nodiscard]] bool execute(const char* sql) {
        char* message = nullptr;
        const int code = sqlite3_exec(db_, sql, nullptr, nullptr, &message);
        if (code == SQLITE_OK) return true;
        error_ = message ? message : sqlite3_errmsg(db_);
        sqlite3_free(message);
        return false;
    }
    void fail(const char* action) {
        error_ = std::string(action) + ": " + (db_ ? sqlite3_errmsg(db_) : "SQLite could not open the file");
    }
private:
    sqlite3* db_ = nullptr;
    std::string error_;
    bool valid_ = false;
};

std::optional<SharedGamesError> errorFrom(const Connection& connection) {
    return SharedGamesError{connection.error().empty() ? "Shared-games database operation failed." : connection.error()};
}

bool bindText(sqlite3_stmt* statement, int index, std::string_view text) {
    return sqlite3_bind_text64(statement, index, text.data(), text.size(), SQLITE_TRANSIENT, SQLITE_UTF8) == SQLITE_OK;
}

} // namespace

std::optional<SharedGamesError> SharedGamesStore::save(
    const std::filesystem::path& path, std::string_view pgn, std::string_view viewerUrl) {
    if (path.empty()) return SharedGamesError{"A writable application data directory is not available."};
    if (pgn.empty() || pgn.size() > 32 * 1024 || viewerUrl.empty() || viewerUrl.size() > 2048)
        return SharedGamesError{"The PGN or viewer link is empty or exceeds its size limit."};
    Connection connection(path);
    if (!connection.valid()) return errorFrom(connection);
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(connection.get(),
        "INSERT INTO shared_games(pgn,viewer_url,shared_at_unix_ms) VALUES(?1,?2,?3)", -1, &statement, nullptr) != SQLITE_OK)
        return errorFrom(connection);
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    bool bound = bindText(statement, 1, pgn) && bindText(statement, 2, viewerUrl) &&
        sqlite3_bind_int64(statement, 3, now) == SQLITE_OK;
    const int stepped = bound ? sqlite3_step(statement) : SQLITE_ERROR;
    sqlite3_finalize(statement);
    if (!bound || stepped != SQLITE_DONE) { connection.fail("Could not save the shared game"); return errorFrom(connection); }
    return std::nullopt;
}

std::optional<SharedGamesError> SharedGamesStore::list(
    const std::filesystem::path& path, std::vector<SharedGameRecord>& records) {
    records.clear();
    if (path.empty()) return SharedGamesError{"A writable application data directory is not available."};
    Connection connection(path);
    if (!connection.valid()) return errorFrom(connection);
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(connection.get(),
        "SELECT id,pgn,viewer_url,shared_at_unix_ms FROM shared_games ORDER BY shared_at_unix_ms DESC,id DESC LIMIT 10000",
        -1, &statement, nullptr) != SQLITE_OK) return errorFrom(connection);
    int step = SQLITE_OK;
    while ((step = sqlite3_step(statement)) == SQLITE_ROW) {
        const auto* pgn = reinterpret_cast<const char*>(sqlite3_column_text(statement, 1));
        const auto* url = reinterpret_cast<const char*>(sqlite3_column_text(statement, 2));
        const int pgnBytes = sqlite3_column_bytes(statement, 1);
        const int urlBytes = sqlite3_column_bytes(statement, 2);
        if (!pgn || !url || pgnBytes < 0 || pgnBytes > 32 * 1024 || urlBytes < 0 || urlBytes > 2048) {
            sqlite3_finalize(statement);
            return SharedGamesError{"The shared-games database contains an invalid record."};
        }
        records.push_back({sqlite3_column_int64(statement, 0), std::string(pgn, static_cast<std::size_t>(pgnBytes)),
                           std::string(url, static_cast<std::size_t>(urlBytes)), sqlite3_column_int64(statement, 3)});
    }
    sqlite3_finalize(statement);
    if (step != SQLITE_DONE) { connection.fail("Could not read shared games"); return errorFrom(connection); }
    return std::nullopt;
}

std::optional<SharedGamesError> SharedGamesStore::remove(const std::filesystem::path& path, std::int64_t id) {
    if (id <= 0) return SharedGamesError{"Invalid shared-game identifier."};
    if (path.empty()) return SharedGamesError{"A writable application data directory is not available."};
    Connection connection(path);
    if (!connection.valid()) return errorFrom(connection);
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(connection.get(), "DELETE FROM shared_games WHERE id=?1", -1, &statement, nullptr) != SQLITE_OK)
        return errorFrom(connection);
    const bool bound = sqlite3_bind_int64(statement, 1, id) == SQLITE_OK;
    const int stepped = bound ? sqlite3_step(statement) : SQLITE_ERROR;
    sqlite3_finalize(statement);
    if (!bound || stepped != SQLITE_DONE) { connection.fail("Could not delete the shared game"); return errorFrom(connection); }
    return std::nullopt;
}

} // namespace zelyrachess::database
