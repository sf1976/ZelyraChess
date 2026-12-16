#include "core/chess/position.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>
using zelyrachess::chess::Position;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string_view input(reinterpret_cast<const char*>(data),size);
    const auto position=Position::fromFen(input);
    if (!position) return 0;
    const auto canonical=position->toFen();
    const auto parsed=Position::fromFen(canonical);
    if (!parsed || parsed->toFen()!=canonical) std::abort();
    if (position->structurallyValid()!=parsed->structurallyValid()) std::abort();
    if (position->structurallyValid()) {
        const auto validated=Position::fromValidatedFen(canonical);
        if (!validated) std::abort();
        const auto moves=validated->legalMoves();
        if (!moves.empty()) {
            auto next=validated->played(moves.front());
            if (!next) std::abort();
            const auto nextText=next->toFen();
            // Only re-import generated FEN values within the parser's resource bound.
            if (nextText.size()<=zelyrachess::chess::kMaxFenBytes) {
                auto nextFen=Position::fromFen(nextText);
                if (!nextFen || nextFen->toFen()!=nextText) std::abort();
            }
        }
    }
    return 0;
}
