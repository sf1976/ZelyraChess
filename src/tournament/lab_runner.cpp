#include "tournament/lab_runner.h"

#include "core/game/time_control.h"
#include "core/notation/pgn.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include "engine/uci/uci_info.h"
#include "engine/uci/uci_process.h"

#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>

#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <functional>
#include <future>
#include <memory>
#include <thread>
#include <utility>
#ifdef Q_OS_LINUX
#include <sched.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace zelyrachess::tournament {
namespace {
constexpr int startupTimeout = 7000;
constexpr qsizetype maxProtocolBuffer = 64 * 1024;
constexpr std::int64_t bytesPerMiB = 1024 * 1024;

QString cleanIdentity(QString value) {
    value = value.simplified();
    value.remove(QRegularExpression(QStringLiteral("[\\p{Cc}]")));
    return value.left(220);
}

std::vector<int> availableCpus() {
    std::vector<int> cores;
#ifdef Q_OS_LINUX
    cpu_set_t permitted;
    CPU_ZERO(&permitted);
    if (sched_getaffinity(0, sizeof(permitted), &permitted) == 0) {
        for (int i = 0; i < CPU_SETSIZE; ++i) if (CPU_ISSET(i, &permitted)) cores.push_back(i);
    }
#endif
    return cores;
}

quint64 physicalMemoryMiB() {
#ifdef Q_OS_LINUX
    const auto pages = sysconf(_SC_PHYS_PAGES);
    const auto pageSize = sysconf(_SC_PAGESIZE);
    if (pages <= 0 || pageSize <= 0) return 0;
    auto capacity = static_cast<quint64>(pages) * static_cast<quint64>(pageSize);
    QFile cgroupLimit(QStringLiteral("/sys/fs/cgroup/memory.max"));
    if (cgroupLimit.open(QIODevice::ReadOnly)) {
        bool ok = false;
        const auto limit = cgroupLimit.read(64).trimmed().toULongLong(&ok);
        if (ok) capacity = std::min(capacity, limit);
    }
    return capacity / bytesPerMiB;
#else
    return 0;
#endif
}

std::function<void()> enforceLimits(int cpu, unsigned memoryMiB) {
#ifdef Q_OS_LINUX
    const auto parent = getpid();
    return [cpu, memoryMiB, parent] {
        cpu_set_t core;
        CPU_ZERO(&core);
        CPU_SET(cpu, &core);
        const auto bytes = static_cast<rlim_t>(memoryMiB) * bytesPerMiB;
        const struct rlimit memory{bytes, bytes};
        const struct rlimit noCore{0, 0};
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) != 0 || getppid() != parent
            || sched_setaffinity(0, sizeof(core), &core) != 0 || setrlimit(RLIMIT_AS, &memory) != 0
            || setrlimit(RLIMIT_CORE, &noCore) != 0) _exit(125);
    };
#else
    Q_UNUSED(cpu);
    Q_UNUSED(memoryMiB);
    return {};
#endif
}

bool waitUntil(const std::function<bool()>& done, const std::atomic_bool& stop, int timeout) {
    if (stop.load() || done()) return !stop.load() && done();
    QEventLoop loop;
    QTimer poll;
    QTimer expire;
    expire.setSingleShot(true);
    expire.setTimerType(Qt::PreciseTimer);
    QObject::connect(&poll, &QTimer::timeout, &loop, [&] {
        if (stop.load() || done()) loop.quit();
    });
    QObject::connect(&expire, &QTimer::timeout, &loop, &QEventLoop::quit);
    poll.start(8);
    expire.start(timeout);
    loop.exec();
    return !stop.load() && done();
}

struct SearchAnswer {
    chess::Move move;
    std::optional<int> whiteCentipawns;
};

struct SearchBudget {
    unsigned depth;
    unsigned timeoutMs;
    unsigned initialMs;
    unsigned incrementMs;
    int whiteMs = 0;
    int blackMs = 0;
};

class TournamentEngine {
public:
    virtual ~TournamentEngine() = default;
    virtual std::expected<void, QString> open(const LabEngine& spec, int cpu, unsigned memoryMiB) = 0;
    [[nodiscard]] virtual QString identity() const = 0;
    virtual std::expected<SearchAnswer, QString> search(const game::Game& game, const QStringList& moves,
                                                        const SearchBudget& budget) = 0;
};

