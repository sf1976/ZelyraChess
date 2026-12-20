#include "core/chess/position.h"
#include "core/chess/position_key.h"
#include "database/database.h"
#include "database/pgn_import.h"
#include "database/position_search.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <unistd.h>

using namespace zelyrachess;

namespace {
class TemporaryDirectory final {
public:
    TemporaryDirectory() {
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-position-search-" + std::to_string(static_cast<long long>(::getpid())));
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
        std::filesystem::create_directories(path_);
    }
    ~TemporaryDirectory() { std::error_code ec; std::filesystem::remove_all(path_, ec); }
    const std::filesystem::path& path() const { return path_; }
private:
    std::filesystem::path path_;
};

int failures = 0;
void check(std::string_view name, bool pass, std::string_view detail = {}) {
    std::cout << (pass ? "PASS: " : "FAIL: ") << name;
    if (!pass && !detail.empty()) std::cout << " — " << detail;
    std::cout << '\n';
    if (!pass) ++failures;
}

bool writeFile(const std::filesystem::path& path, std::string_view text) {
    std::ofstream output(path, std::ios::binary);
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
    return output.good();
}

constexpr std::string_view kPgn = R"PGN([Event "Index Test"]
[Site "Berlin"]
[Date "2025.03.04"]
[Round "1"]
[White "Alice"]
[Black "Bob"]
[WhiteElo "2200"]
[BlackElo "2100"]
[ECO "C20"]
[Result "1-0"]

1. e4 (1. d4 d5) e5 2. Nf3 Nc6 1-0
)PGN";
constexpr std::string_view kSamePositionDifferentCounters =
    "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 17 42";
constexpr std::string_view kPositionAfterE4 =
    "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";
}

