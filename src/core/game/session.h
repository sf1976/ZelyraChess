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
    struct TreeNode { std::size_t parent; std::size_t order; std::string uci; std::optional<Outcome> finalOutcome; };
    bool hasGameTree = false;
    std::vector<TreeNode> treeNodes;
    std::size_t selectedNodeId = 0;
    std::optional<Outcome> rootOutcome;
    std::string whitePlayerName = "?";
    std::string blackPlayerName = "?";
};
// A compact immutable copy can be passed to a worker without copying all board states.
[[nodiscard]] SessionSnapshot makeSessionSnapshot(const Game& game);
[[nodiscard]] std::optional<std::string> serializeSession(const SessionSnapshot& snapshot);

// V3 persists the complete variation tree; V1/V2 linear sessions remain readable.
[[nodiscard]] std::optional<std::string> serializeSession(const Game& game);
[[nodiscard]] std::optional<Game> deserializeSession(std::string_view data);
}
