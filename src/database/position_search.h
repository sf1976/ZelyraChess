#pragma once

#include "database/database.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::database {

struct PositionIndexOptions {
    std::size_t batchSize = 100;
    std::function<bool(std::size_t gamesScanned)> shouldCancel;
};

struct PositionIndexReport {
    std::size_t gamesScanned = 0;
    std::size_t gamesIndexed = 0;
    std::size_t gamesRejected = 0;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

struct PositionSearchOptions {
    std::string fen;
    bool chess960 = false;
    std::size_t limit = 100;
    std::size_t offset = 0;
};

struct MaterialSearchOptions {
    // Piece order follows chess::MaterialSignature: black p,n,b,r,q,k then white P,N,B,R,Q,K.
    std::array<std::optional<std::uint8_t>, 12> minimum{};
    std::array<std::optional<std::uint8_t>, 12> maximum{};
    std::optional<std::string> exactSignature;
    std::size_t limit = 100;
    std::size_t offset = 0;
};

struct PositionMatch {
    std::int64_t gameId = 0;
    std::optional<std::string> playedOn;
    std::optional<std::string> white;
    std::optional<std::string> black;
    std::optional<int> whiteElo;
    std::optional<int> blackElo;
    std::optional<std::string> eco;
    std::optional<std::string> event;
    std::optional<std::string> round;
    std::string result;
    std::size_t firstPly = 0;
};

struct PositionSearchReport {
    std::vector<PositionMatch> games;
    std::int64_t totalMatches = 0;
    std::optional<DatabaseError> error;
};

} // namespace zelyrachess::database
