#include "core/chess/position.h"
#include "core/notation/epd.h"
#include "core/notation/pgn.h"
#include "core/notation/uci.h"
#include "database/database.h"
#include "database/database_maintenance.h"
#include "database/position_search.h"
#include "services/report_engine.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>
#include <atomic>

class Phase28Tests final : public QObject {
    Q_OBJECT
private slots:
    // 2.8.0: Automated repair & reindex workflow with mandatory unmodified pre-repair backup
    void repairAndReindexRequiresBackupAndRepairsDatabase() {
        using namespace zelyrachess::database;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const auto dbPath = std::filesystem::path(dir.filePath(QStringLiteral("source.sqlite")).toStdString());
        const auto backupPath = std::filesystem::path(dir.filePath(QStringLiteral("source.pre-repair.sqlite")).toStdString());
        const auto pgnPath = std::filesystem::path(dir.filePath(QStringLiteral("seed.pgn")).toStdString());

        {
            QFile f(QString::fromStdString(pgnPath.string()));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(
                "[Event \"Repair Test\"]\n[Site \"Local\"]\n[Date \"2026.12.22\"]\n[Round \"1\"]\n"
                "[White \"Alice\"]\n[Black \"Bob\"]\n[Result \"1-0\"]\n\n"
                "1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 1-0\n");
        }

        Database db;
        QVERIFY(!db.open(dbPath).has_value());
        const auto imp = db.importPgnFile(pgnPath, {});
        QVERIFY(!imp.fatalError.has_value());
        QCOMPARE(imp.gamesImported, std::size_t(1));

        // Corrupt metadata: set stale ply_count=0 and clear move_hash=NULL
        QVERIFY(!db.executeSql("UPDATE games SET ply_count = 0, move_hash = NULL").has_value());

        // Repair with empty backup path MUST abort without modifying database!
        const auto aborted = repairAndReindexDatabase(db, {});
        QVERIFY(aborted.error.has_value());
        QVERIFY(!aborted.backupCreated);

        // Run full repair with mandatory backup
        const auto rep = repairAndReindexDatabase(db, backupPath);
        QVERIFY2(!rep.error.has_value(), rep.error ? rep.error->message.c_str() : "");
        QVERIFY(rep.backupCreated);
        QVERIFY(std::filesystem::exists(backupPath));
        QVERIFY(rep.preIntegrityOk);
        QVERIFY(rep.postIntegrityOk);
        QCOMPARE(rep.gamesScanned, std::size_t(1));
        QCOMPARE(rep.plyCountsRepaired, std::size_t(1));
        QCOMPARE(rep.hashesRepaired, std::size_t(1));
        QVERIFY(rep.positionsIndexed >= 1);
        QVERIFY(rep.malformedGameIds.empty());

        // Verify repaired ply_count == 6 in live DB, while pre-repair backup stays untouched (ply_count == 0)!
        std::int64_t repairedPlies = 0;
        QVERIFY(!db.scalarInt64("SELECT ply_count FROM games LIMIT 1", repairedPlies).has_value());
        QCOMPARE(repairedPlies, std::int64_t(6));

        Database backupDb;
        QVERIFY(!backupDb.openReadOnly(backupPath).has_value());
        std::int64_t backupPlies = -1;
        QVERIFY(!backupDb.scalarInt64("SELECT ply_count FROM games LIMIT 1", backupPlies).has_value());
        QCOMPARE(backupPlies, std::int64_t(0));
    }

