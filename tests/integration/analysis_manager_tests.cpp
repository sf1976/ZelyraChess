#include "engine/uci/analysis_manager.h"
#include "engine/uci/analysis_queue.h"
#include <QCoreApplication>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <algorithm>

using namespace zelyrachess::engine;
static QString fakePath;

class AnalysisManagerTests final : public QObject {
    Q_OBJECT
private slots:
    void analysisQueuePersistsProgressAndPausesAfterRestart() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("analysis.json"));
        const QString root = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        const QString afterE4 = QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
        AnalysisQueue queue(path);
        QVERIFY(queue.replace({{0, 0, root, root, {}, false}, {1, 1, root, afterE4, {QStringLiteral("e2e4")}, false}}));
        QCOMPARE(queue.state(), AnalysisQueue::State::Running);
        QVERIFY(queue.completeCurrent());
        QCOMPARE(queue.cursor(), std::size_t(1));
        QVERIFY(queue.pause());
        {
            AnalysisQueue recovered(path);
            QVERIFY(recovered.load());
            QCOMPARE(recovered.state(), AnalysisQueue::State::Paused);
            QCOMPARE(recovered.cursor(), std::size_t(1));
            QVERIFY(recovered.current());
            QCOMPARE(recovered.current()->fen, afterE4);
            QVERIFY(recovered.resume());
            QVERIFY(recovered.completeCurrent());
            QCOMPARE(recovered.state(), AnalysisQueue::State::Completed);
            QCOMPARE(recovered.cursor(), std::size_t(2));
        }
        AnalysisQueue completed(path);
        QVERIFY(completed.load());
        QCOMPARE(completed.state(), AnalysisQueue::State::Completed);
    }

    void analysisQueueRejectsCorruptInputWithoutReplacingIt() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("analysis.json"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("{broken"), qint64(7));
        file.close();
        AnalysisQueue queue(path);
        QVERIFY(!queue.load());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("{broken"));
    }

    void multipleEnginesAndMultiPv() {
        AnalysisManager manager;
        const auto first = manager.addEngine({fakePath, {QStringLiteral("multipv")}, QStringLiteral("Multi fake")});
        const auto second = manager.addEngine({fakePath, {}, QStringLiteral("Standard fake")});
        QVERIFY(first); QVERIFY(second); QVERIFY(*first != *second);
        QVERIFY(!manager.addEngine({fakePath, {QStringLiteral("multipv")}, QStringLiteral("duplicate")}));
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*first), UciProcess::State::Ready, 3000);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*second), UciProcess::State::Ready, 3000);

        QSignalSpy infos(&manager, &AnalysisManager::analysisInfo);
        QSignalSpy finished(&manager, &AnalysisManager::analysisFinished);
        AnalysisRequest request;
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.multiPv = 3;
        request.depth = 4;
        request.infinite = false;
        QVERIFY(manager.analyze(request));
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 2, 3000);
        QCOMPARE(infos.count(), 3);
        int firstEngineRows = 0, secondEngineRows = 0, rankTwoRows = 0;
        for (const auto& event : infos) {
            const auto id = event.at(0).toULongLong();
            const auto line = event.at(2).toString();
            if (id == *first) ++firstEngineRows;
            if (id == *second) ++secondEngineRows;
            if (line.contains(QStringLiteral("multipv 2"))) ++rankTwoRows;
            QCOMPARE(event.at(1).toULongLong(), quint64(1));
        }
        QCOMPARE(firstEngineRows, 2);
        QCOMPARE(secondEngineRows, 1);
        QCOMPARE(rankTwoRows, 1);
    }

    void engineLimitIsEnforced() {
        AnalysisManager manager;
        for (std::size_t index = 0; index < AnalysisManager::kMaxEngines; ++index) {
            const auto id = manager.addEngine({fakePath, {QString::number(static_cast<qulonglong>(index))},
                                                QStringLiteral("Bounded fake %1").arg(index)});
            QVERIFY(id);
        }
        QCOMPARE(manager.engineCount(), AnalysisManager::kMaxEngines);
        QVERIFY(!manager.addEngine({fakePath, {QStringLiteral("ninth")}, QStringLiteral("Overflow fake")}));
    }

    void latestRequestWinsWhenStoppingSearch() {
        AnalysisManager manager;
        const auto id = manager.addEngine({fakePath, {QStringLiteral("multipv")}, QStringLiteral("Multi fake")});
        QVERIFY(id);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Ready, 3000);
        QSignalSpy infos(&manager, &AnalysisManager::analysisInfo);
        QSignalSpy finished(&manager, &AnalysisManager::analysisFinished);
        AnalysisRequest request;
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.depth = 4;
        request.infinite = false;
        QVERIFY(manager.analyze(request));
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
        request.moves.clear();
        QVERIFY(manager.analyze(request));
        QTRY_VERIFY_WITH_TIMEOUT(finished.count() >= 1, 3000);
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(infos.begin(), infos.end(), [](const auto& event) {
            return event.at(1).toULongLong() == 2;
        }), 3000);
        for (const auto& event : infos) QCOMPARE(event.at(1).toULongLong(), quint64(2));
    }

    void explicitStopCanBeFollowedByNewRequest() {
        AnalysisManager manager;
        const auto id = manager.addEngine({fakePath, {}, QStringLiteral("Restart fake")});
        QVERIFY(id);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Ready, 3000);
        QSignalSpy infos(&manager, &AnalysisManager::analysisInfo);
        QSignalSpy finished(&manager, &AnalysisManager::analysisFinished);
        QSignalSpy errors(&manager, &AnalysisManager::engineError);
        AnalysisRequest request;
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.infinite = true;
        QVERIFY(manager.analyze(request));
        QTRY_VERIFY_WITH_TIMEOUT(!infos.isEmpty(), 1000);
        infos.clear();
        manager.stop();
        request.infinite = false;
        request.depth = 4;
        QVERIFY(manager.analyze(request));
        QTRY_VERIFY_WITH_TIMEOUT(!finished.isEmpty(), 2000);
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(infos.begin(), infos.end(), [](const auto& event) {
            return event.at(1).toULongLong() == 2;
        }), 2000);
        QVERIFY2(errors.isEmpty(), qPrintable(errors.isEmpty() ? QString() : errors.constFirst().at(1).toString()));
        for (const auto& event : infos) QCOMPARE(event.at(1).toULongLong(), quint64(2));
    }

    void chess960NeedsAdvertisedOption() {
        AnalysisManager manager;
        const auto id = manager.addEngine({fakePath, {QStringLiteral("no-chess960")}, QStringLiteral("No 960 fake")});
        QVERIFY(id);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Ready, 3000);
        QSignalSpy errors(&manager, &AnalysisManager::engineError);
        AnalysisRequest request;
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.chess960 = true;
        request.infinite = false;
        QVERIFY(manager.analyze(request));
        QTRY_VERIFY_WITH_TIMEOUT(errors.count() > 0, 1000);
        QVERIFY(errors.constFirst().at(1).toString().contains(QStringLiteral("UCI_Chess960")));
    }

    void invalidPositionHistoryIsRejected() {
        AnalysisManager manager;
        const auto id = manager.addEngine({fakePath, {}, QStringLiteral("Single fake")});
        QVERIFY(id);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Ready, 3000);
        AnalysisRequest request;
        request.fen = QStringLiteral("not a fen");
        QVERIFY(!manager.analyze(request));
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.moves = {QStringLiteral("e2e5")};
        QVERIFY(!manager.analyze(request));
    }

    void multiPvIsClampedToEngineOptionBounds() {
        AnalysisManager manager;
        const auto id = manager.addEngine({fakePath, {QStringLiteral("low-multipv")}, QStringLiteral("Bounded fake")});
        QVERIFY(id);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Ready, 3000);
        QSignalSpy options(&manager, &AnalysisManager::engineOptionApplied);
        AnalysisRequest request;
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.multiPv = 7;
        request.infinite = false;
        QVERIFY(manager.analyze(request));
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(options.begin(), options.end(), [id](const auto& event) {
            return event.at(0).toULongLong() == *id && event.at(1).toString() == QStringLiteral("MultiPV") &&
                   event.at(2).toString() == QStringLiteral("2");
        }), 2000);
        QVERIFY(std::any_of(options.begin(), options.end(), [id](const auto& event) {
            return event.at(0).toULongLong() == *id && event.at(1).toString() == QStringLiteral("UCI_ShowWDL") &&
                   event.at(2).toString() == QStringLiteral("true");
        }));
    }

    void engineWdlIsEnabledAndForwarded() {
        AnalysisManager manager;
        const auto id = manager.addEngine({fakePath, {QStringLiteral("wdl")}, QStringLiteral("WDL fake")});
        QVERIFY(id);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Ready, 3000);
        QSignalSpy options(&manager, &AnalysisManager::engineOptionApplied);
        QSignalSpy infos(&manager, &AnalysisManager::analysisInfo);
        AnalysisRequest request;
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.infinite = false;
        QVERIFY(manager.analyze(request));
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(options.begin(), options.end(), [id](const auto& event) {
            return event.at(0).toULongLong() == *id && event.at(1).toString() == QStringLiteral("UCI_ShowWDL") &&
                   event.at(2).toString() == QStringLiteral("true");
        }), 2000);
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(infos.begin(), infos.end(), [](const auto& event) {
            return event.at(2).toString().contains(QStringLiteral("wdl 320 410 270"));
        }), 2000);
    }

    void engineCrashIsReportedAsynchronously() {
        AnalysisManager manager;
        const auto id = manager.addEngine({fakePath, {QStringLiteral("analysis-crash")}, QStringLiteral("Crash fake")});
        QVERIFY(id);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Ready, 3000);
        QSignalSpy errors(&manager, &AnalysisManager::engineError);
        AnalysisRequest request;
        request.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        request.infinite = false;
        QVERIFY(manager.analyze(request));
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*id), UciProcess::State::Failed, 2000);
        QVERIFY(!errors.isEmpty());
    }
};

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    fakePath = QString::fromLocal8Bit(argv[1]);
    QCoreApplication application(argc, argv);
    AnalysisManagerTests tests;
    char* testArguments[] = {argv[0], nullptr};
    return QTest::qExec(&tests, 1, testArguments);
}
#include "analysis_manager_tests.moc"
