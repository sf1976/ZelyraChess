#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::variants {

enum class VariantKind : std::uint8_t {
    KingOfTheHill = 0,
    ThreeCheck,
    RacingKings,
    Horde,
    Antichess,
    Atomic,
    NoCastling,
    DoubleFischerRandom,
    Count
};

inline std::string variantPgnName(VariantKind v) {
    switch (v) {
    case VariantKind::KingOfTheHill: return "King of the Hill";
    case VariantKind::ThreeCheck: return "Three-Check";
    case VariantKind::RacingKings: return "Racing Kings";
    case VariantKind::Horde: return "Horde";
    case VariantKind::Antichess: return "Antichess";
    case VariantKind::Atomic: return "Atomic";
    case VariantKind::NoCastling: return "No Castling";
    case VariantKind::DoubleFischerRandom: return "Double Fischer Random";
    case VariantKind::Count: break;
    }
    return "Standard";
}

struct Move {
    int from = -1; // 0..63, rank*8 + file (rank 0 = rank 1, rank 7 = rank 8)
    int to = -1;
    char promotion = '\0'; // 'q','r','b','n' (or 'k' in Antichess)
    bool isEnPassant = false;
    bool isCastle = false;
    bool operator==(const Move&) const = default;
};

enum class Outcome { Ongoing, WhiteWins, BlackWins, Draw };

inline std::array<char, 8> generateChess960BackRank(std::uint32_t seed) {
    std::array<char, 8> rank{};
    rank.fill('\0');
    std::mt19937 rng(seed);

    // 1. Light-square bishop (files 1,3,5,7) and dark-square bishop (files 0,2,4,6)
    const int b1 = static_cast<int>(rng() % 4) * 2;
    const int b2 = static_cast<int>(rng() % 4) * 2 + 1;
    rank[static_cast<std::size_t>(b1)] = 'B';
    rank[static_cast<std::size_t>(b2)] = 'B';

    auto placeInEmpty = [&](char piece) {
        std::vector<int> empty;
        for (int i = 0; i < 8; ++i) if (rank[static_cast<std::size_t>(i)] == '\0') empty.push_back(i);
        const int idx = empty[rng() % empty.size()];
        rank[static_cast<std::size_t>(idx)] = piece;
    };
    placeInEmpty('Q');
    placeInEmpty('N');
    placeInEmpty('N');

    // Remaining 3 empty squares in order: R, K, R
    std::vector<int> rem;
    for (int i = 0; i < 8; ++i) if (rank[static_cast<std::size_t>(i)] == '\0') rem.push_back(i);
    rank[static_cast<std::size_t>(rem[0])] = 'R';
    rank[static_cast<std::size_t>(rem[1])] = 'K';
    rank[static_cast<std::size_t>(rem[2])] = 'R';
    return rank;
}

class VariantPosition {
public:
    explicit VariantPosition(VariantKind kind = VariantKind::KingOfTheHill, std::uint32_t seed = 42u) {
        reset(kind, seed);
    }

