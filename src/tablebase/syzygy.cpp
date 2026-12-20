#include "tablebase/syzygy.h"

#include "core/notation/uci.h"
#include "tbprobe.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <mutex>
#include <sstream>
#include <string_view>

namespace zelyrachess::tablebase {
namespace {

struct SharedFathomState final {
    std::mutex mutex;
    std::string configuredPath;
    bool initialized = false;
    bool ready = false;
    unsigned largestSupported = 0;

    ~SharedFathomState() {
        if (initialized) tb_free();
    }
};

SharedFathomState& sharedState() {
    static SharedFathomState state;
    return state;
}

std::optional<std::string> joinedPath(const std::vector<std::string>& directories) {
    if (directories.empty()) return std::nullopt;
    std::string result;
    for (const auto& directory : directories) {
        if (directory.empty() || directory.find(':') != std::string::npos) return std::nullopt;
        std::error_code error;
        if (!std::filesystem::is_directory(directory, error) || error) return std::nullopt;
        if (!result.empty()) result.push_back(':');
        result += directory;
    }
    return result;
}

Configuration configureLocked(SharedFathomState& state,
                              const std::vector<std::string>& directories) {
    const auto path = joinedPath(directories);
    if (!path) {
        return {false, 0, directories.empty()
            ? "No Syzygy directories are configured."
            : "A Syzygy path is invalid or is not a directory."};
    }
    if (state.initialized && state.configuredPath == *path) {
        return {state.ready, state.largestSupported,
                state.ready ? std::string{} : "No supported Syzygy files were found in the selected directories."};
    }

    // tb_init replaces Fathom's prior path and file state under its own API.
    const bool initialized = tb_init(path->c_str());
    state.configuredPath = *path;
    state.initialized = initialized;
    state.largestSupported = initialized ? TB_LARGEST : 0;
    state.ready = initialized && state.largestSupported >= 3;
    if (!initialized) return {false, 0, "Fathom could not initialize the selected tablebase directories."};
    if (!state.ready) return {false, 0, "No supported Syzygy files were found in the selected directories."};
    return {true, state.largestSupported, {}};
}

std::optional<unsigned> enPassantSquare(const chess::Position& position) {
    std::istringstream fen(position.toFen());
    std::array<std::string, 6> fields;
    for (auto& field : fields) if (!(fen >> field)) return std::nullopt;
    if (fields[3] == "-") return 0U;
    if (fields[3].size() != 2 || fields[3][0] < 'a' || fields[3][0] > 'h' ||
        fields[3][1] < '1' || fields[3][1] > '8') return std::nullopt;
    const unsigned file = static_cast<unsigned>(fields[3][0] - 'a');
    const unsigned rank = static_cast<unsigned>(fields[3][1] - '1');
    return rank * 8U + file;
}

bool hasCastlingRights(const chess::Position& position) {
    std::istringstream fen(position.toFen());
    std::string board, turn, castling;
    return !(fen >> board >> turn >> castling) || castling != "-";
}

struct Bitboards final {
    std::uint64_t white = 0;
    std::uint64_t black = 0;
    std::uint64_t kings = 0;
    std::uint64_t queens = 0;
    std::uint64_t rooks = 0;
    std::uint64_t bishops = 0;
    std::uint64_t knights = 0;
    std::uint64_t pawns = 0;
    unsigned pieces = 0;
};

Bitboards toBitboards(const chess::Position& position) {
    Bitboards boards;
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            const char piece = position.at(file, rank);
            if (piece == '\0') continue;
            const auto square = static_cast<unsigned>(rank * 8 + file);
            const std::uint64_t bit = std::uint64_t{1} << square;
            const char type = static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));
            if (std::isupper(static_cast<unsigned char>(piece))) boards.white |= bit;
            else boards.black |= bit;
            switch (type) {
            case 'K': boards.kings |= bit; break;
            case 'Q': boards.queens |= bit; break;
            case 'R': boards.rooks |= bit; break;
            case 'B': boards.bishops |= bit; break;
            case 'N': boards.knights |= bit; break;
            case 'P': boards.pawns |= bit; break;
            default: break;
            }
            ++boards.pieces;
        }
    }
    return boards;
}

Wdl toWdl(unsigned fathomWdl) {
    switch (fathomWdl) {
    case TB_LOSS: return Wdl::Loss;
    case TB_BLESSED_LOSS: return Wdl::BlessedLoss;
    case TB_DRAW: return Wdl::Draw;
    case TB_CURSED_WIN: return Wdl::CursedWin;
    default: return Wdl::Win;
    }
}

