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
    Game navigation(initial);
    if (navigation.lastMove() || !navigation.play({12,28}) || navigation.lastMove()!=Move{12,28}) return 23;
    if (!navigation.play({52,36}) || navigation.lastMove()!=Move{52,36} || !navigation.undo() || navigation.lastMove()!=Move{12,28}) return 24;
    if (!navigation.redo() || navigation.lastMove()!=Move{52,36} || !navigation.undo() || !navigation.play({51,35}) || navigation.lastMove()!=Move{51,35} || navigation.redo()) return 25;
    navigation.reset(); if (navigation.lastMove()) return 26;
    Game unsaved(initial);
    if (unsaved.hasUnsavedChanges() || unsaved.canUndo() || unsaved.canRedo() || !unsaved.play({12,28}) || !unsaved.hasUnsavedChanges() || !unsaved.canUndo() || unsaved.canRedo()) return 27;
    if (!unsaved.undo() || !unsaved.hasUnsavedChanges() || unsaved.canUndo() || !unsaved.canRedo()) return 28;
    unsaved.reset(); if (unsaved.hasUnsavedChanges()) return 29;
    Game claimOnly(pos("4k3/8/8/8/8/8/8/R3K3 w - - 100 1"));
    if (!claimOnly.claimDraw(DrawClaim::FiftyMove) || !claimOnly.canUndo() || claimOnly.canRedo() || !claimOnly.undo() || !claimOnly.canRedo() || !claimOnly.hasUnsavedChanges()) return 30;
    Game notation(initial);
    if (!notation.sanHistory().empty() || !notation.play({12,28}) || !notation.play({52,36}) || notation.sanHistory()!=std::vector<std::string>{"e4","e5"}) return 31;
    if (!notation.undo() || notation.sanHistory()!=std::vector<std::string>{"e4"} || !notation.redo() || notation.sanHistory()!=std::vector<std::string>{"e4","e5"}) return 32;
    if (!notation.undo() || !notation.play({51,35}) || notation.sanHistory()!=std::vector<std::string>{"e4","d5"} || notation.redo()) return 33;
    notation.reset(); if (!notation.sanHistory().empty()) return 34;
    Game variations(initial);
    if (!variations.play({12,28}) || !variations.play({52,36}) || !variations.undo() || !variations.play({51,35})) return 56;
    const auto e4 = variations.parentNodeId();
    if (!e4 || variations.currentIndex() != 2 || variations.sanHistory() != std::vector<std::string>{"e4", "d5"}) return 57;
    const auto alternatives = variations.childrenOf(*e4);
    if (alternatives.size() != 2 || variations.sanAt(alternatives[0]) != std::optional<std::string>{"e5"} ||
        variations.sanAt(alternatives[1]) != std::optional<std::string>{"d5"}) return 58;
    if (!variations.selectNode(alternatives[0]) || variations.sanHistory() != std::vector<std::string>{"e4", "e5"} ||
        variations.position().sideToMove() != 'w') return 59;
    if (!variations.promoteVariation(alternatives[1]) || !variations.undo() || !variations.redo() ||
        variations.currentNodeId() != alternatives[1]) return 60;
    if (!variations.undo() || !variations.play({51,35}) || variations.currentNodeId() != alternatives[1] ||
        variations.childrenOf(*e4).size() != 2) return 61;
    if (!variations.reorderVariations(*e4, {alternatives[0], alternatives[1]}) ||
        variations.reorderVariations(*e4, {alternatives[0], alternatives[0]}) ||
        variations.parentOf(999).has_value() || variations.selectNode(999)) return 62;
    variations.reset(); if (variations.childrenOf(0).size() != 0 || variations.currentNodeId() != 0) return 63;
    // Material-based insufficient material vs mateable minor-piece endgames.
    if (Game(pos("4k3/8/8/8/8/8/8/4KB2 w - - 0 1")).status().outcome != Outcome::InsufficientMaterial) return 35;
    if (Game(pos("4k3/8/8/8/8/8/8/4KN2 w - - 0 1")).status().outcome != Outcome::InsufficientMaterial) return 36;
    if (Game(pos("4kb2/8/8/8/8/8/8/4K1B1 w - - 0 1")).status().outcome != Outcome::InsufficientMaterial) return 37; // same-color bishops (f8 light, g1 light)
    if (Game(pos("4kb2/8/8/8/8/8/8/4KB2 w - - 0 1")).status().outcome != Outcome::Ongoing) return 38; // opposite-color bishops can helpmate
    if (Game(pos("4kn2/8/8/8/8/8/8/4KN2 w - - 0 1")).status().outcome != Outcome::Ongoing) return 39; // K+N vs K+N can helpmate
    if (Game(pos("4kn2/8/8/8/8/8/8/4KB2 w - - 0 1")).status().outcome != Outcome::Ongoing) return 40; // K+B vs K+N can helpmate
    if (Game(pos("4k3/8/8/8/8/8/8/3NKN2 w - - 0 1")).status().outcome != Outcome::Ongoing) return 41; // K+N+N vs K can helpmate
    // Dead positions: locked kings-and-pawns barrier where neither king can capture any pawn.
    if (Game(pos("4k3/8/p1p1p1p1/P1P1P1P1/1p1p1p1p/1P1P1P1P/8/4K3 w - - 0 1")).status().outcome != Outcome::DeadPosition) return 42;
    // Locked pawns where a king CAN capture an undefended pawn -> NOT dead!
    if (Game(pos("4k3/8/p7/P7/8/8/8/4K3 w - - 0 1")).status().outcome != Outcome::Ongoing) return 43;
    // Pawn blocked only by a king -> NOT dead!
    if (Game(pos("8/8/4k3/4P3/8/8/8/4K3 w - - 0 1")).status().outcome != Outcome::Ongoing) return 44;
    // Locked pawns WITH a bishop -> NOT dead (bishop + enemy self-blocking pawns can helpmate!).
    if (Game(pos("4k3/8/p1p1p1p1/P1P1P1P1/1p1p1p1p/1P1P1P1P/8/3BK3 w - - 0 1")).status().outcome != Outcome::Ongoing) return 45;
    // Locked pawns with legal en passant capture -> NOT dead!
    if (Game(pos("4k3/8/p1p1p1p1/P1P1PpP1/1p1p1p1p/1P1P1P1P/8/4K3 w - f6 0 1")).status().outcome != Outcome::Ongoing) return 46;
    // Bounded complete-graph dead positions: forced capture into K vs K or K+B vs K.
    if (Game(pos("7k/6Q1/4K3/8/8/8/8/8 b - - 0 1")).status().outcome != Outcome::DeadPosition) return 47;
    if (Game(pos("7k/8/8/8/8/5B2/6q1/7K w - - 0 1")).status().outcome != Outcome::DeadPosition) return 48;
    // Not dead: after 1...Kh8 2.Kf5 Kg7 White can promote and checkmate.
    if (Game(pos("6k1/7P/6K1/8/8/8/8/8 b - - 0 1")).status().outcome != Outcome::Ongoing) return 51;
    // Intended move delivering checkmate cannot be used for a 50-move draw claim.
    Game mateClaim(pos("7k/8/5KQ1/8/8/8/8/8 w - - 99 1"));
    if (mateClaim.canClaim(DrawClaim::FiftyMove, Move{46,54}) || mateClaim.claimDraw(DrawClaim::FiftyMove, Move{46,54})) return 49;
    if (!mateClaim.canClaim(DrawClaim::FiftyMove, Move{46,47})) return 50;
    Game agreed(pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    if (!agreed.finish(Outcome::DrawAgreed) || agreed.status().outcome != Outcome::DrawAgreed ||
        agreed.play({12,28}) || agreed.canUndo() || agreed.undo() || agreed.redo() || !agreed.hasUnsavedChanges()) return 52;
    if (agreed.finish(Outcome::WhiteResigned) || agreed.finish(Outcome::Checkmate)) return 53;
    agreed.reset();
    if (agreed.status().outcome != Outcome::Ongoing || agreed.hasUnsavedChanges()) return 54;
    if (!agreed.finish(Outcome::BlackResigned) || agreed.status().outcome != Outcome::BlackResigned) return 55;
    std::cout << "game status passed\n";
}
