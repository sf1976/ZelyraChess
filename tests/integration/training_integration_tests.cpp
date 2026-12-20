#include "core/notation/uci.h"
#include "ui/board/board.h"
#include "ui/training/training_dialog.h"

#include <QComboBox>
#include <QDateTime>
#include <QFile>
#include <QListWidget>
#include <QLabel>
#include <QTabWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtConcurrentRun>
#include <QtTest/QtTest>

using namespace zelyrachess;
using namespace training;

class TrainingIntegrationTests : public QObject {
    Q_OBJECT

private slots:
    void profileAndPGNValidation() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("profile.json");
        auto fresh = loadProfile(path);
        QVERIFY(fresh && !fresh->revision);
        const auto pgn = directory.filePath("test.pgn");
        QFile source(pgn);
        QVERIFY(source.open(QIODevice::WriteOnly));
        QVERIFY(source.write("[White \"Private name\"]\n\n1. e4 (1. d4) e5 *\n") > 0);
        source.close();
        const auto parsed = loadTrainingPgn(pgn);
        QVERIFY(parsed);
        auto items = openingExercises(*parsed, 'w');
        QCOMPARE(items.size(), 1u);
        items.front().id = exerciseId(items.front());
        fresh->library = items;
        fresh->history.push_back({items.front().id, Topic::Opening, Phase::Opening, true, false,
                                  false, QDateTime::currentSecsSinceEpoch(), 2150});
        const auto saved = saveProfile(path, *fresh);
        QVERIFY2(saved, saved ? "" : qPrintable(saved.error()));
        QCOMPARE(saved->revision, 1u);
        QVERIFY(!saveProfile(path, *fresh));
        const auto restored = loadProfile(path);
        QVERIFY(restored && restored->history.size() == 1 && restored->library.size() == 1);
        QCOMPARE(restored->library.front().answers.size(), 2u);
        QFile bytes(path);
        QVERIFY(bytes.open(QIODevice::ReadOnly));
        QVERIFY(!bytes.readAll().contains("Private name"));
        bytes.close();
        QVERIFY(bytes.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QVERIFY(bytes.write("{broken") > 0);
        bytes.close();
        QVERIFY(!loadProfile(path));
        QVERIFY(!saveProfile(path, *saved));
    }

