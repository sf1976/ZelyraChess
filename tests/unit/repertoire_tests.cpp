#include "opening/repertoire.h"

#include <iostream>
#include <string>
#include <string_view>

namespace {
int failures = 0;
void check(std::string_view label, bool condition, std::string_view detail = {}) {
    std::cout << (condition ? "PASS " : "FAIL ") << label;
    if (!condition && !detail.empty()) std::cout << ": " << detail;
    std::cout << '\n';
    if (!condition) ++failures;
}
std::optional<zelyrachess::notation::PgnGame> parse(std::string_view pgn) {
    const auto result = zelyrachess::notation::parsePgn(pgn);
    return result.game;
}
}

int main() {
    using namespace zelyrachess;
    opening::Repertoire repertoire("White main", opening::RepertoireSide::White);
    opening::RepertoireError error;
    const std::string book =
        "[Event \"Study\"]\n[White \"Me\"]\n[Black \"Other\"]\n[Result \"1-0\"]\n\n"
        "1. e4 (1. d4 d5 2. c4) e5 2. Nf3 Nc6 1-0";
    check("imports a legal PGN including side variations", repertoire.addPgn(book, &error), error.message);
    check("counts successfully imported repertoire games", repertoire.importedLines() == 1);
    const auto start = chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    check("mainline and alternative repertoire moves are present", start && repertoire.moves(*start).size() == 2);
    const auto afterD4D5 = chess::Position::fromFen("rnbqkbnr/ppp1pppp/8/3p4/3P4/8/PPP1PPPP/RNBQKBNR w KQkq - 0 2");
    check("alternative repertoire branch is indexed", afterD4D5 && !repertoire.moves(*afterD4D5).empty());
    const auto afterE4 = chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");

    opening::Repertoire transposed("Transposition", opening::RepertoireSide::White);
    check("transposition repertoire imports", transposed.addPgn(
        "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n1. Nf3 d5 2. d4 Nf6 3. c4 *", &error));
    const auto transposedGame = parse(
        "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n1. d4 Nf6 2. Nf3 d5 *");
    auto transposedPosition = transposedGame ? std::optional<chess::Position>(transposedGame->initialPosition) : std::nullopt;
    if (transposedPosition) for (const auto& ply : transposedGame->mainline.plies) {
        transposedPosition = transposedPosition->played(ply.move);
        if (!transposedPosition) break;
    }
    check("transposed move orders share the same repertoire position", transposedPosition &&
        transposed.moves(*transposedPosition).size() == 1);

    const auto badCount = repertoire.importedLines();
    check("invalid PGN import is rejected", !repertoire.addPgn("1. e4 e9 *", &error) && !error.message.empty());
    check("invalid PGN import is atomic", repertoire.importedLines() == badCount);

    const std::string rivalPgn =
        "[Event \"Open\"]\n[White \"Me\"]\n[Black \"Rival\"]\n[Result \"0-1\"]\n\n"
        "1. e4 c5 2. Nf3 d6 0-1";
    const auto rivalGame = parse(rivalPgn);
    check("test opponent PGN parses", rivalGame.has_value());
    opening::OpponentPreparationReport report;
    check("matching opponent game is analyzed", rivalGame && repertoire.addOpponentGame(report, *rivalGame, "Rival", &error), error.message);
    check("unrecorded response is exposed as a gap", report.gamesMatched == 1 && report.gaps.size() == 1 &&
        report.gaps.front().games == 1 && report.gaps.front().losses == 1 &&
        report.gaps.front().fen.find("4P3") != std::string::npos);
    if (rivalGame) check("case-insensitive opponent import succeeds",
        repertoire.addOpponentGame(report, *rivalGame, "rival", &error), error.message);
    check("opponent matching is case-insensitive and sample counts aggregate", report.gamesMatched == 2 &&
        report.gaps.size() == 1 && report.gaps.front().games == 2 && report.gaps.front().losses == 2);

    const auto wrongSide = parse(
        "[White \"Rival\"]\n[Black \"Me\"]\n[Result \"1/2-1/2\"]\n\n1. d4 d5 1/2-1/2");
    check("opponent games with incompatible color are skipped", wrongSide &&
        !repertoire.addOpponentGame(report, *wrongSide, "Rival", &error) && report.gamesSkipped == 1);
    const auto unrelated = parse(
        "[White \"Someone\"]\n[Black \"Else\"]\n[Result \"*\"]\n\n1. e4 e5 *");
    check("non-matching player is not counted", unrelated &&
        !repertoire.addOpponentGame(report, *unrelated, "Rival", &error) && report.gamesSkipped == 2);

    opening::Repertoire black("Black main", opening::RepertoireSide::Black);
    check("black repertoire stores black-to-move recommendations", black.addPgn(
        "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n1. e4 c5 *", &error) &&
        start && black.moves(*start).empty() && afterE4 && black.moves(*afterE4).size() == 1);

    return failures == 0 ? 0 : 1;
}
