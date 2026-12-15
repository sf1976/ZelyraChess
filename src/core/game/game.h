#pragma once
#include "core/chess/position.h"
#include <vector>
#include <optional>
namespace zelyrachess::game {
enum class Outcome { Ongoing, Checkmate, Stalemate, SeventyFiveMove, FivefoldRepetition, InsufficientMaterial, ClaimedThreefold, ClaimedFiftyMove };
enum class DrawClaim { Threefold, FiftyMove };
struct Status { Outcome outcome; bool claimFiftyMove; bool claimThreefold; };
// A linear session history. A future game tree must preserve branches and annotations.
class Game {
public:
    explicit Game(chess::Position initial);
    [[nodiscard]] const chess::Position& position() const;
    [[nodiscard]] Status status() const;
    [[nodiscard]] bool canClaim(DrawClaim claim, std::optional<chess::Move> intended = std::nullopt) const;
    bool claimDraw(DrawClaim claim, std::optional<chess::Move> intended = std::nullopt);
    bool play(chess::Move move);
    bool undo();
    bool redo();
    void reset();
private:
    std::vector<chess::Position> history_;
    std::size_t index_ = 0;
    std::optional<DrawClaim> claim_;
    std::size_t claimIndex_ = 0;
    bool claimActive_ = false;
};
}
