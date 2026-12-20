#include "engine/uci/uci_process.h"
#include <QCoreApplication>
#include <QSignalSpy>
#include <QtTest>
#include <algorithm>

static QString fakePath;
class UciProcessTests final : public QObject {
    Q_OBJECT
private:
    QString fake() const { return fakePath; }
private slots:
    void handshakeAndSearch() {
        zelyrachess::engine::UciProcess engine;
        QSignalSpy best(&engine,&zelyrachess::engine::UciProcess::bestMoveReceived);
        QVERIFY(engine.start(fake(),{"normal"}));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Ready,3000);
        QCOMPARE(engine.options().size(),12);
        QCOMPARE(engine.options().value(QStringLiteral("UCI_Chess960")).type,
                 zelyrachess::engine::UciOption::Type::Check);
        QCOMPARE(engine.options().value(QStringLiteral("Threads")).defaultValue,QStringLiteral("1"));
        QCOMPARE(engine.options().value(QStringLiteral("Style")).choices,QStringList({"Normal","Aggressive","Very Aggressive"}));
        QVERIFY(!engine.setOption(QStringLiteral("Threads"),QStringLiteral("513")));
        QVERIFY(!engine.setOption(QStringLiteral("Ponder"),QStringLiteral("yes")));
        QVERIFY(!engine.setOption(QStringLiteral("Style"),QStringLiteral("Unknown")));
        QVERIFY(!engine.setOption(QStringLiteral("Missing"),QStringLiteral("x")));
        QVERIFY(!engine.setOption(QStringLiteral("Threads\nHash"),QStringLiteral("8")));
        QVERIFY(!engine.setOption(QStringLiteral("Book File"),QStringLiteral("bad\nvalue")));
        QVERIFY(!engine.setOption(QStringLiteral("Book File"),QString(17000,QLatin1Char('x'))));
        QSignalSpy info(&engine,&zelyrachess::engine::UciProcess::infoReceived);
        QVERIFY(engine.setOption(QStringLiteral("Threads"),QStringLiteral("8")));
        QVERIFY(engine.setOption(QStringLiteral("Style"),QStringLiteral("Very Aggressive")));
        QVERIFY(engine.setOption(QStringLiteral("Ponder"),QStringLiteral("true")));
        QVERIFY(engine.setOption(QStringLiteral("Clear Hash"),QString()));
        QVERIFY(engine.setOption(QStringLiteral("Book File"),QStringLiteral("/tmp/my opening book.bin")));
        QVERIFY(engine.isReady());
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Ready,3000);
        QTRY_COMPARE_WITH_TIMEOUT(info.size(),5,3000);
        QVERIFY(engine.sendPosition(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),{"e2e4"}));
        QVERIFY(!engine.sendPosition(QStringLiteral("8/8/8/8/8/8/8/8 w - - 0 1\ngo infinite")));
        QVERIFY(!engine.sendPosition(QStringLiteral("not a fen")));
        QVERIFY(!engine.sendPosition(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),{"e2e9"}));
        QVERIFY(engine.goDepth(4));
        QTRY_COMPARE_WITH_TIMEOUT(best.size(),1,3000);
        QCOMPARE(best[0][0].toString(),QString("e2e4"));
        QCOMPARE(best[0][1].toString(),QString("e7e5"));
        QVERIFY(!engine.goDepth(0));
        QVERIFY(!engine.goClock(-1,1000));
        QVERIFY(!engine.goClock(1000,1000,0,-1));
        QVERIFY(!engine.goClock(7*24*60*60*1000+1,1000));
        QVERIFY(!engine.goClock(1000,1000,0,0,10001));
        QVERIFY(!engine.goClock(1000,1000,0,0,0,257));
        QVERIFY(engine.goClock(300000,240000,2000,0));
        QTRY_COMPARE_WITH_TIMEOUT(best.size(),2,3000);
        engine.shutdown();
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Stopped,3000);
    }
    void clockCommandIncludesMovesToGo() {
        zelyrachess::engine::UciProcess engine;
        QSignalSpy info(&engine,&zelyrachess::engine::UciProcess::infoReceived);
        QVERIFY(engine.start(fake(),{"report-clock"}));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Ready,3000);
        QVERIFY(engine.goClock(90000,120000,1000,2000,40,12));
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(info.cbegin(),info.cend(),[](const auto& event) {
            return event[0].toString().contains(QStringLiteral("go wtime 90000 btime 120000 winc 1000 binc 2000 movestogo 40 depth 12"));
        }),3000);
        engine.shutdown();
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Stopped,3000);
    }
    void ponderingCanBeHitOrStopped() {
        zelyrachess::engine::UciProcess engine;
        QSignalSpy info(&engine,&zelyrachess::engine::UciProcess::infoReceived);
        QSignalSpy finished(&engine,&zelyrachess::engine::UciProcess::searchFinished);
        QVERIFY(engine.start(fake(),{"ponder"}));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Ready,3000);
        QVERIFY(engine.sendPosition(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")));
        QVERIFY(engine.goPonderDepth(12));
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(info.cbegin(),info.cend(),[](const auto& event) { return event[0].toString().contains("go ponder depth 12"); }),3000);
        QVERIFY(engine.isPondering()); QVERIFY(engine.ponderHit()); QVERIFY(!engine.isPondering());
        QTRY_COMPARE_WITH_TIMEOUT(finished.size(),1,3000);
        QVERIFY(!engine.ponderHit());
        QVERIFY(engine.goPonderClock(60000,60000,1000,1000));
        QVERIFY(engine.isPondering());
        QVERIFY(engine.stopSearch());
        QTRY_COMPARE_WITH_TIMEOUT(finished.size(),2,3000);
        engine.shutdown(); QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Stopped,3000);
    }
    void handshakeTimeout() {
        zelyrachess::engine::UciProcess engine;
        QSignalSpy errors(&engine,&zelyrachess::engine::UciProcess::protocolError);
        QVERIFY(engine.start(fake(),{"timeout"},100));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Failed,3000);
        QCOMPARE(errors.size(),1);
    }
    void malformedBestMoveRejected() {
        zelyrachess::engine::UciProcess engine;
        QSignalSpy errors(&engine,&zelyrachess::engine::UciProcess::protocolError);
        QVERIFY(engine.start(fake(),{"malformed-bestmove"}));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Ready,3000);
        QVERIFY(engine.goDepth(4));
        QTRY_VERIFY_WITH_TIMEOUT(!errors.isEmpty(),3000);
        QVERIFY(engine.state()==zelyrachess::engine::UciProcess::State::Ready);
        engine.shutdown();
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Stopped,3000);
    }
    void readinessTimeout() {
        zelyrachess::engine::UciProcess engine;
        QVERIFY(engine.start(fake(),{"timeout-ready"},100));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Ready,3000);
        QVERIFY(engine.isReady(100));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Failed,3000);
    }
    void unexpectedExit() {
        zelyrachess::engine::UciProcess engine;
        QVERIFY(engine.start(fake(),{"exit"}));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Failed,3000);
    }
    void oversizedProtocolLine() {
        zelyrachess::engine::UciProcess engine;
        QVERIFY(engine.start(fake(),{"huge-output"}));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Failed,3000);
        QVERIFY(engine.errorString().contains(QStringLiteral("limit")));
    }
    void shutdownEscalates() {
        zelyrachess::engine::UciProcess engine;
        QVERIFY(engine.start(fake(),{"ignore-quit"}));
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Ready,3000);
        engine.shutdown(50);
        QTRY_COMPARE_WITH_TIMEOUT(engine.state(),zelyrachess::engine::UciProcess::State::Stopped,3000);
    }
};
int main(int argc,char** argv) {
    if(argc<2) return 2;
    fakePath=QString::fromLocal8Bit(argv[1]);
    QCoreApplication application(argc,argv);
    UciProcessTests tests;
    char* testArguments[]={argv[0],nullptr};
    return QTest::qExec(&tests,1,testArguments);
}
#include "uci_process_tests.moc"
