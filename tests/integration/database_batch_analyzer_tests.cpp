#include "database/database.h"
#include "engine/uci/database_batch_analyzer.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <sqlite3.h>

using namespace zelyrachess;
static QString fakePath;

class DatabaseBatchAnalyzerTests final : public QObject {
    Q_OBJECT
private slots:
    void realStockfishAnalyzesAndPersistsDatabasePositions() {
        const auto stockfish = qEnvironmentVariable("ZELYRACHESS_REAL_UCI_ENGINE");
        if (stockfish.isEmpty()) QSKIP("set ZELYRACHESS_REAL_UCI_ENGINE to run the optional real-engine database batch test");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto databasePath = directory.filePath(QStringLiteral("real.sqlite"));
        database::Database database;
        QVERIFY(!database.open(databasePath.toStdString()));
        QVERIFY(!database.executeSql(R"SQL(
INSERT INTO games(id,result,pgn) VALUES (7,'1-0','[Event "Real engine"]

1. e4 e5 1-0');
)SQL"));

        engine::AnalysisManager manager(nullptr, directory.path());
        const auto engineId = manager.addEngine({stockfish, {}, QStringLiteral("Stockfish integration")});
        QVERIFY(engineId);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*engineId), engine::UciProcess::State::Ready, 10000);
        QTRY_VERIFY_WITH_TIMEOUT(manager.engineFingerprint(*engineId).size() == 64, 10000);
        engine::DatabaseBatchAnalyzer analyzer(manager);
        QSignalSpy finished(&analyzer, &engine::DatabaseBatchAnalyzer::finished);
        QVERIFY(analyzer.start(databasePath, directory.filePath(QStringLiteral("real-queue.json")), {}, 6, 1));
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 30000);
        QVERIFY2(finished.constFirst().at(0).toBool(), qPrintable(finished.constFirst().at(1).toString()));
        QCOMPARE(analyzer.state(), engine::AnalysisQueue::State::Completed);

