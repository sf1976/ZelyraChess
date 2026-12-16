#include "core/chess/position.h"
#include <charconv>
#include <sstream>
#include <limits>
#include <string>

namespace zelyrachess::chess {
namespace {
bool number(const std::string& value, std::string& result) {
    if (value.empty()) return false;
    for (char digit : value) if (digit < '0' || digit > '9') return false;
    const auto first=value.find_first_not_of('0');
    result=first==std::string::npos ? "0" : value.substr(first);
    return true;
}
std::string increment(std::string value) {
    for (auto it=value.rbegin();it!=value.rend();++it) {
        if (*it!='9') { ++*it; return value; }
        *it='0';
    }
    value.insert(value.begin(),'1');
    return value;
}
}
std::optional<Position> Position::fromFen(std::string_view fen) {
    if (fen.size() > kMaxFenBytes) return std::nullopt;
    std::istringstream input{std::string(fen)};
    std::string board, side, castle, ep, half, full, extra;
    if (!(input >> board >> side >> castle >> ep >> half >> full) || (input >> extra)) return std::nullopt;
    Position p;
    int rank = 7, file = 0;
    bool previousDigit = false;
    for (char c : board) {
        if (c >= '1' && c <= '8' && previousDigit) return std::nullopt;
        previousDigit = c >= '1' && c <= '8';
        if (c == '/') { if (file != 8 || rank == 0) return std::nullopt; --rank; file = 0; }
        else if (c >= '1' && c <= '8') { file += c - '0'; if (file > 8) return std::nullopt; }
        else if (std::string_view("PNBRQKpnbrqk").find(c) != std::string_view::npos) {
            if (file >= 8) return std::nullopt;
            p.squares_[static_cast<std::size_t>(rank * 8 + file++)] = c;
        } else return std::nullopt;
    }
    if (rank != 0 || file != 8 || (side != "w" && side != "b")) return std::nullopt;
    if (castle != "-") {
        std::string seen;
        for (char c : castle) {
            if (std::string_view("KQkq").find(c) == std::string_view::npos || seen.find(c) != std::string::npos) return std::nullopt;
            seen += c;
        }
    }
    if (ep != "-" && (ep.size() != 2 || ep[0] < 'a' || ep[0] > 'h' || (ep[1] != '3' && ep[1] != '6'))) return std::nullopt;
    if (!number(half, p.halfmove_) || !number(full, p.fullmove_) || p.fullmove_ == "0") return std::nullopt;
    p.side_ = side[0]; p.castling_.clear();
    for (char c : std::string_view("KQkq")) if (castle.find(c) != std::string::npos) p.castling_ += c;
    if (p.castling_.empty()) p.castling_ = "-";
    p.enPassant_ = ep;
    return p;
}
std::optional<Position> Position::fromValidatedFen(std::string_view fen) {
    auto position = fromFen(fen);
    if (!position || !position->structurallyValid()) return std::nullopt;
    return position;
}
std::string Position::toFen() const {
    std::string out;
    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;
        for (int file = 0; file < 8; ++file) {
            const char c = at(file, rank);
            if (!c) ++empty;
            else { if (empty) { out += static_cast<char>('0' + empty); empty = 0; } out += c; }
        }
        if (empty) out += static_cast<char>('0' + empty);
        if (rank) out += '/';
    }
    return out + ' ' + side_ + ' ' + castling_ + ' ' + enPassant_ + ' ' + halfmove_ + ' ' + fullmove_;
}
unsigned Position::halfmoveClock() const {
    unsigned value=0;
    const auto [end,ec]=std::from_chars(halfmove_.data(),halfmove_.data()+halfmove_.size(),value);
    if (ec==std::errc::result_out_of_range) return std::numeric_limits<unsigned>::max();
    return ec==std::errc{} && end==halfmove_.data()+halfmove_.size() ? value : 0;
}
char Position::at(int file, int rank) const {
    if (file < 0 || file >= 8 || rank < 0 || rank >= 8) return '\0';
    return squares_[static_cast<std::size_t>(rank * 8 + file)];
}
}

