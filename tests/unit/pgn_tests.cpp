#include "core/notation/pgn.h"

#include <array>
#include <iostream>
#include <random>
#include <utility>

using namespace zelyrachess::notation;

namespace {
bool sameLine(const PgnLine& a, const PgnLine& b) {
    if (a.leadingComments != b.leadingComments || a.plies.size() != b.plies.size()) return false;
    for (std::size_t i = 0; i < a.plies.size(); ++i) {
        const auto& x = a.plies[i]; const auto& y = b.plies[i];
        if (x.move != y.move || x.comments != y.comments || x.nags != y.nags ||
            x.variations.size() != y.variations.size()) return false;
        for (std::size_t v = 0; v < x.variations.size(); ++v)
            if (!sameLine(x.variations[v], y.variations[v])) return false;
    }
    return true;
}
bool rejected(std::string_view text) {
    const auto parsed = parsePgn(text);
    return !parsed && parsed.error && !parsed.error->message.empty();
}
}

int main() {
    const std::string source = R"PGN([Event "RAV \" roundtrip \\ sample"]
[Site "Local"]
[Result "1-0"]
[X_Custom "preserved"]

{before the opening move}
1. e4 $1 {white's center} (1. d4 d5 (1... Nf6) 2. c4 {queen pawn}) e5
2. Nf3!? Nc6 3. Bb5 a6 1-0
)PGN";
    const auto parsed = parsePgn(source);
    if (!parsed) { std::cerr << parsed.error->byteOffset << ": " << parsed.error->message << '\n'; return 1; }
    if (parsed.game->tags.size() != 4 || parsed.game->mainline.leadingComments.size() != 1 ||
        parsed.game->mainline.plies.size() != 6) return 2;
    const auto& e4 = parsed.game->mainline.plies[0];
    if (e4.nags != std::vector<unsigned>{1} || e4.comments.size() != 1 || e4.variations.size() != 1) return 3;
    if (e4.variations[0].plies.size() != 3 || e4.variations[0].plies[1].variations.size() != 1) return 4;
    if (parsed.game->mainline.plies[2].nags != std::vector<unsigned>{5}) return 5;
    PgnError formatError;
    auto encoded = formatPgn(*parsed.game, &formatError);
    if (!encoded) { std::cerr << formatError.message << '\n'; return 6; }
    auto roundtrip = parsePgn(*encoded);
    if (!roundtrip || roundtrip.game->initialPosition.toFen() != parsed.game->initialPosition.toFen() ||
        roundtrip.game->result != parsed.game->result || roundtrip.game->tags != parsed.game->tags ||
        !sameLine(roundtrip.game->mainline, parsed.game->mainline)) return 7;
    const auto longMoves = parsePgn("1. Ng1f3 $1 {long form} (1. Nb1c3) Nb8c6 2. e4 d5 3. Bf1b5 *");
    if (!longMoves || !rejected("1. Ng8f3 *") || !rejected("1. Ng1xf3 *")) return 24;
    const auto normalized = formatPgn(*longMoves.game);
    const auto reparsed = normalized ? parsePgn(*normalized) : PgnParseResult{};
    if (!reparsed || normalized->contains("Ng1f3") ||
        !sameLine(longMoves.game->mainline, reparsed.game->mainline)) return 25;
    const auto comments = parsePgn("1. e4 ; semicolon comment\n e5 *");
    if (!comments || comments.game->mainline.plies[0].comments != std::vector<std::string>{" semicolon comment"}) return 15;
    const auto castle = parsePgn("1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 4. Ba4 Nf6 5. O-O Be7 *");
    if (!castle || castle.game->mainline.plies.size() != 10) return 16;
    const auto chess960 = parsePgn(R"PGN([Variant "Chess960"]
[SetUp "1"]
[FEN "4k3/8/8/8/8/8/8/5KR1 w G - 0 1"]
[Result "*"]

1. O-O *)PGN");
    if (!chess960 || !chess960.game->initialPosition.isChess960() ||
        chess960.game->mainline.plies.size() != 1 || !chess960.game->mainline.plies[0].move.castle) return 20;
    const auto chess960Text = formatPgn(*chess960.game);
    const auto chess960RoundTrip = chess960Text ? parsePgn(*chess960Text) : PgnParseResult{};
    if (!chess960Text || !chess960RoundTrip || !chess960RoundTrip.game->initialPosition.isChess960() ||
        chess960RoundTrip.game->mainline.plies[0].move != chess960.game->mainline.plies[0].move) return 21;
    const auto unplayed = parsePgn("[Result \"0-1\"]\n\n0-1");
    if (!unplayed || !unplayed.game->mainline.plies.empty() || unplayed.game->result != "0-1" ||
        !rejected("0-1")) return 23;
    if (!rejected("[Variant \"Atomic\"]\n\n1. e4 *")) return 22;
    const std::array<std::pair<std::string_view, unsigned>, 6> suffixes = {{{"!",1},{"?",2},{"!!",3},{"??",4},{"!?",5},{"?!",6}}};
    for (const auto& [suffix, expected] : suffixes) {
        const auto annotation = parsePgn(std::string("1. e4") + std::string(suffix) + " *");
        if (!annotation || annotation.game->mainline.plies[0].nags != std::vector<unsigned>{expected}) return 17;
    }
    auto largeGame = parsePgn("1. e4 *");
    if (!largeGame) return 18;
    largeGame.game->mainline.plies[0].comments.assign(140, std::string(64U * 1024U, 'c'));
    if (formatPgn(*largeGame.game, &formatError) || formatError.message.empty()) return 19;

    const auto blackStart = parsePgn(R"PGN([SetUp "1"]
[FEN "4k3/8/8/8/8/8/4p3/4K3 b - - 0 42"]
[Result "*"]

42... Kf7 43. Kf2 *)PGN");
    if (!blackStart || blackStart.game->mainline.plies.size() != 2) return 8;
    auto fenless = *blackStart.game;
    fenless.tags.clear();
    auto fenlessText = formatPgn(fenless);
    if (!fenlessText || fenlessText->find("[SetUp \"1\"]") == std::string::npos ||
        fenlessText->find("[FEN \"4k3/8/8/8/8/8/4p3/4K3 b - - 0 42\"]") == std::string::npos ||
        !parsePgn(*fenlessText)) return 11;
    const std::array<std::string_view, 9> invalid = {
        "1. e5 *", "1... e4 *", "[Event \"bad\\qescape\"] 1. e4 *", "1. e4 (1. d4 d5 *",
        "1. e4 ) *", "1. e4 $256 *", "[Result \"1-0\"] 1. e4 *", "[SetUp \"1\"]\n\n1. e4 *", "   \n"
    };
    for (std::size_t i = 0; i < invalid.size(); ++i) if (!rejected(invalid[i])) {
        std::cerr << "invalid PGN fixture accepted at index " << i << '\n'; return 9;
    }
    std::string tooDeep = "1. e4 ";
    for (unsigned i = 0; i < 33; ++i) tooDeep += i % 2 == 0 ? "(1. d4 " : "(1. Nf3 ";
    tooDeep.append(33, ')');
    if (!rejected(tooDeep)) return 12;
    std::string oversized = "1. e4 {";
    oversized.append(64U * 1024U + 1U, 'x');
    oversized += "} *";
    if (!rejected(oversized)) return 13;
    oversized.assign(8U * 1024U * 1024U + 1U, ' ');
    if (!rejected(oversized)) return 14;

    // Bounded deterministic byte mutation guards the lexer and recursive parser.
    std::mt19937 rng(0x50474e40U);
    for (unsigned i = 0; i < 5000; ++i) {
        auto mutated = source;
        const unsigned edits = 1U + rng() % 6U;
        for (unsigned j = 0; j < edits; ++j) {
            if (!mutated.empty() && (rng() & 1U)) mutated[rng() % mutated.size()] = static_cast<char>(rng() & 0x7fU);
            else if (mutated.size() < 4096) mutated.insert(mutated.begin() + static_cast<std::ptrdiff_t>(rng() % (mutated.size() + 1)), static_cast<char>(rng() & 0x7fU));
        }
        const auto result = parsePgn(mutated);
        if (result && !formatPgn(*result.game)) return 10;
    }
    return 0;
}