Wdl forWhite(Wdl wdl, char sideToMove) {
    if (sideToMove == 'w') return wdl;
    switch (wdl) {
    case Wdl::Loss: return Wdl::Win;
    case Wdl::BlessedLoss: return Wdl::CursedWin;
    case Wdl::Draw: return Wdl::Draw;
    case Wdl::CursedWin: return Wdl::BlessedLoss;
    case Wdl::Win: return Wdl::Loss;
    }
    return Wdl::Draw;
}

std::optional<chess::Move> legalMoveFromResult(const chess::Position& position,
                                               unsigned from, unsigned to,
                                               unsigned promotes) {
    if (from >= 64 || to >= 64) return std::nullopt;
    std::string uci;
    uci.push_back(static_cast<char>('a' + from % 8));
    uci.push_back(static_cast<char>('1' + from / 8));
    uci.push_back(static_cast<char>('a' + to % 8));
    uci.push_back(static_cast<char>('1' + to / 8));
    switch (promotes) {
    case TB_PROMOTES_QUEEN: uci.push_back('q'); break;
    case TB_PROMOTES_ROOK: uci.push_back('r'); break;
    case TB_PROMOTES_BISHOP: uci.push_back('b'); break;
    case TB_PROMOTES_KNIGHT: uci.push_back('n'); break;
    case TB_PROMOTES_NONE: break;
    default: return std::nullopt;
    }
    return notation::parseUci(position, uci);
}

ProbeStatus terminalStatus(const chess::Position& position) {
    if (!position.legalMoves().empty()) return ProbeStatus::Success;
    return position.inCheck(position.sideToMove()) ? ProbeStatus::Checkmate : ProbeStatus::Stalemate;
}

} // namespace

Configuration configureSyzygy(const std::vector<std::string>& directories) {
    auto& state = sharedState();
    std::lock_guard lock(state.mutex);
    return configureLocked(state, directories);
}

