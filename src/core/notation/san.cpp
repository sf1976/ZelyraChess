#include "core/notation/san.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <vector>
namespace zelyrachess::notation {
namespace {
char pieceType(char piece) { return static_cast<char>(std::toupper(static_cast<unsigned char>(piece))); }
std::string render(const chess::Position& position, chess::Move move, const std::vector<chess::Move>& moves) {
    int fromFile=move.from%8, fromRank=move.from/8, toFile=move.to%8, toRank=move.to/8;
    char piece=pieceType(position.at(fromFile,fromRank));
    std::string result;
    if (piece=='K' && std::abs(toFile-fromFile)==2) result=toFile>fromFile ? "O-O" : "O-O-O";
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
            if (ambiguous) {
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
std::optional<chess::Move> parseSan(const chess::Position& position, std::string_view text) {
    if (text.empty() || text.size()>16) return std::nullopt;
    const auto moves=position.legalMoves();
    for (auto move : moves) if (render(position,move,moves)==text) return move;
    return std::nullopt;
}
}