class LabUci final : public TournamentEngine {
public:
    explicit LabUci(const std::atomic_bool& stop) : stop_(stop) {
        QObject::connect(&process_, &engine::UciProcess::searchFinished, &process_,
                         [this](quint64 generation, const QString& move, const QString&) {
            if (generation == generation_) best_ = move;
        });
        QObject::connect(&process_, &engine::UciProcess::analysisInfo, &process_,
                         [this](quint64 generation, const QString& line) {
            if (generation != generation_) return;
            const auto info = engine::parseUciInfo(line.toStdString());
            if (info && info->multiPv == 1 && info->scoreType == engine::ScoreType::Centipawns
                && info->bound == engine::ScoreBound::Exact)
                score_ = info->scoreValue;
        });
    }

    std::expected<void, QString> open(const LabEngine& spec, int cpu, unsigned memoryMiB) override {
        process_.setChildProcessModifier(enforceLimits(cpu, memoryMiB));
        if (!process_.start(spec.program, spec.arguments, startupTimeout) || !awaitReady())
            return std::unexpected(QStringLiteral("UCI startup: ") + reason());
        if (!spin(QStringLiteral("Threads"), 1) || !spin(QStringLiteral("MultiPV"), 1)
            || !spin(QStringLiteral("Hash"), std::max(16u, memoryMiB / 4))
            || !turnOff(QStringLiteral("Ponder"))
            || !process_.isReady(startupTimeout) || !awaitReady())
            return std::unexpected(QStringLiteral("UCI engine rejected tournament resource options: ") + reason());
        return {};
    }

    QString identity() const override { return cleanIdentity(process_.engineName()); }

    std::expected<SearchAnswer, QString> search(const game::Game& game, const QStringList& moves,
                                                const SearchBudget& budget) override {
        best_.reset();
        score_.reset();
        const auto fen = QString::fromStdString(game.initialPosition().toFen());
        if (!process_.sendPosition(fen, moves))
            return std::unexpected(QStringLiteral("UCI engine did not accept the position"));
        const auto increment = static_cast<int>(budget.incrementMs);
        const bool sent = budget.initialMs ? process_.goClock(budget.whiteMs, budget.blackMs, increment, increment)
            : process_.goDepth(static_cast<int>(budget.depth));
        if (!sent)
            return std::unexpected(QStringLiteral("UCI engine did not accept the search"));
        generation_ = process_.searchGeneration();
        const bool returned = waitUntil([&] { return best_.has_value() || failed(); }, stop_, static_cast<int>(budget.timeoutMs));
        if (!returned || !best_ || failed())
            return std::unexpected(QStringLiteral("UCI move: ") + reason());
        const auto move = notation::parseUci(game.position(), best_->toStdString());
        if (!move) return std::unexpected(QStringLiteral("UCI returned an illegal move"));
        const int sign = game.position().sideToMove() == 'w' ? 1 : -1;
        return SearchAnswer{*move, score_ ? std::optional<int>(std::clamp(*score_, -100000, 100000) * sign) : std::nullopt};
    }

private:
    bool failed() const {
        return process_.state() == engine::UciProcess::State::Failed;
    }
    QString reason() const {
        return !process_.errorString().isEmpty() ? cleanIdentity(process_.errorString()) : QStringLiteral("timeout or interrupted search");
    }
    bool awaitReady() {
        return waitUntil([&] { return process_.state() == engine::UciProcess::State::Ready || failed(); },
                         stop_, startupTimeout) && !failed();
    }
    bool turnOff(const QString& name) {
        const auto option = process_.options().constFind(name);
        return option == process_.options().cend()
            || (option->type == engine::UciOption::Type::Check && process_.setOption(name, QStringLiteral("false")));
    }
    bool spin(const QString& name, unsigned ceiling) {
        const auto option = process_.options().constFind(name);
        if (option == process_.options().cend()) return true;
        bool minOk = false, maxOk = false;
        const int minimum = option->minimum.toInt(&minOk);
        const int maximum = option->maximum.toInt(&maxOk);
        if (option->type != engine::UciOption::Type::Spin || !minOk || !maxOk || minimum < 0
            || maximum < minimum || static_cast<unsigned>(minimum) > ceiling) return false;
        const auto value = std::min(ceiling, static_cast<unsigned>(maximum));
        return process_.setOption(name, QString::number(value));
    }

    const std::atomic_bool& stop_;
    engine::UciProcess process_;
    quint64 generation_ = 0;
    std::optional<QString> best_;
    std::optional<int> score_;
};

