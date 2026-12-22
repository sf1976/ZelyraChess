#include "core/chess/position.h"
#include "core/notation/pgn.h"
#include "database/database.h"
#include "database/database_maintenance.h"
#include "database/game_search.h"
#include "database/pgn_import.h"
#include "database/position_search.h"

#include <sqlite3.h>

#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <unistd.h>
#include <vector>

namespace {

struct RssSample {
    std::uint64_t vmRssKiB = 0;
    std::uint64_t vmHwmKiB = 0;
};

RssSample readProcStatusRss() {
    RssSample sample;
    std::ifstream in("/proc/self/status");
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            std::istringstream iss(line.substr(6));
            iss >> sample.vmRssKiB;
        } else if (line.rfind("VmHWM:", 0) == 0) {
            std::istringstream iss(line.substr(6));
            iss >> sample.vmHwmKiB;
        }
    }
    return sample;
}

class ContinuousRssMonitor final {
public:
    ContinuousRssMonitor() {
        const auto init = readProcStatusRss();
        peakRssKiB_.store(init.vmRssKiB);
        worker_ = std::thread([this] {
            while (!stop_.load(std::memory_order_relaxed)) {
                const auto s = readProcStatusRss();
                std::uint64_t cur = peakRssKiB_.load(std::memory_order_relaxed);
                while (s.vmRssKiB > cur && !peakRssKiB_.compare_exchange_weak(cur, s.vmRssKiB)) {}
                std::this_thread::sleep_for(std::chrono::milliseconds(15));
            }
        });
    }
    ~ContinuousRssMonitor() { stop(); }

    void resetWindow() {
        const auto now = readProcStatusRss();
        peakRssKiB_.store(now.vmRssKiB);
    }

    [[nodiscard]] double peakWindowMiB() const {
        return static_cast<double>(peakRssKiB_.load()) / 1024.0;
    }

    [[nodiscard]] double processHwmMiB() const {
        return static_cast<double>(readProcStatusRss().vmHwmKiB) / 1024.0;
    }

    void stop() {
        if (!stop_.exchange(true)) {
            if (worker_.joinable()) worker_.join();
        }
    }

private:
    std::atomic_bool stop_{false};
    std::atomic<std::uint64_t> peakRssKiB_{0};
    std::thread worker_;
};

struct Stats {
    double medianMs = 0.0;
    double p95Ms = 0.0;
    double minMs = 0.0;
    double maxMs = 0.0;
};

Stats summarize(std::vector<double> samplesMs) {
    if (samplesMs.empty()) return {};
    std::sort(samplesMs.begin(), samplesMs.end());
    const std::size_t n = samplesMs.size();
    const std::size_t p95Idx = std::min(n - 1, static_cast<std::size_t>(std::ceil(0.95 * static_cast<double>(n))) - 1);
    return {
        samplesMs[n / 2],
        samplesMs[p95Idx],
        samplesMs.front(),
        samplesMs.back()
    };
}

