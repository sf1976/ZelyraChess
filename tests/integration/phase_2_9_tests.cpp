#include "core/chess/position.h"
#include "core/notation/uci.h"
#include "database/legacy_format_probe.h"
#include "hardware/electronic_board_adapter.h"
#include "online/multi_board_broadcast.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest/QtTest>

using namespace zelyrachess;

class Phase29Tests final : public QObject {
    Q_OBJECT
private slots:
    void dgtSerialAdapterClockAndDiagnosticBytes() {
        hardware::dgt::DgtSerialBoardAdapter adapter;
        const auto desc = adapter.descriptor();
        QCOMPARE(desc.adapterId, QStringLiteral("dgt-serial"));
        // Hardware verification must stay false until verified on real physical hardware
        QVERIFY(!desc.hardwareVerified);
        QCOMPARE(adapter.state(), hardware::BoardConnectionState::Disconnected);

        std::string lastFen;
        hardware::dgt::DgtClockState lastClock;
        bool gotClock = false;
        adapter.onBoardPlacementChanged = [&](const std::string& fen) { lastFen = fen; };
        adapter.onClockUpdated = [&](const hardware::dgt::DgtClockState& clk) {
            lastClock = clk;
            gotClock = true;
        };

        hardware::dgt::DgtBoardState init;
        static constexpr std::string_view kInit =
            "rnbqkbnrpppppppp................................PPPPPPPPRNBQKBNR";
        for (std::size_t i = 0; i < 64; ++i) init.squares[i] = kInit[i];
        adapter.feedDiagnosticBytes(hardware::dgt::buildBoardDumpPacket(init));
        QCOMPARE(QString::fromStdString(lastFen),
                 QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"));

        // Feed field updates for e2->e4 (square 52 empty, square 36 white pawn)
        adapter.feedDiagnosticBytes(hardware::dgt::buildFieldUpdatePacket(52, '.'));
        adapter.feedDiagnosticBytes(hardware::dgt::buildFieldUpdatePacket(36, 'P'));
        const auto startPos = *chess::Position::fromFen(
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        const auto inferred = hardware::inferLegalMoveFromBoardPlacement(startPos, lastFen);
        QVERIFY(inferred.has_value());
        QCOMPARE(QString::fromStdString(*notation::formatUci(startPos, *inferred)),
                 QStringLiteral("e2e4"));

        // Feed DGT clock packet (left 0:04:32, right 0:05:00, running)
        hardware::dgt::DgtClockState clk;
        clk.leftHours = 0;
        clk.leftMinutes = 4;
        clk.leftSeconds = 32;
        clk.rightHours = 0;
        clk.rightMinutes = 5;
        clk.rightSeconds = 0;
        clk.clockRunning = true;
        adapter.feedDiagnosticBytes(hardware::dgt::buildClockPacket(clk));
        QVERIFY(gotClock);
        QCOMPARE(lastClock.leftMinutes, 4);
        QCOMPARE(lastClock.leftSeconds, 32);
        QCOMPARE(lastClock.rightMinutes, 5);
        QCOMPARE(lastClock.rightSeconds, 0);
        QVERIFY(lastClock.clockRunning);

        // Non-existent serial device fails cleanly without crashing
        QVERIFY(!adapter.connectDevice(QStringLiteral("/dev/zelyra_nonexistent_dgt_port")));
        QCOMPARE(adapter.state(), hardware::BoardConnectionState::Error);
    }

    void millenniumCertaboAndChessnutProtocolParsers() {
        const auto startPos = *chess::Position::fromFen(
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        static constexpr std::string_view kAfterE4 =
            "rnbqkbnr"
            "pppppppp"
            "........"
            "........"
            "....P..."
            "........"
            "PPPP.PPP"
            "RNBQKBNR";

        // 1. Millennium ChessLink (7-bit odd-parity ASCII status frame in standard h1..a8 order)
        QByteArray chessLinkAscii("s");
        for (int i = 63; i >= 0; --i) {
            chessLinkAscii.append(kAfterE4[static_cast<std::size_t>(i)]);
        }
        const QByteArray parityFrame = hardware::millennium::addOddParity(chessLinkAscii);
        const auto milFen = hardware::millennium::parseStatusFrameToFenPlacement(parityFrame, true);
        QVERIFY(milFen.has_value());
        const auto milMove = hardware::inferLegalMoveFromBoardPlacement(startPos, *milFen);
        QVERIFY(milMove.has_value());
        QCOMPARE(QString::fromStdString(*notation::formatUci(startPos, *milMove)), QStringLiteral("e2e4"));

        // 2. Certabo RFID calibration & decoding
        QStringList startTokens;
        for (int i = 0; i < 64; ++i) {
            if (i < 16 || i >= 48) {
                startTokens.push_back(QStringLiteral("10-20-30-40-%1").arg(i));
            } else {
                startTokens.push_back(QStringLiteral("0-0-0-0-0"));
            }
        }
        hardware::certabo::CertaboRfidDecoder certabo;
        QVERIFY(certabo.calibrateFromStartingPosition(startTokens.join(QLatin1Char(' '))));
        QVERIFY(certabo.isCalibrated());
        // Move e2 (index 52) chip to e4 (index 36)
        QStringList afterE4Tokens = startTokens;
        afterE4Tokens[36] = afterE4Tokens[52];
        afterE4Tokens[52] = QStringLiteral("0-0-0-0-0");
        const auto certFen = certabo.decodeLineToFenPlacement(afterE4Tokens.join(QLatin1Char(' ')));
        QVERIFY(certFen.has_value());
        const auto certMove = hardware::inferLegalMoveFromBoardPlacement(startPos, *certFen);
        QVERIFY(certMove.has_value());
        QCOMPARE(QString::fromStdString(*notation::formatUci(startPos, *certMove)), QStringLiteral("e2e4"));

        // 3. Chessnut 0x01 0x24 32-byte nibble packet
        std::array<char, 64> squares{};
        for (std::size_t i = 0; i < 64; ++i) squares[i] = kAfterE4[i];
        const QByteArray nutPkt = hardware::chessnut::buildBoardPacket(squares);
        QCOMPARE(nutPkt.size(), 34);
        const auto nutFen = hardware::chessnut::parseBoardPacketToFenPlacement(nutPkt);
        QVERIFY(nutFen.has_value());
        const auto nutMove = hardware::inferLegalMoveFromBoardPlacement(startPos, *nutFen);
        QVERIFY(nutMove.has_value());
        QCOMPARE(QString::fromStdString(*notation::formatUci(startPos, *nutMove)), QStringLiteral("e2e4"));
    }

    void multiBoardBroadcastFileDirectoryStandingsAndArchive() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QByteArray multiPgn =
            "[Event \"Club Championship\"]\n"
            "[Site \"Berlin\"]\n"
            "[Date \"2026.12.22\"]\n"
            "[Round \"1\"]\n"
            "[White \"Alice\"]\n"
            "[Black \"Bob\"]\n"
            "[Result \"1-0\"]\n\n"
            "1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7# 1-0\n\n"
            "[Event \"Club Championship\"]\n"
            "[Site \"Berlin\"]\n"
            "[Date \"2026.12.22\"]\n"
            "[Round \"1\"]\n"
            "[White \"Clara\"]\n"
            "[Black \"Dan\"]\n"
            "[Result \"1/2-1/2\"]\n\n"
            "1. d4 d5 2. c4 e6 1/2-1/2\n\n"
            "[Event \"Club Championship\"]\n"
            "[Site \"Berlin\"]\n"
            "[Date \"2026.12.22\"]\n"
            "[Round \"2\"]\n"
            "[White \"Alice\"]\n"
            "[Black \"Clara\"]\n"
            "[Result \"*\"]\n\n"
            "1. e4 c5 2. Nf3 *\n";

        const QString multiFile = dir.filePath(QStringLiteral("live-round.pgn"));
        {
            QFile f(multiFile);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(multiPgn);
        }

        const auto loadedFile = online::loadMultiBoardBroadcast(multiFile);
        QVERIFY(loadedFile.error.isEmpty());
        QCOMPARE(loadedFile.boards.size(), std::size_t(3));
        QCOMPARE(loadedFile.boards[0].white, QStringLiteral("Alice"));
        QCOMPARE(loadedFile.boards[0].lastMoveSan, QStringLiteral("Qxf7#"));
        QCOMPARE(loadedFile.boards[2].lastMoveSan, QStringLiteral("Nf3"));

        const auto standings = online::computeBroadcastStandings(loadedFile.boards);
        QCOMPARE(standings.size(), std::size_t(4));
        QCOMPARE(standings[0].player, QStringLiteral("Alice"));
        QCOMPARE(standings[0].points, 1.0);
        QCOMPARE(standings[0].wins, 1);

        // Directory watch mode
        QDir(dir.path()).mkdir(QStringLiteral("boards"));
        const QString b1 = dir.filePath(QStringLiteral("boards/board1.pgn"));
        const QString b2 = dir.filePath(QStringLiteral("boards/board2.pgn"));
        {
            QFile f1(b1); QVERIFY(f1.open(QIODevice::WriteOnly));
            f1.write("[Event \"Live\"]\n[White \"Eva\"]\n[Black \"Frank\"]\n[Result \"*\"]\n\n1. e4 e5 *\n");
            QFile f2(b2); QVERIFY(f2.open(QIODevice::WriteOnly));
            f2.write("[Event \"Live\"]\n[White \"Grace\"]\n[Black \"Hank\"]\n[Result \"0-1\"]\n\n1. f3 e5 2. g4 Qh4# 0-1\n");
        }
        const auto loadedDir = online::loadMultiBoardBroadcast(dir.filePath(QStringLiteral("boards")));
        QVERIFY(loadedDir.error.isEmpty());
        QCOMPARE(loadedDir.boards.size(), std::size_t(2));

        // Archive to SQLite database
        const QString dbPath = dir.filePath(QStringLiteral("broadcast-archive.sqlite"));
        const auto arch = online::archiveBroadcastToDatabase(dbPath, loadedFile.boards);
        QVERIFY(!arch.fatalError.has_value());
        QCOMPARE(arch.gamesImported, std::size_t(3));
    }

    void legacyFormatProbeIdentifiesOpenAndProprietaryFormats() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        auto writeSample = [&](const QString& name, const QByteArray& bytes) -> QString {
            const QString p = dir.filePath(name);
            QFile f(p);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(bytes);
            }
            return p;
        };

        const auto cbf = database::probeLegacyChessFormat(writeSample(QStringLiteral("old.cbf"), QByteArray("\x01\x02\x03\x04", 4)));
        QCOMPARE(cbf.format, database::LegacyChessFormat::ProprietaryCbf);
        QVERIFY(cbf.isProprietary);
        QVERIFY(!cbf.supportedDirectly);
        QVERIFY(cbf.recommendedMigration.contains(QStringLiteral("PGN")));

        const auto cbh = database::probeLegacyChessFormat(writeSample(QStringLiteral("mega.cbh"), QByteArray(16, '\0')));
        QCOMPARE(cbh.format, database::LegacyChessFormat::ProprietaryCbh);
        QVERIFY(cbh.isProprietary);
        QVERIFY(!cbh.supportedDirectly);

        const auto ctg = database::probeLegacyChessFormat(writeSample(QStringLiteral("book.ctg"), QByteArray(16, '\0')));
        QCOMPARE(ctg.format, database::LegacyChessFormat::ProprietaryCtg);
        QVERIFY(ctg.isProprietary);
        QVERIFY(!ctg.supportedDirectly);
        QVERIFY(ctg.recommendedMigration.contains(QStringLiteral("Polyglot")));

        const auto si4 = database::probeLegacyChessFormat(writeSample(QStringLiteral("club.si4"), QByteArray("Scid.si\x00", 8)));
        QCOMPARE(si4.format, database::LegacyChessFormat::ScidSi4);
        QVERIFY(!si4.isProprietary);
        QVERIFY(!si4.supportedDirectly);

        const auto sqlite = database::probeLegacyChessFormat(writeSample(QStringLiteral("games.db"), QByteArray("SQLite format 3\0", 16)));
        QCOMPARE(sqlite.format, database::LegacyChessFormat::OpenSqlite);
        QVERIFY(sqlite.supportedDirectly);

        const auto pgn = database::probeLegacyChessFormat(writeSample(QStringLiteral("sample.pgn"), "[Event \"Test\"]\n"));
        QCOMPARE(pgn.format, database::LegacyChessFormat::OpenPgn);
        QVERIFY(pgn.supportedDirectly);
    }
};

QTEST_MAIN(Phase29Tests)
#include "phase_2_9_tests.moc"
