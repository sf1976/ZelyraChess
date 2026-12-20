#include "core/notation/san.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <vector>
namespace zelyrachess::notation {
namespace {
char pieceType(char piece) { return static_cast<char>(std::toupper(static_cast<unsigned char>(piece))); }
std::string render(const chess::Position& position, chess::Move move, const std::vector<chess::Move>& moves, bool fullOrigin = false) {
    int fromFile=move.from%8, fromRank=move.from/8, toFile=move.to%8, toRank=move.to/8;
    char piece=pieceType(position.at(fromFile,fromRank));
    std::string result;
    if (piece=='K' && (move.castle || std::abs(toFile-fromFile)==2)) {
        const auto rook = position.castlingRookFrom(move);
        const bool kingSide = rook ? *rook % 8 > fromFile : toFile > fromFile;
        result = kingSide ? "O-O" : "O-O-O";
    }
    else {
        bool capture=position.at(toFile,toRank) || (piece=='P' && fromFile!=toFile);
        if (piece!='P') {
            result+=piece;
            bool ambiguous=false, sameFile=false, sameRank=false;
            for (auto other : moves) {
                if (other.from==move.from || other.to!=move.to || pieceType(position.at(other.from%8,other.from/8))!=piece) continue;
                ambiguous=true;
                sameFile |= other.from%8==fromFile;
                sameRank |= other.from/8==fromRank;
            }
            if (fullOrigin) {
                result += static_cast<char>('a' + fromFile);
                result += static_cast<char>('1' + fromRank);
            } else if (ambiguous) {
                if (!sameFile) result+=static_cast<char>('a'+fromFile);
                else if (!sameRank) result+=static_cast<char>('1'+fromRank);
                else { result+=static_cast<char>('a'+fromFile); result+=static_cast<char>('1'+fromRank); }
            }
        } else if (capture) result+=static_cast<char>('a'+fromFile);
        if (capture) result+='x';
        result+=static_cast<char>('a'+toFile);
        result+=static_cast<char>('1'+toRank);
        if (move.promotion) { result+='='; result+=pieceType(move.promotion); }
    }
    const auto next=position.played(move);
    if (next && next->inCheck(next->sideToMove())) result+=next->legalMoves().empty() ? '#' : '+';
    return result;
}
}
std::optional<std::string> formatSan(const chess::Position& position, chess::Move move) {
    const auto moves=position.legalMoves();
    if (std::find(moves.begin(),moves.end(),move)==moves.end()) return std::nullopt;
    return render(position,move,moves);
}
std::optional<chess::Move> parseSan(const chess::Position& position, std::string_view text, bool allowFullOrigin) {
    if (text.size() < 2 || text.size() > 16) return std::nullopt;
    const char first = text[0];
    const bool castle = (first == 'O');
    const bool queenSideCastle = text.starts_with("O-O-O");
    const bool pawn = (first >= 'a' && first <= 'h');
    const bool piece = (first == 'K' || first == 'Q' || first == 'R' || first == 'B' || first == 'N');
    if (!castle && !pawn && !piece) return std::nullopt;
    for (char c : text) {
        if (std::string_view("abcdefgh12345678KQRBNOx=+#-").find(c) == std::string_view::npos) return std::nullopt;
    }
    const auto moves = position.legalMoves();
    for (auto move : moves) {
        const char p = pieceType(position.at(move.from % 8, move.from / 8));
        if (castle) {
            if (p != 'K' || (!move.castle && std::abs(move.to % 8 - move.from % 8) != 2)) continue;
            const auto rook = position.castlingRookFrom(move);
            const bool kingSide = rook ? *rook % 8 > move.from % 8 : move.to % 8 > move.from % 8;
            if (kingSide == queenSideCastle) continue;
        } else if (pawn) {
            if (p != 'P' || move.from % 8 != first - 'a') continue;
        } else {
            if (p != first) continue;
        }
        if (render(position, move, moves) == text) return move;
        if (allowFullOrigin && piece && text.size() >= 5 &&
            text[1] == 'a' + move.from % 8 && text[2] == '1' + move.from / 8 &&
            render(position, move, moves, true) == text) return move;
    }
    return std::nullopt;
}
}
