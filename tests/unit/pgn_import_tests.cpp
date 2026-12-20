#include "core/notation/pgn.h"
#include "database/database.h"
#include "database/pgn_import.h"

#include <openssl/evp.h>
#include <sqlite3.h>

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <stdexcept>
#include <unistd.h>

using zelyrachess::database::Database;
using zelyrachess::database::PgnImportOptions;

namespace {
class TemporaryDirectory final {
public:
    TemporaryDirectory() {
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-pgn-import-" + std::to_string(static_cast<long long>(::getpid())));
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

std::string hash(std::string_view content) {
    unsigned char bytes[EVP_MAX_MD_SIZE]{};
    unsigned int length = 0;
    if (EVP_Digest(content.data(), content.size(), bytes, &length, EVP_sha256(), nullptr) != 1) return {};
    static constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (unsigned int i = 0; i < length; ++i) {
        result.push_back(hex[bytes[i] >> 4]);
        result.push_back(hex[bytes[i] & 15]);
    }
    return result;
}

bool writeFile(const std::filesystem::path& path, std::string_view text) {
    std::ofstream output(path, std::ios::binary);
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
    return output.good();
}

bool query(Database& db, const char* sql, std::int64_t& value) {
    return !db.scalarInt64(sql, value);
}

constexpr std::string_view kFirstGame = R"PGN([Event "Spring Open"]
[Site "Berlin"]
[Date "2024.01.01"]
[Round "1"]
[White "Ada Lovelace"]
[Black "Bob Example"]
[WhiteElo "2100"]
[BlackElo "2000"]
[ECO "C50"]
[Result "1-0"]

1. e4 e5 2. Nf3 Nc6 1-0
)PGN";

constexpr std::string_view kSameGameDifferentTagOrder = R"PGN([Result "1-0"]
[ECO "C50"]
[BlackElo "2000"]
[WhiteElo "2100"]
[Black "Bob Example"]
[White "Ada Lovelace"]
[Round "1"]
[Date "2024.01.01"]
[Site "Berlin"]
[Event "Spring Open"]

1. e4 e5 2. Nf3 Nc6 1-0
)PGN";
}

