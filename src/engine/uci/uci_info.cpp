#include "engine/uci/uci_info.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace zelyrachess::engine {
namespace {
bool isUciMoveToken(std::string_view token) {
    if (token.size() != 4 && token.size() != 5) return false;
    if (token[0] < 'a' || token[0] > 'h' || token[2] < 'a' || token[2] > 'h') return false;
    if (token[1] < '1' || token[1] > '8' || token[3] < '1' || token[3] > '8') return false;
    if (token.size() == 5 && std::string_view("qrbn").find(token[4]) == std::string_view::npos) return false;
    return true;
}

template <typename Int>
bool parseInt(std::string_view token, Int& out) {
    if (token.empty()) return false;
    Int value = 0;
    const auto [end, ec] = std::from_chars(token.data(), token.data() + token.size(), value);
    if (ec != std::errc{} || end != token.data() + token.size()) return false;
    out = value;
    return true;
}

std::vector<std::string_view> splitWhitespace(std::string_view text) {
    std::vector<std::string_view> tokens;
    std::size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) ++i;
        if (i >= text.size()) break;
        const std::size_t start = i;
        while (i < text.size() && text[i] != ' ' && text[i] != '\t' && text[i] != '\r' && text[i] != '\n') ++i;
        tokens.push_back(text.substr(start, i - start));
    }
    return tokens;
}
}

std::optional<UciInfo> parseUciInfo(std::string_view line) {
    if (line.empty() || line.size() > kMaxInfoLineBytes) return std::nullopt;
    if (line.find('\0') != std::string_view::npos) return std::nullopt;
    const auto tokens = splitWhitespace(line);
    if (tokens.size() < 2 || tokens[0] != "info") return std::nullopt;

    UciInfo info;
    bool hasData = false;
    for (std::size_t i = 1; i < tokens.size();) {
        const auto key = tokens[i++];
        if (key == "string") {
            const auto pos = line.find("string");
            if (pos != std::string_view::npos) {
                std::size_t textStart = pos + 6;
                while (textStart < line.size() && (line[textStart] == ' ' || line[textStart] == '\t')) ++textStart;
                info.infoString = std::string(line.substr(textStart));
                if (!info.infoString.empty()) hasData = true;
            }
            break;
        } else if (key == "depth" && i < tokens.size()) {
            int val = 0;
            if (parseInt(tokens[i], val) && val >= 0 && val <= 512) { info.depth = val; hasData = true; }
            ++i;
        } else if (key == "seldepth" && i < tokens.size()) {
            int val = 0;
            if (parseInt(tokens[i], val) && val >= 0 && val <= 512) { info.selDepth = val; hasData = true; }
            ++i;
        } else if (key == "multipv" && i < tokens.size()) {
            int val = 0;
            if (parseInt(tokens[i], val) && val >= 1 && val <= 256) { info.multiPv = val; hasData = true; }
            ++i;
        } else if (key == "nodes" && i < tokens.size()) {
            std::uint64_t val = 0;
            if (parseInt(tokens[i], val)) { info.nodes = val; hasData = true; }
            ++i;
        } else if (key == "nps" && i < tokens.size()) {
            std::uint64_t val = 0;
            if (parseInt(tokens[i], val)) { info.nps = val; hasData = true; }
            ++i;
        } else if (key == "time" && i < tokens.size()) {
            std::uint64_t val = 0;
            if (parseInt(tokens[i], val)) { info.timeMs = val; hasData = true; }
            ++i;
        } else if (key == "hashfull" && i < tokens.size()) {
            int val = 0;
            if (parseInt(tokens[i], val) && val >= 0 && val <= 1000) { info.hashfull = val; hasData = true; }
            ++i;
        } else if (key == "wdl" && i + 2 < tokens.size()) {
            int win = 0, draw = 0, loss = 0;
            if (parseInt(tokens[i], win) && parseInt(tokens[i + 1], draw) && parseInt(tokens[i + 2], loss) &&
                win >= 0 && draw >= 0 && loss >= 0 && win <= 1000 && draw <= 1000 && loss <= 1000 &&
                win + draw + loss > 0 && win + draw + loss <= 1000) {
                info.wdl = WdlScore{win, draw, loss};
                hasData = true;
                i += 3;
            } else {
                ++i;
            }
        } else if (key == "score" && i + 1 < tokens.size()) {
            const auto kind = tokens[i];
            int val = 0;
            if ((kind == "cp" || kind == "mate") && parseInt(tokens[i + 1], val)) {
                // Avoid INT_MIN overflow on negation.
                if (val == std::numeric_limits<int>::min()) val = std::numeric_limits<int>::min() + 1;
                info.scoreType = (kind == "cp") ? ScoreType::Centipawns : ScoreType::Mate;
                info.scoreValue = val;
                info.bound = ScoreBound::Exact;
                hasData = true;
                i += 2;
                if (i < tokens.size()) {
                    if (tokens[i] == "lowerbound") { info.bound = ScoreBound::LowerBound; ++i; }
                    else if (tokens[i] == "upperbound") { info.bound = ScoreBound::UpperBound; ++i; }
                }
            } else {
                ++i;
            }
        } else if (key == "pv") {
            info.pvUci.clear();
            while (i < tokens.size() && isUciMoveToken(tokens[i])) {
                if (info.pvUci.size() < kMaxPvMoves) info.pvUci.emplace_back(tokens[i]);
                ++i;
            }
            if (!info.pvUci.empty()) hasData = true;
        }
    }
    return hasData ? std::optional<UciInfo>(std::move(info)) : std::nullopt;
}

