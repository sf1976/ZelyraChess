#include "core/notation/uci.h"
#include "database/pgn_import.h"
#include "ui/opening/opening_dialog.h"
#include "ui/tablebase/endgame_dialog.h"

#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QPushButton>
#include <QScopeGuard>
#include <QSettings>
#include <QTableWidget>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrlQuery>
#include <QtTest/QtTest>

#include <algorithm>
#include <cmath>

using namespace zelyrachess;

class OpeningAdvisorsTests : public QObject {
    Q_OBJECT

private slots:
    void polyglotWeightsAndLegalContinuations() {
        const auto game = notation::parsePgn("1. e4 e5 2. Nf3 *");
        QVERIFY(game);
        const auto root = game.game->initialPosition;
        const auto e4 = notation::parseUci(root, "e2e4");
        const auto d4 = notation::parseUci(root, "d2d4");
        QVERIFY(e4 && d4);
        auto entries = opening::bookLine(root, std::vector{*e4}, 40, 4);
        QVERIFY(entries && entries->size() == 1);
        QVERIFY(opening::setBookWeight(*entries, root, *d4, 2));
        entries->push_back(entries->front());
        const auto choices = opening::bookChoices(*entries, root);
        QCOMPARE(choices.size(), 2u);
        QCOMPARE(choices.front().move, *e4);
        QVERIFY(std::abs(choices.front().probability - 0.8) < 0.0001);
        QVERIFY(opening::setBookWeight(*entries, root, *e4, std::nullopt));
        const auto remaining = opening::bookChoices(*entries, root);
        QCOMPARE(remaining.size(), 1u);
        QCOMPARE(remaining.front().probability, 1.0);
        QVERIFY(opening::setBookWeight(*entries, root, *d4, 0));
        QVERIFY(opening::compactBook(*entries, true).empty());
        auto sample = opening::OpeningSample(root);
        const auto repeat = notation::parsePgn("1. Nf3 Nf6 2. Ng1 Ng8 3. e4 1/2-1/2");
        QVERIFY(repeat);
        sample.add(*repeat.game);
        QCOMPARE(sample.moves().size(), 1u);
        QCOMPARE(sample.moves().front().stats.draws, 1u);
    }

    void readsAndWritesLocalBooksAndPgn() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto file = directory.filePath("games.pgn");
        QFile pgn(file);
        QVERIFY(pgn.open(QIODevice::WriteOnly));
        QVERIFY(pgn.write("[Event \"A\"]\n\n1. e4 e5 2. Nf3 1-0\n\n[Event \"B\"]\n\n1. e4 c5 2. Nf3 0-1\n") > 0);
        pgn.close();
        std::atomic_bool stop{false};
        const auto imported = ui::importBookPgn(file, stop);
        QVERIFY2(imported, imported ? "" : qPrintable(imported.error()));
        QCOMPARE(imported->games, 2u);
        const auto normalized = opening::compactBook(imported->entries, false);
        const auto path = directory.filePath("book.bin");
        QVERIFY(opening::PolyglotBook::write(path.toStdString(), normalized));
        QVERIFY(!opening::PolyglotBook::load(path.toStdString(), nullptr, 16));
        const auto loaded = opening::PolyglotBook::load(path.toStdString());
        QVERIFY(loaded);
        QVERIFY(std::ranges::equal(loaded->entries(), normalized));