// CECP v2 subset: standard chess, negotiated setboard and ping, fixed search depth.
class LabCecp final : public TournamentEngine {
public:
    explicit LabCecp(const std::atomic_bool& stop) : stop_(stop) {}
    ~LabCecp() override {
        if (process_.state() != QProcess::NotRunning) {
            send(QByteArrayLiteral("quit"));
            if (!process_.waitForFinished(140)) {
                process_.kill();
                process_.waitForFinished(500);
            }
        }
    }

    std::expected<void, QString> open(const LabEngine& spec, int cpu, unsigned memoryMiB) override {
#ifdef Q_OS_UNIX
        process_.setChildProcessModifier(enforceLimits(cpu, memoryMiB));
#endif
        process_.setStandardErrorFile(QProcess::nullDevice());
        process_.start(spec.program, spec.arguments);
        if (!process_.waitForStarted(startupTimeout) || !send("xboard\nprotover 2"))
            return std::unexpected(QStringLiteral("CECP engine could not start"));
        bool done = false;
        bool ping = false;
        bool setboard = false;
        static const QRegularExpression pairs(QStringLiteral("(\\w+)=(?:\"([^\"]*)\"|(\\S+))"));
        const bool response = read(startupTimeout, [&](const QByteArray& line) {
            if (!line.startsWith("feature ")) return false;
            const auto text = QString::fromUtf8(line.mid(8));
            auto features = pairs.globalMatch(text);
            while (features.hasNext()) {
                const auto feature = features.next();
                const auto key = feature.captured(1);
                const auto val = feature.captured(2).isNull() ? feature.captured(3) : feature.captured(2);
                if (key == QStringLiteral("ping")) ping = val == QStringLiteral("1");
                if (key == QStringLiteral("setboard")) setboard = val == QStringLiteral("1");
                if (key == QStringLiteral("myname")) name_ = cleanIdentity(val);
                if (key == QStringLiteral("done")) done = val == QStringLiteral("1");
                const bool accepted = key == QStringLiteral("done") || key == QStringLiteral("ping")
                    || key == QStringLiteral("setboard") || key == QStringLiteral("myname")
                    || key == QStringLiteral("san");
                send((accepted ? QByteArrayLiteral("accepted ") : QByteArrayLiteral("rejected ")) + key.toLatin1());
            }
            return done;
        });
        if (!response || !done || !ping || !setboard || !send("new\nforce\neasy\nnopost") || !synchronize())
            return std::unexpected(QStringLiteral("CECP requires v2 with setboard and ping"));
        return {};
    }
    QString identity() const override { return name_; }

    std::expected<SearchAnswer, QString> search(const game::Game& game, const QStringList&,
                                                const SearchBudget& budget) override {
        QByteArray commands = "force\nsetboard " + QByteArray::fromStdString(game.position().toFen());
        if (budget.initialMs) {
            const auto base = budget.initialMs / 1000;
            const bool white = game.position().sideToMove() == 'w';
            commands += "\nlevel 0 " + QByteArray::number(base / 60) + ':'
                + QByteArray::number(base % 60).rightJustified(2, '0') + ' ' + QByteArray::number(budget.incrementMs / 1000);
            commands += "\ntime " + QByteArray::number(std::max(1, (white ? budget.whiteMs : budget.blackMs) / 10));
            commands += "\notim " + QByteArray::number(std::max(1, (white ? budget.blackMs : budget.whiteMs) / 10));
        } else {
            // GNU Chess 6 advertises CECP v2 but recognizes its native depth command.
            const auto depthCommand = name_.startsWith(QStringLiteral("GNU Chess"))
                ? QByteArrayLiteral("\ndepth ") : QByteArrayLiteral("\nsd ");
            commands += depthCommand + QByteArray::number(budget.depth);
        }
        if (!send(commands) || !synchronize() || !send("go"))
            return std::unexpected(QStringLiteral("CECP position setup failed"));
        QByteArray token;
        const bool response = read(budget.timeoutMs, [&](const QByteArray& line) {
            if (line.startsWith("move ")) token = line.mid(5).trimmed();
            else if (line.startsWith("My move is :")) token = line.mid(12).trimmed();
            return !token.isEmpty() || rejected(line);
        });
        if (!response || token.isEmpty()) return std::unexpected(QStringLiteral("CECP did not provide a move"));
        auto move = notation::parseUci(game.position(), token.toStdString());
        if (!move) move = notation::parseSan(game.position(), token.toStdString());
        if (!move) return std::unexpected(QStringLiteral("CECP returned an illegal move"));
        return SearchAnswer{*move, std::nullopt};
    }

private:
    static bool rejected(const QByteArray& line) {
        return line.startsWith("Illegal move:") || line.startsWith("Invalid move:") || line.startsWith("Error");
    }

