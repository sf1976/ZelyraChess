#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::xiangqi {

inline constexpr int kCols = 9;
inline constexpr int kRows = 10;

enum class Side : std::uint8_t { Red = 0, Black = 1 };

inline constexpr Side opposite(Side s) noexcept {
    return s == Side::Red ? Side::Black : Side::Red;
}

enum class PieceType : std::uint8_t {
    None = 0,
    General,  // 帅 / 将
    Advisor,  // 仕 / 士
    Elephant, // 相 / 象
    Horse,    // 傌 / 馬
    Chariot,  // 俥 / 車
    Cannon,   // 炮 / 砲
    Soldier   // 兵 / 卒
};

struct Piece {
    PieceType type = PieceType::None;
    Side side = Side::Red;
    [[nodiscard]] bool empty() const noexcept { return type == PieceType::None; }
    bool operator==(const Piece&) const = default;
};

struct Move {
    int fromRow = 0;
    int fromCol = 0;
    int toRow = 0;
    int toCol = 0;
    bool operator==(const Move&) const = default;
};

enum class GameStatus { Ongoing, RedWins, BlackWins, Draw };

class Position {
public:
    Position() { reset(); }

    void reset() {
        board_.fill(Piece{});
        sideToMove_ = Side::Red;
        halfmoveClock_ = 0;

        auto put = [&](int r, int c, PieceType t, Side s) { board_[idx(r, c)] = Piece{t, s}; };

        // Black (top, rows 0..4)
        put(0, 0, PieceType::Chariot, Side::Black);
        put(0, 1, PieceType::Horse, Side::Black);
        put(0, 2, PieceType::Elephant, Side::Black);
        put(0, 3, PieceType::Advisor, Side::Black);
        put(0, 4, PieceType::General, Side::Black);
        put(0, 5, PieceType::Advisor, Side::Black);
        put(0, 6, PieceType::Elephant, Side::Black);
        put(0, 7, PieceType::Horse, Side::Black);
        put(0, 8, PieceType::Chariot, Side::Black);
        put(2, 1, PieceType::Cannon, Side::Black);
        put(2, 7, PieceType::Cannon, Side::Black);
        for (int c = 0; c < kCols; c += 2) put(3, c, PieceType::Soldier, Side::Black);

        // Red (bottom, rows 5..9)
        put(9, 0, PieceType::Chariot, Side::Red);
        put(9, 1, PieceType::Horse, Side::Red);
        put(9, 2, PieceType::Elephant, Side::Red);
        put(9, 3, PieceType::Advisor, Side::Red);
        put(9, 4, PieceType::General, Side::Red);
        put(9, 5, PieceType::Advisor, Side::Red);
        put(9, 6, PieceType::Elephant, Side::Red);
        put(9, 7, PieceType::Horse, Side::Red);
        put(9, 8, PieceType::Chariot, Side::Red);
        put(7, 1, PieceType::Cannon, Side::Red);
        put(7, 7, PieceType::Cannon, Side::Red);
        for (int c = 0; c < kCols; c += 2) put(6, c, PieceType::Soldier, Side::Red);
    }

    [[nodiscard]] static constexpr bool inBounds(int r, int c) noexcept {
        return r >= 0 && r < kRows && c >= 0 && c < kCols;
    }

    [[nodiscard]] static constexpr std::size_t idx(int r, int c) noexcept {
        return static_cast<std::size_t>(r * kCols + c);
    }

    [[nodiscard]] Piece at(int r, int c) const noexcept {
        return inBounds(r, c) ? board_[idx(r, c)] : Piece{};
    }

    void setPiece(int r, int c, Piece p) noexcept {
        if (inBounds(r, c)) board_[idx(r, c)] = p;
    }

    [[nodiscard]] Side sideToMove() const noexcept { return sideToMove_; }
    void setSideToMove(Side s) noexcept { sideToMove_ = s; }

    [[nodiscard]] bool generalsFaceEachOther() const noexcept {
        int redR = -1, redC = -1, blkR = -1, blkC = -1;
        for (int r = 0; r < kRows; ++r) {
            for (int c = 3; c <= 5; ++c) {
                const Piece p = at(r, c);
                if (p.type == PieceType::General) {
                    if (p.side == Side::Red) { redR = r; redC = c; }
                    else { blkR = r; blkC = c; }
                }
            }
        }
        if (redC < 0 || blkC < 0 || redC != blkC) return false;
        for (int r = std::min(redR, blkR) + 1; r < std::max(redR, blkR); ++r) {
            if (!at(r, redC).empty()) return false;
        }
        return true;
    }

