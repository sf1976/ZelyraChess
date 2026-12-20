#include "opening/polyglot_book.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <unistd.h>

namespace {
int failures = 0;
void check(const char* label, bool condition, const std::string& detail = {}) {
    std::cout << (condition ? "PASS " : "FAIL ") << label;
    if (!condition && !detail.empty()) std::cout << ": " << detail;
    std::cout << '\n';
    if (!condition) ++failures;
}
std::optional<zelyrachess::chess::Position> pos(std::string_view fen) {
    return zelyrachess::chess::Position::fromFen(fen);
}
void writeRawEntry(std::ostream& out, std::uint64_t key, std::uint16_t move) {
    for (int shift = 56; shift >= 0; shift -= 8) out.put(static_cast<char>(key >> shift));
    out.put(static_cast<char>(move >> 8)); out.put(static_cast<char>(move));
    out.put(0); out.put(1);
    for (int i = 0; i < 4; ++i) out.put(0);
}
}

int main() {
    using namespace zelyrachess;
    const auto start = pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    opening::PolyglotError error;
    const auto startHash = opening::PolyglotBook::hash(*start, &error);
    check("Polyglot start position test vector", startHash && *startHash == 0x463b96181691fc9cULL, error.message);
    check("legal UCI move maps to the Polyglot move encoding",
          opening::PolyglotBook::encodeMove(*start, chess::Move{12, 28, 0, false}) == 0x031c);
    check("illegal move is rejected by Polyglot encoder",
          !opening::PolyglotBook::encodeMove(*start, chess::Move{12, 36, 0, false}));
    const auto afterE4 = pos("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
    const auto e4Hash = opening::PolyglotBook::hash(*afterE4, &error);
    check("Polyglot e2-e4 test vector", e4Hash && *e4Hash == 0x823c9b50fd114196ULL, error.message);
    const auto afterD5 = pos("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 2");
    const auto d5Hash = opening::PolyglotBook::hash(*afterD5, &error);
    check("Polyglot e4-d5 test vector", d5Hash && *d5Hash == 0x0756b94461c50fb0ULL, error.message);
    const auto noEpCapture = pos("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
    const auto noEpHash = opening::PolyglotBook::hash(*noEpCapture, &error);
    const auto noEpReference = pos("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");
    check("uncapturable en-passant target does not affect Polyglot hash",
          noEpHash == opening::PolyglotBook::hash(*noEpReference));
    const auto frc = chess::Position::chess960Start(0);
    check("Chess960 hash is rejected explicitly", frc && !opening::PolyglotBook::hash(*frc, &error) && !error.message.empty());

    const auto bundled = opening::PolyglotBook::load(
        std::filesystem::path(ZELYRACHESS_SOURCE_DIR) / "resources/openings/default.bin", &error);
    check("bundled CC0 opening book loads and has the manifest-declared record count",
          bundled && bundled->entries().size() == 8192, error.message);
    if (bundled) {
        const auto initialMoves = bundled->legalMoves(*start);
        check("bundled opening book offers only legal moves from the initial position", initialMoves.size() == 20);
        const auto e4 = std::find_if(initialMoves.begin(), initialMoves.end(), [](const auto& candidate) {
            return candidate.first.from == 12 && candidate.first.to == 28;
        });
        check("bundled opening book includes the e2-e4 reference move", e4 != initialMoves.end());
        if (e4 != initialMoves.end()) {
            const auto afterE4Position = start->played(e4->first);
            const auto continuations = afterE4Position ? bundled->legalMoves(*afterE4Position)
                                                       : std::vector<std::pair<chess::Move, opening::PolyglotEntry>>{};
            check("bundled opening book continues with legal replies", !continuations.empty());
        }
    }

    const auto root = std::filesystem::temp_directory_path() /
        ("zelyra-polyglot-" + std::to_string(static_cast<long long>(::getpid())));
    std::filesystem::create_directories(root);
    const auto file = root / "roundtrip.bin";
    const std::vector<opening::PolyglotEntry> entries{
        {*startHash, static_cast<std::uint16_t>(0x031c), 12, 0},
        {*startHash, static_cast<std::uint16_t>(0x02db), 5, 33},
        {*e4Hash, 0x0000, 0, 0}};
    check("book writer writes a sorted Polyglot file", opening::PolyglotBook::write(file, entries, &error), error.message);
    auto book = opening::PolyglotBook::load(file, &error);
    check("book reader round-trips entries", book && book->entries().size() == entries.size(), error.message);
    if (book) {
        const auto found = book->lookup(*startHash);
        check("binary search returns all moves for a position", found.size() == 2);
        const auto legal = book->legalMoves(*start);
        check("decoded book moves are validated against legal moves", legal.size() == 2 &&
              std::any_of(legal.begin(), legal.end(), [](const auto& item) {
                  return item.first.from == 12 && item.first.to == 28;
              }));
    }
    const auto malformed = root / "malformed.bin";
    { std::ofstream out(malformed, std::ios::binary); out.put('x'); }
    check("malformed partial record is rejected", !opening::PolyglotBook::load(malformed, &error) && error.message.find("multiple of 16") != std::string::npos, error.message);
    const auto badOrder = root / "bad-order.bin";
    { std::ofstream out(badOrder, std::ios::binary); writeRawEntry(out, 4, 0x031c); writeRawEntry(out, 2, 0x031c); }
    check("unsorted external book is rejected", !opening::PolyglotBook::load(badOrder, &error) && error.message.find("not sorted") != std::string::npos, error.message);
    const auto badMove = root / "bad-move.bin";
    { std::ofstream out(badMove, std::ios::binary); writeRawEntry(out, 1, 0x8000); }
    check("invalid move bitfields are rejected", !opening::PolyglotBook::load(badMove, &error) && error.message.find("invalid move") != std::string::npos, error.message);
    const auto unsorted = root / "unsorted.bin";
    const std::vector<opening::PolyglotEntry> disorder{{4, 0, 1, 0}, {2, 0, 1, 0}};
    check("writer normalizes unsorted input", opening::PolyglotBook::write(unsorted, disorder, &error));
    auto sorted = opening::PolyglotBook::load(unsorted, &error);
    check("writer output is sorted and reloadable", sorted && sorted->entries()[0].key == 2);
    const auto sentinel = root / "sentinel.txt";
    const auto protectedBook = root / "protected.bin";
    const auto predictableTemporary = root / "protected.bin.tmp";
    { std::ofstream out(sentinel); out << "preserve"; }
    std::filesystem::create_symlink(sentinel, predictableTemporary);
    check("writer ignores a planted predictable temporary symlink",
          opening::PolyglotBook::write(protectedBook, disorder, &error));
    std::ifstream sentinelIn(sentinel);
    std::string sentinelContents;
    sentinelIn >> sentinelContents;
    check("writer does not overwrite the symlink target", sentinelContents == "preserve");

    opening::OpeningTree tree;
    const std::array line{chess::Move{12, 28, 0, false}, chess::Move{52, 36, 0, false}};
    tree.addGame(*start, line, opening::GameOutcome::WhiteWin);
    tree.addGame(*start, line, opening::GameOutcome::Draw);
    const auto stats = tree.moves(*start);
    check("opening tree aggregates position moves", tree.positionCount() == 2 && stats.size() == 1 && stats[0].second.games == 2);
    check("opening statistics score is from side-to-move perspective",
          stats.size() == 1 && stats[0].second.wins == 1 && stats[0].second.draws == 1 &&
          stats[0].second.scorePercent() == 75.0);
    opening::OpeningMoveStatistics unknownStats;
    unknownStats.add(opening::GameOutcome::WhiteWin);
    unknownStats.add(opening::GameOutcome::Unknown);
    check("unknown results do not dilute score percentage",
          unknownStats.games == 2 && unknownStats.unknown == 1 && unknownStats.scorePercent() == 100.0);
    if (stats.size() == 1) {
        const auto afterWhiteMove = start->played(line[0]);
        const auto blackStats = tree.moves(*afterWhiteMove);
        check("statistics perspective changes with side to move", blackStats.size() == 1 &&
              blackStats[0].second.losses == 1 && blackStats[0].second.draws == 1);
    }
    opening::OpeningTree pgnTree;
    std::string pgnError;
    check("PGN mainline and result are accepted by the opening tree",
          pgnTree.addPgn("[Event \"Tree Test\"]\n[Result \"1-0\"]\n\n1. e4 e5 1-0\n", &pgnError), pgnError);
    const auto pgnStats = pgnTree.moves(*start);
    check("PGN import produces the expected opening statistics",
          pgnStats.size() == 1 && pgnStats.front().second.wins == 1 && pgnStats.front().second.scorePercent() == 100.0);
    check("malformed PGN is rejected without partial tree updates",
          !pgnTree.addPgn("not a PGN", &pgnError) && pgnTree.moves(*start).size() == 1 && !pgnError.empty());
    const auto treeCount = pgnTree.positionCount();
    const std::array invalidLine{chess::Move{12, 28, 0, false}, chess::Move{52, 20, 0, false}};
    pgnTree.addGame(*start, invalidLine, opening::GameOutcome::WhiteWin);
    check("illegal game line is rejected without partial statistics", pgnTree.positionCount() == treeCount &&
          pgnTree.moves(*start).front().second.games == 1);
    std::filesystem::remove_all(root);
    return failures == 0 ? 0 : 1;
}