    void reset(VariantKind kind, std::uint32_t seed = 42u) {
        kind_ = kind;
        board_.fill('.');
        side_ = 'w';
        castling_ = 0;
        epSquare_ = -1;
        halfmove_ = 0;
        whiteChecksGiven_ = 0;
        blackChecksGiven_ = 0;
        racingWhiteReached8_ = false;

        auto loadStandard = [&](bool allowCastle) {
            const char* wBack = "RNBQKBNR";
            const char* bBack = "rnbqkbnr";
            for (int f = 0; f < 8; ++f) {
                board_[f] = wBack[f];
                board_[8 + f] = 'P';
                board_[48 + f] = 'p';
                board_[56 + f] = bBack[f];
            }
            castling_ = allowCastle ? 0b1111 : 0;
        };

        switch (kind) {
        case VariantKind::KingOfTheHill:
        case VariantKind::ThreeCheck:
        case VariantKind::Atomic:
            loadStandard(true);
            break;
        case VariantKind::NoCastling:
        case VariantKind::Antichess:
            loadStandard(false);
            break;
        case VariantKind::RacingKings: {
            // Rank 1 (index 0..7): q r b n N B R Q
            // Rank 2 (index 8..15): k r b n N B R K
            const char* r1 = "qrbnNBRQ";
            const char* r2 = "krbnNBRK";
            for (int f = 0; f < 8; ++f) {
                board_[f] = r1[f];
                board_[8 + f] = r2[f];
            }
            castling_ = 0;
            break;
        }
        case VariantKind::Horde: {
            // Black standard army on ranks 7-8
            const char* bBack = "rnbqkbnr";
            for (int f = 0; f < 8; ++f) {
                board_[48 + f] = 'p';
                board_[56 + f] = bBack[f];
            }
            // White horde: 36 pawns (ranks 1-4 full + b5,c5,f5,g5)
            for (int r = 0; r < 4; ++r)
                for (int f = 0; f < 8; ++f) board_[r * 8 + f] = 'P';
            board_[32 + 1] = 'P';
            board_[32 + 2] = 'P';
            board_[32 + 5] = 'P';
            board_[32 + 6] = 'P';
            castling_ = 0b1100; // Black only (k, q)
            break;
        }
        case VariantKind::DoubleFischerRandom: {
            const auto wRank = generateChess960BackRank(seed);
            const auto bRank = generateChess960BackRank(seed * 2654435761u + 17u);
            for (int f = 0; f < 8; ++f) {
                board_[f] = wRank[static_cast<std::size_t>(f)];
                board_[8 + f] = 'P';
                board_[48 + f] = 'p';
                board_[56 + f] = static_cast<char>(std::tolower(static_cast<unsigned char>(bRank[static_cast<std::size_t>(f)])));
            }
            castling_ = 0;
            break;
        }
        case VariantKind::Count:
            loadStandard(true);
            break;
        }
    }

    [[nodiscard]] VariantKind kind() const noexcept { return kind_; }
    [[nodiscard]] char sideToMove() const noexcept { return side_; }
    [[nodiscard]] char at(int file, int rank) const noexcept {
        if (file < 0 || file >= 8 || rank < 0 || rank >= 8) return '.';
        return board_[static_cast<std::size_t>(rank * 8 + file)];
    }
    [[nodiscard]] char atSq(int sq) const noexcept {
        return (sq >= 0 && sq < 64) ? board_[static_cast<std::size_t>(sq)] : '.';
    }
    [[nodiscard]] int whiteChecksGiven() const noexcept { return whiteChecksGiven_; }
    [[nodiscard]] int blackChecksGiven() const noexcept { return blackChecksGiven_; }

    static bool isWhite(char p) noexcept { return p >= 'A' && p <= 'Z'; }
    static bool isBlack(char p) noexcept { return p >= 'a' && p <= 'z'; }
    static bool isSide(char p, char side) noexcept { return side == 'w' ? isWhite(p) : isBlack(p); }
    static char opp(char side) noexcept { return side == 'w' ? 'b' : 'w'; }

    [[nodiscard]] int findKing(char side) const noexcept {
        const char k = (side == 'w') ? 'K' : 'k';
        for (int sq = 0; sq < 64; ++sq) if (board_[static_cast<std::size_t>(sq)] == k) return sq;
        return -1;
    }

    [[nodiscard]] int countPieces(char side) const noexcept {
        int n = 0;
        for (char p : board_) if (isSide(p, side)) ++n;
        return n;
    }

    [[nodiscard]] bool kingsAdjacent() const noexcept {
        const int wk = findKing('w'), bk = findKing('b');
        if (wk < 0 || bk < 0) return false;
        return std::abs((wk % 8) - (bk % 8)) <= 1 && std::abs((wk / 8) - (bk / 8)) <= 1;
    }

