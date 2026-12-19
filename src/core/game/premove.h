#pragma once

#include "core/chess/position.h"

#include <optional>

namespace zelyrachess::game {

// A user's intended from/to squares. It is deliberately not validated against
// the current position; it is resolved only after the engine has moved.
struct PremoveIntent {
    int from = -1;
    int to = -1;
    char promotion = 0;
    bool operator==(const PremoveIntent&) const = default;
};

[[nodiscard]] inline std::optional<chess::Move> resolvePremoveIntent(
    const chess::Position& position, const PremoveIntent& intent) {
    if (intent.from < 0 || intent.from >= 64 || intent.to < 0 || intent.to >= 64 || intent.from == intent.to)
        return std::nullopt;
    for (const auto& move : position.legalMoves()) {
        if (move.from == intent.from && move.to == intent.to && move.promotion == intent.promotion)
            return move;
    }
    return std::nullopt;
}

} // namespace zelyrachess::game