    [[nodiscard]] bool isInCheck(Side side) const {
        if (generalsFaceEachOther()) return true;
        int gr = -1, gc = -1;
        for (int r = 0; r < kRows; ++r) {
            for (int c = 3; c <= 5; ++c) {
                const Piece p = at(r, c);
                if (p.type == PieceType::General && p.side == side) { gr = r; gc = c; break; }
            }
        }
        if (gr < 0) return true;
        const auto enemyMoves = pseudoLegalMoves(opposite(side));
        for (const auto& m : enemyMoves) {
            if (m.toRow == gr && m.toCol == gc) return true;
        }
        return false;
    }

    [[nodiscard]] Position applyUnchecked(Move m) const {
        Position next = *this;
        const bool capture = !next.at(m.toRow, m.toCol).empty();
        next.board_[idx(m.toRow, m.toCol)] = next.board_[idx(m.fromRow, m.fromCol)];
        next.board_[idx(m.fromRow, m.fromCol)] = Piece{};
        next.sideToMove_ = opposite(sideToMove_);
        next.halfmoveClock_ = capture ? 0 : (halfmoveClock_ + 1);
        return next;
    }

    [[nodiscard]] std::vector<Move> legalMoves() const {
        std::vector<Move> result;
        const auto pseudo = pseudoLegalMoves(sideToMove_);
        result.reserve(pseudo.size());
        for (const auto& m : pseudo) {
            const Position next = applyUnchecked(m);
            if (!next.isInCheck(sideToMove_)) {
                result.push_back(m);
            }
        }
        return result;
    }

    [[nodiscard]] std::optional<Position> played(Move m) const {
        const auto legal = legalMoves();
        if (std::find(legal.begin(), legal.end(), m) == legal.end()) return std::nullopt;
        return applyUnchecked(m);
    }

    [[nodiscard]] GameStatus status() const {
        if (halfmoveClock_ >= 120) return GameStatus::Draw;
        if (legalMoves().empty()) {
            // In Xiangqi, both checkmate and stalemate are a loss for the side with no legal moves.
            return sideToMove_ == Side::Red ? GameStatus::BlackWins : GameStatus::RedWins;
        }
        return GameStatus::Ongoing;
    }

    [[nodiscard]] static std::string formatMove(Move m) {
        std::string s;
        s += static_cast<char>('a' + m.fromCol);
        s += std::to_string(kRows - 1 - m.fromRow);
        s += '-';
        s += static_cast<char>('a' + m.toCol);
        s += std::to_string(kRows - 1 - m.toRow);
        return s;
    }

    [[nodiscard]] static std::optional<Move> parseMove(std::string_view token) {
        if (token.size() != 5 || token[2] != '-') return std::nullopt;
        const int fc = token[0] - 'a';
        const int fr = (kRows - 1) - (token[1] - '0');
        const int tc = token[3] - 'a';
        const int tr = (kRows - 1) - (token[4] - '0');
        if (!inBounds(fr, fc) || !inBounds(tr, tc)) return std::nullopt;
        return Move{fr, fc, tr, tc};
    }

    [[nodiscard]] static std::string exportPgn(
        const std::vector<Move>& moves,
        const std::string& redName,
        const std::string& blackName,
        GameStatus st) {
        const std::string res = st == GameStatus::RedWins ? "1-0"
                              : st == GameStatus::BlackWins ? "0-1"
                              : st == GameStatus::Draw ? "1/2-1/2" : "*";
        std::string pgn;
        pgn += "[Event \"ZelyraChess Xiangqi\"]\n";
        pgn += "[Variant \"Xiangqi\"]\n";
        pgn += "[Red \"" + (redName.empty() ? std::string("Red") : redName) + "\"]\n";
        pgn += "[Black \"" + (blackName.empty() ? std::string("Black") : blackName) + "\"]\n";
        pgn += "[Result \"" + res + "\"]\n\n";
        for (std::size_t i = 0; i < moves.size(); ++i) {
            if (i % 2 == 0) pgn += std::to_string(i / 2 + 1) + ". ";
            pgn += formatMove(moves[i]) + " ";
        }
        pgn += res + "\n";
        return pgn;
    }

