#pragma once
#include "core/chess/position.h"
#include <optional>
#include <string>
#include <string_view>
namespace zelyrachess::notation {
// Standard chess only. The position must be a valid standard position.
// Null moves and UCI_Chess960 castling encodings are not supported.
[[nodiscard]] std::optional<chess::Move> parseUci(const chess::Position& position, std::string_view text);
[[nodiscard]] std::optional<std::string> formatUci(const chess::Position& position, chess::Move move);
}
