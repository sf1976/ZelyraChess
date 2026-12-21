#pragma once

#include "database/database.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::database {

struct GameSearchCriteria {
    // Names are exact by default (case-insensitive) or substring when playerSubstringMatch is true.
    std::optional<std::string> playerName;
    std::optional<std::string> whitePlayerName;
    std::optional<std::string> blackPlayerName;
    std::optional<std::string> opponentName;
    bool playerSubstringMatch = false;
    // Match if either rated player falls within the inclusive range.
    std::optional<int> minimumElo;
    std::optional<int> maximumElo;
    std::optional<int> minimumTournamentCategory;
    std::optional<int> maximumTournamentCategory;
    std::optional<std::string> eco;
    std::optional<std::string> ecoPrefix;
    std::optional<std::string> dateFrom;
    std::optional<std::string> dateTo;
    std::optional<std::string> result;
    std::optional<std::string> eventName;
    std::optional<std::string> site;
    std::optional<std::string> round;
    std::optional<int> minimumPlies;
    std::optional<int> maximumPlies;
    std::optional<bool> hasComments;
    std::optional<bool> hasVariations;
    // PGN tag names and values are matched exactly. A missing value checks presence only.
    std::optional<std::string> tagName;
    std::optional<std::string> tagValue;
};

enum class GameSearchJoin { And, Or, AndNot };
enum class GameSearchField {
    Player, MinimumElo, MaximumElo, Eco, DateFrom, DateTo, Result, Event, Site, Round,
    MinimumPlies, MaximumPlies, Comments, Variations, Tag
};
enum class GameSearchSort { Source, Date, White, Black, Result, Event, Site, Round, Eco, Length };

struct GameSearchRule {
    GameSearchJoin join = GameSearchJoin::And;
    GameSearchField field = GameSearchField::Player;
    std::string value;
};

struct GameSearchOptions : GameSearchCriteria {
    // The basic criteria form the first group. Additional rules apply in order, left to right.
    std::vector<GameSearchRule> rules;
    GameSearchSort sort = GameSearchSort::Date;
    bool descending = true;
    // Unknown values follow known values in both directions. IDs break ties within a source.
    // The total count always describes the filtered set before pagination.
    std::size_t limit = 100;
    std::size_t offset = 0;
    bool includeDeleted = false;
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
    std::optional<std::string> site;
    std::int64_t plyCount = 0;
};

struct GameSearchReport {
    std::vector<GameSummary> games;
    std::int64_t totalMatches = 0;
    std::optional<DatabaseError> error;
};

struct GameSearchHit {
    std::size_t sourceIndex = 0;
    GameSummary game;
};

struct GameSearchSourceError {
    std::size_t sourceIndex = 0;
    DatabaseError error;
};

struct MultiDatabaseGameSearchReport {
    std::vector<GameSearchHit> games;
    std::vector<GameSearchSourceError> sourceErrors;
    std::int64_t totalMatches = 0;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

// Sorted page across read-only sources. Equal values use source order, then descending game ID.
[[nodiscard]] MultiDatabaseGameSearchReport searchGameDatabases(
    const std::vector<std::filesystem::path>& paths, const GameSearchOptions& options,
    const std::atomic_bool& stop);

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

struct DatabaseComparisonMatch {
    std::int64_t leftId;
    std::int64_t rightId;
    bool identicalPgn;
};

struct DatabaseComparisonReport {
    std::vector<DatabaseComparisonMatch> matches;
    std::int64_t leftGames = 0;
    std::int64_t rightGames = 0;
    bool truncated = false;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

[[nodiscard]] DatabaseComparisonReport compareGameDatabases(const std::filesystem::path& left,
    const std::filesystem::path& right, const std::atomic_bool& stop);

} // namespace zelyrachess::database
