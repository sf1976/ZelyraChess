#include "core/notation/uci.h"
#include <algorithm>
namespace zelyrachess::notation {
namespace {
bool legal(const chess::Position& position, chess::Move move) {
    auto moves = position.legalMoves();
    return std::find(moves.begin(), moves.end(), move) != moves.end();
}
}
std::optional<chess::Move> parseUci(const chess::Position& position, std::string_view text) {
    if (text.size() != 4 && text.size() != 5) return std::nullopt;
    if (text[0] < 'a' || text[0] > 'h' || text[2] < 'a' || text[2] > 'h' ||
        text[1] < '1' || text[1] > '8' || text[3] < '1' || text[3] > '8') return std::nullopt;
    char promotion = text.size() == 5 ? text[4] : '\0';
    if (text.size() == 5 && std::string_view("qrbn").find(promotion) == std::string_view::npos) return std::nullopt;
    chess::Move move{(text[1]-'1')*8 + text[0]-'a', (text[3]-'1')*8 + text[2]-'a', promotion};
    if (!legal(position, move)) return std::nullopt;
    return move;
}
std::optional<std::string> formatUci(const chess::Position& position, chess::Move move) {
    if (!legal(position, move)) return std::nullopt;
    std::string text;
    text += static_cast<char>('a' + move.from % 8);
    text += static_cast<char>('1' + move.from / 8);
    text += static_cast<char>('a' + move.to % 8);
    text += static_cast<char>('1' + move.to / 8);
    if (move.promotion) text += move.promotion;
    return text;
}
}
