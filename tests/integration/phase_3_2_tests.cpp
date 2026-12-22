#include "learning/exam_editor_store.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest/QtTest>

using namespace zelyrachess;

class Phase32Tests final : public QObject {
    Q_OBJECT
private slots:
    void weightedPoolsDeterministicDrawAndFrozenRevisions() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        learning::ExamEditorStore store(dir.filePath(QStringLiteral("exams.json")));
        QVERIFY(store.load());
        QVERIFY(!store.blueprints().empty());

        auto& bp = store.blueprints().front();
        // Add a 2nd question to rules pool so selection order depends on seed & revision
        learning::ExamQuestion q2;
        q2.id = QStringLiteral("q_rule_castling");
        q2.type = learning::QuestionType::Rule;
        q2.prompt = QStringLiteral("Darf man durch ein bedrohtes Feld rochieren?");
        q2.acceptedTextAnswers = {QStringLiteral("Nein"), QStringLiteral("No")};
        q2.weight = 1.0;
        QString err;
        QVERIFY(q2.validateAgainstCore(&err));
        bp.pools[0].questions.push_back(q2);

        const auto drawA = learning::ExamEditorStore::drawDeterministicPaper(bp, 123456ULL);
        const auto drawB = learning::ExamEditorStore::drawDeterministicPaper(bp, 123456ULL);
        QCOMPARE(drawA.size(), std::size_t(2));
        QCOMPARE(drawA.size(), drawB.size());
        for (std::size_t i = 0; i < drawA.size(); ++i) {
            QCOMPARE(drawA[i].question.id, drawB[i].question.id);
            QCOMPARE(drawA[i].effectiveMaxPoints, drawB[i].effectiveMaxPoints);
        }
        // Weighted pool verification: pool[1] has weight 2.0 * question weight 1.0 = 2.0
        QCOMPARE(drawA[1].effectiveMaxPoints, 2.0);

        const QString hashV1 = bp.computeRevisionHash();
        bp.freezeNewRevision();
        QCOMPARE(bp.revision, 2);
        QVERIFY(bp.revisionHash != hashV1);
    }

    void autoGradingManualRegradeAndAuditLogPersistence() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("grading.json"));
        learning::ExamEditorStore store(path);
        QVERIFY(store.load());

        // Add a MoveSequence question with partial credit
        learning::ExamQuestion seqQ;
        seqQ.id = QStringLiteral("q_seq_1");
        seqQ.type = learning::QuestionType::MoveSequence;
        seqQ.prompt = QStringLiteral("Spiele 1. e4 e5");
        seqQ.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        seqQ.expectedMoveSequenceUci = {QStringLiteral("e2e4"), QStringLiteral("e7e5")};
        seqQ.weight = 2.0;
        seqQ.allowPartialCredit = true;
        QString err;
        QVERIFY(seqQ.validateAgainstCore(&err));

        learning::DrawnExamQuestion drawnSeq{QStringLiteral("p"), QStringLiteral("Seq"), 2.0, seqQ};
        QCOMPARE(learning::ExamEditorStore::evaluateAutoAnswer(drawnSeq, QStringLiteral("e4 e5")), 2.0);
        QCOMPARE(learning::ExamEditorStore::evaluateAutoAnswer(drawnSeq, QStringLiteral("e4 c5")), 1.0); // 50% partial credit

        const auto& bp = store.blueprints().front();
        const auto drawn = learning::ExamEditorStore::drawDeterministicPaper(bp, 42ULL);
        // Rule question answered slightly differently ("unentschieden") -> 0 auto pts; SingleMove Re8# -> 2.0 pts
        learning::ExamAttemptRecord att;
        att.attemptId = QStringLiteral("att_test_1");
        att.blueprintId = bp.id;
        att.blueprintTitle = bp.title;
        att.blueprintRevision = bp.revision;
        att.seed = 42ULL;
        att.candidateName = QStringLiteral("Jonas S.");
        att.passThresholdPercent = 75.0;
        att.offlineBoundaryNotice = QString::fromLatin1(learning::ExamEditorStore::kOfflineBoundaryNotice);
        att.answers.push_back({
            drawn[0].question.id, drawn[0].question.prompt, QStringLiteral("unentschieden"),
            learning::ExamEditorStore::evaluateAutoAnswer(drawn[0], QStringLiteral("unentschieden")),
            drawn[0].effectiveMaxPoints, std::nullopt, {}
        });
        att.answers.push_back({
            drawn[1].question.id, drawn[1].question.prompt, QStringLiteral("Re8#"),
            learning::ExamEditorStore::evaluateAutoAnswer(drawn[1], QStringLiteral("Re8#")),
            drawn[1].effectiveMaxPoints, std::nullopt, {}
        });
        att.recomputeTotals();
        QCOMPARE(att.earnedPoints, 2.0);
        QCOMPARE(att.maxPoints, 3.0);
        QVERIFY(!att.passed); // 66.7% < 75%

        store.attempts().push_back(att);
        QVERIFY(store.save());

        // Coach manually awards 1.0 pt for "unentschieden" -> 3.0 / 3.0 = 100% PASSED
        QVERIFY(store.applyManualGradeOverride(att.attemptId, drawn[0].question.id, 1.0, QStringLiteral("Sinngemäß richtig")));

        learning::ExamEditorStore reloaded(path);
        QVERIFY(reloaded.load());
        QCOMPARE(reloaded.attempts().size(), std::size_t(1));
        QCOMPARE(reloaded.attempts()[0].earnedPoints, 3.0);
        QVERIFY(reloaded.attempts()[0].passed);
        QVERIFY(!reloaded.attempts()[0].auditLog.empty());
        QCOMPARE(reloaded.attempts()[0].auditLog.back().eventKind, QStringLiteral("ManualRegrade"));
    }

    void printableExamPaperHtmlAndPdfExport() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        learning::ExamEditorStore store(dir.filePath(QStringLiteral("print.json")));
        QVERIFY(store.load());
        const auto& bp = store.blueprints().front();
        const auto drawn = learning::ExamEditorStore::drawDeterministicPaper(bp, 777ULL);

        const QString studentHtml = learning::ExamEditorStore::renderExamPaperHtml(bp, drawn, 777ULL, false);
        const QString keyHtml = learning::ExamEditorStore::renderExamPaperHtml(bp, drawn, 777ULL, true);
        QVERIFY(studentHtml.contains(QStringLiteral("<svg")));
        QVERIFY(studentHtml.contains(QStringLiteral("Seed: 777")));
        QVERIFY(!studentHtml.contains(QStringLiteral("e1e8")));
        QVERIFY(keyHtml.contains(QStringLiteral("e1e8")));

        const QString pdfPath = dir.filePath(QStringLiteral("exam_paper.pdf"));
        QVERIFY(learning::ExamEditorStore::exportExamPaperPdf(pdfPath, bp, drawn, 777ULL, false));
        QFile f(pdfPath);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.read(5) == "%PDF-");
    }
};

QTEST_MAIN(Phase32Tests)
#include "phase_3_2_tests.moc"
