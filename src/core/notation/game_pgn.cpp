#include "core/notation/game_pgn.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <utility>

namespace zelyrachess::notation {
namespace {

std::string resultFor(const game::Game& game) {
    const auto outcome = game.finalOutcome().value_or(game.status().outcome);
    switch (outcome) {
    case game::Outcome::Checkmate: return game.position().sideToMove() == 'w' ? "0-1" : "1-0";
    case game::Outcome::WhiteResigned: return "0-1";
    case game::Outcome::BlackResigned: return "1-0";
    case game::Outcome::Stalemate:
    case game::Outcome::SeventyFiveMove:
    case game::Outcome::FivefoldRepetition:
    case game::Outcome::InsufficientMaterial:
    case game::Outcome::DeadPosition:
    case game::Outcome::ClaimedThreefold:
    case game::Outcome::ClaimedFiftyMove:
    case game::Outcome::DrawAgreed: return "1/2-1/2";
    case game::Outcome::Ongoing: return "*";
    }
    return "*";
}

} // namespace

std::optional<std::string> formatGamePgn(const game::Game& source, PgnError* error) {
    PgnGame game;
    game.initialPosition = source.initialPosition();
    game.result = resultFor(source);
    game.hasExplicitResult = true;
    game.tags = {{"Event", "ZelyraChess game"}, {"Site", "?"}, {"Date", "????.??.??"},
                 {"Round", "?"}, {"White", "?"}, {"Black", "?"}, {"Result", game.result}};

    bool variationDepthExceeded = false;
    std::function<PgnLine(std::size_t, std::size_t)> lineFrom;
    lineFrom = [&source, &lineFrom, &variationDepthExceeded](std::size_t firstNode, std::size_t depth) {
        PgnLine line;
        if (depth > 32) { variationDepthExceeded = true; return line; }
        auto node = firstNode;
        while (true) {
            const auto move = source.moveAt(node);
            if (!move) break;
            PgnPly ply{*move, {}, {}, {}};
            // Siblings are alternative moves from the same parent position.
            // Attach them to this ply, as required by the serializer's RAV model.
            if (const auto parent = source.parentOf(node)) {
                const auto siblings = source.childrenOf(*parent);
                const auto current = std::find(siblings.begin(), siblings.end(), node);
                if (current != siblings.end())
                    for (auto sibling = std::next(current); sibling != siblings.end(); ++sibling)
                        ply.variations.push_back(lineFrom(*sibling, depth + 1));
            }
            line.plies.push_back(std::move(ply));
            const auto children = source.childrenOf(node);
            if (children.empty()) break;
            node = children.front();
        }
        return line;
    };

    const auto roots = source.childrenOf(0);
    if (!roots.empty()) {
        game.mainline = lineFrom(roots.front(), 0);
        if (game.mainline.plies.empty()) {
            if (error) error->message = "Could not serialize the game tree";
            return std::nullopt;
        }
        for (std::size_t index = 1; index < roots.size(); ++index)
            game.mainline.plies.front().variations.push_back(lineFrom(roots[index], 1));
    }
    if (variationDepthExceeded) {
        if (error) error->message = "PGN variation nesting exceeds 32";
        return std::nullopt;
    }
    return formatPgn(game, error);
}

} // namespace zelyrachess::notation