    void importsBestMovesFromLibraryPositions() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("profile.json");
        QFile epd(directory.filePath("test.epd"));
        QVERIFY(epd.open(QIODevice::WriteOnly));
        QVERIFY(epd.write("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - bm e4; id \"Opening exercise\";\n") > 0);
        epd.close();
        ui::TrainingDialog dialog({}, {}, false, nullptr, path);
        dialog.importEpd(epd.fileName());
        dialog.show();
        QTRY_VERIFY(QFile::exists(path));
        const auto saved = loadProfile(path);
        QVERIFY(saved && saved->library.size() == 1);
        QCOMPARE(saved->library.front().title, std::string("Opening exercise"));
        QCOMPARE(saved->library.front().answers.size(), 1u);
        const auto move = notation::parseUci(saved->library.front().position, "e2e4");
        QVERIFY(move && saved->library.front().answers.front() == *move);
    }

    void startsExerciseAndPersistsAlternative() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("profile.json");
        {
            ui::TrainingDialog dialog({}, {}, true, nullptr, path);
            dialog.show();
            auto* start = dialog.findChild<QPushButton*>("trainingStartExercise");
            auto* plan = dialog.findChild<QListWidget*>("trainingPlan");
            auto* board = static_cast<Board*>(dialog.findChild<QWidget*>("trainingBoard"));
            QVERIFY(start && plan && board);
            QTRY_VERIFY(start->isEnabled());
            QVERIFY(board->isDark());
            for (int i = 0; i < plan->count(); ++i)
                if (plan->item(i)->data(Qt::UserRole).toString() == "first-pawn") plan->setCurrentRow(i);
            QCOMPARE(plan->currentItem()->data(Qt::UserRole).toString(), QStringLiteral("first-pawn"));
            start->click();
            QVERIFY(board->isEnabled());
            const auto alternative = notation::parseUci(board->currentPosition(), "d2d4");
            QVERIFY(alternative && board->playMove(*alternative));
            QTRY_VERIFY(start->isEnabled());
            QVERIFY(!board->isEnabled());
            const auto saved = loadProfile(path);
            QVERIFY(saved && saved->history.size() == 1);
            QVERIFY(saved->history.front().correct);
        }
        ui::TrainingDialog reopened({}, {}, false, nullptr, path);
        reopened.show();
        auto* plan = reopened.findChild<QListWidget*>("trainingPlan");
        QTRY_COMPARE(plan->count(), static_cast<int>(builtInExercises().size() - 1));
        QVERIFY(plan->findItems("Advance a central pawn two squares", Qt::MatchContains).isEmpty());
    }

    void startsPositionWithMaterialOdds() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto program = qEnvironmentVariable("ZELYRACHESS_TRAINING_FIXTURE");
        QVERIFY(!program.isEmpty());
        ui::TrainingDialog dialog({{"Fixture", program, {}, false}}, {}, false, nullptr,
                                  directory.filePath("profile.json"));
        dialog.show();
        auto* tabs = dialog.findChild<QTabWidget*>();
        auto* start = dialog.findChild<QPushButton*>("trainingStartPractice");
        auto* board = static_cast<Board*>(dialog.findChild<QWidget*>("trainingBoard"));
        QVERIFY(tabs && start && board);
        tabs->setCurrentIndex(1);
        QTRY_VERIFY(start->isEnabled());
        QComboBox* setup = nullptr;
        for (auto* choice : tabs->currentWidget()->findChildren<QComboBox*>())
            if (choice->findText("White without queen") >= 0) setup = choice;
        QVERIFY(setup);
        setup->setCurrentText("White without queen");
        start->click();
        QVERIFY(board->isEnabled());
        QCOMPARE(board->currentPosition().at(3, 0), '\0');
        QCOMPARE(board->currentPosition().at(3, 7), 'q');
    }

    void rejectsIllegalEngineMoveAndClampsTarget() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_TRAINING_FIXTURE");
        QVERIFY(!program.isEmpty());
        std::atomic_bool stop{false};
        const auto position = builtInExercises().at(5).position;
        const engine::EngineProfile valid{"Fixture", program, {"multipv"}, false};
        auto future = QtConcurrent::run([&] { return practiceTurn(valid, position, {}, 500, stop); });
        QTRY_VERIFY_WITH_TIMEOUT(future.isFinished(), 4000);
        const auto turn = future.result();
        QVERIFY2(turn, turn ? "" : qPrintable(turn.error()));
        QVERIFY(turn->response.best && turn->response.appliedElo);
        QCOMPARE(*turn->response.appliedElo, 800);
        const engine::EngineProfile faulty{"Fixture", program, {"illegal-bestmove"}, false};
        const auto illegal = analyzeForTraining(faulty, position, stop);
        QVERIFY(!illegal);
        QVERIFY(illegal.error().contains("illegal"));
    }

    void playsAndReviewsWithStockfishWhenAvailable() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_TRAINING_STOCKFISH");
        if (program.isEmpty()) QSKIP("Set ZELYRACHESS_TRAINING_STOCKFISH to a Stockfish executable");
        const auto game = notation::parsePgn("1. f3 e5 2. g4 Qh4# 0-1");
        QVERIFY(game);
        const auto initial = game.game->initialPosition;
        auto before = initial;
        for (int i = 0; i < 2; ++i) before = *before.played(game.game->mainline.plies[i].move);
        std::atomic_bool stop{false};
        const engine::EngineProfile fish{"Stockfish", program, {}, false};
        auto future = QtConcurrent::run([&] { return reviewGameMove(fish, before, game.game->mainline.plies[2].move, 2, stop); });
        QTRY_VERIFY_WITH_TIMEOUT(future.isFinished(), 20000);
        const auto review = future.result();
        QVERIFY2(review, review ? "" : qPrintable(review.error()));
        QVERIFY(validExercise(*review) && !review->answers.empty());
        const auto turn = practiceTurn(fish, initial, {}, 1600, stop);
        QVERIFY2(turn, turn ? "" : qPrintable(turn.error()));
        QVERIFY(turn->response.best && turn->response.appliedElo);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("profile.json");
        const ui::TrainingDialog::PlayedMove played{before, game.game->mainline.plies[2].move, 2};
        ui::TrainingDialog dialog({fish}, played, false, nullptr, path);
        dialog.show();
        auto* tabs = dialog.findChild<QTabWidget*>();
        auto* status = dialog.findChild<QLabel*>("trainingStatus");
        auto* start = dialog.findChild<QPushButton*>("trainingStartPractice");
        auto* board = static_cast<Board*>(dialog.findChild<QWidget*>("trainingBoard"));
        QVERIFY(tabs && status && start && board);
        QPushButton* reviewMove = nullptr;
        for (auto* button : tabs->currentWidget()->findChildren<QPushButton*>())
            if (button->text() == "Review move selected in main game") reviewMove = button;
        QVERIFY(reviewMove);
        QTRY_VERIFY(reviewMove->isEnabled());
        reviewMove->click();
        QTRY_VERIFY_WITH_TIMEOUT(reviewMove->isEnabled(), 20000);
        const auto generated = loadProfile(path);
        QVERIFY(generated && generated->library.size() == 1);
        QCOMPARE(generated->library.front().topic, Topic::Review);
        tabs->setCurrentIndex(1);
        QTRY_VERIFY(start->isEnabled());
        start->click();
        const auto move = notation::parseUci(board->currentPosition(), "e2e4");
        QVERIFY(move && board->playMove(*move));
        QTRY_VERIFY_WITH_TIMEOUT(board->isEnabled() && board->game().currentIndex() == 2, 20000);
        QVERIFY(status->text().contains("Stockfish"));
        const auto saved = loadProfile(path);
        QVERIFY(saved && saved->history.size() == 1);
        QCOMPARE(saved->history.front().topic, Topic::Practice);
    }
};
QTEST_MAIN(TrainingIntegrationTests)
#include "training_integration_tests.moc"
