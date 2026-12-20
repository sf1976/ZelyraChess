#include "tablebase/syzygy.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {
int failures = 0;

void expect(bool condition, const char* message) {
    if (condition) return;
    std::cerr << "FAIL: " << message << '\n';
    ++failures;
}

std::filesystem::path temporaryDirectory(const char* label) {
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    auto path = std::filesystem::temp_directory_path() /
        (std::string("zelyrachess-tablebase-") + label + "-" + std::to_string(nonce));
    std::filesystem::create_directories(path);
    return path;
}

struct RemoveDirectory final {
    std::filesystem::path path;
    ~RemoveDirectory() { std::error_code error; std::filesystem::remove_all(path, error); }
};

std::optional<zelyrachess::chess::Position> parse(const char* fen, bool chess960 = false) {
    return zelyrachess::chess::Position::fromValidatedFen(fen, chess960);
}
}

int main() {
    using namespace zelyrachess;
    const auto source = std::filesystem::path(ZELYRACHESS_SOURCE_DIR) / "tests/fixtures/syzygy/KQvK";
    const auto fixture = source.string();
    const auto config = tablebase::configureSyzygy({fixture});
    expect(config.ready, "bundled three-piece Syzygy fixture initializes");
    expect(config.largestSupported >= 3, "Fathom reports at least three supported pieces");

    const auto bundledTables = std::filesystem::path(ZELYRACHESS_SOURCE_DIR) / "resources/tablebases/syzygy-3-4";
    const auto bundledConfiguration = tablebase::configureSyzygy({bundledTables.string()});
    expect(bundledConfiguration.ready, "complete bundled Syzygy directory initializes");
    expect(bundledConfiguration.largestSupported >= 4, "bundled Syzygy files cover four-piece positions");
    const auto fourPiecePosition = parse("7k/8/5KQ1/8/8/8/P7/8 w - - 0 1");
    expect(fourPiecePosition.has_value(), "four-piece bundled tablebase position is valid");
    if (fourPiecePosition) {
        const auto result = tablebase::probeSyzygy({bundledTables.string()}, *fourPiecePosition);
        expect(result.status == tablebase::ProbeStatus::Success, "bundled four-piece WDL and DTZ tables are usable");
        expect(result.whiteWdl.has_value() && result.distanceToZero.has_value() && result.bestMove.has_value(),
               "bundled four-piece probe supplies WDL, DTZ, and a legal best move");
    }

    const auto whiteWinPosition = parse("7k/8/5KQ1/8/8/8/8/8 w - - 0 1");
    expect(whiteWinPosition.has_value(), "reference KQvK position is structurally valid");
    if (whiteWinPosition) {
        const auto result = tablebase::probeSyzygy({fixture}, *whiteWinPosition);
        expect(result.status == tablebase::ProbeStatus::Success, "KQvK reference probes through WDL and DTZ tables");
        expect(result.largestSupported >= 3, "probe reports the largest available tablebase cardinality");
        expect(result.whiteWdl == tablebase::Wdl::Win, "winning WDL is normalized to White's perspective");
        expect(result.distanceToZero.has_value(), "root probe returns a DTZ distance");
        expect(result.bestMove.has_value(), "root probe returns a best move");
        expect(result.continuations.size() == whiteWinPosition->legalMoves().size(),
               "DTZ covers every legal continuation");
        expect(std::ranges::all_of(result.continuations, [&](const auto& move) {
            return move.distanceToZero.has_value() && whiteWinPosition->played(move.move).has_value();
        }), "DTZ continuation moves are legal and carry verified distances");
        if (result.bestMove) expect(whiteWinPosition->played(*result.bestMove).has_value(), "recommended move is legal in ZelyraChess core");
    }

    const auto blackToMove = parse("7k/8/5K2/5Q2/8/8/8/8 b - - 0 1");
    expect(blackToMove.has_value(), "black-to-move reference position is valid");
    if (blackToMove) {
        const auto result = tablebase::probeSyzygy({fixture}, *blackToMove);
        expect(result.whiteWdl == tablebase::Wdl::Win, "side-to-move WDL is converted back to White perspective");
    }

    const auto claimAware = parse("7k/8/5KQ1/8/8/8/8/8 w - - 100 1");
    expect(claimAware.has_value(), "50-move-boundary reference position is valid");
    if (claimAware) {
        const auto result = tablebase::probeSyzygy({fixture}, *claimAware);
        expect(result.status == tablebase::ProbeStatus::Success, "50-move-boundary position remains probeable");
        expect(result.whiteWdl == tablebase::Wdl::CursedWin,
               "50-move-aware result distinguishes a cursed win from an ordinary win");
    }

    const auto automaticDraw = parse("7k/8/5KQ1/8/8/8/8/8 w - - 150 1");
    if (automaticDraw) {
        const auto result = tablebase::probeSyzygy({fixture}, *automaticDraw);
        expect(result.status == tablebase::ProbeStatus::AutomaticDraw75MoveRule,
               "automatic 75-move draw takes precedence over a tablebase win");
        expect(result.whiteWdl == tablebase::Wdl::Draw, "75-move result is an explicit draw");
    } else {
        expect(false, "150-halfmove FEN parses");
    }

    const auto chess960Position = parse("r3k2r/8/8/8/8/8/8/R3K2R w AHah - 0 1", true);
    expect(chess960Position.has_value(), "valid Chess960 position parses");
    if (chess960Position) {
        const auto result = tablebase::probeSyzygy({fixture}, *chess960Position);
        expect(result.status == tablebase::ProbeStatus::UnsupportedVariant,
               "Chess960 is reported unsupported without claiming Fathom support");
    }

    const auto wdlOnlyPath = temporaryDirectory("wdl-only");
    RemoveDirectory wdlOnlyCleanup{wdlOnlyPath};
    std::filesystem::copy_file(source / "KQvK.rtbw", wdlOnlyPath / "KQvK.rtbw");
    const auto wdlOnly = tablebase::probeSyzygy({wdlOnlyPath.string()}, *whiteWinPosition);
    expect(wdlOnly.status == tablebase::ProbeStatus::WdlOnly, "WDL-only directories produce a clearly typed fallback");
    expect(wdlOnly.whiteWdl == tablebase::Wdl::Win, "WDL-only fallback identifies the same theoretical result");
    expect(!wdlOnly.distanceToZero, "WDL-only fallback never fabricates DTZ");
    expect(wdlOnly.continuations.size() == whiteWinPosition->legalMoves().size() &&
           std::ranges::none_of(wdlOnly.continuations, [](const auto& move) { return move.distanceToZero.has_value(); }),
           "WDL-only reports legal continuations without fabricating move distances");

    const auto noTablesPath = temporaryDirectory("empty");
    RemoveDirectory noTablesCleanup{noTablesPath};
    const auto emptyConfig = tablebase::configureSyzygy({noTablesPath.string()});
    expect(!emptyConfig.ready && emptyConfig.largestSupported == 0, "empty directory reports missing tablebase data");
    const auto noTables = tablebase::probeSyzygy({noTablesPath.string()}, *whiteWinPosition);
    expect(noTables.status == tablebase::ProbeStatus::NotConfigured, "probing empty directory returns a controlled status");

    const auto tooManyPieces = parse("7k/8/5KQ1/8/8/8/P7/8 w - - 0 1");
    if (tooManyPieces) {
        const auto result = tablebase::probeSyzygy({fixture}, *tooManyPieces);
        expect(result.status == tablebase::ProbeStatus::TooManyPieces, "positions beyond the loaded cardinality are rejected");
    }

    const auto invalid = chess::Position::fromFen("8/8/8/8/8/8/8/8 w - - 0 1");
    if (invalid) {
        const auto result = tablebase::probeSyzygy({fixture}, *invalid);
        expect(result.status == tablebase::ProbeStatus::InvalidPosition, "structurally invalid positions are rejected");
    } else {
        expect(false, "syntax-only invalid position fixture parses");
    }

    if (failures != 0) std::cerr << failures << " tablebase test(s) failed\n";
    return failures == 0 ? 0 : 1;
}