    [[nodiscard]] bool isSquareAttacked(int sq, char bySide) const noexcept {
        const int tf = sq % 8, tr = sq / 8;
        // Pawn attacks
        const int pawnRank = tr + (bySide == 'w' ? -1 : 1);
        const char pawnChar = (bySide == 'w') ? 'P' : 'p';
        if (pawnRank >= 0 && pawnRank < 8) {
            if (tf > 0 && at(tf - 1, pawnRank) == pawnChar) return true;
            if (tf < 7 && at(tf + 1, pawnRank) == pawnChar) return true;
        }
        // Knight attacks
        const char knightChar = (bySide == 'w') ? 'N' : 'n';
        constexpr int knDf[8]{-2, -2, -1, -1, 1, 1, 2, 2};
        constexpr int knDr[8]{-1, 1, -2, 2, -2, 2, -1, 1};
        for (int i = 0; i < 8; ++i) {
            if (at(tf + knDf[i], tr + knDr[i]) == knightChar) return true;
        }
        // King attacks
        const char kingChar = (bySide == 'w') ? 'K' : 'k';
        for (int df = -1; df <= 1; ++df) {
            for (int dr = -1; dr <= 1; ++dr) {
                if ((df != 0 || dr != 0) && at(tf + df, tr + dr) == kingChar) return true;
            }
        }
        // Orthogonal sliders (R, Q)
        const char rookChar = (bySide == 'w') ? 'R' : 'r';
        const char queenChar = (bySide == 'w') ? 'Q' : 'q';
        constexpr int oDf[4]{1, -1, 0, 0}, oDr[4]{0, 0, 1, -1};
        for (int d = 0; d < 4; ++d) {
            int f = tf + oDf[d], r = tr + oDr[d];
            while (f >= 0 && f < 8 && r >= 0 && r < 8) {
                const char p = at(f, r);
                if (p != '.') {
                    if (p == rookChar || p == queenChar) return true;
                    break;
                }
                f += oDf[d]; r += oDr[d];
            }
        }
        // Diagonal sliders (B, Q)
        const char bishopChar = (bySide == 'w') ? 'B' : 'b';
        constexpr int dDf[4]{1, 1, -1, -1}, dDr[4]{1, -1, 1, -1};
        for (int d = 0; d < 4; ++d) {
            int f = tf + dDf[d], r = tr + dDr[d];
            while (f >= 0 && f < 8 && r >= 0 && r < 8) {
                const char p = at(f, r);
                if (p != '.') {
                    if (p == bishopChar || p == queenChar) return true;
                    break;
                }
                f += dDf[d]; r += dDr[d];
            }
        }
        return false;
    }

    [[nodiscard]] bool inCheck(char side) const noexcept {
        if (kind_ == VariantKind::Antichess) return false;
        if (kind_ == VariantKind::Horde && side == 'w') return false;
        const int kSq = findKing(side);
        if (kSq < 0) return false;
        if (kind_ == VariantKind::Atomic && kingsAdjacent()) return false;
        return isSquareAttacked(kSq, opp(side));
    }

    [[nodiscard]] bool isCaptureMove(Move m) const noexcept {
        return m.isEnPassant || atSq(m.to) != '.';
    }

    [[nodiscard]] VariantPosition applyUnchecked(Move m) const noexcept {
        VariantPosition next = *this;
        const char moving = next.board_[static_cast<std::size_t>(m.from)];
        const bool isCap = isCaptureMove(m);
        next.epSquare_ = -1;

        if (m.isEnPassant) {
            const int capSq = (side_ == 'w') ? (m.to - 8) : (m.to + 8);
            next.board_[static_cast<std::size_t>(capSq)] = '.';
        }
        next.board_[static_cast<std::size_t>(m.from)] = '.';

        if (kind_ == VariantKind::Atomic && isCap) {
            // Explosion: target square + adjacent non-pawns are destroyed
            next.board_[static_cast<std::size_t>(m.to)] = '.';
            const int tf = m.to % 8, tr = m.to / 8;
            for (int df = -1; df <= 1; ++df) {
                for (int dr = -1; dr <= 1; ++dr) {
                    const int nf = tf + df, nr = tr + dr;
                    if (nf < 0 || nf >= 8 || nr < 0 || nr >= 8) continue;
                    const std::size_t nIdx = static_cast<std::size_t>(nr * 8 + nf);
                    const char np = next.board_[nIdx];
                    if (np != '.' && np != 'P' && np != 'p') {
                        next.board_[nIdx] = '.';
                    }
                }
            }
        } else {
            char placed = moving;
            if (m.promotion != '\0') {
                placed = (side_ == 'w')
                    ? static_cast<char>(std::toupper(static_cast<unsigned char>(m.promotion)))
                    : static_cast<char>(std::tolower(static_cast<unsigned char>(m.promotion)));
            }
            next.board_[static_cast<std::size_t>(m.to)] = placed;
        }

        if (m.isCastle) {
            if (m.to == 6) { next.board_[7] = '.'; next.board_[5] = 'R'; }
            else if (m.to == 2) { next.board_[0] = '.'; next.board_[3] = 'R'; }
            else if (m.to == 62) { next.board_[63] = '.'; next.board_[61] = 'r'; }
            else if (m.to == 58) { next.board_[56] = '.'; next.board_[59] = 'r'; }
        }

        // Update castling rights
        if (m.from == 4 || m.to == 4) next.castling_ &= ~0b0011;
        if (m.from == 7 || m.to == 7) next.castling_ &= ~0b0001;
        if (m.from == 0 || m.to == 0) next.castling_ &= ~0b0010;
        if (m.from == 60 || m.to == 60) next.castling_ &= ~0b1100;
        if (m.from == 63 || m.to == 63) next.castling_ &= ~0b0100;
        if (m.from == 56 || m.to == 56) next.castling_ &= ~0b1000;

        // En passant square
        if ((moving == 'P' && (m.to - m.from) == 16) || (moving == 'p' && (m.from - m.to) == 16)) {
            next.epSquare_ = (m.from + m.to) / 2;
        }

        next.halfmove_ = (isCap || moving == 'P' || moving == 'p') ? 0 : (halfmove_ + 1);

        // Racing Kings: track if White reached rank 8 (rank index 7)
        if (kind_ == VariantKind::RacingKings && side_ == 'w') {
            const int wk = next.findKing('w');
            if (wk >= 56) next.racingWhiteReached8_ = true;
        }

        next.side_ = opp(side_);

        // Three-Check: increment check counter if opponent is now in check
        if (kind_ == VariantKind::ThreeCheck && next.inCheck(next.side_)) {
            if (side_ == 'w') next.whiteChecksGiven_++;
            else next.blackChecksGiven_++;
        }
        return next;
    }

