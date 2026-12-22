#include "core/chess/position.h"
#include "core/notation/uci.h"
#include "engine/uci/analysis_queue.h"
#include "hardware/electronic_board_adapter.h"
#include "network/distributed_job_coordinator.h"
#include "network/network_worker_trust.h"
#include "network/tls_worker_transport.h"
#include "online/fics_client.h"
#include "online/move_sync_reconciler.h"
#include "plugins/plugin_host.h"
#include "services/local_worker_pool.h"

#include <QCoreApplication>
#include <QFile>
#include <QProcess>
#include <QSslCertificate>
#include <QSslKey>
#include <QTemporaryDir>
#include <QTest>
#include <atomic>
#include <chrono>
#include <thread>

namespace {

bool generateSelfSignedCert(const QString& certPath, const QString& keyPath, const QString& cn) {
    QProcess proc;
    proc.start(QStringLiteral("openssl"), {
        QStringLiteral("req"), QStringLiteral("-x509"),
        QStringLiteral("-newkey"), QStringLiteral("rsa:2048"),
        QStringLiteral("-nodes"),
        QStringLiteral("-keyout"), keyPath,
        QStringLiteral("-out"), certPath,
        QStringLiteral("-days"), QStringLiteral("2"),
        QStringLiteral("-subj"), QStringLiteral("/CN=%1").arg(cn),
    });
    return proc.waitForStarted(5000) && proc.waitForFinished(15000) && proc.exitCode() == 0;
}

zelyrachess::network::TlsIdentity loadIdentity(const QString& certPath, const QString& keyPath) {
    zelyrachess::network::TlsIdentity id;
    QFile cf(certPath), kf(keyPath);
    if (cf.open(QIODevice::ReadOnly)) id.certificate = QSslCertificate(&cf, QSsl::Pem);
    if (kf.open(QIODevice::ReadOnly)) id.privateKey = QSslKey(&kf, QSsl::Rsa, QSsl::Pem);
    return id;
}

} // namespace

