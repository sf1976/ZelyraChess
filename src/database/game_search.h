#pragma once

#include "database/database.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::database {

struct GameSearchOptions {
    // Names are exact but compared case-insensitively; player matches either side.
    std::optional<std::string> playerName;
    // Match if either rated player falls within the inclusive range.
    std::optional<int> minimumElo;
    std::optional<int> maximumElo;
    std::optional<std::string> eco;
    std::optional<std::string> dateFrom;
    std::optional<std::string> dateTo;
    std::optional<std::string> result;
    std::optional<std::string> eventName;
    // Results are ordered by played-on date descending (unknown dates last), then ID descending.
    // The total count always describes the filtered set before pagination.
    std::size_t limit = 100;
    std::size_t offset = 0;
};

struct GameSummary {
    std::int64_t id = 0;
    std::optional<std::string> playedOn;
    std::optional<std::string> white;
    std::optional<std::string> black;
    std::optional<int> whiteElo;
    std::optional<int> blackElo;
    std::optional<std::string> eco;
    std::optional<std::string> event;
    std::optional<std::string> round;
    std::string result;
};

struct GameSearchReport {
    std::vector<GameSummary> games;
    std::int64_t totalMatches = 0;
    std::optional<DatabaseError> error;
};

struct GamePgnReport {
    std::string pgn;
    std::optional<DatabaseError> error;
};

struct SavedGameFilter {
    std::int64_t id = 0;
    std::string name;
    GameSearchOptions options;
};

struct SavedGameFilterReport {
    std::vector<SavedGameFilter> filters;
    std::optional<DatabaseError> error;
};

struct PgnExportOptions {
    std::uint64_t maximumOutputBytes = 1024ULL * 1024ULL * 1024ULL;
    std::function<bool(std::size_t gamesWritten)> shouldCancel;
};

struct PgnExportReport {
    std::size_t gamesWritten = 0;
    std::uint64_t bytesWritten = 0;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

struct PgnVisitReport {
    std::size_t gamesVisited = 0;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

} // namespace zelyrachess::database
