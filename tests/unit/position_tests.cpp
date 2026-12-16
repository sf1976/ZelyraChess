#include "core/chess/position.h"
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
using zelyrachess::chess::Position;
int main() {
    constexpr std::string_view initial = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    const auto p = Position::fromValidatedFen(initial);
    if (!p || p->toFen() != initial || p->at(4, 0) != 'K' || p->at(4, 7) != 'k') return 1;
    for (auto bad : {"", "8/8/8/8/8/8/8/9 w - - 0 1", "8/8/8/8/8/8/8/44 w - - 0 1", "8/8/8/8/8/8/8/8 x - - 0 1", "8/8/8/8/8/8/8/8 w KK - 0 1", "8/8/8/8/8/8/8/8 w - e4 0 1", "8/8/8/8/8/8/8/8 w - - 0 0", "8/8/8/8/8/8/8/8 w - - 0 1 extra", "8/8/8/8/8/8/8/8 w - - -1 1"}) {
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
    auto large=Position::fromValidatedFen("4k3/8/8/8/8/8/8/R3K3 b - - 4294967295 4294967295");
    if (!large) return 5;
    auto next=large->played({60,59});
    if (!next || next->toFen()!="3k4/8/8/8/8/8/8/R3K3 w - - 4294967296 4294967296") return 6;
    if (!Position::fromFen(next->toFen()) || next->halfmoveClock()!=std::numeric_limits<unsigned>::max()) return 7;
    auto zeros=Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 000 0001");
    if (!zeros || zeros->toFen()!="4k3/8/8/8/8/8/8/4K3 w - - 0 1") return 8;
    const std::string prefix="4k3/8/8/8/8/8/8/R3K3 b - - 0 ";
    const auto boundary=Position::fromValidatedFen(prefix+std::string(zelyrachess::chess::kMaxFenBytes-1-prefix.size(),'9'));
    if (!boundary) return 9;
    auto extended=boundary->played({60,59});
    if (!extended || extended->toFen().size()>zelyrachess::chess::kMaxFenBytes || !Position::fromFen(extended->toFen())) return 10;
    if (Position::fromFen(std::string(zelyrachess::chess::kMaxFenBytes+1, 'x'))) return 11;
}
