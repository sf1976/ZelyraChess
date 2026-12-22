#include "database/database.h"
#include "database/database_maintenance.h"
#include "database/duplicate_detector.h"
#include "database/game_search.h"
#include "database/pgn_import.h"
#include "database/player_encyclopedia.h"
#include "database/position_search.h"
#include "database_migrations.h"
#include "hardware/electronic_board_adapter.h"
#include "services/report_engine.h"

#include <sqlite3.h>

#include <QFile>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <atomic>
#include <filesystem>

using namespace zelyrachess;

namespace {

bool createLegacySchemaDatabase(const std::filesystem::path& path, int targetVersion) {
    sqlite3* raw = nullptr;
    if (sqlite3_open(path.c_str(), &raw) != SQLITE_OK) return false;
    auto exec = [&](const char* sql) {
        return sqlite3_exec(raw, sql, nullptr, nullptr, nullptr) == SQLITE_OK;
    };
    bool ok = exec("PRAGMA foreign_keys=ON;");
    if (ok && targetVersion >= 1) ok = exec(database::migrations::kMigration0001) && exec("PRAGMA application_id=1514358854;");
    if (ok && targetVersion >= 2) ok = exec(database::migrations::kMigration0002);
    if (ok && targetVersion >= 3) ok = exec(database::migrations::kMigration0003);
    if (ok && targetVersion >= 4) ok = exec(database::migrations::kMigration0004);
    if (ok && targetVersion >= 5) ok = exec(database::migrations::kMigration0005);
    if (ok && targetVersion >= 6) ok = exec(database::migrations::kMigration0006);
    if (ok && targetVersion >= 7) ok = exec(database::migrations::kMigration0007);

    // Insert a real v1-compatible game record so we verify zero data loss across upgrades
    if (ok) {
        ok = exec("INSERT INTO players(id, name) VALUES (1, 'Lasker, Emanuel'), (2, 'Capablanca, Jose');") &&
             exec("INSERT INTO events(id, name, site) VALUES (1, 'World Championship', 'Havana');") &&
             exec("INSERT INTO games(id, event_id, white_player_id, black_player_id, played_on, round, result, eco, ply_count, pgn) "
                  "VALUES (1, 1, 1, 2, '1921-03-15', '1', '1/2-1/2', 'D63', 4, "
                  "'[Event \"World Championship\"]\n[White \"Lasker, Emanuel\"]\n[Black \"Capablanca, Jose\"]\n[Result \"1/2-1/2\"]\n\n1. d4 d5 2. c4 e6 1/2-1/2');");
    }
    if (ok) {
        const std::string verSql = "PRAGMA user_version=" + std::to_string(targetVersion) + ";";
        ok = exec(verSql.c_str());
    }
    sqlite3_close(raw);
    return ok;
}

} // namespace

