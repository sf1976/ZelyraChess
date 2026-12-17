#pragma once

#include "core/chess/position.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::notation {

struct PgnLine;

struct PgnPly {
    chess::Move move;
    std::vector<std::string> comments;
    std::vector<unsigned> nags;
    // Each line is an alternative to this move and starts before this move.
    std::vector<PgnLine> variations;
};

struct PgnLine {
    std::vector<std::string> leadingComments;
    std::vector<PgnPly> plies;
};

struct PgnTag {
    std::string name;
    std::string value;
    bool operator==(const PgnTag&) const = default;
};

struct PgnGame {
    std::vector<PgnTag> tags;
    chess::Position initialPosition;
    PgnLine mainline;
    std::string result = "*";
    bool hasExplicitResult = false;
};

struct PgnError {
    std::size_t byteOffset = 0;
    std::string message;
};

struct PgnParseResult {
    std::optional<PgnGame> game;
    std::optional<PgnError> error;
    [[nodiscard]] explicit operator bool() const { return game.has_value(); }
};

// Parses one bounded standard-chess PGN game. Invalid input never returns a
// partial game; all offsets are byte offsets into the original UTF-8 input.
[[nodiscard]] PgnParseResult parsePgn(std::string_view input);

// Serializes a PGN tree using canonical SAN and generated move numbers.
[[nodiscard]] std::optional<std::string> formatPgn(const PgnGame& game,
                                                   PgnError* error = nullptr);

} // namespace zelyrachess::notation
