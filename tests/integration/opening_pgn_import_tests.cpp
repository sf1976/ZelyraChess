#include "core/notation/pgn.h"
#include "database/database.h"
#include "database/game_search.h"
#include "database/pgn_import.h"
#include "opening/opening_catalog.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <unistd.h>
#include <vector>

namespace {

int failures = 0;

void check(std::string_view name, bool pass, std::string_view detail = {}) {
    std::cout << (pass ? "PASS: " : "FAIL: ") << name;
    if (!pass && !detail.empty()) std::cout << " — " << detail;
    std::cout << '\n';
    if (!pass) ++failures;
}

struct TemporaryDirectory {
    std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("zelyra-opening-import-" + std::to_string(static_cast<long long>(::getpid())));
    TemporaryDirectory() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
        std::filesystem::create_directories(path);
    }
    ~TemporaryDirectory() { std::error_code ec; std::filesystem::remove_all(path, ec); }
};

std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

bool writeFile(const std::filesystem::path& path, std::string_view content) {
    std::ofstream output(path, std::ios::binary);
    output.write(content.data(), static_cast<std::streamsize>(content.size()));
    return output.good();
}

} // namespace

int main() {
    using namespace zelyrachess;
    const auto source = std::filesystem::path(ZELYRACHESS_SOURCE_DIR) / "resources/openings/lichess";
    const std::array<std::string, 5> files{
        readFile(source / "a.tsv"), readFile(source / "b.tsv"), readFile(source / "c.tsv"),
        readFile(source / "d.tsv"), readFile(source / "e.tsv")};
    const std::array<std::string_view, 5> sections{files[0], files[1], files[2], files[3], files[4]};
    opening::OpeningCatalogError catalogError;
    auto catalog = opening::OpeningCatalog::fromTsvSections(sections, &catalogError);
    check("official opening catalog loads for import enrichment", catalog.has_value(), catalogError.message);
    if (!catalog) return 1;

    const auto text =
        "[Event \"Missing ECO\"]\n[White \"Opening Test 1\"]\n[Black \"Opponent 1\"]\n[Result \"*\"]\n\n1. e4 c5 *\n\n"
        "[Event \"Invalid ECO\"]\n[White \"Opening Test 2\"]\n[Black \"Opponent 2\"]\n[ECO \"Z99\"]\n[Result \"*\"]\n\n1. e4 a6 *\n\n"
        "[Event \"Explicit ECO\"]\n[White \"Opening Test 3\"]\n[Black \"Opponent 3\"]\n[ECO \"C50\"]\n[Result \"*\"]\n\n1. e4 c5 *\n\n";
    TemporaryDirectory temporary;
    const auto pgnPath = temporary.path / "openings.pgn";
    check("PGN fixture is written", writeFile(pgnPath, text));

    database::Database db;
    const auto openError = db.open(temporary.path / "openings.sqlite3");
    check("test database opens", !openError, openError ? openError->message : "");
    if (openError) return 1;

    database::PgnImportOptions options;
    options.classifyEco = [&catalog](const chess::Position& initial, std::span<const chess::Move> moves)
        -> std::optional<std::string> {
        const auto match = catalog->classify(initial, moves);
        return match ? std::optional<std::string>(match->eco) : std::nullopt;
    };
    const auto imported = db.importPgnFile(pgnPath, options);
    check("opening-enriched import completes without data errors",
          !imported.fatalError && !imported.cancelled && imported.gamesSeen == 3 &&
          imported.gamesImported == 3 && imported.gamesRejected == 0,
          imported.fatalError ? imported.fatalError->message : "import counts differ");
    check("only missing or invalid ECO tags are inferred", imported.gamesClassifiedEco == 2);

    auto searchByEco = [&db](std::string eco) {
        database::GameSearchOptions criteria;
        criteria.eco = std::move(eco);
        return db.searchGames(criteria);
    };
    const auto sicilian = searchByEco("B20");
    const auto stGeorge = searchByEco("B00");
    const auto explicitEco = searchByEco("C50");
    check("missing ECO is filled from the opening catalog", sicilian.totalMatches == 1 &&
          sicilian.games.size() == 1 && sicilian.games.front().white == "Opening Test 1");
    check("invalid ECO is replaced by the inferred opening", stGeorge.totalMatches == 1 &&
          stGeorge.games.size() == 1 && stGeorge.games.front().white == "Opening Test 2");
    check("valid explicit ECO is preserved even when moves disagree", explicitEco.totalMatches == 1 &&
          explicitEco.games.size() == 1 && explicitEco.games.front().white == "Opening Test 3");

    return failures == 0 ? 0 : 1;
}
