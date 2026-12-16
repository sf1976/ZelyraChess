#pragma once
#include "core/game/game.h"
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace zelyrachess::game {
inline constexpr std::size_t kMaxSessionBytes = 256 * 1024;
inline constexpr std::size_t kMaxSessionMoves = 20000;

struct SessionSnapshot {
    chess::Position initial;
    std::vector<chess::Move> moves;
    std::size_t index;
    std::optional<ClaimSnapshot> claim;
    std::optional<Outcome> finalOutcome;
};
// A compact immutable copy can be passed to a worker without copying all board states.
[[nodiscard]] SessionSnapshot makeSessionSnapshot(const Game& game);
[[nodiscard]] std::optional<std::string> serializeSession(const SessionSnapshot& snapshot);

// V2 adds final external results; V1 sessions remain readable. Input is treated as untrusted.
[[nodiscard]] std::optional<std::string> serializeSession(const Game& game);
[[nodiscard]] std::optional<Game> deserializeSession(std::string_view data);
}
