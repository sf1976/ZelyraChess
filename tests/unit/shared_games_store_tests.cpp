#include "database/shared_games_store.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

using namespace zelyrachess::database;

int main() {
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::temp_directory_path() / ("zelyra-shared-games-" + std::to_string(nonce));
    const auto path = directory / "shared-games.sqlite";
    const std::string pgn = "[Event \"ZelyraChess game\"]\n[White \"Ada\"]\n[Black \"Turing\"]\n[Result \"*\"]\n\n1. e4 e5 *\n";
    const std::string url = "https://zelyra.eu/pgn/AbCdEf";

    if (SharedGamesStore::save(path, pgn, url)) return 1;
    std::vector<SharedGameRecord> records;
    if (SharedGamesStore::list(path, records) || records.size() != 1 || records[0].id <= 0 ||
        records[0].pgn != pgn || records[0].viewerUrl != url || records[0].sharedAtUnixMs <= 0) return 2;
    if (!SharedGamesStore::save(path, "", url)) return 3;
    if (!SharedGamesStore::save(path, std::string(32 * 1024 + 1, 'x'), url)) return 4;
    if (SharedGamesStore::remove(path, records[0].id)) return 5;
    records.clear();
    if (SharedGamesStore::list(path, records) || !records.empty()) return 6;
    if (!SharedGamesStore::remove(path, 0)) return 7;

    std::error_code ec;
    std::filesystem::remove_all(directory, ec);
    if (ec) { std::cerr << ec.message() << '\n'; return 8; }
    return 0;
}