    [[nodiscard]] static std::optional<std::vector<Move>> importPgn(std::string_view pgn) {
        Position pos;
        std::vector<Move> parsed;
        std::size_t i = 0;
        while (i < pgn.size()) {
            if (pgn[i] == '[') {
                const auto end = pgn.find(']', i);
                if (end == std::string_view::npos) break;
                i = end + 1;
                continue;
            }
            if (pgn[i] == '{') {
                const auto end = pgn.find('}', i);
                if (end == std::string_view::npos) break;
                i = end + 1;
                continue;
            }
            if (std::isspace(static_cast<unsigned char>(pgn[i]))) { ++i; continue; }
            std::size_t j = i;
            while (j < pgn.size() && !std::isspace(static_cast<unsigned char>(pgn[j]))) ++j;
            const auto tok = pgn.substr(i, j - i);
            i = j;
            if (tok == "1-0" || tok == "0-1" || tok == "1/2-1/2" || tok == "*") break;
            if (!tok.empty() && tok.back() == '.') continue;
            if (const auto m = parseMove(tok)) {
                const auto next = pos.played(*m);
                if (!next) return std::nullopt;
                pos = *next;
                parsed.push_back(*m);
            }
        }
        return parsed;
    }

private:
    static bool inPalace(int r, int c, Side s) noexcept {
        if (c < 3 || c > 5) return false;
        return s == Side::Red ? (r >= 7 && r <= 9) : (r >= 0 && r <= 2);
    }

    [[nodiscard]] std::vector<Move> pseudoLegalMoves(Side side) const {
        std::vector<Move> moves;
        moves.reserve(48);

        auto tryAdd = [&](int fr, int fc, int tr, int tc) {
            if (!inBounds(tr, tc)) return;
            const Piece target = at(tr, tc);
            if (!target.empty() && target.side == side) return;
            moves.push_back(Move{fr, fc, tr, tc});
        };

        for (int r = 0; r < kRows; ++r) {
            for (int c = 0; c < kCols; ++c) {
                const Piece p = at(r, c);
                if (p.empty() || p.side != side) continue;

                switch (p.type) {
                case PieceType::General: {
                    constexpr int dr[4]{-1, 1, 0, 0};
                    constexpr int dc[4]{0, 0, -1, 1};
                    for (int i = 0; i < 4; ++i) {
                        const int nr = r + dr[i], nc = c + dc[i];
                        if (inPalace(nr, nc, side)) tryAdd(r, c, nr, nc);
                    }
                    break;
                }
                case PieceType::Advisor: {
                    constexpr int dr[4]{-1, -1, 1, 1};
                    constexpr int dc[4]{-1, 1, -1, 1};
                    for (int i = 0; i < 4; ++i) {
                        const int nr = r + dr[i], nc = c + dc[i];
                        if (inPalace(nr, nc, side)) tryAdd(r, c, nr, nc);
                    }
                    break;
                }
                case PieceType::Elephant: {
                    constexpr int dr[4]{-2, -2, 2, 2};
                    constexpr int dc[4]{-2, 2, -2, 2};
                    for (int i = 0; i < 4; ++i) {
                        const int nr = r + dr[i], nc = c + dc[i];
                        if (!inBounds(nr, nc)) continue;
                        // Cannot cross the river
                        if (side == Side::Red && nr < 5) continue;
                        if (side == Side::Black && nr > 4) continue;
                        // Elephant eye must be empty
                        if (!at(r + dr[i] / 2, c + dc[i] / 2).empty()) continue;
                        tryAdd(r, c, nr, nc);
                    }
                    break;
                }
                case PieceType::Horse: {
                    constexpr int legR[4]{-1, 1, 0, 0};
                    constexpr int legC[4]{0, 0, -1, 1};
                    constexpr int offR[4][2]{{-2, -2}, {2, 2}, {-1, 1}, {-1, 1}};
                    constexpr int offC[4][2]{{-1, 1}, {-1, 1}, {-2, -2}, {2, 2}};
                    for (int d = 0; d < 4; ++d) {
                        const int lr = r + legR[d], lc = c + legC[d];
                        if (!inBounds(lr, lc) || !at(lr, lc).empty()) continue;
                        tryAdd(r, c, r + offR[d][0], c + offC[d][0]);
                        tryAdd(r, c, r + offR[d][1], c + offC[d][1]);
                    }
                    break;
                }
                case PieceType::Chariot: {
                    constexpr int dr[4]{-1, 1, 0, 0};
                    constexpr int dc[4]{0, 0, -1, 1};
                    for (int d = 0; d < 4; ++d) {
                        int nr = r + dr[d], nc = c + dc[d];
                        while (inBounds(nr, nc)) {
                            const Piece t = at(nr, nc);
                            if (t.empty()) {
                                moves.push_back(Move{r, c, nr, nc});
                            } else {
                                if (t.side != side) moves.push_back(Move{r, c, nr, nc});
                                break;
                            }
                            nr += dr[d];
                            nc += dc[d];
                        }
                    }
                    break;
                }
                case PieceType::Cannon: {
                    constexpr int dr[4]{-1, 1, 0, 0};
                    constexpr int dc[4]{0, 0, -1, 1};
                    for (int d = 0; d < 4; ++d) {
                        int nr = r + dr[d], nc = c + dc[d];
                        bool jumped = false;
                        while (inBounds(nr, nc)) {
                            const Piece t = at(nr, nc);
                            if (!jumped) {
                                if (t.empty()) {
                                    moves.push_back(Move{r, c, nr, nc});
                                } else {
                                    jumped = true;
                                }
                            } else if (!t.empty()) {
                                if (t.side != side) moves.push_back(Move{r, c, nr, nc});
                                break;
                            }
                            nr += dr[d];
                            nc += dc[d];
                        }
                    }
                    break;
                }
                case PieceType::Soldier: {
                    const int fwd = (side == Side::Red) ? -1 : 1;
                    tryAdd(r, c, r + fwd, c);
                    const bool crossedRiver = (side == Side::Red) ? (r <= 4) : (r >= 5);
                    if (crossedRiver) {
                        tryAdd(r, c, r, c - 1);
                        tryAdd(r, c, r, c + 1);
                    }
                    break;
                }
                case PieceType::None:
                    break;
                }
            }
        }
        return moves;
    }

