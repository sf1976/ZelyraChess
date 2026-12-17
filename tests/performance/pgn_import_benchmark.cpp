#include "database/database.h"
#include "database/pgn_import.h"

#include <charconv>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/resource.h>
#include <unistd.h>

namespace {
class TemporaryDirectory final {
public:
    TemporaryDirectory() {
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-pgn-import-benchmark-" + std::to_string(static_cast<long long>(::getpid())));
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
        std::filesystem::create_directories(path_);
    }
    ~TemporaryDirectory() { std::error_code ec; std::filesystem::remove_all(path_, ec); }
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
               << "[Date \"2024.01.01\"]\n[Result \"*\"]\n\n1. e4 e5 *\n\n";
        if (!output) return false;
    }
    output.close();
    return output.good();
}
}

int main(int argc, char** argv) {
    std::size_t games = 10'000;
    if (argc > 2) {
        std::cerr << "Usage: pgn_import_benchmark [game-count]\n";
        return 2;
    }
    if (argc == 2) {
        const std::string value = argv[1];
        const auto [end, code] = std::from_chars(value.data(), value.data() + value.size(), games);
        if (code != std::errc{} || end != value.data() + value.size() || games == 0 || games > 10'000'000) {
            std::cerr << "game-count must be between 1 and 10000000\n";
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
    const auto fileBytes = std::filesystem::file_size(inputPath);
    zelyrachess::database::Database database;
    if (const auto failure = database.open(databasePath)) {
        std::cerr << failure->message << '\n';
        return 1;
    }

    rusage before{};
    rusage after{};
    if (getrusage(RUSAGE_SELF, &before) != 0) {
        std::cerr << "getrusage failed before import\n";
        return 1;
    }
    zelyrachess::database::PgnImportOptions options;
    options.batchSize = 500;
    const auto started = std::chrono::steady_clock::now();
    const auto report = database.importPgnFile(inputPath, options);
    const auto finished = std::chrono::steady_clock::now();
    if (getrusage(RUSAGE_SELF, &after) != 0) {
        std::cerr << "getrusage failed after import\n";
        return 1;
    }
    if (report.fatalError || report.cancelled || report.gamesRejected != 0 || report.gamesImported != games) {
        std::cerr << (report.fatalError ? report.fatalError->message : "Import did not complete as expected") << '\n';
        return 1;
    }
    const double seconds = std::chrono::duration<double>(finished - started).count();
    const double gamesPerSecond = seconds > 0.0 ? static_cast<double>(games) / seconds : 0.0;
    const auto peakRssDeltaKiB = after.ru_maxrss > before.ru_maxrss ? after.ru_maxrss - before.ru_maxrss : 0;
    std::cout << "games=" << games << "\n"
              << "file_bytes=" << fileBytes << "\n"
              << "elapsed_seconds=" << seconds << "\n"
              << "games_per_second=" << gamesPerSecond << "\n"
              << "max_buffered_game_bytes=" << report.maximumBufferedGameBytes << "\n"
              << "process_peak_rss_delta_kib=" << peakRssDeltaKiB << "\n";
    return 0;
}
