#include "core/notation/pgn.h"
#include "opening/polyglot_book.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace {
constexpr std::string_view kHeader = "eco\tname\tpgn";
constexpr std::string_view kStartFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

bool addLine(std::string_view pgn,
             std::map<std::pair<std::uint64_t, std::uint16_t>, std::uint16_t>& weights,
             std::string& error) {
    const auto parsed = zelyrachess::notation::parsePgn(pgn);
    if (!parsed) {
        error = parsed.error ? parsed.error->message : "invalid PGN";
        return false;
    }
    const auto start = zelyrachess::chess::Position::fromFen(kStartFen);
    if (!start || parsed.game->initialPosition.toFen() != start->toFen() ||
        parsed.game->mainline.plies.empty() || parsed.game->initialPosition.isChess960()) {
        error = "expected a non-empty standard-chess opening line";
        return false;
    }
    auto position = *start;
    for (const auto& ply : parsed.game->mainline.plies) {
        const auto key = zelyrachess::opening::PolyglotBook::hash(position);
        const auto move = zelyrachess::opening::PolyglotBook::encodeMove(position, ply.move);
        const auto next = position.played(ply.move);
        if (!key || !move || !next) {
            error = "opening line contains an invalid move or position";
            return false;
        }
        auto& weight = weights[{*key, *move}];
        if (weight != UINT16_MAX) ++weight;
        position = *next;
    }
    return true;
}

bool readSection(const std::string& path,
                 std::map<std::pair<std::uint64_t, std::uint16_t>, std::uint16_t>& weights,
                 std::size_t& lines, std::string& error) {
    std::ifstream input(path, std::ios::binary);
    if (!input) { error = "cannot open " + path; return false; }
    std::string line;
    if (!std::getline(input, line) || line != kHeader) {
        error = path + ": expected eco/name/pgn TSV header";
        return false;
    }
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto first = line.find('\t');
        const auto second = first == std::string::npos ? first : line.find('\t', first + 1);
        if (first == std::string::npos || second == std::string::npos ||
            line.find('\t', second + 1) != std::string::npos) {
            error = path + ":" + std::to_string(lineNumber) + ": expected three TSV fields";
            return false;
        }
        if (!addLine(std::string_view(line).substr(second + 1), weights, error)) {
            error = path + ":" + std::to_string(lineNumber) + ": " + error;
            return false;
        }
        ++lines;
    }
    if (input.bad()) { error = "failed while reading " + path; return false; }
    return true;
}
} // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: generate-default-opening-book OUTPUT.bin INPUT.tsv...\n";
        return 2;
    }
    std::map<std::pair<std::uint64_t, std::uint16_t>, std::uint16_t> weights;
    std::size_t lines = 0;
    std::string error;
    for (int i = 2; i < argc; ++i) {
        if (!readSection(argv[i], weights, lines, error)) {
            std::cerr << error << '\n';
            return 1;
        }
    }
    std::vector<zelyrachess::opening::PolyglotEntry> entries;
    entries.reserve(weights.size());
    for (const auto& [keyMove, weight] : weights)
        entries.push_back({keyMove.first, keyMove.second, weight, 0});
    zelyrachess::opening::PolyglotError writeError;
    if (!zelyrachess::opening::PolyglotBook::write(argv[1], entries, &writeError)) {
        std::cerr << writeError.message << '\n';
        return 1;
    }
    std::cout << "Generated " << entries.size() << " weighted Polyglot moves from " << lines
              << " named opening lines.\n";
}
