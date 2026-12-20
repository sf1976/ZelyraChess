#pragma once
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::chess {
inline constexpr std::size_t kMaxFenBytes = 4096;
struct Move { int from; int to; char promotion = 0; bool castle = false; bool operator==(const Move&) const = default; };
// FEN parsing checks syntax, not whether a position can occur in a game.
class Position {
public:
    // Syntax-only parsing with a resource bound; does not establish legality.
    static std::optional<Position> fromFen(std::string_view fen, bool chess960 = false);
    // Rejects structural contradictions, but does not prove reachability.
    static std::optional<Position> fromValidatedFen(std::string_view fen, bool chess960 = false);
    [[nodiscard]] static std::optional<Position> chess960Start(unsigned index);
    [[nodiscard]] bool isChess960() const { return chess960_; }
    [[nodiscard]] std::string toFen() const;
    [[nodiscard]] char at(int file, int rank) const;
    [[nodiscard]] char sideToMove() const { return side_; }
    [[nodiscard]] bool structurallyValid() const;
    [[nodiscard]] std::optional<int> castlingRookFrom(const Move& move) const;
    // Saturated numeric view for rule thresholds; FEN retains the full decimal value.
    [[nodiscard]] unsigned halfmoveClock() const;
    [[nodiscard]] std::string repetitionKey() const;
    [[nodiscard]] bool inCheck(char side) const;
    [[nodiscard]] std::vector<Move> legalMoves() const;
    [[nodiscard]] std::optional<Position> played(Move move) const;
private:
    [[nodiscard]] bool attacked(int square, char bySide) const;
    [[nodiscard]] bool hasEnPassantTarget(int file, int rank, int pawnRank) const;
    [[nodiscard]] std::string fenWithoutCounters(std::string_view enPassant) const;
    [[nodiscard]] std::vector<Move> legalMoves(int firstSquare, int endSquare) const;
    [[nodiscard]] Position applyUnchecked(Move move) const;
    std::array<char, 64> squares_{};
    char side_ = 'w';
    std::string castling_;
    std::string enPassant_;
    std::string halfmove_ = "0";
    std::string fullmove_ = "1";
    bool chess960_ = false;
};
}
