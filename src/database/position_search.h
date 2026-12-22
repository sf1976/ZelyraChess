#pragma once

#include "core/chess/position.h"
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

enum class PgnPatternKind { Position, PlacementOnly, PawnStructure, Material, Moves, ColorIndependentMoves, EndgameType };

enum class EndgameType {
    PawnEndgame,
    RookEndgame,
    QueenEndgame,
    KnightEndgame,
    SameColoredBishops,
    OppositeColoredBishops,
    BishopVsKnight,
    MinorPieceEndgame,
    RookAndMinor,
    QueenVsRook,
};

[[nodiscard]] bool matchesEndgameType(const chess::Position& position, EndgameType type);

struct PgnPatternOptions {
    PgnPatternKind kind = PgnPatternKind::Position;
    EndgameType endgameType = EndgameType::PawnEndgame;
    std::string fen;
    bool chess960 = false;
    std::vector<std::string> moves;
    // Optional UCI move sequence that must immediately follow a matched position.
    std::vector<std::string> followingMoves;
    std::optional<char> sideToMove;
    bool includeVariations = false;
    std::size_t offset = 0;
    std::size_t limit = 100;
};

struct PgnPatternMatch {
    std::int64_t gameId = 0;
    std::size_t ply = 0;
    bool variation = false;
    chess::Position position;
    std::string white;
    std::string black;
};

struct PgnPatternReport {
    std::vector<PgnPatternMatch> matches;
    std::size_t totalMatches = 0;
    std::size_t unreadableGames = 0;
    bool cancelled = false;
    std::optional<DatabaseError> error;
};

[[nodiscard]] PgnPatternReport searchPgnPatterns(const Database& database, const PgnPatternOptions& options,
                                                 const std::atomic_bool& stop);

} // namespace zelyrachess::database
