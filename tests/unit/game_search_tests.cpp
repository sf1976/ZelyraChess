#include "database/database.h"
#include "database/engine_analysis.h"
#include "database/game_search.h"
#include "database/pgn_import.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <unistd.h>

using zelyrachess::database::Database;
using zelyrachess::database::GameSearchOptions;

namespace {
class TemporaryDirectory final {
public:
    TemporaryDirectory() {
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-game-search-" + std::to_string(static_cast<long long>(::getpid())));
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
void check(const char* label, bool condition, const std::string& detail = {}) {
    if (condition) std::cout << "PASS: " << label << '\n';
    else { std::cerr << "FAIL: " << label << (detail.empty() ? "" : ": " + detail) << '\n'; ++failures; }
}
}

int main() {
    TemporaryDirectory temporary;
    Database db;
    const auto opened = db.open(temporary.path() / "games.sqlite");
    check("database opens", !opened, opened ? opened->message : "");
    if (opened) return 1;

    const auto seeded = db.executeSql(R"SQL(
INSERT INTO players(id,name) VALUES (1,'Alice Example'),(2,'Bob Example'),(3,'Carol Example');
INSERT INTO events(id,name,site,start_date) VALUES
 (1,'Spring Open','Berlin','2024-01-01'),(2,'Winter Open','Hamburg','2023-12-01');
INSERT INTO games(id,event_id,white_player_id,black_player_id,played_on,result,white_elo,black_elo,eco,round,pgn)
 VALUES (1,1,1,2,'2024-01-10','1-0',2100,1900,'C50','1','[Event "Spring Open"]\n[White "Alice Example"]\n\n1. e4 e5 1-0'),
        (2,1,3,1,'2024-01-12','0-1',2300,2100,'D10','2','[Event "Spring Open"]\n[Black "Alice Example"]\n\n1. d4 d5 0-1'),
        (3,2,2,3,'2023-12-01','1/2-1/2',1900,2300,'C50','3','[Event "Winter Open"]\n\n1. e4 c5 1/2-1/2'),
        (4,NULL,NULL,NULL,NULL,'*',NULL,NULL,NULL,NULL,'[Event "Unknown"]\n\n*');
)SQL");
    check("search fixture inserted", !seeded, seeded ? seeded->message : "");
    if (seeded) return 1;

    auto result = db.searchGames({});
    check("unfiltered search returns stable paged rows and total", !result.error && result.totalMatches == 4 &&
          result.games.size() == 4 && result.games[0].id == 2 && result.games[1].id == 1 &&
          result.games[2].id == 3 && result.games[3].id == 4,
          result.error ? result.error->message : "ordering, total or row count differs");

    GameSearchOptions player;
    player.playerName = "alice example";
    result = db.searchGames(player);
    check("case-insensitive player filter searches both colors", !result.error && result.totalMatches == 2 &&
          result.games[0].id == 2 && result.games[1].id == 1);

    GameSearchOptions elo;
    elo.minimumElo = 2000;
    elo.maximumElo = 2200;
    result = db.searchGames(elo);
    check("Elo range matches either player without mixing bounds across players", !result.error &&
          result.totalMatches == 2 && result.games[0].id == 2 && result.games[1].id == 1);

    GameSearchOptions dates;
    dates.dateFrom = "2024-01-10";
    dates.dateTo = "2024-01-12";
    result = db.searchGames(dates);
    check("inclusive ISO date range excludes unknown dates", !result.error && result.totalMatches == 2);

    GameSearchOptions combined;
    combined.playerName = "Alice Example";
    combined.eco = "c50";
    combined.eventName = "spring open";
    combined.result = "1-0";
    result = db.searchGames(combined);
    check("combined player ECO event and result filters intersect", !result.error && result.totalMatches == 1 &&
          result.games.size() == 1 && result.games.front().id == 1);

    GameSearchOptions page;
    page.limit = 1;
    page.offset = 1;
    result = db.searchGames(page);
    check("pagination keeps total count and deterministic ordering", !result.error && result.totalMatches == 4 &&
          result.games.size() == 1 && result.games.front().id == 1);

    GameSearchOptions injection;
    injection.playerName = "Alice' OR 1=1 --";
    result = db.searchGames(injection);
    check("filter content is treated as data, not SQL", !result.error && result.totalMatches == 0);

    GameSearchOptions invalid;
    invalid.dateFrom = "2024-02-31";
    result = db.searchGames(invalid);
    check("invalid calendar date is rejected", result.error.has_value() && result.games.empty());
    invalid = {};
    invalid.minimumElo = 2400;
    invalid.maximumElo = 1000;
    result = db.searchGames(invalid);
    check("inverted Elo interval is rejected", result.error.has_value());
    invalid = {};
    invalid.result = "1-0' OR 1=1";
    result = db.searchGames(invalid);
    check("unsupported result token is rejected", result.error.has_value());
    invalid = {};
    invalid.eco = "A-1";
    result = db.searchGames(invalid);
    check("malformed ECO filter is rejected", result.error.has_value());

    GameSearchOptions saved;
    saved.playerName = "Alice Example";
    saved.minimumElo = 2000;
    saved.eco = "c50";
    saved.dateFrom = "2024-01-01";
    saved.result = "1-0";
    saved.eventName = "Spring Open";
    const auto saveResult = db.saveGameFilter("Tournament prep", saved);
    auto filters = db.savedGameFilters();
    check("saved search criteria persist and normalize ECO", !saveResult && !filters.error &&
          filters.filters.size() == 1 && filters.filters.front().name == "Tournament prep" &&
          filters.filters.front().options.playerName == saved.playerName &&
          filters.filters.front().options.minimumElo == saved.minimumElo &&
          filters.filters.front().options.eco == saved.eco && filters.filters.front().options.result == saved.result,
          saveResult ? saveResult->message : (filters.error ? filters.error->message : "criteria differ"));
    auto savedSearch = filters.filters.empty() ? zelyrachess::database::GameSearchReport{} :
        db.searchGames(filters.filters.front().options);
    check("saved filters can be applied to game search", !savedSearch.error && savedSearch.totalMatches == 1);
    GameSearchOptions updatedCriteria;
    updatedCriteria.result = "0-1";
    const auto updateSaved = db.saveGameFilter("TOURNAMENT PREP", updatedCriteria);
    filters = db.savedGameFilters();
    check("saved filter names update case-insensitively", !updateSaved && !filters.error && filters.filters.size() == 1 &&
          filters.filters.front().options.result == std::optional<std::string>("0-1"));
    GameSearchOptions invalidSavedCriteria;
    invalidSavedCriteria.dateFrom = "2024-02-31";
    check("invalid saved-filter criteria are rejected", db.saveGameFilter("invalid", invalidSavedCriteria).has_value());
    const auto savedId = filters.filters.empty() ? 0 : filters.filters.front().id;
    check("saved filter can be deleted", savedId > 0 && !db.deleteGameFilter(savedId) && db.savedGameFilters().filters.empty());
    check("unknown saved filter deletion reports not found", db.deleteGameFilter(savedId).has_value());

    GameSearchOptions exportFilter;
    exportFilter.playerName = "Alice Example";
    exportFilter.limit = 1;
    const auto exportPath = temporary.path() / "selected.pgn";
    const auto exportReport = db.exportPgnFile(exportPath, exportFilter, {});
    std::ifstream exportedInput(exportPath, std::ios::binary);
    const std::string exported((std::istreambuf_iterator<char>(exportedInput)), std::istreambuf_iterator<char>());
    check("PGN export writes every matching game despite search pagination", !exportReport.error &&
          exportReport.gamesWritten == 2 && exported.find("1. e4 e5 1-0") != std::string::npos &&
          exported.find("1. d4 d5 0-1") != std::string::npos,
          exportReport.error ? exportReport.error->message : "filtered export content incomplete");
    { std::ofstream existing(exportPath, std::ios::binary | std::ios::trunc); existing << "preserve-me"; }
    zelyrachess::database::PgnExportOptions cancelExport;
    cancelExport.shouldCancel = [](std::size_t written) { return written >= 1; };
    const auto cancelledExport = db.exportPgnFile(exportPath, exportFilter, cancelExport);
    std::ifstream preservedInput(exportPath, std::ios::binary);
    const std::string preserved((std::istreambuf_iterator<char>(preservedInput)), std::istreambuf_iterator<char>());
    check("cancelled PGN export removes its temporary file and preserves destination", cancelledExport.cancelled &&
          !cancelledExport.error && preserved == "preserve-me");
    zelyrachess::database::PgnExportOptions throwingExport;
    throwingExport.shouldCancel = [](std::size_t) -> bool { throw std::runtime_error("callback failure"); };
    const auto callbackFailedExport = db.exportPgnFile(exportPath, exportFilter, throwingExport);
    std::ifstream callbackPreservedInput(exportPath, std::ios::binary);
    const std::string callbackPreserved((std::istreambuf_iterator<char>(callbackPreservedInput)), std::istreambuf_iterator<char>());
    check("throwing cancellation callback is contained and preserves destination",
          callbackFailedExport.error.has_value() && !callbackFailedExport.cancelled && callbackPreserved == "preserve-me");
    zelyrachess::database::PgnExportOptions smallExport;
    smallExport.maximumOutputBytes = 10;
    const auto limitedExport = db.exportPgnFile(exportPath, exportFilter, smallExport);
    std::ifstream stillPreservedInput(exportPath, std::ios::binary);
    const std::string stillPreserved((std::istreambuf_iterator<char>(stillPreservedInput)), std::istreambuf_iterator<char>());
    check("oversized PGN export fails without replacing destination", limitedExport.error.has_value() && stillPreserved == "preserve-me");
    std::vector<std::int64_t> streamedGameIds;
    const auto visitReport = db.visitGamePgns(exportFilter, [&](std::int64_t gameId, std::string_view pgn) {
        streamedGameIds.push_back(gameId);
        return pgn.find("Alice Example") != std::string_view::npos;
    });
    check("PGN visitor streams all filtered records without pagination", !visitReport.error && !visitReport.cancelled &&
          visitReport.gamesVisited == 2 && streamedGameIds == std::vector<std::int64_t>({2, 1}));
    std::size_t visitedBeforeCancel = 0;
    const auto stoppedVisit = db.visitGamePgns({}, [&](std::int64_t, std::string_view) {
        ++visitedBeforeCancel;
        return false;
    });
    check("PGN visitor can stop at a safe record boundary", !stoppedVisit.error && stoppedVisit.cancelled &&
          stoppedVisit.gamesVisited == 0 && visitedBeforeCancel == 1);
    const auto failedVisit = db.visitGamePgns({}, [](std::int64_t, std::string_view) -> bool {
        throw std::runtime_error("visitor failure");
    });
    check("PGN visitor exceptions become structured errors", failedVisit.error.has_value() && !failedVisit.cancelled);

    zelyrachess::database::EngineAnalysisRecord storedAnalysis;
    storedAnalysis.gameId = 1;
    storedAnalysis.ply = 1;
    storedAnalysis.positionFen = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";
    storedAnalysis.engineFingerprint = std::string(64, 'a');
    storedAnalysis.depth = 16;
    storedAnalysis.multiPv = 1;
    storedAnalysis.scoreType = zelyrachess::database::StoredScoreType::Centipawns;
    storedAnalysis.scoreWhite = 20;
    storedAnalysis.principalVariationJson = "[\"e7e5\"]";
    storedAnalysis.infoJson = "[\"info depth 16 score cp -20 pv e7e5\"]";
    storedAnalysis.provenanceJson = "{\"engineName\":\"Test Engine\",\"engineFingerprint\":\"" +
        storedAnalysis.engineFingerprint + "\"}";
    auto storedReport = db.storeEngineAnalysis({storedAnalysis});
    std::int64_t storedCount = 0;
    auto storedQuery = db.scalarInt64("SELECT count(*) FROM game_analysis WHERE game_id=1 AND ply=1", storedCount);
    check("engine analysis persists FEN, score and provenance", storedReport.error.empty() && storedReport.recordsWritten == 1 &&
          !storedQuery && storedCount == 1, storedReport.error);
    storedAnalysis.scoreWhite = 35;
    storedReport = db.storeEngineAnalysis({storedAnalysis});
    storedQuery = db.scalarInt64("SELECT count(*) FROM game_analysis WHERE game_id=1 AND ply=1", storedCount);
    std::int64_t storedScore = 0;
    if (!storedQuery) storedQuery = db.scalarInt64("SELECT score_white FROM game_analysis WHERE game_id=1 AND ply=1", storedScore);
    check("reanalysis updates the matching engine-depth row", storedReport.error.empty() && !storedQuery &&
          storedCount == 1 && storedScore == 35, storedReport.error);
    auto invalidBatchRecord = storedAnalysis;
    invalidBatchRecord.gameId = 9999;
    const auto rejectedBatch = db.storeEngineAnalysis({storedAnalysis, invalidBatchRecord});
    storedQuery = db.scalarInt64("SELECT count(*) FROM game_analysis", storedCount);
    check("engine-analysis transaction rolls back every row when a foreign key fails",
          !rejectedBatch.error.empty() && !storedQuery && storedCount == 1);
    invalid = {};
    invalid.limit = 0;
    result = db.searchGames(invalid);
    check("empty page size is rejected", result.error.has_value());
    invalid = {};
    invalid.offset = std::numeric_limits<std::size_t>::max();
    result = db.searchGames(invalid);
    check("offset outside SQLite integer range is rejected", result.error.has_value());

    Database closed;
    result = closed.searchGames({});
    check("closed database returns a typed error", result.error.has_value() &&
          result.error->code == zelyrachess::database::ErrorCode::InvalidState);

    const auto pgnPath = temporary.path() / "annotated.pgn";
    std::ofstream(pgnPath) << R"PGN([Event "Spring Open"]
[Site "Berlin"]
[Date "2024.01.12"]
[Round "7.2"]
[White "Alice Example"]
[Black "Dan Example"]
[WhiteElo "2190"]
[ECO "C50"]
[Topic "Pinned variation"]
[Result "*"]

1. e4 (1. d4 {Comment only in the variation}) e5 *

[Event "Spring Open"]
[Site "Berlin"]
[Round "7.2"]
[Topic "Plain game"]
[Result "*"]

1. d4 d5 *
)PGN";
    Database imported;
    const auto importedPath = temporary.path() / "ref.sqlite";
    const auto extraOpened = imported.open(importedPath);
    check("reference database opens", !extraOpened);
    if (extraOpened) return 1;
    const auto importReport = imported.importPgnFile(pgnPath, {});
    check("two PGN fixtures imported", !importReport.fatalError && importReport.gamesImported == 2);
    check("can seed a malformed historical PGN", !imported.executeSql("INSERT INTO games(pgn) VALUES ('broken historical record')"));

