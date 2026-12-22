#pragma once

#include "database/database.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::database {

struct DuplicateGameEntry {
    std::int64_t gameId = 0;
    std::string white;
    std::string black;
    std::string event;
    std::string playedOn;
    std::string result;
    std::int64_t plyCount = 0;
};

struct DuplicateMoveGroup {
    std::string moveHash;
    bool differsInPlayers = false;
    bool differsInMetadata = false;
    std::vector<DuplicateGameEntry> games;
};

struct ProbableDuplicateGroup {
    std::string matchKey;
    std::string reason;
    std::vector<DuplicateGameEntry> games;
};

struct QualityIssueEntry {
    std::int64_t gameId = 0;
    std::string white;
    std::string black;
    std::string playedOn;
    std::string result;
    std::string reason;
};

struct DatabaseQualityReport {
    std::size_t gamesScanned = 0;
    std::size_t hashesPopulated = 0;
    std::vector<DuplicateMoveGroup> duplicateMoveGroups;
    std::vector<ProbableDuplicateGroup> probableDuplicateGroups;
    std::vector<QualityIssueEntry> incompleteGames;
    std::vector<QualityIssueEntry> malformedPgnGames;
    std::vector<QualityIssueEntry> conflictingResultGames;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

[[nodiscard]] std::size_t populateMissingMoveHashes(
    Database& database, const std::atomic_bool* stop = nullptr,
    std::optional<DatabaseError>* errorOut = nullptr);

[[nodiscard]] DatabaseQualityReport scanDatabaseQuality(
    Database& database, const std::atomic_bool* stop = nullptr);

// Safely merges missing metadata from duplicateGameId into keepGameId and soft-deletes duplicateGameId.
[[nodiscard]] std::optional<DatabaseError> mergeDuplicatePair(
    Database& database, std::int64_t keepGameId, std::int64_t duplicateGameId);

} // namespace zelyrachess::database
