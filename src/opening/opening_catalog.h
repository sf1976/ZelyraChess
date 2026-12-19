#pragma once

#include "core/chess/position.h"
#include "core/chess/position_key.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace zelyrachess::opening {

struct OpeningCatalogError {
    std::size_t section = 0;
    std::size_t line = 0;
    std::string message;
};

struct OpeningMatch {
    std::string eco;
    std::string name;
    // Ply in the classified game line; zero for a position-only lookup.
    std::size_t matchedPly = 0;
    // Length of the source reference line that names this position.
    std::size_t referencePly = 0;
};

// Qt-independent index of named standard-chess opening positions. Position
// hashes only select a collision bucket; canonical position strings decide
// equality. Catalog loading performs no network access.
class OpeningCatalog final {
public:
    [[nodiscard]] static std::optional<OpeningCatalog> fromTsvSections(
        std::span<const std::string_view> sections,
        OpeningCatalogError* error = nullptr);

    [[nodiscard]] std::optional<OpeningMatch> find(const chess::Position& position) const;
    [[nodiscard]] std::optional<OpeningMatch> classify(
        const chess::Position& initial,
        std::span<const chess::Move> moves) const;

    [[nodiscard]] std::size_t entryCount() const { return entryCount_; }
    [[nodiscard]] std::size_t indexedPositionCount() const { return index_.size(); }

private:
    struct Entry {
        chess::PositionKey key;
        std::string eco;
        std::string name;
        std::size_t referencePly = 0;
    };

    void add(Entry entry);
    [[nodiscard]] const Entry* preferred(const chess::PositionKey& key) const;

    std::vector<Entry> entries_;
    std::unordered_map<std::uint64_t, std::vector<std::size_t>> index_;
    std::size_t entryCount_ = 0;
};

} // namespace zelyrachess::opening
