#include "core/notation/pgn.h"
#include "opening/opening_catalog.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

int failures = 0;

void check(std::string_view name, bool pass, std::string_view detail = {}) {
    std::cout << (pass ? "PASS: " : "FAIL: ") << name;
    if (!pass && !detail.empty()) std::cout << " — " << detail;
    std::cout << '\n';
    if (!pass) ++failures;
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

struct ParsedLine {
    zelyrachess::chess::Position start;
    std::vector<zelyrachess::chess::Move> moves;
};

std::optional<ParsedLine> parseLine(std::string_view pgn) {
    const auto parsed = zelyrachess::notation::parsePgn(pgn);
    if (!parsed) return std::nullopt;
    ParsedLine result{parsed.game->initialPosition, {}};
    for (const auto& ply : parsed.game->mainline.plies) result.moves.push_back(ply.move);
    return result;
}

} // namespace

int main() {
    using zelyrachess::opening::OpeningCatalog;
    using zelyrachess::opening::OpeningCatalogError;
    using zelyrachess::opening::OpeningMatch;

    const auto root = std::filesystem::path(ZELYRACHESS_SOURCE_DIR) / "resources/openings/lichess";
    const std::array<std::string, 5> sourceFiles{
        readFile(root / "a.tsv"), readFile(root / "b.tsv"), readFile(root / "c.tsv"),
        readFile(root / "d.tsv"), readFile(root / "e.tsv")};
    std::array<std::string_view, 5> sections{
        sourceFiles[0], sourceFiles[1], sourceFiles[2], sourceFiles[3], sourceFiles[4]};
    OpeningCatalogError sourceError;
    auto catalog = OpeningCatalog::fromTsvSections(sections, &sourceError);
    check("pinned CC0 source dataset parses completely", catalog && catalog->entryCount() == 3865,
          sourceError.message);
    if (!catalog) return 1;
    check("named opening positions are indexed by Zobrist bucket", catalog->indexedPositionCount() > 3000);

    const auto sicilian = parseLine("1. e4 c5 *");
    auto match = sicilian ? catalog->classify(sicilian->start, sicilian->moves) : std::nullopt;
    check("Sicilian Defense is recognized at its ECO position",
          match && match->eco == "B20" && match->name == "Sicilian Defense" && match->matchedPly == 2);
    if (sicilian) {
        auto position = sicilian->start;
        for (const auto move : sicilian->moves) position = *position.played(move);
        const auto direct = catalog->find(position);
        check("direct exact-position lookup matches line classification",
              direct && direct->eco == "B20" && direct->name == "Sicilian Defense");
    }

    const auto transposedA = parseLine("1. d4 Nf6 2. c4 e6 3. Nc3 d5 *");
    const auto transposedB = parseLine("1. d4 d5 2. c4 e6 3. Nc3 Nf6 *");
    const auto matchA = transposedA ? catalog->classify(transposedA->start, transposedA->moves) : std::nullopt;
    const auto matchB = transposedB ? catalog->classify(transposedB->start, transposedB->moves) : std::nullopt;
    check("transposed Queen's Gambit positions resolve to the same ECO and name",
          matchA && matchB && matchA->eco == "D35" && matchA->name == "Queen's Gambit Declined: Normal Defense" &&
          matchB->eco == matchA->eco && matchB->name == matchA->name && matchA->matchedPly == 6 && matchB->matchedPly == 6);

    const auto deeper = parseLine("1. e4 c5 2. Nf3 d6 3. d4 cxd4 *");
    match = deeper ? catalog->classify(deeper->start, deeper->moves) : std::nullopt;
    check("classification selects the deepest matching opening position",
          match && match->eco == "B50" && match->matchedPly == 6);

    const auto empty = parseLine("*");
    match = empty ? catalog->classify(empty->start, empty->moves) : std::nullopt;
    check("empty move sequence has no opening classification", !match);

    const std::array<std::string_view, 1> tieRows{
        "eco\tname\tpgn\nB20\tLater sort\t1. e4 c5\nA00\tCanonical sort\t1. e4 c5\n"};
    auto tieCatalog = OpeningCatalog::fromTsvSections(tieRows);
    match = tieCatalog && sicilian ? tieCatalog->classify(sicilian->start, sicilian->moves) : std::nullopt;
    check("same-position ambiguity has a deterministic ECO/name tie break",
          match && match->eco == "A00" && match->name == "Canonical sort");

    const std::array<std::string_view, 1> badEco{"eco\tname\tpgn\nZ99\tInvalid ECO\t1. e4\n"};
    OpeningCatalogError error;
    check("invalid ECO row is rejected with a row location",
          !OpeningCatalog::fromTsvSections(badEco, &error) && error.section == 1 && error.line == 2);
    const std::array<std::string_view, 1> badPgn{"eco\tname\tpgn\nA00\tIllegal line\t1. e4 e5 2. Ke3\n"};
    check("illegal opening move sequence is rejected", !OpeningCatalog::fromTsvSections(badPgn, &error));
    const std::string oversizedText = "eco\tname\tpgn\n" + std::string(20'000, 'x');
    const std::array<std::string_view, 1> oversized{oversizedText};
    check("oversized catalog row is rejected before parsing", !OpeningCatalog::fromTsvSections(oversized, &error));

    return failures == 0 ? 0 : 1;
}
