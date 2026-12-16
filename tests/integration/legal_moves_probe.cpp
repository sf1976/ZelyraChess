#include "core/chess/position.h"
#include "core/notation/uci.h"
#include "core/notation/san.h"
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
using namespace zelyrachess::chess;
int main(int argc, char** argv) {
    const bool sanMode=argc==2 && std::string_view(argv[1])=="--san";
    std::string fen;
    while (std::getline(std::cin, fen)) {
        auto position = Position::fromFen(fen);
        if (!position || !position->structurallyValid()) { std::cout << "INVALID" << std::endl; continue; }
        std::vector<std::string> moves;
        for (auto move : position->legalMoves()) {
            auto uci = zelyrachess::notation::formatUci(*position, move);
            if (!uci) return 1;
            if (sanMode) {
                auto san=zelyrachess::notation::formatSan(*position,move);
                if (!san) return 1;
                if (moves.size()<4 && zelyrachess::notation::parseSan(*position,*san)!=move) return 1;
                moves.push_back(*uci+"="+*san);
            } else moves.push_back(*uci);
        }
        std::sort(moves.begin(), moves.end());
        for (std::size_t i = 0; i < moves.size(); ++i) { if (i) std::cout << ' '; std::cout << moves[i]; }
        std::cout << std::endl;
    }
}