    GameSearchOptions annotated;
    annotated.site = "berlin";
    annotated.round = "7.2";
    annotated.minimumPlies = 2;
    annotated.maximumPlies = 2;
    annotated.hasComments = true;
    annotated.hasVariations = true;
    annotated.tagName = "Topic";
    annotated.tagValue = "Pinned variation";
    result = imported.searchGames(annotated);
    check("combined location, round, length, nested comment, variation and tag match imported PGN",
          !result.error && result.totalMatches == 1 && result.games.front().site == "Berlin" && result.games.front().plyCount == 2);
    check("old saved-filter format rejects criteria it cannot store", imported.saveGameFilter("Detailed", annotated).has_value());
    annotated.tagValue = "Pinned variation' OR 1=1 --";
    result = imported.searchGames(annotated);
    check("PGN tag value is a bound parameter", !result.error && result.totalMatches == 0);
    annotated = {};
    annotated.hasComments = false;
    annotated.hasVariations = false;
    int visitedPlain = 0;
    const auto plain = imported.visitGamePgns(annotated, [&](std::int64_t, std::string_view text) {
        if (text.find("Plain game") != std::string_view::npos) ++visitedPlain;
        return true;
    });
    check("PGN visitors share filters and exclude malformed records even on absence queries",
          !plain.error && plain.gamesVisited == 1 && visitedPlain == 1);
    annotated = {};
    annotated.tagName = "Topic";
    result = imported.searchGames(annotated);
    check("PGN tag presence is independent of its value", !result.error && result.totalMatches == 2);
    imported.close();

