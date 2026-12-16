#include "core/notation/pgn.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    constexpr std::size_t maxInput = 8U * 1024U * 1024U;
    if (size > maxInput) return 0;
    const std::string_view input(reinterpret_cast<const char*>(data), size);
    auto parsed = zelyrachess::notation::parsePgn(input);
    if (!parsed) return 0;
    auto formatted = zelyrachess::notation::formatPgn(*parsed.game);
    if (formatted && formatted->size() <= maxInput)
        (void)zelyrachess::notation::parsePgn(*formatted);
    return 0;
}
