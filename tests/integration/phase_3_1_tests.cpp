#include "learning/academy_store.h"
#include "ui/learning/academy_dialog.h"

#include <QDate>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest/QtTest>

using namespace zelyrachess;

class Phase31Tests final : public QObject {
    Q_OBJECT
private slots:
    void coachPinGroupsStudentsAndLearningPlansPersist() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("academy_v1.json"));

        learning::AcademyStore store(path);
        QVERIFY(store.load());
        store.state().setCoachPin(QStringLiteral("2468"));
        QVERIFY(store.state().hasCoachPin());
        QVERIFY(store.state().verifyCoachPin(QStringLiteral("2468")));
        QVERIFY(!store.state().verifyCoachPin(QStringLiteral("0000")));

        const QString grpId = store.createGroup(QStringLiteral("Schul-AG Anfänger"), QStringLiteral("Herr Weber"), QStringLiteral("Mittwochs 15 Uhr"));
        const QString stuId = store.addStudent(QStringLiteral("Lukas M."), grpId, 950, QStringLiteral("Sehr motiviert"));
        QVERIFY(store.addLearningPlanItem(stuId, QStringLiteral("Grundreihenmatt"), QStringLiteral("10 Aufgaben pro Woche lösen"), 10));

        // Reload in fresh instance and verify full persistence
        learning::AcademyStore reloaded(path);
        QVERIFY(reloaded.load());
        QVERIFY(reloaded.state().verifyCoachPin(QStringLiteral("2468")));
        QCOMPARE(reloaded.state().groups.size(), std::size_t(1));
        QCOMPARE(reloaded.state().students.size(), std::size_t(1));
        QCOMPARE(reloaded.state().students[0].learningPlan.size(), std::size_t(1));
        QCOMPARE(reloaded.state().students[0].learningPlan[0].topic, QStringLiteral("Grundreihenmatt"));
    }

    void homeworkDeadlinesWorksheetsHtmlAndPdfExport() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("hw.json"));
        learning::AcademyStore store(path);
        const QString grpId = store.createGroup(QStringLiteral("Jugend U14"), QStringLiteral("Coach Anna"), {});
        const QString stuId = store.addStudent(QStringLiteral("Mia K."), grpId, 1250);

        learning::HomeworkAssignment hw;
        hw.title = QStringLiteral("Woche 1 – Matt in 1");
        hw.groupId = grpId;
        hw.topic = QStringLiteral("Taktik");
        hw.dueDateIso = QDate::currentDate().addDays(-1).toString(Qt::ISODate); // yesterday -> overdue
        hw.instructions = QStringLiteral("Finde den sofortigen Mattzug für Weiß.");
        hw.exercises.push_back({
            QStringLiteral("Grundreihenmatt"),
            QStringLiteral("6k1/5ppp/8/8/8/8/5PPP/4R1K1 w - - 0 1"),
            QStringLiteral("Weiß am Zug setzt in einem Zug matt."),
            QStringLiteral("Re8#"),
            QStringLiteral("Achte auf die schwache 8. Reihe.")
        });
        const QString hwId = store.createAssignment(hw);
        QVERIFY(store.state().assignments.front().isOverdue());

        learning::HomeworkSubmission sub;
        sub.studentId = stuId;
        sub.status = learning::HomeworkStatus::Completed;
        sub.studentAnswer = QStringLiteral("Re8#");
        sub.scorePercent = 100;
        sub.coachFeedback = QStringLiteral("Perfekt erkannt!");
        QVERIFY(store.recordSubmission(hwId, sub));

        // HTML worksheet: student version hides solution; coach key includes solution & SVG board
        const QString studentHtml = learning::AcademyStore::renderWorksheetHtml(
            store.state().assignments.front(), QStringLiteral("Jugend U14"), false);
        const QString coachHtml = learning::AcademyStore::renderWorksheetHtml(
            store.state().assignments.front(), QStringLiteral("Jugend U14"), true);
        QVERIFY(studentHtml.contains(QStringLiteral("<svg")));
        QVERIFY(!studentHtml.contains(QStringLiteral("Re8#")));
        QVERIFY(coachHtml.contains(QStringLiteral("Re8#")));

        // Real PDF worksheet export via QPdfWriter
        const QString pdfPath = dir.filePath(QStringLiteral("worksheet.pdf"));
        QVERIFY(ui::AcademyDialog::exportWorksheetPdf(
            pdfPath, store.state().assignments.front(), QStringLiteral("Jugend U14"), false));
        QFile pdfFile(pdfPath);
        QVERIFY(pdfFile.open(QIODevice::ReadOnly));
        QVERIFY(pdfFile.read(5) == "%PDF-");
    }

    void fullBackupRestoreAndGdprSingleStudentErasure() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("academy.json"));
        const QString backupPath = dir.filePath(QStringLiteral("academy_backup.json"));

        learning::AcademyStore store(path);
        const QString grpId = store.createGroup(QStringLiteral("Verein"), QStringLiteral("Trainer"), {});
        const QString stuKeep = store.addStudent(QStringLiteral("Clara Bleibt"), grpId, 1400);
        const QString stuErase = store.addStudent(QStringLiteral("Paul Geloescht"), grpId, 1100, QStringLiteral("Private Notiz XYZ"));
        QVERIFY(store.addLearningPlanItem(stuErase, QStringLiteral("Endspiele"), QStringLiteral("Bauernendspiele"), 5));

        learning::HomeworkAssignment groupHw;
        groupHw.title = QStringLiteral("Gruppenaufgabe");
        groupHw.groupId = grpId;
        groupHw.dueDateIso = QStringLiteral("2027-01-15");
        const QString groupHwId = store.createAssignment(groupHw);
        QVERIFY(store.recordSubmission(groupHwId, {stuKeep, learning::HomeworkStatus::Completed, 100, QStringLiteral("Nf3"), {}, {}}));
        QVERIFY(store.recordSubmission(groupHwId, {stuErase, learning::HomeworkStatus::Completed, 80, QStringLiteral("e4"), QStringLiteral("Gut"), {}}));

        learning::HomeworkAssignment personalHw;
        personalHw.title = QStringLiteral("Einzelaufgabe Paul");
        personalHw.studentId = stuErase;
        personalHw.dueDateIso = QStringLiteral("2027-01-20");
        (void)store.createAssignment(personalHw);

        // 1. Export full SHA-256 verified backup
        QVERIFY(store.exportFullBackup(backupPath));

        // 2. GDPR single-student erasure: Paul's ID, name, notes, plan, personal HW & submission must be 100% gone on disk
        QVERIFY(store.eraseStudentCompletely(stuErase));
        QCOMPARE(store.state().students.size(), std::size_t(1));
        QCOMPARE(store.state().students[0].id, stuKeep);
        QCOMPARE(store.state().assignments.size(), std::size_t(1)); // personalHw deleted
        QCOMPARE(store.state().assignments[0].submissions.size(), std::size_t(1));

        QFile diskFile(path);
        QVERIFY(diskFile.open(QIODevice::ReadOnly));
        const QByteArray diskBytes = diskFile.readAll();
        QVERIFY(!diskBytes.contains(stuErase.toUtf8()));
        QVERIFY(!diskBytes.contains("Paul Geloescht"));
        QVERIFY(!diskBytes.contains("Private Notiz XYZ"));
        QVERIFY(diskBytes.contains("Clara Bleibt"));

        // 3. Tampered backup must fail SHA-256 check
        const QString tamperedPath = dir.filePath(QStringLiteral("tampered.json"));
        {
            QFile src(backupPath); QVERIFY(src.open(QIODevice::ReadOnly));
            QByteArray raw = src.readAll();
            raw.replace("Clara Bleibt", "Clara Hacked");
            QFile dst(tamperedPath); QVERIFY(dst.open(QIODevice::WriteOnly));
            dst.write(raw);
        }
        QString err;
        QVERIFY(!store.importFullBackup(tamperedPath, &err));
        QVERIFY(err.contains(QStringLiteral("SHA-256")));

        // 4. Valid backup restores cleanly
        QVERIFY(store.importFullBackup(backupPath, &err));
        QCOMPARE(store.state().students.size(), std::size_t(2));
        QCOMPARE(store.state().assignments.size(), std::size_t(2));
    }
};

QTEST_MAIN(Phase31Tests)
#include "phase_3_1_tests.moc"