int main() {
    TemporaryDirectory temporary;
    const auto path = temporary.path() / "positions.sqlite";
    const auto pgnPath = temporary.path() / "game.pgn";
    check("position fixture is written", writeFile(pgnPath, kPgn));

    database::Database db;
    const auto opened = db.open(path);
    const auto imported = opened ? database::PgnImportReport{} : db.importPgnFile(pgnPath, {});
    check("PGN import indexes mainline and nested variation positions",
          !opened && !imported.fatalError && imported.gamesImported == 1,
          opened ? opened->message : (imported.fatalError ? imported.fatalError->message : ""));

    database::PositionSearchOptions e4;
    e4.fen = std::string(kPositionAfterE4);
    auto matches = db.searchPosition(e4);
    check("position search finds the imported e4 position and first ply",
          !matches.error && matches.totalMatches == 1 && matches.games.size() == 1 &&
          matches.games.front().firstPly == 1 && matches.games.front().white == "Alice" &&
          matches.games.front().event == "Index Test",
          matches.error ? matches.error->message : "match metadata or first ply differs");

    e4.fen = std::string(kSamePositionDifferentCounters);
    matches = db.searchPosition(e4);
    check("position identity ignores FEN move counters and non-capturable en passant fields",
          !matches.error && matches.totalMatches == 1 && matches.games.front().firstPly == 1,
          matches.error ? matches.error->message : "canonical position identity differs");

    e4.fen = "rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq - 0 1";
    matches = db.searchPosition(e4);
    check("nested variation positions are indexed", !matches.error && matches.totalMatches == 1 &&
          matches.games.front().firstPly == 1,
          matches.error ? matches.error->message : "variation position was not found");

    const auto e4Position = chess::Position::fromValidatedFen(kPositionAfterE4);
    const auto e4Material = e4Position ? chess::materialSignature(*e4Position).toString() : std::string{};
    database::MaterialSearchOptions exactMaterial;
    exactMaterial.exactSignature = e4Material;
    auto materialMatches = db.searchMaterial(exactMaterial);
    check("exact material search finds the position (including uppercase signatures)",
          !materialMatches.error && materialMatches.totalMatches == 1,
          materialMatches.error ? materialMatches.error->message : "exact material match missing");
    for (auto& ch : *exactMaterial.exactSignature) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    materialMatches = db.searchMaterial(exactMaterial);
    check("exact material signature is case-insensitive", !materialMatches.error && materialMatches.totalMatches == 1,
          materialMatches.error ? materialMatches.error->message : "uppercase signature failed");
    exactMaterial.exactSignature.reset();
    exactMaterial.minimum[0] = 8; // black pawns
    materialMatches = db.searchMaterial(exactMaterial);
    check("material range filter uses the documented piece order", !materialMatches.error && materialMatches.totalMatches == 1,
          materialMatches.error ? materialMatches.error->message : "black pawn constraint failed");

    database::PositionSearchOptions page;
    page.fen = std::string(kPositionAfterE4);
    page.limit = 0;
    auto invalidPage = db.searchPosition(page);
    check("invalid pagination is rejected", invalidPage.error.has_value());

    const auto collisionFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    const auto collisionPosition = chess::Position::fromValidatedFen(collisionFen);
    const auto collisionKey = collisionPosition ? chess::makePositionKey(*collisionPosition) : std::nullopt;
    const auto collisionHash = collisionKey ? chess::PositionKey{collisionKey->zobrist, {}} : chess::PositionKey{};
    const std::string hashHex = [&] {
        static constexpr char hex[] = "0123456789abcdef";
        std::string value(16, '0');
        auto number = collisionHash.zobrist;
        for (std::size_t i = 0; i < value.size(); ++i) { value[value.size() - i - 1] = hex[number & 15]; number >>= 4; }
        return value;
    }();
    const bool seededCollision = !db.executeSql(
        "INSERT INTO games(result,pgn) VALUES ('*','1. e4 *')") &&
        !db.executeSql("INSERT INTO game_positions(game_id,position_hash,position_key,material_signature,first_ply) "
                       "SELECT max(id),'" + hashHex + "','deliberate-hash-collision','" + e4Material + "',0 FROM games");
    page.limit = 100;
    page.offset = 0;
    page.fen = collisionFen;
    auto collisionSearch = db.searchPosition(page);
    check("position hash candidates are verified against the canonical position key",
          seededCollision && !collisionSearch.error && collisionSearch.totalMatches == 1 &&
          collisionSearch.games.size() == 1 && collisionSearch.games.front().gameId == 1,
          collisionSearch.error ? collisionSearch.error->message : "false hash collision was returned");

    const auto legacyPath = temporary.path() / "legacy.sqlite";
    database::Database legacy;
    const auto legacyOpen = legacy.open(legacyPath);
    const bool seededLegacy = !legacyOpen && !legacy.executeSql(
        "INSERT INTO games(result,pgn) VALUES ('*','1. e4 e5 *')");
    database::PositionSearchOptions legacySearch;
    legacySearch.fen = std::string(kPositionAfterE4);
    auto beforeRebuild = legacy.searchPosition(legacySearch);
    auto rebuilt = legacy.rebuildPositionIndex({1, {}});
    auto afterRebuild = legacy.searchPosition(legacySearch);
    check("legacy games are backfilled incrementally and become searchable",
          seededLegacy && !beforeRebuild.error && beforeRebuild.totalMatches == 0 && !rebuilt.error &&
          rebuilt.gamesScanned == 1 && rebuilt.gamesIndexed == 1 && rebuilt.gamesRejected == 0 &&
          !afterRebuild.error && afterRebuild.totalMatches == 1,
          rebuilt.error ? rebuilt.error->message : "backfill counts or result differ");
    const auto idempotentRebuild = legacy.rebuildPositionIndex({1, {}});
    check("completed index rebuild is idempotent", !idempotentRebuild.error &&
          idempotentRebuild.gamesScanned == 0 && idempotentRebuild.gamesIndexed == 0);

    const auto cancelPath = temporary.path() / "cancel-index.sqlite";
    database::Database cancelDb;
    const auto cancelOpen = cancelDb.open(cancelPath);
    bool cancelSeeded = !cancelOpen;
    for (const auto* pgn : {"1. e4 *", "1. d4 *"}) {
        const auto failure = cancelDb.executeSql(std::string("INSERT INTO games(result,pgn) VALUES ('*','") + pgn + "')");
        cancelSeeded = cancelSeeded && !failure;
    }
    database::PositionIndexOptions cancelOptions;
    cancelOptions.batchSize = 2;
    cancelOptions.shouldCancel = [](std::size_t scanned) { return scanned >= 1; };
    const auto cancelled = cancelDb.rebuildPositionIndex(cancelOptions);
    std::int64_t remainingIndexRows = -1;
    const bool remainingQueried = !cancelDb.scalarInt64("SELECT count(*) FROM game_positions", remainingIndexRows);
    check("cancelling a rebuild rolls back its active batch", cancelSeeded && cancelled.cancelled &&
          !cancelled.error && remainingQueried && remainingIndexRows == 0);

    cancelOptions.batchSize = 1;
    const auto partiallyCommitted = cancelDb.rebuildPositionIndex(cancelOptions);
    cancelDb.close();
    const auto reopened = cancelDb.open(cancelPath);
    const auto resumed = cancelDb.rebuildPositionIndex({1, {}});
    check("reopening resumes the position index from the last committed batch",
          partiallyCommitted.cancelled && !partiallyCommitted.error && partiallyCommitted.gamesIndexed == 1 &&
          !reopened && !resumed.error && resumed.gamesScanned == 1 && resumed.gamesIndexed == 1);

    const auto invalid = cancelDb.executeSql("INSERT INTO games(id,pgn) VALUES (10,'1. invalid *')");
    const auto rejected = cancelDb.rebuildPositionIndex({1, {}});
    const auto nonePending = cancelDb.rebuildPositionIndex({1, {}});
    const auto corrected = cancelDb.executeSql("UPDATE games SET pgn='1. e4 *' WHERE id=10");
    const auto repaired = cancelDb.rebuildPositionIndex({1, {}});
    const auto correctedMatches = cancelDb.searchPosition(legacySearch);
    check("invalid games are skipped once and queued again when corrected",
          !invalid && !rejected.error && rejected.gamesRejected == 1 && !nonePending.error && nonePending.gamesScanned == 0 &&
          !corrected && !repaired.error && repaired.gamesIndexed == 1 && !correctedMatches.error && correctedMatches.totalMatches == 2);

    const auto changed = cancelDb.executeSql("UPDATE games SET pgn='1. d4 *' WHERE id=10");
    const auto staleMatches = cancelDb.searchPosition(legacySearch);
    const auto reindexed = cancelDb.rebuildPositionIndex({1, {}});
    const auto clear = cancelDb.executeSql("DELETE FROM game_positions WHERE game_id=10 AND first_ply=0");
    const auto rebuiltAfterDeletion = cancelDb.rebuildPositionIndex({1, {}});
    check("changed or removed index rows are rebuilt without leaving stale position matches",
          !changed && !staleMatches.error && staleMatches.totalMatches == 1 && !reindexed.error && reindexed.gamesIndexed == 1 &&
          !clear && !rebuiltAfterDeletion.error && rebuiltAfterDeletion.gamesIndexed == 1);

    const auto transient = cancelDb.executeSql("INSERT INTO games(id,pgn) VALUES (11,'1. e4 *'); DELETE FROM games WHERE id=11;");
    const auto afterDelete = cancelDb.rebuildPositionIndex({1, {}});
    check("deleting a game also removes the queued work", !transient && !afterDelete.error && afterDelete.gamesScanned == 0);

    database::Database patterns;
    check("pattern fixture opens", !patterns.open(temporary.path() / "patterns.sqlite"));
    check("pattern fixture contains a stored main line and variation", !patterns.executeSql(
        "INSERT INTO games(result,pgn) VALUES ('*','1. e4 e5 2. Nf3 (2. Nc3) Nc6 *')"));
    std::atomic_bool stop{false};
    database::PgnPatternOptions pattern;
    pattern.fen = std::string(kPositionAfterE4);
    auto hits = database::searchPgnPatterns(patterns, pattern, stop);
    check("exact position search returns the position and side to move",
          !hits.error && hits.matches.size() == 1 && hits.matches.front().ply == 1 &&
          hits.matches.front().position.sideToMove() == 'b' && !hits.matches.front().variation);
    pattern.kind = database::PgnPatternKind::Material;
    pattern.sideToMove = 'b';
    hits = database::searchPgnPatterns(patterns, pattern, stop);
    check("material search can restrict the side to move", !hits.error && hits.matches.size() == 1 &&
          hits.matches.front().position.sideToMove() == 'b');
    pattern.kind = database::PgnPatternKind::Moves;
    pattern.moves = {"e7e5", "b1c3"};
    hits = database::searchPgnPatterns(patterns, pattern, stop);
    check("main-line sequence search excludes alternative moves", !hits.error && hits.matches.empty());
    pattern.includeVariations = true;
    hits = database::searchPgnPatterns(patterns, pattern, stop);
    check("variation sequence search can start before its branch", !hits.error && hits.matches.size() == 1 &&
          hits.matches.front().variation && hits.matches.front().ply == 3);

    return failures == 0 ? 0 : 1;
}
