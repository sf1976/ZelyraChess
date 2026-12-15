#include "core/game/game.h"
#include <iostream>
using namespace zelyrachess::chess;
using namespace zelyrachess::game;
Position pos(const char* fen) { return *Position::fromFen(fen); }
int main() {
    auto initial=pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    if (!initial.structurallyValid() || pos("8/8/8/8/8/8/8/8 w - - 0 1").structurallyValid()) return 1;
    if (pos("4k3/8/8/8/8/8/8/4K3 w K - 0 1").structurallyValid()) return 2;
    if (pos("4k3/8/8/8/8/8/8/4K3 w - e6 0 1").structurallyValid()) return 3;
    if (Game(pos("7k/6Q1/6K1/8/8/8/8/8 b - - 150 1")).status().outcome != Outcome::Checkmate) return 4;
    if (Game(pos("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1")).status().outcome != Outcome::Stalemate) return 5;
    if (Game(pos("4k3/8/8/8/8/8/8/4K3 w - - 0 1")).status().outcome != Outcome::InsufficientMaterial) return 6;
    if (!Game(pos("4k3/8/8/8/8/8/8/R3K3 w - - 100 1")).status().claimFiftyMove) return 7;
    if (Game(pos("4k3/8/8/8/8/8/8/R3K3 w - - 150 1")).status().outcome != Outcome::SeventyFiveMove) return 8;
    Game g(initial);
    for (int i=0;i<4;++i) {
        for (auto m : {Move{6,21},Move{62,45},Move{21,6},Move{45,62}}) if (!g.play(m)) return 9;
        if (i==1 && !g.status().claimThreefold) return 10;
    }
    if (g.status().outcome != Outcome::FivefoldRepetition || !g.undo() || g.status().outcome!=Outcome::Ongoing || !g.redo()) return 11;
    auto a=pos("4k3/8/8/3p4/8/8/8/4K3 w - d6 0 1");
    auto b=pos("4k3/8/8/3p4/8/8/8/4K3 w - - 0 1");
    if (a.repetitionKey()!=b.repetitionKey()) return 12;
    Game fifty(pos("4k3/8/8/8/8/8/8/R3K3 w - - 99 1"));
    auto before=fifty.position().toFen();
    if (fifty.claimDraw(DrawClaim::FiftyMove) || fifty.claimDraw(DrawClaim::FiftyMove,Move{0,63}) || fifty.position().toFen()!=before) return 13;
    if (!fifty.canClaim(DrawClaim::FiftyMove,Move{0,8}) || !fifty.claimDraw(DrawClaim::FiftyMove,Move{0,8}) || fifty.position().toFen()!=before) return 14;
    if (fifty.status().outcome!=Outcome::ClaimedFiftyMove || fifty.play({0,8}) || !fifty.undo() || fifty.status().outcome!=Outcome::Ongoing || !fifty.redo() || fifty.status().outcome!=Outcome::ClaimedFiftyMove) return 15;
    if (!fifty.undo() || !fifty.play({0,8}) || fifty.redo()) return 16;
    Game current(pos("4k3/8/8/8/8/8/8/R3K3 w - - 100 1"));
    if (!current.claimDraw(DrawClaim::FiftyMove) || current.status().outcome!=Outcome::ClaimedFiftyMove) return 17;
    Game rep(initial);
    for (auto m : {Move{6,21},Move{62,45},Move{21,6},Move{45,62},Move{6,21},Move{62,45},Move{21,6}}) if (!rep.play(m)) return 18;
    auto beforeRep=rep.position().toFen();
    if (rep.canClaim(DrawClaim::Threefold) || !rep.claimDraw(DrawClaim::Threefold,Move{45,62}) || rep.position().toFen()!=beforeRep || rep.status().outcome!=Outcome::ClaimedThreefold) return 19;
    if (!rep.undo() || !rep.play({45,62}) || !rep.claimDraw(DrawClaim::Threefold) || rep.status().outcome!=Outcome::ClaimedThreefold) return 20;
    Game pawn(pos("4k3/8/8/8/8/8/P7/4K2R w - - 99 1"));
    if (pawn.canClaim(DrawClaim::FiftyMove,Move{8,16}) || pawn.claimDraw(DrawClaim::FiftyMove,Move{8,16})) return 21;
    if (!pawn.canClaim(DrawClaim::FiftyMove,Move{7,15})) return 22;
    std::cout << "game status passed\n";
}
