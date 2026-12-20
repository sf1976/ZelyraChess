#include "core/game/game_preset.h"

#include <iostream>

int main() {
    using namespace zelyrachess::game;
    using Reason = GamePresetError::Reason;
    auto game = buildPresetGame(noWhiteQueensideRookFen, false, "e4 e7e5 Nf3");
    if (!game || game->currentIndex() != 3 || game->position().sideToMove() != 'b' ||
        game->initialPosition().at(0, 0) != '\0' || game->sanAt(game->currentNodeId()) != "Nf3") return 1;
    if (!game->undo() || game->position().sideToMove() != 'w' || !game->redo()) return 2;
    const auto invalid = buildPresetGame(noWhiteQueenFen, false, "e4 e5 Qh5");
    if (invalid || invalid.error().reason != Reason::Move || invalid.error().ply != 3) return 3;
    const auto mate = buildPresetGame(standardStartFen, false, "f3 e5 g4 Qh4#");
    if (mate || mate.error().reason != Reason::Finished) return 4;
    const auto position = buildPresetGame("invalid", false, "");
    if (position || position.error().reason != Reason::Position) return 5;
    const auto tooLong = buildPresetGame(standardStartFen, false, std::string(gamePresetMaxMoveText + 1, ' '));
    if (tooLong || tooLong.error().reason != Reason::MovesLimit) return 6;
    const auto chess960 = zelyrachess::chess::Position::chess960Start(0);
    if (!chess960) return 7;
    const auto variant = buildPresetGame(chess960->toFen(), true, "e4");
    if (!variant || !variant->initialPosition().isChess960() || variant->position().sideToMove() != 'b') return 8;
    std::cout << "Game preset checks passed\n";
}
