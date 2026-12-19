#include "analysis/opponent_preparation.h"
#include "database/database.h"
#include "database/pgn_import.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unistd.h>

namespace {
int failures = 0;
void check(const char* label, bool condition, const std::string& detail = {}) {
    std::cout << (condition ? "PASS " : "FAIL ") << label;
    if (!condition && !detail.empty()) std::cout << ": " << detail;
    std::cout << '\n';
    if (!condition) ++failures;
}
}

int main() {
    using namespace zelyrachess;
    const auto temp = std::filesystem::temp_directory_path() /
        ("zelyra-opponent-prep-" + std::to_string(static_cast<long long>(::getpid())));
    std::filesystem::create_directories(temp);
    const auto databasePath = temp / "games.sqlite3";
    const auto pgnPath = temp / "games.pgn";
    {
        std::ofstream out(pgnPath);
        out << "[Event \"A\"]\n[White \"Me\"]\n[Black \"Rival\"]\n[Result \"0-1\"]\n\n1. e4 c5 2. Nf3 d6 0-1\n\n"
               "[Event \"B\"]\n[White \"Me\"]\n[Black \"Rival\"]\n[Result \"1/2-1/2\"]\n\n1. e4 c5 2. Nf3 Nc6 1/2-1/2\n\n"
               "[Event \"Other\"]\n[White \"Rival\"]\n[Black \"Someone\"]\n[Result \"1-0\"]\n\n1. d4 d5 1-0\n";
    }
    database::Database db;
    const auto openError = db.open(databasePath);
    check("temporary database opens", !openError, openError ? openError->message : "");
    if (openError) return 1;
    database::PgnImportOptions options;
    const auto imported = db.importPgnFile(pgnPath, options);
    check("fixture games import", !imported.fatalError && imported.gamesImported == 3,
          imported.fatalError ? imported.fatalError->message : "");
    db.close();

    opening::Repertoire repertoire("White", opening::RepertoireSide::White);
    opening::RepertoireError repertoireError;
    check("repertoire loads", repertoire.addPgn(
        "[White \"Me\"]\n[Black \"Book\"]\n[Result \"*\"]\n\n1. e4 e5 2. Nf3 Nc6 *", &repertoireError),
        repertoireError.message);
    auto report = analysis::analyzeOpponentDatabase(databasePath, repertoire, "Rival");
    check("database analysis succeeds", !report.error, report.error.value_or(""));
    check("player filter streams matching games and validates color", report.gamesVisited == 3 &&
          report.preparation.gamesMatched == 2 && report.preparation.gamesSkipped == 1);
    check("uncovered replies aggregate with their outcomes", report.preparation.gaps.size() == 1 &&
          report.preparation.gaps[0].games == 2 && report.preparation.gaps[0].wins == 0 &&
          report.preparation.gaps[0].draws == 1 && report.preparation.gaps[0].losses == 1);

    bool cancellationChecked = false;
    auto cancelled = analysis::analyzeOpponentDatabase(databasePath, repertoire, "Rival", [&] {
        cancellationChecked = true;
        return true;
    });
    check("database visitor supports cancellation", cancelled.cancelled && cancellationChecked &&
          cancelled.gamesVisited == 0);
    auto missing = analysis::analyzeOpponentDatabase(temp / "missing.sqlite3", repertoire, "Rival");
    check("invalid database reports an error", missing.error.has_value());

    std::error_code ec;
    std::filesystem::remove_all(temp, ec);
    return failures == 0 ? 0 : 1;
}
