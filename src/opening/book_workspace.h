#pragma once

#include "opening/polyglot_book.h"
#include "core/notation/pgn.h"

namespace zelyrachess::opening {

using BookEntries = std::vector<PolyglotEntry>;

struct BookChoice {
    chess::Move move;
    std::uint64_t weight;
    double probability;
};

[[nodiscard]] std::span<const PolyglotEntry> entriesAt(
    std::span<const PolyglotEntry> entries, std::uint64_t key);
[[nodiscard]] std::vector<BookChoice> bookChoices(
    std::span<const PolyglotEntry> entries, const chess::Position& position);
[[nodiscard]] BookEntries compactBook(BookEntries entries, bool removeZero);
[[nodiscard]] bool setBookWeight(BookEntries& entries, const chess::Position& position,
                                 const chess::Move& move, std::optional<std::uint16_t> weight);
[[nodiscard]] std::optional<BookEntries> bookLine(const chess::Position& initial,
    std::span<const chess::Move> moves, unsigned maxPlies, std::uint16_t weight);

struct ObservedMove {
    chess::Move move;
    OpeningMoveStatistics stats;
};

class OpeningSample {
public:
    explicit OpeningSample(const chess::Position& root);
    void add(const notation::PgnGame& game);
    [[nodiscard]] std::vector<ObservedMove> moves() const;

private:
    std::string positionKey_;
    bool blackToMove_;
    std::vector<ObservedMove> moves_;
};

} // namespace zelyrachess::opening
