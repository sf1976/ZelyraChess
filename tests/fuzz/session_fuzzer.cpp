#include "core/game/session.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

using namespace zelyrachess::game;
using namespace zelyrachess::notation;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string_view input(reinterpret_cast<const char*>(data), size);
    const auto restored = deserializeSession(input);
    if (!restored) return 0;
    const auto canonical = serializeSession(*restored);
    if (!canonical) std::abort();
    const auto roundtrip = deserializeSession(*canonical);
    if (!roundtrip) std::abort();
    if (roundtrip->position().toFen() != restored->position().toFen()) std::abort();
    if (roundtrip->sanHistory() != restored->sanHistory()) std::abort();
    if (roundtrip->status().outcome != restored->status().outcome) std::abort();
    if (roundtrip->canUndo() != restored->canUndo() || roundtrip->canRedo() != restored->canRedo()) std::abort();
    // Exercise notation parsers on the recovered position as well.
    for (const auto& move : restored->position().legalMoves()) {
        const auto uci = formatUci(restored->position(), move);
        const auto san = formatSan(restored->position(), move);
        if (!uci || !san) std::abort();
        if (parseUci(restored->position(), *uci) != move) std::abort();
        if (parseSan(restored->position(), *san) != move) std::abort();
        break;
    }
    return 0;
}
