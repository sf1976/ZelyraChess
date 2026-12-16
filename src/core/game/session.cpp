#include "core/game/session.h"
#include "core/notation/uci.h"
#include <charconv>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace zelyrachess::game {
namespace {
bool parseSize(std::string_view text, std::size_t& value) {
    if (text.empty()) return false;
    for (char c : text) if (c < '0' || c > '9') return false;
    std::size_t parsed = 0;
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), parsed);
    if (ec != std::errc{} || end != text.data() + text.size()) return false;
    value = parsed;
    return true;
}

std::string_view trimTrailingCr(std::string_view line) {
    if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
    return line;
}
}

SessionSnapshot makeSessionSnapshot(const Game& game) {
    return {game.initialPosition(),game.allMoves(),game.currentIndex(),game.claimSnapshot(),game.finalOutcome()};
}
std::optional<std::string> serializeSession(const Game& game) {
    return serializeSession(makeSessionSnapshot(game));
}
std::optional<std::string> serializeSession(const SessionSnapshot& snapshot) {
    const auto initialFen = snapshot.initial.toFen();
    if (!chess::Position::fromValidatedFen(initialFen)) return std::nullopt;
    const auto& moves = snapshot.moves;
    if (moves.size() > kMaxSessionMoves || snapshot.index > moves.size()) return std::nullopt;
    if (snapshot.claim && (snapshot.claim->index != moves.size() ||
        (snapshot.claim->active && snapshot.index != snapshot.claim->index))) return std::nullopt;
    if (snapshot.finalOutcome && (snapshot.index != moves.size() || snapshot.claim)) return std::nullopt;
    if (snapshot.finalOutcome && *snapshot.finalOutcome != Outcome::DrawAgreed &&
        *snapshot.finalOutcome != Outcome::WhiteResigned && *snapshot.finalOutcome != Outcome::BlackResigned) return std::nullopt;

    std::string movesLine;
    chess::Position cursor = snapshot.initial;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto uci = notation::formatUci(cursor, moves[i]);
        if (!uci) return std::nullopt;
        const auto next = cursor.played(moves[i]);
        if (!next) return std::nullopt;
        if (i) movesLine += ' ';
        movesLine += *uci;
        cursor = *next;
    }
    if (movesLine.empty()) movesLine = "-";

    std::string claimName = "none";
    std::size_t claimIndex = 0;
    bool claimActive = false;
    std::string claimIntended = "none";
    if (const auto claim = snapshot.claim) {
        claimName = claim->claim == DrawClaim::Threefold ? "threefold" : "fifty";
        claimIndex = claim->index;
        claimActive = claim->active;
        if (claim->intended) {
            const auto uci = notation::formatUci(cursor, *claim->intended);
            if (!uci) return std::nullopt;
            claimIntended = *uci;
        }
    }

    std::string out;
    out += "ZELYRA_SESSION_V2\n";
    out += "initial_fen " + initialFen + "\n";
    out += "moves " + movesLine + "\n";
    out += "index " + std::to_string(snapshot.index) + "\n";
    out += "claim " + claimName + "\n";
    out += "claim_index " + std::to_string(claimIndex) + "\n";
    out += "claim_active " + std::string(claimActive ? "1" : "0") + "\n";
    out += "claim_intended " + claimIntended + "\n";
    const auto result = snapshot.finalOutcome;
    const char* resultName = result ? (*result == Outcome::DrawAgreed ? "draw_agreed" : *result == Outcome::WhiteResigned ? "white_resigned" : "black_resigned") : "none";
    out += "result "; out += resultName; out += '\n';
    if (out.size() > kMaxSessionBytes) return std::nullopt;
    return out;
}

