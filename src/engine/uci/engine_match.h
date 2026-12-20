#pragma once

#include "core/chess/position.h"
#include "engine/uci/uci_process.h"
#include <QObject>
#include <QStringList>
#include <optional>
#include <span>

namespace zelyrachess::engine {

class EngineMatch final : public QObject {
    Q_OBJECT
public:
    struct SearchLimits {
        int depth = 16;
        bool useClock = false;
        int whiteTimeMs = 0;
        int blackTimeMs = 0;
        int whiteIncrementMs = 0;
        int blackIncrementMs = 0;
        int movesToGo = 0;
    };

    explicit EngineMatch(QObject* parent = nullptr);
    [[nodiscard]] UciProcess::State whiteState() const { return white_.state(); }
    [[nodiscard]] UciProcess::State blackState() const { return black_.state(); }
    [[nodiscard]] bool ready() const;
    [[nodiscard]] bool active() const { return active_; }
    [[nodiscard]] bool canSearch() const;
    bool start(const QString& whiteProgram, const QStringList& whiteArguments,
               const QString& blackProgram, const QStringList& blackArguments);
    bool search(char side, const chess::Position& initialPosition, std::span<const chess::Move> moves,
                const SearchLimits& limits);
    void stop();
    void shutdown();

signals:
    void readyChanged(bool ready);
    void stopped();
    void searchDrained();
    void moveReady(char side, const QString& uciMove);
    void failed(const QString& message);
    void output(const QString& message);

private:
    UciProcess& process(char side);
    void handleSearchFinished(char side, quint64 generation, const QString& move);
    void handleStateChanged(char side, UciProcess::State state);
    UciProcess white_;
    UciProcess black_;
    QString whiteProgram_;
    QString blackProgram_;
    QStringList whiteArguments_;
    QStringList blackArguments_;
    std::optional<chess::Position> searchedPosition_;
    quint64 searchGeneration_ = 0;
    char searchedSide_ = '\0';
    bool active_ = false;
    bool readyEmitted_ = false;
    bool shutdownRequested_ = false;
};

} // namespace zelyrachess::engine