    bool send(const QByteArray& command) {
        if (process_.state() != QProcess::Running || command.size() > 8192) return false;
        return process_.write(command + '\n') == command.size() + 1;
    }

    bool synchronize() {
        const auto id = QByteArray::number(++ping_);
        if (!send("ping " + id)) return false;
        bool ready = false;
        const bool replied = read(startupTimeout, [&](const QByteArray& line) {
            ready = line == "pong " + id;
            return ready || rejected(line);
        });
        return replied && ready;
    }

    bool read(unsigned timeout, const std::function<bool(const QByteArray&)>& stopAt) {
        QElapsedTimer clock;
        clock.start();
        while (!stop_.load() && clock.elapsed() < timeout) {
            buffer_ += process_.readAllStandardOutput();
            if (buffer_.size() > maxProtocolBuffer) return false;
            for (auto eol = buffer_.indexOf('\n'); eol >= 0; eol = buffer_.indexOf('\n')) {
                const auto line = buffer_.left(eol).trimmed();
                buffer_.remove(0, eol + 1);
                if (stopAt(line)) return true;
            }
            if (process_.state() == QProcess::NotRunning) return false;
            process_.waitForReadyRead(25);
        }
        return false;
    }

    const std::atomic_bool& stop_;
    QProcess process_;
    QByteArray buffer_;
    QString name_;
    unsigned ping_ = 0;
};

struct PlayedGame {
    game::Game game;
    QString whiteVersion;
    QString blackVersion;
    Result result = Result::Draw;
    QString termination;
};

struct MatchFailure {
    char side;
    QString message;
    std::optional<PlayedGame> interrupted = std::nullopt;
};

std::optional<Result> terminalResult(const game::Game& game) {
    const auto status = game.status().outcome;
    if (status == game::Outcome::Ongoing) return std::nullopt;
    if (status == game::Outcome::Checkmate)
        return game.position().sideToMove() == 'w' ? Result::BlackWin : Result::WhiteWin;
    return Result::Draw;
}

Result flagResult(const chess::Position& position, char flagged) {
    const auto couldMate = [&](char piece) {
        return flagged == 'w' ? piece == 'q' || piece == 'r' || piece == 'b' || piece == 'n' || piece == 'p'
            : piece == 'Q' || piece == 'R' || piece == 'B' || piece == 'N' || piece == 'P';
    };
    for (int rank = 0; rank < 8; ++rank) for (int file = 0; file < 8; ++file) {
        if (couldMate(position.at(file, rank))) return flagged == 'w' ? Result::BlackWin : Result::WhiteWin;
    }
    return Result::Draw;
}

struct Adjudication {
    int sequence = 0;
    unsigned length = 0;
    std::optional<Result> observe(const LabSettings& s, unsigned ply, std::optional<int> whiteCp) {
        int now = 0;
        if (whiteCp && ply >= 30 && s.drawWindow && std::abs(*whiteCp) <= static_cast<int>(s.drawMaxCp)) now = 1;
        if (whiteCp && ply >= 16 && s.winWindow && std::abs(*whiteCp) >= static_cast<int>(s.winMinCp))
            now = *whiteCp > 0 ? 2 : 3;
        length = now != 0 && sequence == now ? length + 1 : 1;
        sequence = now;
        if (now == 1 && length >= s.drawWindow) return Result::Draw;
        if (now >= 2 && length >= s.winWindow) return now == 2 ? Result::WhiteWin : Result::BlackWin;
        return std::nullopt;
    }
};

