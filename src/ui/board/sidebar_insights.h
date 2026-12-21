#pragma once

#include "core/chess/position.h"
#include "core/notation/san.h"

#include <QObject>
#include <QString>
#include <array>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace zelyrachess::ui {

struct OpeningTelemetry {
    int whiteDevelopedMinors = 0;
    int blackDevelopedMinors = 0;
    int whiteCenterPawns = 0;
    int blackCenterPawns = 0;
    bool whiteCanCastle = false;
    bool blackCanCastle = false;
    int fullMove = 1;
};

struct EndgameTelemetry {
    QString classification;
    int totalPieces = 0;
    int whitePassedPawns = 0;
    int blackPassedPawns = 0;
    int whiteIsolatedPawns = 0;
    int blackIsolatedPawns = 0;
    int whiteDoubledPawns = 0;
    int blackDoubledPawns = 0;
    int whiteKingCenterDist = 0;
    int blackKingCenterDist = 0;
    unsigned halfmoveClock = 0;
};

struct TrainingTelemetry {
    int legalMoves = 0;
    int checkingMoves = 0;
    int captureMoves = 0;
    int promotionMoves = 0;
    bool inCheck = false;
    QString tacticalHint;
};

[[nodiscard]] inline std::array<char, 64> parseFenBoard64(const chess::Position& pos) {
    std::array<char, 64> board{};
    board.fill('.');
    const std::string fen = pos.toFen();
    int rank = 7;
    int file = 0;
    for (char ch : fen) {
        if (ch == ' ') break;
        if (ch == '/') {
            --rank;
            file = 0;
        } else if (ch >= '1' && ch <= '8') {
            file += (ch - '0');
        } else {
            if (rank >= 0 && rank < 8 && file >= 0 && file < 8) {
                board[static_cast<std::size_t>(rank * 8 + file)] = ch;
            }
            ++file;
        }
    }
    return board;
}

[[nodiscard]] inline OpeningTelemetry computeOpeningTelemetry(const chess::Position& pos) {
    OpeningTelemetry t;
    const auto board = parseFenBoard64(pos);
    // Count minor pieces (N, B) not on their home squares (b1,c1,f1,g1 for White; b8,c8,f8,g8 for Black)
    int whiteMinorsTotal = 0, whiteMinorsHome = 0;
    int blackMinorsTotal = 0, blackMinorsHome = 0;
    for (int sq = 0; sq < 64; ++sq) {
        const char p = board[static_cast<std::size_t>(sq)];
        const int r = sq / 8;
        const int f = sq % 8;
        if (p == 'N' || p == 'B') {
            ++whiteMinorsTotal;
            if (r == 0 && (f == 1 || f == 2 || f == 5 || f == 6)) ++whiteMinorsHome;
        } else if (p == 'n' || p == 'b') {
            ++blackMinorsTotal;
            if (r == 7 && (f == 1 || f == 2 || f == 5 || f == 6)) ++blackMinorsHome;
        } else if (p == 'P' && (r == 3 || r == 4) && (f >= 2 && f <= 5)) {
            ++t.whiteCenterPawns;
        } else if (p == 'p' && (r == 3 || r == 4) && (f >= 2 && f <= 5)) {
            ++t.blackCenterPawns;
        }
    }
    t.whiteDevelopedMinors = std::max(0, whiteMinorsTotal - whiteMinorsHome);
    t.blackDevelopedMinors = std::max(0, blackMinorsTotal - blackMinorsHome);
    const std::string fen = pos.toFen();
    const auto sp1 = fen.find(' ');
    const auto sp2 = sp1 == std::string::npos ? std::string::npos : fen.find(' ', sp1 + 1);
    const auto sp3 = sp2 == std::string::npos ? std::string::npos : fen.find(' ', sp2 + 1);
    if (sp2 != std::string::npos && sp3 != std::string::npos) {
        const std::string castling = fen.substr(sp2 + 1, sp3 - sp2 - 1);
        t.whiteCanCastle = castling.find('K') != std::string::npos || castling.find('Q') != std::string::npos;
        t.blackCanCastle = castling.find('k') != std::string::npos || castling.find('q') != std::string::npos;
    }
    return t;
}

