#pragma once

#include "core/chess/position.h"

#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::tablebase {

enum class Wdl { Loss, BlessedLoss, Draw, CursedWin, Win };

enum class ProbeStatus {
    Success,
    WdlOnly,
    NotConfigured,
    UnsupportedVariant,
    CastlingRights,
    TooManyPieces,
    InvalidPosition,
    AutomaticDraw75MoveRule,
    Checkmate,
    Stalemate,
    ProbeFailed
};

struct Configuration final {
    bool ready = false;
    unsigned largestSupported = 0;
    std::string message;
};

struct Continuation {
    chess::Move move;
    Wdl whiteWdl;
    std::optional<unsigned> distanceToZero;
    bool zeroing = false;
};

struct Probe final {
    ProbeStatus status = ProbeStatus::NotConfigured;
    unsigned largestSupported = 0;
    std::optional<Wdl> whiteWdl;
    std::optional<unsigned> distanceToZero;
    std::optional<chess::Move> bestMove;
    std::vector<Continuation> continuations;
    std::string message;
};

// Fathom maintains process-global tablebase state. These entry points serialize
// configuration and probing so callers can safely run them on worker threads.
[[nodiscard]] Configuration configureSyzygy(const std::vector<std::string>& directories);
[[nodiscard]] Probe probeSyzygy(const std::vector<std::string>& directories,
                                const chess::Position& position);

} // namespace zelyrachess::tablebase