std::expected<PlayedGame, MatchFailure> play(const LabSession& session, const ScheduledGame& job,
                                             const std::array<int, 2>& cpus, const QStringList& signatures,
                                             const std::atomic_bool& stop) {
    const auto& settings = session.config();
    const auto opening = session.opening(job);
    auto initial = openingGame(opening);
    if (!initial) return std::unexpected(MatchFailure{'\0', initial.error()});
    const std::array ids{job.white, job.black};
    PlayedGame played{std::move(*initial), {}, {}, Result::Draw, {}};
    std::array<std::unique_ptr<TournamentEngine>, 2> engines;
    auto sign = [&](ParticipantId id, const QString& identity) {
        return (identity.isEmpty() ? session.engine(id).label : identity)
            + QStringLiteral(" [SHA-256: %1]").arg(signatures[static_cast<int>(id) - 1]);
    };
    for (unsigned i = 0; i < engines.size(); ++i) {
        if (stop.load()) return std::unexpected(MatchFailure{'\0', QStringLiteral("Tournament paused")});
        const auto& spec = session.engine(ids[i]);
        if (spec.protocol == Protocol::Cecp) engines[i] = std::make_unique<LabCecp>(stop);
        else engines[i] = std::make_unique<LabUci>(stop);
        if (auto startup = engines[i]->open(spec, cpus[i], settings.memoryPerEngineMiB); !startup)
            return std::unexpected(MatchFailure{i == 0 ? 'w' : 'b', startup.error()});
    }
    played.whiteVersion = sign(job.white, engines[0]->identity());
    played.blackVersion = sign(job.black, engines[1]->identity());
    QStringList moves;
    for (const auto& move : opening.moves) moves.push_back(QString::fromStdString(move));
    Adjudication adjudication;
    using Ms = std::chrono::milliseconds;
    game::GameClock clock({game::ClockRule::Fischer, Ms(settings.initialMs), Ms(settings.incrementMs)});
    QElapsedTimer monotonic;
    monotonic.start();
    clock.reset(played.game.position().sideToMove(), Ms(0));
    while (!stop.load()) {
        if (auto result = terminalResult(played.game)) {
            played.result = *result;
            played.termination = QStringLiteral("Chess rules");
            return played;
        }
        if (played.game.currentIndex() >= settings.maxPlies) {
            played.termination = QStringLiteral("Maximum plies");
            return played;
        }
        const auto side = played.game.position().sideToMove();
        const auto now = Ms(monotonic.elapsed());
        SearchBudget budget{settings.depth, settings.moveTimeoutMs, settings.initialMs, settings.incrementMs};
        if (settings.initialMs) {
            budget.whiteMs = static_cast<int>(clock.remaining('w', now).count());
            budget.blackMs = static_cast<int>(clock.remaining('b', now).count());
            const auto remaining = side == 'w' ? budget.whiteMs : budget.blackMs;
            budget.timeoutMs = std::min(budget.timeoutMs, static_cast<unsigned>(std::max(1, remaining)));
        }
        auto response = engines[side == 'w' ? 0 : 1]->search(played.game, moves, budget);
        const auto completedAt = Ms(monotonic.elapsed());
        if (stop.load()) return std::unexpected(MatchFailure{'\0', QStringLiteral("Tournament paused")});
        if (clock.flaggedSide(completedAt)) {
            played.result = flagResult(played.game.position(), side);
            played.termination = QStringLiteral("Flag fall");
            return played;
        }
        if (!response) return std::unexpected(MatchFailure{side, response.error(), std::move(played)});
        const auto uci = notation::formatUci(played.game.position(), response->move);
        if (!uci || !played.game.play(response->move))
            return std::unexpected(MatchFailure{side, QStringLiteral("Engine move failed legal validation"), std::move(played)});
        if (settings.initialMs) (void)clock.completeMove(side, completedAt);
        moves.push_back(QString::fromStdString(*uci));
        if (played.game.status().outcome == game::Outcome::Ongoing) {
            if (const auto result = adjudication.observe(settings, static_cast<unsigned>(played.game.currentIndex()),
                                                        response->whiteCentipawns)) {
                played.result = *result;
                played.termination = QStringLiteral("Evaluation adjudication");
                return played;
            }
        }
    }
    return std::unexpected(MatchFailure{'\0', QStringLiteral("Tournament paused")});
}

