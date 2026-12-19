#include "core/notation/game_pgn.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <utility>

namespace zelyrachess::notation {
namespace {

std::string resultFor(const game::Game& game, std::size_t nodeId,
                      std::optional<game::Outcome> resultOverride = std::nullopt) {
    const auto outcome = resultOverride.value_or(game.outcomeAt(nodeId).value_or(game.statusAt(nodeId).outcome));
    switch (outcome) {
    case game::Outcome::Checkmate: {
        const auto position = game.positionAt(nodeId);
        return position && position->sideToMove() == 'w' ? "0-1" : "1-0";
    }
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

std::optional<std::string> formatGamePgn(const game::Game& source, PgnError* error,
                                         std::optional<game::Outcome> resultOverride,
                                         std::optional<std::size_t> resultNodeId,
                                         const std::vector<PgnTag>& additionalTags) {
    PgnGame game;
    game.initialPosition = source.initialPosition();
    game.result = resultFor(source, 0, resultOverride);
    game.hasExplicitResult = true;
    game.tags = {{"Event", "ZelyraChess game"}, {"Site", "?"}, {"Date", "????.??.??"},
                 {"Round", "?"}, {"White", source.whitePlayerName()}, {"Black", source.blackPlayerName()},
                 {"Result", game.result}};
    for (const auto& tag : additionalTags) {
        if (tag.name == "ECO" || tag.name == "Opening" || tag.name == "Variation")
            game.tags.push_back(tag);
    }

    bool variationDepthExceeded = false;
    std::function<PgnLine(std::size_t, std::size_t, bool)> lineFrom;
    lineFrom = [&source, &lineFrom, &variationDepthExceeded](std::size_t firstNode, std::size_t depth, bool includeFirstSiblings = false) {
        PgnLine line;
        if (depth > 32) { variationDepthExceeded = true; return line; }
        auto node = firstNode;
        bool first = true;
        while (true) {
            const auto move = source.moveAt(node);
            if (!move) break;
            PgnPly ply{*move, {}, {}, {}};
            // Siblings are alternative moves from the same parent position.
            // Attach them to this ply, as required by the serializer's RAV model.
            if ((!first || includeFirstSiblings) && source.parentOf(node)) {
                const auto parent = source.parentOf(node);
                if (parent) {
                    const auto siblings = source.childrenOf(*parent);
                    const auto current = std::find(siblings.begin(), siblings.end(), node);
                    if (current != siblings.end())
                        for (auto sibling = std::next(current); sibling != siblings.end(); ++sibling)
                            ply.variations.push_back(lineFrom(*sibling, depth + 1, false));
                }
            }
            line.plies.push_back(std::move(ply));
            const auto children = source.childrenOf(node);
            if (children.empty()) break;
            node = children.front();
            first = false;
        }
        return line;
    };

    const auto roots = source.childrenOf(0);
    if (!roots.empty()) {
        auto endpoint = roots.front();
        while (!source.childrenOf(endpoint).empty()) endpoint = source.childrenOf(endpoint).front();
        std::optional<game::Outcome> endpointOverride;
        if (resultNodeId && *resultNodeId == endpoint) endpointOverride = resultOverride;
        game.result = resultFor(source, endpoint, endpointOverride);
        const auto resultTag = std::find_if(game.tags.begin(), game.tags.end(),
            [](const PgnTag& tag) { return tag.name == "Result"; });
        if (resultTag != game.tags.end()) resultTag->value = game.result;
        game.mainline = lineFrom(roots.front(), 0, true);
        if (game.mainline.plies.empty()) {
            if (error) error->message = "Could not serialize the game tree";
            return std::nullopt;
        }
    } else {
        std::optional<game::Outcome> endpointOverride;
        if (resultNodeId && *resultNodeId == 0) endpointOverride = resultOverride;
        game.result = resultFor(source, 0, endpointOverride);
        const auto resultTag = std::find_if(game.tags.begin(), game.tags.end(),
            [](const PgnTag& tag) { return tag.name == "Result"; });
        if (resultTag != game.tags.end()) resultTag->value = game.result;
    }
    if (variationDepthExceeded) {
        if (error) error->message = "PGN variation nesting exceeds 32";
        return std::nullopt;
    }
    return formatPgn(game, error);
}

} // namespace zelyrachess::notation