class TempDir final {
public:
    TempDir() {
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-v3-bench-" + std::to_string(static_cast<long long>(::getpid())));
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    [[nodiscard]] const std::filesystem::path& path() const { return path_; }
private:
    std::filesystem::path path_;
};

struct OpeningTemplate {
    const char* eco;
    const char* moves;
};

constexpr OpeningTemplate kOpenings[] = {
    {"C65", "1. e4 e5 2. Nf3 Nc6 3. Bb5 Nf6 4. O-O Be7 5. Re1 d6"},
    {"B20", "1. e4 c5 2. Nf3 d6 3. d4 cxd4 4. Nxd4 Nf6 5. Nc3 a6"},
    {"D30", "1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5 Be7 5. e3 O-O"},
    {"C00", "1. e4 e6 2. d4 d5 3. Nc3 Bb4 4. e5 c5 5. a3 Bxc3+"},
    {"B12", "1. e4 c6 2. d4 d5 3. e5 Bf5 4. Nf3 e6 5. Be2 Nd7"},
    {"E60", "1. d4 Nf6 2. c4 g6 3. Nc3 Bg7 4. e4 d6 5. Nf3 O-O"},
    {"A20", "1. c4 e5 2. Nc3 Nf6 3. g3 d5 4. cxd5 Nxd5 5. Bg2 Nb6"},
    {"C50", "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6"},
};

constexpr const char* kResults[] = {"1-0", "0-1", "1/2-1/2", "*"};

bool writeCorpusPgn(const std::filesystem::path& path, std::size_t games, std::size_t idOffset = 0) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    std::string buf;
    buf.reserve(65536);
    for (std::size_t i = 0; i < games; ++i) {
        const std::size_t gid = i + idOffset;
        const auto& op = kOpenings[gid % 8];
        const char* res = kResults[gid % 4];
        const int year = 2000 + static_cast<int>(gid % 26);
        const int month = 1 + static_cast<int>((gid / 26) % 12);
        const int day = 1 + static_cast<int>((gid / 312) % 28);
        const int wElo = 1800 + static_cast<int>((gid * 7) % 900);
        const int bElo = 1800 + static_cast<int>((gid * 13) % 900);
        const std::size_t wPlayer = gid % 500;
        const std::size_t bPlayer = (gid * 3 + 17) % 500;

        buf.append("[Event \"Open Tournament ");
        buf.append(std::to_string(gid / 50));
        buf.append("\"]\n[Site \"BenchmarkCity\"]\n[Date \"");
        buf.append(std::to_string(year));
        buf.push_back('.');
        if (month < 10) buf.push_back('0');
        buf.append(std::to_string(month));
        buf.push_back('.');
        if (day < 10) buf.push_back('0');
        buf.append(std::to_string(day));
        buf.append("\"]\n[Round \"");
        buf.append(std::to_string(1 + (gid % 9)));
        buf.append("\"]\n[White \"Player_");
        buf.append(std::to_string(wPlayer));
        buf.append("\"]\n[Black \"Player_");
        buf.append(std::to_string(bPlayer));
        buf.append("\"]\n[WhiteElo \"");
        buf.append(std::to_string(wElo));
        buf.append("\"]\n[BlackElo \"");
        buf.append(std::to_string(bElo));
        buf.append("\"]\n[ECO \"");
        buf.append(op.eco);
        buf.append("\"]\n[Result \"");
        buf.append(res);
        buf.append("\"]\n\n");
        buf.append(op.moves);
        buf.push_back(' ');
        buf.append(res);
        buf.append("\n\n");

        if (buf.size() >= 60000) {
            out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
            buf.clear();
        }
    }
    if (!buf.empty()) out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
    out.close();
    return out.good();
}

// Compact 2-byte binary move encoding prototype for Architecture C comparison (3.0.1)
struct CompactMoveBlock {
    std::vector<std::uint16_t> moves; // from:6 | to:6 | promo:4
    static std::uint16_t encode(const zelyrachess::chess::Move& m) {
        std::uint16_t promo = 0;
        switch (m.promotion) {
            case 'n': promo = 1; break;
            case 'b': promo = 2; break;
            case 'r': promo = 3; break;
            case 'q': promo = 4; break;
            default: promo = 0; break;
        }
        return static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(m.from & 0x3f) << 10) |
            (static_cast<std::uint16_t>(m.to & 0x3f) << 4) |
            (promo & 0x0f));
    }
};

double runSqlCount(sqlite3* db, const char* sql, std::int64_t& outCount) {
    const auto t0 = std::chrono::steady_clock::now();
    sqlite3_stmt* stmt = nullptr;
    outCount = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            outCount = sqlite3_column_int64(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

double runSqlRows(sqlite3* db, const char* sql, std::size_t& outRows) {
    const auto t0 = std::chrono::steady_clock::now();
    sqlite3_stmt* stmt = nullptr;
    outRows = 0;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            ++outRows;
        }
        sqlite3_finalize(stmt);
    }
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

} // namespace

