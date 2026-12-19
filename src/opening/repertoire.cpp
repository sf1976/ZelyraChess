#include "opening/repertoire.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <set>
#include <utility>

namespace zelyrachess::opening {
namespace {

std::string foldAscii(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return result;
}

std::optional<std::string_view> tagValue(const notation::PgnGame& game, std::string_view name) {
    const auto found = std::find_if(game.tags.begin(), game.tags.end(), [name](const notation::PgnTag& tag) {
        return tag.name == name;
    });
    if (found == game.tags.end()) return std::nullopt;
    return found->value;
}

} // namespace

Repertoire::Repertoire(std::string name, RepertoireSide side)
    : name_(std::move(name)), side_(side) {}

std::string_view sideName(RepertoireSide side) noexcept {
    return side == RepertoireSide::White ? "White" : "Black";
}

void Repertoire::addLine(const chess::Position& initial, const notation::PgnLine& line) {
    auto position = initial;
    for (const auto& ply : line.plies) {
        for (const auto& variation : ply.variations) addLine(position, variation);
        if (position.sideToMove() == (side_ == RepertoireSide::White ? 'w' : 'b')) {
            auto& candidates = moves_[position.repetitionKey()];
            auto found = std::find_if(candidates.begin(), candidates.end(), [&ply](const MoveCount& item) {
                return item.move == ply.move;
            });
            if (found == candidates.end()) candidates.push_back(MoveCount{ply.move, 1});
            else ++found->lines;
        }
        const auto next = position.played(ply.move);
        if (!next) return; // parser already validates moves; defensive against corrupted callers.
        position = *next;
    }
}

bool Repertoire::addPgn(std::string_view pgn, RepertoireError* outputError) {
    const auto parsed = notation::parsePgn(pgn);
    if (!parsed) {
        if (outputError) *outputError = RepertoireError{"PGN parse error at byte " +
            std::to_string(parsed.error->byteOffset) + ": " + parsed.error->message};
        return false;
    }
    if (parsed.game->initialPosition.isChess960()) {
        if (outputError) *outputError = RepertoireError{"Chess960 PGN is not supported by this repertoire format."};
        return false;
    }
    auto stagedMoves = moves_;
    auto staged = *this;
    staged.moves_ = std::move(stagedMoves);
    staged.addLine(parsed.game->initialPosition, parsed.game->mainline);
    ++staged.importedLines_;
    *this = std::move(staged);
    if (outputError) outputError->message.clear();
    return true;
}

std::vector<RepertoireMove> Repertoire::moves(const chess::Position& position) const {
    std::vector<RepertoireMove> result;
    if (position.isChess960()) return result;
    const auto found = moves_.find(position.repetitionKey());
    if (found == moves_.end()) return result;
    result.reserve(found->second.size());
    for (const auto& item : found->second) result.push_back({item.move, item.lines});
    return result;
}

bool Repertoire::contains(const chess::Position& position, const chess::Move& move) const {
    const auto found = moves_.find(position.repetitionKey());
    if (found == moves_.end() || position.isChess960()) return false;
    return std::any_of(found->second.begin(), found->second.end(), [&move](const MoveCount& item) {
        return item.move == move;
    });
}

bool Repertoire::addOpponentGame(OpponentPreparationReport& report,
    const notation::PgnGame& game, std::string_view opponent, RepertoireError* outputError) const {
    report.opponent = std::string(opponent);
    report.repertoireSide = side_;
    ++report.gamesExamined;
    const auto white = tagValue(game, "White");
    const auto black = tagValue(game, "Black");
    if (!white || !black || foldAscii(opponent).empty()) {
        ++report.gamesSkipped;
        if (outputError) outputError->message = "Game is missing player tags or opponent name.";
        return false;
    }
    const bool opponentIsWhite = foldAscii(*white) == foldAscii(opponent);
    const bool opponentIsBlack = foldAscii(*black) == foldAscii(opponent);
    if (opponentIsWhite == opponentIsBlack) {
        ++report.gamesSkipped;
        if (outputError) outputError->message = "Opponent does not match exactly one player in this game.";
        return false;
    }
    const bool expectedOpponentWhite = side_ == RepertoireSide::Black;
    if (opponentIsWhite != expectedOpponentWhite || game.initialPosition.isChess960()) {
        ++report.gamesSkipped;
        if (outputError) outputError->message = game.initialPosition.isChess960()
            ? "Chess960 opponent games are not supported by this repertoire format."
            : "Opponent played the same color as the selected repertoire.";
        return false;
    }
    ++report.gamesMatched;
    if (outputError) outputError->message.clear();

    std::set<std::string> gameGaps;
    auto position = game.initialPosition;
    for (std::size_t ply = 0; ply < game.mainline.plies.size(); ++ply) {
        const auto move = game.mainline.plies[ply].move;
        if (position.sideToMove() == (side_ == RepertoireSide::White ? 'w' : 'b') && ply > 0 &&
            !contains(position, move)) {
            const auto key = position.repetitionKey();
            const auto signature = key + ":" + std::to_string(move.from) + ":" +
                std::to_string(move.to) + ":" + std::to_string(static_cast<unsigned char>(move.promotion)) +
                ":" + (move.castle ? "1" : "0");
            if (gameGaps.insert(signature).second) {
                auto gap = std::find_if(report.gaps.begin(), report.gaps.end(), [&key, &move](const RepertoireGap& item) {
                    return item.positionKey == key && item.move == move;
                });
                if (gap == report.gaps.end()) {
                    RepertoireGap entry;
                    entry.fen = position.toFen();
                    entry.positionKey = key;
                    entry.move = move;
                    report.gaps.push_back(std::move(entry));
                    gap = std::prev(report.gaps.end());
                }
                ++gap->games;
                if (game.result == "1/2-1/2") ++gap->draws;
                else if ((game.result == "1-0" && side_ == RepertoireSide::White) ||
                         (game.result == "0-1" && side_ == RepertoireSide::Black)) ++gap->wins;
                else if (game.result == "1-0" || game.result == "0-1") ++gap->losses;
                else ++gap->unknown;
            }
        }
        const auto next = position.played(move);
        if (!next) {
            if (outputError) *outputError = RepertoireError{"Opponent game contains a move that is illegal in its position."};
            return false;
        }
        position = *next;
    }
    return true;
}

} // namespace zelyrachess::opening
