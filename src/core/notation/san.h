#pragma once
#include "core/chess/position.h"
#include <optional>
#include <string>
#include <string_view>
namespace zelyrachess::notation {
// Strict canonical SAN for valid standard-chess positions; PGN annotations and
// noncanonical spellings are deliberately not accepted.
[[nodiscard]] std::optional<std::string> formatSan(const chess::Position& position, chess::Move move);
[[nodiscard]] std::optional<chess::Move> parseSan(const chess::Position& position, std::string_view text, bool allowFullOrigin = false);
}
