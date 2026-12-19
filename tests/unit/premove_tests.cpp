#include "core/game/premove.h"

#include <cstdlib>
#include <iostream>

using zelyrachess::chess::Position;
using zelyrachess::game::PremoveIntent;
using zelyrachess::game::resolvePremoveIntent;

namespace {
Position position(const char* fen) {
    const auto value = Position::fromValidatedFen(fen);
    if (!value) std::abort();
    return *value;
}
}

int main() {
    const auto afterE5 = position("rnbqkbnr/pppp1ppp/8/4p3/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 2");
    const auto e2e4 = resolvePremoveIntent(afterE5, {12, 28, 0});
    if (!e2e4 || *e2e4 != zelyrachess::chess::Move{12, 28}) return 1;

    const auto blocked = position("4k3/8/8/4p3/4P3/8/8/4K3 w - - 0 1");
    if (resolvePremoveIntent(blocked, {28, 36, 0})) return 2;
    if (resolvePremoveIntent(afterE5, {12, 36, 0})) return 3;
    if (resolvePremoveIntent(afterE5, {-1, 28, 0}) || resolvePremoveIntent(afterE5, {12, 64, 0})) return 4;

    // The engine's double pawn push creates the en-passant capture square.
    const auto enPassant = position("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    const auto ep = resolvePremoveIntent(enPassant, {36, 43, 0});
    if (!ep || ep->from != 36 || ep->to != 43) return 5;
    const auto noEnPassant = position("4k3/8/8/3pP3/8/8/8/4K3 w - - 0 1");
    if (resolvePremoveIntent(noEnPassant, {36, 43, 0})) return 6;

    // Castling is resolved through the legal move list after the engine reply.
    const auto castlePosition = position("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    const auto castle = resolvePremoveIntent(castlePosition, {4, 6, 0});
    if (!castle || castle->from != 4 || castle->to != 6) return 7;

    // Promotions require an explicit piece choice and accept all legal choices.
    const auto promotionPosition = position("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
    if (resolvePremoveIntent(promotionPosition, {48, 56, 0})) return 8;
    for (const char piece : {'q', 'r', 'b', 'n'}) {
        const auto promotion = resolvePremoveIntent(promotionPosition, {48, 56, piece});
        if (!promotion || promotion->promotion != piece) return 9;
    }

    // A changed target occupancy is checked against the new position. Captures
    // are allowed only when the replacement position makes them legal.
    const auto occupied = position("4k3/8/8/8/8/8/3p4/3RK3 w - - 0 1");
    const auto capture = resolvePremoveIntent(occupied, {3, 11, 0});
    if (!capture) return 10;

    std::cout << "premove intents resolve only to legal moves in the resulting position\n";
    return 0;
}
