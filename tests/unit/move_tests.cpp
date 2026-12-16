#include "core/chess/position.h"
#include <algorithm>
#include <iostream>
using namespace zelyrachess::chess;
bool has(const Position& p, Move m) { auto moves=p.legalMoves(); return std::find(moves.begin(),moves.end(),m)!=moves.end(); }
int main() {
    auto initial=*Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    auto e4=initial.played({12,28});
    if (!e4 || e4->toFen()!="rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1" || initial.played({12,36})) return 1;
    auto castle=*Position::fromFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    auto shortCastle=castle.played({4,6});
    if (!shortCastle || shortCastle->at(5,0)!='R' || shortCastle->at(6,0)!='K' || !has(castle,{4,2})) return 2;
    auto attacked=*Position::fromFen("r3kr1r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    if (has(attacked,{4,6})) return 3;
    auto ep=*Position::fromFen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    auto capture=ep.played({36,43});
    if (!capture || capture->at(3,4) || capture->at(3,5)!='P' || capture->toFen()!="4k3/8/3P4/8/8/8/8/4K3 b - - 0 1") return 4;
    auto pinned=*Position::fromFen("k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    if (has(pinned,{36,43})) return 5;
    auto promotion=*Position::fromFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
    for (char p : {'q','r','b','n'}) if (!has(promotion,{48,56,p})) return 6;
    if (has(promotion,{48,56,0})) return 7;
    if (initial.played({-1, 0}) || initial.played({0, 64}) || initial.played({12, 28, 'q'}) || initial.played({52,36})) return 8;
    if (promotion.played({48,56,'k'}) || promotion.played({48,56,'Q'})) return 9;
    auto noRook=*Position::fromFen("4k3/8/8/8/8/8/8/4K3 w KQ - 0 1");
    if (has(noRook,{4,6}) || has(noRook,{4,2})) return 10;
    auto inCheck=*Position::fromFen("k3r3/8/8/8/8/8/8/4K2R w K - 0 1");
    if (!inCheck.inCheck('w') || has(inCheck,{4,6}) || inCheck.played({7,15})) return 11;
    auto lostRights=castle.played({7,15});
    if (!lostRights || lostRights->toFen().find(" b Qkq ")==std::string::npos) return 12;
    // Horizontal rank-pin en passant (removing both pawns exposes king to rook).
    auto epHorizontalPin=*Position::fromValidatedFen("8/8/8/K2pP2r/8/8/8/7k w - d6 0 1");
    if (has(epHorizontalPin,{36,43})) return 13;
    auto epHorizontalPinBlack=*Position::fromValidatedFen("7K/8/8/8/R2pP2k/8/8/8 b - e3 0 1");
    if (has(epHorizontalPinBlack,{27,20})) return 14;
    // Capturing an unmoved corner rook revokes the opponent's castling right.
    auto rookCapture=*Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    auto capH8=rookCapture.played({7,63});
    if (!capH8 || capH8->toFen().find(" b Qq ")==std::string::npos) return 15;
    auto capA8=rookCapture.played({0,56});
    if (!capA8 || capA8->toFen().find(" b Kk ")==std::string::npos) return 16;
    // Black castling, obstructed b8, and black promotion captures.
    auto blackCastle=*Position::fromValidatedFen("rn2k2r/8/8/8/8/8/8/4K3 b kq - 0 1");
    if (!has(blackCastle,{60,62}) || has(blackCastle,{60,58})) return 17;
    auto blackPromo=*Position::fromValidatedFen("4k3/8/8/8/8/8/1p6/R3K3 b - - 0 1");
    for (char p : {'q','r','b','n'}) if (!has(blackPromo,{9,0,p}) || !has(blackPromo,{9,1,p})) return 18;
    // Double check: only king moves are legal.
    auto doubleCheck=*Position::fromValidatedFen("4k3/8/8/1B6/8/8/4R3/4K3 b - - 0 1");
    if (!doubleCheck.inCheck('b')) return 19;
    auto dcMoves=doubleCheck.legalMoves();
    if (dcMoves.empty() || std::any_of(dcMoves.begin(),dcMoves.end(),[](Move m){return m.from!=60;})) return 20;
    // Pinned rook can move along the pin ray, but not off it.
    auto pinRay=*Position::fromValidatedFen("4k3/4r3/8/8/8/8/4R3/4K3 w - - 0 1");
    if (!has(pinRay,{12,20}) || !has(pinRay,{12,52}) || has(pinRay,{12,13})) return 21;
    std::cout << "special moves passed\n";
}
