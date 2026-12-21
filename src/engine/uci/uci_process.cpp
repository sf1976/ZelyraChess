#include "engine/uci/uci_process.h"
#include "core/chess/position.h"
#include <QRegularExpression>
#include <algorithm>
#include <limits>

namespace zelyrachess::engine {
namespace {
constexpr qsizetype kMaxLineBytes = 16 * 1024;
constexpr qsizetype kMaxLogBytes = 64 * 1024;
constexpr qsizetype kMaxOutputBufferBytes = 64 * 1024;
const QRegularExpression kMovePattern(QStringLiteral("^(?:[a-h][1-8][a-h][1-8][qrbn]?|0000)$"));
bool hasControlCharacters(const QString& text) {
    for (const auto character : text) {
        if (character.isNull() || character.category() == QChar::Other_Control) return true;
    }
    return false;
}
}
UciProcess::UciProcess(QObject* parent) : QObject(parent) {
    timeout_.setSingleShot(true);
    stopTimeout_.setSingleShot(true);
    connect(&timeout_, &QTimer::timeout, this, [this] {
        fail(QStringLiteral("UCI protocol timeout in state %1").arg(static_cast<int>(state_)));
    });
    connect(&stopTimeout_, &QTimer::timeout, this, [this] {
        if (searching_ && stopRequested_) {
            fail(QStringLiteral("Engine failed to stop search within timeout"));
        }
    });
    connect(&process_, &QProcess::started, this, [this] {
        setState(State::AwaitingUciOk);
        timeout_.start(timeoutMs_);
        if (!writeLine(QStringLiteral("uci"))) fail(QStringLiteral("Could not send UCI initialization command"));
    });
    connect(&process_, &QProcess::readyReadStandardOutput, this, &UciProcess::consumeStandardOutput);
    connect(&process_, &QProcess::readyReadStandardError, this, &UciProcess::consumeStandardError);
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) fail(process_.errorString());
    });
    connect(&process_, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        timeout_.stop();
        stopTimeout_.stop();
        searching_ = false; pondering_ = false;
        stopRequested_ = false;
        if (state_ == State::Failed) return;
        if (state_ != State::Stopping && state_ != State::Stopped)
            fail(QStringLiteral("Engine exited unexpectedly (code %1, status %2)").arg(exitCode).arg(static_cast<int>(status)));
        else setState(State::Stopped);
    });
}
UciProcess::~UciProcess() {
    timeout_.stop();
    stopTimeout_.stop();
    if (process_.state() == QProcess::NotRunning) return;
    process_.write("quit\n");
    process_.waitForBytesWritten(100);
    if (process_.waitForFinished(500)) return;
    process_.terminate();
    if (process_.waitForFinished(500)) return;
    process_.kill();
    process_.waitForFinished(500);
}
void UciProcess::setChildProcessModifier(const std::function<void()>& modifier) {
#ifdef Q_OS_UNIX
    if (process_.state() == QProcess::NotRunning) process_.setChildProcessModifier(modifier);
#else
    Q_UNUSED(modifier);
#endif
}
bool UciProcess::start(const QString& program, const QStringList& arguments, int timeoutMs) {
    if (program.isEmpty() || process_.state() != QProcess::NotRunning || timeoutMs <= 0) return false;
    timeoutMs_ = timeoutMs;
    error_.clear(); pendingOutput_.clear(); log_.clear(); options_.clear();
    engineName_.clear(); engineAuthor_.clear();
    searching_ = false; pondering_ = false; stopRequested_ = false; stopTimeout_.stop();
    ++searchGeneration_;
    setState(State::Starting);
    process_.setProgram(program);
    process_.setArguments(arguments);
    process_.setProcessChannelMode(QProcess::SeparateChannels);
    process_.start(QIODevice::ReadWrite);
    timeout_.start(timeoutMs_);
    return true;
}
bool UciProcess::isReady(int timeoutMs) {
    if (state_ != State::Ready || timeoutMs <= 0) return false;
    timeoutMs_ = timeoutMs;
    setState(State::AwaitingReadyOk);
    timeout_.start(timeoutMs_);
    if (writeLine(QStringLiteral("isready"))) return true;
    fail(QStringLiteral("Could not send UCI readiness command"));
    return false;
}
bool UciProcess::sendPosition(const QString& fen, const QStringList& moves) {
    if (state_ != State::Ready || searching_ || fen.size() > static_cast<qsizetype>(chess::kMaxFenBytes) ||
        fen.contains(QRegularExpression(QStringLiteral("[\\r\\n]"))) ||
        !chess::Position::fromFen(fen.toStdString())) return false;
    QString command = QStringLiteral("position fen ") + fen;
    if (!moves.isEmpty()) {
        command += QStringLiteral(" moves");
        for (const auto& move : moves) {
            if (!kMovePattern.match(move).hasMatch()) return false;
            command += QLatin1Char(' ') + move;
        }
    }
    return writeLine(command);
}
namespace {
QString appendSearchMoves(QString command, const QStringList& searchMoves) {
    if (searchMoves.isEmpty()) return command;
    QStringList valid;
    for (const auto& move : searchMoves) {
        const auto cleaned = move.trimmed();
        if (cleaned.size() >= 4 && cleaned.size() <= 5 && !cleaned.contains(QLatin1Char(' '))
            && !cleaned.contains(QLatin1Char('\n')) && !cleaned.contains(QLatin1Char('\r'))) {
            valid.push_back(cleaned);
        }
    }
    if (!valid.isEmpty()) {
        command += QStringLiteral(" searchmoves ") + valid.join(QLatin1Char(' '));
    }
    return command;
}
} // namespace

