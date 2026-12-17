#include "database/database.h"
#include "database/game_search.h"
#include "database/pgn_import.h"
#include "database/position_search.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

namespace {
class TemporaryDirectory final {
public:
    TemporaryDirectory() {
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-db-search-benchmark-" + std::to_string(static_cast<long long>(::getpid())));
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        std::filesystem::create_directories(path_);
    }
    ~TemporaryDirectory() { std::error_code error; std::filesystem::remove_all(path_, error); }
    const std::filesystem::path& path() const { return path_; }
private:
    std::filesystem::path path_;
};

bool writeFixture(const std::filesystem::path& path, std::size_t gameCount) {
    std::ofstream output(path, std::ios::binary);
    if (!output) return false;
    for (std::size_t i = 0; i < gameCount; ++i) {
        output << "[Event \"Benchmark " << i << "\"]\n"
               << "[White \"Alpha Player\"]\n[Black \"Beta Player\"]\n"
               << "[WhiteElo \"2200\"]\n[BlackElo \"2180\"]\n"
               << "[Date \"2024.01.01\"]\n[Result \"*\"]\n[ECO \"C20\"]\n\n1. e4 e5 *\n\n";
        if (!output) return false;
    }
    output.close();
    return output.good();
}

template<class Query>
bool measure(std::string_view name, Query query, std::int64_t expectedCount, std::size_t iterations = 30) {
    std::vector<double> microseconds;
    microseconds.reserve(iterations);
    for (std::size_t i = 0; i < iterations; ++i) {
        const auto started = std::chrono::steady_clock::now();
        const auto report = query();
        const auto finished = std::chrono::steady_clock::now();
        if (report.error || report.totalMatches != expectedCount) {
            std::cerr << name << ": query failed or returned an unexpected match count\n";
            return false;
        }
        microseconds.push_back(std::chrono::duration<double, std::micro>(finished - started).count());
    }
    std::sort(microseconds.begin(), microseconds.end());
    const auto p95Index = static_cast<std::size_t>(std::ceil(0.95 * static_cast<double>(microseconds.size()))) - 1;
    std::cout << "query=" << name << " iterations=" << iterations
              << " median_microseconds=" << microseconds[microseconds.size() / 2]
              << " p95_microseconds=" << microseconds[p95Index]
              << " matches=" << expectedCount << '\n';
    return true;
}
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: database_search_benchmark <game-count> [iterations]\n";
        return 2;
    }
    std::size_t games = 0;
    const std::string argument = argv[1];
    const auto [end, parseError] = std::from_chars(argument.data(), argument.data() + argument.size(), games);
    if (parseError != std::errc{} || end != argument.data() + argument.size() || games == 0 || games > 10'000'000) {
        std::cerr << "game-count must be between 1 and 10000000\n";
        return 2;
    }
    std::size_t iterations = 30;
    if (argc == 3) {
        const std::string iterationArgument = argv[2];
        const auto [iterationEnd, iterationError] = std::from_chars(
            iterationArgument.data(), iterationArgument.data() + iterationArgument.size(), iterations);
        if (iterationError != std::errc{} || iterationEnd != iterationArgument.data() + iterationArgument.size() ||
            iterations < 5 || iterations > 100) {
            std::cerr << "iterations must be between 5 and 100\n";
            return 2;
        }
    }

    TemporaryDirectory temporary;
    const auto inputPath = temporary.path() / "benchmark.pgn";
    const auto databasePath = temporary.path() / "benchmark.sqlite";
    if (!writeFixture(inputPath, games)) {
        std::cerr << "Could not write benchmark input\n";
        return 1;
    }
    zelyrachess::database::Database database;
    if (const auto error = database.open(databasePath)) {
        std::cerr << error->message << '\n';
        return 1;
    }
    zelyrachess::database::PgnImportOptions importOptions;
    importOptions.batchSize = 500;
    const auto importStarted = std::chrono::steady_clock::now();
    const auto imported = database.importPgnFile(inputPath, importOptions);
    const auto importFinished = std::chrono::steady_clock::now();
    if (imported.fatalError || imported.gamesImported != games || imported.gamesRejected != 0) {
        std::cerr << (imported.fatalError ? imported.fatalError->message : "Import returned unexpected counts") << '\n';
        return 1;
    }
    std::cout << "games=" << games << " file_bytes=" << std::filesystem::file_size(inputPath)
              << " database_bytes=" << std::filesystem::file_size(databasePath)
              << " import_seconds=" << std::chrono::duration<double>(importFinished - importStarted).count()
              << " max_buffered_game_bytes=" << imported.maximumBufferedGameBytes << '\n';

    zelyrachess::database::GameSearchOptions playerFilter;
    playerFilter.playerName = "Alpha Player";
    if (!measure("player_exact", [&] { return database.searchGames(playerFilter); }, static_cast<std::int64_t>(games), iterations)) return 1;

    zelyrachess::database::GameSearchOptions eventFilter;
    eventFilter.eventName = "Benchmark 42";
    const auto expectedEventMatches = games > 42 ? std::int64_t{1} : std::int64_t{0};
    if (!measure("event_exact", [&] { return database.searchGames(eventFilter); }, expectedEventMatches, iterations)) return 1;

    zelyrachess::database::GameSearchOptions ecoFilter;
    ecoFilter.eco = "C20";
    if (!measure("eco_exact", [&] { return database.searchGames(ecoFilter); }, static_cast<std::int64_t>(games), iterations)) return 1;

    zelyrachess::database::PositionSearchOptions positionFilter;
    positionFilter.fen = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";
    if (!measure("position_after_e4", [&] { return database.searchPosition(positionFilter); }, static_cast<std::int64_t>(games), iterations)) return 1;
    return 0;
}