std::expected<LabRecord, QString> runOne(const LabSession& session, const ScheduledGame& job,
                                       const std::array<int, 2>& cpus, const QStringList& signatures,
                                       const std::atomic_bool& stop) {
    auto played = play(session, job, cpus, signatures, stop);
    if (!played && !stop.load() && session.config().failures == FailurePolicy::RetryOnce)
        played = play(session, job, cpus, signatures, stop);
    if (!played) {
        if (stop.load() || played.error().side == '\0' || session.config().failures != FailurePolicy::Forfeit)
            return std::unexpected(played.error().message);
        auto reason = std::move(played.error());
        const auto version = [&](ParticipantId id) {
            return session.engine(id).label + QStringLiteral(" [SHA-256: %1]").arg(signatures[static_cast<int>(id) - 1]);
        };
        if (reason.interrupted) {
            played = std::move(*reason.interrupted);
        } else {
            auto game = openingGame(session.opening(job));
            if (!game) return std::unexpected(game.error());
            played = PlayedGame{std::move(*game), version(job.white), version(job.black), Result::Draw, {}};
        }
        played->result = reason.side == 'w' ? Result::BlackWin : Result::WhiteWin;
        played->termination = QStringLiteral("Engine forfeit: ") + cleanIdentity(reason.message);
    }
    if (!played->game.setPlayerNames(session.engine(job.white).label.toStdString(),
                                     session.engine(job.black).label.toStdString()))
        return std::unexpected(QStringLiteral("Invalid PGN player names"));

    const auto result = played->result == Result::WhiteWin ? "1-0" : played->result == Result::BlackWin ? "0-1" : "1/2-1/2";
    std::vector<notation::PgnTag> tags{
        {"Event", session.config().title.toStdString()},
        {"Site", "?"}, {"Date", "????.??.??"},
        {"Round", std::to_string(session.roundOf(job.id))},
        {"White", played->game.whitePlayerName()}, {"Black", played->game.blackPlayerName()},
        {"Result", result},
        {"WhiteEngine", played->whiteVersion.toStdString()},
        {"BlackEngine", played->blackVersion.toStdString()},
        {"Termination", played->termination.toStdString()},
        {"ZelyraGameId", std::to_string(static_cast<unsigned>(job.id))},
    };
    if (session.config().initialMs)
        tags.push_back({"TimeControl", std::to_string(session.config().initialMs / 1000)
            + "+" + std::to_string(session.config().incrementMs / 1000)});
    notation::PgnGame game{std::move(tags), played->game.initialPosition(), {}, result, true};
    for (const auto& move : played->game.allMoves()) game.mainline.plies.push_back({move, {}, {}, {}});
    if (game.mainline.plies.empty())
        return LabRecord{job.id, played->result, played->whiteVersion, played->blackVersion, played->termination, {}};
    const auto pgn = notation::formatPgn(game);
    if (!pgn) return std::unexpected(QStringLiteral("Could not export confirmed game"));
    return LabRecord{job.id, played->result, played->whiteVersion, played->blackVersion, played->termination,
                     QByteArray::fromStdString(*pgn)};
}

std::expected<QStringList, QString> digestPrograms(const LabSettings& config, const std::atomic_bool& stop) {
    QStringList identities;
    for (const auto& engine : config.engines) {
        QFile file(engine.program);
        if (!QFileInfo(file).isFile() || !QFileInfo(file).isExecutable() || !file.open(QIODevice::ReadOnly))
            return std::unexpected(QStringLiteral("Engine is not executable: ") + engine.label);
        QCryptographicHash digest(QCryptographicHash::Sha256);
        while (!file.atEnd()) {
            if (stop.load()) return std::unexpected(QStringLiteral("Tournament paused"));
            const auto block = file.read(1024 * 1024);
            if (block.isEmpty() && !file.atEnd()) return std::unexpected(file.errorString());
            digest.addData(block);
        }
        identities.push_back(QString::fromLatin1(digest.result().toHex()));
    }
    return identities;
}

LabProgress progressFor(const LabSession& session, unsigned active, QString status) {
    unsigned scheduled = 0;
    for (const auto& round : session.plan().rounds()) scheduled += round.games.size();
    return {scheduled, static_cast<unsigned>(session.records().size()), active, std::move(status),
            session.plan().finished(), session.plan().standings()};
}

class MatchWorkers {
public:
    using Answer = std::expected<LabRecord, QString>;

    ~MatchWorkers() {
        stop.store(true);
        for (auto& thread : threads_) thread->wait();
    }

    void start(std::function<Answer()> match) {
        std::promise<Answer> promise;
        auto future = promise.get_future();
        auto thread = std::unique_ptr<QThread>(QThread::create(
            [match = std::move(match), promise = std::move(promise)]() mutable {
                try {
                    promise.set_value(match());
                } catch (...) {
                    promise.set_exception(std::current_exception());
                }
            }));
        futures.push_back(std::move(future));
        threads_.push_back(std::move(thread));
        threads_.back()->start();
    }

