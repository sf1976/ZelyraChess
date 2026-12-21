#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct sqlite3;

namespace zelyrachess::database {

struct PgnImportOptions;
struct PgnImportReport;
struct PgnImportSourcesReport;
struct GameSearchOptions;
struct GameSearchReport;
struct GamePgnReport;
struct SavedGameFilter;
struct SavedGameFilterReport;
struct PgnExportOptions;
struct PgnExportReport;
struct PgnVisitReport;
struct EngineAnalysisRecord;
struct EngineAnalysisWriteReport;
struct PositionIndexReport;
struct PositionIndexOptions;
struct PositionSearchOptions;
struct PositionSearchReport;
struct MaterialSearchOptions;

enum class ErrorCode {
    InvalidState,
    InvalidPath,
    Sqlite,
    ForeignDatabase,
    UnsupportedSchema,
    CorruptDatabase,
    Backup,
    InvalidArgument
};

struct DatabaseError {
    ErrorCode code = ErrorCode::Sqlite;
    int sqliteCode = 0;
    std::string message;
};

class Database final {
public:
    static constexpr int kSchemaVersion = 8;

    Database() = default;
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&& other) noexcept;
    Database& operator=(Database&& other) noexcept;

    // Returns no error on success. A failed open leaves any existing handle intact.
    [[nodiscard]] std::optional<DatabaseError> open(const std::filesystem::path& path);
    // Inspect an existing database without creating or migrating it.
    [[nodiscard]] std::optional<DatabaseError> openReadOnly(const std::filesystem::path& path);
    void close() noexcept;
    [[nodiscard]] bool isOpen() const noexcept { return handle_ != nullptr; }
    [[nodiscard]] int schemaVersion() const noexcept { return schemaVersion_; }
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }
    [[nodiscard]] sqlite3* rawHandle() const noexcept { return handle_; }

    // SQL passed here must be trusted application SQL. Imported data must use prepared statements.
    [[nodiscard]] std::optional<DatabaseError> executeSql(std::string_view sql);
    [[nodiscard]] std::optional<DatabaseError> scalarInt64(std::string_view sql, std::int64_t& value) const;
    [[nodiscard]] std::optional<DatabaseError> verifyIntegrity() const;
    [[nodiscard]] std::optional<DatabaseError> backupTo(const std::filesystem::path& destination) const;
    // The destination must be closed in this process; on failure its prior file remains intact.
    [[nodiscard]] static std::optional<DatabaseError> restoreFrom(
        const std::filesystem::path& backup, const std::filesystem::path& destination);
    [[nodiscard]] PgnImportReport importPgnFile(const std::filesystem::path& path,
                                                const PgnImportOptions& options);
    [[nodiscard]] PgnImportSourcesReport recentPgnImportSources() const;
    [[nodiscard]] GameSearchReport searchGames(const GameSearchOptions& options,
                                               const std::atomic_bool* stop = nullptr,
                                               bool countMatches = true) const;
    [[nodiscard]] GamePgnReport gamePgn(std::int64_t gameId) const;
    [[nodiscard]] std::optional<DatabaseError> saveGameFilter(std::string_view name, const GameSearchOptions& options);
    [[nodiscard]] SavedGameFilterReport savedGameFilters() const;
    [[nodiscard]] std::optional<DatabaseError> deleteGameFilter(std::int64_t id);
    // Exports the complete filtered result set, independent of options.limit/offset.
    [[nodiscard]] PgnExportReport exportPgnFile(const std::filesystem::path& destination,
                                                const GameSearchOptions& options,
                                                const PgnExportOptions& exportOptions);
    // Streams every matching stored PGN without applying limit/offset. The view is valid only
    // for the duration of the callback; callbacks returning false cancel the visit.
    [[nodiscard]] PgnVisitReport visitGamePgns(const GameSearchOptions& options,
        const std::function<bool(std::int64_t gameId, std::string_view pgn)>& visitor,
        const std::atomic_bool* stop = nullptr) const;
    [[nodiscard]] EngineAnalysisWriteReport storeEngineAnalysis(
        const std::vector<EngineAnalysisRecord>& records);
    [[nodiscard]] PositionIndexReport rebuildPositionIndex(const PositionIndexOptions& options);
    [[nodiscard]] PositionSearchReport searchPosition(const PositionSearchOptions& options) const;
    [[nodiscard]] PositionSearchReport searchMaterial(const MaterialSearchOptions& options) const;

private:
    sqlite3* handle_ = nullptr;
    std::filesystem::path path_;
    int schemaVersion_ = 0;
};

} // namespace zelyrachess::database