        database::Database db;
        const auto dbPath = directory.filePath("local.sqlite");
        QVERIFY(!db.open(dbPath.toStdString()));
        const auto report = db.importPgnFile(pgn.fileName().toStdString(), {});
        QCOMPARE(report.gamesImported, 2u);
        db.close();
        const auto seed = notation::parsePgn("1. e4 *");
        QVERIFY(seed);
        const auto position = seed.game->initialPosition.played(seed.game->mainline.plies.front().move);
        QVERIFY(position);
        const auto stats = ui::readLocalOpeningStats(dbPath, *position, stop);
        QVERIFY2(stats, stats ? "" : qPrintable(stats.error()));
        QCOMPARE(stats->games, 2u);
        QCOMPARE(stats->moves.size(), 2u);
        for (const auto& entry : stats->moves) {
            if (entry.move == notation::parseUci(*position, "c7c5")) QCOMPARE(entry.stats.wins, 1u);
            else QCOMPARE(entry.stats.losses, 1u);
        }
        QVERIFY(db.openReadOnly(directory.filePath("missing.sqlite").toStdString()));
        QVERIFY(!QFile::exists(directory.filePath("missing.sqlite")));
        QVERIFY(!db.openReadOnly(dbPath.toStdString()));
        QVERIFY(db.executeSql("DELETE FROM games"));
    }

    void validatesNetworkContract() {
        const auto sample = notation::parsePgn("1. e4 *");
        QVERIFY(sample);
        const auto white = sample.game->initialPosition;
        const auto position = white.played(sample.game->mainline.plies.front().move);
        QVERIFY(position);
        const auto request = ui::onlineOpeningRequest(*position, "lip_example");
        QVERIFY(request);
        QCOMPARE(request->url().scheme(), QStringLiteral("https"));
        QCOMPARE(request->url().host(), QStringLiteral("explorer.lichess.org"));
        QCOMPARE(QUrlQuery(request->url()).queryItemValue("topGames"), QStringLiteral("0"));
        QCOMPARE(request->rawHeader("Authorization"), QByteArray("Bearer lip_example"));
        QCOMPARE(request->attribute(QNetworkRequest::RedirectPolicyAttribute).toInt(),
                 int(QNetworkRequest::ManualRedirectPolicy));
        QVERIFY(!ui::onlineOpeningRequest(*position, "invalid\r\nheader"));
        const QByteArray json = R"({"white":18,"draws":12,"black":20,
            "moves":[{"uci":"e7e5","white":7,"draws":4,"black":12}]})";
        const auto stats = ui::readOnlineOpeningStats(json, *position);
        QVERIFY(stats);
        QCOMPARE(stats->games, 50u);
        QCOMPARE(stats->moves.front().stats.wins, 12u);
        QCOMPARE(stats->moves.front().stats.losses, 7u);
        const auto invalid = QByteArray(json).replace("e7e5", "e7e3");
        QVERIFY(!ui::readOnlineOpeningStats(invalid, *position));
        QVERIFY(!ui::readOnlineOpeningStats(QByteArray(ui::openingResponseLimit + 1, ' '), *position));
        const auto castling = chess::Position::fromValidatedFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        QVERIFY(castling);
        const auto castlingStats = ui::readOnlineOpeningStats(
            R"({"white":2,"draws":0,"black":0,"moves":[{"uci":"e1h1","white":2,"draws":0,"black":0}]})", *castling);
        const auto expected = notation::parseUci(*castling, "e1g1");
        QVERIFY(castlingStats && expected);
        QCOMPARE(castlingStats->moves.front().move, *expected);
        const auto canonical = opening::PolyglotBook::encodeMove(*castling, *expected);
        QVERIFY(canonical);
        QCOMPARE(*canonical & 63U, 7u);
        const auto key = opening::PolyglotBook::hash(*castling);
        QVERIFY(key);
        opening::BookEntries choices{{*key, static_cast<std::uint16_t>((*canonical & ~63U) | 6U), 5, 0}};
        QCOMPARE(opening::bookChoices(choices, *castling).front().weight, 5u);
        QVERIFY(opening::setBookWeight(choices, *castling, *expected, 9));
        QCOMPARE(choices.front().move, *canonical);
    }

    void openingWorkspaceUsesCurrentLineAndFollowsBoard() {
        const auto pgn = notation::parsePgn("1. e4 *");
        QVERIFY(pgn);
        const auto root = pgn.game->initialPosition;
        game::Game game(root);
        QVERIFY(game.play(pgn.game->mainline.plies.front().move));
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("opening.ini"), QSettings::IniFormat);
        ui::OpeningDialog dialog(&settings, [&]() -> const game::Game& { return game; }, [] { return QString(); });
        dialog.show();
        auto* create = dialog.findChild<QPushButton*>("newOpeningBook");
        auto* add = dialog.findChild<QPushButton*>("addCurrentLineToBook");
        auto* book = dialog.findChild<QTableWidget*>("openingBookProbabilities");
        QVERIFY(create && add && book);
        create->click();
        QVERIFY(add->isEnabled());
        add->click();
        QTRY_VERIFY(add->isEnabled());
        QVERIFY(game.undo());
        dialog.updatePosition(game.position());
        QCOMPARE(book->rowCount(), 1);
        QCOMPARE(book->item(0, 0)->text(), QStringLiteral("e4"));
        QCOMPARE(book->item(0, 1)->text(), QStringLiteral("1"));
    }

    void openingAdvisorShowsResultsAndExploresOnItsOwnBoard() {
        const auto pgn = notation::parsePgn("1. e4 e5 1-0");
        QVERIFY(pgn);
        const auto root = pgn.game->initialPosition;
        const auto afterE4 = root.played(pgn.game->mainline.plies.front().move);
        QVERIFY(afterE4);
        game::Game game(root);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("opening.ini"), QSettings::IniFormat);
        const auto bookPath = directory.filePath("book.bin");
        QVERIFY(opening::PolyglotBook::write(bookPath.toStdString(), {}));
        settings.setValue("opening/selectedPolyglotBook_v1", bookPath);
        QFile games(directory.filePath("games.pgn"));
        QVERIFY(games.open(QIODevice::WriteOnly));
        QVERIFY(games.write("[Event \"Test\"]\n\n1. e4 e5 1-0\n") > 0);
        games.close();
        database::Database db;
        const auto databasePath = directory.filePath("games.sqlite");
        QVERIFY(!db.open(databasePath.toStdString()));
        QCOMPARE(db.importPgnFile(games.fileName().toStdString(), {}).gamesImported, 1u);
        db.close();

        ui::OpeningDialog dialog(&settings, [&]() -> const game::Game& { return game; }, [databasePath] { return databasePath; });
        dialog.showAdvisor(true);
        QVERIFY(dialog.windowFlags().testFlag(Qt::WindowMaximizeButtonHint));
        QCOMPARE(dialog.windowType(), Qt::Window);
        dialog.showMaximized();
        QTRY_VERIFY(dialog.isMaximized());
        dialog.showNormal();
        auto* summary = dialog.findChild<QLabel*>("openingAdvisorPosition");
        auto* query = dialog.findChild<QPushButton*>("openingLocalStatistics");
        auto* table = dialog.findChild<QTableWidget*>("openingStatistics");
        auto* back = dialog.findChild<QPushButton*>("openingAdvisorBack");
        auto* forward = dialog.findChild<QPushButton*>("openingAdvisorForward");
        auto* reset = dialog.findChild<QPushButton*>("openingAdvisorReset");
        QVERIFY(summary && query && table && back && forward && reset);
        QTRY_VERIFY(query->isEnabled());
        query->click();
        QTRY_COMPARE(table->rowCount(), 1);
        QCOMPARE(table->item(0, 0)->text(), QStringLiteral("e4"));
        QCOMPARE(table->item(0, 2)->text(), QStringLiteral("1"));
        QVERIFY(table->cellWidget(0, 6));
        QVERIFY(QMetaObject::invokeMethod(table, "cellActivated", Q_ARG(int, 0), Q_ARG(int, 0)));
        QCOMPARE(summary->toolTip(), QString::fromStdString(afterE4->toFen()));
        QCOMPARE(game.position().toFen(), root.toFen());
        QCOMPARE(table->rowCount(), 0);
        back->click();
        QCOMPARE(summary->toolTip(), QString::fromStdString(root.toFen()));
        forward->click();
        QCOMPARE(summary->toolTip(), QString::fromStdString(afterE4->toFen()));
        reset->click();
        QCOMPARE(summary->toolTip(), QString::fromStdString(root.toFen()));
    }

    void lichessTokenUsesKeyringInputAndCanBeRemoved() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto oldPath = qgetenv("PATH");
        const auto oldKeyring = qgetenv("ZELYRACHESS_TEST_KEYRING");
        const auto restore = qScopeGuard([&] {
            qputenv("PATH", oldPath);
            if (oldKeyring.isNull()) qunsetenv("ZELYRACHESS_TEST_KEYRING");
            else qputenv("ZELYRACHESS_TEST_KEYRING", oldKeyring);
        });
        const auto storedPath = directory.filePath("stored");
        qputenv("PATH", directory.path().toLocal8Bit() + ':' + oldPath);
        qputenv("ZELYRACHESS_TEST_KEYRING", storedPath.toLocal8Bit());
        QFile tool(directory.filePath("secret-tool"));
        QVERIFY(tool.open(QIODevice::WriteOnly));
        QVERIFY(tool.write(R"(#!/bin/sh
case "$1" in
  store) [ "$#" -eq 6 ] || exit 1; cat > "$ZELYRACHESS_TEST_KEYRING" ;;
  lookup) [ "$#" -eq 5 ] || exit 1; cat "$ZELYRACHESS_TEST_KEYRING" ;;
  clear) [ "$#" -eq 5 ] || exit 1; rm "$ZELYRACHESS_TEST_KEYRING" ;;
  *) exit 1 ;;