    // 2.8.1: Similarity scoring, deterministic ranking, and tactical/strategic motif search
    void similarityScoringRankingAndMotifs() {
        using namespace zelyrachess::chess;
        using namespace zelyrachess::database;

        const auto posA = Position::fromValidatedFen("r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQ1RK1 b kq - 5 4", false);
        const auto posNear = Position::fromValidatedFen("r1bq1rk1/pppp1ppp/2n2n2/2b1p3/2B1P3/3P1N2/PPP2PPP/RNBQ1RK1 b - - 0 5", false);
        const auto posFar = Position::fromValidatedFen("8/5pk1/8/8/8/8/R4PK1/r7 w - - 0 40", false);
        QVERIFY(posA && posNear && posFar);

        const auto exactSim = computePositionSimilarity(*posA, *posA);
        const auto nearSim = computePositionSimilarity(*posA, *posNear);
        const auto farSim = computePositionSimilarity(*posA, *posFar);
        QCOMPARE(exactSim.total, 100);
        QVERIFY(nearSim.total > farSim.total);
        QVERIFY(nearSim.total >= 65);
        QVERIFY(farSim.total < 50);
        QVERIFY(nearSim.explanation.find("Heuristic") != std::string::npos);

        // Motif 1: Opposite-side castling
        const auto oppCastle = Position::fromValidatedFen("2kr3r/ppp2ppp/2n2n2/3pp3/4P3/2NP1N2/PPP2PPP/R2Q1RK1 w - - 0 10", false);
        QVERIFY(oppCastle && matchesPositionMotif(*oppCastle, std::nullopt, std::nullopt, MotifKind::OppositeSideCastling));
        QVERIFY(!matchesPositionMotif(*posNear, std::nullopt, std::nullopt, MotifKind::OppositeSideCastling));

        // Motif 2: Isolated Queen's Pawn (IQP)
        const auto iqpPos = Position::fromValidatedFen("r1bq1rk1/pp3ppp/2n2n2/3p4/3P4/2N2N2/PP3PPP/R1BQ1RK1 w - - 0 10", false);
        QVERIFY(iqpPos && matchesPositionMotif(*iqpPos, std::nullopt, std::nullopt, MotifKind::IsolatedQueenPawn));

        // Motif 3: Advanced passed pawn (e6 with no Black pawns on d/e/f files ahead)
        const auto passedPos = Position::fromValidatedFen("6k1/6pp/4P3/8/8/8/5PPP/6K1 w - - 0 30", false);
        QVERIFY(passedPos && matchesPositionMotif(*passedPos, std::nullopt, std::nullopt, MotifKind::AdvancedPassedPawn));

        // Motif 4: Double check (White rook on e1 + White bishop on b5 both check Black king on e8)
        const auto dblCheck = Position::fromValidatedFen("4k3/8/8/1B6/8/8/8/4R1K1 b - - 0 1", false);
        QVERIFY(dblCheck && matchesPositionMotif(*dblCheck, std::nullopt, std::nullopt, MotifKind::DoubleCheck));

        // Motif 5: Piece fork (White knight jumps to c7 forking Black king on e8 and rook on a8)
        const auto beforeFork = Position::fromValidatedFen("r3k3/8/8/1N6/8/8/8/4K3 w - - 0 1", false);
        QVERIFY(beforeFork.has_value());
        const auto forkMv = zelyrachess::notation::parseUci(*beforeFork, "b5c7");
        QVERIFY(forkMv.has_value());
        const auto afterFork = beforeFork->played(*forkMv);
        QVERIFY(afterFork.has_value());
        std::string forkReason;
        QVERIFY(matchesPositionMotif(*afterFork, beforeFork, forkMv, MotifKind::PieceFork, &forkReason));
        QVERIFY(forkReason.find("Fork") != std::string::npos);

        // Motif 6: Piece sacrifice (White bishop takes f7 pawn protected by Black king)
        const auto beforeSac = Position::fromValidatedFen("rnbqk2r/pppp1ppp/5n2/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4", false);
        QVERIFY(beforeSac.has_value());
        const auto sacMv = zelyrachess::notation::parseUci(*beforeSac, "c4f7");
        QVERIFY(sacMv.has_value());
        const auto afterSac = beforeSac->played(*sacMv);
        QVERIFY(afterSac.has_value());
        QVERIFY(matchesPositionMotif(*afterSac, beforeSac, sacMv, MotifKind::PieceSacrifice));

        // Database-level ranked similarity search
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Database db;
        QVERIFY(!db.open(std::filesystem::path(dir.filePath(QStringLiteral("sim.sqlite")).toStdString())).has_value());
        const auto pgnFile = std::filesystem::path(dir.filePath(QStringLiteral("sim.pgn")).toStdString());
        {
            QFile f(QString::fromStdString(pgnFile.string()));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(
                "[Event \"G1\"]\n[Site \"L\"]\n[Date \"2026.12.20\"]\n[Round \"1\"]\n[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
                "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. O-O Nf6 *\n\n"
                "[Event \"G2\"]\n[Site \"L\"]\n[Date \"2026.12.21\"]\n[Round \"2\"]\n[White \"C\"]\n[Black \"D\"]\n[Result \"*\"]\n\n"
                "1. d4 d5 2. c4 e6 3. Nc3 Nf6 *\n");
        }
        QVERIFY(!db.importPgnFile(pgnFile, {}).fatalError.has_value());
        std::atomic_bool stop{false};
        PgnPatternOptions simOpts;
        simOpts.kind = PgnPatternKind::SimilarPosition;
        simOpts.fen = posA->toFen();
        simOpts.minSimilarityScore = 70;
        const auto simRep = searchPgnPatterns(db, simOpts, stop);
        QVERIFY(!simRep.error.has_value());
        QVERIFY(simRep.totalMatches >= 1);
        QVERIFY(simRep.matches.front().isHeuristic);
        QCOMPARE(simRep.matches.front().similarityScore, 100);
        QCOMPARE(simRep.matches.front().white, std::string("A"));
    }