[[nodiscard]] inline EndgameTelemetry computeEndgameTelemetry(const chess::Position& pos) {
    EndgameTelemetry e;
    e.halfmoveClock = pos.halfmoveClock();
    const auto board = parseFenBoard64(pos);

    int wQ = 0, bQ = 0, wR = 0, bR = 0, wB = 0, bB = 0, wN = 0, bN = 0, wP = 0, bP = 0;
    int wBLight = 0, wBDark = 0, bBLight = 0, bBDark = 0;
    std::array<int, 8> wPawnFiles{}, bPawnFiles{};
    int wKingSq = 4, bKingSq = 60;

    for (int sq = 0; sq < 64; ++sq) {
        const char p = board[static_cast<std::size_t>(sq)];
        if (p == '.') continue;
        ++e.totalPieces;
        const int r = sq / 8;
        const int f = sq % 8;
        const bool light = ((r + f) % 2) == 1;
        switch (p) {
        case 'Q': ++wQ; break;
        case 'q': ++bQ; break;
        case 'R': ++wR; break;
        case 'r': ++bR; break;
        case 'B': ++wB; if (light) ++wBLight; else ++wBDark; break;
        case 'b': ++bB; if (light) ++bBLight; else ++bBDark; break;
        case 'N': ++wN; break;
        case 'n': ++bN; break;
        case 'P': ++wP; ++wPawnFiles[static_cast<std::size_t>(f)]; break;
        case 'p': ++bP; ++bPawnFiles[static_cast<std::size_t>(f)]; break;
        case 'K': wKingSq = sq; break;
        case 'k': bKingSq = sq; break;
        default: break;
        }
    }

    auto centerDist = [](int sq) {
        const int r = sq / 8;
        const int f = sq % 8;
        const int dr = std::min(std::abs(r - 3), std::abs(r - 4));
        const int df = std::min(std::abs(f - 3), std::abs(f - 4));
        return dr + df;
    };
    e.whiteKingCenterDist = centerDist(wKingSq);
    e.blackKingCenterDist = centerDist(bKingSq);

    // Doubled & isolated pawns
    for (int f = 0; f < 8; ++f) {
        const auto fi = static_cast<std::size_t>(f);
        if (wPawnFiles[fi] > 1) e.whiteDoubledPawns += (wPawnFiles[fi] - 1);
        if (bPawnFiles[fi] > 1) e.blackDoubledPawns += (bPawnFiles[fi] - 1);
        const bool wLeft = f > 0 && wPawnFiles[fi - 1] > 0;
        const bool wRight = f < 7 && wPawnFiles[fi + 1] > 0;
        if (wPawnFiles[fi] > 0 && !wLeft && !wRight) e.whiteIsolatedPawns += wPawnFiles[fi];
        const bool bLeft = f > 0 && bPawnFiles[fi - 1] > 0;
        const bool bRight = f < 7 && bPawnFiles[fi + 1] > 0;
        if (bPawnFiles[fi] > 0 && !bLeft && !bRight) e.blackIsolatedPawns += bPawnFiles[fi];
    }

    // Passed pawns
    for (int sq = 0; sq < 64; ++sq) {
        const char p = board[static_cast<std::size_t>(sq)];
        const int r = sq / 8;
        const int f = sq % 8;
        if (p == 'P') {
            bool blocked = false;
            for (int rr = r + 1; rr < 8 && !blocked; ++rr) {
                for (int ff = std::max(0, f - 1); ff <= std::min(7, f + 1); ++ff) {
                    if (board[static_cast<std::size_t>(rr * 8 + ff)] == 'p') blocked = true;
                }
            }
            if (!blocked) ++e.whitePassedPawns;
        } else if (p == 'p') {
            bool blocked = false;
            for (int rr = r - 1; rr >= 0 && !blocked; --rr) {
                for (int ff = std::max(0, f - 1); ff <= std::min(7, f + 1); ++ff) {
                    if (board[static_cast<std::size_t>(rr * 8 + ff)] == 'P') blocked = true;
                }
            }
            if (!blocked) ++e.blackPassedPawns;
        }
    }

    const int nonPawnPieces = wQ + bQ + wR + bR + wB + bB + wN + bN;
    if (nonPawnPieces == 0) {
        e.classification = (wP + bP > 0)
            ? QObject::tr("Pawn endgame (%1 vs %2 pawns)").arg(wP).arg(bP)
            : QObject::tr("Bare kings (draw)");
    } else if (wQ == 0 && bQ == 0 && wR + bR > 0 && wB + bB + wN + bN == 0) {
        e.classification = QObject::tr("Rook endgame");
    } else if (wQ == 0 && bQ == 0 && wR + bR == 0 && wN + bN == 0 && wB + bB > 0) {
        if (wB == 1 && bB == 1 && ((wBLight == 1 && bBDark == 1) || (wBDark == 1 && bBLight == 1))) {
            e.classification = QObject::tr("Opposite-colored bishops endgame");
        } else {
            e.classification = QObject::tr("Bishop endgame");
        }
    } else if (wQ == 0 && bQ == 0 && wR + bR == 0 && wB + bB == 0 && wN + bN > 0) {
        e.classification = QObject::tr("Knight endgame");
    } else if (wQ == 0 && bQ == 0 && wR + bR == 0) {
        e.classification = QObject::tr("Minor-piece endgame (B & N)");
    } else if (wR + bR + wB + bB + wN + bN == 0 && wQ + bQ > 0) {
        e.classification = QObject::tr("Queen endgame");
    } else if (nonPawnPieces <= 6) {
        e.classification = QObject::tr("Complex endgame (%1 pieces on board)").arg(e.totalPieces);
    } else {
        e.classification = QObject::tr("Opening / Middlegame (%1 pieces on board)").arg(e.totalPieces);
    }
    return e;
}