    std::array<Piece, kCols * kRows> board_{};
    Side sideToMove_ = Side::Red;
    int halfmoveClock_ = 0;
};

// Built-in alpha-beta Xiangqi AI
inline int evaluateForRed(const Position& pos) {
    int score = 0;
    for (int r = 0; r < kRows; ++r) {
        for (int c = 0; c < kCols; ++c) {
            const Piece p = pos.at(r, c);
            if (p.empty()) continue;
            int val = 0;
            switch (p.type) {
            case PieceType::General: val = 10000; break;
            case PieceType::Chariot: val = 900; break;
            case PieceType::Cannon: val = 450; break;
            case PieceType::Horse: val = 400; break;
            case PieceType::Advisor: val = 200; break;
            case PieceType::Elephant: val = 200; break;
            case PieceType::Soldier:
                val = 100;
                if ((p.side == Side::Red && r <= 4) || (p.side == Side::Black && r >= 5)) val += 85;
                break;
            case PieceType::None: break;
            }
            // Central control bonus
            val += (4 - std::abs(c - 4)) * 5;
            score += (p.side == Side::Red) ? val : -val;
        }
    }
    return score;
}

inline int alphaBeta(const Position& pos, int depth, int alpha, int beta) {
    const auto moves = pos.legalMoves();
    if (moves.empty()) {
        return pos.sideToMove() == Side::Red ? (-90000 - depth) : (90000 + depth);
    }
    if (depth <= 0) {
        const int eval = evaluateForRed(pos);
        return pos.sideToMove() == Side::Red ? eval : -eval;
    }
    int best = -1000000;
    for (const auto& m : moves) {
        const Position next = pos.applyUnchecked(m);
        const int score = -alphaBeta(next, depth - 1, -beta, -alpha);
        if (score > best) best = score;
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }
    return best;
}

[[nodiscard]] inline std::optional<Move> findBestMove(const Position& pos, int depth = 2) {
    auto moves = pos.legalMoves();
    if (moves.empty()) return std::nullopt;
    // Order captures first for faster alpha-beta pruning
    std::stable_sort(moves.begin(), moves.end(), [&](Move a, Move b) {
        return !pos.at(a.toRow, a.toCol).empty() && pos.at(b.toRow, b.toCol).empty();
    });
    Move bestMove = moves.front();
    int bestScore = -1000000;
    int alpha = -1000000;
    const int beta = 1000000;
    for (const auto& m : moves) {
        const Position next = pos.applyUnchecked(m);
        const int score = -alphaBeta(next, std::max(0, depth - 1), -beta, -alpha);
        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
        }
        if (score > alpha) alpha = score;
    }
    return bestMove;
}

} // namespace zelyrachess::xiangqi
