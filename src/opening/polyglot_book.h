#pragma once

#include "core/chess/position.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::opening {

struct PolyglotEntry {
    std::uint64_t key = 0;
    std::uint16_t move = 0;
    std::uint16_t weight = 0;
    std::uint32_t learn = 0;
    bool operator==(const PolyglotEntry&) const = default;
};

struct PolyglotError { std::string message; };

class PolyglotBook final {
public:
    static constexpr std::uint64_t kMaxBytes = 512ULL * 1024ULL * 1024ULL;
    [[nodiscard]] static std::optional<std::uint64_t> hash(
        const chess::Position& position, PolyglotError* error = nullptr);
    [[nodiscard]] static std::optional<std::uint16_t> encodeMove(
        const chess::Position& position, const chess::Move& move);
    [[nodiscard]] static std::optional<PolyglotBook> load(
        const std::filesystem::path& path, PolyglotError* error = nullptr,
        std::uint64_t maximumBytes = kMaxBytes);
    [[nodiscard]] static bool write(const std::filesystem::path& path,
        std::span<const PolyglotEntry> entries, PolyglotError* error = nullptr);

    [[nodiscard]] std::span<const PolyglotEntry> entries() const { return entries_; }
    [[nodiscard]] std::vector<PolyglotEntry> takeEntries() && noexcept { return std::move(entries_); }
    [[nodiscard]] std::span<const PolyglotEntry> lookup(std::uint64_t key) const;
    [[nodiscard]] std::vector<std::pair<chess::Move, PolyglotEntry>> legalMoves(
        const chess::Position& position) const;

private:
    std::vector<PolyglotEntry> entries_;
};

enum class GameOutcome { WhiteWin, Draw, BlackWin, Unknown };

struct OpeningMoveStatistics {
    std::uint64_t games = 0;
    std::uint64_t wins = 0;
    std::uint64_t draws = 0;
    std::uint64_t losses = 0;
    std::uint64_t unknown = 0;
    [[nodiscard]] double scorePercent() const;
    void add(GameOutcome outcome);
};

// Position-keyed tree accumulator. Outcomes are always from the side-to-move
// perspective, so statistics at each node remain intuitive for either color.
class OpeningTree final {
public:
    void addGame(const chess::Position& initial, std::span<const chess::Move> moves,
                 GameOutcome outcome);
    [[nodiscard]] bool addPgn(std::string_view pgn, std::string* error = nullptr);
    [[nodiscard]] std::vector<std::pair<chess::Move, OpeningMoveStatistics>> moves(
        const chess::Position& position) const;
    [[nodiscard]] std::size_t positionCount() const { return nodes_.size(); }
private:
    struct MoveStat { chess::Move move{}; OpeningMoveStatistics stats; };
    struct Node { chess::Position position; std::vector<MoveStat> moves; };
    std::vector<Node> nodes_;
};

} // namespace zelyrachess::opening
