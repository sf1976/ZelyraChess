#include "core/notation/epd.h"

#include <iostream>

namespace {
using namespace zelyrachess::notation;
constexpr auto start = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -";

bool rejects(std::string_view operations, EpdError::Reason reason) {
    const auto result = parseEpdRecord(std::string(start) + ' ' + std::string(operations));
    return !result && result.error() == reason;
}
}

int main() {
    using Reason = EpdError::Reason;
    const auto input = std::string("\xef\xbb\xbf\r\n") + start +
        R"( bm e4 Nf3; am a3; id "=1+2"; c0 "a; \"quoted\", \\ note"; hmvc 12; fmvn 34;)" + "\r\n";
    const auto records = parseEpd(input);
    if (!records || records->size() != 1) return 1;
    const auto& record = records->front();
    if (record.position.toFen() != std::string(start) + " 12 34" ||
        record.bestMoves.size() != 2 || record.avoidMoves.size() != 1 ||
        record.id != "=1+2" || record.comment != R"(a; "quoted", \ note)") return 2;
    const auto epd = formatEpd(*records);
    if (!epd) return 3;
    const auto roundtrip = parseEpd(*epd);
    if (!roundtrip || formatEpd(*roundtrip) != epd) return 4;
    const auto csv = formatPositionTestCsv(*records);
    if (!csv || !csv->starts_with("id,fen,best_moves,avoid_moves,comment\r\n") ||
        !csv->contains(R"("'=1+2")") || !csv->contains(R"("a; ""quoted"", \ note")")) return 5;

    if (!rejects("bm e4", Reason::Operation) || !rejects("pv e4;", Reason::Unsupported) ||
        !rejects("bm e4; bm d4;", Reason::Duplicate) || !rejects("id not-quoted;", Reason::Operand) ||
        !rejects("fmvn 0;", Reason::Position) || !rejects("hmvc ;", Reason::Operand) ||
        !rejects("bm e5;", Reason::Move) || !rejects("bm e4; am e4;", Reason::Move) ||
        !rejects("bm e4 e4;", Reason::Move)) return 6;
    if (!parseEpdRecord(start)) return 7;
    const auto badRow = parseEpd(std::string(start) + "\n\ninvalid");
    if (badRow || badRow.error().line != 3 || badRow.error().reason != Reason::Position) return 8;
    const auto oversize = parseEpd(std::string(epdMaxBytes + 1, ' '));
    if (oversize || oversize.error().reason != Reason::Limit) return 9;
    const auto overlong = parseEpd(std::string(epdMaxLineBytes + 1, ' '));
    if (overlong || overlong.error().reason != Reason::Limit || overlong.error().line != 1) return 10;
    std::string tooMany;
    for (std::size_t i = 0; i <= epdMaxLines; ++i) tooMany += std::string(start) + '\n';
    const auto count = parseEpd(tooMany);
    if (count || count.error().reason != Reason::Limit || count.error().line != epdMaxLines + 1) return 11;
    const auto emptyOperations = parseEpdRecord(std::string(start) + " bm; am; c0; hmvc +2; fmvn +3;");
    if (!emptyOperations || !emptyOperations->bestMoves.empty() || !emptyOperations->avoidMoves.empty() ||
        emptyOperations->comment || emptyOperations->position.toFen() != std::string(start) + " 2 3") return 12;
    if (!rejects("id \"" + std::string(256, 'x') + "\";", Reason::Operand)) return 13;
    std::cout << "EPD and position test CSV checks passed\n";
}
