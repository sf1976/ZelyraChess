#pragma once

#include "database/database.h"
#include "core/chess/position.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace zelyrachess::database {

struct PgnImportOptions {
    std::size_t batchSize = 250;
    std::size_t maxErrorEntries = 1000;
    std::size_t maximumGameBytes = 8U * 1024U * 1024U;
    // Called at safe points between input lines. Return true to roll back the
    // active batch and stop; previously committed batches remain durable.
    std::function<bool(std::size_t gamesSeen)> shouldCancel;
    // Optional source for inferring missing/invalid ECO tags. A supplied valid
    // PGN ECO tag always takes precedence. The callback runs on the import
    // worker and must not access GUI objects.
    std::function<std::optional<std::string>(const chess::Position&,
                                             std::span<const chess::Move>)> classifyEco;
    // Sample at most this many source records, including rejected or duplicate games.
    // Zero reads to the end of the file.
    std::size_t maximumGames = 0;
    // Persist the source fingerprint and committed position in the target database.
    bool resume = false;
    std::function<void(std::uint64_t committedBytes, std::uint64_t sourceBytes)> progress;
};

struct PgnImportError {
    std::size_t gameNumber = 0;
    std::uint64_t byteOffset = 0;
    std::string message;
};

struct PgnImportReport {
    std::size_t gamesSeen = 0;
    std::size_t gamesImported = 0;
    std::size_t duplicates = 0;
    std::size_t gamesRejected = 0;
    std::size_t fingerprintCollisions = 0;
    std::size_t gamesClassifiedEco = 0;
    std::size_t omittedErrors = 0;
    std::size_t maximumBufferedGameBytes = 0;
    bool cancelled = false;
    std::size_t resumedGames = 0;
    std::uint64_t committedBytes = 0;
    std::vector<PgnImportError> errors;
    std::optional<DatabaseError> fatalError;
};

struct PgnImportSource {
    std::string path;
    std::string sha256;
    std::string importedAt;
    bool complete = false;
};

struct PgnImportSourcesReport {
    std::vector<PgnImportSource> sources;
    std::optional<DatabaseError> error;
};

} // namespace zelyrachess::database

