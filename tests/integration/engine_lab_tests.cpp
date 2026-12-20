#include "tournament/lab_runner.h"

#include <QCoreApplication>
#include <QFile>
#include <QLockFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <set>
#include <source_location>
#include <string>
#include <thread>

using namespace zelyrachess::tournament;

namespace {
void require(bool condition, const QString& message,
             std::source_location location = std::source_location::current()) {
    if (condition) return;
    std::cerr << location.line() << ": " << message.toStdString() << '\n';
    std::exit(1);
}

void write(const QString& path, const QByteArray& data) {
    QFile f(path);
    require(f.open(QIODevice::WriteOnly) && f.write(data) == data.size(), path);
}

QByteArray read(const QString& path) {
    QFile f(path);
    require(f.open(QIODevice::ReadOnly), path);
    return f.readAll();
}

LabSettings testConfig(const QString& fake) {
    LabSettings config;
    config.title = QStringLiteral("Local version comparison");
    config.engines = {{QStringLiteral("Version A"), fake, {QStringLiteral("match-checkmate")}},
                      {QStringLiteral("Version B"), fake, {QStringLiteral("match-checkmate")}}};
    config.plan.returnGames = true;
    config.depth = 1;
    config.moveTimeoutMs = 1500;
    return config;
}

void fakeCecp() {
    for (std::string line; std::getline(std::cin, line);) {
        if (line == "protover 2")
            std::cout << "feature myname=\"CECP test process\" ping=1 setboard=1 done=1\n" << std::flush;
        else if (line.starts_with("ping "))
            std::cout << "pong " << line.substr(5) << '\n' << std::flush;
        else if (line == "go")
            std::cout << "move c7b7\n" << std::flush;
        else if (line == "quit") return;
    }
}
void fakeUci(bool slow) {
    for (std::string line; std::getline(std::cin, line);) {
        if (line == "uci") std::cout << "id name Scored fixture\nuciok\n" << std::flush;
        else if (line == "isready") std::cout << "readyok\n" << std::flush;
        else if (line.starts_with("go ")) {
            if (slow) std::this_thread::sleep_for(std::chrono::seconds(2));
            std::cout << "info depth 1 score cp 0\nbestmove a1c1\n" << std::flush;
        } else if (line == "quit") return;
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--cecp-fixture") {
        fakeCecp();
        return 0;
    }
    if (argc > 1 && (std::string(argv[1]) == "--score-fixture" || std::string(argv[1]) == "--slow-fixture")) {
        fakeUci(std::string(argv[1]) == "--slow-fixture");
        return 0;
    }

    QCoreApplication app(argc, argv);
    const auto fixture = qEnvironmentVariable("ZELYRACHESS_LAB_UCI_FIXTURE");
    require(QFile::exists(fixture), QStringLiteral("fake UCI executable is available"));
    if (app.arguments().size() == 3 && app.arguments().at(1) == QStringLiteral("--kill-worker")) {
        std::atomic_bool stop{false};
        auto result = runLab(app.arguments().at(2), testConfig(fixture), stop, [](const LabProgress& state) {
            if (state.completed == 1 && state.active == 0) {
                std::cout << "checkpoint\n" << std::flush;
                // The supervising process kills this instance after a durable save.
                std::this_thread::sleep_for(std::chrono::seconds(30));
            }
        });
        return result ? 0 : 1;
    }

    QTemporaryDir directory;
    require(directory.isValid(), QStringLiteral("temporary directory"));
    std::atomic_bool stop{false};
    const auto path = directory.filePath(QStringLiteral("tournament.zct.json"));
    auto config = testConfig(fixture);
    if (QThread::idealThreadCount() < 2) return 77;
    config.parallelGames = 2;
    config.cpuBudget = 2;
    require(!LabSession::create(config), QStringLiteral("CPU overbooking is rejected"));
    config.cpuBudget = 4;
    require(!LabSession::create(config), QStringLiteral("memory overbooking is rejected"));
    config.memoryBudgetMiB = 2048;
    if (QThread::idealThreadCount() < 4) {
        config.parallelGames = 1;
        config.cpuBudget = 2;
        config.memoryBudgetMiB = 1024;
    }

    const auto fenFile = directory.filePath(QStringLiteral("openings.fen"));
    write(fenFile, "# One paired opening\nrnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\n");
    auto openings = readOpenings(fenFile);
    require(openings && openings->size() == 1, QStringLiteral("FEN opening imported"));
    config.openings = *openings;
    auto preview = LabSession::create(config);
    require(preview.has_value(), preview ? QString{} : preview.error());
    const auto jobs = preview->pending(2);
    require(jobs.size() == 2 && jobs[0].white == jobs[1].black && preview->opening(jobs[0]) == preview->opening(jobs[1]),
            QStringLiteral("return games use the same opening"));
    unsigned peak = 0;
    std::set<QString> progressStages;
    const auto parallel = runLab(path, config, stop, [&](const LabProgress& state) {
        peak = std::max(peak, state.active);
        progressStages.insert(state.current);
    });
    require(parallel.has_value(), parallel ? QString{} : parallel.error());
    require(progressStages.contains(QStringLiteral("verify-engines"))
                && progressStages.contains(QStringLiteral("start-engines")),
            QStringLiteral("progress reports engine verification and startup"));
    require(peak == config.parallelGames && parallel->records().size() == 2 && parallel->plan().finished(),
            QStringLiteral("two simultaneous games produce two completed records"));
    const auto unchanged = runLab(path, std::nullopt, stop);
    require(unchanged && unchanged->records().size() == 2, QStringLiteral("resuming a completed plan does not replay games"));

    const auto pgn = directory.filePath(QStringLiteral("games.pgn"));
    const auto csv = directory.filePath(QStringLiteral("score.csv"));
    require(parallel->report(pgn, false).has_value() && parallel->report(csv, true).has_value(), QStringLiteral("PGN and CSV export"));
    require(read(pgn).count("[Result \"0-1\"]") == 2 && read(csv).count("Zelyra Fake") == 4,
            QStringLiteral("canonical PGN result and version provenance"));
    const auto counts = parallel->compare(ParticipantId{1}, ParticipantId{2});
    require(counts.wins == 1 && counts.losses == 1, QStringLiteral("version statistics normalize both colors"));

    const auto aborted = directory.filePath(QStringLiteral("aborted.zct.json"));
    QProcess worker;
    worker.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--kill-worker"), aborted});
    require(worker.waitForStarted(4000), QStringLiteral("crash worker starts"));
    QByteArray workerOutput;
    for (int i = 0; i < 10 && !workerOutput.contains("checkpoint"); ++i) {
        worker.waitForReadyRead(2000);
        workerOutput += worker.readAllStandardOutput();
    }
    require(workerOutput.contains("checkpoint"), QStringLiteral("worker autosaved before simulated process crash"));
    worker.kill();
    require(worker.waitForFinished(4000), QStringLiteral("simulated crash terminates worker"));
    const auto snapshot = LabSession::load(aborted);
    require(snapshot && snapshot->records().size() == 1, QStringLiteral("confirmed game survived termination"));
    const auto resumed = runLab(aborted, std::nullopt, stop);
    require(resumed.has_value(), resumed ? QString{} : resumed.error());
    require(resumed->records().size() == 2 && resumed->records()[0].id != resumed->records()[1].id
                && snapshot->records()[0].id == resumed->records()[0].id,
            QStringLiteral("restarted tournament preserves original result without duplicate games"));

    const auto cecpPath = directory.filePath(QStringLiteral("cecp.zct.json"));
    auto cecp = testConfig(fixture);
    cecp.plan.returnGames = false;
    cecp.engines[0] = {QStringLiteral("CECP"), QCoreApplication::applicationFilePath(),
                      {QStringLiteral("--cecp-fixture")}, Protocol::Cecp};
    cecp.openings = {Opening{"k7/2Q5/2K5/8/8/8/8/8 w - - 0 1", {}}};
    const auto classic = runLab(cecpPath, cecp, stop);
    require(classic.has_value(), classic ? QString{} : classic.error());
    require(classic->records().size() == 1 && classic->records().front().result == Result::WhiteWin
            && classic->records().front().pgn.contains("Qb7#"), QStringLiteral("negotiated mixed CECP/UCI game"));

    auto failed = testConfig(fixture);
    failed.plan.returnGames = false;
    failed.engines[0].arguments = {QStringLiteral("illegal-bestmove")};
    const auto failPath = directory.filePath(QStringLiteral("failure.zct.json"));
    require(!runLab(failPath, failed, stop), QStringLiteral("invalid engine move pauses by default"));
    const auto failure = LabSession::load(failPath);
    require(failure && failure->records().empty(), QStringLiteral("failed game has no fabricated result"));
    failed.failures = FailurePolicy::Forfeit;
    const auto forfeited = runLab(directory.filePath(QStringLiteral("forfeit.zct.json")), failed, stop);
    require(forfeited && forfeited->records().size() == 1 && forfeited->records().front().result == Result::BlackWin,
            QStringLiteral("explicit forfeit policy is honored"));
    require(forfeited->records().front().pgn.isEmpty(),
            QStringLiteral("a forfeit before any move does not invent a PGN move"));

    auto flag = testConfig(fixture);
    flag.plan.returnGames = false;
    flag.initialMs = 1000;
    flag.incrementMs = 1000;
    flag.moveTimeoutMs = 2500;
    flag.engines[0].program = QCoreApplication::applicationFilePath();
    flag.engines[0].arguments = {QStringLiteral("--slow-fixture")};
    const auto timed = runLab(directory.filePath(QStringLiteral("flag.zct.json")), flag, stop);
    require(timed && timed->records().size() == 1 && timed->records()[0].result == Result::BlackWin
                && timed->records()[0].termination == QStringLiteral("Flag fall"),
            timed ? QStringLiteral("Fischer clock scores an expired search") : timed.error());

    const auto book = directory.filePath(QStringLiteral("paired.pgn"));
    write(book,
        "[Event \"Opening\"]\n\n1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 4. Ba4 Nf6 5. O-O Be7 "
        "6. Re1 b5 7. Bb3 d6 8. c3 O-O 9. h3 Nb8 10. d4 Nbd7 11. c4 c6 12. Nc3 Bb7 "
        "13. a3 Re8 14. Ba2 Bf8 15. Be3 h6 *\n\n[Event \"Second opening\"]\n\n1. d4 d5 *\n");
    const auto pairOpenings = readOpenings(book, 30);
    require(pairOpenings && pairOpenings->size() == 2 && pairOpenings->front().moves.size() == 30,
            pairOpenings ? QStringLiteral("multiple PGN openings parsed with requested prefix length") : pairOpenings.error());
    auto adjudicated = testConfig(fixture);
    adjudicated.plan.returnGames = false;
    adjudicated.openings = *pairOpenings;
    adjudicated.drawWindow = 1;
    adjudicated.engines[0].program = QCoreApplication::applicationFilePath();
    adjudicated.engines[0].arguments = {QStringLiteral("--score-fixture")};
    const auto judged = runLab(directory.filePath(QStringLiteral("adjudication.zct.json")), adjudicated, stop);
    require(judged && judged->records().size() == 1 && judged->records()[0].result == Result::Draw
                && judged->records()[0].termination == QStringLiteral("Evaluation adjudication"),
            judged ? QStringLiteral("configured draw adjudication") : judged.error());

    const auto stockfish = qEnvironmentVariable("ZELYRACHESS_LAB_REAL_UCI");
    const auto gnuchess = qEnvironmentVariable("ZELYRACHESS_LAB_REAL_CECP");
    if (!stockfish.isEmpty() && !gnuchess.isEmpty()) {
        auto real = cecp;
        real.plan.returnGames = true;
        real.engines[0] = {QStringLiteral("GNU Chess"), gnuchess, {QStringLiteral("-x")}, Protocol::Cecp};
        real.engines[1] = {QStringLiteral("Stockfish"), stockfish, {}, Protocol::Uci};
        real.depth = 2;
        real.moveTimeoutMs = 6000;
        const auto verified = runLab(directory.filePath(QStringLiteral("real.zct.json")), real, stop);
        require(verified && verified->records().size() == 2 && verified->records()[0].result == Result::WhiteWin
                    && verified->records()[1].result == Result::WhiteWin,
                verified ? QStringLiteral("real GNU Chess and Stockfish legal game") : verified.error());
        std::cout << "GNU Chess and Stockfish interoperability passed\n";
    }

    const auto malformed = directory.filePath(QStringLiteral("malformed.zct.json"));
    write(malformed, "{\"version\":999}");
    require(!LabSession::load(malformed), QStringLiteral("unsupported versions are rejected"));
    std::cout << "Parallel tournament, autosave, process crash/restart, reports and CECP checks passed\n";
}
