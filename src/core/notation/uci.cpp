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
    const int from = (text[1]-'1')*8 + text[0]-'a';
    const int to = (text[3]-'1')*8 + text[2]-'a';
    for (auto move : position.legalMoves()) {
        if (move.from != from || move.promotion != promotion) continue;
        int encodedTo = move.to;
        if (move.castle && position.isChess960()) {
            const auto rook = position.castlingRookFrom(move);
            if (!rook) continue;
            encodedTo = *rook;
        }
        if (encodedTo == to) return move;
    }
    return std::nullopt;
}
std::optional<std::string> formatUci(const chess::Position& position, chess::Move move) {
    if (!legal(position, move)) return std::nullopt;
    int encodedTo = move.to;
    if (move.castle && position.isChess960()) {
        const auto rook = position.castlingRookFrom(move);
        if (!rook) return std::nullopt;
        encodedTo = *rook;
    }
    std::string text;
    text += static_cast<char>('a' + move.from % 8);
    text += static_cast<char>('1' + move.from / 8);
    text += static_cast<char>('a' + encodedTo % 8);
    text += static_cast<char>('1' + encodedTo / 8);
    if (move.promotion) text += move.promotion;
    return text;
}
}
