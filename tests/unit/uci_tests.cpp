#include "core/notation/uci.h"
#include <iostream>
using namespace zelyrachess::chess;
using namespace zelyrachess::notation;
int main() {
    auto start = *Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    if (parseUci(start,"e2e4") != Move{12,28} || formatUci(start,{12,28}) != "e2e4") return 1;
    for (auto bad : {"", "e2e", "e2e4x", "i2e4", "e0e4", "E2e4", "e2e5", "e2e4q", "e7e5", "0000", "e2e4 ", "e2e4\n"})
        if (parseUci(start,bad)) { std::cerr << "Accepted " << bad << '\n'; return 2; }
    if (parseUci(start, std::string("e2e4\0", 5))) return 9;
    if (formatUci(start,{-1,64}) || formatUci(start,{12,28,'q'})) return 3;
    auto castle = *Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    if (parseUci(castle,"e1g1") != Move{4,6} || formatUci(castle,{4,2}) != "e1c1") return 4;
    auto ep = *Position::fromValidatedFen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    if (parseUci(ep,"e5d6") != Move{36,43}) return 5;
    auto promotion = *Position::fromValidatedFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
    for (char c : {'q','r','b','n'}) {
        std::string uci="a7a8"; uci+=c;
        if (parseUci(promotion,uci) != Move{48,56,c} || formatUci(promotion,{48,56,c}) != uci) return 6;
    }
    if (parseUci(promotion,"a7a8") || parseUci(promotion,"a7a8Q") || parseUci(promotion,"a7a8k")) return 7;
    for (const auto* p : {&start,&castle,&ep,&promotion}) {
        for (auto move : p->legalMoves()) {
            auto text=formatUci(*p,move);
            if (!text || parseUci(*p,*text) != move) return 8;
        }
    }
    const auto chess960 = Position::chess960Start(518);
    const auto open960 = Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w HAha - 0 1");
    if (!chess960 || !open960 || parseUci(*open960,"e1h1") != Move{4,6,0,true} ||
        formatUci(*open960,{4,6,0,true}) != "e1h1" || parseUci(*open960,"e1g1")) return 10;
}