        sqlite3* raw = nullptr;
        QCOMPARE(sqlite3_open(databasePath.toUtf8().constData(), &raw), SQLITE_OK);
        sqlite3_stmt* statement = nullptr;
        QCOMPARE(sqlite3_prepare_v2(raw, "SELECT count(*), count(DISTINCT engine_fingerprint) FROM game_analysis WHERE game_id=7", -1, &statement, nullptr), SQLITE_OK);
        QCOMPARE(sqlite3_step(statement), SQLITE_ROW);
        QCOMPARE(sqlite3_column_int(statement, 0), 3);
        QCOMPARE(sqlite3_column_int(statement, 1), 1);
        sqlite3_finalize(statement);
        sqlite3_close(raw);
    }

    void realStockfishRestartsAndResumesPausedDatabaseQueue() {
        const auto stockfish = qEnvironmentVariable("ZELYRACHESS_REAL_UCI_ENGINE");
        if (stockfish.isEmpty()) QSKIP("set ZELYRACHESS_REAL_UCI_ENGINE to run the optional real-engine database resume test");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto databasePath = directory.filePath(QStringLiteral("resume.sqlite"));
        const auto queuePath = directory.filePath(QStringLiteral("resume-queue.json"));
        database::Database database;
        QVERIFY(!database.open(databasePath.toStdString()));
        for (int id = 100; id < 108; ++id) {
            const auto insert = QStringLiteral(
                "INSERT INTO games(id,result,pgn) VALUES (%1,'*','[Event \"Resume fixture %1\"]\n\n1. e4 e5 *')")
                .arg(id);
            QVERIFY(!database.executeSql(insert.toStdString()));
        }

        engine::AnalysisManager manager(nullptr, directory.path());
        auto engineId = manager.addEngine({stockfish, {}, QStringLiteral("Stockfish resume integration")});
        QVERIFY(engineId);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*engineId), engine::UciProcess::State::Ready, 10000);
        QTRY_VERIFY_WITH_TIMEOUT(manager.engineFingerprint(*engineId).size() == 64, 10000);

        {
            engine::DatabaseBatchAnalyzer analyzer(manager);
            QSignalSpy finished(&analyzer, &engine::DatabaseBatchAnalyzer::finished);
            QSignalSpy info(&manager, &engine::AnalysisManager::analysisInfo);
            QVERIFY(analyzer.start(databasePath, queuePath, {}, 18, 1));
            QTRY_VERIFY_WITH_TIMEOUT(info.count() > 0, 10000);
            QVERIFY(analyzer.pause());
            QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 15000);
            QVERIFY2(finished.constFirst().at(0).toBool(), qPrintable(finished.constFirst().at(1).toString()));
            QCOMPARE(analyzer.state(), engine::AnalysisQueue::State::Paused);
            QVERIFY(analyzer.cursor() < analyzer.jobCount());
        }

        QVERIFY(manager.removeEngine(*engineId));
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*engineId), engine::UciProcess::State::Stopped, 10000);
        engineId = manager.addEngine({stockfish, {}, QStringLiteral("Stockfish restarted")});
        QVERIFY(engineId);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*engineId), engine::UciProcess::State::Ready, 10000);
        QTRY_VERIFY_WITH_TIMEOUT(manager.engineFingerprint(*engineId).size() == 64, 10000);

        engine::DatabaseBatchAnalyzer restored(manager);
        QSignalSpy resumedFinished(&restored, &engine::DatabaseBatchAnalyzer::finished);
        QVERIFY(restored.resumeSaved(databasePath, queuePath, 18, 1));
        QTRY_COMPARE_WITH_TIMEOUT(resumedFinished.count(), 1, 90000);
        QVERIFY2(resumedFinished.constFirst().at(0).toBool(), qPrintable(resumedFinished.constFirst().at(1).toString()));
        QCOMPARE(restored.state(), engine::AnalysisQueue::State::Completed);
        QCOMPARE(restored.cursor(), std::size_t{24});

        sqlite3* raw = nullptr;
        QCOMPARE(sqlite3_open(databasePath.toUtf8().constData(), &raw), SQLITE_OK);
        sqlite3_stmt* statement = nullptr;
        QCOMPARE(sqlite3_prepare_v2(raw, "SELECT count(*) FROM game_analysis", -1, &statement, nullptr), SQLITE_OK);
        QCOMPARE(sqlite3_step(statement), SQLITE_ROW);
        QVERIFY(sqlite3_column_int(statement, 0) >= 24);
        sqlite3_finalize(statement);
        sqlite3_close(raw);
    }

    void analyzesFilteredDatabaseAndPersistsWhitePerspectiveProvenance() {
        QVERIFY2(!fakePath.isEmpty(), "fake UCI engine executable missing");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto databasePath = directory.filePath(QStringLiteral("games.sqlite"));
        database::Database database;
        QVERIFY2(!database.open(databasePath.toStdString()), "database open failed");
        QVERIFY2(!database.executeSql(R"SQL(
INSERT INTO players(id,name) VALUES (1,'Alice'),(2,'Bob'),(3,'Carol');
INSERT INTO games(id,white_player_id,black_player_id,played_on,result,pgn)
 VALUES (101,1,2,'2024-01-01','1-0','[White "Alice"]
[Black "Bob"]

1. e4 e5 1-0'),
        (102,3,2,'2024-01-02','0-1','[White "Carol"]
[Black "Bob"]

1. d4 d5 0-1');
)SQL"), "fixture insert failed");

        engine::AnalysisManager manager(nullptr, directory.path());
        const auto engineId = manager.addEngine({fakePath, {QStringLiteral("analysis-delay")}, QStringLiteral("Batch fake")});
        QVERIFY(engineId);
        QTRY_COMPARE_WITH_TIMEOUT(manager.engineState(*engineId), engine::UciProcess::State::Ready, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(manager.engineFingerprint(*engineId).size() == 64, 5000);

        engine::DatabaseBatchAnalyzer analyzer(manager);
        QSignalSpy finished(&analyzer, &engine::DatabaseBatchAnalyzer::finished);
        QSignalSpy progress(&analyzer, &engine::DatabaseBatchAnalyzer::progressChanged);
        QSignalSpy info(&manager, &engine::AnalysisManager::analysisInfo);
        database::GameSearchOptions filter;
        filter.playerName = "Alice";
        QVERIFY(analyzer.start(databasePath, directory.filePath(QStringLiteral("queue.json")), filter, 4, 1));
        QTRY_VERIFY_WITH_TIMEOUT(info.count() > 0, 10000);
        QVERIFY(analyzer.pause());
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 10000);
        QVERIFY(finished.constFirst().at(0).toBool());
        QCOMPARE(analyzer.state(), engine::AnalysisQueue::State::Paused);
        QCOMPARE(analyzer.cursor(), std::size_t{1});

        engine::DatabaseBatchAnalyzer restored(manager);
        QSignalSpy restoredFinished(&restored, &engine::DatabaseBatchAnalyzer::finished);
        QSignalSpy queueLoaded(&restored, &engine::DatabaseBatchAnalyzer::savedQueueLoaded);
        const auto queuePath = directory.filePath(QStringLiteral("queue.json"));
        QVERIFY(restored.loadSavedQueue(queuePath));
        QTRY_COMPARE_WITH_TIMEOUT(queueLoaded.count(), 1, 10000);
        QVERIFY(queueLoaded.constFirst().at(0).toBool());
        QVERIFY(!restored.resumeSaved(directory.filePath(QStringLiteral("different.sqlite")), queuePath, 4, 1));
        QVERIFY(restored.resumeSaved(databasePath, queuePath, 4, 1));
        QTRY_COMPARE_WITH_TIMEOUT(restoredFinished.count(), 1, 15000);
        QVERIFY(restoredFinished.constFirst().at(0).toBool());
        QCOMPARE(restored.state(), engine::AnalysisQueue::State::Completed);
        QCOMPARE(restored.cursor(), std::size_t{3});
        QVERIFY(progress.count() >= 1);

        sqlite3* raw = nullptr;
        QCOMPARE(sqlite3_open(databasePath.toUtf8().constData(), &raw), SQLITE_OK);
        sqlite3_stmt* statement = nullptr;
        QCOMPARE(sqlite3_prepare_v2(raw, "SELECT count(*), min(game_id), max(game_id), min(score_white) FROM game_analysis", -1, &statement, nullptr), SQLITE_OK);
        QCOMPARE(sqlite3_step(statement), SQLITE_ROW);
        QCOMPARE(sqlite3_column_int(statement, 0), 3);
        QCOMPARE(sqlite3_column_int64(statement, 1), sqlite3_int64{101});
        QCOMPARE(sqlite3_column_int64(statement, 2), sqlite3_int64{101});
        QCOMPARE(sqlite3_column_int(statement, 3), -23);
        sqlite3_finalize(statement);
        QCOMPARE(sqlite3_prepare_v2(raw, "SELECT provenance_json FROM game_analysis LIMIT 1", -1, &statement, nullptr), SQLITE_OK);
        QCOMPARE(sqlite3_step(statement), SQLITE_ROW);
        const auto* provenance = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
        QVERIFY(provenance);
        const auto provenanceObject = QJsonDocument::fromJson(QByteArray(provenance)).object();
        QCOMPARE(provenanceObject.value(QStringLiteral("engineFingerprint")).toString(), manager.engineFingerprint(*engineId));
        QCOMPARE(provenanceObject.value(QStringLiteral("scorePerspective")).toString(), QStringLiteral("white"));
        sqlite3_finalize(statement);
        sqlite3_close(raw);
    }
};

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    fakePath = QString::fromLocal8Bit(argv[1]);
    QCoreApplication application(argc, argv);
    DatabaseBatchAnalyzerTests tests;
    char* testArguments[] = {argv[0], nullptr};
    return QTest::qExec(&tests, 1, testArguments);
}
#include "database_batch_analyzer_tests.moc"
