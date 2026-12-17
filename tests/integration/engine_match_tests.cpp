#include "engine/uci/engine_match.h"
#include "core/notation/uci.h"
#include <QCoreApplication>
#include <QSignalSpy>
#include <QTest>

using zelyrachess::chess::Position;
using zelyrachess::engine::EngineMatch;
static QString fakePath;

class EngineMatchTests final : public QObject {
    Q_OBJECT
private slots:
    void alternatesLegalMovesBetweenTwoProcesses() {
        EngineMatch match;
        QSignalSpy moves(&match, &EngineMatch::moveReady);
        QSignalSpy failures(&match, &EngineMatch::failed);
        QVERIFY(match.start(fakePath, {"match"}, fakePath, {"match"}));
        QTRY_VERIFY_WITH_TIMEOUT(match.ready(), 5000);

        auto position = *Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        EngineMatch::SearchLimits limits;
        limits.depth = 4;
        QVERIFY(match.search('w', position, {}, limits));
        QTRY_COMPARE_WITH_TIMEOUT(moves.size(), 1, 3000);
        QCOMPARE(moves[0][0].toChar(), 'w');
        QCOMPARE(moves[0][1].toString(), QStringLiteral("e2e4"));
        auto whiteMove = zelyrachess::notation::parseUci(position, "e2e4");
        QVERIFY(whiteMove);
        position = *position.played(*whiteMove);

        QVERIFY(match.search('b', position, {QStringLiteral("e2e4")}, limits));
        QTRY_COMPARE_WITH_TIMEOUT(moves.size(), 2, 3000);
        QCOMPARE(moves[1][0].toChar(), 'b');
        QCOMPARE(moves[1][1].toString(), QStringLiteral("e7e5"));
        QVERIFY(failures.isEmpty());
        match.shutdown();
        QTRY_VERIFY_WITH_TIMEOUT(match.whiteState() == zelyrachess::engine::UciProcess::State::Stopped &&
                                 match.blackState() == zelyrachess::engine::UciProcess::State::Stopped, 3000);
    }

    void rejectsIllegalEngineMove() {
        EngineMatch match;
        QSignalSpy moves(&match, &EngineMatch::moveReady);
        QSignalSpy failures(&match, &EngineMatch::failed);
        QVERIFY(match.start(fakePath, {"illegal-bestmove"}, fakePath, {"normal"}));
        QTRY_VERIFY_WITH_TIMEOUT(match.ready(), 5000);
        const auto initial = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        QVERIFY(initial);
        QVERIFY(match.search('w', *initial, {}, {}));
        QTRY_COMPARE_WITH_TIMEOUT(failures.size(), 1, 3000);
        QVERIFY(moves.isEmpty());
        QVERIFY(failures[0][0].toString().contains("illegal move"));
        match.shutdown();
        QTRY_VERIFY_WITH_TIMEOUT(match.whiteState() == zelyrachess::engine::UciProcess::State::Stopped &&
                                 match.blackState() == zelyrachess::engine::UciProcess::State::Stopped, 3000);
    }

    void stopDiscardsLateEngineResponse() {
        EngineMatch match;
        QSignalSpy moves(&match, &EngineMatch::moveReady);
        QVERIFY(match.start(fakePath, {"delay-clock"}, fakePath, {"delay-clock"}));
        QTRY_VERIFY_WITH_TIMEOUT(match.ready(), 5000);
        auto position = Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        QVERIFY(position);
        EngineMatch::SearchLimits limits;
        limits.useClock = true;
        limits.whiteTimeMs = 10000;
        limits.blackTimeMs = 10000;
        QVERIFY(match.search('w', *position, {}, limits));
        match.stop();
        QTest::qWait(600);
        QVERIFY(moves.isEmpty());
        match.shutdown();
        QTRY_VERIFY_WITH_TIMEOUT(match.whiteState() == zelyrachess::engine::UciProcess::State::Stopped &&
                                 match.blackState() == zelyrachess::engine::UciProcess::State::Stopped, 3000);
    }