    // 2.8.2: Unified report engine for database summaries & justified learning analysis reports
    void unifiedReportEngineExportsHtmlJsonAndCsv() {
        using namespace zelyrachess::services;
        using namespace zelyrachess::database;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        DatabaseStatistics stats;
        stats.activeGames = 12;
        stats.whiteWins = 6;
        stats.blackWins = 4;
        stats.draws = 2;
        stats.pendingPositionIndexGames = 3;
        stats.averageElo = 1945.5;
        stats.earliestDate = "2026.01.01";
        stats.latestDate = "2026.12.22";

        const auto dbReport = ReportEngine::buildDatabaseSummaryReport(stats, QStringLiteral("/data/club, \"2026\".sqlite"));
        QCOMPARE(dbReport.provenance.sampleSize, std::size_t(12));
        QVERIFY(dbReport.provenance.uncertaintyNote.contains(QStringLiteral("Small sample")));
        QCOMPARE(dbReport.recommendations.size(), std::size_t(1)); // pending index recommendation

        LearningAnalysisInput lIn;
        lIn.learnerName = QStringLiteral("Max");
        lIn.sourceDescription = QStringLiteral("Own Games DB");
        lIn.analyzedGamesCount = 15;
        lIn.engineName = QStringLiteral("Stockfish");
        lIn.engineVersion = QStringLiteral("17");
        lIn.searchDepth = 18;
        lIn.openingAcpl = 22.0;
        lIn.middlegameAcpl = 41.0;
        lIn.endgameAcpl = 68.5;
        lIn.topics.push_back({QStringLiteral("Rook endgames"), 8, 5, 3, 52.0});

        const auto learnReport = ReportEngine::buildLearningAnalysisReport(lIn);
        QCOMPARE(learnReport.provenance.engineName, QStringLiteral("Stockfish"));
        QVERIFY(learnReport.provenance.uncertaintyNote.contains(QStringLiteral("engine-dependent")));
        QVERIFY(learnReport.recommendations.size() >= 2);
        for (const auto& rec : learnReport.recommendations) {
            QVERIFY(!rec.justification.trimmed().isEmpty());
        }

        const QString htmlPath = dir.filePath(QStringLiteral("report.html"));
        const QString jsonPath = dir.filePath(QStringLiteral("report.json"));
        const QString csvPath = dir.filePath(QStringLiteral("report.csv"));
        QVERIFY(ReportEngine::exportReportHtml(htmlPath, learnReport));
        QVERIFY(ReportEngine::exportReportJson(jsonPath, learnReport));
        QVERIFY(ReportEngine::exportReportCsv(csvPath, dbReport));

        QFile jf(jsonPath);
        QVERIFY(jf.open(QIODevice::ReadOnly));
        const auto doc = QJsonDocument::fromJson(jf.readAll());
        QVERIFY(doc.isObject());
        QCOMPARE(doc.object().value(QStringLiteral("schema")).toString(), QStringLiteral("zelyra-report/v1"));
        QCOMPARE(doc.object().value(QStringLiteral("provenance")).toObject().value(QStringLiteral("sampleSize")).toInt(), 15);

        QFile cf(csvPath);
        QVERIFY(cf.open(QIODevice::ReadOnly));
        const QString csvText = QString::fromUtf8(cf.readAll());
        QVERIFY(csvText.contains(QStringLiteral("Database Overview")));
        QVERIFY(csvText.contains(QStringLiteral("Recommendation")));
    }

