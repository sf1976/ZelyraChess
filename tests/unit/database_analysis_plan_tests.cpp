#include "database/database.h"
#include "engine/uci/database_analysis_plan.h"

#include <QTemporaryDir>
#include <QtTest>

using zelyrachess::database::Database;
using zelyrachess::database::GameSearchOptions;
using zelyrachess::engine::DatabaseAnalysisPlanOptions;
using zelyrachess::engine::buildDatabaseAnalysisPlan;

class DatabaseAnalysisPlanTests final : public QObject {
    Q_OBJECT
private slots:
    void buildsBoundedMainlineJobsAndHonorsFilters() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Database database;
        QVERIFY2(!database.open(directory.filePath(QStringLiteral("games.sqlite")).toStdString()), "database open failed");
        QVERIFY2(!database.executeSql(R"SQL(
INSERT INTO players(id,name) VALUES (1,'Alice'),(2,'Bob'),(3,'Carol');
INSERT INTO games(id,white_player_id,black_player_id,played_on,result,pgn)
 VALUES (101,1,2,'2024-01-01','1-0','[White "Alice"]
[Black "Bob"]

1. e4 e5 2. Nf3 Nc6 1-0'),
        (102,3,2,'2024-01-02','0-1','[White "Carol"]
[Black "Bob"]

1. d4 d5 0-1'),
        (103,1,2,'2024-01-03','*','invalid PGN text');
)SQL"), "fixture insert failed");

        GameSearchOptions filter;
        filter.playerName = "Alice";
        filter.limit = 1; // The plan must stream the full filtered set, not apply UI pagination.
        const auto plan = buildDatabaseAnalysisPlan(directory.filePath(QStringLiteral("games.sqlite")).toStdString(), filter);
        QCOMPARE(plan.error, std::string{});
        QVERIFY(!plan.cancelled);
        QCOMPARE(plan.gamesVisited, std::size_t{2});
        QCOMPARE(plan.gamesRejected, std::size_t{1});
        QCOMPARE(plan.jobs.size(), std::size_t{5});
        QCOMPARE(plan.jobs.front().sourceGameId, std::int64_t{101});
        QCOMPARE(plan.jobs.front().ply, std::size_t{0});
        QCOMPARE(plan.jobs.front().moves.size(), 0);
        QCOMPARE(plan.jobs.at(1).ply, std::size_t{1});
        QCOMPARE(plan.jobs.at(1).moves, QStringList{QStringLiteral("e2e4")});
        QCOMPARE(plan.jobs.back().moves.size(), 4);
        QVERIFY(!plan.jobs.front().fen.isEmpty());
        QVERIFY(!plan.jobs.front().rootFen.isEmpty());
    }

    void cancellationAndLimitsNeverReturnPartialQueue() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Database database;
        QVERIFY(!database.open(directory.filePath(QStringLiteral("games.sqlite")).toStdString()));
        QVERIFY(!database.executeSql(R"SQL(
INSERT INTO games(id,result,pgn) VALUES
 (1,'1-0','[Event "Long"]

1. e4 e5 2. Nf3 Nc6 1-0');
)SQL"));
        const auto path = directory.filePath(QStringLiteral("games.sqlite")).toStdString();

        DatabaseAnalysisPlanOptions limited;
        limited.maximumPositions = 2;
        const auto overflow = buildDatabaseAnalysisPlan(path, {}, limited);
        QVERIFY(!overflow.error.empty());
        QVERIFY(overflow.jobs.empty());

        DatabaseAnalysisPlanOptions cancelled;
        cancelled.shouldCancel = [] { return true; };
        const auto interrupted = buildDatabaseAnalysisPlan(path, {}, cancelled);
        QVERIFY(interrupted.cancelled);
        QVERIFY(interrupted.jobs.empty());
        QVERIFY(interrupted.error.empty());
    }

    void positionLimitIncludesRootPositionsOfEveryGame() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Database database;
        QVERIFY(!database.open(directory.filePath(QStringLiteral("games.sqlite")).toStdString()));
        QVERIFY(!database.executeSql(R"SQL(
INSERT INTO games(id,result,pgn) VALUES
 (1,'*','[Event "One"]

*'),
 (2,'*','[Event "Two"]

*');
)SQL"));

        DatabaseAnalysisPlanOptions limited;
        limited.maximumPositions = 1;
        const auto plan = buildDatabaseAnalysisPlan(directory.filePath(QStringLiteral("games.sqlite")).toStdString(), {}, limited);
        QVERIFY(!plan.error.empty());
        QVERIFY(plan.jobs.empty());
    }
};

QTEST_APPLESS_MAIN(DatabaseAnalysisPlanTests)
#include "database_analysis_plan_tests.moc"
