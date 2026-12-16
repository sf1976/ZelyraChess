#include "core/chess/position.h"
#include <array>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
using zelyrachess::chess::Position;

int main() {
    constexpr std::array<std::string_view, 7> seeds = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",
        "8/8/8/8/8/8/8/8 w - - 0 1", "", "invalid", "8/8/8/8/8/8/8/8 w - - 4294967295 4294967295"
    };
    constexpr std::uint32_t seed = 0xFE4F00Du;
    std::mt19937 rng(seed);
    constexpr unsigned iterations = 30000;
    for (unsigned i = 0; i < iterations; ++i) {
        std::string input(seeds[rng() % seeds.size()]);
        const unsigned mutations = 1 + rng() % 12;
        for (unsigned j = 0; j < mutations; ++j) {
            switch (rng() % 3) {
            case 0: if (!input.empty()) input.erase(rng() % input.size(), 1); break;
            case 1: if (input.size() < 300) input.insert(input.begin() + static_cast<std::ptrdiff_t>(rng() % (input.size() + 1)), static_cast<char>(rng() & 255)); break;
            case 2: if (!input.empty()) input[rng() % input.size()] = static_cast<char>(rng() & 255); break;
            }
        }
        const auto position = Position::fromFen(input);
        if (!position) continue;
        const auto canonical = position->toFen();
        const auto roundtrip = Position::fromFen(canonical);
        if (!roundtrip || roundtrip->toFen() != canonical) {
            std::cerr << "FEN roundtrip failed, iteration " << i << '\n'; return 1;
        }
        (void)position->structurallyValid();
        (void)position->legalMoves();
    }
    if (Position::fromFen(std::string(zelyrachess::chess::kMaxFenBytes + 1, 'x'))) return 2;
    std::cout << "FEN mutations: " << iterations << ", seed 0xFE4F00D\n";
}