[[nodiscard]] inline TrainingTelemetry computeTrainingTelemetry(const chess::Position& pos) {
    TrainingTelemetry t;
    const auto board = parseFenBoard64(pos);
    t.inCheck = pos.inCheck(pos.sideToMove());
    const auto moves = pos.legalMoves();
    t.legalMoves = static_cast<int>(moves.size());
    for (const auto& m : moves) {
        if (m.promotion != '\0') ++t.promotionMoves;
        const int toSq = m.to;
        if (toSq >= 0 && toSq < 64 && board[static_cast<std::size_t>(toSq)] != '.') {
            ++t.captureMoves;
        }
        if (const auto next = pos.played(m)) {
            if (next->inCheck(next->sideToMove())) ++t.checkingMoves;
        }
    }
    if (t.legalMoves == 0) {
        t.tacticalHint = t.inCheck
            ? QObject::tr("Checkmate! Review the critical mistake before the mating net.")
            : QObject::tr("Stalemate! Check whether the stronger side missed a winning tempo.");
    } else if (t.inCheck) {
        t.tacticalHint = QObject::tr("King is in check — compare all %1 legal evasions carefully.").arg(t.legalMoves);
    } else if (t.checkingMoves > 0 || t.captureMoves > 0) {
        t.tacticalHint = QObject::tr("Candidate move check: inspect %1 check(s) and %2 capture(s) first (CCT method).")
                             .arg(t.checkingMoves).arg(t.captureMoves);
    } else {
        t.tacticalHint = QObject::tr("Quiet position — look for piece improvement, center control, or a pawn break.");
    }
    return t;
}

} // namespace zelyrachess::ui
