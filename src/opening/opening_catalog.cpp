#include "opening/opening_catalog.h"

#include "core/notation/pgn.h"
#include "core/chess/position_key.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <tuple>

namespace zelyrachess::opening {
namespace {

constexpr std::size_t kMaximumTotalBytes = 16U * 1024U * 1024U;
constexpr std::size_t kMaximumSectionBytes = 4U * 1024U * 1024U;
constexpr std::size_t kMaximumLineBytes = 16U * 1024U;
constexpr std::size_t kMaximumEntries = 50'000;
constexpr std::size_t kMaximumNameBytes = 512;
constexpr std::size_t kMaximumReferencePlies = 100;

struct ParsedEntry {
    chess::PositionKey key;
    std::string eco;
    std::string name;
    std::size_t referencePly = 0;
};

std::string_view trim(std::string_view value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.remove_prefix(1);
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.remove_suffix(1);
    return value;
}

bool validEco(std::string_view eco) {
    return eco.size() == 3 && eco.front() >= 'A' && eco.front() <= 'E' &&
        eco[1] >= '0' && eco[1] <= '9' && eco[2] >= '0' && eco[2] <= '9';
}

bool validName(std::string_view name) {
    if (name.empty() || name.size() > kMaximumNameBytes) return false;
    return std::none_of(name.begin(), name.end(), [](unsigned char ch) {
        return ch == 0 || ch == '\t' || ch == '\r' || ch == '\n' || ch < 0x20;
    });
}

std::optional<ParsedEntry> parseEntry(std::string_view eco,
                                      std::string_view name,
                                      std::string_view pgn,
                                      OpeningCatalogError& error,
                                      std::size_t section,
                                      std::size_t line) {
    if (!validEco(eco)) {
        error = {section, line, "ECO code must match [A-E][0-9][0-9]"};
        return std::nullopt;
    }
    if (!validName(name)) {
        error = {section, line, "opening name is empty, oversized, or contains control characters"};
        return std::nullopt;
    }
    const auto parsed = notation::parsePgn(pgn);
    if (!parsed) {
        error = {section, line, "opening move sequence is not valid PGN"};
        return std::nullopt;
    }
    const auto standardStart = chess::Position::fromFen(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    if (!standardStart || parsed.game->initialPosition.toFen() != standardStart->toFen() ||
        parsed.game->mainline.plies.empty() || parsed.game->mainline.plies.size() > kMaximumReferencePlies) {
        error = {section, line, "opening must be a bounded, non-empty standard-chess line"};
        return std::nullopt;
    }
    auto position = parsed.game->initialPosition;
    for (const auto& ply : parsed.game->mainline.plies) {
        const auto next = position.played(ply.move);
        if (!next) {
            error = {section, line, "opening contains an illegal move"};
            return std::nullopt;
        }
        position = *next;
    }
    auto key = chess::makePositionKey(position);
    if (!key) {
        error = {section, line, "opening final position could not be keyed"};
        return std::nullopt;
    }
    return ParsedEntry{std::move(*key), std::string(eco), std::string(name),
                       parsed.game->mainline.plies.size()};
}

} // namespace

std::optional<OpeningCatalog> OpeningCatalog::fromTsvSections(
    std::span<const std::string_view> sections, OpeningCatalogError* outputError) {
    OpeningCatalogError error;
    std::size_t totalBytes = 0;
    for (const auto section : sections) {
        if (section.size() > kMaximumSectionBytes || totalBytes > kMaximumTotalBytes - section.size()) {
            if (outputError) *outputError = {0, 0, "opening catalog exceeds its configured size limit"};
            return std::nullopt;
        }
        totalBytes += section.size();
    }
    if (sections.empty() || totalBytes == 0) {
        if (outputError) *outputError = {0, 0, "opening catalog is empty"};
        return std::nullopt;
    }

    OpeningCatalog catalog;
    for (std::size_t sectionIndex = 0; sectionIndex < sections.size(); ++sectionIndex) {
        auto section = sections[sectionIndex];
        if (section.starts_with("\xef\xbb\xbf")) section.remove_prefix(3);
        std::size_t lineNumber = 0;
        bool headerFound = false;
        while (!section.empty()) {
            ++lineNumber;
            const auto end = section.find('\n');
            auto line = section.substr(0, end);
            if (end == std::string_view::npos) section = {};
            else section.remove_prefix(end + 1);
            if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
            if (line.size() > kMaximumLineBytes) {
                if (outputError) *outputError = {sectionIndex + 1, lineNumber, "opening catalog row exceeds its size limit"};
                return std::nullopt;
            }
            if (lineNumber == 1) {
                if (line != "eco\tname\tpgn") {
                    if (outputError) *outputError = {sectionIndex + 1, lineNumber, "expected the eco/name/pgn TSV header"};
                    return std::nullopt;
                }
                headerFound = true;
                continue;
            }
            if (line.empty()) continue;
            if (catalog.entryCount_ >= kMaximumEntries) {
                if (outputError) *outputError = {sectionIndex + 1, lineNumber, "opening catalog has too many entries"};
                return std::nullopt;
            }
            const auto firstTab = line.find('\t');
            const auto secondTab = firstTab == std::string_view::npos ? firstTab : line.find('\t', firstTab + 1);
            if (firstTab == std::string_view::npos || secondTab == std::string_view::npos ||
                line.find('\t', secondTab + 1) != std::string_view::npos) {
                if (outputError) *outputError = {sectionIndex + 1, lineNumber, "expected exactly three tab-separated fields"};
                return std::nullopt;
            }
            const auto eco = line.substr(0, firstTab);
            const auto name = line.substr(firstTab + 1, secondTab - firstTab - 1);
            const auto pgn = trim(line.substr(secondTab + 1));
            auto entry = parseEntry(eco, name, pgn, error, sectionIndex + 1, lineNumber);
            if (!entry) {
                if (outputError) *outputError = std::move(error);
                return std::nullopt;
            }
            catalog.add(Entry{std::move(entry->key), std::move(entry->eco), std::move(entry->name),
                              entry->referencePly});
            ++catalog.entryCount_;
        }
        if (!headerFound) {
            if (outputError) *outputError = {sectionIndex + 1, 1, "opening catalog section has no header"};
            return std::nullopt;
        }
    }
    if (catalog.entryCount_ == 0) {
        if (outputError) *outputError = {0, 0, "opening catalog contains no opening lines"};
        return std::nullopt;
    }
    return catalog;
}

void OpeningCatalog::add(Entry entry) {
    const auto index = entries_.size();
    index_[entry.key.zobrist].push_back(index);
    entries_.push_back(std::move(entry));
}

const OpeningCatalog::Entry* OpeningCatalog::preferred(const chess::PositionKey& key) const {
    const auto bucket = index_.find(key.zobrist);
    if (bucket == index_.end()) return nullptr;
    const Entry* best = nullptr;
    for (const auto index : bucket->second) {
        const auto& candidate = entries_[index];
        if (candidate.key.canonical != key.canonical) continue;
        if (!best || candidate.referencePly < best->referencePly ||
            (candidate.referencePly == best->referencePly &&
             std::tie(candidate.eco, candidate.name) < std::tie(best->eco, best->name))) {
            best = &candidate;
        }
    }
    return best;
}

std::optional<OpeningMatch> OpeningCatalog::find(const chess::Position& position) const {
    if (position.isChess960()) return std::nullopt;
    const auto key = chess::makePositionKey(position);
    const auto* entry = key ? preferred(*key) : nullptr;
    if (!entry) return std::nullopt;
    return OpeningMatch{entry->eco, entry->name, 0, entry->referencePly};
}

std::optional<OpeningMatch> OpeningCatalog::classify(
    const chess::Position& initial, std::span<const chess::Move> moves) const {
    if (initial.isChess960()) return std::nullopt;
    auto position = initial;
    std::optional<OpeningMatch> best;
    for (std::size_t ply = 0; ply < moves.size(); ++ply) {
        const auto next = position.played(moves[ply]);
        if (!next) return std::nullopt;
        position = *next;
        const auto key = chess::makePositionKey(position);
        const auto* entry = key ? preferred(*key) : nullptr;
        if (entry) best = OpeningMatch{entry->eco, entry->name, ply + 1, entry->referencePly};
    }
    return best;
}

} // namespace zelyrachess::opening