int main(int argc, char** argv) {
    std::size_t games = 100'000;
    std::size_t runs = 5;
    bool runAb = true;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--games" && i + 1 < argc) {
            const std::string val(argv[++i]);
            std::from_chars(val.data(), val.data() + val.size(), games);
        } else if (arg == "--runs" && i + 1 < argc) {
            const std::string val(argv[++i]);
            std::from_chars(val.data(), val.data() + val.size(), runs);
        } else if (arg == "--no-ab") {
            runAb = false;
        }
    }
    if (games == 0 || games > 100'000'000) {
        std::cerr << "--games must be between 1 and 100000000\n";
        return 2;
    }
    if (runs < 5) runs = 5;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== ZelyraChess v3.0 Reference Benchmark Suite ===\n";
    std::cout << "SQLite version: " << sqlite3_libversion() << "\n";
    std::cout << "Dataset: " << games << " multi-opening 10-ply games | Repetitions: " << runs << "\n\n";

    TempDir tmp;
    ContinuousRssMonitor rss;

    const auto pgnPath = tmp.path() / "corpus.pgn";
    const auto mergePgnPath = tmp.path() / "merge_delta.pgn";
    if (!writeCorpusPgn(pgnPath, games, 0) || !writeCorpusPgn(mergePgnPath, std::min<std::size_t>(games, 1000), games + 10000)) {
        std::cerr << "Failed to write benchmark PGN corpus\n";
        return 1;
    }
    const auto pgnBytes = std::filesystem::file_size(pgnPath);
    std::cout << "Generated PGN corpus: " << pgnBytes << " bytes (" << (static_cast<double>(pgnBytes) / (1024.0 * 1024.0)) << " MiB)\n";

    // 1. PGN Import + Position Index Rebuild (5 independent runs on fresh DBs)
    std::vector<double> importMs;
    std::vector<double> indexMs;
    std::filesystem::path mainDbPath = tmp.path() / "main_ref.sqlite";
    std::uint64_t finalDbBytes = 0;

    for (std::size_t r = 0; r < runs; ++r) {
        const auto dbPath = (r + 1 == runs) ? mainDbPath : (tmp.path() / ("imp_" + std::to_string(r) + ".sqlite"));
        std::error_code ec;
        std::filesystem::remove(dbPath, ec);
        zelyrachess::database::Database db;
        if (const auto err = db.open(dbPath)) {
            std::cerr << "open failed: " << err->message << "\n";
            return 1;
        }
        zelyrachess::database::PgnImportOptions opts;
        opts.batchSize = 500;
        const auto t0 = std::chrono::steady_clock::now();
        const auto rep = db.importPgnFile(pgnPath, opts);
        const auto t1 = std::chrono::steady_clock::now();
        if (rep.fatalError || rep.gamesImported != games) {
            std::cerr << "import failed\n";
            return 1;
        }
        importMs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());

        // Position index rebuild (index first min(games, 20000) or full for <=100k)
        const auto ti0 = std::chrono::steady_clock::now();
        zelyrachess::database::PositionIndexOptions idxOpts;
        idxOpts.batchSize = 500;
        const auto idxRep = db.rebuildPositionIndex(idxOpts);
        const auto ti1 = std::chrono::steady_clock::now();
        if (idxRep.error) {
            std::cerr << "position index failed: " << idxRep.error->message << "\n";
            return 1;
        }
        indexMs.push_back(std::chrono::duration<double, std::milli>(ti1 - ti0).count());

        if (r + 1 == runs) {
            finalDbBytes = std::filesystem::file_size(dbPath);
        }
        db.close();
        if (r + 1 < runs) std::filesystem::remove(dbPath, ec);
    }

    const auto impStats = summarize(importMs);
    const auto idxStats = summarize(indexMs);
    std::cout << "[Import]        median=" << impStats.medianMs << " ms (" << (static_cast<double>(games) * 1000.0 / impStats.medianMs)
              << " games/s) | p95=" << impStats.p95Ms << " ms | DB=" << (static_cast<double>(finalDbBytes) / (1024.0 * 1024.0))
              << " MiB | PeakRSS=" << rss.processHwmMiB() << " MiB\n";
    std::cout << "[PositionIndex] median=" << idxStats.medianMs << " ms (" << (static_cast<double>(games) * 1000.0 / idxStats.medianMs)
              << " games/s) | p95=" << idxStats.p95Ms << " ms | PeakRSS=" << rss.processHwmMiB() << " MiB\n";

    // Helper for cold (fresh handle + shrink_memory) vs warm query measurements
    auto measureQuery = [&](const char* label, auto&& fn) {
        std::vector<double> coldSamples;
        std::vector<double> warmSamples;
        std::int64_t lastCount = 0;

        for (std::size_t r = 0; r < runs; ++r) {
            zelyrachess::database::Database coldDb;
            if (coldDb.openReadOnly(mainDbPath)) return;
            (void)coldDb.executeSql("PRAGMA shrink_memory");
            const auto t0 = std::chrono::steady_clock::now();
            lastCount = fn(coldDb);
            const auto t1 = std::chrono::steady_clock::now();
            coldSamples.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }

        zelyrachess::database::Database warmDb;
        if (warmDb.openReadOnly(mainDbPath)) return;
        (void)fn(warmDb); // warm-up pass
        for (std::size_t r = 0; r < runs; ++r) {
            const auto t0 = std::chrono::steady_clock::now();
            lastCount = fn(warmDb);
            const auto t1 = std::chrono::steady_clock::now();
            warmSamples.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }

        const auto cs = summarize(coldSamples);
        const auto ws = summarize(warmSamples);
        std::cout << "[" << label << "] matches=" << lastCount
                  << " | COLD median=" << cs.medianMs << " ms p95=" << cs.p95Ms << " ms"
                  << " | WARM median=" << ws.medianMs << " ms p95=" << ws.p95Ms << " ms\n";
    };

    measureQuery("SearchEventSelective", [](const zelyrachess::database::Database& db) {
        zelyrachess::database::GameSearchOptions opt;
        opt.eventName = "Open Tournament 10";
        return db.searchGames(opt).totalMatches;
    });

    measureQuery("SearchPlayerExact", [](const zelyrachess::database::Database& db) {
        zelyrachess::database::GameSearchOptions opt;
        opt.playerName = "Player_42";
        return db.searchGames(opt).totalMatches;
    });

    measureQuery("SearchEcoDateElo", [](const zelyrachess::database::Database& db) {
        zelyrachess::database::GameSearchOptions opt;
        opt.eco = "C65";
        opt.dateFrom = "2010-01-01";
        opt.dateTo = "2020-12-31";
        opt.minimumElo = 2200;
        return db.searchGames(opt).totalMatches;
    });

    measureQuery("SearchExactPosition", [](const zelyrachess::database::Database& db) {
        zelyrachess::database::PositionSearchOptions opt;
        opt.fen = "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3";
        return db.searchPosition(opt).totalMatches;
    });

    measureQuery("SearchMaterialExact", [](const zelyrachess::database::Database& db) {
        zelyrachess::database::MaterialSearchOptions opt;
        // Material after 1. e4 c5 2. Nf3 d6 3. d4 cxd4 4. Nxd4 (one fewer pawn each)
        opt.minimum[0] = 7; opt.maximum[0] = 7; // black pawns
        opt.minimum[6] = 7; opt.maximum[6] = 7; // white pawns
        return db.searchMaterial(opt).totalMatches;
    });

    measureQuery("DatabaseStatistics", [](const zelyrachess::database::Database& db) {
        return zelyrachess::database::computeDatabaseStatistics(db).stats.activeGames;
    });

    // Move sequence scan on bounded result (limit = 25)
    measureQuery("SearchMoveSequenceL25", [](const zelyrachess::database::Database& db) {
        zelyrachess::database::PgnPatternOptions opt;
        opt.kind = zelyrachess::database::PgnPatternKind::Moves;
        opt.moves = {"e2e4", "e7e5", "g1f3", "b8c6", "f1b5"};
        opt.limit = 25;
        std::atomic_bool stop{false};
        return static_cast<std::int64_t>(zelyrachess::database::searchPgnPatterns(db, opt, stop).matches.size());
    });

    // PGN Export benchmark (export selective subset of 5,000 games via ECO C65, 5 runs)
    {
        std::vector<double> exportMs;
        std::size_t exportedGames = 0;
        zelyrachess::database::Database db;
        (void)db.open(mainDbPath);
        for (std::size_t r = 0; r < runs; ++r) {
            const auto outPgn = tmp.path() / ("export_" + std::to_string(r) + ".pgn");
            zelyrachess::database::GameSearchOptions filter;
            filter.eco = "C65";
            zelyrachess::database::PgnExportOptions expOpts;
            const auto t0 = std::chrono::steady_clock::now();
            const auto rep = db.exportPgnFile(outPgn, filter, expOpts);
            const auto t1 = std::chrono::steady_clock::now();
            exportedGames = rep.gamesWritten;
            exportMs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            std::error_code ec;
            std::filesystem::remove(outPgn, ec);
        }
        const auto es = summarize(exportMs);
        std::cout << "[PgnExportEcoC65] games=" << exportedGames
                  << " | median=" << es.medianMs << " ms | p95=" << es.p95Ms << " ms\n";
    }

    // Database Merge benchmark (merge 1,000 new games into target DB, 5 runs)
    {
        const auto srcDbPath = tmp.path() / "merge_src.sqlite";
        zelyrachess::database::Database srcDb;
        (void)srcDb.open(srcDbPath);
        zelyrachess::database::PgnImportOptions iopts;
        (void)srcDb.importPgnFile(mergePgnPath, iopts);

        std::vector<double> mergeMs;
        for (std::size_t r = 0; r < runs; ++r) {
            const auto dstCopy = tmp.path() / ("merge_dst_" + std::to_string(r) + ".sqlite");
            std::filesystem::copy_file(mainDbPath, dstCopy, std::filesystem::copy_options::overwrite_existing);
            zelyrachess::database::Database dstDb;
            (void)dstDb.open(dstCopy);
            const auto t0 = std::chrono::steady_clock::now();
            const auto mrep = zelyrachess::database::mergeDatabase(srcDb, dstDb, true);
            const auto t1 = std::chrono::steady_clock::now();
            if (mrep.error) {
                std::cerr << "merge failed: " << mrep.error->message << "\n";
                return 1;
            }
            mergeMs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            dstDb.close();
            std::error_code ec;
            std::filesystem::remove(dstCopy, ec);
        }
        const auto ms = summarize(mergeMs);
        std::cout << "[Merge1000IntoMain] median=" << ms.medianMs << " ms | p95=" << ms.p95Ms << " ms\n";
    }

    // 3.0.1 Controlled paired A/B/C Storage & Index Architecture Comparison
    if (runAb) {
        std::cout << "\n=== 3.0.1 Controlled Paired A/B/C Storage & Index Comparison ===\n";
        const auto dbA = tmp.path() / "ab_baseline.sqlite";
        const auto dbB = tmp.path() / "ab_optimized.sqlite";
        std::filesystem::copy_file(mainDbPath, dbA, std::filesystem::copy_options::overwrite_existing);
        std::filesystem::copy_file(mainDbPath, dbB, std::filesystem::copy_options::overwrite_existing);

        sqlite3* hA = nullptr;
        sqlite3* hB = nullptr;
        sqlite3_open(dbA.c_str(), &hA);
        sqlite3_open(dbB.c_str(), &hB);
        sqlite3_exec(hA, "PRAGMA journal_mode=DELETE; PRAGMA synchronous=FULL; PRAGMA cache_size=-2000; PRAGMA mmap_size=0; PRAGMA temp_store=DEFAULT;", nullptr, nullptr, nullptr);
        sqlite3_exec(hB, "PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL; PRAGMA cache_size=-65536; PRAGMA mmap_size=268435456; PRAGMA temp_store=MEMORY;", nullptr, nullptr, nullptr);

        // Paired alternating A/B query: paged ECO+Date join (direct vs AS MATERIALIZED ID page)
        const char* sqlDirect =
            "SELECT g.id, pw.name, pb.name, e.name, g.played_on, g.result "
            "FROM games g "
            "JOIN players pw ON pw.id = g.white_player_id "
            "JOIN players pb ON pb.id = g.black_player_id "
            "LEFT JOIN events e ON e.id = g.event_id "
            "WHERE g.deleted_at IS NULL AND g.eco = 'C65' "
            "ORDER BY g.played_on DESC, g.id DESC LIMIT 100 OFFSET 2000";

        const char* sqlMaterialized =
            "WITH page AS MATERIALIZED ("
            "  SELECT id FROM games WHERE deleted_at IS NULL AND eco = 'C65' "
            "  ORDER BY played_on DESC, id DESC LIMIT 100 OFFSET 2000"
            ") "
            "SELECT g.id, pw.name, pb.name, e.name, g.played_on, g.result "
            "FROM page p "
            "JOIN games g ON g.id = p.id "
            "JOIN players pw ON pw.id = g.white_player_id "
            "JOIN players pb ON pb.id = g.black_player_id "
            "LEFT JOIN events e ON e.id = g.event_id "
            "ORDER BY g.played_on DESC, g.id DESC";

        const char* sqlPosCount =
            "SELECT count(DISTINCT game_id) FROM game_positions WHERE position_hash = ("
            "  SELECT position_hash FROM game_positions LIMIT 1 OFFSET 50"
            ")";

        std::vector<double> aPageMs, bPageMs, aPosMs, bPosMs;
        std::size_t rowsA = 0, rowsB = 0;
        std::int64_t cntA = 0, cntB = 0;

        // Warm both once, then run paired alternating iterations
        runSqlRows(hA, sqlDirect, rowsA);
        runSqlRows(hB, sqlMaterialized, rowsB);
        runSqlCount(hA, sqlPosCount, cntA);
        runSqlCount(hB, sqlPosCount, cntB);

        const std::size_t abRuns = std::max<std::size_t>(runs, 15);
        for (std::size_t r = 0; r < abRuns; ++r) {
            if (r % 2 == 0) {
                aPageMs.push_back(runSqlRows(hA, sqlDirect, rowsA));
                bPageMs.push_back(runSqlRows(hB, sqlMaterialized, rowsB));
                aPosMs.push_back(runSqlCount(hA, sqlPosCount, cntA));
                bPosMs.push_back(runSqlCount(hB, sqlPosCount, cntB));
            } else {
                bPageMs.push_back(runSqlRows(hB, sqlMaterialized, rowsB));
                aPageMs.push_back(runSqlRows(hA, sqlDirect, rowsA));
                bPosMs.push_back(runSqlCount(hB, sqlPosCount, cntB));
                aPosMs.push_back(runSqlCount(hA, sqlPosCount, cntA));
            }
        }
        sqlite3_close(hA);
        sqlite3_close(hB);

        const auto sAp = summarize(aPageMs);
        const auto sBp = summarize(bPageMs);
        const auto sApos = summarize(aPosMs);
        const auto sBpos = summarize(bPosMs);
        std::cout << "[AB PagedEcoJoin]  A(Baseline/Direct) median=" << sAp.medianMs << " ms p95=" << sAp.p95Ms
                  << " ms | B(WAL+64M+Mmap+Materialized) median=" << sBp.medianMs << " ms p95=" << sBp.p95Ms
                  << " ms (rows=" << rowsA << "/" << rowsB << ")\n";
        std::cout << "[AB PositionCount] A(Baseline 2M)     median=" << sApos.medianMs << " ms p95=" << sApos.p95Ms
                  << " ms | B(WAL+64M+Mmap)              median=" << sBpos.medianMs << " ms p95=" << sBpos.p95Ms
                  << " ms (cnt=" << cntA << "/" << cntB << ")\n";

        // Architecture C: Compact 2-byte binary move block prototype size & decode benchmark
        std::vector<CompactMoveBlock> blocks;
        blocks.reserve(games);
        std::size_t totalMoveBytes = 0;
        std::array<CompactMoveBlock, 8> templateBlocks;
        for (int k = 0; k < 8; ++k) {
            const std::string samplePgn = std::string("[Event \"T\"]\n[Result \"*\"]\n\n") + kOpenings[k].moves + " *\n";
            const auto parsed = zelyrachess::notation::parsePgn(samplePgn);
            if (parsed && parsed.game) {
                for (const auto& ply : parsed.game->mainline.plies) {
                    templateBlocks[static_cast<std::size_t>(k)].moves.push_back(CompactMoveBlock::encode(ply.move));
                }
            }
        }
        for (std::size_t i = 0; i < games; ++i) {
            blocks.push_back(templateBlocks[i % 8]);
            totalMoveBytes += blocks.back().moves.size() * sizeof(std::uint16_t);
        }
        std::vector<double> scanCMs;
        std::size_t cHits = 0;
        const std::uint16_t targetMove0 = templateBlocks[0].moves.empty() ? 0 : templateBlocks[0].moves[0];
        const std::uint16_t targetMove4 = templateBlocks[0].moves.size() > 4 ? templateBlocks[0].moves[4] : 0;
        for (std::size_t r = 0; r < runs; ++r) {
            const auto t0 = std::chrono::steady_clock::now();
            std::size_t hits = 0;
            for (const auto& b : blocks) {
                if (b.moves.size() > 4 && b.moves[0] == targetMove0 && b.moves[4] == targetMove4) ++hits;
            }
            const auto t1 = std::chrono::steady_clock::now();
            cHits = hits;
            scanCMs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
        const auto sC = summarize(scanCMs);
        std::cout << "[Arch C CompactBin] move_payload=" << (static_cast<double>(totalMoveBytes) / (1024.0 * 1024.0))
                  << " MiB vs SQLite DB=" << (static_cast<double>(finalDbBytes) / (1024.0 * 1024.0))
                  << " MiB (ratio " << (static_cast<double>(finalDbBytes) / std::max<double>(1.0, static_cast<double>(totalMoveBytes)))
                  << "x) | full-corpus 2-move scan median=" << sC.medianMs << " ms p95=" << sC.p95Ms
                  << " ms (hits=" << cHits << ")\n";
    }

    std::cout << "\nProcess peak HWM RSS: " << rss.processHwmMiB() << " MiB\n";
    return 0;
}