std::optional<Game> deserializeSession(std::string_view data) {
    if (data.empty() || data.size() > kMaxSessionBytes) return std::nullopt;
    if (data.find('\0') != std::string_view::npos) return std::nullopt;

    std::vector<std::string_view> lines;
    std::size_t start = 0;
    while (start < data.size()) {
        const auto nl = data.find('\n', start);
        const auto raw = nl == std::string_view::npos ? data.substr(start) : data.substr(start, nl - start);
        lines.push_back(trimTrailingCr(raw));
        if (nl == std::string_view::npos) break;
        start = nl + 1;
        if (lines.size() > 16) return std::nullopt;
    }
    const bool version1 = lines.size() == 8 && lines[0] == "ZELYRA_SESSION_V1";
    const bool version2 = lines.size() == 9 && lines[0] == "ZELYRA_SESSION_V2";
    if (!version1 && !version2) return std::nullopt;

    std::unordered_map<std::string_view, std::string_view> fields;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const auto space = lines[i].find(' ');
        if (space == std::string_view::npos || space == 0 || space + 1 >= lines[i].size()) return std::nullopt;
        const auto key = lines[i].substr(0, space);
        const auto value = lines[i].substr(space + 1);
        if (!fields.emplace(key, value).second) return std::nullopt;
    }

    const auto require = [&](std::string_view key) -> std::optional<std::string_view> {
        const auto it = fields.find(key);
        if (it == fields.end()) return std::nullopt;
        return it->second;
    };

    const auto initialFenText = require("initial_fen");
    const auto movesText = require("moves");
    const auto indexText = require("index");
    const auto claimText = require("claim");
    const auto claimIndexText = require("claim_index");
    const auto claimActiveText = require("claim_active");
    const auto claimIntendedText = require("claim_intended");
    const auto resultText = version2 ? require("result") : std::optional<std::string_view>("none");
    if (!initialFenText || !movesText || !indexText || !claimText || !claimIndexText || !claimActiveText || !claimIntendedText)
        return std::nullopt;
    if (!resultText) return std::nullopt;

    const auto initial = chess::Position::fromValidatedFen(*initialFenText);
    if (!initial) return std::nullopt;
    Game game(*initial);

    std::size_t moveCount = 0;
    if (*movesText != "-") {
        std::size_t pos = 0;
        while (pos < movesText->size()) {
            const auto nextSpace = movesText->find(' ', pos);
            const auto token = nextSpace == std::string_view::npos ? movesText->substr(pos) : movesText->substr(pos, nextSpace - pos);
            if (token.empty()) return std::nullopt;
            if (++moveCount > kMaxSessionMoves) return std::nullopt;
            const auto move = notation::parseUci(game.position(), token);
            if (!move || !game.play(*move)) return std::nullopt;
            if (nextSpace == std::string_view::npos) break;
            pos = nextSpace + 1;
            if (pos == movesText->size()) return std::nullopt;
        }
    }

    std::size_t index = 0;
    std::size_t claimIndex = 0;
    if (!parseSize(*indexText, index) || index > moveCount) return std::nullopt;
    if (!parseSize(*claimIndexText, claimIndex)) return std::nullopt;
    if (*claimActiveText != "0" && *claimActiveText != "1") return std::nullopt;
    const bool claimActive = (*claimActiveText == "1");

    if (*claimText == "none") {
        if (claimIndex != 0 || claimActive || *claimIntendedText != "none") return std::nullopt;
    } else if (*claimText == "threefold" || *claimText == "fifty") {
        if (claimIndex != moveCount) return std::nullopt;
        if (claimActive && index != moveCount) return std::nullopt;
        const auto kind = *claimText == "threefold" ? DrawClaim::Threefold : DrawClaim::FiftyMove;
        std::optional<chess::Move> intended;
        if (*claimIntendedText != "none") {
            intended = notation::parseUci(game.position(), *claimIntendedText);
            if (!intended) return std::nullopt;
        }
        if (!game.claimDraw(kind, intended)) return std::nullopt;
        if (!claimActive && !game.undo()) return std::nullopt;
    } else {
        return std::nullopt;
    }

    while (game.currentIndex() > index) {
        if (!game.undo()) return std::nullopt;
    }
    if (game.currentIndex() != index) return std::nullopt;
    if (*resultText != "none") {
        if (index != moveCount || *claimText != "none") return std::nullopt;
        const auto result = *resultText == "draw_agreed" ? Outcome::DrawAgreed :
            *resultText == "white_resigned" ? Outcome::WhiteResigned :
            *resultText == "black_resigned" ? Outcome::BlackResigned : Outcome::Ongoing;
        if (result == Outcome::Ongoing || !game.finish(result)) return std::nullopt;
    }
    return game;
}
}
