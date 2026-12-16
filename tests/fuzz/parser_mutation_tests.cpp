#include "core/chess/position.h"
#include "core/game/session.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include <array>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <vector>

using namespace zelyrachess::chess;
using namespace zelyrachess::game;
using namespace zelyrachess::notation;

namespace {
std::string mutate(std::string input, std::mt19937& rng, std::size_t maxLen) {
    const unsigned mutations = 1 + rng() % 10;
    for (unsigned j = 0; j < mutations; ++j) {
        switch (rng() % 3) {
        case 0:
            if (!input.empty()) input.erase(rng() % input.size(), 1);
            break;
        case 1:
            if (input.size() < maxLen)
                input.insert(input.begin() + static_cast<std::ptrdiff_t>(rng() % (input.size() + 1)),
                    static_cast<char>(rng() & 255));
            break;
        case 2:
            if (!input.empty()) input[rng() % input.size()] = static_cast<char>(rng() & 255);
            break;
        }
    }
    return input;
}
}

int main() {
    const std::array<Position, 4> positions = {
        *Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),
        *Position::fromValidatedFen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"),
        *Position::fromValidatedFen("4k3/P7/8/3pP3/8/8/8/1N2KN2 w - d6 0 1"),
        *Position::fromValidatedFen("4k3/8/8/8/8/8/8/R3K3 w - - 99 1"),
    };

    // 1. SAN parser deterministic mutation test.
    {
        constexpr std::array<std::string_view, 10> seeds = {
            "e4", "Nf3", "O-O", "O-O-O", "exd6", "a8=Q+", "Nb1d2", "Qg7#", "e2e4", ""
        };
        std::mt19937 rng(0x5A400D01u);
        for (unsigned i = 0; i < 15000; ++i) {
            const auto& pos = positions[rng() % positions.size()];
            const auto input = mutate(std::string(seeds[rng() % seeds.size()]), rng, 32);
            const auto move = parseSan(pos, input);
            if (!move) continue;
            const auto formatted = formatSan(pos, *move);
            if (!formatted || *formatted != input) {
                std::cerr << "SAN roundtrip mismatch at iteration " << i << '\n';
                return 1;
            }
        }
    }

    // 2. UCI parser deterministic mutation test.
    {
        constexpr std::array<std::string_view, 9> seeds = {
            "e2e4", "e1g1", "e1c1", "e5d6", "a7a8q", "a7a8n", "0000", "e2e4x", ""
        };
        std::mt19937 rng(0x5C100D02u);
        for (unsigned i = 0; i < 15000; ++i) {
            const auto& pos = positions[rng() % positions.size()];
            const auto input = mutate(std::string(seeds[rng() % seeds.size()]), rng, 16);
            const auto move = parseUci(pos, input);
            if (!move) continue;
            const auto formatted = formatUci(pos, *move);
            if (!formatted || *formatted != input) {
                std::cerr << "UCI roundtrip mismatch at iteration " << i << '\n';
                return 2;
            }
        }
    }

    // 3. Session parser deterministic mutation test.
    {
        std::vector<std::string> sessionSeeds;
        Game g1(positions[0]);
        sessionSeeds.push_back(*serializeSession(g1));
        g1.play({12, 28});
        g1.play({52, 36});
        g1.undo();
        sessionSeeds.push_back(*serializeSession(g1));
        Game g2(positions[3]);
        g2.claimDraw(DrawClaim::FiftyMove, Move{0, 8});
        sessionSeeds.push_back(*serializeSession(g2));
        sessionSeeds.push_back("");

        std::mt19937 rng(0x5E551003u);
        for (unsigned i = 0; i < 15000; ++i) {
            const auto input = mutate(sessionSeeds[rng() % sessionSeeds.size()], rng, 1024);
            const auto restored = deserializeSession(input);
            if (!restored) continue;
            const auto canonical = serializeSession(*restored);
            if (!canonical) {
                std::cerr << "Session re-serialization failed at iteration " << i << '\n';
                return 3;
            }
            const auto roundtrip = deserializeSession(*canonical);
            if (!roundtrip || roundtrip->position().toFen() != restored->position().toFen() ||
                roundtrip->sanHistory() != restored->sanHistory() ||
                roundtrip->status().outcome != restored->status().outcome ||
                roundtrip->canUndo() != restored->canUndo() ||
                roundtrip->canRedo() != restored->canRedo()) {
                std::cerr << "Session roundtrip mismatch at iteration " << i << '\n';
                return 4;
            }
        }
    }

    std::cout << "Parser mutations: 45000 inputs (SAN/UCI/Session) passed\n";
}
