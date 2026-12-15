#pragma once
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::chess {
struct Move { int from; int to; char promotion = 0; bool operator==(const Move&) const = default; };
// FEN parsing checks syntax, not whether a position can occur in a game.
class Position {
public:
    // Syntax-only parsing; does not establish a legal or reachable position.
    static std::optional<Position> fromFen(std::string_view fen);
    // Rejects structural contradictions, but does not prove reachability.
    static std::optional<Position> fromValidatedFen(std::string_view fen);
    [[nodiscard]] std::string toFen() const;
    [[nodiscard]] char at(int file, int rank) const;
    [[nodiscard]] char sideToMove() const { return side_; }
    [[nodiscard]] bool structurallyValid() const;
    [[nodiscard]] unsigned halfmoveClock() const { return halfmove_; }
    [[nodiscard]] std::string repetitionKey() const;
    [[nodiscard]] bool inCheck(char side) const;
    [[nodiscard]] std::vector<Move> legalMoves() const;
    [[nodiscard]] std::optional<Position> played(Move move) const;
private:
    [[nodiscard]] bool attacked(int square, char bySide) const;
    [[nodiscard]] Position applyUnchecked(Move move) const;
    std::array<char, 64> squares_{};
    char side_ = 'w';
    std::string castling_;
    std::string enPassant_;
    unsigned halfmove_ = 0;
    unsigned fullmove_ = 1;
};
}
