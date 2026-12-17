#pragma once

#include "database/game_search.h"
#include "engine/uci/analysis_queue.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace zelyrachess::engine {

struct DatabaseAnalysisPlanOptions {
    std::size_t maximumPositions = 100'000;
    std::size_t maximumTotalMoves = 2'000'000;
    std::function<bool()> shouldCancel;
};

struct DatabaseAnalysisPlan {
    std::vector<AnalysisQueueJob> jobs;
    std::size_t gamesVisited = 0;
    std::size_t gamesRejected = 0;
    bool cancelled = false;
    std::string error;
};

// Parses one database PGN at a time and creates mainline-position jobs under
// explicit memory/work limits. No Database connection is shared across threads.
[[nodiscard]] DatabaseAnalysisPlan buildDatabaseAnalysisPlan(
    const std::string& databasePath,
    const zelyrachess::database::GameSearchOptions& filter,
    const DatabaseAnalysisPlanOptions& options = {});

} // namespace zelyrachess::engine
