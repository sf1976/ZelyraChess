#pragma once

#include "core/chess/position.h"
#include "core/notation/uci.h"

#include <QString>
#include <QStringList>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::online {

enum class ReconcileOutcome {
    InSync,
    ConfirmedPendingMove,
    AppliedRemoteMoves,
    RecoveredFromDivergence,
    RejectedInvalidRemote,
};

struct ReconcileReport {
    ReconcileOutcome outcome = ReconcileOutcome::InSync;
    std::size_t confirmedPlyCount = 0;
    bool pendingCleared = false;
    QString diagnostic;
};

// Reconciles optimistic local moves against authoritative remote/board state
// and recovers cleanly after disconnects or out-of-order deliveries without
// applying duplicate or illegal moves.
class MoveSyncReconciler final {
public:
    explicit MoveSyncReconciler(
        chess::Position initialPosition = *chess::Position::fromFen(
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"))
        : initialPosition_(initialPosition)
        , confirmedPosition_(initialPosition) {}

    void reset(const chess::Position& initialPosition) {
        initialPosition_ = initialPosition;
        confirmedPosition_ = initialPosition;
        confirmedMovesUci_.clear();
        pendingLocalMoveUci_.reset();
        disconnected_ = false;
    }

    void markDisconnected() { disconnected_ = true; }
    [[nodiscard]] bool isDisconnected() const { return disconnected_; }

    // Stages a local move optimistically if legal from the current confirmed position.
    bool stageLocalMove(const QString& uciMove) {
        if (disconnected_ || pendingLocalMoveUci_.has_value()) return false;
        const auto mv = notation::parseUci(confirmedPosition_, uciMove.toStdString());
        if (!mv || !confirmedPosition_.played(*mv)) return false;
        pendingLocalMoveUci_ = uciMove;
        return true;
    }

    // Reconciles an authoritative full move list received from the server (or after reconnect).
    [[nodiscard]] ReconcileReport reconcileAuthoritativeMoves(const QStringList& remoteMovesUci) {
        chess::Position walk = initialPosition_;
        for (const auto& token : remoteMovesUci) {
            const auto mv = notation::parseUci(walk, token.toStdString());
            if (!mv) {
                return {ReconcileOutcome::RejectedInvalidRemote, static_cast<std::size_t>(confirmedMovesUci_.size()), false,
                        QStringLiteral("Authoritative move '%1' is illegal.").arg(token)};
            }
            const auto next = walk.played(*mv);
            if (!next) {
                return {ReconcileOutcome::RejectedInvalidRemote, static_cast<std::size_t>(confirmedMovesUci_.size()), false,
                        QStringLiteral("Authoritative move '%1' failed to apply.").arg(token)};
            }
            walk = *next;
        }

        const bool wasDisconnected = disconnected_;
        disconnected_ = false;

        // Check if remote is a strict extension of our confirmed history
        bool prefixMatches = remoteMovesUci.size() >= confirmedMovesUci_.size();
        if (prefixMatches) {
            for (qsizetype i = 0; i < confirmedMovesUci_.size(); ++i) {
                if (remoteMovesUci[i] != confirmedMovesUci_[i]) {
                    prefixMatches = false;
                    break;
                }
            }
        }

        if (prefixMatches && remoteMovesUci.size() == confirmedMovesUci_.size()) {
            if (wasDisconnected && pendingLocalMoveUci_) {
                // Pending move was lost during disconnect; clear cleanly so user/client can re-submit safely
                pendingLocalMoveUci_.reset();
                return {ReconcileOutcome::RecoveredFromDivergence,
                        static_cast<std::size_t>(confirmedMovesUci_.size()), true,
                        QStringLiteral("Reconnected: unconfirmed local move was rolled back to server state.")};
            }
            return {ReconcileOutcome::InSync, static_cast<std::size_t>(confirmedMovesUci_.size()), false, {}};
        }

        const bool pendingMatched = prefixMatches && pendingLocalMoveUci_.has_value() &&
                                    remoteMovesUci.size() > confirmedMovesUci_.size() &&
                                    remoteMovesUci[confirmedMovesUci_.size()] == *pendingLocalMoveUci_;

        confirmedMovesUci_ = remoteMovesUci;
        confirmedPosition_ = walk;
        const bool hadPending = pendingLocalMoveUci_.has_value();
        pendingLocalMoveUci_.reset();

        if (!prefixMatches) {
            return {ReconcileOutcome::RecoveredFromDivergence,
                    static_cast<std::size_t>(confirmedMovesUci_.size()), hadPending,
                    QStringLiteral("Reconciled to authoritative server line after divergence/takeback.")};
        }
        if (pendingMatched) {
            return {ReconcileOutcome::ConfirmedPendingMove,
                    static_cast<std::size_t>(confirmedMovesUci_.size()), true,
                    QStringLiteral("Pending local move confirmed by server.")};
        }
        return {ReconcileOutcome::AppliedRemoteMoves,
                static_cast<std::size_t>(confirmedMovesUci_.size()), hadPending,
                QStringLiteral("Applied remote move updates.")};
    }

    // Reconciles an authoritative snapshot FEN (e.g. FICS Style 12 after reconnect).
    [[nodiscard]] ReconcileReport reconcileAuthoritativeFen(const QString& remoteFen) {
        const auto parsed = chess::Position::fromValidatedFen(remoteFen.toStdString(), false);
        if (!parsed) {
            return {ReconcileOutcome::RejectedInvalidRemote, static_cast<std::size_t>(confirmedMovesUci_.size()),
                    false, QStringLiteral("Invalid authoritative FEN.")};
        }
        disconnected_ = false;
        const bool hadPending = pendingLocalMoveUci_.has_value();
        if (pendingLocalMoveUci_) {
            if (const auto mv = notation::parseUci(confirmedPosition_, pendingLocalMoveUci_->toStdString())) {
                if (const auto next = confirmedPosition_.played(*mv); next && next->toFen() == parsed->toFen()) {
                    confirmedMovesUci_.push_back(*pendingLocalMoveUci_);
                    confirmedPosition_ = *next;
                    pendingLocalMoveUci_.reset();
                    return {ReconcileOutcome::ConfirmedPendingMove,
                            static_cast<std::size_t>(confirmedMovesUci_.size()), true,
                            QStringLiteral("Pending move confirmed via authoritative FEN.")};
                }
            }
        }
        if (confirmedPosition_.toFen() == parsed->toFen()) {
            pendingLocalMoveUci_.reset();
            return {ReconcileOutcome::InSync, static_cast<std::size_t>(confirmedMovesUci_.size()), hadPending, {}};
        }
        confirmedPosition_ = *parsed;
        pendingLocalMoveUci_.reset();
        return {ReconcileOutcome::RecoveredFromDivergence, static_cast<std::size_t>(confirmedMovesUci_.size()),
                hadPending, QStringLiteral("Synchronized position directly to authoritative server FEN.")};
    }

    [[nodiscard]] const chess::Position& confirmedPosition() const { return confirmedPosition_; }
    [[nodiscard]] const QStringList& confirmedMovesUci() const { return confirmedMovesUci_; }
    [[nodiscard]] std::optional<QString> pendingLocalMove() const { return pendingLocalMoveUci_; }

private:
    chess::Position initialPosition_;
    chess::Position confirmedPosition_;
    QStringList confirmedMovesUci_;
    std::optional<QString> pendingLocalMoveUci_;
    bool disconnected_ = false;
};

} // namespace zelyrachess::online