    [[nodiscard]] std::vector<Move> legalMoves() const {
        const auto pseudo = pseudoLegalMoves(side_);
        std::vector<Move> legal;
        legal.reserve(pseudo.size());

        for (const auto& m : pseudo) {
            if (kind_ == VariantKind::Atomic) {
                // King cannot capture in Atomic (would blow itself up)
                const char moving = atSq(m.from);
                if ((moving == 'K' || moving == 'k') && isCaptureMove(m)) continue;
            }
            const VariantPosition next = applyUnchecked(m);
            if (kind_ == VariantKind::Atomic) {
                // Own king must survive
                if (next.findKing(side_) < 0) continue;
                // If opponent king survived, own king cannot be in check
                if (next.findKing(opp(side_)) >= 0 && next.inCheck(side_)) continue;
            } else if (kind_ == VariantKind::RacingKings) {
                // Neither king may be in check!
                if (next.inCheck('w') || next.inCheck('b')) continue;
            } else if (kind_ != VariantKind::Antichess) {
                if (next.inCheck(side_)) continue;
            }
            legal.push_back(m);
        }

        // Antichess mandatory capture rule
        if (kind_ == VariantKind::Antichess) {
            std::vector<Move> captures;
            for (const auto& m : legal) if (isCaptureMove(m)) captures.push_back(m);
            if (!captures.empty()) return captures;
        }
        return legal;
    }

    [[nodiscard]] std::optional<VariantPosition> played(Move m) const {
        const auto legal = legalMoves();
        if (std::find(legal.begin(), legal.end(), m) == legal.end()) return std::nullopt;
        return applyUnchecked(m);
    }

    [[nodiscard]] Outcome outcome() const {
        if (kind_ == VariantKind::KingOfTheHill) {
            auto onHill = [](int sq) {
                if (sq < 0) return false;
                const int f = sq % 8, r = sq / 8;
                return (f == 3 || f == 4) && (r == 3 || r == 4);
            };
            if (onHill(findKing('w'))) return Outcome::WhiteWins;
            if (onHill(findKing('b'))) return Outcome::BlackWins;
        }
        if (kind_ == VariantKind::ThreeCheck) {
            if (whiteChecksGiven_ >= 3) return Outcome::WhiteWins;
            if (blackChecksGiven_ >= 3) return Outcome::BlackWins;
        }
        if (kind_ == VariantKind::RacingKings) {
            const bool w8 = findKing('w') >= 56;
            const bool b8 = findKing('b') >= 56;
            if (side_ == 'w') {
                if (w8 && b8) return Outcome::Draw;
                if (w8) return Outcome::WhiteWins;
                if (b8) return Outcome::BlackWins;
            } else {
                if (b8 && !w8) return Outcome::BlackWins;
            }
        }
        if (kind_ == VariantKind::Horde) {
            if (countPieces('w') == 0) return Outcome::BlackWins;
        }
        if (kind_ == VariantKind::Atomic) {
            if (findKing('b') < 0) return Outcome::WhiteWins;
            if (findKing('w') < 0) return Outcome::BlackWins;
        }
        if (kind_ == VariantKind::Antichess) {
            if (countPieces('w') == 0) return Outcome::WhiteWins;
            if (countPieces('b') == 0) return Outcome::BlackWins;
            if (legalMoves().empty()) return side_ == 'w' ? Outcome::WhiteWins : Outcome::BlackWins;
            if (halfmove_ >= 100) return Outcome::Draw;
            return Outcome::Ongoing;
        }

        if (halfmove_ >= 100) return Outcome::Draw;
        if (legalMoves().empty()) {
            if (inCheck(side_)) return side_ == 'w' ? Outcome::BlackWins : Outcome::WhiteWins;
            return Outcome::Draw;
        }
        return Outcome::Ongoing;
    }

