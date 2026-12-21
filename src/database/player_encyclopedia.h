#pragma once

#include "database/database.h"
#include "database/game_search.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::database {

struct PlayerDirectoryEntry {
    std::int64_t playerId = 0;
    std::string name;
    std::optional<std::string> fideId;
    std::int64_t games = 0;
    std::int64_t wins = 0;
    std::int64_t draws = 0;
    std::int64_t losses = 0;
    std::optional<int> peakElo;
};

struct PlayerDirectoryReport {
    std::vector<PlayerDirectoryEntry> players;
    std::int64_t totalPlayers = 0;
    std::optional<DatabaseError> error;
};

struct PlayerEloPoint {
    std::string date;
    int elo = 0;
};

struct PlayerOpeningStat {
    std::string eco;
    std::int64_t games = 0;
    std::int64_t wins = 0;
    std::int64_t draws = 0;
    std::int64_t losses = 0;
};

struct PlayerOpponentStat {
    std::string opponent;
    std::int64_t games = 0;
    std::int64_t wins = 0;
    std::int64_t draws = 0;
    std::int64_t losses = 0;
};

struct PlayerEventStat {
    std::string event;
    std::string site;
    std::string year;
    std::int64_t games = 0;
    double score = 0.0;
};

struct PlayerProfile {
    std::int64_t canonicalPlayerId = 0;
    std::string name;
    std::optional<std::string> fideId;
    std::vector<std::string> aliases;
    std::int64_t totalGames = 0;
    std::int64_t wins = 0;
    std::int64_t draws = 0;
    std::int64_t losses = 0;
    std::int64_t whiteGames = 0;
    std::int64_t whiteWins = 0;
    std::int64_t whiteDraws = 0;
    std::int64_t whiteLosses = 0;
    std::int64_t blackGames = 0;
    std::int64_t blackWins = 0;
    std::int64_t blackDraws = 0;
    std::int64_t blackLosses = 0;
    std::optional<int> peakElo;
    std::optional<int> latestElo;
    std::vector<PlayerEloPoint> eloHistory;
    std::vector<PlayerOpeningStat> topOpenings;
    std::vector<PlayerOpponentStat> topOpponents;
    std::vector<PlayerEventStat> tournaments;
};

struct PlayerProfileReport {
    PlayerProfile profile;
    bool found = false;
    std::optional<DatabaseError> error;
};

struct YearBucketStat {
    std::string year;
    std::int64_t games = 0;
    std::int64_t whiteWins = 0;
    std::int64_t draws = 0;
    std::int64_t blackWins = 0;
};

struct EloBucketStat {
    std::string label;
    std::int64_t games = 0;
    std::int64_t whiteWins = 0;
    std::int64_t draws = 0;
    std::int64_t blackWins = 0;
};

struct EcoBucketStat {
    std::string eco;
    std::int64_t games = 0;
    std::int64_t whiteWins = 0;
    std::int64_t draws = 0;
    std::int64_t blackWins = 0;
};

struct FilteredStatisticsReport {
    std::int64_t totalGames = 0;
    std::int64_t whiteWins = 0;
    std::int64_t draws = 0;
    std::int64_t blackWins = 0;
    std::vector<YearBucketStat> byYear;
    std::vector<EloBucketStat> byEloGroup;
    std::vector<EcoBucketStat> topEcos;
    std::optional<DatabaseError> error;
};

[[nodiscard]] PlayerDirectoryReport listPlayerDirectory(
    const Database& database, std::string_view nameFilter = {},
    std::size_t limit = 100, std::size_t offset = 0);

[[nodiscard]] PlayerProfileReport buildPlayerProfile(
    const Database& database, std::string_view playerName);

[[nodiscard]] std::optional<DatabaseError> addPlayerAlias(
    Database& database, std::string_view aliasName, std::int64_t canonicalPlayerId);

[[nodiscard]] std::optional<DatabaseError> removePlayerAlias(
    Database& database, std::string_view aliasName);

[[nodiscard]] std::optional<DatabaseError> setPlayerFideId(
    Database& database, std::int64_t playerId, std::optional<std::string_view> fideId);

[[nodiscard]] FilteredStatisticsReport computeFilteredStatistics(
    const Database& database, const GameSearchOptions& filter = {});

} // namespace zelyrachess::database
