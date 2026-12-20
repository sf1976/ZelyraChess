#include "core/game/game_preset.h"

#include "core/notation/san.h"
#include "core/notation/uci.h"

namespace zelyrachess::game {

std::expected<Game, GamePresetError> buildPresetGame(std::string_view fen, bool chess960,
                                                     std::string_view moves) {
    using Reason = GamePresetError::Reason;
    const auto position = chess::Position::fromValidatedFen(fen, chess960);
    if (!position) return std::unexpected(GamePresetError{Reason::Position});
    if (moves.size() > gamePresetMaxMoveText) return std::unexpected(GamePresetError{Reason::MovesLimit});

    Game game(*position);
    constexpr std::string_view space = " \t\r\n";
    for (auto begin = moves.find_first_not_of(space); begin != std::string_view::npos;) {
        const auto ply = game.currentIndex() + 1;
        if (ply > gamePresetMaxPlies) return std::unexpected(GamePresetError{Reason::MovesLimit});
        const auto end = moves.find_first_of(space, begin);
        const auto token = moves.substr(begin, end - begin);
        auto move = notation::parseUci(game.position(), token);
        if (!move) move = notation::parseSan(game.position(), token);
        if (!move || !game.play(*move)) return std::unexpected(GamePresetError{Reason::Move, ply});
        if (end == std::string_view::npos) break;
        begin = moves.find_first_not_of(space, end);
    }
    if (game.status().outcome != Outcome::Ongoing)
        return std::unexpected(GamePresetError{Reason::Finished, game.currentIndex()});
    return game;
}

} // namespace zelyrachess::game
