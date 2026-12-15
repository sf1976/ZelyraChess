#include "core/chess/position.h"
#include <cstdint>
#include <iostream>
#include <string_view>
using namespace zelyrachess::chess;
std::uint64_t perft(const Position& p, int depth) {
    if (!depth) return 1;
    std::uint64_t count = 0;
    for (const auto& m : p.legalMoves()) count += perft(*p.played(m), depth - 1);
    return count;
}
int main(int argc, char** argv) {
    const bool deep = argc == 2 && std::string_view(argv[1]) == "--deep";
    struct Case { const char* fen; int depth; std::uint64_t expected; };
    const Case cases[] = {
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 1, 20},
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 2, 400},
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 3, 8902},
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281},
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 5, 4865609},
        {"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2, 2039},
        {"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862},
        {"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 3, 2812},
    };
    for (auto& c : cases) {
        if (!deep && (c.depth > 3)) continue;
        auto p = Position::fromFen(c.fen);
        if (!p) return 1;
        auto actual = perft(*p,c.depth);
        std::cout << "depth " << c.depth << ": " << actual << " / " << c.expected << '\n';
        if (actual != c.expected) { std::cerr << c.fen << ": " << actual << " != " << c.expected << '\n'; return 1; }
    }
}