    const auto missing = temporary.path() / "missing.sqlite";
    const std::vector<std::filesystem::path> paths{db.path(), importedPath, missing, importedPath};
    std::atomic_bool stop{false};
    GameSearchOptions preview;
    preview.limit = 2;
    const auto merged = zelyrachess::database::searchGameDatabases(paths, preview, stop);
    check("multi-database preview is ordered, bounded, and reports failed sources without creating them",
          !merged.error && merged.totalMatches == 7 && merged.games.size() == 2 &&
          merged.games[0].sourceIndex == 0 && merged.games[0].game.id == 2 &&
          merged.games[1].sourceIndex == 1 && merged.games[1].game.id == 1 &&
          merged.sourceErrors.size() == 1 && merged.sourceErrors.front().sourceIndex == 2 && !std::filesystem::exists(missing));

    using zelyrachess::database::GameSearchField;
    using zelyrachess::database::GameSearchJoin;
    using zelyrachess::database::GameSearchSort;
    GameSearchOptions logic;
    logic.playerName = "Alice Example";
    logic.rules = {{GameSearchJoin::Or, GameSearchField::Eco, "C50"},
                   {GameSearchJoin::AndNot, GameSearchField::Result, "0-1"},
                   {GameSearchJoin::And, GameSearchField::Site, "Hamburg"}};
    result = db.searchGames(logic);
    check("AND, OR and AND NOT are evaluated left to right with bound values",
          !result.error && result.totalMatches == 1 && result.games.front().id == 3);
    logic = {};
    logic.rules = {{GameSearchJoin::AndNot, GameSearchField::Result, "0-1"}};
    result = db.searchGames(logic);
    check("negated first rule can search without a base group", !result.error && result.totalMatches == 3);
    logic.rules = {{GameSearchJoin::Or, GameSearchField::Tag, "Topic=Pinned variation"}};
    const auto tagMatches = zelyrachess::database::searchGameDatabases(paths, logic, stop);
    check("rules share PGN decoding across multiple sources", !tagMatches.error && tagMatches.totalMatches == 1 &&
          tagMatches.games.front().sourceIndex == 1);
    logic.rules.front() = {GameSearchJoin::And, GameSearchField::MinimumPlies, "2 extra"};
    const auto invalidRule = zelyrachess::database::searchGameDatabases(paths, logic, stop);
    check("invalid rule fails before opening selected sources", invalidRule.error.has_value() && invalidRule.sourceErrors.empty());

