#include "core/game/session.h"
#include <iostream>
#include <string>
#include <vector>

using namespace zelyrachess::chess;
using namespace zelyrachess::game;

namespace {
Position pos(const char* fen) { return *Position::fromValidatedFen(fen); }
}

int main() {
    auto initial = pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Game g(initial);
    // Empty game roundtrip.
    auto emptyData = serializeSession(g);
    if (!emptyData) return 1;
    auto emptyRestored = deserializeSession(*emptyData);
    if (!emptyRestored || emptyRestored->position().toFen() != initial.toFen() || emptyRestored->hasUnsavedChanges()) return 2;

    // Normal game with undo/redo state preserved.
    for (Move m : {Move{12, 28}, Move{52, 36}, Move{6, 21}, Move{57, 42}}) if (!g.play(m)) return 3;
    if (!g.undo() || !g.undo()) return 4;
    auto midData = serializeSession(g);
    if (!midData) return 5;
    auto midRestored = deserializeSession(*midData);
    if (!midRestored) return 6;
    if (midRestored->position().toFen() != g.position().toFen()) return 7;
    if (midRestored->sanHistory() != std::vector<std::string>{"e4", "e5"}) return 8;
    if (!midRestored->canUndo() || !midRestored->canRedo()) return 9;
    if (!midRestored->redo() || midRestored->sanHistory() != std::vector<std::string>{"e4", "e5", "Nf3"}) return 10;

    auto compact = makeSessionSnapshot(g);
    if (serializeSession(compact) != serializeSession(g)) return 21;
    compact.index = compact.moves.size() + 1;
    if (serializeSession(compact)) return 22;

    Game tree(initial);
    if (!tree.play({12,28}) || !tree.play({52,36}) || !tree.undo() || !tree.play({51,35})) return 29;
    const auto selectedVariation = tree.currentNodeId();
    if (!tree.promoteVariation(selectedVariation)) return 32;
    const auto treeData = serializeSession(makeSessionSnapshot(tree));
    auto treeRestored = treeData ? deserializeSession(*treeData) : std::nullopt;
    if (!treeRestored || treeRestored->currentNodeId() != selectedVariation ||
        treeRestored->sanHistory() != std::vector<std::string>{"e4","d5"}) return 30;
    const auto e4Node = treeRestored->parentNodeId();
    if (!e4Node || treeRestored->childrenOf(*e4Node).size() != 2 || !treeRestored->undo() || !treeRestored->redo() ||
        treeRestored->currentNodeId() != treeRestored->childrenOf(*e4Node).front()) return 31;

    // Draw claim with intended move (active and undone states).
    Game fifty(pos("4k3/8/8/8/8/8/8/R3K3 w - - 99 1"));
    if (!fifty.claimDraw(DrawClaim::FiftyMove, Move{0, 8})) return 11;
    auto claimData = serializeSession(fifty);
    if (!claimData) return 12;
    auto claimRestored = deserializeSession(*claimData);
    if (!claimRestored || claimRestored->status().outcome != Outcome::ClaimedFiftyMove || !claimRestored->canUndo() || claimRestored->canRedo()) return 13;
    if (!fifty.undo()) return 14;
    auto undoneClaimData = serializeSession(fifty);
    if (!undoneClaimData) return 15;
    auto undoneClaimRestored = deserializeSession(*undoneClaimData);
    if (!undoneClaimRestored || undoneClaimRestored->status().outcome != Outcome::Ongoing || !undoneClaimRestored->canRedo() || !undoneClaimRestored->redo() ||
        undoneClaimRestored->status().outcome != Outcome::ClaimedFiftyMove) return 16;

    // A long initial FEN remains round-trippable through the session replay format.
    const std::string prefix = "4k3/8/8/8/8/8/8/R3K3 b - - 0 ";
    const auto boundary = Position::fromValidatedFen(prefix + std::string(zelyrachess::chess::kMaxFenBytes - 1 - prefix.size(), '9'));
    if (!boundary) return 17;
    Game extreme(*boundary);
    if (!extreme.play({60, 59}) || extreme.position().toFen().size() != zelyrachess::chess::kMaxFenBytes) return 18;
    auto extremeData = serializeSession(extreme);
    if (!extremeData) return 19;
    auto extremeRestored = deserializeSession(*extremeData);
    if (!extremeRestored || extremeRestored->position().toFen() != extreme.position().toFen()) return 20;

    Game resigned(pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    if (!resigned.play({12,28}) || !resigned.finish(Outcome::WhiteResigned)) return 24;
    const auto resignedData = serializeSession(resigned);
    const auto resignedRestored = resignedData ? deserializeSession(*resignedData) : std::nullopt;
    if (!resignedData || resignedData->find("ZELYRA_SESSION_V5") != 0 || !resignedRestored ||
        resignedRestored->status().outcome != Outcome::WhiteResigned || resignedRestored->position().toFen() != resigned.position().toFen()) return 25;
    Game named(pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    if (!named.setPlayerNames("Müller \"White\"", "Élodie Black") || !named.play({12,28})) return 33;
    const auto namedData = serializeSession(named);
    const auto namedRestored = namedData ? deserializeSession(*namedData) : std::nullopt;
    if (!namedRestored || namedRestored->whitePlayerName() != "Müller \"White\"" ||
        namedRestored->blackPlayerName() != "Élodie Black") return 34;
    constexpr std::string_view legacyV4 = "ZELYRA_SESSION_V4\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nvariant standard\nselected_node 0\nnode_count 0\nroot_result none\nresult none\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\n";
    const auto legacyTree = deserializeSession(legacyV4);
    if (!legacyTree || legacyTree->whitePlayerName() != "?" || legacyTree->blackPlayerName() != "?") return 35;
    Game draw(pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    if (!draw.finish(Outcome::DrawAgreed)) return 26;
    const auto drawData = serializeSession(draw);
    const auto drawRestored = drawData ? deserializeSession(*drawData) : std::nullopt;
    if (!drawRestored || drawRestored->status().outcome != Outcome::DrawAgreed) return 27;
    const auto chess960Start = Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w HAha - 0 1");
    if (!chess960Start || !chess960Start->isChess960()) return 30;
    Game chess960Game(*chess960Start);
    if (!chess960Game.play(Move{4,6,0,true})) return 31;
    const auto chess960Data = serializeSession(chess960Game);
    const auto chess960Restored = chess960Data ? deserializeSession(*chess960Data) : std::nullopt;
    if (!chess960Restored || !chess960Restored->initialPosition().isChess960() ||
        chess960Restored->position().toFen() != chess960Game.position().toFen()) return 32;
    constexpr std::string_view legacyV1 = "ZELYRA_SESSION_V1\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nmoves e2e4\nindex 1\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\n";
    const auto legacy = deserializeSession(legacyV1);
    if (!legacy || legacy->position().sideToMove() != 'b') return 28;

    // Untrusted/corrupted inputs must be rejected cleanly.
    const std::vector<std::string> invalidInputs = {
        "",
        "ZELYRA_SESSION_V2\ninitial_fen 4k3/8/8/8/8/8/8/4K3 w - - 0 1\nmoves -\nindex 0\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\n",
        "ZELYRA_SESSION_V2\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nmoves -\nindex 0\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\nresult checkmate\n",
        "ZELYRA_SESSION_V1\ninitial_fen invalid\nmoves -\nindex 0\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\n",
        // Illegal move e2e5:
        "ZELYRA_SESSION_V1\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nmoves e2e5\nindex 1\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\n",
        // Out-of-bounds index:
        "ZELYRA_SESSION_V1\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nmoves e2e4\nindex 2\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\n",
        // Forged 50-move draw claim when halfmove clock is 0:
        "ZELYRA_SESSION_V1\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nmoves e2e4\nindex 1\nclaim fifty\nclaim_index 1\nclaim_active 1\nclaim_intended none\n",
        // Active claim while index < moveCount (impossible invariant):
        "ZELYRA_SESSION_V1\ninitial_fen 4k3/8/8/8/8/8/8/R3K3 w - - 99 1\nmoves a1a2\nindex 0\nclaim fifty\nclaim_index 1\nclaim_active 1\nclaim_intended none\n",
        // Trailing space in moves:
        "ZELYRA_SESSION_V1\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nmoves e2e4 \nindex 1\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\n",
        // Duplicate key:
        "ZELYRA_SESSION_V1\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nmoves -\nindex 0\nindex 0\nclaim none\nclaim_index 0\nclaim_active 0\n",
        "ZELYRA_SESSION_V3\ninitial_fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\nselected_node 1\nnode_count 1\nroot_result none\nresult none\nclaim none\nclaim_index 0\nclaim_active 0\nclaim_intended none\nnode 1 1 e2e4 none\n",
    };
    for (std::size_t i = 0; i < invalidInputs.size(); ++i) {
        if (deserializeSession(invalidInputs[i])) {
            std::cerr << "Accepted invalid session input #" << i << '\n';
            return 21;
        }
    }
    // Embedded NUL byte and oversized input rejected.
    std::string withNul = *emptyData;
    withNul[5] = '\0';
    if (deserializeSession(withNul)) return 22;
    if (deserializeSession(std::string(kMaxSessionBytes + 1, 'a'))) return 23;

    std::cout << "session serialization passed\n";
}
