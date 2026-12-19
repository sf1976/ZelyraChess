#include "core/game/session.h"
#include "core/notation/uci.h"
#include <algorithm>
#include <charconv>
#include <map>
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
const char* outcomeName(std::optional<Outcome> outcome) {
    if (!outcome) return "none";
    switch (*outcome) {
    case Outcome::DrawAgreed: return "draw_agreed";
    case Outcome::WhiteResigned: return "white_resigned";
    case Outcome::BlackResigned: return "black_resigned";
    default: return "none";
    }
}
std::optional<Outcome> parseOutcome(std::string_view text) {
    if (text == "none") return std::optional<Outcome>{};
    if (text == "draw_agreed") return Outcome::DrawAgreed;
    if (text == "white_resigned") return Outcome::WhiteResigned;
    if (text == "black_resigned") return Outcome::BlackResigned;
    return std::nullopt;
}
std::string encodeHex(std::string_view value) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string encoded;
    encoded.reserve(value.size() * 2);
    for (const unsigned char byte : value) {
        encoded.push_back(digits[byte >> 4]);
        encoded.push_back(digits[byte & 0x0f]);
    }
    return encoded;
}
std::optional<std::string> decodeHex(std::string_view value) {
    if (value.size() % 2 != 0 || value.size() > 512) return std::nullopt;
    const auto digit = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
        if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
        return -1;
    };
    std::string decoded;
    decoded.reserve(value.size() / 2);
    for (std::size_t i = 0; i < value.size(); i += 2) {
        const int hi = digit(value[i]), lo = digit(value[i + 1]);
        if (hi < 0 || lo < 0 || (hi == 0 && lo == 0)) return std::nullopt;
        decoded.push_back(static_cast<char>((hi << 4) | lo));
    }
    if (std::any_of(decoded.begin(), decoded.end(), [](unsigned char ch) { return ch == '\r' || ch == '\n' || ch < 0x20; }))
        return std::nullopt;
    return decoded;
}
}

