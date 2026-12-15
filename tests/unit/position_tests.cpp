#include "core/chess/position.h"
#include <iostream>
#include <string>
#include <string_view>
using zelyrachess::chess::Position;
int main() {
    constexpr std::string_view initial = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    const auto p = Position::fromValidatedFen(initial);
    if (!p || p->toFen() != initial || p->at(4, 0) != 'K' || p->at(4, 7) != 'k') return 1;
    for (auto bad : {"", "8/8/8/8/8/8/8/9 w - - 0 1", "8/8/8/8/8/8/8/44 w - - 0 1", "8/8/8/8/8/8/8/8 x - - 0 1", "8/8/8/8/8/8/8/8 w KK - 0 1", "8/8/8/8/8/8/8/8 w - e4 0 1", "8/8/8/8/8/8/8/8 w - - 0 0", "8/8/8/8/8/8/8/8 w - - 0 1 extra", "8/8/8/8/8/8/8/8 w - - 4294967296 1", "8/8/8/8/8/8/8/8 w - - -1 1"}) {
        if (Position::fromFen(bad)) { std::cerr << "Accepted invalid syntax: " << bad << '\n'; return 1; }
    }
    for (auto bad : {"8/8/8/8/8/8/8/8 w - - 0 1", "4k3/8/8/8/8/8/8/4K3 w K - 0 1", "4k3/8/8/8/8/8/8/4K3 w - e6 0 1", "4k3/8/8/8/8/8/8/P3K3 w - - 0 1", "8/8/8/8/8/4k3/4K3/8 w - - 0 1"}) {
        if (Position::fromValidatedFen(bad)) { std::cerr << "Accepted structural contradiction: " << bad << '\n'; return 2; }
    }
    constexpr auto validEp = "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1";
    auto ep = Position::fromValidatedFen(validEp);
    if (!ep || ep->toFen() != validEp) return 3;
    auto noncanonical = Position::fromFen("r3k2r/8/8/8/8/8/8/R3K2R w qKQk - 0 1");
    if (!noncanonical || noncanonical->toFen() != "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1") return 4;
    if (Position::fromFen(std::string(257, 'x'))) return 5;
}