class Phase30Tests final : public QObject {
    Q_OBJECT
private slots:
    void schemaUpgradesFromV1V4V7ToV8PreserveAllData() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        for (int startVer : {1, 4, 7}) {
            const auto dbPath = std::filesystem::path(
                dir.filePath(QStringLiteral("legacy_v%1.sqlite").arg(startVer)).toStdString());
            QVERIFY(createLegacySchemaDatabase(dbPath, startVer));

            database::Database db;
            const auto err = db.open(dbPath);
            QVERIFY2(!err.has_value(), err ? err->message.c_str() : "");
            QCOMPARE(db.schemaVersion(), database::Database::kSchemaVersion);
            QCOMPARE(db.schemaVersion(), 8);
            QVERIFY(!db.verifyIntegrity().has_value());

            database::GameSearchOptions q;
            q.playerName = "Lasker, Emanuel";
            const auto sr = db.searchGames(q);
            QVERIFY(!sr.error.has_value());
            QCOMPARE(sr.totalMatches, std::int64_t(1));
            QCOMPARE(sr.games.front().result, std::string("1/2-1/2"));

            // Verify schema v8 position indexing & repair work cleanly on migrated DB
            const auto idx = db.rebuildPositionIndex({});
            QVERIFY(!idx.error.has_value());
            QCOMPARE(idx.gamesIndexed, std::size_t(1));
        }
    }

    void scidParityTenCoreWorkflowsAudit() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const auto fixturePath = std::filesystem::path(ZELYRACHESS_SOURCE_DIR) /
                                 "tests/fixtures/workflow_audit_fixture.pgn";
        QVERIFY(std::filesystem::exists(fixturePath));

        const auto db1Path = std::filesystem::path(dir.filePath(QStringLiteral("audit_1.sqlite")).toStdString());
        const auto db2Path = std::filesystem::path(dir.filePath(QStringLiteral("audit_2.sqlite")).toStdString());
        database::Database db1, db2;
        QVERIFY(!db1.open(db1Path).has_value());
        QVERIFY(!db2.open(db2Path).has_value());

        const auto imp1 = db1.importPgnFile(fixturePath, {});
        QVERIFY(!imp1.fatalError.has_value());
        QCOMPARE(imp1.gamesImported, std::size_t(4));
        QVERIFY(!db1.rebuildPositionIndex({}).error.has_value());

        const auto imp2 = db2.importPgnFile(fixturePath, {});
        QVERIFY(!imp2.fatalError.has_value());
        QCOMPARE(imp2.gamesImported, std::size_t(4));

        // 1. Multi-database search
        {
            database::GameSearchOptions opt;
            opt.eco = "B90";
            std::atomic_bool stop{false};
            const auto multi = database::searchGameDatabases({db1Path, db2Path}, opt, stop);
            QVERIFY(!multi.error.has_value());
            QCOMPARE(multi.totalMatches, std::int64_t(2));
        }

        // 2. Combined AND / OR / AND-NOT rules
        {
            database::GameSearchOptions opt;
            opt.eco = "C65";
            opt.rules.push_back({database::GameSearchJoin::Or, database::GameSearchField::Eco, "D37"});
            opt.rules.push_back({database::GameSearchJoin::AndNot, database::GameSearchField::Result, "0-1"});
            const auto sr = db1.searchGames(opt);
            QVERIFY(!sr.error.has_value());
            QCOMPARE(sr.totalMatches, std::int64_t(2)); // two C65 1-0 games; D37 0-1 excluded
        }

        // 3. Exact position search (after 1. e4 c5 2. Nf3 d6 3. d4 cxd4 4. Nxd4)
        {
            database::PositionSearchOptions pop;
            pop.fen = "rnbqkbnr/pp2pppp/3p4/8/3NP3/8/PPP2PPP/RNBQKB1R b KQkq - 0 4";
            const auto pr = db1.searchPosition(pop);
            QVERIFY(!pr.error.has_value());
            QCOMPARE(pr.totalMatches, std::int64_t(1));
        }

        // 4. Material search (7 white pawns, 7 black pawns)
        {
            database::MaterialSearchOptions mop;
            mop.minimum[0] = 7; mop.maximum[0] = 7;
            mop.minimum[6] = 7; mop.maximum[6] = 7;
            const auto mr = db1.searchMaterial(mop);
            QVERIFY(!mr.error.has_value());
            QVERIFY(mr.totalMatches >= 1);
        }

        // 5. Move sequence search
        {
            database::PgnPatternOptions pat;
            pat.kind = database::PgnPatternKind::Moves;
            pat.moves = {"e2e4", "e7e5", "g1f3", "b8c6", "f1b5"};
            std::atomic_bool stop{false};
            const auto pr = database::searchPgnPatterns(db1, pat, stop);
            QVERIFY(!pr.error.has_value());
            QCOMPARE(pr.totalMatches, std::size_t(2));
        }

        // 6. Player encyclopedia & non-destructive alias merge ("Carlsen, M." -> "Carlsen, Magnus")
        {
            const auto profBefore = database::buildPlayerProfile(db1, "Carlsen, Magnus");
            QVERIFY(!profBefore.error.has_value() && profBefore.found);
            const auto beforeGames = profBefore.profile.totalGames;
            QVERIFY(!database::addPlayerAlias(db1, "Carlsen, M.", profBefore.profile.canonicalPlayerId).has_value());
            const auto profAfter = database::buildPlayerProfile(db1, "Carlsen, Magnus");
            QVERIFY(!profAfter.error.has_value() && profAfter.found);
            QCOMPARE(profAfter.profile.totalGames, beforeGames + 1);
        }

        // 7. Duplicate detection, merge & trash restore
        {
            const auto qual = database::scanDatabaseQuality(db1);
            QVERIFY(!qual.error.has_value());
            QCOMPARE(qual.duplicateMoveGroups.size(), std::size_t(1));
            const auto keepId = qual.duplicateMoveGroups[0].games[0].gameId;
            const auto dupId = qual.duplicateMoveGroups[0].games[1].gameId;
            QVERIFY(!database::mergeDuplicatePair(db1, keepId, dupId).has_value());
            const auto trash = database::listDeletedGames(db1);
            QCOMPARE(trash.totalMatches, std::int64_t(1));
            const std::vector<std::int64_t> restoreIds{dupId};
            QVERIFY(!database::restoreDeletedGames(db1, restoreIds).error.has_value());
            QCOMPARE(database::listDeletedGames(db1).totalMatches, std::int64_t(0));
        }

        // 8. Automated repair & reindex with mandatory backup
        {
            const auto backupPath = std::filesystem::path(dir.filePath(QStringLiteral("audit_backup.sqlite")).toStdString());
            const auto rep = database::repairAndReindexDatabase(db1, backupPath, {});
            QVERIFY2(!rep.error.has_value(), rep.error ? rep.error->message.c_str() : "");
            QVERIFY(rep.backupCreated);
            QVERIFY(std::filesystem::exists(rep.backupPath));
            QVERIFY(rep.postIntegrityOk);
        }

        // 9. Lossless PGN export/import roundtrip (comments, variations, NAGs preserved)
        {
            const auto outPgn = std::filesystem::path(dir.filePath(QStringLiteral("exported.pgn")).toStdString());
            database::GameSearchOptions all;
            const auto exp = db1.exportPgnFile(outPgn, all, {});
            QVERIFY(!exp.error.has_value());
            QCOMPARE(exp.gamesWritten, std::size_t(4));
            QFile f(QString::fromStdString(outPgn.string()));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QByteArray bytes = f.readAll();
            QVERIFY(bytes.contains("Berlin Defense"));
            QVERIFY(bytes.contains("(4..."));
            QVERIFY(bytes.contains("$1"));
        }

        // 10. Unified report engine export (zelyra-report/v1 JSON/HTML/CSV)
        {
            const auto statsRep = database::computeDatabaseStatistics(db1);
            QVERIFY(!statsRep.error.has_value());
            const auto rpt = services::ReportEngine::buildDatabaseSummaryReport(
                statsRep.stats, QStringLiteral("Audit DB"));
            const QString jsonPath = dir.filePath(QStringLiteral("audit_report.json"));
            const QString htmlPath = dir.filePath(QStringLiteral("audit_report.html"));
            const QString csvPath = dir.filePath(QStringLiteral("audit_report.csv"));
            QVERIFY(services::ReportEngine::exportReportJson(jsonPath, rpt));
            QVERIFY(services::ReportEngine::exportReportHtml(htmlPath, rpt));
            QVERIFY(services::ReportEngine::exportReportCsv(csvPath, rpt));
            QFile jf(jsonPath); QVERIFY(jf.open(QIODevice::ReadOnly));
            QVERIFY(jf.readAll().contains("zelyra-report/v1"));
            QFile hf(htmlPath); QVERIFY(hf.open(QIODevice::ReadOnly));
            QVERIFY(hf.readAll().contains("Audit DB"));
            QFile cf(csvPath); QVERIFY(cf.open(QIODevice::ReadOnly));
            QVERIFY(cf.readAll().contains("Section,Column1,Column2"));
        }
    }

    void publicInterfaceContractsAreStable() {
        QCOMPARE(database::Database::kSchemaVersion, 8);
        hardware::dgt::DgtSerialBoardAdapter dgt;
        QVERIFY(!dgt.descriptor().hardwareVerified);
    }
};

QTEST_MAIN(Phase30Tests)
#include "phase_3_0_tests.moc"