class ExtensionsAndOpsTests final : public QObject {
    Q_OBJECT
private slots:
    // 1.6.0: Prioritized local worker pool, measurable CPU/memory budgets, cancellation & checkpoint resume
    void localWorkerPoolPriorityBudgetCancelAndResume() {
        using namespace zelyrachess::services;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString cpPath = dir.filePath(QStringLiteral("worker-checkpoints.json"));

        LocalWorkerPool pool({1, 256}, cpPath);

        // Task exceeding pool memory budget must be rejected
        WorkerTaskSpec oversized;
        oversized.taskId = QStringLiteral("too-big");
        oversized.memoryMiB = 512;
        oversized.executeStep = [](std::size_t, const std::atomic_bool&) { return true; };
        QVERIFY(!pool.submit(oversized));

        // Submit blocker + Low + High priority tasks under 1-CPU budget; High must preempt Low in queue!
        std::atomic_bool releaseBlocker{false};
        WorkerTaskSpec blocker;
        blocker.taskId = QStringLiteral("blocker");
        blocker.priority = WorkerPriority::Normal;
        blocker.cpuThreads = 1;
        blocker.memoryMiB = 64;
        blocker.totalSteps = 1;
        blocker.executeStep = [&](std::size_t, const std::atomic_bool&) {
            while (!releaseBlocker.load(std::memory_order_relaxed)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return true;
        };
        QVERIFY(pool.submit(blocker));

        WorkerTaskSpec lowTask;
        lowTask.taskId = QStringLiteral("low-job");
        lowTask.priority = WorkerPriority::Low;
        lowTask.cpuThreads = 1;
        lowTask.memoryMiB = 64;
        lowTask.totalSteps = 2;
        lowTask.executeStep = [](std::size_t, const std::atomic_bool&) { return true; };
        QVERIFY(pool.submit(lowTask));

        WorkerTaskSpec highTask;
        highTask.taskId = QStringLiteral("high-job");
        highTask.priority = WorkerPriority::High;
        highTask.cpuThreads = 1;
        highTask.memoryMiB = 128;
        highTask.totalSteps = 2;
        highTask.executeStep = [](std::size_t, const std::atomic_bool&) { return true; };
        QVERIFY(pool.submit(highTask));

        releaseBlocker.store(true, std::memory_order_relaxed);
        pool.waitForIdle();

        const auto order = pool.executionOrder();
        QCOMPARE(order.size(), std::size_t(3));
        QCOMPARE(order[0], QStringLiteral("blocker"));
        QCOMPARE(order[1], QStringLiteral("high-job"));
        QCOMPARE(order[2], QStringLiteral("low-job"));

        const auto tel = pool.telemetry();
        QCOMPARE(tel.completedTasks, std::size_t(3));
        QVERIFY(tel.peakCpuThreads <= 1);
        QVERIFY(tel.peakMemoryMiB <= 128);

        // Cancellation + checkpoint persistence + resume from confirmed step
        std::atomic_int ranSteps{0};
        WorkerTaskSpec cancelable;
        cancelable.taskId = QStringLiteral("resumable-job");
        cancelable.priority = WorkerPriority::Normal;
        cancelable.cpuThreads = 1;
        cancelable.memoryMiB = 64;
        cancelable.totalSteps = 5;
        cancelable.executeStep = [&](std::size_t step, const std::atomic_bool& cancelled) {
            ++ranSteps;
            if (step == 2) {
                // Simulate cancellation right after step 1 is confirmed
                while (!cancelled.load(std::memory_order_relaxed)) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
                return false;
            }
            return true;
        };
        QVERIFY(pool.submit(cancelable));
        QTRY_VERIFY_WITH_TIMEOUT(ranSteps.load() >= 3, 2000);
        QVERIFY(pool.cancelTask(QStringLiteral("resumable-job")));
        pool.waitForIdle();

        // Reload checkpoints in a brand-new pool instance and verify confirmedSteps == 2!
        LocalWorkerPool resumedPool({2, 256}, cpPath);
        QVERIFY(resumedPool.loadCheckpoints());
        const auto cp = resumedPool.checkpointFor(QStringLiteral("resumable-job"));
        QVERIFY(cp.has_value());
        QCOMPARE(cp->state, QStringLiteral("cancelled"));
        QCOMPARE(cp->confirmedSteps, std::size_t(2));

        std::vector<std::size_t> resumedStepIndices;
        WorkerTaskSpec resumeSpec;
        resumeSpec.taskId = QStringLiteral("resumable-job");
        resumeSpec.totalSteps = cp->totalSteps;
        resumeSpec.confirmedSteps = cp->confirmedSteps;
        resumeSpec.executeStep = [&](std::size_t step, const std::atomic_bool&) {
            resumedStepIndices.push_back(step);
            return true;
        };
        QVERIFY(resumedPool.submit(resumeSpec));
        resumedPool.waitForIdle();
        QCOMPARE(resumedStepIndices, (std::vector<std::size_t>{2, 3, 4}));
        QCOMPARE(resumedPool.checkpointFor(QStringLiteral("resumable-job"))->state, QStringLiteral("completed"));
    }

    // 1.6.1: AnalysisQueue priorities, resource budget & persistent provenance
    void analysisQueuePriorityBudgetAndProvenance() {
        using namespace zelyrachess::engine;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString qPath = dir.filePath(QStringLiteral("batch-queue.json"));
        const QString startFen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

        AnalysisQueue queue(qPath);
        queue.setSourceDatabasePath(QStringLiteral("/tmp/test-db.sqlite"));
        AnalysisJobConfig cfg;
        cfg.priority = AnalysisJobConfig::JobPriority::High;
        cfg.maxThreads = 4;
        cfg.maxHashMiB = 512;
        cfg.depth = 18;
        cfg.multiPv = 2;
        cfg.provenanceJobId = QStringLiteral("job-270-batch");
        cfg.provenanceCreatedAtUtc = QStringLiteral("2026-12-22T18:00:00Z");
        cfg.provenanceEngineVersion = QStringLiteral("Stockfish 17");
        queue.setJobConfig(cfg);

        AnalysisQueueJob j0{0, 0, startFen, startFen, {}, false, 10, AnalysisJobConfig::JobPriority::Normal};
        AnalysisQueueJob j1{1, 0, startFen, startFen, {}, false, 11, AnalysisJobConfig::JobPriority::Low};
        AnalysisQueueJob j2{2, 0, startFen, startFen, {}, false, 12, AnalysisJobConfig::JobPriority::High};
        QVERIFY(queue.replace({j0, j1, j2}));
        QVERIFY(queue.completeCurrent()); // Confirm j0 (cursor = 1)
        QVERIFY(queue.sortPendingByPriority()); // Reorders j2 ahead of j1 without touching confirmed j0!
        QCOMPARE(queue.jobs()[0].sourceGameId, std::int64_t(10));
        QCOMPARE(queue.jobs()[1].sourceGameId, std::int64_t(12));
        QCOMPARE(queue.jobs()[2].sourceGameId, std::int64_t(11));

        // Reload and verify priority, resource budget, and provenance persisted atomically
        AnalysisQueue reloaded(qPath);
        QVERIFY(reloaded.load());
        QCOMPARE(reloaded.cursor(), std::size_t(1));
        QCOMPARE(reloaded.jobs()[1].sourceGameId, std::int64_t(12));
        QCOMPARE(reloaded.jobs()[1].priority, AnalysisJobConfig::JobPriority::High);
        QCOMPARE(reloaded.jobConfig().maxThreads, 4);
        QCOMPARE(reloaded.jobConfig().maxHashMiB, 512);
        QCOMPARE(reloaded.jobConfig().provenanceJobId, QStringLiteral("job-270-batch"));
        QCOMPARE(reloaded.jobConfig().provenanceEngineVersion, QStringLiteral("Stockfish 17"));
    }

    // 1.7.0: Network Worker with real loopback mTLS, certificate pinning & strict command allowlist
    void mutualTlsWorkerAuthAndStrictProtocol() {
        using namespace zelyrachess::network;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // Strict command allowlist rejects arbitrary remote commands
        QVERIFY(!decodeWorkerMessage(R"({"protocol":"zelyra-worker/v1","command":"exec_shell","workerId":"w1","payload":{}})").has_value());
        QVERIFY(decodeWorkerMessage(R"({"protocol":"zelyra-worker/v1","command":"hello","workerId":"w1","payload":{}})").has_value());

        const QString srvCert = dir.filePath(QStringLiteral("srv.crt"));
        const QString srvKey = dir.filePath(QStringLiteral("srv.key"));
        const QString cliCert = dir.filePath(QStringLiteral("cli.crt"));
        const QString cliKey = dir.filePath(QStringLiteral("cli.key"));
        const QString rogueCert = dir.filePath(QStringLiteral("rogue.crt"));
        const QString rogueKey = dir.filePath(QStringLiteral("rogue.key"));
        QVERIFY(generateSelfSignedCert(srvCert, srvKey, QStringLiteral("zelyra-coordinator")));
        QVERIFY(generateSelfSignedCert(cliCert, cliKey, QStringLiteral("zelyra-worker-1")));
        QVERIFY(generateSelfSignedCert(rogueCert, rogueKey, QStringLiteral("rogue-worker")));

        const auto srvId = loadIdentity(srvCert, srvKey);
        const auto cliId = loadIdentity(cliCert, cliKey);
        const auto rogueId = loadIdentity(rogueCert, rogueKey);
        QVERIFY(srvId.valid() && cliId.valid() && rogueId.valid());

        const QString trustPath = dir.filePath(QStringLiteral("trust.json"));
        NetworkWorkerTrustStore serverTrust(trustPath);
        QVERIFY(serverTrust.trustCertificate(QStringLiteral("worker-1"), cliId.certificate, QStringLiteral("Trusted Worker")));
        NetworkWorkerTrustStore reloadedTrust(trustPath);
        QVERIFY(reloadedTrust.load());
        QVERIFY(reloadedTrust.isCertificateTrusted(cliId.certificate));
        QVERIFY(!reloadedTrust.isCertificateTrusted(rogueId.certificate));

        NetworkWorkerTrustStore clientTrust;
        QVERIFY(clientTrust.trustCertificate(QStringLiteral("coordinator"), srvId.certificate));

        MutualTlsWorkerServer server(srvId, reloadedTrust);
        QString receivedPeer;
        QString receivedCmd;
        bool rejectedRogue = false;
        server.onMessage = [&](const QString& peerId, const WorkerProtocolMessage& msg, QSslSocket*) {
            receivedPeer = peerId;
            receivedCmd = workerCommandName(msg.command);
        };
        server.onPeerRejected = [&](const QString&) { rejectedRogue = true; };
        QVERIFY(server.startListening(QHostAddress::LocalHost, 0));

        // 1. Rogue (unpinned) client must be rejected by the mTLS server!
        MutualTlsWorkerClient rogueClient(rogueId, clientTrust);
        bool rogueError = false;
        rogueClient.onRejectedOrError = [&](const QString&) { rogueError = true; };
        QVERIFY(rogueClient.connectToCoordinator(QStringLiteral("127.0.0.1"), server.serverPort()));
        QTRY_VERIFY_WITH_TIMEOUT(rejectedRogue, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(!rogueClient.isAuthenticated(), 5000);
        QVERIFY(rejectedRogue || rogueError);
        rogueClient.disconnectFromCoordinator();

        // 2. Trusted mTLS client must succeed & deliver a valid zelyra-worker/v1 message!
        MutualTlsWorkerClient trustedClient(cliId, clientTrust);
        bool authed = false;
        trustedClient.onAuthenticated = [&] { authed = true; };
        QVERIFY(trustedClient.connectToCoordinator(QStringLiteral("127.0.0.1"), server.serverPort()));
        QTRY_VERIFY_WITH_TIMEOUT(authed, 5000);
        QVERIFY(trustedClient.sendMessage({WorkerCommand::Hello, QStringLiteral("worker-1"), QJsonObject{}}));
        QTRY_COMPARE_WITH_TIMEOUT(receivedPeer, QStringLiteral("worker-1"), 5000);
        QCOMPARE(receivedCmd, QStringLiteral("hello"));
        trustedClient.disconnectFromCoordinator();
    }

    // 1.7.1: Distributed jobs with leases, bounded inputs, legality validation & outage recovery
    void distributedJobLeasesValidationAndOutageRecovery() {
        using namespace zelyrachess::network;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString statePath = dir.filePath(QStringLiteral("dist-jobs.json"));
        const QString startFen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

        DistributedJobCoordinator coord(statePath);
        // Bounded input validation rejects invalid depth or bad FEN
        QVERIFY(!coord.enqueue({QStringLiteral("bad-depth"), startFen, false, 999, 1, 1}));
        QVERIFY(!coord.enqueue({QStringLiteral("bad-fen"), QStringLiteral("not a fen"), false, 12, 1, 1}));

        QVERIFY(coord.enqueue({QStringLiteral("j-low"), startFen, false, 14, 1, 0}));
        QVERIFY(coord.enqueue({QStringLiteral("j-high"), startFen, false, 14, 1, 2}));

        // High priority job is leased first
        const auto lease1 = coord.grantNextLease(QStringLiteral("worker-a"), 1000, 10'000);
        QVERIFY(lease1.has_value());
        QCOMPARE(lease1->jobId, QStringLiteral("j-high"));
        QVERIFY(coord.renewLease(lease1->leaseId, QStringLiteral("worker-a"), 5000, 15'000));

        // Illegal PV/bestmove from worker must be rejected!
        DistributedJobResult illegalRes{
            QStringLiteral("j-high"), QStringLiteral("worker-a"), QStringLiteral("stockfish"),
            14, 30, false, 0, QStringLiteral("e2e5"), {QStringLiteral("e2e5")}, 0};
        QVERIFY(!coord.submitResult(lease1->leaseId, illegalRes, 6000));

        // Legal result is accepted & confirmed
        DistributedJobResult legalRes{
            QStringLiteral("j-high"), QStringLiteral("worker-a"), QStringLiteral("stockfish"),
            14, 32, false, 0, QStringLiteral("e2e4"), {QStringLiteral("e2e4"), QStringLiteral("e7e5")}, 0};
        QVERIFY(coord.submitResult(lease1->leaseId, legalRes, 6500));
        QCOMPARE(coord.confirmedCount(), std::size_t(1));

        // Lease second job, then simulate network outage (lease expires without heartbeat)
        const auto lease2 = coord.grantNextLease(QStringLiteral("worker-b"), 7000, 5'000);
        QVERIFY(lease2.has_value());
        QCOMPARE(lease2->jobId, QStringLiteral("j-low"));
        QCOMPARE(coord.reclaimExpiredLeases(15'000), std::size_t(1));
        QCOMPARE(coord.pendingCount(), std::size_t(1));
        QCOMPARE(coord.confirmedCount(), std::size_t(1));

        // Reload coordinator from disk: confirmed result survives, unconfirmed job is Pending!
        DistributedJobCoordinator recovered(statePath);
        QVERIFY(recovered.load());
        QCOMPARE(recovered.confirmedCount(), std::size_t(1));
        QCOMPARE(recovered.pendingCount(), std::size_t(1));
        QCOMPARE(recovered.job(QStringLiteral("j-high"))->confirmedResult->bestMoveUci, QStringLiteral("e2e4"));
    }

    // 1.8.0–1.8.2: Process-isolated plugin host, capability boundaries, crash isolation & SDK adapter
    void isolatedPluginHostCapabilitiesCrashAndSdkExample() {
        using namespace zelyrachess::plugins;
        const QString sdkScript = QStringLiteral(ZELYRACHESS_SOURCE_DIR) + QStringLiteral("/docs/plugins/examples/echo_epd_adapter.py");
        QVERIFY2(QFile::exists(sdkScript), qPrintable(sdkScript));

        IsolatedPluginHost host;
        QString err;
        // Grant ONLY EpdExport (deliberately NOT PgnImport)
        QVERIFY2(host.start(QStringLiteral("python3"), {sdkScript}, {PluginCapability::EpdExport}, 5000, &err),
                 qPrintable(err));
        QVERIFY(host.isRunning());
        QCOMPARE(host.manifest()->license, QStringLiteral("GPL-3.0-or-later"));

        // Allowed capability succeeds
        const auto okResp = host.invoke(PluginCapability::EpdExport, QStringLiteral("export_epd"), {
            {QStringLiteral("fen"), QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1")},
            {QStringLiteral("id"), QStringLiteral("sdk-test-1")},
        });
        QVERIFY(okResp.ok);
        QVERIFY(okResp.payload.value(QStringLiteral("epd")).toString().contains(QStringLiteral("id \"sdk-test-1\";")));

        // Disallowed capability is blocked by host before reaching plugin
        const auto deniedResp = host.invoke(PluginCapability::PgnImport, QStringLiteral("import_pgn"), {});
        QVERIFY(!deniedResp.ok);
        QCOMPARE(deniedResp.errorCode, QStringLiteral("capability_denied"));
        QVERIFY(host.isRunning());

        // Crash isolation: crashing plugin does NOT crash host!
        const auto crashResp = host.invoke(PluginCapability::EpdExport, QStringLiteral("simulate_crash"), {});
        QVERIFY(!crashResp.ok);
        QCOMPARE(crashResp.errorCode, QStringLiteral("plugin_crashed"));
        QVERIFY(!host.isRunning());
    }

    // 1.9.0: DGT electronic board binary stream parser & legal move inference (software protocol test)
    void dgtElectronicBoardProtocolParserAndMoveInference() {
        using namespace zelyrachess::hardware::dgt;
        const auto startPos = zelyrachess::chess::Position::fromFen(
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        QVERIFY(startPos.has_value());

        DgtBoardState initState;
        const std::string initialSquares =
            "rnbqkbnr"
            "pppppppp"
            "........"
            "........"
            "........"
            "........"
            "PPPPPPPP"
            "RNBQKBNR";
        for (std::size_t i = 0; i < 64; ++i) initState.squares[i] = initialSquares[i];

        // Feed leading noise + fragmented board dump + field updates for e2->e4 (DGT sq 52 -> sq 36)
        QByteArray stream;
        stream.append("\x01\x02", 2); // garbage bytes before header
        stream.append(buildBoardDumpPacket(initState));
        stream.append(buildFieldUpdatePacket(52, '.')); // lift white pawn from e2
        stream.append(buildFieldUpdatePacket(36, 'P')); // place white pawn on e4

        DgtStreamParser parser;
        int updates = 0;
        parser.onBoardStateChanged = [&](const DgtBoardState&) { ++updates; };
        // Feed in small fragmented chunks
        for (int offset = 0; offset < stream.size(); offset += 7) {
            parser.feed(stream.mid(offset, 7));
        }
        QVERIFY(parser.hasBoardDump());
        QCOMPARE(updates, 3);
        const auto inferred = inferLegalMoveFromBoardPlacement(*startPos, parser.state().toFenPlacement());
        QVERIFY(inferred.has_value());
        const auto uci = zelyrachess::notation::formatUci(*startPos, *inferred);
        QVERIFY(uci.has_value());
        QCOMPARE(QString::fromStdString(*uci), QStringLiteral("e2e4"));
    }

    // 1.9.2: Move synchronization & controlled reconnect recovery
    void moveSyncReconcilerAndDisconnectRecovery() {
        using namespace zelyrachess::online;
        MoveSyncReconciler sync;
        QVERIFY(sync.stageLocalMove(QStringLiteral("e2e4")));
        QVERIFY(!sync.stageLocalMove(QStringLiteral("d2d4"))); // only one optimistic move at a time

        // Confirm pending move via authoritative server line
        const auto r1 = sync.reconcileAuthoritativeMoves({QStringLiteral("e2e4")});
        QCOMPARE(r1.outcome, ReconcileOutcome::ConfirmedPendingMove);
        QCOMPARE(r1.confirmedPlyCount, std::size_t(1));
        QVERIFY(!sync.pendingLocalMove().has_value());

        // Illegal authoritative move is rejected safely
        const auto bad = sync.reconcileAuthoritativeMoves({QStringLiteral("e2e4"), QStringLiteral("e7e1")});
        QCOMPARE(bad.outcome, ReconcileOutcome::RejectedInvalidRemote);
        QCOMPARE(sync.confirmedMovesUci().size(), 1);

        // Simulate disconnect with pending local move lost on wire -> controlled rollback on reconnect
        QVERIFY(sync.stageLocalMove(QStringLiteral("e7e5")));
        sync.markDisconnected();
        const auto rec = sync.reconcileAuthoritativeMoves({QStringLiteral("e2e4")});
        QCOMPARE(rec.outcome, ReconcileOutcome::RecoveredFromDivergence);
        QVERIFY(rec.pendingCleared);
        QVERIFY(!sync.isDisconnected());
        QCOMPARE(sync.confirmedMovesUci().size(), 1);
    }

    // 1.9.3: FICS protocol hardening (fragmented/coalesced messages, login error, game end, PGN export)
    void ficsProtocolFragmentedCoalescedLoginErrorAndGameEnd() {
        using namespace zelyrachess::online;
        FicsClient client;
        QList<FicsStyle12State> states;
        QString endedSummary;
        QString loginErr;
        QList<bool> liveTransitions;
        client.onBoardStateReceived = [&](const FicsStyle12State& st) { states.push_back(st); };
        client.onGameEnded = [&](const QString& msg) { endedSummary = msg; };
        client.onLoginFailed = [&](const QString& msg) { loginErr = msg; };
        client.onLiveGameActiveChanged = [&](bool active) { liveTransitions.push_back(active); };

        // Fragmented Style 12 message (live playing, relation=1) coalesced with a second move & game end
        const QByteArray style12Move1 =
            "<12> rnbqkbnr pppp-ppp -------- ----p--- ----P--- -------- PPPP-PPP RNBQKBNR W -1 1 1 1 1 0 42 Alice Bob 1 5 0 39 39 298 299 2 P/e7-e5 (0:01) e5 0 0 0\r\n";
        const QByteArray gameEndLine =
            "{Game 42 (Alice vs. Bob) Bob forfeits on time} 1-0\r\n";
        const QByteArray combined = style12Move1 + gameEndLine;

        // Feed split across arbitrary TCP chunk boundaries
        client.feedRawBytes(combined.left(45));
        QCOMPARE(states.size(), 0);
        client.feedRawBytes(combined.mid(45, 70));
        client.feedRawBytes(combined.mid(115));

        QCOMPARE(states.size(), 1);
        QCOMPARE(states.front().whiteName, QStringLiteral("Alice"));
        QCOMPARE(states.front().blackName, QStringLiteral("Bob"));
        QCOMPARE(states.front().whiteSeconds, 298);
        QCOMPARE(states.front().blackSeconds, 299);
        QVERIFY(endedSummary.contains(QStringLiteral("forfeits on time")));
        QVERIFY(!client.isPlayingLiveGame());
        QCOMPARE(liveTransitions, (QList<bool>{true, false}));

        const QString pgn = client.exportRecordedPgn(QStringLiteral("1-0"));
        QVERIFY(pgn.contains(QStringLiteral("[White \"Alice\"]")));
        QVERIFY(pgn.contains(QStringLiteral("e5")));

        // Login failure detection clears session safely
        client.feedRawBytes("**** Invalid password! ****\r\n");
        QVERIFY(loginErr.contains(QStringLiteral("Invalid password")));
        QVERIFY(!client.isLoggedIn());
    }
};

QTEST_MAIN(ExtensionsAndOpsTests)
#include "extensions_and_ops_tests.moc"