    std::atomic_bool stop{false};
    std::vector<std::future<Answer>> futures;

private:
    std::vector<std::unique_ptr<QThread>> threads_;
};
} // namespace

std::expected<LabSession, QString> runLab(const QString& path, std::optional<LabSettings> newSettings,
                                         const std::atomic_bool& stop, const LabProgressSink& progress) {
    QLockFile fileLock(path + QStringLiteral(".lock"));
    fileLock.setStaleLockTime(0);
    if (!fileLock.tryLock(0)) return std::unexpected(QStringLiteral("This tournament is in use"));

    const auto runtimePath = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimePath.isEmpty()) return std::unexpected(QStringLiteral("No private runtime directory for the resource lock"));
    const auto userLockPath = runtimePath + QStringLiteral("/zelyrachess-engine-lab.lock");
    QLockFile resources(userLockPath);
    resources.setStaleLockTime(0);
    if (!resources.tryLock(0)) return std::unexpected(QStringLiteral("Another engine laboratory run is active"));

    const bool create = newSettings.has_value();
    if (create && QFileInfo::exists(path)) return std::unexpected(QStringLiteral("Choose a new tournament file"));
    auto session = create ? LabSession::create(std::move(*newSettings)) : LabSession::load(path);
    if (!session) return session;
    const auto& config = session->config();
    const auto cores = availableCpus();
    if (config.cpuBudget > cores.size() || config.memoryBudgetMiB > physicalMemoryMiB())
        return std::unexpected(QStringLiteral("Requested resource budget exceeds this machine's capacity"));
    if (create) {
        if (const auto saved = session->save(path); !saved) return std::unexpected(saved.error());
    }
    if (session->plan().finished() || stop.load()) return session;
    if (progress) progress(progressFor(*session, 0, QStringLiteral("verify-engines")));
    auto signatures = digestPrograms(config, stop);
    if (!signatures) return std::unexpected(signatures.error());
    for (const auto& record : session->records()) {
        const auto* played = session->find(record.id);
        const auto expected = [&](ParticipantId id) {
            return QStringLiteral("[SHA-256: %1]").arg(signatures->at(static_cast<int>(id) - 1));
        };
        if (!played || !record.whiteVersion.endsWith(expected(played->white))
            || !record.blackVersion.endsWith(expected(played->black)))
            return std::unexpected(QStringLiteral("An engine executable changed since a confirmed game. Use a new tournament to compare the new version."));
    }

    const unsigned parallel = config.parallelGames;
    while (!stop.load() && !session->plan().finished()) {
        const auto jobs = session->pending(parallel);
        if (jobs.empty()) {
            if (const auto next = session->advance(); !next) return std::unexpected(next.error());
            continue;
        }
        if (progress) progress(progressFor(*session, static_cast<unsigned>(jobs.size()), QStringLiteral("start-engines")));
        // Give the workers an immutable snapshot so the coordinator can commit results as they arrive.
        const LabSession snapshot = *session;
        MatchWorkers workers;
        for (std::size_t i = 0; i < jobs.size(); ++i) {
            const std::array cpus{cores[i * 2], cores[i * 2 + 1]};
            workers.start([&, i, cpus] {
                return runOne(snapshot, jobs[i], cpus, *signatures, workers.stop);
            });
        }
        QString unresolved;
        unsigned running = static_cast<unsigned>(workers.futures.size());
        while (running > 0) {
            if (stop.load()) workers.stop.store(true);
            for (auto& worker : workers.futures) {
                if (!worker.valid() || worker.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) continue;
                auto outcome = worker.get();
                --running;
                if (!outcome) {
                    if (unresolved.isEmpty()) unresolved = outcome.error();
                    continue;
                }
                if (const auto recorded = session->accept(std::move(*outcome)); !recorded) {
                    return std::unexpected(recorded.error());
                }
                if (const auto saved = session->save(path); !saved) {
                    return std::unexpected(QStringLiteral("Autosave failed: ") + saved.error());
                }
                if (progress) progress(progressFor(*session, running, QStringLiteral("Game saved")));
            }
            if (running) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        if (!stop.load() && !unresolved.isEmpty()) return std::unexpected(unresolved);
    }
    if (progress) progress(progressFor(*session, 0, session->plan().finished() ? QStringLiteral("Completed") : QStringLiteral("Paused")));
    return session;
}

} // namespace zelyrachess::tournament
