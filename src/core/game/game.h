#pragma once
#include "core/chess/position.h"
#include <vector>
#include <optional>
#include <string>
namespace zelyrachess::game {
enum class Outcome { Ongoing, Checkmate, Stalemate, SeventyFiveMove, FivefoldRepetition, InsufficientMaterial, DeadPosition, ClaimedThreefold, ClaimedFiftyMove, DrawAgreed, WhiteResigned, BlackResigned };
enum class DrawClaim { Threefold, FiftyMove };
struct Status { Outcome outcome; bool claimFiftyMove; bool claimThreefold; };
struct ClaimSnapshot { DrawClaim claim; std::size_t index; bool active; std::optional<chess::Move> intended; };
// A linear session history. A future game tree must preserve branches and annotations.
class Game {
public:
    explicit Game(chess::Position initial);
    [[nodiscard]] const chess::Position& initialPosition() const;
    [[nodiscard]] const chess::Position& position() const;
    [[nodiscard]] std::optional<chess::Move> lastMove() const;
    [[nodiscard]] std::vector<chess::Move> allMoves() const;
    [[nodiscard]] std::size_t currentIndex() const { return index_; }
    [[nodiscard]] std::optional<ClaimSnapshot> claimSnapshot() const;
    [[nodiscard]] std::optional<Outcome> finalOutcome() const { return finalOutcome_; }
    [[nodiscard]] bool hasUnsavedChanges() const;
    [[nodiscard]] bool canUndo() const;
    [[nodiscard]] bool canRedo() const;
    [[nodiscard]] std::vector<std::string> sanHistory() const;
    [[nodiscard]] Status status() const;
    [[nodiscard]] bool canClaim(DrawClaim claim, std::optional<chess::Move> intended = std::nullopt) const;
    bool claimDraw(DrawClaim claim, std::optional<chess::Move> intended = std::nullopt);
    bool finish(Outcome result);
    bool play(chess::Move move);
    bool undo();
    bool redo();
    void reset();
private:
    struct State { chess::Position position; std::optional<chess::Move> lastMove; std::string san; };
    std::vector<State> history_;
    std::size_t index_ = 0;
    std::optional<DrawClaim> claim_;
    std::size_t claimIndex_ = 0;
    bool claimActive_ = false;
    std::optional<chess::Move> claimIntended_;
    std::optional<Outcome> finalOutcome_;
};
}
