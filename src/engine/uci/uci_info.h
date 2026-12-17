#pragma once
#include "core/chess/position.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::engine {
enum class ScoreType { Centipawns, Mate };
enum class ScoreBound { Exact, LowerBound, UpperBound };
struct WdlScore {
    int winPerMille = 0;
    int drawPerMille = 0;
    int lossPerMille = 0;
};

struct UciInfo {
    std::optional<int> depth;
    std::optional<int> selDepth;
    int multiPv = 1;
    std::optional<ScoreType> scoreType;
    int scoreValue = 0; // Side-to-move perspective as emitted by UCI.
    ScoreBound bound = ScoreBound::Exact;
    std::optional<WdlScore> wdl;
    std::optional<std::uint64_t> nodes;
    std::optional<std::uint64_t> nps;
    std::optional<std::uint64_t> timeMs;
    std::optional<int> hashfull;
    std::vector<std::string> pvUci;
    std::string infoString;
};

struct WhitePerspectiveScore {
    ScoreType type = ScoreType::Centipawns;
    int value = 0; // White perspective: positive favors White, negative favors Black.
    ScoreBound bound = ScoreBound::Exact;
};

inline constexpr std::size_t kMaxInfoLineBytes = 16 * 1024;
inline constexpr std::size_t kMaxPvMoves = 64;

[[nodiscard]] std::optional<UciInfo> parseUciInfo(std::string_view line);
[[nodiscard]] WhitePerspectiveScore toWhitePerspective(ScoreType type, int sideToMoveValue, ScoreBound bound, char sideToMove);
[[nodiscard]] std::string formatWhiteScore(const WhitePerspectiveScore& score);
[[nodiscard]] WdlScore toWhitePerspective(const WdlScore& score, char sideToMove);
[[nodiscard]] std::string formatWhiteWdl(const WdlScore& score);
// Replays UCI PV moves legally against root and formats canonical SAN, stopping at any illegal move.
[[nodiscard]] std::vector<std::string> formatPvSan(const chess::Position& root, const std::vector<std::string>& pvUci, std::size_t maxPlies = 16);
}
