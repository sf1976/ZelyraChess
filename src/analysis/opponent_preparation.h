#pragma once

#include "opening/repertoire.h"

#include <filesystem>
#include <functional>
#include <optional>
#include <string>

namespace zelyrachess::analysis {

struct OpponentPreparationTaskReport {
    opening::OpponentPreparationReport preparation;
    std::size_t gamesVisited = 0;
    std::size_t invalidPgn = 0;
    bool cancelled = false;
    std::optional<std::string> error;
};

// Streams games for the named player from a local ZelyraChess SQLite database.
// The function is synchronous by design; callers should schedule it on a worker.
[[nodiscard]] OpponentPreparationTaskReport analyzeOpponentDatabase(
    const std::filesystem::path& databasePath,
    const opening::Repertoire& repertoire,
    std::string opponent,
    const std::function<bool()>& shouldCancel = {});

} // namespace zelyrachess::analysis
