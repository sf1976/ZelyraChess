#include "core/chess/position.h"
#include <algorithm>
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

    const auto chess960 = Position::chess960Start(518);
    if (!chess960 || !chess960->isChess960() ||
        chess960->toFen() != "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w HAha - 0 1") return 12;
    if (Position::chess960Start(960)) return 13;
    const auto open960 = Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w HAha - 0 1");
    if (!open960 || !open960->isChess960()) return 14;
    const auto castleMoves = open960->legalMoves();
    const auto kingSide = std::find_if(castleMoves.begin(), castleMoves.end(), [](auto move) {
        return move.from == 4 && move.to == 6 && move.castle;
    });
    if (kingSide == castleMoves.end()) return 14;
    const auto afterCastle = open960->played(*kingSide);
    if (!afterCastle || afterCastle->at(6,0) != 'K' || afterCastle->at(5,0) != 'R' ||
        afterCastle->toFen() != "r3k2r/8/8/8/8/8/8/R4RK1 b ha - 1 1") {
        if (afterCastle) std::cerr << afterCastle->toFen() << '\n';
        return 15;
    }
    const auto overlap = Position::fromValidatedFen("4k3/8/8/8/8/8/8/5KR1 w G - 0 1", true);
    if (!overlap) return 16;
    const auto overlapMoves = overlap->legalMoves();
    const auto overlapCastle = std::find_if(overlapMoves.begin(), overlapMoves.end(), [](auto move) {
        return move.from == 5 && move.to == 6 && move.castle;
    });
    if (overlapCastle == overlapMoves.end()) return 17;
    const auto overlapResult = overlap->played(*overlapCastle);
    if (!overlapResult || overlapResult->at(6,0) != 'K' || overlapResult->at(5,0) != 'R') return 18;
    const auto rookCrossing = Position::fromValidatedFen("4k3/8/8/8/8/8/8/5K1R w H - 0 1");
    if (!rookCrossing) return 19;
    const auto crossingMoves = rookCrossing->legalMoves();
    const auto crossingCastle = std::find_if(crossingMoves.begin(), crossingMoves.end(), [](auto move) {
        return move.from == 5 && move.to == 6 && move.castle;
    });
    const auto crossingResult = crossingCastle == crossingMoves.end() ? std::nullopt : rookCrossing->played(*crossingCastle);
    if (!crossingResult || crossingResult->at(6,0) != 'K' || crossingResult->at(5,0) != 'R') return 20;
    const auto attackedTransit = Position::fromValidatedFen("4k3/8/1b6/8/8/8/8/5KR1 w G - 0 1");
    if (!attackedTransit || attackedTransit->inCheck('w')) return 21;
    const auto attackedMoves = attackedTransit->legalMoves();
    if (std::any_of(attackedMoves.begin(), attackedMoves.end(), [](auto move) { return move.castle; })) return 22;
}
