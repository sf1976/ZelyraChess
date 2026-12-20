#include "engine/uci/engine_match.h"
#include "core/notation/uci.h"

namespace zelyrachess::engine {

EngineMatch::EngineMatch(QObject* parent) : QObject(parent) {
    QObject::connect(&white_, &UciProcess::stateChanged, this,
                     [this](UciProcess::State state) { handleStateChanged('w', state); });
    QObject::connect(&black_, &UciProcess::stateChanged, this,
                     [this](UciProcess::State state) { handleStateChanged('b', state); });
    QObject::connect(&white_, &UciProcess::searchFinished, this,
                     [this](quint64 generation, const QString& move, const QString&) {
                         handleSearchFinished('w', generation, move);
                     });
    QObject::connect(&black_, &UciProcess::searchFinished, this,
                     [this](quint64 generation, const QString& move, const QString&) {
                         handleSearchFinished('b', generation, move);
                     });
    QObject::connect(&white_, &UciProcess::infoReceived, this,
                     [this](const QString& line) { emit output(whiteProgram_ + QStringLiteral(": ") + line); });
    QObject::connect(&black_, &UciProcess::infoReceived, this,
                     [this](const QString& line) { emit output(blackProgram_ + QStringLiteral(": ") + line); });
}

bool EngineMatch::ready() const {
    return white_.state() == UciProcess::State::Ready && black_.state() == UciProcess::State::Ready;
}

bool EngineMatch::canSearch() const {
    return ready() && !active_ && !white_.isSearching() && !black_.isSearching();
}

bool EngineMatch::start(const QString& whiteProgram, const QStringList& whiteArguments,
                        const QString& blackProgram, const QStringList& blackArguments) {
    if (whiteProgram.isEmpty() || blackProgram.isEmpty())
        return false;
    if (ready()) {
        return !active_ && whiteProgram == whiteProgram_ && blackProgram == blackProgram_ &&
            whiteArguments == whiteArguments_ && blackArguments == blackArguments_;
    }
    if (white_.state() != UciProcess::State::Stopped || black_.state() != UciProcess::State::Stopped) return false;
    whiteProgram_ = whiteProgram;
    blackProgram_ = blackProgram;
    whiteArguments_ = whiteArguments;
    blackArguments_ = blackArguments;
    readyEmitted_ = false;
    shutdownRequested_ = false;
    active_ = false;
    if (!white_.start(whiteProgram_, whiteArguments)) {
        emit failed(QStringLiteral("Could not start the White engine: ") + white_.errorString());
        return false;
    }
    if (!black_.start(blackProgram_, blackArguments)) {
        emit failed(QStringLiteral("Could not start the Black engine: ") + black_.errorString());
        white_.shutdown();
        return false;
    }
    return true;
}

UciProcess& EngineMatch::process(char side) { return side == 'w' ? white_ : black_; }

bool EngineMatch::search(char side, const chess::Position& initialPosition, std::span<const chess::Move> moves,
                         const SearchLimits& limits) {
    if (!canSearch() || limits.depth < 1) return false;
    auto position = initialPosition;
    QStringList encodedMoves;
    for (const auto& move : moves) {
        const auto token = notation::formatUci(position, move);
        const auto next = position.played(move);
        if (!token || !next) return false;
        encodedMoves.push_back(QString::fromStdString(*token));
        position = *next;
    }
    if (position.sideToMove() != side) return false;

    auto& engine = process(side);
    const QString chess960Option = QStringLiteral("UCI_Chess960");
    if (engine.options().contains(chess960Option)) {
        const auto option = engine.options().value(chess960Option);
        if (option.type != UciOption::Type::Check ||
            !engine.setOption(chess960Option, position.isChess960() ? QStringLiteral("true") : QStringLiteral("false"))) return false;
    } else if (position.isChess960()) {
        return false;
    }
    const auto fen = QString::fromStdString(initialPosition.toFen());
    if (!engine.sendPosition(fen, encodedMoves)) return false;
    searchedPosition_ = position;
    searchedSide_ = side;
    active_ = true;
    const bool started = limits.useClock
        ? engine.goClock(limits.whiteTimeMs, limits.blackTimeMs,
                         limits.whiteIncrementMs, limits.blackIncrementMs, limits.movesToGo)
        : engine.goDepth(limits.depth);
    if (!started) {
        active_ = false;
        searchedPosition_.reset();
        searchedSide_ = '\0';
        return false;
    }
    searchGeneration_ = engine.searchGeneration();
    return true;
}

void EngineMatch::handleSearchFinished(char side, quint64 generation, const QString& move) {
    if (!active_ || side != searchedSide_ || generation != searchGeneration_ || !searchedPosition_) {
        emit output(QStringLiteral("Discarded a stale engine match result."));
        if (canSearch()) emit searchDrained();
        return;
    }
    const auto checked = notation::parseUci(*searchedPosition_, move.toStdString());
    if (!checked) {
        active_ = false;
        searchedPosition_.reset();
        emit failed(QStringLiteral("The %1 engine returned an illegal move: %2")
                        .arg(side == 'w' ? QStringLiteral("White") : QStringLiteral("Black"), move));
        return;
    }
    const auto canonical = notation::formatUci(*searchedPosition_, *checked);
    active_ = false;
    searchedPosition_.reset();
    if (!canonical) {
        emit failed(QStringLiteral("Could not encode the validated engine move."));
        return;
    }
    emit moveReady(side, QString::fromStdString(*canonical));
}

void EngineMatch::handleStateChanged(char side, UciProcess::State state) {
    if (state == UciProcess::State::Failed) {
        active_ = false;
        const auto& engine = process(side);
        emit failed(QStringLiteral("The %1 engine failed: %2")
                        .arg(side == 'w' ? QStringLiteral("White") : QStringLiteral("Black"),
                             engine.errorString()));
    }
    const bool nowReady = ready();
    if (nowReady && !readyEmitted_) {
        readyEmitted_ = true;
        emit readyChanged(true);
    }
    if (shutdownRequested_ && white_.state() == UciProcess::State::Stopped &&
        black_.state() == UciProcess::State::Stopped) {
        shutdownRequested_ = false;
        emit stopped();
    }
}

void EngineMatch::stop() {
    active_ = false;
    searchedPosition_.reset();
    searchedSide_ = '\0';
    if (white_.isSearching()) (void)white_.stopSearch();
    if (black_.isSearching()) (void)black_.stopSearch();
}

void EngineMatch::shutdown() {
    stop();
    shutdownRequested_ = true;
    if (white_.state() != UciProcess::State::Stopped) white_.shutdown();
    if (black_.state() != UciProcess::State::Stopped) black_.shutdown();
    if (white_.state() == UciProcess::State::Stopped && black_.state() == UciProcess::State::Stopped) {
        shutdownRequested_ = false;
        emit stopped();
    }
}

} // namespace zelyrachess::engine