    void clockLimitsReachWhiteAndBlackEngines() {
        EngineMatch match;
        QSignalSpy moves(&match, &EngineMatch::moveReady);
        QSignalSpy output(&match, &EngineMatch::output);
        QVERIFY(match.start(fakePath, {"match-clock"}, fakePath, {"match-clock"}));
        QTRY_VERIFY_WITH_TIMEOUT(match.ready(), 5000);
        EngineMatch::SearchLimits limits;
        limits.useClock = true;
        limits.whiteTimeMs = 11111;
        limits.blackTimeMs = 22222;
        limits.whiteIncrementMs = 333;
        limits.blackIncrementMs = 444;
        limits.movesToGo = 17;
        auto position = *Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        QVERIFY(match.search('w', position, {}, limits));
        QTRY_COMPARE_WITH_TIMEOUT(moves.size(), 1, 3000);
        auto whiteMove = zelyrachess::notation::parseUci(position, "e2e4"); QVERIFY(whiteMove);
        position = *position.played(*whiteMove);
        QVERIFY(match.search('b', position, {QStringLiteral("e2e4")}, limits));
        QTRY_COMPARE_WITH_TIMEOUT(moves.size(), 2, 3000);
        const auto outputCount = [&output](const QString& text) {
            int count = 0;
            for (const auto& row : output)
                if (row.size() > 0 && row[0].toString().contains(text)) ++count;
            return count;
        };
        QTRY_VERIFY_WITH_TIMEOUT(outputCount("wtime 11111 btime 22222 winc 333 binc 444 movestogo 17") >= 2, 3000);
        match.shutdown();
        QTRY_VERIFY_WITH_TIMEOUT(match.whiteState() == zelyrachess::engine::UciProcess::State::Stopped &&
                                 match.blackState() == zelyrachess::engine::UciProcess::State::Stopped, 3000);
    }

    void chess960OptionIsRequiredAndEnabledDynamically() {
        const auto position = Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w HAha - 0 1");
        QVERIFY(position && position->isChess960());
        {
            EngineMatch match;
            QSignalSpy output(&match, &EngineMatch::output);
            QVERIFY(match.start(fakePath, {"normal"}, fakePath, {"normal"}));
            QTRY_VERIFY_WITH_TIMEOUT(match.ready(), 5000);
            QVERIFY(match.search('w', *position, {}, {}));
            QTRY_VERIFY_WITH_TIMEOUT(!match.active(), 3000);
            bool enabled = false;
            for (const auto& row : output)
                if (row[0].toString().contains("setoption name UCI_Chess960 value true")) enabled = true;
            QVERIFY(enabled);
            match.shutdown();
            QTRY_VERIFY_WITH_TIMEOUT(match.whiteState() == zelyrachess::engine::UciProcess::State::Stopped &&
                                     match.blackState() == zelyrachess::engine::UciProcess::State::Stopped, 3000);
        }
        {
            EngineMatch match;
            QVERIFY(match.start(fakePath, {"no-chess960"}, fakePath, {"no-chess960"}));
            QTRY_VERIFY_WITH_TIMEOUT(match.ready(), 5000);
            QVERIFY(!match.search('w', *position, {}, {}));
            match.shutdown();
            QTRY_VERIFY_WITH_TIMEOUT(match.whiteState() == zelyrachess::engine::UciProcess::State::Stopped &&
                                     match.blackState() == zelyrachess::engine::UciProcess::State::Stopped, 3000);
        }
    }
};

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    fakePath = QString::fromLocal8Bit(argv[1]);
    QCoreApplication application(argc, argv);
    EngineMatchTests tests;
    char* testArguments[] = {argv[0], nullptr};
    return QTest::qExec(&tests, 1, testArguments);
}
#include "engine_match_tests.moc"