WhitePerspectiveScore toWhitePerspective(ScoreType type, int sideToMoveValue, ScoreBound bound, char sideToMove) {
    if (sideToMoveValue == std::numeric_limits<int>::min()) sideToMoveValue = std::numeric_limits<int>::min() + 1;
    if (sideToMove == 'b') {
        ScoreBound flipped = bound;
        if (bound == ScoreBound::LowerBound) flipped = ScoreBound::UpperBound;
        else if (bound == ScoreBound::UpperBound) flipped = ScoreBound::LowerBound;
        return {type, -sideToMoveValue, flipped};
    }
    return {type, sideToMoveValue, bound};
}

std::string formatWhiteScore(const WhitePerspectiveScore& score) {
    std::string prefix;
    if (score.bound == ScoreBound::LowerBound) prefix = "\xE2\x89\xA5"; // ≥
    else if (score.bound == ScoreBound::UpperBound) prefix = "\xE2\x89\xA4"; // ≤
    if (score.type == ScoreType::Mate) {
        if (score.value > 0) return prefix + "#+" + std::to_string(score.value);
        if (score.value < 0) return prefix + "#-" + std::to_string(-score.value);
        return prefix + "#0";
    }
    const double pawns = static_cast<double>(score.value) / 100.0;
    std::ostringstream out;
    out << prefix << std::fixed << std::setprecision(2);
    if (score.value > 0) out << '+';
    out << pawns;
    return out.str();
}

WdlScore toWhitePerspective(const WdlScore& score, char sideToMove) {
    if (sideToMove == 'b') return {score.lossPerMille, score.drawPerMille, score.winPerMille};
    return score;
}

std::string formatWhiteWdl(const WdlScore& score) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1)
        << static_cast<double>(score.winPerMille) / 10.0 << "/"
        << static_cast<double>(score.drawPerMille) / 10.0 << "/"
        << static_cast<double>(score.lossPerMille) / 10.0 << "% W/D/L";
    return out.str();
}

std::vector<std::string> formatPvSan(const chess::Position& root, const std::vector<std::string>& pvUci, std::size_t maxPlies) {
    std::vector<std::string> result;
    chess::Position cursor = root;
    const std::size_t limit = std::min(pvUci.size(), maxPlies);
    result.reserve(limit);
    for (std::size_t i = 0; i < limit; ++i) {
        const auto move = notation::parseUci(cursor, pvUci[i]);
        if (!move) break;
        const auto san = notation::formatSan(cursor, *move);
        if (!san) break;
        const auto next = cursor.played(*move);
        if (!next) break;
        result.push_back(*san);
        cursor = *next;
    }
    return result;
}
}