    // 2.8.3: Interoperability roundtrip suite (Lichess/Scid/ChessBase PGN, Chess960, EPD, RFC-4180 CSV)
    void openFormatInteroperabilityRoundtripSuite() {
        using namespace zelyrachess::notation;
        // 1. Lichess + ChessBase/Scid PGN with [%eval], [%clk], [%cal], [%csl], NAGs & nested RAV
        const std::string interopPgn =
            "[Event \"Lichess & Scid Interop\"]\n"
            "[Site \"https://lichess.org/test1234\"]\n"
            "[Date \"2026.12.22\"]\n"
            "[Round \"1\"]\n"
            "[White \"Carlsen, Magnus\"]\n"
            "[Black \"Nakamura, Hikaru\"]\n"
            "[Result \"1/2-1/2\"]\n"
            "[ECO \"C65\"]\n\n"
            "1. e4 { [%eval 0.25] [%clk 0:05:00] [%cal Ge2e4] } e5 "
            "2. Nf3 Nc6 3. Bb5 $1 (3. Bc4 { [%csl Gf7] } Bc5 $2) 3... Nf6 1/2-1/2\n";
        const auto parsed = parsePgn(interopPgn);
        QVERIFY2(parsed.game.has_value(), parsed.error ? parsed.error->message.c_str() : "parse failed");
        const auto formatted = formatPgn(*parsed.game);
        QVERIFY(formatted.has_value());
        QVERIFY(formatted->find("[%eval 0.25]") != std::string::npos);
        QVERIFY(formatted->find("[%cal Ge2e4]") != std::string::npos);
        QVERIFY(formatted->find("$1") != std::string::npos);
        QVERIFY(formatted->find("Bc4") != std::string::npos);

        // Re-parse formatted output to guarantee semantic roundtrip stability
        const auto reparsed = parsePgn(*formatted);
        QVERIFY(reparsed.game.has_value());
        QCOMPARE(reparsed.game->mainline.plies.size(), parsed.game->mainline.plies.size());

        // 2. EPD multi-record roundtrip
        const std::string epdInput =
            "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - bm Bb5; id \"interop-1\";\n"
            "6k1/5ppp/8/8/8/8/5PPP/4R1K1 w - - bm Re8#; id \"interop-2\";\n";
        const auto epdParsed = parseEpd(epdInput);
        QVERIFY(epdParsed.has_value());
        QCOMPARE(epdParsed->size(), std::size_t(2));
        const auto epdFormatted = formatEpd(*epdParsed);
        QVERIFY(epdFormatted.has_value());
        const auto epdReparsed = parseEpd(*epdFormatted);
        QVERIFY(epdReparsed.has_value());
        QCOMPARE(epdReparsed->size(), std::size_t(2));

        // 3. RFC-4180 CSV field escaping
        QCOMPARE(zelyrachess::services::escapeCsvField(QStringLiteral("Carlsen, \"Magnus\"")),
                 QStringLiteral("\"Carlsen, \"\"Magnus\"\"\""));
    }
};

QTEST_MAIN(Phase28Tests)
#include "phase_2_8_tests.moc"
