#pragma once

#include "core/game/game.h"

#include <expected>
#include <string_view>

namespace zelyrachess::game {

inline constexpr std::string_view standardStartFen =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
inline constexpr std::string_view noWhiteQueenFen =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR w KQkq - 0 1";
inline constexpr std::string_view noWhiteQueensideRookFen =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/1NBQKBNR w Kkq - 0 1";
inline constexpr std::string_view rookAndPawnsFen = "8/5k2/8/3p4/3P4/4K3/8/7R w - - 0 1";
inline constexpr std::size_t gamePresetMaxPlies = 32;
inline constexpr std::size_t gamePresetMaxMoveText = 512;

struct GamePresetError {
    enum class Reason { Position, MovesLimit, Move, Finished } reason;
    std::size_t ply = 0;
};

[[nodiscard]] std::expected<Game, GamePresetError> buildPresetGame(
    std::string_view fen, bool chess960, std::string_view moves);

} // namespace zelyrachess::game
