#pragma once

#include "database/database.h"
#include "database/game_search.h"
#include "database/pgn_import.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace zelyrachess::database {

struct DatabaseStatistics {
    std::int64_t activeGames = 0;
    std::int64_t deletedGames = 0;
    std::int64_t playerCount = 0;
    std::int64_t eventCount = 0;
    std::int64_t whiteWins = 0;
    std::int64_t blackWins = 0;
    std::int64_t draws = 0;
    std::int64_t unfinishedGames = 0;
    std::int64_t gamesWithEco = 0;
    std::int64_t pendingPositionIndexGames = 0;
    std::int64_t indexedPositionRows = 0;
    std::optional<double> averageElo;
    std::optional<std::string> earliestDate;
    std::optional<std::string> latestDate;
    std::uint64_t fileSizeBytes = 0;
};

struct DatabaseStatisticsReport {
    DatabaseStatistics stats;
    std::optional<DatabaseError> error;
};

struct DatabaseOperationReport {
    std::size_t affectedRows = 0;
    std::optional<DatabaseError> error;
};

struct DatabaseTransferReport {
    std::size_t gamesScanned = 0;
    std::size_t gamesCopied = 0;
    std::size_t duplicatesSkipped = 0;
    std::size_t sourceMarkedDeleted = 0;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

struct DirectoryPgnImportReport {
    std::size_t filesDiscovered = 0;
    std::size_t filesProcessed = 0;
    std::size_t gamesSeen = 0;
    std::size_t gamesImported = 0;
    std::size_t duplicates = 0;
    std::size_t gamesRejected = 0;
    std::size_t gamesClassifiedEco = 0;
    bool cancelled = false;
    std::vector<std::string> failedFiles;
    std::vector<PgnImportError> errors;
    std::optional<DatabaseError> fatalError;
};

struct GameExtendedMetadata {
    std::optional<std::string> timeControl;
    std::optional<std::string> sourceName;
    std::optional<std::string> arbiter;
    std::optional<std::string> openingName;
    std::optional<std::string> customFieldsJson;
};

struct GameExtendedMetadataReport {
    GameExtendedMetadata metadata;
    std::optional<DatabaseError> error;
};

[[nodiscard]] DatabaseStatisticsReport computeDatabaseStatistics(const Database& database);

[[nodiscard]] DatabaseOperationReport softDeleteGames(Database& database, std::span<const std::int64_t> gameIds);
[[nodiscard]] DatabaseOperationReport restoreDeletedGames(Database& database, std::span<const std::int64_t> gameIds = {});
[[nodiscard]] DatabaseOperationReport purgeDeletedGames(Database& database, std::span<const std::int64_t> gameIds = {});
[[nodiscard]] GameSearchReport listDeletedGames(const Database& database, std::size_t limit = 100, std::size_t offset = 0);

[[nodiscard]] DatabaseTransferReport copyGamesToDatabase(
    const Database& source, Database& target, std::span<const std::int64_t> gameIds,
    bool skipDuplicates = true, const std::atomic_bool* stop = nullptr);

[[nodiscard]] DatabaseTransferReport moveGamesToDatabase(
    Database& source, Database& target, std::span<const std::int64_t> gameIds,
    bool skipDuplicates = true, const std::atomic_bool* stop = nullptr);

[[nodiscard]] DatabaseTransferReport mergeDatabase(
    const Database& source, Database& target, bool skipDuplicates = true,
    const std::atomic_bool* stop = nullptr);

[[nodiscard]] DirectoryPgnImportReport importPgnDirectory(
    Database& target, const std::filesystem::path& directory,
    const PgnImportOptions& options, bool recursive = true);

[[nodiscard]] std::optional<DatabaseError> updateGameExtendedMetadata(
    Database& database, std::int64_t gameId, const GameExtendedMetadata& metadata);

[[nodiscard]] GameExtendedMetadataReport readGameExtendedMetadata(
    const Database& database, std::int64_t gameId);

struct DatabaseRepairOptions {
    bool moveMalformedToTrash = false;
    bool rebuildPositions = true;
    const std::atomic_bool* stop = nullptr;
};

struct DatabaseRepairReport {
    std::filesystem::path backupPath;
    bool backupCreated = false;
    bool preIntegrityOk = false;
    bool postIntegrityOk = false;
    std::size_t gamesScanned = 0;
    std::size_t plyCountsRepaired = 0;
    std::size_t hashesRepaired = 0;
    std::size_t positionsIndexed = 0;
    std::vector<std::int64_t> malformedGameIds;
    std::vector<std::string> diagnostics;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

[[nodiscard]] std::optional<DatabaseError> compactDatabase(Database& database);

// Creates a mandatory unmodified backup before validating PGNs, repairing ply counts/move hashes,
// rebuilding position indexes, and running pre/post SQLite integrity checks.
[[nodiscard]] DatabaseRepairReport repairAndReindexDatabase(
    Database& database,
    const std::filesystem::path& backupDestination,
    const DatabaseRepairOptions& options = {});

} // namespace zelyrachess::database
