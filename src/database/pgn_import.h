#pragma once

#include "database/database.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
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
    std::size_t omittedErrors = 0;
    std::size_t maximumBufferedGameBytes = 0;
    bool cancelled = false;
    std::vector<PgnImportError> errors;
    std::optional<DatabaseError> fatalError;
};

} // namespace zelyrachess::database

