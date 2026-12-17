#pragma once

#include "core/notation/pgn.h"
#include "core/chess/position_key.h"

#include <cstddef>
#include <functional>
#include <string>

namespace zelyrachess::database::detail {

using PositionVisitor = std::function<bool(const chess::PositionKey&, const chess::MaterialSignature&, std::size_t)>;

[[nodiscard]] bool visitGamePositions(const notation::PgnGame& game, const PositionVisitor& visitor,
                                      std::string& error);
[[nodiscard]] std::string positionHashHex(std::uint64_t hash);

} // namespace zelyrachess::database::detail
