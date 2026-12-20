#include "core/chess/position_key.h"

#include <iostream>

using zelyrachess::chess::Position;

namespace {
int failures = 0;
void check(const char* label, bool condition) {
    std::cout << (condition ? "PASS: " : "FAIL: ") << label << '\n';
    if (!condition) ++failures;
}
}

int main() {
    const auto first = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    const auto samePosition = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 87 42");
    const auto reorderedRights = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w QKqk - 0 1");
    const auto changedSide = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1");
    const auto changedRights = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - 0 1");
    check("FEN fixtures parse", first && samePosition && reorderedRights && changedSide && changedRights);
    if (!first || !samePosition || !reorderedRights || !changedSide || !changedRights) return 1;

    const auto firstKey = zelyrachess::chess::makePositionKey(*first);
    const auto sameKey = zelyrachess::chess::makePositionKey(*samePosition);
    const auto reorderedRightsKey = zelyrachess::chess::makePositionKey(*reorderedRights);
    const auto sideKey = zelyrachess::chess::makePositionKey(*changedSide);
    check("halfmove and fullmove counters are ignored", firstKey && sameKey && *firstKey == *sameKey);
    check("castling-right order is canonicalized", firstKey && reorderedRightsKey && *firstKey == *reorderedRightsKey);
    check("side to move participates in the key", firstKey && sideKey && firstKey->canonical != sideKey->canonical &&
          firstKey->zobrist != sideKey->zobrist);
    const auto rightsKey = zelyrachess::chess::makePositionKey(*changedRights);
    check("castling rights participate in the key", firstKey && rightsKey && firstKey->zobrist != rightsKey->zobrist);

    const auto withEp = Position::fromFen("k7/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    const auto withoutEp = Position::fromFen("k7/8/8/3pP3/8/8/8/4K3 w - - 0 1");
    const auto epKey = withEp ? zelyrachess::chess::makePositionKey(*withEp) : std::nullopt;
    const auto noEpKey = withoutEp ? zelyrachess::chess::makePositionKey(*withoutEp) : std::nullopt;
    check("legally available en passant changes the key", epKey && noEpKey && epKey->zobrist != noEpKey->zobrist);

    const auto pinnedEp = Position::fromValidatedFen("k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    const auto pinnedWithoutEp = Position::fromValidatedFen("k3r3/8/8/3pP3/8/8/8/4K3 w - - 0 1");
    check("a pinned en passant capture does not change the key", pinnedEp && pinnedWithoutEp &&
          zelyrachess::chess::makePositionKey(*pinnedEp) == zelyrachess::chess::makePositionKey(*pinnedWithoutEp));
    const auto twoPawnsEp = Position::fromValidatedFen("k3r3/8/8/2PpP3/8/8/8/4K3 w - d6 0 1");
    check("one legal en passant capture suffices when the other pawn is pinned", twoPawnsEp &&
          twoPawnsEp->repetitionKey().ends_with(" d6"));

    const auto chess960 = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", true);
    const auto chess960Key = chess960 ? zelyrachess::chess::makePositionKey(*chess960) : std::nullopt;
    check("variant context participates in the key", chess960Key && firstKey && chess960Key->zobrist != firstKey->zobrist);

    const auto material = zelyrachess::chess::materialSignature(*first);
    check("material signature records initial-piece counts", material.pieces[0] == 8 && material.pieces[1] == 2 &&
          material.pieces[2] == 2 && material.pieces[3] == 2 && material.pieces[4] == 1 && material.pieces[5] == 1 &&
          material.pieces[6] == 8 && material.toString().size() == 24);

    // FEN counters differ but describe the same position for repetition/search.
    const auto transposedA = Position::fromFen("rnbqkb1r/pppppp1p/5np1/8/8/5NP1/PPPPPP1P/RNBQKB1R w KQkq - 4 3");
    const auto transposedB = Position::fromFen("rnbqkb1r/pppppp1p/5np1/8/8/5NP1/PPPPPP1P/RNBQKB1R w KQkq - 0 3");
    const auto transposedKeyA = transposedA ? zelyrachess::chess::makePositionKey(*transposedA) : std::nullopt;
    const auto transposedKeyB = transposedB ? zelyrachess::chess::makePositionKey(*transposedB) : std::nullopt;
    check("position identity ignores FEN move counters", transposedKeyA && transposedKeyB &&
          *transposedKeyA == *transposedKeyB);

    return failures == 0 ? 0 : 1;
}