esac
)") > 0);
        tool.close();
        QVERIFY(tool.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        const auto pgn = notation::parsePgn("1. e4 *");
        QVERIFY(pgn);
        game::Game game(pgn.game->initialPosition);
        const auto bookPath = directory.filePath("book.bin");
        QVERIFY(opening::PolyglotBook::write(bookPath.toStdString(), {}));
        QSettings settings(directory.filePath("opening.ini"), QSettings::IniFormat);
        settings.setValue("opening/selectedPolyglotBook_v1", bookPath);
        ui::OpeningDialog dialog(&settings, [&]() -> const game::Game& { return game; }, [] { return QString(); });
        dialog.showAdvisor(true);
        auto* credentials = dialog.findChild<QPushButton*>("openingLichessToken");
        QVERIFY(credentials);
        QTimer::singleShot(0, &dialog, [&] {
            auto* form = dialog.findChild<QDialog*>("lichessTokenDialog");
            if (!form) return;
            auto* field = form->findChild<QLineEdit*>("lichessAccessToken");
            auto* save = form->findChild<QPushButton*>("saveLichessToken");
            if (!field || !save) { form->reject(); return; }
            field->setText(QStringLiteral("test_token_123"));
            if (save->isEnabled()) save->click();
            else form->reject();
        });
        credentials->click();
        QTRY_VERIFY(credentials->isEnabled());
        QFile stored(storedPath);
        QVERIFY(stored.open(QIODevice::ReadOnly));
        QCOMPARE(stored.readAll(), QByteArray("test_token_123"));
        stored.close();
        settings.sync();
        QFile settingsFile(settings.fileName());
        QVERIFY(settingsFile.open(QIODevice::ReadOnly));
        QVERIFY(!settingsFile.readAll().contains("test_token_123"));
        {
            // Hold the HTTPS tunnel locally so the request cannot reach Lichess.
            QTcpServer proxy;
            QVERIFY(proxy.listen(QHostAddress::LocalHost));
            ui::OpeningDialog reopened(&settings, [&]() -> const game::Game& { return game; }, [] { return QString(); });
            auto* network = reopened.findChild<QNetworkAccessManager*>();
            auto* query = reopened.findChild<QPushButton*>("openingOnlineStatistics");
            QVERIFY(network && query);
            network->setProxy(QNetworkProxy(QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), proxy.serverPort()));
            reopened.showAdvisor(true);
            QTRY_VERIFY(query->isEnabled());
            query->click();
            QTRY_VERIFY(network->findChild<QNetworkReply*>());
            const auto* request = network->findChild<QNetworkReply*>();
            QCOMPARE(request->request().rawHeader("Authorization"), QByteArray("Bearer test_token_123"));
        }
        QTimer::singleShot(0, &dialog, [&] {
            auto* form = dialog.findChild<QDialog*>("lichessTokenDialog");
            if (!form) return;
            auto* forget = form->findChild<QPushButton*>("forgetLichessToken");
            if (forget && forget->isEnabled()) forget->click();
            else form->reject();
        });
        credentials->click();
        QTRY_VERIFY(!QFile::exists(storedPath));
    }

    void endgameExplorerShowsContinuationsAndActualDraw() {
        const auto root = chess::Position::fromValidatedFen("7k/8/5KQ1/8/8/8/8/8 w - - 0 1");
        QVERIFY(root);
        const auto tables = QStringLiteral(ZELYRACHESS_SOURCE_DIR "/tests/fixtures/syzygy/KQvK");
        const auto probe = tablebase::probeSyzygy({tables.toStdString()}, *root);
        ui::EndgameDialog dialog;
        QVERIFY(dialog.windowFlags().testFlag(Qt::WindowMaximizeButtonHint));
        dialog.showPosition(*root, game::Game(*root).status(), &probe);
        auto* moves = dialog.findChild<QTableWidget*>("endgameContinuations");
        auto* summary = dialog.findChild<QLabel*>("endgameSummary");
        QVERIFY(moves && summary);
        QCOMPARE(moves->rowCount(), static_cast<int>(root->legalMoves().size()));
        QCOMPARE(moves->item(0, 4)->text(), QStringLiteral("Best move"));
        dialog.showPosition(*root, {game::Outcome::FivefoldRepetition, false, false}, &probe);
        QCOMPARE(moves->rowCount(), 0);
        QVERIFY(summary->text().contains("fivefold"));
    }
};
QTEST_MAIN(OpeningAdvisorsTests)
#include "opening_advisors_tests.moc"