int main() {
    TemporaryDirectory temporary;
    const auto databasePath = temporary.path() / "games.sqlite";
    const auto importPath = temporary.path() / "multi.pgn";
    const std::string invalid = "[Event \"Bad game\"]\n[Result \"*\"]\n\n1. e4 e5 2. Nf3 NotAMove *\n\n";
    const std::string second = "[Event \"Winter Open\"]\n[Site \"Berlin\"]\n[Date \"2023.12.31\"]\n[Round \"2\"]\n[White \"Bob Example\"]\n[Black \"Ada Lovelace\"]\n[WhiteElo \"bad\"]\n[Result \"0-1\"]\n\n1. d4 d5 0-1\n";
    const std::string importText = std::string(kFirstGame) + "\n" +
        std::string(kSameGameDifferentTagOrder) + "\n" + invalid + second;
    check("fixture file is written", writeFile(importPath, importText));

    Database db;
    auto opened = db.open(databasePath);
    auto report = opened ? zelyrachess::database::PgnImportReport{} : db.importPgnFile(importPath, PgnImportOptions{});
    check("mixed PGN import has no fatal database error", !opened && !report.fatalError,
          opened ? opened->message : (report.fatalError ? report.fatalError->message : ""));
    check("valid games import, tag-order duplicate collapses, invalid game is logged",
          report.gamesSeen == 4 && report.gamesImported == 2 && report.duplicates == 1 &&
          report.gamesRejected == 1 && report.errors.size() == 1 && report.errors.front().gameNumber == 3 &&
          report.errors.front().byteOffset == importText.find("NotAMove"),
          report.errors.empty() ? "import statistics differ" : report.errors.front().message);
    std::int64_t count = 0, players = 0, events = 0, dates = 0, elos = 0;
    const bool summaries = query(db, "SELECT count(*) FROM games", count) &&
        query(db, "SELECT count(*) FROM players", players) &&
        query(db, "SELECT count(*) FROM events", events) &&
        query(db, "SELECT count(*) FROM games WHERE played_on IN ('2024-01-01','2023-12-31')", dates) &&
        query(db, "SELECT count(*) FROM games WHERE white_elo=2100 AND black_elo=2000", elos);
    check("metadata, indexed players/events and normalized dates persist", summaries && count == 2 && players == 2 &&
          events == 2 && dates == 2 && elos == 1,
          "games=" + std::to_string(count) + " players=" + std::to_string(players) +
          " events=" + std::to_string(events) + " dates=" + std::to_string(dates) +
          " elos=" + std::to_string(elos));
    check("imported records pass SQLite integrity checking", !db.verifyIntegrity());

    const auto encodedPath = temporary.path() / "encoding.pgn";
    const std::string withBom = "\xEF\xBB\xBF" + std::string(kFirstGame) + "\n" + invalid;
    check("UTF-8 BOM fixture is written", writeFile(encodedPath, withBom));
    const auto utf8 = db.importPgnFile(encodedPath, {});
    check("UTF-8 BOM is skipped with physical file offsets preserved", !utf8.fatalError &&
          utf8.gamesSeen == 2 && utf8.duplicates == 1 && utf8.gamesRejected == 1 && utf8.errors.size() == 1 &&
          utf8.errors.front().byteOffset == withBom.find("NotAMove"));
    check("UTF-16 BOM fixture is written", writeFile(encodedPath, std::string_view("\xFF\xFE[\0", 4)));
    const auto utf16 = db.importPgnFile(encodedPath, {});
    check("unsupported UTF-16 is rejected before any batch is written",
          utf16.fatalError && utf16.fatalError->message.find("UTF-16") != std::string::npos && utf16.gamesSeen == 0);

    const auto annotatedPath = temporary.path() / "annotated.pgn";
    const auto annotatedDbPath = temporary.path() / "annotated.sqlite";
    const std::string annotated = "[Event \"Annotated\"]\n[Result \"*\"]\n\n1. e4 {King pawn} (1. d4 d5) e5 *\n";
    Database annotatedDb;
    auto annotatedOpen = annotatedDb.open(annotatedDbPath);
    const bool annotatedWritten = writeFile(annotatedPath, annotated);
    const auto annotatedReport = !annotatedOpen && annotatedWritten
        ? annotatedDb.importPgnFile(annotatedPath, PgnImportOptions{}) : zelyrachess::database::PgnImportReport{};
    std::int64_t preservedAnnotations = 0;
    const bool annotationsQueried = query(annotatedDb,
        "SELECT count(*) FROM games WHERE pgn LIKE '%King pawn%' AND pgn LIKE '%1. d4 d5 %'", preservedAnnotations);
    check("comments and nested variations survive canonical import",
          !annotatedOpen && annotatedWritten && !annotatedReport.fatalError && annotatedReport.gamesImported == 1 &&
          annotationsQueried && preservedAnnotations == 1,
          annotatedReport.fatalError ? annotatedReport.fatalError->message :
              (annotatedReport.errors.empty() ? "seen=" + std::to_string(annotatedReport.gamesSeen) +
                                               " imported=" + std::to_string(annotatedReport.gamesImported) +
                                               " rejected=" + std::to_string(annotatedReport.gamesRejected) +
                                               " matches=" + std::to_string(preservedAnnotations)
                                              : annotatedReport.errors.front().message));

    const auto collisionDbPath = temporary.path() / "collision.sqlite";
    const auto collisionPgnPath = temporary.path() / "collision.pgn";
    const std::string_view collisionInput = "[Event \"Collision\"]\n[Result \"*\"]\n\n*\n";
    const auto parsedCollision = zelyrachess::notation::parsePgn(collisionInput);
    auto canonicalCollision = parsedCollision.game;
    if (canonicalCollision) {
        std::sort(canonicalCollision->tags.begin(), canonicalCollision->tags.end(),
                  [](const auto& a, const auto& b) { return a.name < b.name; });
    }
    const auto canonicalText = canonicalCollision ? zelyrachess::notation::formatPgn(*canonicalCollision) : std::nullopt;
    Database collisionDb;
    auto collisionOpen = collisionDb.open(collisionDbPath);
    const auto digest = canonicalText ? hash(*canonicalText) : std::string{};
    const std::string seedSql = "INSERT INTO games(result,pgn,source_sha256) VALUES ('*','different canonical content','" + digest + "')";
    auto seed = !collisionOpen && !digest.empty() ? collisionDb.executeSql(seedSql) : collisionOpen;
    const bool collisionWritten = !seed && writeFile(collisionPgnPath, collisionInput);
    const auto collisionReport = collisionWritten
        ? collisionDb.importPgnFile(collisionPgnPath, PgnImportOptions{}) : zelyrachess::database::PgnImportReport{};
    std::int64_t collisionRows = 0, nullFingerprints = 0;
    const bool collisionStored = query(collisionDb, "SELECT count(*) FROM games", collisionRows) &&
        query(collisionDb, "SELECT count(*) FROM games WHERE source_sha256 IS NULL", nullFingerprints);
    check("fingerprint collision is verified and retained without dedup hash",
          collisionWritten && !collisionReport.fatalError && collisionReport.gamesImported == 1 &&
          collisionReport.fingerprintCollisions == 1 && collisionStored && collisionRows == 2 && nullFingerprints == 1,
          seed ? seed->message : "collision was discarded or indexed as a duplicate");
    const auto collisionRepeat = collisionDb.importPgnFile(collisionPgnPath, PgnImportOptions{});
    std::int64_t afterCollisionRepeat = 0;
    check("a previously retained collision is deduplicated by exact canonical content",
          !collisionRepeat.fatalError && collisionRepeat.duplicates == 1 &&
          query(collisionDb, "SELECT count(*) FROM games", afterCollisionRepeat) && afterCollisionRepeat == 2);

    const auto largePath = temporary.path() / "many-games.pgn";
    std::string manyGames;
    for (int i = 0; i < 1500; ++i) {
        manyGames += "[Event \"Event " + std::to_string(i) + "\"]\n[White \"Player A\"]\n[Black \"Player B\"]\n[Result \"*\"]\n\n1. e4 e5 *\n\n";
    }
    const auto largeDbPath = temporary.path() / "large.sqlite";
    const bool largeWritten = writeFile(largePath, manyGames);
    Database largeDb;
    auto largeOpen = largeDb.open(largeDbPath);
    const auto largeReport = largeWritten && !largeOpen
        ? largeDb.importPgnFile(largePath, PgnImportOptions{500, 10, 4096, {}, {}, 0, false, {}})
        : zelyrachess::database::PgnImportReport{};
    std::int64_t largeCount = 0;
    check("large file is streamed with bounded per-game buffering and batches",
          largeWritten && !largeOpen && !largeReport.fatalError && largeReport.gamesSeen == 1500 &&
          largeReport.gamesImported == 1500 && largeReport.maximumBufferedGameBytes <= 4096 &&
          largeReport.maximumBufferedGameBytes < manyGames.size() && query(largeDb, "SELECT count(*) FROM games", largeCount) &&
          largeCount == 1500,
          largeReport.fatalError ? largeReport.fatalError->message : "large import counts or memory bound differ");

    const auto cancelPath = temporary.path() / "cancel.pgn";
    const auto cancelDbPath = temporary.path() / "cancel.sqlite";
    check("cancellation fixture is written", writeFile(cancelPath, manyGames.substr(0, manyGames.find("[Event \"Event 3\"]")) +
          manyGames.substr(manyGames.find("[Event \"Event 3\"]"))));
    Database cancelDb;
    auto cancelOpen = cancelDb.open(cancelDbPath);
    PgnImportOptions cancelOptions;
    cancelOptions.batchSize = 2;
    cancelOptions.shouldCancel = [](std::size_t gamesSeen) { return gamesSeen >= 3; };
    const auto cancelled = cancelOpen ? zelyrachess::database::PgnImportReport{}
                                      : cancelDb.importPgnFile(cancelPath, cancelOptions);
    std::int64_t committedBeforeCancel = 0;
    check("cancellation rolls back the active batch and retains earlier batches",
          !cancelOpen && cancelled.cancelled && cancelled.gamesImported == 2 &&
          query(cancelDb, "SELECT count(*) FROM games", committedBeforeCancel) && committedBeforeCancel == 2);

    Database resumable;
    const auto resumeDbPath = temporary.path() / "resume.sqlite";
    check("resumable import opens an empty collection", !resumable.open(resumeDbPath));
    cancelOptions.resume = true;
    const auto interrupted = resumable.importPgnFile(cancelPath, cancelOptions);
    check("the committed byte position is stored alongside the durable games",
          !interrupted.fatalError && interrupted.cancelled && interrupted.gamesImported == 2 &&
          interrupted.committedBytes > 0 &&
          query(resumable, "SELECT count(*) FROM pgn_import_progress WHERE processed_games=2 AND completed=0", count) &&
          count == 1);
    resumable.close();
    check("the interrupted collection reopens", !resumable.open(resumeDbPath));
    cancelOptions.shouldCancel = {};
    const auto resumed = resumable.importPgnFile(cancelPath, cancelOptions);
    check("reopened import starts at the durable boundary and skips committed records",
          !resumed.fatalError && !resumed.cancelled && resumed.resumedGames == 2 &&
          resumed.gamesSeen > 0 && resumed.duplicates == 0 &&
          resumed.committedBytes == std::filesystem::file_size(cancelPath));
    const auto repeated = resumable.importPgnFile(cancelPath, cancelOptions);
    check("an unchanged completed source does not import twice",
          !repeated.fatalError && repeated.gamesSeen == 0 && repeated.resumedGames == 2 + resumed.gamesSeen);

    const auto revisedPath = temporary.path() / "new-san.pgn";
    const std::string revisedPgn = "[Event \"Valid\"]\n\n1. e4 *\n\n[Event \"Long SAN\"]\n\n1. Ng1f3 *\n";
    Database revised;
    check("prepare an import that was completed by the old parser",
          writeFile(revisedPath, revisedPgn) && !revised.open(temporary.path() / "revised.sqlite"));
    PgnImportOptions revisedOptions;
    revisedOptions.resume = true;
    revisedOptions.maximumGames = 1;
    const auto firstOnly = revised.importPgnFile(revisedPath, revisedOptions);
    check("record the old parser checkpoint with the second game omitted", firstOnly.gamesImported == 1 &&
          !revised.executeSql("UPDATE pgn_import_progress SET record_limit=0,next_offset=source_size,processed_games=2,parser_revision=1"));
    revisedOptions.maximumGames = 0;
    const auto recovered = revised.importPgnFile(revisedPath, revisedOptions);
    check("import recovers old rejections without duplicating stored games",
          !recovered.fatalError && recovered.gamesImported == 1 && recovered.duplicates == 1 && recovered.gamesRejected == 0);
    check("the new checkpoint is reusable", revised.importPgnFile(revisedPath, revisedOptions).resumedGames == 2);

    const auto longLinePath = temporary.path() / "long-line.pgn";
    const auto longLineDbPath = temporary.path() / "long-line.sqlite";
    const bool longLineWritten = writeFile(longLinePath, std::string(1024U * 1024U, 'x'));
    Database longLineDb;
    auto longLineOpen = longLineDb.open(longLineDbPath);
    std::size_t cancellationPolls = 0;
    PgnImportOptions longLineOptions;
    longLineOptions.maximumGameBytes = 128;
    longLineOptions.shouldCancel = [&](std::size_t) { return ++cancellationPolls >= 3; };
    const auto longLineReport = !longLineOpen && longLineWritten
        ? longLineDb.importPgnFile(longLinePath, longLineOptions) : zelyrachess::database::PgnImportReport{};
    check("cancellation is polled while draining an oversized single line",
          !longLineOpen && longLineWritten && longLineReport.cancelled && cancellationPolls >= 3);

    const auto bufferedPath = temporary.path() / "buffered.pgn";
    std::string firstGame = "[Event \"Crosses a read block\"]\r\n\r\n1. e4 {";
    firstGame.append(64U * 1024U, 'x');
    firstGame += "} *\r\n";
    const std::string invalidGame = "[Event \"Invalid\"]\r\n\r\n1. invalid *\r\n";
    const std::string lastGame = "[Event \"No newline\"]\r\n\r\n1. d4 *";
    const auto invalidOffset = zelyrachess::notation::parsePgn(invalidGame).error;
    const bool bufferedWritten = writeFile(bufferedPath, firstGame + invalidGame + lastGame);
    Database bufferedDb;
    const auto bufferedOpen = bufferedDb.open(temporary.path() / "buffered.sqlite");
    const auto bufferedReport = !bufferedOpen && bufferedWritten
        ? bufferedDb.importPgnFile(bufferedPath, {}) : zelyrachess::database::PgnImportReport{};
    std::int64_t pendingIndex = -1;
    check("block reader preserves CRLF, error byte offsets and a final line without a newline",
          !bufferedOpen && bufferedWritten && invalidOffset && !bufferedReport.fatalError &&
          bufferedReport.gamesSeen == 3 && bufferedReport.gamesImported == 2 && bufferedReport.errors.size() == 1 &&
          bufferedReport.errors.front().byteOffset == firstGame.size() + invalidOffset->byteOffset &&
          query(bufferedDb, "SELECT count(*) FROM pending_position_index", pendingIndex) && pendingIndex == 0);

    Database sampleDb;
    const auto sampleOpen = sampleDb.open(temporary.path() / "sample.sqlite");
    PgnImportOptions sampleOptions;
    sampleOptions.maximumGames = 2;
    const auto sample = !sampleOpen && bufferedWritten ? sampleDb.importPgnFile(bufferedPath, sampleOptions)
                                                      : zelyrachess::database::PgnImportReport{};
    check("a bounded sample commits only the requested source records", !sampleOpen && bufferedWritten &&
          !sample.fatalError && !sample.cancelled && sample.gamesSeen == 2 && sample.gamesImported == 1 && sample.gamesRejected == 1);

    const auto oversizedPath = temporary.path() / "oversized.pgn";
    const auto oversizedDbPath = temporary.path() / "oversized.sqlite";
    const std::string oversized = "[Event \"Too large\"]\n[Result \"*\"]\n\n1. e4 {" +
        std::string(80, 'a') + "\n" + std::string(80, 'b') + "}\n\n[Result \"*\"]\n\n*\n";
    const bool oversizedWritten = writeFile(oversizedPath, oversized);
    Database oversizedDb;
    auto oversizedOpen = oversizedDb.open(oversizedDbPath);
    PgnImportOptions smallGameLimit;
    smallGameLimit.maximumGameBytes = 128;
    const auto oversizedReport = !oversizedOpen && oversizedWritten
        ? oversizedDb.importPgnFile(oversizedPath, smallGameLimit) : zelyrachess::database::PgnImportReport{};
    check("an oversized game is rejected while the following game still imports",
          !oversizedOpen && oversizedWritten && !oversizedReport.fatalError && oversizedReport.gamesSeen == 2 &&
          oversizedReport.gamesRejected == 1 && oversizedReport.gamesImported == 1);

    const auto fatalPath = temporary.path() / "fatal.pgn";
    const auto fatalDbPath = temporary.path() / "fatal.sqlite";
    const bool fatalFixture = writeFile(fatalPath, std::string(kFirstGame) + "\n" + second);
    Database fatalDb;
    auto fatalOpen = fatalDb.open(fatalDbPath);
    auto trigger = !fatalOpen ? fatalDb.executeSql(
        "CREATE TRIGGER reject_test_games BEFORE INSERT ON games BEGIN SELECT RAISE(ABORT,'test failure'); END") : fatalOpen;
    PgnImportOptions fatalOptions;
    fatalOptions.batchSize = 2;
    const auto fatalReport = !fatalFixture || trigger ? zelyrachess::database::PgnImportReport{}
        : fatalDb.importPgnFile(fatalPath, fatalOptions);
    std::int64_t fatalRows = -1;
    const bool fatalQueried = query(fatalDb, "SELECT count(*) FROM games", fatalRows);
    check("database failure rolls back the whole active import batch",
          fatalFixture && !trigger && fatalReport.fatalError && fatalReport.gamesImported == 0 &&
          fatalQueried && fatalRows == 0,
          fatalReport.fatalError ? fatalReport.fatalError->message : "batch was not rolled back");

    const auto cappedErrorsPath = temporary.path() / "error-cap.pgn";
    const auto cappedErrorsDbPath = temporary.path() / "error-cap.sqlite";
    const std::string twoErrors = "[Event \"Invalid move\"]\n[Result \"*\"]\n\n1. e4 Bogus *\n\n"
        "[Event \"Missing result\"]\n\n1. e4\n";
    const bool cappedFileWritten = writeFile(cappedErrorsPath, twoErrors);
    Database cappedDb;
    auto cappedOpen = cappedDb.open(cappedErrorsDbPath);
    PgnImportOptions cappedOptions;
    cappedOptions.maxErrorEntries = 1;
    const auto cappedReport = !cappedOpen && cappedFileWritten
        ? cappedDb.importPgnFile(cappedErrorsPath, cappedOptions) : zelyrachess::database::PgnImportReport{};
    check("invalid games continue and the error report stays within its cap",
          !cappedOpen && cappedFileWritten && !cappedReport.fatalError && cappedReport.gamesSeen == 2 &&
          cappedReport.gamesRejected == 2 && cappedReport.errors.size() == 1 && cappedReport.omittedErrors == 1);

    const auto callbackDbPath = temporary.path() / "callback.sqlite";
    Database callbackDb;
    auto callbackOpen = callbackDb.open(callbackDbPath);
    PgnImportOptions callbackOptions;
    callbackOptions.shouldCancel = [](std::size_t) -> bool { throw std::runtime_error("test callback"); };
    const auto callbackReport = callbackOpen ? zelyrachess::database::PgnImportReport{}
        : callbackDb.importPgnFile(importPath, callbackOptions);
    check("a throwing cancellation callback is contained as a fatal import error",
          !callbackOpen && callbackReport.fatalError && !callbackReport.cancelled);

    return failures == 0 ? 0 : 1;
}