SessionSnapshot makeSessionSnapshot(const Game& game) {
    SessionSnapshot snapshot{game.initialPosition(),game.allMoves(),game.currentIndex(),game.claimSnapshot(),game.finalOutcome(),false,{},0,std::nullopt};
    snapshot.hasGameTree = true;
    snapshot.selectedNodeId = game.currentNodeId();
    snapshot.rootOutcome = game.outcomeAt(0);
    snapshot.whitePlayerName = game.whitePlayerName();
    snapshot.blackPlayerName = game.blackPlayerName();
    for (std::size_t node = 1; node < game.nodeCount(); ++node) {
        const auto parent = game.parentOf(node);
        const auto parentPosition = parent ? game.positionAt(*parent) : std::nullopt;
        const auto move = game.moveAt(node);
        if (!parent || !parentPosition || !move) continue;
        const auto uci = notation::formatUci(*parentPosition, *move);
        const auto siblings = game.childrenOf(*parent);
        const auto found = std::find(siblings.begin(),siblings.end(),node);
        const auto order = found == siblings.end() ? siblings.size() : static_cast<std::size_t>(std::distance(siblings.begin(),found));
        snapshot.treeNodes.push_back({*parent,order,uci.value_or(std::string{}),game.outcomeAt(node)});
    }
    return snapshot;
}
std::optional<std::string> serializeSession(const Game& game) {
    return serializeSession(makeSessionSnapshot(game));
}
std::optional<std::string> serializeSession(const SessionSnapshot& snapshot) {
    const auto initialFen = snapshot.initial.toFen();
    if (!chess::Position::fromValidatedFen(initialFen, snapshot.initial.isChess960())) return std::nullopt;
    const auto& moves = snapshot.moves;
    if (moves.size() > kMaxSessionMoves || snapshot.index > moves.size()) return std::nullopt;
    if (snapshot.claim && (snapshot.claim->index != moves.size() ||
        (snapshot.claim->active && snapshot.index != snapshot.claim->index))) return std::nullopt;
    if (snapshot.finalOutcome && (snapshot.index != moves.size() || snapshot.claim)) return std::nullopt;
    if (snapshot.finalOutcome && *snapshot.finalOutcome != Outcome::DrawAgreed &&
        *snapshot.finalOutcome != Outcome::WhiteResigned && *snapshot.finalOutcome != Outcome::BlackResigned) return std::nullopt;

    if (snapshot.hasGameTree) {
        if (snapshot.treeNodes.size() > kMaxSessionMoves || snapshot.selectedNodeId > snapshot.treeNodes.size()) return std::nullopt;
        const auto validResult = [](std::optional<Outcome> outcome) {
            return !outcome || *outcome == Outcome::DrawAgreed || *outcome == Outcome::WhiteResigned || *outcome == Outcome::BlackResigned;
        };
        if (!validResult(snapshot.rootOutcome)) return std::nullopt;
        const auto validPlayerName = [](const std::string& value) {
            return value.size() <= 256 && std::none_of(value.begin(), value.end(), [](unsigned char ch) {
                return ch == '\0' || ch == '\r' || ch == '\n' || ch < 0x20;
            });
        };
        if (!validPlayerName(snapshot.whitePlayerName) || !validPlayerName(snapshot.blackPlayerName)) return std::nullopt;
        std::string out = "ZELYRA_SESSION_V5\n";
        out += "initial_fen " + initialFen + "\n";
        out += std::string("variant ") + (snapshot.initial.isChess960() ? "chess960\n" : "standard\n");
        out += "white_name_hex " + encodeHex(snapshot.whitePlayerName) + "\n";
        out += "black_name_hex " + encodeHex(snapshot.blackPlayerName) + "\n";
        out += "selected_node " + std::to_string(snapshot.selectedNodeId) + "\n";
        out += "node_count " + std::to_string(snapshot.treeNodes.size()) + "\n";
        out += std::string("root_result ") + outcomeName(snapshot.rootOutcome) + "\n";
        out += std::string("result ") + outcomeName(snapshot.finalOutcome) + "\n";
        std::string claimName = "none", intended = "none";
        std::size_t claimIndex = 0;
        bool claimActive = false;
        if (snapshot.claim) {
            claimName = snapshot.claim->claim == DrawClaim::Threefold ? "threefold" : "fifty";
            claimIndex = snapshot.claim->index;
            claimActive = snapshot.claim->active;
            if (snapshot.claim->intended) {
                auto cursor = snapshot.initial;
                for (const auto move : snapshot.moves) {
                    const auto next = cursor.played(move);
                    if (!next) return std::nullopt;
                    cursor = *next;
                }
                const auto encoded = notation::formatUci(cursor,*snapshot.claim->intended);
                if (!encoded) return std::nullopt;
                intended = *encoded;
            }
        }
        out += "claim " + claimName + "\n";
        out += "claim_index " + std::to_string(claimIndex) + "\n";
        out += std::string("claim_active ") + (claimActive ? "1\n" : "0\n");
        out += "claim_intended " + intended + "\n";
        for (std::size_t i = 0; i < snapshot.treeNodes.size(); ++i) {
            const auto& node = snapshot.treeNodes[i];
            if (node.parent > i || node.order > i || node.uci.empty() || node.uci.find_first_of(" \t\r\n") != std::string::npos || !validResult(node.finalOutcome)) return std::nullopt;
            out += "node " + std::to_string(i + 1) + " " + std::to_string(node.parent) + " " + std::to_string(node.order) + " " + node.uci + " " + outcomeName(node.finalOutcome) + "\n";
        }
        if (out.size() > kMaxSessionBytes) return std::nullopt;
        return out;
    }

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
        if (lines.size() > kMaxSessionMoves + 16) return std::nullopt;
    }
    if (!lines.empty() && (lines[0] == "ZELYRA_SESSION_V3" || lines[0] == "ZELYRA_SESSION_V4" ||
                           lines[0] == "ZELYRA_SESSION_V5")) {
        const bool version5 = lines[0] == "ZELYRA_SESSION_V5";
        const bool version4 = lines[0] == "ZELYRA_SESSION_V4" || version5;
        const std::size_t offset = version5 ? 3 : version4 ? 1 : 0;
        if (lines.size() < 10 + offset) return std::nullopt;
        auto valueAt = [&](std::size_t line, std::string_view key) -> std::optional<std::string_view> {
            if (line >= lines.size()) return std::nullopt;
            const auto text = lines[line];
            if (text.size() <= key.size() || text.substr(0,key.size()) != key || text[key.size()] != ' ') return std::nullopt;
            return text.substr(key.size() + 1);
        };
        const auto initialText = valueAt(1,"initial_fen");
        const auto variantText = version4 ? valueAt(2,"variant") : std::optional<std::string_view>{};
        const auto whiteNameText = version5 ? valueAt(3,"white_name_hex") : std::optional<std::string_view>{};
        const auto blackNameText = version5 ? valueAt(4,"black_name_hex") : std::optional<std::string_view>{};
        const auto selectedText = valueAt(2 + offset,"selected_node"), countText = valueAt(3 + offset,"node_count");
        const auto rootResultText = valueAt(4 + offset,"root_result"), resultText = valueAt(5 + offset,"result"), claimText = valueAt(6 + offset,"claim");
        const auto claimIndexText = valueAt(7 + offset,"claim_index"), claimActiveText = valueAt(8 + offset,"claim_active"), intendedText = valueAt(9 + offset,"claim_intended");
        std::size_t selected = 0, count = 0, claimIndex = 0;
        if (!initialText || (version4 && (!variantText || (*variantText != "standard" && *variantText != "chess960"))) ||
            (version5 && (!whiteNameText || !blackNameText)) ||
            !selectedText || !countText || !rootResultText || !resultText || !claimText ||
            !claimIndexText || !claimActiveText || !intendedText || !parseSize(*selectedText,selected) ||
            !parseSize(*countText,count) || count > kMaxSessionMoves || !parseSize(*claimIndexText,claimIndex) ||
            lines.size() != count + 10 + offset || (*claimActiveText != "0" && *claimActiveText != "1")) return std::nullopt;
        const bool chess960 = version4 ? *variantText == "chess960" : false;
        const auto initial = chess::Position::fromValidatedFen(*initialText, chess960);
        if (!initial || (version4 && initial->isChess960() != chess960)) return std::nullopt;
        const auto validOutcome = [](std::string_view text) {
            return text == "none" || text == "draw_agreed" || text == "white_resigned" || text == "black_resigned";
        };
        if (!validOutcome(*rootResultText) || !validOutcome(*resultText)) return std::nullopt;
        Game game(*initial);
        if (version5) {
            const auto whiteName = decodeHex(*whiteNameText), blackName = decodeHex(*blackNameText);
            if (!whiteName || !blackName || !game.setPlayerNames(*whiteName, *blackName)) return std::nullopt;
        }
        const auto rootOutcome = parseOutcome(*rootResultText);
        if (*rootResultText != "none" && (!rootOutcome || !game.finish(*rootOutcome))) return std::nullopt;
        for (std::size_t i = 0; i < count; ++i) {
            std::istringstream row{std::string(lines[i + 10 + offset])};
            std::string marker, moveText, nodeOutcomeText;
            std::size_t id = 0, parent = 0, order = 0;
            if (!(row >> marker >> id >> parent >> order >> moveText >> nodeOutcomeText) || marker != "node" || id != i + 1 ||
                parent >= id || !validOutcome(nodeOutcomeText)) return std::nullopt;
            std::string extra;
            if (row >> extra) return std::nullopt;
            if (!game.selectNode(parent)) return std::nullopt;
            const auto move = notation::parseUci(game.position(),moveText);
            if (!move || !game.play(*move) || game.currentNodeId() != id) return std::nullopt;
            if (nodeOutcomeText != "none") {
                const auto outcome = parseOutcome(nodeOutcomeText);
                if (!outcome || !game.finish(*outcome)) return std::nullopt;
            }
        }
        std::map<std::size_t,std::vector<std::pair<std::size_t,std::size_t>>> orderedChildren;
        for (std::size_t i = 0; i < count; ++i) {
            std::istringstream row{std::string(lines[i + 10 + offset])};
            std::string marker, moveText, outcomeText;
            std::size_t id = 0, parent = 0, order = 0;
            if (!(row >> marker >> id >> parent >> order >> moveText >> outcomeText)) return std::nullopt;
            orderedChildren[parent].emplace_back(order,id);
        }
        for (auto& [parent, children] : orderedChildren) {
            std::sort(children.begin(),children.end());
            std::vector<std::size_t> order;
            order.reserve(children.size());
            for (std::size_t i = 0; i < children.size(); ++i) {
                if (children[i].first != i) return std::nullopt;
                order.push_back(children[i].second);
            }
            if (!game.reorderVariations(parent,order)) return std::nullopt;
        }
        if (selected > count || !game.selectNode(selected) ||
            (*claimText != "none" && *claimText != "threefold" && *claimText != "fifty")) return std::nullopt;
        const auto expectedResult = parseOutcome(*resultText);
        if (*resultText != "none" && (!expectedResult || game.finalOutcome() != expectedResult)) return std::nullopt;
        if (*resultText == "none" && game.finalOutcome()) return std::nullopt;
        if (*claimText == "none") {
            if (claimIndex != 0 || *claimActiveText != "0" || *intendedText != "none") return std::nullopt;
        } else {
            if (claimIndex != game.currentIndex() || (*claimActiveText == "1" && game.finalOutcome())) return std::nullopt;
            const auto kind = *claimText == "threefold" ? DrawClaim::Threefold : DrawClaim::FiftyMove;
            std::optional<chess::Move> intended;
            if (*intendedText != "none") {
                intended = notation::parseUci(game.position(),*intendedText);
                if (!intended) return std::nullopt;
            }
            if (!game.claimDraw(kind,intended)) return std::nullopt;
            if (*claimActiveText == "0" && !game.undo()) return std::nullopt;
        }
        return game;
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