bool UciProcess::goDepth(int depth, const QStringList& searchMoves) {
    if (state_ != State::Ready || searching_ || depth < 1 || depth > 256) return false;
    return startSearch(appendSearchMoves(QStringLiteral("go depth %1").arg(depth), searchMoves));
}
bool UciProcess::goPonderDepth(int depth) {
    if (state_ != State::Ready || searching_ || depth < 1 || depth > 256) return false;
    return startSearch(QStringLiteral("go ponder depth %1").arg(depth), true);
}
bool UciProcess::goInfinite(const QStringList& searchMoves) {
    if (state_ != State::Ready || searching_) return false;
    return startSearch(appendSearchMoves(QStringLiteral("go infinite"), searchMoves));
}
bool UciProcess::goMoveTime(int ms, const QStringList& searchMoves) {
    if (state_ != State::Ready || searching_ || ms < 10 || ms > 3600000) return false;
    return startSearch(appendSearchMoves(QStringLiteral("go movetime %1").arg(ms), searchMoves));
}
bool UciProcess::goClock(int whiteTimeMs, int blackTimeMs, int whiteIncrementMs, int blackIncrementMs,
                         int movesToGo, int depthLimit) {
    constexpr int maxClockMs = 7 * 24 * 60 * 60 * 1000;
    if (state_ != State::Ready || searching_ || whiteTimeMs < 0 || blackTimeMs < 0 ||
        whiteIncrementMs < 0 || blackIncrementMs < 0 || movesToGo < 0 || movesToGo > 10000 || whiteTimeMs > maxClockMs ||
        blackTimeMs > maxClockMs || whiteIncrementMs > maxClockMs || blackIncrementMs > maxClockMs ||
        depthLimit < 0 || depthLimit > 256) return false;
    QString command = QStringLiteral("go wtime %1 btime %2 winc %3 binc %4")
        .arg(whiteTimeMs).arg(blackTimeMs).arg(whiteIncrementMs).arg(blackIncrementMs);
    if (movesToGo > 0) command += QStringLiteral(" movestogo %1").arg(movesToGo);
    if (depthLimit > 0) command += QStringLiteral(" depth %1").arg(depthLimit);
    return startSearch(command);
}
bool UciProcess::goPonderClock(int whiteTimeMs, int blackTimeMs, int whiteIncrementMs, int blackIncrementMs, int movesToGo) {
    constexpr int maxClockMs = 7 * 24 * 60 * 60 * 1000;
    if (state_ != State::Ready || searching_ || whiteTimeMs < 0 || blackTimeMs < 0 ||
        whiteIncrementMs < 0 || blackIncrementMs < 0 || movesToGo < 0 || movesToGo > 10000 || whiteTimeMs > maxClockMs ||
        blackTimeMs > maxClockMs || whiteIncrementMs > maxClockMs || blackIncrementMs > maxClockMs) return false;
    QString command = QStringLiteral("go ponder wtime %1 btime %2 winc %3 binc %4")
        .arg(whiteTimeMs).arg(blackTimeMs).arg(whiteIncrementMs).arg(blackIncrementMs);
    if (movesToGo > 0) command += QStringLiteral(" movestogo %1").arg(movesToGo);
    return startSearch(command, true);
}
bool UciProcess::startSearch(const QString& command, bool pondering) {
    if (state_ != State::Ready || searching_) return false;
    ++searchGeneration_;
    searching_ = true;
    pondering_ = pondering;
    stopRequested_ = false;
    stopTimeout_.stop();
    if (writeLine(command)) return true;
    searching_ = false; pondering_ = false;
    return false;
}
bool UciProcess::ponderHit() {
    if (state_ != State::Ready || !searching_ || !pondering_) return false;
    if (!writeLine(QStringLiteral("ponderhit"))) return false;
    pondering_ = false;
    return true;
}
bool UciProcess::stopSearch(int stopTimeoutMs) {
    if (state_ != State::Ready || !searching_) return false;
    stopRequested_ = true;
    if (stopTimeoutMs > 0) stopTimeout_.start(stopTimeoutMs);
    return writeLine(QStringLiteral("stop"));
}
bool UciProcess::setOption(const QString& name, const QString& value) {
    if (state_ != State::Ready || searching_ || name.isEmpty() ||
        hasControlCharacters(name) || hasControlCharacters(value)) return false;
    const auto found = options_.constFind(name);
    if (found == options_.cend()) return false;
    const auto& option = found.value();
    switch (option.type) {
    case UciOption::Type::Button:
        if (!value.isEmpty()) return false;
        break;
    case UciOption::Type::Check:
        if (value != QStringLiteral("true") && value != QStringLiteral("false")) return false;
        break;
    case UciOption::Type::Spin: {
        bool ok = false;
        const auto number = value.toLongLong(&ok);
        bool minOk = false, maxOk = false;
        const auto minimum = option.minimum.toLongLong(&minOk);
        const auto maximum = option.maximum.toLongLong(&maxOk);
        if (!ok || !minOk || !maxOk || number < minimum || number > maximum) return false;
        break;
    }
    case UciOption::Type::Combo:
        if (!option.choices.contains(value)) return false;
        break;
    case UciOption::Type::String:
        break;
    }
    QString command = QStringLiteral("setoption name ") + name;
    if (option.type != UciOption::Type::Button) command += QStringLiteral(" value ") + value;
    return writeLine(command);
}
void UciProcess::shutdown(int graceMs) {
    timeout_.stop(); stopTimeout_.stop(); searching_ = false; pondering_ = false; stopRequested_ = false;
    if (process_.state() == QProcess::NotRunning) { setState(State::Stopped); return; }
    setState(State::Stopping);
    writeLine(QStringLiteral("quit"));
    QTimer::singleShot(std::max(0, graceMs), this, [this] {
        if (state_ == State::Stopping && process_.state() != QProcess::NotRunning) process_.terminate();
        QTimer::singleShot(500, this, [this] {
            if (state_ == State::Stopping && process_.state() != QProcess::NotRunning) process_.kill();
        });
    });
}
bool UciProcess::writeLine(const QString& line) {
    if (line.size() > kMaxLineBytes || hasControlCharacters(line) || process_.state() != QProcess::Running) return false;
    const auto bytes=(line+QLatin1Char('\n')).toUtf8();
    return process_.write(bytes) == bytes.size();
}
void UciProcess::consumeStandardOutput() {
    pendingOutput_ += QString::fromUtf8(process_.readAllStandardOutput());
    if (pendingOutput_.size() > kMaxOutputBufferBytes) { fail(QStringLiteral("UCI output buffer exceeded limit")); return; }
    for (;;) {
        const auto newline=pendingOutput_.indexOf(QLatin1Char('\n'));
        if (newline < 0) break;
        if (newline > kMaxLineBytes) { fail(QStringLiteral("UCI line exceeded limit")); return; }
        auto line=pendingOutput_.left(newline);
        pendingOutput_.remove(0,newline+1);
        if (line.endsWith(QLatin1Char('\r'))) line.chop(1);
        handleLine(std::move(line),false);
        if (state_==State::Failed) return;
    }
}
void UciProcess::consumeStandardError() {
    const auto data=QString::fromUtf8(process_.readAllStandardError());
    handleLine(data.left(kMaxLineBytes),true);
}
void UciProcess::handleLine(QString line, bool standardError) {
    line=line.trimmed();
    if (line.isEmpty()) return;
    emit logReceived(line,standardError);
    log_ += (standardError ? QStringLiteral("[stderr] ") : QString()) + line + QLatin1Char('\n');
    if (log_.size()>kMaxLogBytes) log_.remove(0,log_.size()-kMaxLogBytes);
    if (standardError) return;
    if (line.startsWith(QStringLiteral("option name "))) {
        const auto typeSeparator = line.indexOf(QStringLiteral(" type "), 12);
        if (typeSeparator <= 12) { emit protocolError(QStringLiteral("Malformed UCI option declaration")); return; }
        UciOption option;
        option.name = line.mid(12, typeSeparator - 12).trimmed();
        const auto fields = line.mid(typeSeparator + 6).split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        if (option.name.isEmpty() || option.name.size() > 256 || hasControlCharacters(option.name) || fields.isEmpty() || options_.size() >= 512) {
            emit protocolError(QStringLiteral("Malformed UCI option declaration")); return;
        }
        const auto type = fields.front();
        if (type == QStringLiteral("check")) option.type = UciOption::Type::Check;
        else if (type == QStringLiteral("spin")) option.type = UciOption::Type::Spin;
        else if (type == QStringLiteral("combo")) option.type = UciOption::Type::Combo;
        else if (type == QStringLiteral("button")) option.type = UciOption::Type::Button;
        else if (type == QStringLiteral("string")) option.type = UciOption::Type::String;
        else { emit protocolError(QStringLiteral("Unsupported UCI option type")); return; }
        const auto isField = [](const QString& field) {
            return field == QStringLiteral("default") || field == QStringLiteral("min") || field == QStringLiteral("max") || field == QStringLiteral("var");
        };
        for (qsizetype i = 1; i < fields.size();) {
            const auto key = fields[i++];
            const auto first = i;
            while (i < fields.size() && !isField(fields[i])) ++i;
            const auto value = fields.mid(first, i - first).join(QLatin1Char(' '));
            if (value.size() > 4096 || (key == QStringLiteral("var") && (value.isEmpty() || value.size() > 1024 || option.choices.size() >= 128))) {
                emit protocolError(QStringLiteral("UCI option declaration exceeded limits")); return;
            }
            if (key == QStringLiteral("default")) option.defaultValue = value;
            else if (key == QStringLiteral("min")) option.minimum = value;
            else if (key == QStringLiteral("max")) option.maximum = value;
            else if (key == QStringLiteral("var")) option.choices.push_back(value);
        }
        if (options_.contains(option.name)) { emit protocolError(QStringLiteral("Duplicate UCI option name")); return; }
        if (option.type == UciOption::Type::Spin) {
            bool minOk = false, maxOk = false;
            const auto min = option.minimum.toLongLong(&minOk), max = option.maximum.toLongLong(&maxOk);
            if (!minOk || !maxOk || min > max) { emit protocolError(QStringLiteral("Invalid UCI spin option bounds")); return; }
        }
        options_.insert(option.name, option);
        emit optionDiscovered(option.name);
        return;
    }
    if (line.startsWith(QStringLiteral("id name "))) {
        engineName_ = line.mid(8).trimmed().left(256);
        emit engineIdentityReceived(engineName_, engineAuthor_);
        return;
    }
    if (line.startsWith(QStringLiteral("id author "))) {
        engineAuthor_ = line.mid(10).trimmed().left(256);
        emit engineIdentityReceived(engineName_, engineAuthor_);
        return;
    }
    if (state_==State::AwaitingUciOk && line==QStringLiteral("uciok")) {
        timeout_.stop(); setState(State::AwaitingReadyOk); timeout_.start(timeoutMs_);
        if (!writeLine(QStringLiteral("isready"))) fail(QStringLiteral("Could not send UCI readiness command"));
        return;
    }
    if (state_==State::AwaitingReadyOk && line==QStringLiteral("readyok")) {
        timeout_.stop(); setState(State::Ready); return;
    }
    if (line.startsWith(QStringLiteral("info "))) {
        emit infoReceived(line);
        if (searching_ && !stopRequested_) emit analysisInfo(searchGeneration_, line);
        return;
    }
    if (line.startsWith(QStringLiteral("bestmove "))) {
        const auto fields=line.split(QLatin1Char(' '),Qt::SkipEmptyParts);
        if ((fields.size()!=2 && fields.size()!=4) || !kMovePattern.match(fields[1]).hasMatch() || (fields.size()==4 && fields[2]!=QStringLiteral("ponder")) || (fields.size()==4 && !kMovePattern.match(fields[3]).hasMatch())) {
            emit protocolError(QStringLiteral("Malformed bestmove response")); return;
        }
        if (!searching_) { emit protocolError(QStringLiteral("Unexpected bestmove while no search is active")); return; }
        stopTimeout_.stop();
        searching_=false; pondering_=false;
        stopRequested_=false;
        const auto gen = searchGeneration_;
        const QString ponder = fields.size()>=4 ? fields[3] : QString();
        emit bestMoveReceived(fields[1], ponder);
        emit searchFinished(gen, fields[1], ponder);
    }
}
void UciProcess::setState(State state) {
    if (state_==state) return;
    state_=state; emit stateChanged(state_);
}
void UciProcess::fail(const QString& message) {
    timeout_.stop(); stopTimeout_.stop(); error_=message; searching_=false; pondering_=false; stopRequested_=false;
    setState(State::Failed); emit protocolError(message);
    if (process_.state()!=QProcess::NotRunning) process_.kill();
}
}
