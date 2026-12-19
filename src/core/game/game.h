#pragma once
#include "core/chess/position.h"
#include <vector>
#include <optional>
#include <string>
#include <cstddef>
namespace zelyrachess::game {
enum class Outcome { Ongoing, Checkmate, Stalemate, SeventyFiveMove, FivefoldRepetition, InsufficientMaterial, DeadPosition, ClaimedThreefold, ClaimedFiftyMove, DrawAgreed, WhiteResigned, BlackResigned };
enum class DrawClaim { Threefold, FiftyMove };
struct Status { Outcome outcome; bool claimFiftyMove; bool claimThreefold; };
struct ClaimSnapshot { DrawClaim claim; std::size_t index; bool active; std::optional<chess::Move> intended; };
// A game tree. Child zero is the main continuation; remaining children are alternatives.
class Game {
public:
    explicit Game(chess::Position initial);
    [[nodiscard]] const chess::Position& initialPosition() const;
    [[nodiscard]] const chess::Position& position() const;
    [[nodiscard]] std::optional<chess::Move> lastMove() const;
    [[nodiscard]] std::vector<chess::Move> allMoves() const;
    // Ply count along the selected line, retained for clocks and linear session files.
    [[nodiscard]] std::size_t currentIndex() const;
    [[nodiscard]] std::size_t currentNodeId() const { return cursor_; }
    [[nodiscard]] std::size_t nodeCount() const { return history_.size(); }
    [[nodiscard]] std::optional<std::size_t> parentNodeId() const;
    [[nodiscard]] std::vector<std::size_t> childNodeIds() const;
    [[nodiscard]] std::optional<std::size_t> parentOf(std::size_t nodeId) const;
    [[nodiscard]] std::vector<std::size_t> childrenOf(std::size_t nodeId) const;
    [[nodiscard]] std::optional<std::string> sanAt(std::size_t nodeId) const;
    [[nodiscard]] std::optional<chess::Position> positionAt(std::size_t nodeId) const;
    [[nodiscard]] std::optional<chess::Move> moveAt(std::size_t nodeId) const;
    [[nodiscard]] std::optional<Outcome> outcomeAt(std::size_t nodeId) const;
    [[nodiscard]] bool selectNode(std::size_t nodeId);
    [[nodiscard]] bool promoteVariation(std::size_t nodeId);
    [[nodiscard]] bool reorderVariations(std::size_t parentId, const std::vector<std::size_t>& childOrder);
    [[nodiscard]] std::optional<ClaimSnapshot> claimSnapshot() const;
    [[nodiscard]] std::optional<Outcome> finalOutcome() const;
    [[nodiscard]] const std::string& whitePlayerName() const { return whitePlayerName_; }
    [[nodiscard]] const std::string& blackPlayerName() const { return blackPlayerName_; }
    [[nodiscard]] bool setPlayerNames(std::string white, std::string black);
    [[nodiscard]] bool hasUnsavedChanges() const;
    [[nodiscard]] bool canUndo() const;
    [[nodiscard]] bool canRedo() const;
    [[nodiscard]] std::vector<std::string> sanHistory() const;
    [[nodiscard]] Status status() const;
    [[nodiscard]] Status statusAt(std::size_t nodeId) const;
    [[nodiscard]] bool canClaim(DrawClaim claim, std::optional<chess::Move> intended = std::nullopt) const;
    bool claimDraw(DrawClaim claim, std::optional<chess::Move> intended = std::nullopt);
    bool finish(Outcome result);
    bool play(chess::Move move);
    bool undo();
    bool redo();
    void reset();
private:
    struct State {
        chess::Position position;
        std::optional<chess::Move> lastMove;
        std::string san;
        std::optional<std::size_t> parent;
        std::vector<std::size_t> children;
        std::optional<Outcome> finalOutcome;
    };
    [[nodiscard]] std::vector<std::size_t> pathToCurrent() const;
    std::vector<State> history_;
    std::size_t cursor_ = 0;
    std::optional<DrawClaim> claim_;
    std::size_t claimIndex_ = 0;
    bool claimActive_ = false;
    std::optional<chess::Move> claimIntended_;
    std::string whitePlayerName_ = "?";
    std::string blackPlayerName_ = "?";
};
}
