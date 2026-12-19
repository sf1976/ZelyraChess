#pragma once

#include "core/game/game.h"
#include "core/notation/pgn.h"

#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::notation {

// Exports the complete game tree through the canonical PGN serializer. The
// current Game model has no editable PGN tags or annotations; only metadata
// available in Game is emitted.
[[nodiscard]] std::optional<std::string> formatGamePgn(const game::Game& game,
                                                       PgnError* error = nullptr,
                                                       std::optional<game::Outcome> resultOverride = std::nullopt,
                                                       std::optional<std::size_t> resultNodeId = std::nullopt,
                                                       const std::vector<PgnTag>& additionalTags = {});

} // namespace zelyrachess::notation
