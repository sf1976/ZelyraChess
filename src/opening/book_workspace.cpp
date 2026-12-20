#include "opening/book_workspace.h"

#include <algorithm>
#include <array>
#include <limits>
#include <numeric>
#include <tuple>

namespace zelyrachess::opening {

std::span<const PolyglotEntry> entriesAt(std::span<const PolyglotEntry> entries, std::uint64_t key) {
    const auto range = std::ranges::equal_range(entries, key, {}, &PolyglotEntry::key);
    return {range.begin(), range.end()};
}

std::vector<BookChoice> bookChoices(std::span<const PolyglotEntry> entries, const chess::Position& position) {
    std::vector<BookChoice> choices;
    const auto key = PolyglotBook::hash(position);
    if (!key) return choices;
    const auto range = entriesAt(entries, *key);
    if (range.empty()) return choices;
    std::array<std::uint64_t, 0x5000> weights{};
    std::array<bool, 0x5000> present{};
    for (const auto& entry : range) if (entry.move < weights.size()) {
        weights[entry.move] += entry.weight;
        present[entry.move] = true;
    }
    for (const auto& move : position.legalMoves()) {
        const auto code = PolyglotBook::encodeMove(position, move);
        if (!code) continue;
        const auto oldCode = (*code & ~63U) | unsigned(move.to);
        if (present[*code] || present[oldCode])
            choices.push_back({move, weights[*code] + (oldCode == *code ? 0 : weights[oldCode]), 0});
    }
    const auto total = std::accumulate(choices.begin(), choices.end(), std::uint64_t{}, [](auto sum, const auto& c) {
        return sum + c.weight;
    });
    if (total)
        for (auto& choice : choices) choice.probability = static_cast<double>(choice.weight) / static_cast<double>(total);
    std::ranges::stable_sort(choices, std::greater{}, &BookChoice::weight);
    return choices;
}

BookEntries compactBook(BookEntries entries, bool removeZero) {
    std::ranges::sort(entries, {}, [](const auto& e) { return std::pair{e.key, e.move}; });
    constexpr unsigned maxWeight = std::numeric_limits<std::uint16_t>::max();
    std::size_t written = 0;
    for (const auto& entry : entries) {
        if (removeZero && entry.weight == 0) continue;
        if (written && entries[written - 1].key == entry.key && entries[written - 1].move == entry.move) {
            auto& target = entries[written - 1];
            target.weight = static_cast<std::uint16_t>(std::min(maxWeight, unsigned(target.weight) + entry.weight));
            target.learn = std::max(target.learn, entry.learn);
        } else {
            entries[written++] = entry;
        }
    }
    entries.resize(written);
    return entries;
}

bool setBookWeight(BookEntries& entries, const chess::Position& position, const chess::Move& move,
                   std::optional<std::uint16_t> weight) {
    const auto key = PolyglotBook::hash(position);
    const auto code = PolyglotBook::encodeMove(position, move);
    if (!key || !code) return false;
    const auto group = std::ranges::equal_range(entries, *key, {}, &PolyglotEntry::key);
    const auto oldCode = (*code & ~63U) | unsigned(move.to);
    std::uint32_t learn = 0;
    const auto end = std::remove_if(group.begin(), group.end(), [&](const auto& entry) {
        if (entry.move != *code && entry.move != oldCode) return false;
        learn = std::max(learn, entry.learn);
        return true;
    });
    auto where = entries.erase(end, group.end());
    if (weight) entries.insert(where, {*key, *code, *weight, learn});
    return true;
}

std::optional<BookEntries> bookLine(const chess::Position& initial, std::span<const chess::Move> moves,
                                  unsigned maxPlies, std::uint16_t weight) {
    if (initial.isChess960() || !initial.structurallyValid() || !weight) return std::nullopt;
    BookEntries result;
    auto position = initial;
    for (const auto& move : moves.first(std::min<std::size_t>(maxPlies, moves.size()))) {
        const auto key = PolyglotBook::hash(position);
        const auto code = PolyglotBook::encodeMove(position, move);
        const auto next = position.played(move);
        if (!key || !code || !next) return std::nullopt;
        result.push_back({*key, *code, weight, 0});
        position = *next;
    }
    return result;
}

OpeningSample::OpeningSample(const chess::Position& root)
    : positionKey_(root.repetitionKey()), blackToMove_(root.sideToMove() == 'b') {}

void OpeningSample::add(const notation::PgnGame& game) {
    if (game.initialPosition.isChess960()) return;
    auto position = game.initialPosition;
    // At most one observation from any game, including games that repeat this position.
    for (const auto& ply : game.mainline.plies) {
        if (position.repetitionKey() == positionKey_) {
            auto entry = std::ranges::find(moves_, ply.move, &ObservedMove::move);
            if (entry == moves_.end()) entry = moves_.insert(moves_.end(), {ply.move, {}});
            auto score = GameOutcome::Unknown;
            if (game.result == "1/2-1/2") score = GameOutcome::Draw;
            else if (game.result == "1-0") score = blackToMove_ ? GameOutcome::BlackWin : GameOutcome::WhiteWin;
            else if (game.result == "0-1") score = blackToMove_ ? GameOutcome::WhiteWin : GameOutcome::BlackWin;
            entry->stats.add(score);
            return;
        }
        const auto next = position.played(ply.move);
        if (!next) return;
        position = *next;
    }
}

std::vector<ObservedMove> OpeningSample::moves() const {
    auto result = moves_;
    std::ranges::stable_sort(result, std::greater{}, [](const auto& e) { return e.stats.games; });
    return result;
}

} // namespace zelyrachess::opening
