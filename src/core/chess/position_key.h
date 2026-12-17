#pragma once

#include "core/chess/position.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace zelyrachess::chess {

struct PositionKey {
    std::uint64_t zobrist = 0;
    // Exact equality check after indexed hash lookup; FIDE repetition semantics.
    std::string canonical;
    bool operator==(const PositionKey&) const = default;
};

struct MaterialSignature {
    // Order: black p,n,b,r,q,k then white P,N,B,R,Q,K.
    std::array<std::uint8_t, 12> pieces{};
    [[nodiscard]] std::string toString() const;
    bool operator==(const MaterialSignature&) const = default;
};

[[nodiscard]] std::optional<PositionKey> makePositionKey(const Position& position);
[[nodiscard]] MaterialSignature materialSignature(const Position& position);

} // namespace zelyrachess::chess
