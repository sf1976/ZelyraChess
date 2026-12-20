#include "core/chess/position.h"
#include <charconv>
#include <sstream>
#include <limits>
#include <string>
#include <algorithm>
#include <array>
#include <cctype>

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
std::optional<Position> Position::fromFen(std::string_view fen, bool chess960) {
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
    bool fileCastling = false;
    bool standardCastling = false;
    if (castle != "-") {
        std::string seen;
        for (char c : castle) {
            const bool standard = std::string_view("KQkq").find(c) != std::string_view::npos;
            const bool file = (c >= 'A' && c <= 'H') || (c >= 'a' && c <= 'h');
            if ((!standard && !file) || seen.find(c) != std::string::npos) return std::nullopt;
            if (file) fileCastling = true;
            if (standard) standardCastling = true;
            seen += c;
        }
    }
    if (fileCastling && standardCastling) return std::nullopt;
    if (ep != "-" && (ep.size() != 2 || ep[0] < 'a' || ep[0] > 'h' || (ep[1] != '3' && ep[1] != '6'))) return std::nullopt;
    if (!number(half, p.halfmove_) || !number(full, p.fullmove_) || p.fullmove_ == "0") return std::nullopt;
    p.side_ = side[0]; p.chess960_ = chess960 || fileCastling; p.castling_.clear();
    if (fileCastling) {
        for (char c = 'H'; c >= 'A'; --c) if (castle.find(c) != std::string::npos) p.castling_ += c;
        for (char c = 'h'; c >= 'a'; --c) if (castle.find(c) != std::string::npos) p.castling_ += c;
    } else if (p.chess960_ && standardCastling) {
        // X-FEN KQkq rights identify the outer rook on each side of the king.
        // Convert them to the internal file-letter form used by move generation.
        for (char right : std::string_view("KQkq")) {
            if (castle.find(right) == std::string::npos) continue;
            const bool whiteSide = right == 'K' || right == 'Q';
            const bool kingSide = right == 'K' || right == 'k';
            const int rankIndex = whiteSide ? 0 : 7;
            const char king = whiteSide ? 'K' : 'k';
            const char rook = whiteSide ? 'R' : 'r';
            int kingFile = -1;
            for (int fileIndex = 0; fileIndex < 8; ++fileIndex)
                if (p.squares_[static_cast<std::size_t>(rankIndex * 8 + fileIndex)] == king) {
                    kingFile = fileIndex;
                    break;
                }
            int rookFile = -1;
            if (kingFile >= 0) {
                for (int fileIndex = 0; fileIndex < 8; ++fileIndex) {
                    if ((fileIndex > kingFile) != kingSide ||
                        p.squares_[static_cast<std::size_t>(rankIndex * 8 + fileIndex)] != rook) continue;
                    if (rookFile < 0 || (kingSide ? fileIndex > rookFile : fileIndex < rookFile)) rookFile = fileIndex;
                }
            }
            if (rookFile < 0) p.castling_ += right;
            else p.castling_ += static_cast<char>((whiteSide ? 'A' : 'a') + rookFile);
        }
        std::string ordered;
        for (char file = 'H'; file >= 'A'; --file) if (p.castling_.find(file) != std::string::npos) ordered += file;
        for (char file = 'h'; file >= 'a'; --file) if (p.castling_.find(file) != std::string::npos) ordered += file;
        for (char right : std::string_view("KQkq")) if (p.castling_.find(right) != std::string::npos) ordered += right;
        p.castling_ = std::move(ordered);
    } else {
        for (char c : std::string_view("KQkq")) if (castle.find(c) != std::string::npos) p.castling_ += c;
    }
    if (p.castling_.empty()) p.castling_ = "-";
    p.enPassant_ = ep;
    return p;
}
std::optional<Position> Position::fromValidatedFen(std::string_view fen, bool chess960) {
    auto position = fromFen(fen, chess960);
    if (!position || !position->structurallyValid()) return std::nullopt;
    return position;
}
std::optional<int> Position::castlingRookFrom(const Move& move) const {
    if (move.from < 0 || move.from >= 64 || move.to < 0 || move.to >= 64) return std::nullopt;
    const char king = side_ == 'w' ? 'K' : 'k';
    if (squares_[static_cast<std::size_t>(move.from)] != king) return std::nullopt;
    const bool castle = move.castle || (!chess960_ && std::abs(move.to % 8 - move.from % 8) == 2);
    if (!castle) return std::nullopt;
    const int rank = side_ == 'w' ? 0 : 7;
    const bool kingSide = move.to % 8 == 6;
    if (move.to / 8 != rank || (!kingSide && move.to % 8 != 2)) return std::nullopt;
    for (char right : castling_) {
        const bool rightWhite = (right >= 'A' && right <= 'H') || right == 'K' || right == 'Q';
        if (rightWhite != (side_ == 'w')) continue;
        int file = -1;
        if ((right >= 'A' && right <= 'H') || (right >= 'a' && right <= 'h')) file = (right >= 'A' && right <= 'H') ? right - 'A' : right - 'a';
        else if (right == 'K' || right == 'k') file = 7;
        else if (right == 'Q' || right == 'q') file = 0;
        if (file < 0 || (file > move.from % 8) != kingSide) continue;
        return rank * 8 + file;
    }
    return std::nullopt;
}
std::optional<Position> Position::chess960Start(unsigned index) {
    if (index >= 960) return std::nullopt;
    unsigned n = index;
    std::array<char, 8> back{};
    const int darkBishop = static_cast<int>(n % 4) * 2 + 1; n /= 4;
    const int lightBishop = static_cast<int>(n % 4) * 2; n /= 4;
    back[static_cast<std::size_t>(darkBishop)] = 'B';
    back[static_cast<std::size_t>(lightBishop)] = 'B';
    std::array<int, 6> free{}; int freeCount = 0;
    for (int file = 0; file < 8; ++file) if (!back[static_cast<std::size_t>(file)]) free[static_cast<std::size_t>(freeCount++)] = file;
    const int queenSlot = static_cast<int>(n % 6); n /= 6;
    back[static_cast<std::size_t>(free[static_cast<std::size_t>(queenSlot)])] = 'Q';
    freeCount = 0;
    for (int file = 0; file < 8; ++file) if (!back[static_cast<std::size_t>(file)]) free[static_cast<std::size_t>(freeCount++)] = file;
    static constexpr int pairs[10][2] = {{0,1},{0,2},{0,3},{0,4},{1,2},{1,3},{1,4},{2,3},{2,4},{3,4}};
    const auto& pair = pairs[n % 10];
    back[static_cast<std::size_t>(free[static_cast<std::size_t>(pair[0])])] = 'N';
    back[static_cast<std::size_t>(free[static_cast<std::size_t>(pair[1])])] = 'N';
    freeCount = 0;
    for (int file = 0; file < 8; ++file) if (!back[static_cast<std::size_t>(file)]) free[static_cast<std::size_t>(freeCount++)] = file;
    back[static_cast<std::size_t>(free[0])] = 'R'; back[static_cast<std::size_t>(free[1])] = 'K'; back[static_cast<std::size_t>(free[2])] = 'R';
    std::string rank(back.begin(), back.end());
    std::string black = rank;
    std::transform(black.begin(), black.end(), black.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::string rights;
    for (int file = 7; file >= 0; --file) if (back[static_cast<std::size_t>(file)] == 'R') rights += static_cast<char>('A' + file);
    for (int file = 7; file >= 0; --file) if (back[static_cast<std::size_t>(file)] == 'R') rights += static_cast<char>('a' + file);
    return fromValidatedFen(black + "/pppppppp/8/8/8/8/PPPPPPPP/" + rank + " w " + rights + " - 0 1", true);
}
std::string Position::fenWithoutCounters(std::string_view enPassant) const {
    std::string out;
    out.reserve(96);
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
    out += ' ';
    out += side_;
    out += ' ';
    out += castling_;
    out += ' ';
    out += enPassant;
    return out;
}
std::string Position::toFen() const {
    auto fen = fenWithoutCounters(enPassant_);
    fen += ' ';
    fen += halfmove_;
    fen += ' ';
    fen += fullmove_;
    return fen;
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
    const bool castlingMove = m.castle || (kind(piece) == 'k' && !chess960_ && std::abs(tf - ff) == 2);
    if (castlingMove) {
        const auto rookFromSquare = castlingRookFrom(m);
        if (rookFromSquare) {
            const int rookTo = tr * 8 + (tf == 6 ? 5 : 3);
            const char rook = p.squares_[static_cast<std::size_t>(*rookFromSquare)];
            p.squares_[static_cast<std::size_t>(m.from)] = 0;
            p.squares_[static_cast<std::size_t>(*rookFromSquare)] = 0;
            p.squares_[static_cast<std::size_t>(m.to)] = piece;
            p.squares_[static_cast<std::size_t>(rookTo)] = rook;
        }
    } else {
        if (kind(piece) == 'p' && ff != tf && !captured) p.squares_[fr * 8 + tf] = 0;
        p.squares_[m.from] = 0; p.squares_[m.to] = piece;
        if (m.promotion) p.squares_[m.to] = side_ == 'w' ? static_cast<char>(std::toupper(static_cast<unsigned char>(m.promotion))) : m.promotion;
    }
    auto remove = [&](char c) { p.castling_.erase(std::remove(p.castling_.begin(), p.castling_.end(), c), p.castling_.end()); };
    if (piece == 'K' || piece == 'k') {
        const bool whiteKing = piece == 'K';
        for (char right : std::string(castling_)) {
            const bool rightWhite = (right >= 'A' && right <= 'H') || right == 'K' || right == 'Q';
            if (rightWhite == whiteKing) remove(right);
        }
    }
    auto removeRookRightAt = [&](int square, char rook) {
        if (square < 0 || square >= 64) return;
        const int file = square % 8, rank = square / 8;
        if (rank != (rook == 'R' ? 0 : 7)) return;
        for (char right : std::string(castling_)) {
            const bool rightWhite = (right >= 'A' && right <= 'H') || right == 'K' || right == 'Q';
            if (rightWhite != (rook == 'R')) continue;
            const int rightFile = ((right >= 'A' && right <= 'H') || (right >= 'a' && right <= 'h'))
                ? (right >= 'A' && right <= 'H' ? right - 'A' : right - 'a')
                : ((right == 'K' || right == 'k') ? 7 : 0);
            if (rightFile == file) remove(right);
        }
    };
    if (!castlingMove) {
        if (piece == 'R') removeRookRightAt(m.from, 'R');
        else if (piece == 'r') removeRookRightAt(m.from, 'r');
        if (captured == 'R') removeRookRightAt(m.to, 'R');
        else if (captured == 'r') removeRookRightAt(m.to, 'r');
    }
    if (p.castling_.empty()) p.castling_ = "-";
    p.enPassant_ = "-";
    if (kind(piece) == 'p' && std::abs(tr - fr) == 2) { p.enPassant_ = std::string(1, static_cast<char>('a' + ff)) + static_cast<char>('1' + (fr + tr) / 2); }
    p.halfmove_ = kind(piece) == 'p' || (!m.castle && captured) ? "0" : increment(halfmove_);
    if (side_ == 'b') p.fullmove_ = increment(fullmove_);
    p.side_ = other(side_);
    return p;
}
bool Position::hasEnPassantTarget(int file, int rank, int pawnRank) const {
    return enPassant_.size() == 2 && enPassant_[0] == 'a' + file && enPassant_[1] == '1' + rank &&
        !at(file, rank) && at(file, pawnRank) == (side_ == 'w' ? 'p' : 'P');
}
std::vector<Move> Position::legalMoves() const {
    return legalMoves(0, static_cast<int>(squares_.size()));
}
std::vector<Move> Position::legalMoves(int firstSquare, int endSquare) const {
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
    for (int from = firstSquare; from < endSquare; ++from) {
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
                if (victim ? target(f+dx,r+dr) : hasEnPassantTarget(f+dx, r+dr, r))
                    add(from,(r+dr)*8+f+dx);
            }
        } else if (k == 'n') {
            for (auto& d : knights) if (target(f+d[0],r+d[1])) add(from,(r+d[1])*8+f+d[0]);
        } else if (k == 'k' || k == 'b' || k == 'r' || k == 'q') {
            for (int i=0;i<8;++i) {
                if ((k == 'b' && i < 4) || (k == 'r' && i >= 4)) continue;
                int x=f+dirs[i][0], y=r+dirs[i][1];
                while (target(x,y)) { add(from,y*8+x); if (at(x,y) || k == 'k') break; x+=dirs[i][0]; y+=dirs[i][1]; }
            }
            if (k == 'k' && r == (side_ == 'w' ? 0 : 7) && !inCheck(side_)) {
                const std::string rights = castling_;
                for (char right : rights) {
                    if (right == '-') continue;
                    const bool rightWhite = (right >= 'A' && right <= 'H') || right == 'K' || right == 'Q';
                    if (rightWhite != (side_ == 'w')) continue;
                    const int rookFile = (right >= 'A' && right <= 'H') ? right - 'A' :
                        (right >= 'a' && right <= 'h') ? right - 'a' :
                        (right == 'K' || right == 'k') ? 7 : 0;
                    const bool kingSide = rookFile > f;
                    const int kingTo = kingSide ? 6 : 2;
                    const int rookTo = kingSide ? 5 : 3;
                    if (rookFile == f || at(rookFile, r) != (side_ == 'w' ? 'R' : 'r')) continue;
                    auto clearPath = [&](int start, int end) {
                        const int delta = (end > start) - (end < start);
                        for (int file = start + delta; delta && file != end + delta; file += delta) {
                            if (file == f || file == rookFile) continue;
                            if (at(file, r)) return false;
                        }
                        return true;
                    };
                    if (!clearPath(f, kingTo) || !clearPath(rookFile, rookTo)) continue;
                    bool transitSafe = true;
                    const int delta = (kingTo > f) - (kingTo < f);
                    if (delta) for (int file = f + delta; file != kingTo + delta; file += delta) {
                        Position transit = *this;
                        transit.squares_[static_cast<std::size_t>(from)] = 0;
                        if (file == rookFile) transit.squares_[static_cast<std::size_t>(r * 8 + rookFile)] = 0;
                        transit.squares_[static_cast<std::size_t>(r * 8 + file)] = piece;
                        if (transit.attacked(r * 8 + file, other(side_))) { transitSafe = false; break; }
                    }
                    if (!transitSafe) continue;
                    Move castle{from, r * 8 + kingTo, 0, chess960_};
                    if (!applyUnchecked(castle).inCheck(side_)) result.push_back(castle);
                }
            }
        }
    }
    return result;
}
std::optional<Position> Position::played(Move move) const {
    if (move.from < 0 || move.from >= static_cast<int>(squares_.size())) return std::nullopt;
    const auto moves = legalMoves(move.from, move.from + 1);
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
    bool whiteKingSide = false, whiteQueenSide = false, blackKingSide = false, blackQueenSide = false;
    for (char right : castling_) {
        if (right == '-') continue;
        const bool rightWhite = (right >= 'A' && right <= 'H') || right == 'K' || right == 'Q';
        const int rank = rightWhite ? 0 : 7;
        const char king = rightWhite ? 'K' : 'k';
        const char rook = rightWhite ? 'R' : 'r';
        const auto kingIt = std::find(squares_.begin() + rank * 8, squares_.begin() + rank * 8 + 8, king);
        if (kingIt == squares_.begin() + rank * 8 + 8) return false;
        const int kingFile = static_cast<int>(kingIt - (squares_.begin() + rank * 8));
        const int rookFile = (right >= 'A' && right <= 'H') ? right - 'A' :
            (right >= 'a' && right <= 'h') ? right - 'a' :
            (right == 'K' || right == 'k') ? 7 : 0;
        const bool kingSideRight = rookFile > kingFile;
        bool& duplicate = rightWhite ? (kingSideRight ? whiteKingSide : whiteQueenSide)
                                     : (kingSideRight ? blackKingSide : blackQueenSide);
        if (duplicate) return false;
        duplicate = true;
        if (rookFile == kingFile || at(rookFile, rank) != rook ||
            ((right == 'K' || right == 'k') && rookFile < kingFile) ||
            ((right == 'Q' || right == 'q') && rookFile > kingFile)) return false;
    }
    if (enPassant_!="-") {
        int f=enPassant_[0]-'a', r=enPassant_[1]-'1';
        if ((side_=='w' && r!=5) || (side_=='b' && r!=2) || at(f,r) || at(f,r+(side_=='w' ? -1 : 1))!=(side_=='w' ? 'p' : 'P') || at(f,r+(side_=='w' ? 1 : -1)) || halfmove_!="0") return false;
    }
    // The side which just moved may not have left its king in check.
    return !inCheck(other(side_));
}
std::string Position::repetitionKey() const {
    std::string_view effectiveTarget = "-";
    if (enPassant_.size() == 2) {
        const int file = enPassant_[0] - 'a';
        const int rank = enPassant_[1] - '1';
        const int pawnRank = rank + (side_ == 'w' ? -1 : 1);
        const char pawn = side_ == 'w' ? 'P' : 'p';
        if (hasEnPassantTarget(file, rank, pawnRank)) {
            for (const int neighbor : {file - 1, file + 1}) {
                if (at(neighbor, pawnRank) == pawn &&
                    !applyUnchecked({pawnRank * 8 + neighbor, rank * 8 + file}).inCheck(side_)) {
                    effectiveTarget = enPassant_;
                    break;
                }
            }
        }
    }
    auto fen = fenWithoutCounters(effectiveTarget);
    if (chess960_) fen += " chess960";
    return fen;
}
}
