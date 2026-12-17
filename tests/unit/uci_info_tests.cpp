#include "engine/uci/uci_info.h"
#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
int failures = 0;
void expect(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
}

int main() {
    using namespace zelyrachess::engine;
    const auto parsed = parseUciInfo("info depth 18 seldepth 25 multipv 2 score cp -34 upperbound nodes 123456 nps 98765 time 321 hashfull 500 pv e2e4 e7e5 g1f3 string principal variation");
    expect(parsed.has_value(), "valid UCI info parses");
    if (parsed) {
        expect(parsed->depth == 18 && parsed->selDepth == 25, "depth fields parsed");
        expect(parsed->multiPv == 2, "multipv parsed");
        expect(parsed->scoreType == ScoreType::Centipawns && parsed->scoreValue == -34, "centipawn score parsed");
        expect(parsed->bound == ScoreBound::UpperBound, "score bound parsed");
        expect(parsed->nodes == 123456 && parsed->nps == 98765 && parsed->timeMs == 321, "search counters parsed");
        expect(parsed->hashfull == 500, "hash occupancy parsed");
        expect(parsed->pvUci == std::vector<std::string>({"e2e4", "e7e5", "g1f3"}), "PV moves parsed");
        expect(parsed->infoString == "principal variation", "free text retained");
    }

    const auto mate = parseUciInfo("info depth 7 score mate -3 lowerbound pv h2h1q");
    expect(mate && mate->scoreType == ScoreType::Mate && mate->scoreValue == -3 && mate->bound == ScoreBound::LowerBound,
           "mate and lower bound parsed");
    if (mate) {
        const auto white = toWhitePerspective(*mate->scoreType, mate->scoreValue, mate->bound, 'b');
        expect(white.value == 3 && white.bound == ScoreBound::UpperBound, "black perspective and bound flip converted");
        expect(formatWhiteScore(white) == "≤#+3", "mate score formatted in white perspective");
    }
    const auto wdl = parseUciInfo("info depth 20 score cp 24 wdl 320 410 270 pv e2e4");
    expect(wdl && wdl->scoreType == ScoreType::Centipawns && wdl->wdl.has_value(), "score and WDL parse independently");
    if (wdl && wdl->wdl) {
        expect(wdl->wdl->winPerMille == 320 && wdl->wdl->drawPerMille == 410 && wdl->wdl->lossPerMille == 270,
               "WDL permille values parsed");
        const auto white = toWhitePerspective(*wdl->wdl, 'b');
        expect(white.winPerMille == 270 && white.drawPerMille == 410 && white.lossPerMille == 320,
               "WDL win and loss swap for black-to-move scores");
        expect(formatWhiteWdl(white) == "27.0/41.0/32.0% W/D/L", "WDL formatted as white-perspective percentages");
    }
    const auto badWdl = parseUciInfo("info depth 12 score cp 18 wdl 700 300 1 nodes 80");
    expect(badWdl && badWdl->depth == 12 && badWdl->scoreValue == 18 && badWdl->nodes == 80 && !badWdl->wdl,
           "invalid WDL does not discard other valid info fields");
    const auto negativeWdl = parseUciInfo("info depth 12 wdl 500 -1 500");
    expect(negativeWdl && !negativeWdl->wdl, "negative WDL values rejected");
    const auto excessiveWdl = parseUciInfo("info depth 12 wdl 1001 0 0");
    expect(excessiveWdl && !excessiveWdl->wdl, "WDL values above per-mille bounds rejected");
    const auto cp = toWhitePerspective(ScoreType::Centipawns, -34, ScoreBound::UpperBound, 'w');
    expect(formatWhiteScore(cp) == "≤-0.34", "centipawn score formatted with bound");
    const auto whiteRoot = zelyrachess::chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    expect(whiteRoot.has_value(), "start position parses");
    if (whiteRoot) {
        const auto san = formatPvSan(*whiteRoot, {"e2e4", "e7e5", "g1f3", "e2e5"});
        expect(san == std::vector<std::string>({"e4", "e5", "Nf3"}), "PV converted to SAN and stops on illegal continuation");
    }
    expect(!parseUciInfo("info depth 9999"), "out-of-range fields do not fabricate info");
    std::string nulLine = "info depth 2";
    nulLine.push_back('\0');
    nulLine += " score cp 3";
    expect(!parseUciInfo(nulLine), "embedded NUL rejected");
    expect(!parseUciInfo(std::string(kMaxInfoLineBytes + 1, 'x')), "oversized line rejected");
    std::uint32_t state=0x5EED1234u;
    for(int sample=0;sample<20000;++sample) {
        state=state*1664525u+1013904223u;
        const auto length=static_cast<std::size_t>((state>>24)&0x7fu);
        std::string bytes(length,' ');
        for(auto& byte:bytes) { state=state*1664525u+1013904223u; byte=static_cast<char>(state>>24); }
        (void)parseUciInfo(bytes);
    }
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