    preview.sort = GameSearchSort::White;
    preview.descending = false;
    preview.offset = 1;
    const auto sortedPage = zelyrachess::database::searchGameDatabases(paths, preview, stop);
    check("globally sorted second slice retains totals and distinguishes equal names from separate sources",
          !sortedPage.error && sortedPage.totalMatches == 7 && sortedPage.games.size() == 2 &&
          sortedPage.games[0].sourceIndex == 1 && sortedPage.games[0].game.white == "Alice Example" &&
          sortedPage.games[1].sourceIndex == 0 && sortedPage.games[1].game.white == "Bob Example");
    preview.offset = 100;
    const auto outOfRange = zelyrachess::database::searchGameDatabases(paths, preview, stop);
    check("page past the last game remains a successful empty result", !outOfRange.error && outOfRange.games.empty());

    const auto manyPath = temporary.path() / "many.sqlite";
    Database many;
    const auto manyOpen = many.open(manyPath);
    check("large page fixture database opens", !manyOpen);
    if (manyOpen) return 1;
    check("large page fixture includes several fetch batches", !many.executeSql(
        "WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM n WHERE i<120)"
        " INSERT INTO games(id,pgn) SELECT i,'1. e4 *' FROM n"));
    many.close();
    GameSearchOptions deep;
    deep.limit = 3;
    deep.offset = 53; // Skip three dated rows and the first 50 rows of the dense source.
    const auto deepPage = zelyrachess::database::searchGameDatabases({manyPath, db.path()}, deep, stop);
    check("merge refills individual sources without repeating or skipping rows", !deepPage.error && deepPage.totalMatches == 124 &&
          deepPage.games.size() == 3 && deepPage.games.front().sourceIndex == 0 && deepPage.games[0].game.id == 70 &&
          deepPage.games[1].game.id == 69 && deepPage.games[2].game.id == 68);
    stop.store(true);
    const auto cancelled = zelyrachess::database::searchGameDatabases(paths, preview, stop);
    check("cancelled search produces no partial preview", cancelled.cancelled && cancelled.games.empty());
    stop.store(false);
    Database comparison;
    const auto comparisonPath = temporary.path() / "comparison #.sqlite";
    check("comparison database opens", !comparison.open(comparisonPath));
    const auto comparisonSource = temporary.path() / "comparison.pgn";
    const auto comparisonPeer = temporary.path() / "peer.sqlite";
    Database peer;
    check("comparison fixture is independent", !peer.open(comparisonPeer));
    {
        std::ofstream fixture(comparisonSource);
        fixture << "[Event \"Match\"]\n[White \"Alice\"]\n[Black \"Bob\"]\n"
                   "[Date \"2026.01.01\"]\n[Round \"1\"]\n\n1. e4 *\n";
    }
    zelyrachess::database::PgnImportOptions imports;
    const auto leftImport = comparison.importPgnFile(comparisonSource, imports);
    const auto duplicate = peer.importPgnFile(comparisonSource, imports);
    {
        std::ofstream fixture(comparisonSource);
        fixture << "[Event \"Match\"]\n[White \"Alice\"]\n[Black \"Bob\"]\n"
                   "[Date \"2026.01.01\"]\n[Round \"1\"]\n\n1. d4 *\n";
    }
    const auto different = peer.importPgnFile(comparisonSource, imports);
    const auto checkMatches = zelyrachess::database::compareGameDatabases(comparisonPath, comparisonPeer, stop);
    check("comparison shows verified identical PGNs and metadata conflicts with their separate IDs",
          leftImport.gamesImported == 1 && duplicate.gamesImported == 1 && different.gamesImported == 1 &&
          !checkMatches.error && checkMatches.leftGames == 1 && checkMatches.rightGames == 2 &&
          checkMatches.matches.size() == 2 && checkMatches.matches.front().identicalPgn &&
          !checkMatches.matches.back().identicalPgn && checkMatches.matches.front().rightId != checkMatches.matches.back().rightId);

    return failures == 0 ? 0 : 1;
}