#include <cctype>
#include <cmath>
#include <tuple>
#include <algorithm>
namespace zelyrachess::chess {
namespace {
bool white(char c) { return c >= 'A' && c <= 'Z'; }
bool belongs(char c, char side) { return c && white(c) == (side == 'w'); }
char kind(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
bool inside(int f, int r) { return f >= 0 && f < 8 && r >= 0 && r < 8; }
char other(char side) { return side == 'w' ? 'b' : 'w'; }
}
bool Position::attacked(int square, char bySide) const {
    const int tf = square % 8, tr = square / 8;
    for (int from = 0; from < 64; ++from) {
        char p = squares_[from];
        if (!belongs(p, bySide)) continue;
        int f = from % 8, r = from / 8, df = tf - f, dr = tr - r;
        switch (kind(p)) {
        case 'p': if (std::abs(df) == 1 && dr == (bySide == 'w' ? 1 : -1)) return true; break;
        case 'n': if ((std::abs(df) == 1 && std::abs(dr) == 2) || (std::abs(df) == 2 && std::abs(dr) == 1)) return true; break;
        case 'k': if (std::max(std::abs(df), std::abs(dr)) == 1) return true; break;
        case 'b': case 'r': case 'q': {
            bool diag = std::abs(df) == std::abs(dr) && df != 0;
            bool straight = (df == 0) != (dr == 0);
            if (!(kind(p) == 'b' ? diag : kind(p) == 'r' ? straight : diag || straight)) break;
            int sf = (df > 0) - (df < 0), sr = (dr > 0) - (dr < 0);
            int x = f + sf, y = r + sr;
            while (x != tf || y != tr) { if (at(x, y)) break; x += sf; y += sr; }
            if (x == tf && y == tr) return true;
            break;
        }
        }
    }
    return false;
}
bool Position::inCheck(char side) const {
    const char king = side == 'w' ? 'K' : 'k';
    const auto it = std::find(squares_.begin(), squares_.end(), king);
    return it == squares_.end() || attacked(static_cast<int>(it - squares_.begin()), other(side));
}
Position Position::applyUnchecked(Move m) const {
    Position p = *this;
    char piece = p.squares_[m.from], captured = p.squares_[m.to];
    int ff = m.from % 8, fr = m.from / 8, tf = m.to % 8, tr = m.to / 8;
    if (kind(piece) == 'p' && ff != tf && !captured) p.squares_[fr * 8 + tf] = 0;
    p.squares_[m.from] = 0; p.squares_[m.to] = piece;
    if (m.promotion) p.squares_[m.to] = side_ == 'w' ? static_cast<char>(std::toupper(static_cast<unsigned char>(m.promotion))) : m.promotion;
    if (kind(piece) == 'k' && std::abs(tf - ff) == 2) {
        int rookFrom = fr * 8 + (tf > ff ? 7 : 0), rookTo = fr * 8 + (tf > ff ? 5 : 3);
        p.squares_[rookTo] = p.squares_[rookFrom]; p.squares_[rookFrom] = 0;
    }
    auto remove = [&](char c) { p.castling_.erase(std::remove(p.castling_.begin(), p.castling_.end(), c), p.castling_.end()); };
    if (piece == 'K') { remove('K'); remove('Q'); }
    if (piece == 'k') { remove('k'); remove('q'); }
    if (m.from == 0 || m.to == 0) remove('Q');
    if (m.from == 7 || m.to == 7) remove('K');
    if (m.from == 56 || m.to == 56) remove('q');
    if (m.from == 63 || m.to == 63) remove('k');
    if (p.castling_.empty()) p.castling_ = "-";
    p.enPassant_ = "-";
    if (kind(piece) == 'p' && std::abs(tr - fr) == 2) { p.enPassant_ = std::string(1, static_cast<char>('a' + ff)) + static_cast<char>('1' + (fr + tr) / 2); }
    p.halfmove_ = kind(piece) == 'p' || captured ? "0" : increment(halfmove_);
    if (side_ == 'b') p.fullmove_ = increment(fullmove_);
    p.side_ = other(side_);
    return p;
}
std::vector<Move> Position::legalMoves() const {
    std::vector<Move> result;
    auto emit = [&](int from, int to, char promotion = 0) {
        Move m{from, to, promotion};
        if (!applyUnchecked(m).inCheck(side_)) result.push_back(m);
    };
    auto add = [&](int from, int to) {
        if (kind(squares_[from]) == 'p' && (to / 8 == 0 || to / 8 == 7)) for (char c : std::string_view("qrbn")) emit(from, to, c);
        else emit(from, to);
    };
    constexpr int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    constexpr int knights[8][2] = {{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
    for (int from = 0; from < 64; ++from) {
        char piece = squares_[from]; if (!belongs(piece, side_)) continue;
        int f = from % 8, r = from / 8; char k = kind(piece);
        auto target = [&](int x, int y) { return inside(x,y) && !belongs(at(x,y), side_) && kind(at(x,y)) != 'k'; };
        if (k == 'p') {
            int dr = side_ == 'w' ? 1 : -1, start = side_ == 'w' ? 1 : 6;
            if (inside(f,r+dr) && !at(f,r+dr)) {
                add(from,(r+dr)*8+f);
                if (r == start && !at(f,r+2*dr)) add(from,(r+2*dr)*8+f);
            }
            for (int dx : {-1,1}) if (inside(f+dx,r+dr)) {
                char victim = at(f+dx,r+dr);
                bool ep = enPassant_.size() == 2 && enPassant_[0] == 'a'+f+dx && enPassant_[1] == '1'+r+dr && !victim && at(f+dx,r) == (side_ == 'w' ? 'p' : 'P');
                if ((victim && target(f+dx,r+dr)) || ep) add(from,(r+dr)*8+f+dx);
            }
        } else if (k == 'n') {
            for (auto& d : knights) if (target(f+d[0],r+d[1])) add(from,(r+d[1])*8+f+d[0]);
        } else if (k == 'k' || k == 'b' || k == 'r' || k == 'q') {
            for (int i=0;i<8;++i) {
                if ((k == 'b' && i < 4) || (k == 'r' && i >= 4)) continue;
                int x=f+dirs[i][0], y=r+dirs[i][1];
                while (target(x,y)) { add(from,y*8+x); if (at(x,y) || k == 'k') break; x+=dirs[i][0]; y+=dirs[i][1]; }
            }
            if (k == 'k' && f == 4 && r == (side_ == 'w' ? 0 : 7) && !inCheck(side_)) {
                for (int step : {-1,1}) {
                    char right = side_ == 'w' ? (step == 1 ? 'K' : 'Q') : (step == 1 ? 'k' : 'q');
                    if (castling_.find(right) == std::string::npos || at(step == 1 ? 7 : 0,r) != (side_ == 'w' ? 'R' : 'r')) continue;
                    if (at(4+step,r) || at(4+2*step,r) || (step == -1 && at(1,r))) continue;
                    if (!attacked(r*8+4+step,other(side_)) && !attacked(r*8+4+2*step,other(side_))) add(from,r*8+4+2*step);
                }
            }
        }
    }
    return result;
}
std::optional<Position> Position::played(Move move) const {
    auto moves = legalMoves();
    if (std::find(moves.begin(), moves.end(), move) == moves.end()) return std::nullopt;
    return applyUnchecked(move);
}
}

namespace zelyrachess::chess {
bool Position::structurallyValid() const {
    if (std::count(squares_.begin(), squares_.end(), 'K') != 1 || std::count(squares_.begin(), squares_.end(), 'k') != 1) return false;
    int whitePawns = 0, blackPawns = 0, whitePieces = 0, blackPieces = 0;
    for (int i=0; i<64; ++i) {
        char p=squares_[i];
        if (p && white(p)) ++whitePieces; else if (p) ++blackPieces;
        if (p=='P') ++whitePawns;
        if (p=='p') ++blackPawns;
        if (kind(p)=='p' && (i/8==0 || i/8==7)) return false;
    }
    if (whitePawns>8 || blackPawns>8 || whitePieces>16 || blackPieces>16) return false;
    for (auto [right, king, rook, rank, rookFile] : {std::tuple{'K','K','R',0,7}, std::tuple{'Q','K','R',0,0}, std::tuple{'k','k','r',7,7}, std::tuple{'q','k','r',7,0}})
        if (castling_.find(right)!=std::string::npos && (at(4,rank)!=king || at(rookFile,rank)!=rook)) return false;
    if (enPassant_!="-") {
        int f=enPassant_[0]-'a', r=enPassant_[1]-'1';
        if ((side_=='w' && r!=5) || (side_=='b' && r!=2) || at(f,r) || at(f,r+(side_=='w' ? -1 : 1))!=(side_=='w' ? 'p' : 'P') || at(f,r+(side_=='w' ? 1 : -1)) || halfmove_!="0") return false;
    }
    // The side which just moved may not have left its king in check.
    return !inCheck(other(side_));
}
std::string Position::repetitionKey() const {
    auto fen=toFen();
    auto last=fen.rfind(' '); fen.erase(last); last=fen.rfind(' '); fen.erase(last);
    // An en-passant target matters only when a legal capture exists.
    if (enPassant_!="-") {
        bool possible=false;
        for (auto m : legalMoves()) if (kind(squares_[m.from])=='p' && m.from%8!=m.to%8 && !squares_[m.to] && m.to%8==enPassant_[0]-'a' && m.to/8==enPassant_[1]-'1') { possible=true; break; }
        if (!possible) { auto pos=fen.rfind(' '); fen.replace(pos+1,std::string::npos,"-"); }
    }
    return fen;
}
}