Probe probeSyzygy(const std::vector<std::string>& directories,
                  const chess::Position& position) {
    Probe result;
    if (position.isChess960()) {
        result.status = ProbeStatus::UnsupportedVariant;
        result.message = "Syzygy probing is currently limited to standard chess.";
        return result;
    }
    if (!position.structurallyValid()) {
        result.status = ProbeStatus::InvalidPosition;
        result.message = "The position is structurally invalid.";
        return result;
    }
    if (hasCastlingRights(position)) {
        result.status = ProbeStatus::CastlingRights;
        result.message = "Syzygy cannot be probed while either side retains castling rights.";
        return result;
    }

    const auto terminal = terminalStatus(position);
    if (terminal != ProbeStatus::Success) {
        result.status = terminal;
        result.whiteWdl = terminal == ProbeStatus::Checkmate
            ? std::optional<Wdl>(position.sideToMove() == 'w' ? Wdl::Loss : Wdl::Win)
            : std::optional<Wdl>(Wdl::Draw);
        result.message = terminal == ProbeStatus::Checkmate ? "Checkmate." : "Stalemate.";
        return result;
    }
    if (position.halfmoveClock() >= 150) {
        result.status = ProbeStatus::AutomaticDraw75MoveRule;
        result.whiteWdl = Wdl::Draw;
        result.message = "The automatic 75-move draw rule applies.";
        return result;
    }

    const auto ep = enPassantSquare(position);
    if (!ep) {
        result.status = ProbeStatus::InvalidPosition;
        result.message = "The en-passant field could not be decoded.";
        return result;
    }

    auto& state = sharedState();
    std::lock_guard lock(state.mutex);
    const auto configuration = configureLocked(state, directories);
    if (!configuration.ready) {
        result.status = ProbeStatus::NotConfigured;
        result.message = configuration.message;
        return result;
    }
    result.largestSupported = configuration.largestSupported;

    const auto boards = toBitboards(position);
    if (boards.pieces > state.largestSupported) {
        result.status = ProbeStatus::TooManyPieces;
        result.message = "The selected tablebases do not cover this number of pieces.";
        return result;
    }

    const auto halfmove = position.halfmoveClock();
    const unsigned rule50 = std::min(halfmove, 149U);
    const unsigned turn = position.sideToMove() == 'w' ? 1U : 0U;
    std::array<unsigned, TB_MAX_MOVES> candidates;
    candidates.fill(TB_RESULT_FAILED);
    const unsigned root = tb_probe_root(boards.white, boards.black, boards.kings,
        boards.queens, boards.rooks, boards.bishops, boards.knights, boards.pawns,
        rule50, 0, *ep, turn != 0, candidates.data());

    if (root == TB_RESULT_CHECKMATE || root == TB_RESULT_STALEMATE) {
        result.status = root == TB_RESULT_CHECKMATE ? ProbeStatus::Checkmate : ProbeStatus::Stalemate;
        result.whiteWdl = root == TB_RESULT_CHECKMATE
            ? std::optional<Wdl>(position.sideToMove() == 'w' ? Wdl::Loss : Wdl::Win)
            : std::optional<Wdl>(Wdl::Draw);
        result.message = root == TB_RESULT_CHECKMATE ? "Checkmate." : "Stalemate.";
        return result;
    }

    if (root != TB_RESULT_FAILED) {
        result.status = ProbeStatus::Success;
        result.whiteWdl = forWhite(toWdl(TB_GET_WDL(root)), position.sideToMove());
        result.distanceToZero = TB_GET_DTZ(root);
        const auto move = legalMoveFromResult(position, TB_GET_FROM(root), TB_GET_TO(root),
                                               TB_GET_PROMOTES(root));
        if (!move || !position.played(*move)) {
            result.status = ProbeStatus::ProbeFailed;
            result.whiteWdl.reset();
            result.distanceToZero.reset();
            result.message = "Fathom returned a move that failed ZelyraChess legal-move validation.";
            return result;
        }
        result.bestMove = *move;
        for (const auto candidate : candidates) {
            if (candidate == TB_RESULT_FAILED) break;
            const auto legal = legalMoveFromResult(position, TB_GET_FROM(candidate), TB_GET_TO(candidate),
                                                    TB_GET_PROMOTES(candidate));
            const auto next = legal ? position.played(*legal) : std::nullopt;
            if (!next || TB_GET_WDL(candidate) > TB_WIN) continue;
            result.continuations.push_back({*legal, forWhite(toWdl(TB_GET_WDL(candidate)), position.sideToMove()),
                                             TB_GET_DTZ(candidate), next->halfmoveClock() == 0});
        }

        return result;
    }

    TbRootMoves moves{};
    if (tb_probe_root_wdl(boards.white, boards.black, boards.kings,
            boards.queens, boards.rooks, boards.bishops, boards.knights, boards.pawns,
            rule50, 0, *ep, turn != 0, true, &moves) != 0 && moves.size > 0) {
        const TbRootMove* best = &moves.moves[0];
        for (unsigned index = 1; index < moves.size; ++index)
            if (moves.moves[index].tbRank > best->tbRank) best = &moves.moves[index];
        const auto rankedWdl = [](int rank) {
            return rank >= 1000 ? Wdl::Win : rank >= 899 ? Wdl::CursedWin
                : rank <= -1000 ? Wdl::Loss : rank <= -899 ? Wdl::BlessedLoss : Wdl::Draw;
        };
        const auto move = legalMoveFromResult(position, TB_MOVE_FROM(best->move),
            TB_MOVE_TO(best->move), TB_MOVE_PROMOTES(best->move));
        if (!move || !position.played(*move)) {
            result.status = ProbeStatus::ProbeFailed;
            result.message = "Fathom returned a WDL move that failed legal-move validation.";
            return result;
        }
        result.status = ProbeStatus::WdlOnly;
        result.whiteWdl = forWhite(rankedWdl(best->tbRank), position.sideToMove());
        result.bestMove = *move;
        for (unsigned index = 0; index < moves.size && index < TB_MAX_MOVES; ++index) {
            const auto& candidate = moves.moves[index];
            const auto legal = legalMoveFromResult(position, TB_MOVE_FROM(candidate.move),
                                                   TB_MOVE_TO(candidate.move), TB_MOVE_PROMOTES(candidate.move));
            const auto next = legal ? position.played(*legal) : std::nullopt;
            if (!next) continue;
            result.continuations.push_back({*legal, forWhite(rankedWdl(candidate.tbRank), position.sideToMove()),
                                             std::nullopt, next->halfmoveClock() == 0});
        }
        result.message = "Only WDL data was available; DTZ data could not be probed.";
        return result;
    }

    result.status = ProbeStatus::ProbeFailed;
    result.message = "No usable Syzygy data covered this position; files may be missing, incomplete, or unreadable.";
    return result;
}

} // namespace zelyrachess::tablebase