    [[nodiscard]] static std::string formatUci(Move m) {
        std::string s;
        s += static_cast<char>('a' + (m.from % 8));
        s += static_cast<char>('1' + (m.from / 8));
        s += static_cast<char>('a' + (m.to % 8));
        s += static_cast<char>('1' + (m.to / 8));
        if (m.promotion != '\0') s += m.promotion;
        return s;
    }

    [[nodiscard]] std::string toFen() const {
        std::string fen;
        for (int r = 7; r >= 0; --r) {
            int empty = 0;
            for (int f = 0; f < 8; ++f) {
                const char p = at(f, r);
                if (p == '.') { ++empty; }
                else {
                    if (empty > 0) { fen += std::to_string(empty); empty = 0; }
                    fen += p;
                }
            }
            if (empty > 0) fen += std::to_string(empty);
            if (r > 0) fen += '/';
        }
        fen += (side_ == 'w') ? " w " : " b ";
        std::string c;
        if (castling_ & 0b0001) c += 'K';
        if (castling_ & 0b0010) c += 'Q';
        if (castling_ & 0b0100) c += 'k';
        if (castling_ & 0b1000) c += 'q';
        fen += c.empty() ? "-" : c;
        fen += " - 0 1";
        return fen;
    }

    [[nodiscard]] static std::string exportPgn(
        VariantKind kind,
        const std::string& initialFen,
        const std::vector<Move>& moves,
        Outcome res) {
        const std::string rStr = res == Outcome::WhiteWins ? "1-0"
                               : res == Outcome::BlackWins ? "0-1"
                               : res == Outcome::Draw ? "1/2-1/2" : "*";
        std::string pgn;
        pgn += "[Event \"ZelyraChess " + variantPgnName(kind) + "\"]\n";
        pgn += "[Variant \"" + variantPgnName(kind) + "\"]\n";
        pgn += "[SetUp \"1\"]\n";
        pgn += "[FEN \"" + initialFen + "\"]\n";
        pgn += "[Result \"" + rStr + "\"]\n\n";
        for (std::size_t i = 0; i < moves.size(); ++i) {
            if (i % 2 == 0) pgn += std::to_string(i / 2 + 1) + ". ";
            pgn += formatUci(moves[i]) + " ";
        }
        pgn += rStr + "\n";
        return pgn;
    }

private:
    [[nodiscard]] std::vector<Move> pseudoLegalMoves(char side) const {
        std::vector<Move> moves;
        moves.reserve(64);
        const char enemy = opp(side);

        auto addPawnMove = [&](int from, int to, bool ep = false) {
            const int toRank = to / 8;
            if ((side == 'w' && toRank == 7) || (side == 'b' && toRank == 0)) {
                const std::string promos = (kind_ == VariantKind::Antichess) ? "qrbnk" : "qrbn";
                for (char pr : promos) moves.push_back(Move{from, to, pr, ep, false});
            } else {
                moves.push_back(Move{from, to, '\0', ep, false});
            }
        };

        for (int sq = 0; sq < 64; ++sq) {
            const char p = board_[static_cast<std::size_t>(sq)];
            if (!isSide(p, side)) continue;
            const int f = sq % 8, r = sq / 8;
            const char up = static_cast<char>(std::toupper(static_cast<unsigned char>(p)));

            if (up == 'P') {
                const int dir = (side == 'w') ? 1 : -1;
                const int nr = r + dir;
                if (nr >= 0 && nr < 8) {
                    const int one = nr * 8 + f;
                    if (board_[static_cast<std::size_t>(one)] == '.') {
                        addPawnMove(sq, one);
                        const bool canDouble = (side == 'w')
                            ? (r == 1 || (kind_ == VariantKind::Horde && r == 0))
                            : (r == 6);
                        if (canDouble) {
                            const int two = (r + 2 * dir) * 8 + f;
                            if (board_[static_cast<std::size_t>(two)] == '.') {
                                moves.push_back(Move{sq, two});
                            }
                        }
                    }
                    for (int df : {-1, 1}) {
                        const int nf = f + df;
                        if (nf < 0 || nf >= 8) continue;
                        const int capSq = nr * 8 + nf;
                        if (isSide(board_[static_cast<std::size_t>(capSq)], enemy)) {
                            addPawnMove(sq, capSq);
                        } else if (capSq == epSquare_) {
                            addPawnMove(sq, capSq, true);
                        }
                    }
                }
            } else if (up == 'N') {
                constexpr int df[8]{-2, -2, -1, -1, 1, 1, 2, 2};
                constexpr int dr[8]{-1, 1, -2, 2, -2, 2, -1, 1};
                for (int i = 0; i < 8; ++i) {
                    const int nf = f + df[i], nr = r + dr[i];
                    if (nf < 0 || nf >= 8 || nr < 0 || nr >= 8) continue;
                    const int to = nr * 8 + nf;
                    if (!isSide(board_[static_cast<std::size_t>(to)], side)) moves.push_back(Move{sq, to});
                }
            } else if (up == 'K') {
                for (int df = -1; df <= 1; ++df) {
                    for (int dr = -1; dr <= 1; ++dr) {
                        if (df == 0 && dr == 0) continue;
                        const int nf = f + df, nr = r + dr;
                        if (nf < 0 || nf >= 8 || nr < 0 || nr >= 8) continue;
                        const int to = nr * 8 + nf;
                        if (!isSide(board_[static_cast<std::size_t>(to)], side)) moves.push_back(Move{sq, to});
                    }
                }
                // Castling
                if (side == 'w' && sq == 4 && !inCheck('w')) {
                    if ((castling_ & 0b0001) && board_[5] == '.' && board_[6] == '.' && board_[7] == 'R' &&
                        !isSquareAttacked(5, 'b') && !isSquareAttacked(6, 'b'))
                        moves.push_back(Move{4, 6, '\0', false, true});
                    if ((castling_ & 0b0010) && board_[3] == '.' && board_[2] == '.' && board_[1] == '.' && board_[0] == 'R' &&
                        !isSquareAttacked(3, 'b') && !isSquareAttacked(2, 'b'))
                        moves.push_back(Move{4, 2, '\0', false, true});
                } else if (side == 'b' && sq == 60 && !inCheck('b')) {
                    if ((castling_ & 0b0100) && board_[61] == '.' && board_[62] == '.' && board_[63] == 'r' &&
                        !isSquareAttacked(61, 'w') && !isSquareAttacked(62, 'w'))
                        moves.push_back(Move{60, 62, '\0', false, true});
                    if ((castling_ & 0b1000) && board_[59] == '.' && board_[58] == '.' && board_[57] == '.' && board_[56] == 'r' &&
                        !isSquareAttacked(59, 'w') && !isSquareAttacked(58, 'w'))
                        moves.push_back(Move{60, 58, '\0', false, true});
                }
            } else {
                const bool diag = (up == 'B' || up == 'Q');
                const bool ortho = (up == 'R' || up == 'Q');
                constexpr int dirs[8][2]{{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
                const int start = ortho ? 0 : 4;
                const int end = diag ? 8 : 4;
                for (int d = start; d < end; ++d) {
                    int nf = f + dirs[d][0], nr = r + dirs[d][1];
                    while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                        const int to = nr * 8 + nf;
                        const char tp = board_[static_cast<std::size_t>(to)];
                        if (tp == '.') {
                            moves.push_back(Move{sq, to});
                        } else {
                            if (isSide(tp, enemy)) moves.push_back(Move{sq, to});
                            break;
                        }
                        nf += dirs[d][0]; nr += dirs[d][1];
                    }
                }
            }
        }
        return moves;
    }

    VariantKind kind_ = VariantKind::KingOfTheHill;
    std::array<char, 64> board_{};
    char side_ = 'w';
    std::uint8_t castling_ = 0;
    int epSquare_ = -1;
    int halfmove_ = 0;
    int whiteChecksGiven_ = 0;
    int blackChecksGiven_ = 0;
    bool racingWhiteReached8_ = false;
};

// Built-in alpha-beta AI tuned for all 8 variants
inline int evaluateForWhite(const VariantPosition& pos) {
    const auto out = pos.outcome();
    if (out == Outcome::WhiteWins) return 90000;
    if (out == Outcome::BlackWins) return -90000;
    if (out == Outcome::Draw) return 0;

    int score = 0;
    for (int sq = 0; sq < 64; ++sq) {
        const char p = pos.atSq(sq);
        if (p == '.') continue;
        const bool w = VariantPosition::isWhite(p);
        const char up = static_cast<char>(std::toupper(static_cast<unsigned char>(p)));
        int val = 0;
        switch (up) {
        case 'P': val = 100; break;
        case 'N': val = 320; break;
        case 'B': val = 330; break;
        case 'R': val = 500; break;
        case 'Q': val = 900; break;
        case 'K': val = (pos.kind() == VariantKind::Antichess) ? 250 : 0; break;
        default: break;
        }
        const int f = sq % 8, r = sq / 8;
        if (pos.kind() == VariantKind::Antichess) {
            score += w ? -val : val; // Fewer pieces is better!
        } else {
            if (up == 'P') val += (w ? r : (7 - r)) * 12;
            val += (3 - std::abs(f - 3)) * 4;
            score += w ? val : -val;
        }
    }
    if (pos.kind() == VariantKind::KingOfTheHill) {
        auto distCenter = [](int sq) {
            if (sq < 0) return 10;
            const int f = sq % 8, r = sq / 8;
            return std::min(std::abs(f - 3), std::abs(f - 4)) + std::min(std::abs(r - 3), std::abs(r - 4));
        };
        score += (distCenter(pos.findKing('b')) - distCenter(pos.findKing('w'))) * 45;
    } else if (pos.kind() == VariantKind::ThreeCheck) {
        score += (pos.whiteChecksGiven() - pos.blackChecksGiven()) * 350;
    } else if (pos.kind() == VariantKind::RacingKings) {
        const int wk = pos.findKing('w'), bk = pos.findKing('b');
        score += ((wk >= 0 ? wk / 8 : 0) - (bk >= 0 ? bk / 8 : 0)) * 220;
    }
    return score;
}

inline int alphaBeta(const VariantPosition& pos, int depth, int alpha, int beta) {
    const auto out = pos.outcome();
    if (out != Outcome::Ongoing) {
        const int raw = (out == Outcome::WhiteWins) ? (90000 + depth)
                      : (out == Outcome::BlackWins) ? (-90000 - depth) : 0;
        return pos.sideToMove() == 'w' ? raw : -raw;
    }
    if (depth <= 0) {
        const int ev = evaluateForWhite(pos);
        return pos.sideToMove() == 'w' ? ev : -ev;
    }
    int best = -1000000;
    for (const auto& m : pos.legalMoves()) {
        const int s = -alphaBeta(pos.applyUnchecked(m), depth - 1, -beta, -alpha);
        if (s > best) best = s;
        if (s > alpha) alpha = s;
        if (alpha >= beta) break;
    }
    return best;
}

[[nodiscard]] inline std::optional<Move> findBestMove(const VariantPosition& pos, int depth = 2) {
    auto moves = pos.legalMoves();
    if (moves.empty()) return std::nullopt;
    std::stable_sort(moves.begin(), moves.end(), [&](Move a, Move b) {
        return pos.isCaptureMove(a) && !pos.isCaptureMove(b);
    });
    Move bestMove = moves.front();
    int bestScore = -1000000;
    int alpha = -1000000;
    for (const auto& m : moves) {
        const int s = -alphaBeta(pos.applyUnchecked(m), std::max(0, depth - 1), -1000000, -alpha);
        if (s > bestScore) { bestScore = s; bestMove = m; }
        if (s > alpha) alpha = s;
    }
    return bestMove;
}

} // namespace zelyrachess::variants
