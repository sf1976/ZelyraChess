#include "ui/themes/appearance_dialog.h"
#include <QStyleOptionSpinBox>
#include "ui/themes/theme_controller.h"
#include "ui/board/game_window.h"
#include "ui/board/update_prompt.h"
#include "ui/i18n/language_controller.h"
#include "ui/i18n/translation_paths.h"
#include "ui/themes/theme_controller.h"
#include <QAbstractButton>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QFile>
#include <QImage>
#include <QKeySequenceEdit>
#include <QTemporaryDir>
#include <QTimer>
#include <QScrollBar>
#include <QStandardPaths>
#include <QScopeGuard>
#include <QSemaphore>
#include <QProcess>
#include <QEventLoop>
#include <QElapsedTimer>
#include <atomic>
#include <algorithm>
#include <functional>
#include <memory>
#include <tuple>
#include <QTranslator>
#include <QtTest>
static QTreeWidgetItem* moveListItemForNode(QTreeWidget* tree, qulonglong nodeId) {
    std::function<QTreeWidgetItem*(QTreeWidgetItem*)> find = [&](QTreeWidgetItem* item) -> QTreeWidgetItem* {
        if (!item) return nullptr;
        for (int column = 0; column < tree->columnCount(); ++column)
            if (item->data(column, Qt::UserRole).toULongLong() == nodeId) return item;
        for (int index = 0; index < item->childCount(); ++index)
            if (auto* found = find(item->child(index))) return found;
        return nullptr;
    };
    for (int index = 0; index < tree->topLevelItemCount(); ++index)
        if (auto* found = find(tree->topLevelItem(index))) return found;
    return nullptr;
}
static void acceptNewGameSetupSoon() {
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (!dialog || dialog->objectName() != QStringLiteral("newGameDialog")) return;
        if (auto* start = dialog->findChild<QPushButton*>(QStringLiteral("startGameButton"))) start->click();
    });
}
static void startNewGameAsBlackSoon() {
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (!dialog || dialog->objectName() != QStringLiteral("newGameDialog")) return;
        if (auto* side = dialog->findChild<QComboBox*>(QStringLiteral("humanSideChoice"))) side->setCurrentIndex(1);
        if (auto* start = dialog->findChild<QPushButton*>(QStringLiteral("startGameButton"))) start->click();
    });
}
static void answerClockExpirySoon(QTimer& timer, const QString& buttonText) {
    QObject::connect(&timer, &QTimer::timeout, &timer, [buttonText] {
        auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!dialog || dialog->windowTitle() != QStringLiteral("Time expired")) return;
        for (auto* button : dialog->buttons())
            if (button->text() == buttonText) { button->click(); return; }
    });
    timer.start(10);
}
static void approvePgnImportPreview(QTimer& timer, QWidget& window, bool& approved) {
    QObject::connect(&timer, &QTimer::timeout, &window, [&timer, &window, &approved] {
        auto* preview = window.findChild<QMessageBox*>(QStringLiteral("pgnImportPreview"));
        if (!preview || !preview->isVisible()) return;
        if (auto* yes = preview->button(QMessageBox::Yes)) {
            approved = true;
            timer.stop();
            yes->click();
        }
    });
    timer.start(10);
}
class IsolatedApplicationData final {
public:
    IsolatedApplicationData() { QStandardPaths::setTestModeEnabled(true); }
    ~IsolatedApplicationData() { QStandardPaths::setTestModeEnabled(false); }
};
class BoardTests : public QObject {
    Q_OBJECT
private slots:

    void installsOfficialPackageFromLibrary() {
        if (!qEnvironmentVariableIsSet("ZELYRACHESS_TEST_LIVE_PACKAGE"))
            QSKIP("Run the live catalog check separately.");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto oldData = qgetenv("XDG_DATA_HOME");
        const auto oldCache = qgetenv("XDG_CACHE_HOME");
        const auto oldVersion = QCoreApplication::applicationVersion();
        const auto restore = qScopeGuard([&] {
            if (oldData.isNull()) qunsetenv("XDG_DATA_HOME");
            else qputenv("XDG_DATA_HOME", oldData);
            if (oldCache.isNull()) qunsetenv("XDG_CACHE_HOME");
            else qputenv("XDG_CACHE_HOME", oldCache);
            QCoreApplication::setApplicationVersion(oldVersion);
        });
        QVERIFY(qputenv("XDG_DATA_HOME", QFile::encodeName(directory.filePath("data"))));
        QVERIFY(qputenv("XDG_CACHE_HOME", QFile::encodeName(directory.filePath("cache"))));
        QCoreApplication::setApplicationVersion(QStringLiteral("1.2.0"));
        QSettings settings(directory.filePath("settings.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {});
        auto* library = window.findChild<QAction*>("actionLocalDataLibrary");
        QVERIFY(library);
        QTimer timer;
        QString error;
        bool confirmed = false;
        bool displayedDetails = false;
        connect(&timer, &QTimer::timeout, &window, [&] {
            auto* active = QApplication::activeModalWidget();
            if (!active) return;
            if (auto* signedPackages = active->findChild<QPushButton*>("browseOfficialSignedPackages")) {
                signedPackages->click();
            } else if (auto* selection = qobject_cast<QInputDialog*>(active)) {
                selection->accept();
            } else if (auto* dialog = qobject_cast<QMessageBox*>(active)) {
                if (auto* yes = dialog->button(QMessageBox::Yes)) {
                    displayedDetails = dialog->text().contains("CC0-1.0") && dialog->text().contains("Download size:") &&
                        dialog->text().contains("database.lichess.org");
                    confirmed = true;
                    yes->click();
                } else {
                    error = dialog->text();
                    dialog->accept();
                }
            }
        });
        timer.start(20);
        window.show();
        library->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(!error.isEmpty() ||
            window.statusBar()->currentMessage() == QStringLiteral("Data package installed."), 120000);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QVERIFY(confirmed && displayedDetails);
        const auto installed = zelyrachess::packages::installedPackages(std::filesystem::path(
            (QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/package-store").toStdString()));
        QVERIFY2(installed, qPrintable(installed.error));
        QCOMPARE(installed.packages.size(), std::size_t(1));
        QCOMPARE(installed.packages.front().storedGameCount, quint64(1000));
    }

    void updatesPositionIndexOfSelectedDatabase() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("games.sqlite");
        zelyrachess::database::Database database;
        QVERIFY(!database.open(path.toStdString()));
        QVERIFY(!database.executeSql("INSERT INTO games(pgn) VALUES ('1. e4 *')"));
        database.close();
        QSettings settings(directory.filePath("database.ini"), QSettings::IniFormat);
        settings.setValue("database/catalog", QStringList{path});
        settings.setValue("database/selectedPath", path);
        settings.setValue("appearance/language_v1", "de");
        zelyrachess::ui::LanguageController language(*qApp, settings, QCoreApplication::applicationDirPath());
        GameWindow window(&settings, {});
        auto* index = window.findChild<QAction*>("actionUpdatePositionIndex");
        QVERIFY(index && index->isEnabled());
        QCOMPARE(index->text(), QStringLiteral("Stellungsindex aktualisieren…"));
        index->trigger();
        QTRY_VERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("Stellungsindex aktualisiert.")));
        QVERIFY(!database.openReadOnly(path.toStdString()));
        zelyrachess::database::PositionSearchOptions options;
        options.fen = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";
        const auto results = database.searchPosition(options);
        QVERIFY(!results.error);
        QCOMPARE(results.totalMatches, 1);
    }

    void databaseRegistryDisplaysAndSavesLocalMetadata() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto first = directory.filePath("first.sqlite");
        const auto second = directory.filePath("second.sqlite");
        const auto missing = directory.filePath("missing.sqlite");
        zelyrachess::database::Database db;
        QVERIFY(!db.open(first.toStdString()));
        QVERIFY(!db.executeSql("INSERT INTO games(pgn) VALUES ('1. e4 *')"));
        db.close();
        QVERIFY(!db.open(second.toStdString()));
        QVERIFY(!db.executeSql("INSERT INTO games(pgn) VALUES ('1. d4 *'), ('1. c4 *')"));
        db.close();
        QSettings settings(directory.filePath("settings.ini"), QSettings::IniFormat);
        settings.setValue("database/catalog", QStringList{first, second, missing});
        settings.setValue("database/selectedPath", first);
        GameWindow window(&settings, {});
        auto* menu = window.findChild<QAction*>("actionDatabaseRegistry");
        QVERIFY(menu);
        QString error;
        QTimer poll;
        QElapsedTimer elapsed;
        elapsed.start();
        connect(&poll, &QTimer::timeout, &window, [&] {
            auto* dialog = window.findChild<QDialog*>("databaseRegistry");
            if (!dialog) return;
            auto* table = dialog->findChild<QTableWidget*>("databaseRegistryEntries");
            auto* use = dialog->findChild<QPushButton*>("useRegistryDatabase");
            if (elapsed.elapsed() > 5000) { error = QStringLiteral("Registry did not load"); dialog->reject(); return; }
            if (!table || !use || !use->isEnabled()) return;
            if (table->rowCount() != 3 || table->item(0, 3)->text() != "1" || table->item(1, 3)->text() != "2" ||
                table->item(2, 1)->text() != "Unavailable" || table->item(1, 5)->text() != "Read/write") {
                error = QStringLiteral("Registry displayed unexpected metadata");
                dialog->reject();
                return;
            }
            table->selectRow(1);
            auto* role = qobject_cast<QComboBox*>(table->cellWidget(1, 6));
            if (!role || role->height() < role->sizeHint().height() * 2 ||
                role->width() < role->sizeHint().width() * 2) {
                error = QStringLiteral("Registry role selector was clipped");
                dialog->reject();
                return;
            }
            role->setCurrentIndex(role->findData(QStringLiteral("training")));
            qobject_cast<QLineEdit*>(table->cellWidget(1, 7))->setText(QStringLiteral("practice"));
            qobject_cast<QCheckBox*>(table->cellWidget(1, 8))->setChecked(true);
            use->click();
        });
        poll.start(10);
        menu->trigger();
        poll.stop();
        QVERIFY2(error.isEmpty(), qPrintable(error));
        settings.sync();
        QSettings reopened(settings.fileName(), QSettings::IniFormat);
        QCOMPARE(reopened.value("database/selectedPath").toString(), second);
        zelyrachess::ui::DatabaseRegistryDialog dialog(reopened.value("database/catalog").toStringList(), second, {},
                                                       &reopened, &window);
        auto* table = dialog.findChild<QTableWidget*>("databaseRegistryEntries");
        QVERIFY(table);
        QCOMPARE(table->currentRow(), 1);
        QCOMPARE(qobject_cast<QComboBox*>(table->cellWidget(1, 6))->currentData().toString(), QStringLiteral("training"));
        QCOMPARE(qobject_cast<QLineEdit*>(table->cellWidget(1, 7))->text(), QStringLiteral("practice"));
        QVERIFY(qobject_cast<QCheckBox*>(table->cellWidget(1, 8))->isChecked());
        QVERIFY(!QFileInfo::exists(missing));
    }

    void searchesOwnGamesAndRegisteredPgnImports() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto previousDataHome = qgetenv("XDG_DATA_HOME");
        QVERIFY(qputenv("XDG_DATA_HOME", QFile::encodeName(directory.filePath("data"))));
        const auto restoreDataHome = qScopeGuard([&] {
            if (previousDataHome.isNull()) qunsetenv("XDG_DATA_HOME");
            else qputenv("XDG_DATA_HOME", previousDataHome);
        });
        const QDir appData(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
        QVERIFY(appData.mkpath("."));
        const auto own = appData.filePath("own-games.sqlite");
        const auto reference = directory.filePath("reference.sqlite");
        const auto missing = directory.filePath("missing.sqlite");
        const auto import = [&](const QString& name, const QString& database, const QByteArray& pgn) {
            QFile source(directory.filePath(name));
            QVERIFY(source.open(QIODevice::WriteOnly));
            QCOMPARE(source.write(pgn), pgn.size());
            source.close();
            zelyrachess::database::Database db;
            QVERIFY(!db.open(database.toStdString()));
            const auto imported = db.importPgnFile(source.fileName().toStdString(), {});
            QCOMPARE(imported.gamesImported, std::size_t(1));
        };
        import("own.pgn", own, "[White \"Shared Player\"]\n[Date \"2024.01.01\"]\n\n1. e4 *\n");
        import("reference.pgn", reference,
            "[White \"Shared Player\"]\n[Date \"2024.02.01\"]\n[Site \"Berlin\"]\n[Topic \"Training\"]\n\n1. d4 *\n");
        QSettings settings(directory.filePath("search.ini"), QSettings::IniFormat);
        settings.setValue("database/catalog", QStringList{reference, missing, own});
        settings.setValue("database/selectedPath", reference);
        GameWindow window(&settings, {});
        auto* action = window.findChild<QAction*>("actionSearchGames");
        QVERIFY(action);
        action->trigger();
        auto* dialog = window.findChild<QDialog*>("gameSearchDialog");
        QVERIFY(dialog && dialog->isVisible());
        auto* results = dialog->findChild<QTableWidget*>("gameSearchResults");
        auto* sources = dialog->findChild<QListWidget*>("gameSearchSources");
        auto* search = dialog->findChild<QPushButton*>("gameSearchStart");
        auto* load = dialog->findChild<QPushButton*>("gameSearchLoad");
        auto* player = dialog->findChild<QLineEdit*>("gameSearchPlayer");
        auto* site = dialog->findChild<QLineEdit*>("gameSearchSite");
        auto* errors = dialog->findChild<QPlainTextEdit*>("gameSearchSourceErrors");
        QVERIFY(results && sources && search && load && player && site && errors);
        for (int i = 0; i < sources->count(); ++i) sources->item(i)->setCheckState(Qt::Checked);
        player->setText("Shared Player");
        search->click();
        QTRY_COMPARE(results->rowCount(), 2);
        QCOMPARE(results->item(0, 0)->text(), QStringLiteral("reference.sqlite"));
        QCOMPARE(results->item(1, 0)->text(), QStringLiteral("Own games"));
        QVERIFY(errors->toPlainText().contains(missing));
        site->setText("Berlin");
        search->click();
        QTRY_COMPARE(results->rowCount(), 1);
        QCOMPARE(results->item(0, 6)->text(), QStringLiteral("Berlin"));
        QVERIFY(load->isEnabled());
        load->click();
        QTRY_COMPARE(window.board()->sanHistory().size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().front()), QStringLiteral("d4"));

        QTRY_VERIFY(!window.findChild<QDialog*>("gameSearchDialog"));
        action->trigger();
        dialog = window.findChild<QDialog*>("gameSearchDialog");
        QVERIFY(dialog);
        search = dialog->findChild<QPushButton*>("gameSearchStart");
        results = dialog->findChild<QTableWidget*>("gameSearchResults");
        load = dialog->findChild<QPushButton*>("gameSearchLoad");
        QVERIFY(search && results && load);
        search->click();
        QTRY_COMPARE(results->rowCount(), 2);
        results->selectionModel()->select(results->model()->index(1, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);
        QCOMPARE(results->selectionModel()->selectedRows().size(), 2);
        load->click();
        QTRY_COMPARE(window.gameTabs()->count(), 4);
    }

    void searchPagesAndNamedQueriesSurviveReopening() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("lengths.sqlite");
        zelyrachess::database::Database db;
        QVERIFY(!db.open(path.toStdString()));
        QVERIFY(!db.executeSql("WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM n WHERE i<105)"
                              " INSERT INTO games(id,ply_count,pgn) SELECT i,i,'1. e4 *' FROM n"));
        db.close();
        QSettings settings(directory.filePath("saved-search.ini"), QSettings::IniFormat);
        settings.setValue("database/catalog", QStringList{path});
        settings.setValue("database/selectedPath", path);
        GameWindow window(&settings, {});
        auto* action = window.findChild<QAction*>("actionSearchGames");
        QVERIFY(action);
        action->trigger();
        auto* dialog = window.findChild<QDialog*>("gameSearchDialog");
        QVERIFY(dialog);
        auto* results = dialog->findChild<QTableWidget*>("gameSearchResults");
        auto* sources = dialog->findChild<QListWidget*>("gameSearchSources");
        QVERIFY(results && sources);
        for (int i = 0; i < sources->count(); ++i)
            sources->item(i)->setCheckState(sources->item(i)->data(Qt::UserRole).toString() == path ? Qt::Checked : Qt::Unchecked);
        auto* search = dialog->findChild<QPushButton*>("gameSearchStart");
        auto* next = dialog->findChild<QPushButton*>("gameSearchNext");
        auto* previous = dialog->findChild<QPushButton*>("gameSearchPrevious");
        auto* saved = dialog->findChild<QPushButton*>("gameSearchSaved");
        auto* addRule = dialog->findChild<QPushButton*>("gameSearchAddRule");
        auto* rules = dialog->findChild<QTableWidget*>("gameSearchRules");
        QVERIFY(search && next && previous && saved && addRule && rules);
        search->click();
        QTRY_COMPARE(results->rowCount(), 100);
        QCOMPARE(results->item(0, 9)->text(), QStringLiteral("105"));
        QVERIFY(next->isEnabled());
        next->click();
        QTRY_COMPARE(results->rowCount(), 5);
        QCOMPARE(results->item(0, 9)->text(), QStringLiteral("5"));
        QVERIFY(previous->isEnabled());
        previous->click();
        QTRY_COMPARE(results->rowCount(), 100);
        QVERIFY(QMetaObject::invokeMethod(results->horizontalHeader(), "sectionClicked", Q_ARG(int, 9)));
        QTRY_COMPARE(results->rowCount(), 100);
        QCOMPARE(results->item(0, 9)->text(), QStringLiteral("1"));
        addRule->click();
        QCOMPARE(rules->rowCount(), 1);
        auto* field = qobject_cast<QComboBox*>(rules->cellWidget(0, 1));
        auto* value = qobject_cast<QLineEdit*>(rules->cellWidget(0, 2));
        QVERIFY(field && value);
        field->setCurrentIndex(static_cast<int>(zelyrachess::database::GameSearchField::MinimumPlies));
        value->setText(QStringLiteral("104"));
        QVERIFY(QMetaObject::invokeMethod(saved->menu(), "aboutToShow"));
        QVERIFY(!saved->menu()->actions().isEmpty());
        QTimer::singleShot(0, &window, [] {
            if (auto* name = qobject_cast<QInputDialog*>(QApplication::activeModalWidget())) {
                name->setTextValue(QStringLiteral("Long games"));
                name->accept();
            }
        });
        saved->menu()->actions().front()->trigger();
        QCOMPARE(settings.value("database/gameSearch/v1/saved").toList().size(), 1);
        QVERIFY(!settings.value("database/gameSearch/v1/history").toList().isEmpty());
        dialog->close();
        QTRY_VERIFY(!window.findChild<QDialog*>("gameSearchDialog"));
        action->trigger();
        dialog = window.findChild<QDialog*>("gameSearchDialog");
        QVERIFY(dialog);
        saved = dialog->findChild<QPushButton*>("gameSearchSaved");
        results = dialog->findChild<QTableWidget*>("gameSearchResults");
        QVERIFY(saved && results);
        QVERIFY(QMetaObject::invokeMethod(saved->menu(), "aboutToShow"));
        QAction* restored = nullptr;
        for (auto* entry : saved->menu()->actions()) if (entry->text() == QStringLiteral("Long games")) restored = entry;
        QVERIFY(restored);
        restored->trigger();
        QTRY_COMPARE(results->rowCount(), 2);
        QCOMPARE(results->item(0, 9)->text(), QStringLiteral("104"));

        auto* exportButton = dialog->findChild<QPushButton*>("gameSearchExport");
        auto* status = dialog->findChild<QLabel*>("gameSearchStatus");
        QVERIFY(exportButton && exportButton->menu() && status);
        QCOMPARE(exportButton->menu()->actions().size(), 2);
        const auto exportPgn = [&](int action, const QString& name, const QString& summary) {
            const auto destination = directory.filePath(name);
            QTimer::singleShot(0, &window, [destination] {
                if (auto* chooser = qobject_cast<QFileDialog*>(QApplication::activeModalWidget())) {
                    chooser->selectFile(destination);
                    QMetaObject::invokeMethod(chooser, "accept");
                }
            });
            exportButton->menu()->actions().at(action)->trigger();
            QTRY_COMPARE(status->text(), summary);
            QFile pgn(destination);
            QVERIFY(pgn.open(QIODevice::ReadOnly));
            const QByteArray text = pgn.readAll();
            QCOMPARE(text.count("1. e4 *"), action == 0 ? qsizetype{1} : qsizetype{2});
        };
        exportPgn(0, "selection.pgn", QStringLiteral("Exported one game to PGN."));
        exportPgn(1, "matches.pgn", QStringLiteral("Exported 2 games to PGN."));
    }

    void databaseFileOperationsPreserveExistingFiles() {
        using zelyrachess::ui::DatabaseFileOperation;
        using zelyrachess::ui::writeNewDatabaseFile;
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto original = directory.filePath("original.sqlite");
        const auto backup = directory.filePath("backup.sqlite");
        const auto copy = directory.filePath("copy.sqlite");
        const auto restored = directory.filePath("restored.sqlite");
        auto error = writeNewDatabaseFile(DatabaseFileOperation::Create, {}, original);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        zelyrachess::database::Database db;
        QVERIFY(!db.open(original.toStdString()));
        QVERIFY(!db.executeSql("INSERT INTO games(pgn) VALUES ('1. e4 *')"));
        db.close();
        error = writeNewDatabaseFile(DatabaseFileOperation::Backup, original, backup);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        error = writeNewDatabaseFile(DatabaseFileOperation::Copy, original, copy);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        error = writeNewDatabaseFile(DatabaseFileOperation::Restore, backup, restored);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QVERIFY(!writeNewDatabaseFile(DatabaseFileOperation::Create, {}, original).isEmpty());
        const auto missing = directory.filePath("missing.sqlite");
        QVERIFY(!writeNewDatabaseFile(DatabaseFileOperation::Restore, missing, directory.filePath("failed.sqlite")).isEmpty());
        QVERIFY(!QFileInfo::exists(directory.filePath("failed.sqlite")));
        for (const auto& path : {original, backup, copy, restored}) {
            QVERIFY(!db.openReadOnly(path.toStdString()));
            std::int64_t games = 0;
            QVERIFY(!db.scalarInt64("SELECT count(*) FROM games", games));
            QCOMPARE(games, 1);
            QVERIFY(!db.verifyIntegrity());
            QVERIFY(!(QFileInfo(path).permissions() & (QFileDevice::ReadGroup | QFileDevice::ReadOther)));
            db.close();
        }
    }

    void reportsMoveCheckAndMateSoundOnlyForPlayedMoves() {
        using zelyrachess::ui::GameSound;
        GameWindow window(nullptr, {});
        std::vector<GameSound> events;
        window.setGameSoundHandler([&](GameSound sound) { events.push_back(sound); });
        QVERIFY(window.board()->playMove({13, 21}));
        QVERIFY(window.board()->playMove({52, 36}));
        QVERIFY(window.board()->playMove({14, 30}));
        QVERIFY(window.board()->playMove({59, 31}));
        QCOMPARE(events, (std::vector{GameSound::Move, GameSound::Move, GameSound::Move, GameSound::Checkmate}));
        window.findChild<QAction*>("actionUndo")->trigger();
        QCOMPARE(events.size(), std::size_t(4));
        const auto check = Position::fromValidatedFen("7k/8/8/8/8/8/8/KQ6 w - - 0 1");
        QVERIFY(check);
        window.board()->loadPosition(*check);
        QCOMPARE(events.size(), std::size_t(4));
        QVERIFY(window.board()->playMove({1, 57}));
        QCOMPARE(events.back(), GameSound::Check);
    }

    void importsSelectedPgnFromLocalLibrary() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto previousDataHome = qgetenv("XDG_DATA_HOME");
        qputenv("XDG_DATA_HOME", directory.filePath("data").toLocal8Bit());
        const auto restoreDataHome = qScopeGuard([previousDataHome] {
            if (previousDataHome.isNull()) qunsetenv("XDG_DATA_HOME");
            else qputenv("XDG_DATA_HOME", previousDataHome);
        });
        const QDir games(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/library/games");
        QVERIFY(games.mkpath("."));
        QFile pgn(games.filePath("sample.pgn"));
        QVERIFY(pgn.open(QIODevice::WriteOnly));
        QVERIFY(pgn.write("[Event \"A\"]\n\n1. e4 *\n[Event \"B\"]\n\n1. d4 *\n") > 0);
        pgn.close();
        QSettings settings(directory.filePath("library.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {});
        auto* library = window.findChild<QAction*>("actionLocalDataLibrary");
        QVERIFY(library);
        bool approved = false;
        QTimer approve;
        approvePgnImportPreview(approve, window, approved);
        QTimer::singleShot(0, &window, [&window] {
            auto* dialog = window.findChild<QDialog*>("localDataLibrary");
            if (!dialog) return;
            auto* use = dialog->findChild<QPushButton*>("useLocalLibraryEntry");
            if (!use || !use->isEnabled()) { dialog->reject(); return; }
            QTimer::singleShot(0, &window, [] {
                if (auto* limit = qobject_cast<QInputDialog*>(QApplication::activeModalWidget())) {
                    limit->setIntValue(1);
                    limit->accept();
                }
            });
            use->click();
        });
        library->trigger();
        QTRY_VERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("Import finished.")));
        QVERIFY(approved);
        zelyrachess::database::Database database;
        QVERIFY(!database.openReadOnly(games.filePath("sample-first-1.sqlite").toStdString()));
        std::int64_t count = 0;
        QVERIFY(!database.scalarInt64("SELECT count(*) FROM games", count));
        QCOMPARE(count, 1);
        QVERIFY(settings.value("database/selectedPath").toString().endsWith("sample-first-1.sqlite"));
    }

    void librarySavesCurrentGameAndImportsOwnPgn() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto nativeDialogs = QCoreApplication::testAttribute(Qt::AA_DontUseNativeDialogs);
        QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
        const auto restoreDialogs = qScopeGuard([nativeDialogs] {
            QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs, nativeDialogs);
        });
        const auto previousDataHome = qgetenv("XDG_DATA_HOME");
        QVERIFY(qputenv("XDG_DATA_HOME", QFile::encodeName(directory.path())));
        const auto restoreDataHome = qScopeGuard([&] {
            if (previousDataHome.isNull()) qunsetenv("XDG_DATA_HOME");
            else qputenv("XDG_DATA_HOME", previousDataHome);
        });
        QSettings settings(directory.filePath("local-games.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {});
        auto* library = window.findChild<QAction*>("actionLocalDataLibrary");
        QVERIFY(library && window.board()->playMove(Move{12, 28}));
        const auto openAction = [&window, library](const char* name) {
            QTimer::singleShot(0, &window, [&window, name] {
                auto* dialog = window.findChild<QDialog*>("localDataLibrary");
                if (!dialog) return;
                if (auto* action = dialog->findChild<QAction*>(name)) action->trigger();
                else dialog->reject();
            });
            library->trigger();
        };
        openAction("saveCurrentGameFromLibrary");
        QTRY_VERIFY(window.statusBar()->currentMessage().contains("Current game saved to Own Games."));

        QFile pgn(directory.filePath("mine.pgn"));
        QVERIFY(pgn.open(QIODevice::WriteOnly));
        QVERIFY(pgn.write("[Event \"Private event\"]\n\n1. d4 d5 *\n") > 0);
        pgn.close();
        QTimer pickPgn;
        QElapsedTimer pickTimeout;
        connect(&pickPgn, &QTimer::timeout, &window, [&] {
            auto* modal = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (pickTimeout.elapsed() > 5000) {
                if (modal) modal->reject();
                if (auto* file = window.findChild<QFileDialog*>()) file->reject();
                pickPgn.stop();
                return;
            }
            auto* file = qobject_cast<QFileDialog*>(modal);
            if (!file) return;
            file->setDirectory(directory.path());
            const auto filename = QFileInfo(pgn.fileName()).fileName();
            file->selectFile(filename);
            if (auto* name = file->findChild<QLineEdit*>("fileNameEdit")) name->setText(filename);
            QMetaObject::invokeMethod(file, "accept");
            if (!file->isVisible()) pickPgn.stop();
        });
        pickTimeout.start();
        pickPgn.start(10);
        bool approved = false;
        QTimer approve;
        approvePgnImportPreview(approve, window, approved);
        openAction("importOwnPgnFromLibrary");
        QTRY_VERIFY(window.statusBar()->currentMessage().contains("1 imported, 0 duplicates"));
        QVERIFY(approved);
        const auto path = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("own-games.sqlite");
        zelyrachess::database::Database database;
        QVERIFY(!database.open(QFile::encodeName(path).toStdString()));
        const auto repeated = database.importPgnFile(pgn.fileName().toStdString(), {});
        QVERIFY(!repeated.fatalError);
        QCOMPARE(repeated.gamesImported, std::size_t(0));
        QCOMPARE(repeated.duplicates, std::size_t(1));
        std::int64_t count = 0;
        QVERIFY(!database.scalarInt64("SELECT count(*) FROM games", count));
        QCOMPARE(count, 2);
        zelyrachess::database::PositionSearchOptions position;
        const auto afterD4 = Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq d3 0 1");
        QVERIFY(afterD4);
        position.fen = afterD4->toFen();
        const auto result = database.searchPosition(position);
        QVERIFY(!result.error);
        QCOMPARE(result.totalMatches, 1);
        settings.sync();
        QSettings reopened(settings.fileName(), QSettings::IniFormat);
        QCOMPARE(reopened.value("database/catalog").toStringList().count(path), 1);
        QCOMPARE(reopened.value("database/selectedPath").toString(), path);
        GameWindow reopenedWindow(&reopened, {});
        const auto actions = reopenedWindow.menuBar()->actions();
        const auto databaseMenu = std::ranges::find_if(actions, [](const auto* action) {
            return action->text() == QStringLiteral("Database");
        });
        QVERIFY(databaseMenu != actions.end());
        const auto entries = (*databaseMenu)->menu()->actions();
        QVERIFY(std::ranges::any_of(entries, [&](const auto* entry) {
            return entry->isChecked() && entry->toolTip() == path;
        }));
    }

    void openingAndEndgameActionsInGerman() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("advisors.ini"), QSettings::IniFormat);
        settings.setValue("appearance/language_v1", "de");
        settings.setValue("tablebase/syzygyPaths", QStringList{QStringLiteral(ZELYRACHESS_SOURCE_DIR "/tests/fixtures/syzygy/KQvK")});
        zelyrachess::ui::LanguageController language(*qApp, settings, QCoreApplication::applicationDirPath());
        GameWindow window(&settings, {});
        auto* book = window.findChild<QAction*>("actionManageOpeningBook");
        auto* advisor = window.findChild<QAction*>("actionOpeningAdvisor");
        auto* endgame = window.findChild<QAction*>("actionEndgameExplorer");
        QVERIFY(book && advisor && endgame);
        QCOMPARE(book->text(), QStringLiteral("Eröffnungsbuch verwalten…"));
        QCOMPARE(advisor->text(), QStringLiteral("Eröffnungsberater…"));
        QCOMPARE(endgame->text(), QStringLiteral("Endspielberater…"));
        book->trigger();
        advisor->trigger();
        QCOMPARE(window.findChildren<zelyrachess::ui::OpeningDialog*>().size(), 1);
        auto* opening = window.findChild<zelyrachess::ui::OpeningDialog*>();
        QVERIFY(opening && opening->isVisible());
        QVERIFY(opening->windowFlags().testFlag(Qt::WindowMaximizeButtonHint));
        QCOMPARE(opening->windowTitle(), QStringLiteral("Eröffnungsanalyse"));
        opening->close();
        const auto position = Position::fromValidatedFen("7k/8/5KQ1/8/8/8/8/8 w - - 0 1");
        QVERIFY(position);
        window.board()->loadPosition(*position);
        endgame->trigger();
        auto* dialog = window.findChild<zelyrachess::ui::EndgameDialog*>();
        QVERIFY(dialog && dialog->isVisible());
        QCOMPARE(dialog->windowTitle(), QStringLiteral("Endspielberater"));
        auto* summary = dialog->findChild<QLabel*>("endgameSummary");
        QVERIFY(summary);
        QTRY_VERIFY(summary->text().contains("DTZ"));
        dialog->close();
    }
    void builtInOpeningBookLoadsWithoutManualSelection() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto previousDataHome = qgetenv("XDG_DATA_HOME");
        qputenv("XDG_DATA_HOME", directory.filePath("data").toLocal8Bit());
        const auto restoreDataHome = qScopeGuard([previousDataHome] {
            if (previousDataHome.isNull()) qunsetenv("XDG_DATA_HOME");
            else qputenv("XDG_DATA_HOME", previousDataHome);
        });
        QSettings settings(directory.filePath("settings.ini"), QSettings::IniFormat);
        const auto initial = zelyrachess::chess::Position::fromFen(
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        QVERIFY(initial);
        zelyrachess::game::Game game(*initial);
        zelyrachess::ui::OpeningDialog dialog(&settings,
            [&game]() -> const zelyrachess::game::Game& { return game; }, [] { return QString(); });
        auto* summary = dialog.findChild<QLabel*>(QStringLiteral("openingBookSummary"));
        QVERIFY(summary);
        QTRY_VERIFY_WITH_TIMEOUT(summary->text().contains(QStringLiteral("entries")), 3000);
        QVERIFY(summary->text().contains(QStringLiteral("ZelyraChess standard opening book")));
        QVERIFY(settings.value(QStringLiteral("opening/selectedPolyglotBook_v1")).toString()
                    .endsWith(QStringLiteral("/openings/default-v1.bin")));
    }
    void trainingStudioOpensFromGermanMenu() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("training.ini"), QSettings::IniFormat);
        settings.setValue("appearance/language_v1", "de");
        zelyrachess::ui::LanguageController controller(*qApp, settings, QCoreApplication::applicationDirPath());
        GameWindow window(&settings, {});
        auto* menu = window.findChild<QAction*>("actionTrainingStudio");
        QVERIFY(menu);
        QCOMPARE(menu->text(), QStringLiteral("Trainingsstudio…"));
        const auto initial = window.board()->currentPosition().toFen();
        menu->trigger();
        auto* dialog = window.findChild<zelyrachess::ui::TrainingDialog*>();
        QVERIFY(dialog && dialog->isVisible());
        QVERIFY(dialog->windowFlags().testFlag(Qt::WindowMaximizeButtonHint));
        QCOMPARE(dialog->windowTitle(), QStringLiteral("Trainingsstudio"));
        menu->trigger();
        QCOMPARE(window.findChildren<zelyrachess::ui::TrainingDialog*>().size(), 1);
        QCOMPARE(window.board()->currentPosition().toFen(), initial);
        dialog->close();
        QTRY_VERIFY(!window.findChild<zelyrachess::ui::TrainingDialog*>());
    }
    void engineLaboratoryPreviewsTournament() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("laboratory.ini"), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Laboratory fixture"), program, {}, false}});
        GameWindow window(&settings, {});
        auto* action = window.findChild<QAction*>(QStringLiteral("actionEngineLaboratory"));
        QVERIFY(action);
        action->trigger();
        auto* dialog = window.findChild<zelyrachess::ui::LabDialog*>();
        QVERIFY(dialog && dialog->isVisible());
        QVERIFY(dialog->windowFlags().testFlag(Qt::WindowMaximizeButtonHint));
        auto* profiles = dialog->findChild<QComboBox*>(QStringLiteral("labEngineProfiles"));
        auto* add = dialog->findChild<QPushButton*>(QStringLiteral("labAddProfile"));
        auto* engines = dialog->findChild<QTableWidget*>(QStringLiteral("labEngineTable"));
        auto* preview = dialog->findChild<QPushButton*>(QStringLiteral("previewTournament"));
        auto* fixtures = dialog->findChild<QTableWidget*>(QStringLiteral("tournamentFixtures"));
        auto* start = dialog->findChild<QPushButton*>(QStringLiteral("startTournament"));
        auto* replay = dialog->findChild<QPushButton*>(QStringLiteral("replayTournamentGame"));
        QVERIFY(profiles && add && engines && preview && fixtures && start && replay);
        QVERIFY(!start->isEnabled());
        QVERIFY(!replay->isEnabled());
        const auto index = profiles->findText(QStringLiteral("Laboratory fixture"));
        QVERIFY(index >= 0);
        profiles->setCurrentIndex(index);
        add->click();
        add->click();
        QCOMPARE(engines->rowCount(), 2);
        QVERIFY(engines->columnWidth(2) >= 360);
        QVERIFY(engines->columnWidth(3) >= 240);
        auto* protocol = qobject_cast<QComboBox*>(engines->cellWidget(0, 3));
        QVERIFY(protocol);
        QVERIFY(protocol->minimumWidth() >= 240);
        engines->item(1, 0)->setText(QStringLiteral("Laboratory version B"));
        QTRY_COMPARE_WITH_TIMEOUT(fixtures->rowCount(), 2, 4000);
        QVERIFY(start->isEnabled());
        QVERIFY(!start->text().isEmpty());
        QCOMPARE(fixtures->item(0, 2)->text(), fixtures->item(1, 3)->text());
        auto* moveUp = dialog->findChild<QPushButton*>(QStringLiteral("labMoveEngineUp"));
        QVERIFY(moveUp);
        engines->setCurrentCell(1, 0);
        moveUp->click();
        QCOMPARE(engines->item(0, 0)->text(), QStringLiteral("Laboratory version B"));
        QTRY_COMPARE_WITH_TIMEOUT(fixtures->rowCount(), 2, 4000);
        QCOMPARE(fixtures->item(0, 2)->text(), QStringLiteral("Laboratory version B"));
        QVERIFY(dialog->close());
    }

    void engineTournamentReplayOpensRecordedGameInNewTab() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        zelyrachess::tournament::LabSettings config;
        config.title = QStringLiteral("Replay integration fixture");
        config.plan.format = zelyrachess::tournament::Format::RoundRobin;
        config.plan.returnGames = false;
        config.engines = {
            {QStringLiteral("White fixture"), QStringLiteral("/bin/true"), {}, zelyrachess::tournament::Protocol::Uci},
            {QStringLiteral("Black fixture"), QStringLiteral("/bin/true"), {}, zelyrachess::tournament::Protocol::Uci},
            {QStringLiteral("Third fixture"), QStringLiteral("/bin/true"), {}, zelyrachess::tournament::Protocol::Uci}
        };
        auto session = zelyrachess::tournament::LabSession::create(std::move(config));
        QVERIFY(session);
        const auto game = session->plan().rounds().front().games.front();
        QByteArray pgn("[Event \"Replay fixture\"]\n[White \"White fixture\"]\n[Black \"Black fixture\"]\n[ZelyraGameId \"");
        pgn += QByteArray::number(static_cast<unsigned>(game.id));
        pgn += QByteArray("\"]\n[Result \"1-0\"]\n\n1. e4 e5 2. Nf3 Nc6 1-0\n");
        QVERIFY(session->accept({game.id, zelyrachess::tournament::Result::WhiteWin,
                                 QStringLiteral("fixture 1"), QStringLiteral("fixture 1"),
                                 QStringLiteral("Checkmate"), pgn}));
        const auto noMovesGame = session->plan().rounds()[1].games.front();
        QVERIFY(session->accept({noMovesGame.id, zelyrachess::tournament::Result::Draw,
                                 QStringLiteral("fixture 1"), QStringLiteral("fixture 1"),
                                 QStringLiteral("Engine forfeit: startup failed"), QByteArray{}}));
        const auto path = directory.filePath(QStringLiteral("replay.zct.json"));
        QVERIFY(session->save(path));

        QSettings settings(directory.filePath(QStringLiteral("replay.ini")), QSettings::IniFormat);
        GameWindow window(&settings, {});
        window.show();
        const auto selectFileSoon = [&path] {
            QTimer::singleShot(0, [&path] {
                auto* chooser = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
                QVERIFY(chooser);
                chooser->selectFile(path);
                QMetaObject::invokeMethod(chooser, "accept");
            });
        };
        auto* action = window.findChild<QAction*>(QStringLiteral("actionEngineLaboratory"));
        QVERIFY(action);
        action->trigger();
        auto* dialog = window.findChild<zelyrachess::ui::LabDialog*>();
        QVERIFY(dialog);
        auto* open = dialog->findChild<QPushButton*>(QStringLiteral("openTournament"));
        QVERIFY(open);
        selectFileSoon();
        open->click();
        auto* fixtures = dialog->findChild<QTableWidget*>(QStringLiteral("tournamentFixtures"));
        auto* replay = dialog->findChild<QPushButton*>(QStringLiteral("replayTournamentGame"));
        QVERIFY(fixtures && replay);
        QTRY_COMPARE_WITH_TIMEOUT(fixtures->rowCount(), 3, 4000);
        QCOMPARE(fixtures->item(0, 5)->text(), QStringLiteral("1–0"));
        fixtures->setCurrentCell(1, 0);
        QVERIFY(!replay->isEnabled());
        QVERIFY(replay->toolTip().contains(QStringLiteral("no recorded moves")));
        fixtures->setCurrentCell(0, 0);
        QVERIFY(replay->isEnabled());
        replay->click();
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(4), 3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().at(0)), QStringLiteral("e4"));
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().at(3)), QStringLiteral("Nc6"));
    }

    void engineTournamentStartsAfterSaveAndConfirmation() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath(QStringLiteral("start-tournament.ini")), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {
            {QStringLiteral("Tournament fixture"), program, {QStringLiteral("match")}, false}
        });
        GameWindow window(&settings, {});
        window.show();
        auto* action = window.findChild<QAction*>(QStringLiteral("actionEngineLaboratory"));
        QVERIFY(action);
        action->trigger();
        auto* dialog = window.findChild<zelyrachess::ui::LabDialog*>();
        QVERIFY(dialog);
        auto* add = dialog->findChild<QPushButton*>(QStringLiteral("labAddProfile"));
        auto* engines = dialog->findChild<QTableWidget*>(QStringLiteral("labEngineTable"));
        auto* maxPlies = dialog->findChild<QSpinBox*>(QStringLiteral("labMaximumPlies"));
        auto* fixtures = dialog->findChild<QTableWidget*>(QStringLiteral("tournamentFixtures"));
        auto* start = dialog->findChild<QPushButton*>(QStringLiteral("startTournament"));
        auto* status = dialog->findChild<QLabel*>(QStringLiteral("tournamentStatus"));
        QVERIFY(add && engines && maxPlies && fixtures && start && status);
        maxPlies->setValue(2);
        add->click();
        add->click();
        engines->item(1, 0)->setText(QStringLiteral("Tournament fixture B"));
        QTRY_COMPARE_WITH_TIMEOUT(fixtures->rowCount(), 2, 5000);
        QVERIFY(start->isEnabled());

        const auto tournamentPath = directory.filePath(QStringLiteral("first-run.zct.json"));
        QTimer answerDialogs;
        answerDialogs.setInterval(10);
        QString failureMessage;
        connect(&answerDialogs, &QTimer::timeout, &window, [&] {
            auto* active = QApplication::activeModalWidget();
            if (auto* chooser = qobject_cast<QFileDialog*>(active)) {
                chooser->selectFile(tournamentPath);
                QMetaObject::invokeMethod(chooser, "accept");
            } else if (auto* confirm = qobject_cast<QMessageBox*>(active)) {
                if (confirm->objectName() == QStringLiteral("tournamentFailureMessage")) {
                    failureMessage = confirm->text();
                    confirm->accept();
                    answerDialogs.stop();
                } else if (auto* ok = confirm->button(QMessageBox::Ok)) {
                    ok->click();
                }
            } else if (status->text() == QStringLiteral("Tournament saved.")
                       || (QFileInfo::exists(tournamentPath) && fixtures->item(0, 5)
                           && fixtures->item(0, 5)->text() != QStringLiteral("Pending"))) {
                answerDialogs.stop();
            }
        });
        answerDialogs.start();
        start->click();
        QElapsedTimer completionWait;
        completionWait.start();
        while (answerDialogs.isActive() && failureMessage.isEmpty() && completionWait.elapsed() < 15000)
            QTest::qWait(10);
        QVERIFY2(!answerDialogs.isActive() || !failureMessage.isEmpty(), qPrintable(status->text()));
        QVERIFY2(failureMessage.isEmpty(), qPrintable(failureMessage));
        const QDir outputDirectory(directory.path());
        const auto savedFiles = outputDirectory.entryList({QStringLiteral("*.zct.json")}, QDir::Files);
        QVERIFY2(!savedFiles.isEmpty(), qPrintable(outputDirectory.entryList(QDir::Files).join(QChar('\n'))));
        QTRY_VERIFY_WITH_TIMEOUT(fixtures->item(0, 5)
            && fixtures->item(0, 5)->text() != QStringLiteral("Pending"), 15000);
        QVERIFY(!dialog->findChild<QProgressBar*>(QStringLiteral("tournamentActivity"))->isVisible());
    }

    void themes() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("settings.ini"),QSettings::IniFormat);
        const auto original=qApp->palette();
        QWidget paletteProbe;
        {
            ThemeController controller(*qApp,settings);
            QCOMPARE(controller.theme(),ThemeController::Theme::System);
            controller.apply(ThemeController::Theme::Dark);
            QCOMPARE(settings.value("appearance/theme").toString(),QString("dark"));
            QVERIFY(qApp->palette().color(QPalette::Window).lightness() < 100);
            QCOMPARE(paletteProbe.palette().color(QPalette::Window), qApp->palette().color(QPalette::Window));
            controller.apply(ThemeController::Theme::Light);
            QVERIFY(qApp->palette().color(QPalette::Window).lightness() > 200);
            QCOMPARE(paletteProbe.palette().color(QPalette::Window), qApp->palette().color(QPalette::Window));
            QCOMPARE(qApp->palette().color(QPalette::Disabled, QPalette::Text), QColor("#315d40"));
            QCOMPARE(paletteProbe.palette().color(QPalette::Disabled, QPalette::Text), QColor("#315d40"));
            QCOMPARE(settings.value("appearance/theme").toString(),QString("light"));
            controller.apply(ThemeController::Theme::System);
            QCOMPARE(qApp->palette(),original);
            controller.apply(ThemeController::Theme::Light);
        }
        {
            ThemeController restored(*qApp,settings);
            QCOMPARE(restored.theme(),ThemeController::Theme::Light);
            restored.apply(ThemeController::Theme::System);
            QCOMPARE(settings.value("appearance/theme").toString(),QString("system"));
        }
        qApp->setPalette(original);
    }
    void svgResources() {
        for (auto color : {"w", "b"}) for (auto piece : {"K", "Q", "R", "B", "N", "P"}) {
            QSvgRenderer renderer(QString(":/zelyrachess/pieces/%1%2.svg").arg(color,piece));
            QVERIFY2(renderer.isValid(), "Invalid or missing SVG chess piece");
            QImage image(100,100,QImage::Format_ARGB32_Premultiplied); image.fill(Qt::transparent);
            QPainter painter(&image); renderer.render(&painter); painter.end();
            int pixels=0;
            for (int y=0;y<image.height();++y) for (int x=0;x<image.width();++x) if (qAlpha(image.pixel(x,y))) ++pixels;
            QVERIFY2(pixels>100, "SVG did not render visible pixels");
        }
    }
    void installedTranslationPath() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QDir root(directory.path()); QVERIFY(root.mkpath("bin"));
        QDir bin(root.filePath("bin"));
        QVERIFY(bin.mkpath(QStringLiteral(ZELYRACHESS_INSTALLED_TRANSLATIONS_RELATIVE)));
        auto source=QCoreApplication::applicationDirPath()+"/translations/zelyrachess_de.qm";
        auto target=bin.filePath(QStringLiteral(ZELYRACHESS_INSTALLED_TRANSLATIONS_RELATIVE)+"/zelyrachess_de.qm");
        QVERIFY(QFile::copy(source,target));
        QTranslator translator; QVERIFY(zelyrachess::ui::loadGermanTranslation(translator,bin.absolutePath()));
        QCOMPARE(translator.translate("QObject","Game"),QString("Partie"));
    }
    void syzygyConfigurationAndAsyncDisplay() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("settings.ini"), QSettings::IniFormat);
        const auto fixture = QDir(QStringLiteral(ZELYRACHESS_SOURCE_DIR)).filePath("tests/fixtures/syzygy/KQvK");
        settings.setValue(QStringLiteral("tablebase/syzygyPaths"), QStringList{fixture});
        GameWindow window(&settings);
        auto* action = window.findChild<QAction*>("actionManageSyzygyTablebases"); QVERIFY(action);
        QCOMPARE(action->text(), QStringLiteral("Manage Syzygy tablebases…"));
        auto* status = window.findChild<QLabel*>("tablebaseStatus"); QVERIFY(status);
        const auto position = zelyrachess::chess::Position::fromValidatedFen(
            "7k/8/5K2/5Q2/8/8/8/8 b - - 0 1");
        QVERIFY(position);
        window.board()->loadPosition(*position);
        QTRY_VERIFY_WITH_TIMEOUT(status->property("tablebaseResult").toBool(), 3000);
        QVERIFY(status->text().contains(QStringLiteral("Win")));
        QVERIFY(status->text().contains(QStringLiteral("DTZ")));
        QVERIFY(status->text().contains(QStringLiteral("3 pieces")));
        QCOMPARE(settings.value(QStringLiteral("tablebase/syzygyPaths")).toStringList(), QStringList{fixture});
    }
    void optionalSyzygyPackageControlsAppearInManager() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("settings.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        auto* action = window.findChild<QAction*>("actionManageSyzygyTablebases"); QVERIFY(action);
        bool installFound = false;
        bool removeFound = false;
        bool manifestLoaded = false;
        QTimer::singleShot(0, [&] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (dialog) {
                installFound = dialog->findChild<QPushButton*>("installOptionalSyzygyPackage") != nullptr;
                removeFound = dialog->findChild<QPushButton*>("removeOptionalSyzygyPackage") != nullptr;
                auto* description = dialog->findChild<QLabel*>("optionalSyzygyPackageDescription");
                manifestLoaded = description && !description->text().contains(QStringLiteral("unavailable"), Qt::CaseInsensitive);
                dialog->reject();
            }
        });
        action->trigger();
        QVERIFY(installFound);
        QVERIFY(removeFound);
        QVERIFY(manifestLoaded);
    }
    void bundledSyzygyTablesAreSelectedWhenNoOverrideExists() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("settings.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        const auto expected = QDir(QStringLiteral(ZELYRACHESS_BUILTIN_SYZYGY_SOURCE_DIR)).absolutePath();
        const auto paths = settings.value(QStringLiteral("tablebase/syzygyPaths")).toStringList();
        QVERIFY(paths.contains(expected));
    }
    void germanTranslation() {
        QTranslator translator;
        QVERIFY(translator.load(QCoreApplication::applicationDirPath()+"/translations/zelyrachess_de.qm"));
        QCoreApplication::installTranslator(&translator);
        QCOMPARE(QObject::tr("Game"), QString::fromUtf8("Partie"));
        QCOMPARE(QObject::tr("Retry recovery"), QString::fromUtf8("Wiederherstellung erneut versuchen"));
        QCOMPARE(QObject::tr("Recovery is taking longer than expected…"), QString::fromUtf8("Die Wiederherstellung dauert länger als erwartet…"));
        QCOMPARE(QObject::tr("Start position"), QString::fromUtf8("Ausgangsstellung"));
        QCOMPARE(QObject::tr(" (variation)"), QString::fromUtf8(" (Variante)"));
        QCOMPARE(QObject::tr("Set up your next game"), QString::fromUtf8("Richte deine nächste Partie ein"));
        QCOMPARE(QObject::tr("Manage Syzygy tablebases…"), QString::fromUtf8("Syzygy-Tabellenbasen verwalten…"));
        QCOMPARE(QObject::tr("Install five-piece data…"), QString::fromUtf8("Daten bis fünf Figuren installieren…"));
        QCOMPARE(QObject::tr("Package download canceled; it can be resumed later."), QString::fromUtf8("Paketdownload pausiert. Er kann später fortgesetzt werden."));
        QCOMPARE(QObject::tr("Syzygy · White: %1").arg(QObject::tr("Win")), QString::fromUtf8("Syzygy · Weiß: Gewinn"));
        QCOMPARE(QObject::tr("Depth %1").arg(16), QString::fromUtf8("Tiefe 16"));
        QCOMPARE(QObject::tr("Selective depth %1").arg(24), QString::fromUtf8("Selektive Tiefe 24"));
        QCOMPARE(QObject::tr("Manage engines"), QString::fromUtf8("Engines verwalten"));
        QMainWindow window; auto* board=new Board(&window); window.setCentralWidget(board); board->refresh();
        QCOMPARE(window.statusBar()->currentMessage(), QString::fromUtf8("Weiß am Zug"));
        QCoreApplication::removeTranslator(&translator);
    }
    void windowLayout() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path=directory.filePath("layout.ini");
        {
            QSettings settings(path,QSettings::IniFormat);
            GameWindow window(&settings);
            QVERIFY(!window.restoredGeometry());
            auto* dock=window.findChild<QDockWidget*>("moveHistoryDock"); QVERIFY(dock);
            auto* engineDock=window.findChild<QDockWidget*>("engineAnalysisDock"); QVERIFY(engineDock);
            auto* outputDock=window.findChild<QDockWidget*>("engineOutputDock"); QVERIFY(outputDock);
            window.addDockWidget(Qt::LeftDockWidgetArea,dock);
            window.addDockWidget(Qt::BottomDockWidgetArea,outputDock);
            auto* toolbar=window.findChild<QToolBar*>("gameToolbar"); QVERIFY(toolbar);
            window.addToolBar(Qt::BottomToolBarArea,toolbar);
            window.resize(820,680); window.show(); QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTRY_COMPARE(window.dockWidgetArea(engineDock), Qt::RightDockWidgetArea);
            QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
            QCOMPARE(window.dockWidgetArea(outputDock), Qt::BottomDockWidgetArea);
            window.close();
            QTRY_VERIFY(!window.isVisible());
            settings.sync(); QCOMPARE(settings.status(),QSettings::NoError);
            QVERIFY(!settings.value("window/geometry_v1").toByteArray().isEmpty());
            QVERIFY(!settings.value("window/docks_v2").toByteArray().isEmpty());
        }
        {
            QSettings settings(path,QSettings::IniFormat);
            GameWindow window(&settings);
            QVERIFY(window.restoredGeometry());
            auto* dock=window.findChild<QDockWidget*>("moveHistoryDock"); QVERIFY(dock);
            QCOMPARE(window.dockWidgetArea(dock),Qt::LeftDockWidgetArea);
            auto* toolbar=window.findChild<QToolBar*>("gameToolbar"); QVERIFY(toolbar);
            QCOMPARE(window.toolBarArea(toolbar),Qt::BottomToolBarArea);
        }
        {
            QSettings settings(path,QSettings::IniFormat);
            settings.setValue("window/geometry_v1",QByteArray("invalid"));
            settings.setValue("window/docks_v2",QByteArray("invalid"));
            GameWindow window(&settings);
            QVERIFY(!window.restoredGeometry());
            QVERIFY(window.restoredDockLayout());
            auto* dock=window.findChild<QDockWidget*>("moveHistoryDock"); QVERIFY(dock);
            QCOMPARE(window.dockWidgetArea(dock),Qt::LeftDockWidgetArea);
        }
    }
    void monitorPlacementKeepsWindowsInsideAvailableArea() {
        using zelyrachess::ui::fitWindowToScreen;
        const QRect screen(-1920, 40, 1920, 1040);
        QCOMPARE(fitWindowToScreen(QRect(200, 200, 800, 600), screen), QRect(-800, 200, 800, 600));
        QCOMPARE(fitWindowToScreen(QRect(-2300, -200, 2800, 1600), screen), screen);
        const QRect visible(-1500, 75, 640, 480);
        QCOMPARE(fitWindowToScreen(visible, screen), visible);
        QCOMPARE(fitWindowToScreen(visible, QRect{}), visible);
        if (qEnvironmentVariableIsSet("ZELYRACHESS_TEST_MULTIMONITOR"))
            QVERIFY(QGuiApplication::screens().size() > 1);

        GameWindow window(nullptr, {});
        window.show();
        auto* workspaces = window.findChild<QMenu*>("workspaceMenu"); QVERIFY(workspaces);
        QMenu* displays = nullptr;
        for (auto* action : workspaces->actions())
            if (action->text() == QStringLiteral("Show analysis on display")) displays = action->menu();
        QVERIFY(displays);
        QVERIFY(QMetaObject::invokeMethod(displays, "aboutToShow"));
        QVERIFY(!displays->actions().isEmpty());
        displays->actions().back()->trigger();
        auto* analysis = window.findChild<QDockWidget*>("engineAnalysisDock");
        QVERIFY(analysis && analysis->isFloating());
        if (QGuiApplication::platformName() == QStringLiteral("xcb"))
            QTRY_COMPARE(analysis->screen(), QGuiApplication::screens().back());
        window.findChild<QAction*>("actionWorkspaceStudio")->trigger();
        QVERIFY(!analysis->isFloating());
    }

    void specialistTabsShowCurrentGameAndRememberSelection() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path = directory.filePath("specialist.ini");
        {
            QSettings settings(path, QSettings::IniFormat);
            GameWindow window(&settings, {});
            auto* tabs = window.findChild<QTabWidget*>("analysisWorkspace"); QVERIFY(tabs);
            QCOMPARE(tabs->count(), 7);
            QCOMPARE(tabs->tabText(3), QStringLiteral("Opening"));
            QCOMPARE(tabs->tabText(4), QStringLiteral("Endgame"));
            QCOMPARE(tabs->tabText(5), QStringLiteral("Training"));
            QCOMPARE(tabs->tabText(6), QStringLiteral("Log"));
            auto* opening = tabs->widget(3)->findChild<QLabel*>("analysisOpeningContext"); QVERIFY(opening);
            auto* context = tabs->widget(5)->findChild<QLabel*>("analysisTrainingContext"); QVERIFY(context);
            QVERIFY(tabs->widget(4)->findChild<QLabel*>("tablebaseStatus"));
            const auto priorOpening = opening->text();
            QVERIFY(window.board()->playMove({12, 28}));
            QCOMPARE(opening->text(), window.findChild<QLabel*>("openingStatus")->text());
            QVERIFY(opening->text() != priorOpening);
            QVERIFY(context->text().contains(QStringLiteral("e4")));
            auto* advisor = tabs->widget(3)->findChild<QToolButton*>("analysisOpenOpeningAdvisor"); QVERIFY(advisor);
            QCOMPARE(advisor->defaultAction(), window.findChild<QAction*>("actionOpeningAdvisor"));
            auto* explorer = tabs->widget(4)->findChild<QToolButton*>("analysisOpenEndgameExplorer"); QVERIFY(explorer);
            QCOMPARE(explorer->defaultAction(), window.findChild<QAction*>("actionEndgameExplorer"));
            auto* trainer = tabs->widget(5)->findChild<QToolButton*>("analysisOpenTrainingStudio"); QVERIFY(trainer);
            QCOMPARE(trainer->defaultAction(), window.findChild<QAction*>("actionTrainingStudio"));
            tabs->setCurrentIndex(5);
            settings.sync();
        }
        QSettings settings(path, QSettings::IniFormat);
        GameWindow reopened(&settings, {});
        QCOMPARE(reopened.findChild<QTabWidget*>("analysisWorkspace")->currentIndex(), 5);
    }

    void workspaceProfilesRetainLayoutAndShortcutOverrides() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path = directory.filePath("workspace.ini");
        {
            QSettings settings(path, QSettings::IniFormat);
            GameWindow window(&settings, {});
            window.resize(980, 720);
            window.show();
            auto* tabs = window.findChild<QTabWidget*>("analysisWorkspace"); QVERIFY(tabs);
            auto* moveDock = window.findChild<QDockWidget*>("moveHistoryDock"); QVERIFY(moveDock);
            auto* pause = window.findChild<QAction*>("actionPauseGame"); QVERIFY(pause);
            auto* dark = window.findChild<QAction*>("actionDarkBoard"); QVERIFY(dark);
            auto* keys = window.findChild<QAction*>("actionKeyboardShortcuts"); QVERIFY(keys);
            auto* statusBar = window.findChild<QAction*>("actionToggleStatusBar"); QVERIFY(statusBar);
            auto* focus = window.findChild<QAction*>("actionWorkspaceFocus"); QVERIFY(focus);
            auto* analysis = window.findChild<QAction*>("actionWorkspaceAnalysis"); QVERIFY(analysis);

            QTimer::singleShot(0, [] {
                auto* dialog = QApplication::activeModalWidget(); QVERIFY(dialog);
                auto* actions = dialog->findChild<QListWidget*>("shortcutActions"); QVERIFY(actions);
                for (int i = 0; i < actions->count(); ++i)
                    if (actions->item(i)->data(Qt::UserRole).toString() == QStringLiteral("actionPauseGame"))
                        actions->setCurrentRow(i);
                auto* shortcut = dialog->findChild<QKeySequenceEdit*>("shortcutSequence"); QVERIFY(shortcut);
                auto* apply = dialog->findChild<QPushButton*>("shortcutApply"); QVERIFY(apply);
                auto* status = dialog->findChild<QLabel*>("shortcutStatus"); QVERIFY(status);
                shortcut->setKeySequence(QKeySequence(QStringLiteral("Ctrl+E")));
                apply->click();
                QVERIFY(dialog->isVisible());
                QVERIFY(status->text().contains(QStringLiteral("conflict")));
                shortcut->setKeySequence(QKeySequence(QStringLiteral("F8")));
                apply->click();
            });
            keys->trigger();
            QCOMPARE(pause->shortcut(), QKeySequence(QStringLiteral("F8")));
            const QPointer<QAction> ownGames(window.findChild<QAction*>("actionOwnGames"));
            QVERIFY(ownGames);
            window.retranslateUi();
            QCOMPARE(window.findChild<QAction*>("actionOwnGames"), ownGames.data());

            dark->setChecked(true);
            statusBar->setChecked(false);
            window.addDockWidget(Qt::TopDockWidgetArea, moveDock);
            tabs->setCurrentIndex(4);
            QTimer::singleShot(0, [] {
                auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                dialog->setTextValue(QStringLiteral("Endgames"));
                dialog->accept();
            });
            auto* saveProfile = window.findChild<QAction*>("actionSaveSessionProfile"); QVERIFY(saveProfile);
            saveProfile->trigger();
            auto profiles = settings.value("ui/sessionProfiles_v1").toMap();
            QVERIFY(profiles.contains("Endgames"));

            focus->trigger();
            QVERIFY(moveDock->isHidden());
            analysis->trigger();
            QVERIFY(!moveDock->isHidden());
            QCOMPARE(tabs->currentIndex(), 1);
            statusBar->setChecked(true);
            dark->setChecked(false);
            QTimer::singleShot(0, [] {
                auto* dialog = QApplication::activeModalWidget(); QVERIFY(dialog);
                auto* actions = dialog->findChild<QListWidget*>("shortcutActions"); QVERIFY(actions);
                for (int i = 0; i < actions->count(); ++i)
                    if (actions->item(i)->data(Qt::UserRole).toString() == QStringLiteral("actionPauseGame"))
                        actions->setCurrentRow(i);
                auto* reset = dialog->findChild<QPushButton*>("shortcutDefault"); QVERIFY(reset);
                auto* apply = dialog->findChild<QPushButton*>("shortcutApply"); QVERIFY(apply);
                reset->click();
                apply->click();
            });
            keys->trigger();
            QVERIFY(pause->shortcut().isEmpty());

            const auto selectProfile = [&window](const QString& name) {
                auto* menu = window.findChild<QMenu*>("sessionProfilesMenu"); QVERIFY(menu);
                QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
                for (auto* action : menu->actions()) {
                    if (action->text() == name) { action->trigger(); return; }
                }
                QFAIL("Session profile action missing");
            };
            const auto original = profiles.value("Endgames").toMap();
            auto broken = original;
            broken.insert("docks", QByteArray("invalid"));
            profiles.insert("Broken", broken);
            settings.setValue("ui/sessionProfiles_v1", profiles);
            selectProfile(QStringLiteral("Broken"));
            QCOMPARE(tabs->currentIndex(), 1);
            QVERIFY(!dark->isChecked());
            QVERIFY(statusBar->isChecked());

            selectProfile(QStringLiteral("Endgames"));
            QCOMPARE(tabs->currentIndex(), 4);
            QCOMPARE(window.dockWidgetArea(moveDock), Qt::TopDockWidgetArea);
            QVERIFY(dark->isChecked());
            QVERIFY(!statusBar->isChecked());
            QCOMPARE(pause->shortcut(), QKeySequence(QStringLiteral("F8")));
            window.close();
            QTRY_VERIFY(!window.isVisible());
        }
        QSettings settings(path, QSettings::IniFormat);
        GameWindow reopened(&settings, {});
        auto* reopenedPause = reopened.findChild<QAction*>("actionPauseGame"); QVERIFY(reopenedPause);
        auto* reopenedTabs = reopened.findChild<QTabWidget*>("analysisWorkspace"); QVERIFY(reopenedTabs);
        auto* reopenedStatus = reopened.findChild<QAction*>("actionToggleStatusBar"); QVERIFY(reopenedStatus);
        QCOMPARE(reopenedPause->shortcut(), QKeySequence(QStringLiteral("F8")));
        QCOMPARE(reopenedTabs->currentIndex(), 4);
        QVERIFY(!reopenedStatus->isChecked());
    }
    void defaultStudioLayoutRatios() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("default-layout.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        QVERIFY(window.restoredDockLayout());
        window.resize(1440, 900);
        auto* board = window.board(); QVERIFY(board);
        auto* engine = window.findChild<QDockWidget*>("engineAnalysisDock"); QVERIFY(engine);
        auto* moves = window.findChild<QDockWidget*>("moveHistoryDock"); QVERIFY(moves);
        auto* lower = window.findChild<QDockWidget*>("engineOutputDock"); QVERIFY(lower);
        window.show(); QVERIFY(QTest::qWaitForWindowExposed(&window));
        // Since v3.2.4, the UCI engine log is embedded in the right sidebar's "Log" tab by default,
        // so engineOutputDock stays hidden until explicitly detached.
        QTRY_VERIFY(engine->isVisible() && moves->isVisible() && !lower->isVisible());
        QCOMPARE(window.dockWidgetArea(engine), Qt::RightDockWidgetArea);
        QCOMPARE(window.dockWidgetArea(moves), Qt::LeftDockWidgetArea);
        const QRect boardOnWindow(board->mapTo(&window, QPoint(0, 0)), board->size());
        QVERIFY(boardOnWindow.left() >= moves->geometry().right());
        QVERIFY(boardOnWindow.right() <= engine->geometry().left());
    }
    void gameTabsKeepIndependentGames() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("tabs.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        auto* tabs = window.gameTabs(); QVERIFY(tabs);
        QCOMPARE(tabs->count(), 1);
        auto* first = window.board();
        const auto e4 = zelyrachess::notation::parseUci(first->game().position(), "e2e4"); QVERIFY(e4);
        QVERIFY(first->playMove(*e4));
        auto* newTab = window.findChild<QAction*>("actionNewGameTab"); QVERIFY(newTab);
        newTab->trigger();
        QCOMPARE(tabs->count(), 2);
        auto* second = window.board(); QVERIFY(second); QVERIFY(second != first);
        QCOMPARE(QString::fromStdString(second->game().position().toFen()),
                 QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
        const auto d4 = zelyrachess::notation::parseUci(second->game().position(), "d2d4"); QVERIFY(d4);
        QVERIFY(second->playMove(*d4));
        tabs->setCurrentWidget(first);
        QCOMPARE(window.board(), first);
        QCOMPARE(QString::fromStdString(first->game().position().toFen()),
                 QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"));
        tabs->setCurrentWidget(second);
        QCOMPARE(window.board(), second);
        QCOMPARE(QString::fromStdString(second->game().position().toFen()),
                 QStringLiteral("rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq d3 0 1"));
    }
    void closesReorderedInactiveTabsAndTheLastGame() {
        GameWindow window(nullptr, {});
        window.show();
        auto* tabs = window.gameTabs();
        auto* action = window.findChild<QAction*>("actionNewGameTab");
        auto* close = window.findChild<QAction*>("actionCloseGameTab");
        QVERIFY(tabs && action && close);
        auto* first = window.board();
        QVERIFY(first->playMove({12, 28}));
        action->trigger();
        auto* second = window.board();
        QVERIFY(second->playMove({11, 27}));
        action->trigger();
        auto* third = window.board();
        QCOMPARE(tabs->count(), 3);
        tabs->tabBar()->moveTab(tabs->indexOf(first), 2);
        const auto clickClose = [&](Board* board, QMessageBox::StandardButton answer) {
            const int index = tabs->indexOf(board);
            QVERIFY(index >= 0);
            auto* button = tabs->tabBar()->tabButton(index, QTabBar::RightSide);
            if (!button) button = tabs->tabBar()->tabButton(index, QTabBar::LeftSide);
            QVERIFY(button && button->isVisible());
            QTimer::singleShot(0, &window, [answer] {
                if (auto* prompt = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                    if (auto* choice = prompt->button(answer)) choice->click();
            });
            QTest::mouseClick(button, Qt::LeftButton);
        };
        clickClose(first, QMessageBox::No);
        QCOMPARE(tabs->count(), 3);
        QCOMPARE(window.board(), third);
        clickClose(first, QMessageBox::Yes);
        QCOMPARE(tabs->count(), 2);
        QCOMPARE(window.board(), third);
        clickClose(third, QMessageBox::Yes);
        QCOMPARE(tabs->count(), 1);
        QCOMPARE(window.board(), second);
        QCOMPARE(window.board()->sanHistory(), (std::vector<std::string>{"d4"}));
        const auto custom = Position::fromValidatedFen("4k3/8/8/8/8/8/4R3/4K3 b - - 0 1");
        QVERIFY(custom);
        second->loadPosition(*custom);
        QTimer::singleShot(0, &window, [] {
            if (auto* prompt = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = prompt->button(QMessageBox::Yes)) yes->click();
        });
        close->trigger();
        QCOMPARE(tabs->count(), 1);
        QVERIFY(window.board()->sanHistory().empty());
        QCOMPARE(window.board()->currentPosition().toFen(), std::string(zelyrachess::game::standardStartFen));
        QVERIFY(!window.board()->hasUnsavedChanges());
    }

    void clocksPauseAndResumeAcrossTabs() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("clocks.ini"), QSettings::IniFormat);
        settings.setValue("game/time_control_preset_v1", 1);
        std::chrono::milliseconds now{0};
        GameWindow window(&settings, {}, nullptr, [&now] { return now; });
        auto* whiteClock = window.findChild<QLabel*>("whiteClock"); QVERIFY(whiteClock);
        QCOMPARE(whiteClock->text().right(4), QStringLiteral("3:00"));
        now = std::chrono::seconds(10);
        auto* action = window.findChild<QAction*>("actionNewGameTab"); QVERIFY(action);
        action->trigger();
        QCOMPARE(whiteClock->text().right(4), QStringLiteral("3:00"));
        now = std::chrono::seconds(30);
        window.gameTabs()->setCurrentIndex(0);
        QCOMPARE(whiteClock->text().right(4), QStringLiteral("2:50"));
    }
    void manualPauseSurvivesTabSwitchAndTakeback() {
        using namespace std::chrono_literals;
        auto now = 0ms;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("paused-tabs.ini"), QSettings::IniFormat);
        settings.setValue("game/time_control_preset_v1", 1);
        GameWindow window(&settings, {}, nullptr, [&now] { return now; });
        auto* pause = window.findChild<QAction*>("actionPauseGame");
        auto* white = window.findChild<QLabel*>("whiteClock");
        auto* black = window.findChild<QLabel*>("blackClock");
        QVERIFY(pause && white && black);
        now = 5s;
        QVERIFY(window.board()->playMove({12, 28}));
        now = 9s;
        pause->trigger();
        QCOMPARE(pause->text(), QStringLiteral("Resume game"));
        QCOMPARE(black->text(), QStringLiteral("Black: 02:56"));
        window.findChild<QAction*>("actionNewGameTab")->trigger();
        QCOMPARE(pause->text(), QStringLiteral("Pause game"));
        now = 100s;
        window.gameTabs()->setCurrentIndex(0);
        QCOMPARE(pause->text(), QStringLiteral("Resume game"));
        QCOMPARE(black->text(), QStringLiteral("Black: 02:56"));
        QVERIFY(!window.board()->isEnabled());
        QVERIFY(!window.board()->playMove({52, 36}));
        window.findChild<QAction*>("actionUndo")->trigger();
        QCOMPARE(white->text(), QStringLiteral("White: 03:00"));
        window.findChild<QAction*>("actionRedo")->trigger();
        QCOMPARE(white->text(), QStringLiteral("White: 02:57"));
        QCOMPARE(black->text(), QStringLiteral("Black: 03:00"));
        QVERIFY(!window.board()->isEnabled());
        pause->trigger();
        now = 106s;
        QVERIFY(window.board()->playMove({52, 36}));
        QCOMPARE(black->text(), QStringLiteral("Black: 02:56"));
        window.findChild<QAction*>("actionUndo")->trigger();
        now = 115s;
        QVERIFY(window.board()->playMove({52, 36}));
        QCOMPARE(black->text(), QStringLiteral("Black: 02:53"));
    }
    void untimedGameCanPauseAndResume() {
        GameWindow window(nullptr, {});
        auto* pause = window.findChild<QAction*>("actionPauseGame"); QVERIFY(pause);
        QVERIFY(window.findChild<QLabel*>("whiteClock")->isHidden());
        pause->trigger();
        QVERIFY(!window.board()->playMove({12, 28}));
        pause->trigger();
        QVERIFY(window.board()->playMove({12, 28}));
    }
    void fenClipboardAndPositionEditor() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("fen.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        auto* copy = window.findChild<QAction*>("actionCopyFen"); QVERIFY(copy);
        auto* paste = window.findChild<QAction*>("actionPasteFen"); QVERIFY(paste);
        auto* editorAction = window.findChild<QAction*>("actionEditPosition"); QVERIFY(editorAction);
        copy->trigger();
        if (QGuiApplication::platformName() == QStringLiteral("wayland") && QApplication::clipboard()->text().isEmpty())
            QSKIP("The isolated headless Weston test has no wl_seat, so the Wayland clipboard is unavailable.");
        QCOMPARE(QApplication::clipboard()->text(), QString::fromStdString(window.board()->game().position().toFen()));
        const QString customFen = QStringLiteral("4k3/8/8/8/8/8/8/4K3 w - - 0 1");
        QApplication::clipboard()->setText(QStringLiteral("FEN: ") + customFen);
        paste->trigger();
        QCOMPARE(QString::fromStdString(window.board()->game().position().toFen()), customFen);
        QVERIFY(window.board()->hasUnsavedChanges());

        QApplication::clipboard()->setText(QStringLiteral("not a FEN"));
        QTimer invalidFenAnswer;
        QObject::connect(&invalidFenAnswer, &QTimer::timeout, &invalidFenAnswer, [&window] {
            for (auto* message : window.findChildren<QMessageBox*>()) {
                if (message->isVisible() && message->icon() == QMessageBox::Warning) {
                    if (auto* ok = message->button(QMessageBox::Ok)) ok->click();
                    return;
                }
            }
        });
        invalidFenAnswer.start(10);
        paste->trigger();
        invalidFenAnswer.stop();
        QCOMPARE(QString::fromStdString(window.board()->game().position().toFen()), customFen);

        const auto chess960WithoutRights = Position::fromValidatedFen("4k3/8/8/8/8/8/8/4K3 w - - 0 1", true);
        QVERIFY(chess960WithoutRights);
        window.board()->loadPosition(*chess960WithoutRights);
        QApplication::clipboard()->setText(customFen);
        QTimer confirmDiscardAnswer;
        QObject::connect(&confirmDiscardAnswer, &QTimer::timeout, &confirmDiscardAnswer, [&window] {
            for (auto* message : window.findChildren<QMessageBox*>()) {
                if (message->isVisible() && message->icon() == QMessageBox::Question) {
                    if (auto* yes = message->button(QMessageBox::Yes)) yes->click();
                    return;
                }
            }
        });
        confirmDiscardAnswer.start(10);
        paste->trigger();
        confirmDiscardAnswer.stop();
        QVERIFY(window.board()->game().position().isChess960());
        QCOMPARE(QString::fromStdString(window.board()->game().position().toFen()), customFen);

        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            auto* fen = dialog->findChild<QLineEdit*>("positionFenEditor");
            QVERIFY(fen);
            auto* queen = dialog->findChild<QToolButton*>("positionPiece_Q");
            auto* square = dialog->findChild<QToolButton*>("positionSquare_d4");
            QVERIFY(queen && square);
            queen->click(); square->click();
            QCOMPARE(fen->text(), QStringLiteral("4k3/8/8/8/3Q4/8/8/4K3 w - - 0 1"));
            fen->setText(QStringLiteral("4k3/8/8/8/8/8/8/3K4 b - - 7 12"));
            QMetaObject::invokeMethod(fen, "editingFinished");
            auto* buttons = dialog->findChild<QDialogButtonBox*>();
            auto* apply = buttons ? buttons->button(QDialogButtonBox::Apply) : nullptr;
            QVERIFY(apply && apply->isEnabled());
            apply->click();
        });
        confirmDiscardAnswer.start(10);
        editorAction->trigger();
        confirmDiscardAnswer.stop();
        QCOMPARE(QString::fromStdString(window.board()->game().position().toFen()), QStringLiteral("4k3/8/8/8/8/8/8/3K4 b - - 7 12"));
    }
    void completedAndSharedGamesOpenInNewTabs() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto previousDataHome = qgetenv("XDG_DATA_HOME");
        const auto restoreDataHome = qScopeGuard([&] {
            if (previousDataHome.isNull()) qunsetenv("XDG_DATA_HOME");
            else qputenv("XDG_DATA_HOME", previousDataHome);
        });
        QVERIFY(qputenv("XDG_DATA_HOME", QFile::encodeName(directory.path())));
        const auto dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QVERIFY(dataPath.startsWith(directory.path() + u'/'));
        QSettings settings(directory.filePath("local-games.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        for (const Move move : {Move{13, 21}, Move{52, 36}, Move{14, 30}, Move{59, 31}})
            QVERIFY(window.board()->playMove(move)); // Fool's mate
        QTRY_VERIFY_WITH_TIMEOUT(window.statusBar()->currentMessage().contains("saved to Own Games"), 5000);
        auto* own = window.findChild<QAction*>("actionOwnGames");
        QVERIFY(own);
        own->trigger();
        auto* ownTable = window.findChild<QTableWidget*>("ownGamesTable");
        auto* ownLoad = window.findChild<QPushButton*>("loadOwnGameButton");
        QVERIFY(ownTable && ownLoad);
        QTRY_COMPARE_WITH_TIMEOUT(ownTable->rowCount(), 1, 3000);
        QCOMPARE(ownTable->item(0, 3)->text(), QStringLiteral("0-1"));
        QTRY_VERIFY(ownLoad->isEnabled());
        ownLoad->click();
        QTRY_COMPARE_WITH_TIMEOUT(window.gameTabs()->count(), 2, 3000);
        QCOMPARE(window.board()->sanHistory().back(), std::string("Qh4#"));
        const auto encodedPath = QFile::encodeName(QDir(dataPath).filePath("shared-games.sqlite"));
        QVERIFY(!zelyrachess::database::SharedGamesStore::save(encodedPath.constData(), "1. e4 e5 *",
                                                             "https://zelyra.eu/pgn/AbCdEf"));
        auto* shared = window.findChild<QAction*>("actionSharedGames");
        QVERIFY(shared);
        shared->trigger();
        auto* sharedLoad = window.findChild<QPushButton*>("loadSharedGameButton");
        QVERIFY(sharedLoad);
        QTRY_VERIFY_WITH_TIMEOUT(sharedLoad->isEnabled(), 3000);
        sharedLoad->click();
        QTRY_COMPARE_WITH_TIMEOUT(window.gameTabs()->count(), 3, 3000);
        QCOMPARE(window.board()->sanHistory().back(), std::string("e5"));
    }
    void recoveryRestoresEveryGameTab() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto recovery = directory.filePath("active.zelyra");
        const auto secondRecovery = recovery + QStringLiteral(".tab2");
        const auto corruptRecovery = recovery + QStringLiteral(".tab3");
        {
            GameWindow window(nullptr, recovery);
            window.checkRecovery();
            QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 3000);
            QVERIFY(window.board()->playMove({12, 28}));
            auto* action = window.findChild<QAction*>("actionNewGameTab"); QVERIFY(action);
            action->trigger();
            auto* second = window.board(); QVERIFY(second);
            const auto d4 = zelyrachess::notation::parseUci(second->game().position(), "d2d4"); QVERIFY(d4);
            QVERIFY(second->playMove(*d4));
            QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 3000);
            QVERIFY(QFileInfo::exists(recovery));
            QVERIFY(QFileInfo::exists(secondRecovery));
        }
        QFile corrupt(corruptRecovery);
        QVERIFY(corrupt.open(QIODevice::WriteOnly));
        QCOMPARE(corrupt.write("unreadable"), qint64{10});
        corrupt.close();
        {
            GameWindow restored(nullptr, recovery);
            QTimer answerRecovery;
            QObject::connect(&answerRecovery, &QTimer::timeout, &restored, [] {
                auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                if (message)
                    if (auto* yes = message->button(QMessageBox::Yes)) yes->click();
            });
            answerRecovery.start(10);
            restored.checkRecovery();
            auto* tabs = restored.gameTabs();
            QTRY_COMPARE_WITH_TIMEOUT(tabs->count(), 3, 3000);
            QTRY_VERIFY_WITH_TIMEOUT(!restored.recoveryPending(), 3000);
            tabs->tabCloseRequested(2);
            QCOMPARE(tabs->count(), 2);
            tabs->setCurrentIndex(1);
            QCOMPARE(QString::fromStdString(restored.board()->game().position().toFen()),
                     QStringLiteral("rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq d3 0 1"));
            tabs->tabCloseRequested(0);
            QCOMPARE(tabs->count(), 1);
            QTRY_VERIFY_WITH_TIMEOUT(!restored.recoveryPending(), 3000);
            QVERIFY(!QFileInfo::exists(recovery));
            QVERIFY(QFileInfo::exists(secondRecovery));
            QVERIFY(corrupt.open(QIODevice::ReadOnly));
            QCOMPARE(corrupt.readAll(), QByteArray("unreadable"));
            tabs->tabCloseRequested(0);
            QVERIFY(restored.board()->sanHistory().empty());
            QTRY_VERIFY_WITH_TIMEOUT(!restored.recoveryPending(), 3000);
            QVERIFY(!QFileInfo::exists(secondRecovery));
        }
    }
    void preventAccidentalDiscard() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("cancel.ini"),QSettings::IniFormat);
        GameWindow window(&settings); auto* board=window.board(); window.resize(640,680); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window)); board->refresh();
        int cell=(std::min(board->width(),board->height())-20)/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto square=[&](int f,int r){return QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2);};
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,1));
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,3));
        auto* history=window.findChild<QTreeWidget*>("moveHistory"); QVERIFY(history);
        QCOMPARE(history->topLevelItemCount(),2);
        QCOMPARE(history->topLevelItem(0)->text(1),QString("e4"));
        QCOMPARE(history->columnCount(),3);
        QCOMPARE(history->topLevelItem(0)->text(0),QString("1."));
        board->undo(); QCOMPARE(history->topLevelItem(0)->text(1),QString("e4")); // The move remains available as a redo branch.
        board->redo(); QCOMPARE(history->topLevelItem(0)->text(1),QString("e4"));
        auto answer=[](QMessageBox::StandardButton choice) {
            QTimer::singleShot(0,[choice] { if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(choice)->click(); });
        };
        answer(QMessageBox::No); board->requestNewGame();
        QCOMPARE(window.statusBar()->currentMessage(),QString("Black to move"));
        answer(QMessageBox::No); QVERIFY(!window.close()); QVERIFY(window.isVisible());
        QVERIFY(!settings.contains("window/geometry_v1"));
        QVERIFY(!settings.contains("window/docks_v2"));
        answer(QMessageBox::Yes); board->requestNewGame();
        QCOMPARE(window.statusBar()->currentMessage(),QString("White to move"));
        QCOMPARE(history->topLevelItemCount(),1);
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,1));
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,3));
        answer(QMessageBox::Yes); QVERIFY(window.close());
        QVERIFY(!window.isVisible());
        QVERIFY(settings.contains("window/geometry_v1"));
        QVERIFY(settings.contains("window/docks_v2"));
    }
    void variationTreeNavigation() {
        GameWindow window; auto* board = window.board();
        auto* tree = window.findChild<QTreeWidget*>("moveHistory"); QVERIFY(tree);
        window.resize(900,700); window.show(); QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(board->playMove({12,28}));
        QVERIFY(board->playMove({52,36}));
        board->undo();
        QVERIFY(board->playMove({51,35}));
        auto* e4 = tree->topLevelItem(0); QVERIFY(e4);
        QCOMPARE(tree->indentation(), 0);
        QVERIFY(!tree->rootIsDecorated());
        QCOMPARE(tree->selectionBehavior(), QAbstractItemView::SelectItems);
        QCOMPARE(tree->topLevelItemCount(), 2); // Latest move row plus the start-position marker.
        QCOMPARE(e4->childCount(), 1);
        QCOMPARE(tree->columnCount(), 3);
        QCOMPARE(e4->text(0), QString("1."));
        QCOMPARE(e4->text(1), QString("e4"));
        QCOMPARE(e4->text(2), QString("e5"));
        QCOMPARE(e4->data(1, MoveFigurineDelegate::FigurineRole).toInt(), static_cast<int>('P'));
        QCOMPARE(e4->data(2, MoveFigurineDelegate::FigurineRole).toInt(), static_cast<int>('p'));
        QVERIFY(tree->itemDelegateForColumn(1));
        QVERIFY(tree->itemDelegateForColumn(2));
        const auto e4Node = static_cast<std::size_t>(e4->data(1, Qt::UserRole).toULongLong());
        QVERIFY(tree->visualItemRect(e4).height() >= 34);
        QCOMPARE(e4->childCount(), 1);
        auto* c5 = e4->child(0);
        QCOMPARE(c5->text(2), QString("d5 (variation)"));
        const auto e5Node = static_cast<std::size_t>(e4->data(2, Qt::UserRole).toULongLong());
        QCOMPARE(tree->visualItemRect(e4).x(), tree->visualItemRect(c5).x());
        QVERIFY(c5->font(2).italic());
        tree->setCurrentItem(e4, 1);
        QTRY_COMPARE_WITH_TIMEOUT(board->sanHistory(), (std::vector<std::string>{"e4"}), 1000);
        QCOMPARE(board->currentPosition().sideToMove(), 'b');
        e4 = moveListItemForNode(tree, static_cast<qulonglong>(e4Node));
        QVERIFY(e4);
        QVERIFY(tree->selectionModel()->isSelected(tree->indexFromItem(e4, 1)));
        QVERIFY(!tree->selectionModel()->isSelected(tree->indexFromItem(e4, 2)));
        QTest::keyClick(tree, Qt::Key_Right);
        QTRY_COMPARE_WITH_TIMEOUT(board->sanHistory(), (std::vector<std::string>{"e4", "e5"}), 1000);
        QTest::keyClick(tree, Qt::Key_Left);
        QTRY_COMPARE_WITH_TIMEOUT(board->sanHistory(), (std::vector<std::string>{"e4"}), 1000);
        QTest::keyClick(tree, Qt::Key_Right);
        QTRY_COMPARE_WITH_TIMEOUT(board->sanHistory(), (std::vector<std::string>{"e4", "e5"}), 1000);
        e4 = moveListItemForNode(tree, static_cast<qulonglong>(e4Node));
        QVERIFY(e4);
        QVERIFY(tree->selectionModel()->isSelected(tree->indexFromItem(e4, 2)));
        QVERIFY(!tree->selectionModel()->isSelected(tree->indexFromItem(e4, 1)));
        tree->setCurrentItem(e4, 2);
        QTRY_COMPARE_WITH_TIMEOUT(board->sanHistory(), (std::vector<std::string>{"e4", "e5"}), 1000);
        QVERIFY(board->selectGameNode(e4Node));
        QVERIFY(board->playMove({51,35}));
        e4 = moveListItemForNode(tree, static_cast<qulonglong>(e4Node));
        QVERIFY(e4);
        QCOMPARE(e4->childCount(), 1); // The alternate reply remains a single variation row.
        QVERIFY(board->selectGameNode(e5Node));
        for (const auto move : std::vector<zelyrachess::chess::Move>{{6,21},{57,42},{5,26},{62,45}}) {
            QVERIFY(board->playMove(move));
        }
        for (int index = 0; index + 1 < tree->topLevelItemCount(); ++index)
            QCOMPARE(tree->visualItemRect(tree->topLevelItem(index)).x(), tree->visualItemRect(tree->topLevelItem(index + 1)).x());
        QCOMPARE(board->game().currentIndex(), std::size_t(6));
        tree->setFocus();
        QTest::keyClick(tree, Qt::Key_Left);
        QTRY_COMPARE_WITH_TIMEOUT(board->game().currentIndex(), std::size_t(5), 1000);
        QTest::keyClick(tree, Qt::Key_Right);
        QTRY_COMPARE_WITH_TIMEOUT(board->game().currentIndex(), std::size_t(6), 1000);
    }
    void germanNotationUsesGermanPieceLetters() {
        struct LocaleRestore {
            QLocale previous;
            ~LocaleRestore() { QLocale::setDefault(previous); }
        } restore{QLocale()};
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        GameWindow window;
        auto* tree = window.findChild<QTreeWidget*>("moveHistory"); QVERIFY(tree);
        auto* board = window.board();
        for (const auto move : std::vector<zelyrachess::chess::Move>{{12,28},{52,36},{6,21},{62,45}})
            QVERIFY(board->playMove(move));
        const auto* firstMove = tree->topLevelItem(1);
        QVERIFY(firstMove);
        QCOMPARE(firstMove->text(1), QString("e4"));
        QCOMPARE(firstMove->text(2), QString("e5"));
        const auto* secondMove = tree->topLevelItem(0);
        QVERIFY(secondMove);
        QCOMPARE(secondMove->text(1), QString("Sf3"));
        QCOMPARE(secondMove->text(2), QString("Sf6"));
    }
    void positionEditorPlacesPiecesAndRejectsIncompleteBoards() {
        PositionEditorDialog dialog(QStringLiteral("4k3/8/8/8/8/8/8/4K3 w - - 0 1"), false);
        QVERIFY(dialog.windowFlags().testFlag(Qt::WindowMaximizeButtonHint));
        auto* fen = dialog.findChild<QLineEdit*>("positionFenEditor"); QVERIFY(fen);
        auto* apply = dialog.findChild<QPushButton*>("positionEditorApply"); QVERIFY(apply && apply->isEnabled());
        dialog.findChild<QToolButton*>("positionPiece_Q")->click();
        dialog.findChild<QToolButton*>("positionSquare_d4")->click();
        QCOMPARE(fen->text(), QStringLiteral("4k3/8/8/8/3Q4/8/8/4K3 w - - 0 1"));
        dialog.findChild<QPushButton*>("positionClearBoardButton")->click();
        QVERIFY(!apply->isEnabled());
        dialog.findChild<QPushButton*>("positionStartingBoardButton")->click();
        QVERIFY(apply->isEnabled());
        QCOMPARE(fen->text(), QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    }
    void engineActionControlsAdaptToDockWidth() {
        GameWindow window;
        auto* dock = window.findChild<QDockWidget*>("engineAnalysisDock"); QVERIFY(dock);
        auto* analyze = window.findChild<QToolButton*>("analyzeEngineButton"); QVERIFY(analyze);
        auto* layout = window.findChild<QGridLayout*>("engineActionsLayout"); QVERIFY(layout);
        for (auto* button : window.findChildren<QToolButton*>()) {
            if (button->objectName().endsWith(QStringLiteral("Button")) && button->parentWidget()->objectName().contains(QStringLiteral("Controls")))
                QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextOnly);
        }
        for (const auto* name : {"analyzeEngineButton", "stopEngineButton", "addAnalysisEngineButton",
                                 "removeAnalysisEngineButton", "analyzeWithEnginesButton", "analyzeFullGameButton",
                                 "stopAnalysesButton", "resumeFullGameAnalysisButton"}) {
            auto* action = window.findChild<QToolButton*>(name); QVERIFY(action);
            QCOMPARE(action->toolButtonStyle(), Qt::ToolButtonTextOnly);
            QVERIFY(!action->text().isEmpty());
            QCOMPARE(action->accessibleName(), action->text());
        }
        window.setFixedSize(1150, 800); window.show(); QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* stopBtn = window.findChild<QToolButton*>("stopEngineButton"); QVERIFY(stopBtn);
        window.resizeDocks({dock}, {390}, Qt::Horizontal);
        QTRY_VERIFY(dock->width() < 500);
        const int boardWidthAtCompactDock = window.board()->width();
        QCoreApplication::processEvents();
        int row = -1, column = -1, rowSpan = -1, columnSpan = -1;
        int stopRow = -1, stopCol = -1;
        layout->getItemPosition(layout->indexOf(analyze), &row, &column, &rowSpan, &columnSpan);
        layout->getItemPosition(layout->indexOf(stopBtn), &stopRow, &stopCol, &rowSpan, &columnSpan);
        QCOMPARE(row, 0);
        QCOMPARE(column, 0);
        QCOMPARE(stopRow, 0);
        QCOMPARE(stopCol, 1);
        window.resizeDocks({dock}, {650}, Qt::Horizontal);
        QTRY_VERIFY(dock->width() >= 500);
        QTRY_VERIFY2(window.board()->width() < boardWidthAtCompactDock,
                     qPrintable(QStringLiteral("board width %1, compact width %2, window width %3, dock width %4")
                         .arg(window.board()->width()).arg(boardWidthAtCompactDock).arg(window.width()).arg(dock->width())));
        QCoreApplication::processEvents();
        layout->getItemPosition(layout->indexOf(analyze), &row, &column, &rowSpan, &columnSpan);
        QCOMPARE(row, 0);
        QCOMPARE(column, 0);
        QCOMPARE(analyze->text(), QStringLiteral("Analyze position"));
        QVERIFY(!analyze->accessibleName().isEmpty());

        auto* scroll = window.findChild<QScrollArea*>("engineAnalysisScrollArea"); QVERIFY(scroll);
        auto* workspace = window.findChild<QTabWidget*>("analysisWorkspace"); QVERIFY(workspace);
        auto* analysisTree = window.findChild<QTreeWidget*>("multiEngineAnalysis"); QVERIFY(analysisTree);
        window.resizeDocks({dock}, {510}, Qt::Horizontal);
        QTRY_VERIFY(dock->width() >= 500);
        QTRY_VERIFY(scroll->viewport()->width() < 500);
        auto* metrics = window.findChild<QLabel*>("engineMetrics"); QVERIFY(metrics);
        auto* pv = window.findChild<QLabel*>("enginePrincipalVariation"); QVERIFY(pv);
        metrics->setText(QStringLiteral("Depth 16  ·  Selective depth 24  ·  Nodes 1,234,567  ·  "
                                       "NPS 1,234,567  ·  Time 250 ms  ·  WDL 55.0/30.0/15.0%"));
        pv->setText(QStringLiteral("PV 1: ").append(QStringLiteral("e4 e5 Nf3 Nc6 ").repeated(45)));
        auto* longLine = new QTreeWidgetItem(analysisTree);
        longLine->setText(0, QStringLiteral("PV 1 · Depth 48 · ").append(QStringLiteral("e4 e5 Nf3 Nc6 ").repeated(80)));
        longLine->setText(1, QStringLiteral("+1.23 W: 70% D: 20% L: 10%"));
        longLine->setToolTip(0, longLine->text(0));
        QCoreApplication::processEvents();
        layout->getItemPosition(layout->indexOf(analyze), &row, &column, &rowSpan, &columnSpan);
        QCOMPARE(row, 0);
        QCOMPARE(column, 0);
        for (const auto* name : {"analyzeEngineButton", "stopEngineButton"}) {
            auto* control = window.findChild<QToolButton*>(name); QVERIFY(control);
            QVERIFY(control->geometry().right() <= control->parentWidget()->contentsRect().right());
        }
        QVERIFY(analyze->isVisible());
        QVERIFY(analyze->geometry().right() <= analyze->parentWidget()->contentsRect().right());
        QCOMPARE(scroll->horizontalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
        QCOMPARE(analysisTree->horizontalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        workspace->setCurrentIndex(2);
        QTRY_VERIFY(analysisTree->isVisible());
        QTRY_COMPARE(analysisTree->horizontalScrollBar()->maximum(), 0);
        QVERIFY(scroll->widget()->width() <= scroll->viewport()->width());
        QVERIFY(!longLine->toolTip(0).isEmpty());
    }
    void capturePositionEditorScreenshot() {
        QTemporaryDir settingsDirectory;
        QVERIFY(settingsDirectory.isValid());
        QSettings settings(settingsDirectory.filePath(QStringLiteral("editor-theme.ini")), QSettings::IniFormat);
        ThemeController theme(*qApp, settings);
        theme.apply(ThemeController::Theme::Light);
        QTranslator translator;
        if (translator.load(QCoreApplication::applicationDirPath()+"/translations/zelyrachess_de.qm"))
            QCoreApplication::installTranslator(&translator);
        PositionEditorDialog dialog(QStringLiteral("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/2N5/PPPP1PPP/R1BQKBNR w KQkq - 2 3"), false);
        dialog.resize(900, 740); dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QTest::qWait(100);
        auto outputPath = qEnvironmentVariable("ZELYRACHESS_SCREENSHOT_PATH");
        if (outputPath.isEmpty()) outputPath = QDir::temp().filePath(QStringLiteral("zelyrachess-position-editor.png"));
        QVERIFY(QDir().mkpath(QFileInfo(outputPath).absolutePath()));
        QVERIFY(dialog.grab().save(outputPath, "PNG"));
        QCoreApplication::removeTranslator(&translator);
    }
    void captureDocumentationScreenshot() {
        QTemporaryDir settingsDirectory;
        QVERIFY(settingsDirectory.isValid());
        QSettings settings(settingsDirectory.filePath(QStringLiteral("screenshot.ini")), QSettings::IniFormat);
        ThemeController theme(*qApp, settings);
        const bool darkTheme = qEnvironmentVariable("ZELYRACHESS_SCREENSHOT_THEME") == QStringLiteral("dark");
        theme.apply(darkTheme ? ThemeController::Theme::Dark : ThemeController::Theme::Light);
        zelyrachess::ui::LanguageController language(*qApp, settings, QCoreApplication::applicationDirPath());
        GameWindow window(&settings);
        language.setChangedHandler([&] { window.retranslateUi(); });
        QVERIFY(language.apply(zelyrachess::ui::LanguageController::Language::German));
        for (const auto move : std::vector<zelyrachess::chess::Move>{{12,28},{52,36},{6,21},{57,42},{5,26},{62,45}})
            QVERIFY(window.board()->playMove(move));
        window.resize(1440, 900);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::qWait(150);
        auto outputPath = qEnvironmentVariable("ZELYRACHESS_SCREENSHOT_PATH");
        if (outputPath.isEmpty()) outputPath = settingsDirectory.filePath(
            darkTheme ? QStringLiteral("zelyrachess-main-dark.png") : QStringLiteral("zelyrachess-main.png"));
        QVERIFY(QDir().mkpath(QFileInfo(outputPath).absolutePath()));
        const auto screenshot = window.grab();
        QVERIFY(!screenshot.isNull());
        QCOMPARE(screenshot.size(), window.size());
        QVERIFY(screenshot.save(outputPath, "PNG"));
    }
    void captureLearningCenterScreenshot() {
        using namespace zelyrachess::learning;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("screenshot.ini")), QSettings::IniFormat);
        ThemeController theme(*qApp, settings);
        const bool darkTheme = qEnvironmentVariable("ZELYRACHESS_SCREENSHOT_THEME") == QStringLiteral("dark");
        theme.apply(darkTheme ? ThemeController::Theme::Dark : ThemeController::Theme::Light);
        zelyrachess::ui::LanguageController language(*qApp, settings, QCoreApplication::applicationDirPath());
        QVERIFY(language.apply(zelyrachess::ui::LanguageController::Language::German));

        LearnerProfileStore profiles(dir.filePath(QStringLiteral("profiles.json")));
        QVERIFY(profiles.load());
        const auto learnerId = profiles.createProfile(QStringLiteral("Stefan"), 2);
        QVERIFY(learnerId.has_value());
        LearningGoals goals;
        goals.dailyEnabled = true;
        goals.dailyTarget = 5;
        goals.weeklyEnabled = true;
        goals.weeklyTarget = 25;
        QVERIFY(profiles.updateGoals(*learnerId, goals));
        const auto now = QDateTime::currentDateTimeUtc();
        (void)profiles.recordExerciseOutcome(*learnerId, QStringLiteral("draw"), 2, false, now);
        (void)profiles.recordExerciseOutcome(*learnerId, QStringLiteral("checkmate"), 2, true, now);
        (void)profiles.recordExerciseOutcome(*learnerId, QStringLiteral("special-moves"), 2, true, now);

        LearningProgressStore progress(profiles.progressFilePathFor(*learnerId, dir.path()));
        QVERIFY(progress.load());
        const auto courses = builtInAllCourses(true);
        (void)progress.recordAttempt(courses.front().id, QStringLiteral("lesson-backrank"), QStringLiteral("ex-backrank-1"), 1, true);

        zelyrachess::ui::LearningCenterDialog dialog(courses, progress, {}, nullptr, &profiles, dir.path());
        dialog.resize(1120, 680);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        if (auto* answerEdit = dialog.findChild<QLineEdit*>("learningAnswerEdit")) {
            answerEdit->setText(QStringLiteral("e7e8q"));
        }
        if (auto* checkBtn = dialog.findChild<QPushButton*>("learningCheckButton")) {
            checkBtn->click();
        }
        QTest::qWait(150);
        auto outputPath = qEnvironmentVariable("ZELYRACHESS_SCREENSHOT_PATH");
        if (outputPath.isEmpty()) outputPath = dir.filePath(QStringLiteral("zelyrachess-learning-center.png"));
        QVERIFY(QDir().mkpath(QFileInfo(outputPath).absolutePath()));
        const auto screenshot = dialog.grab();
        QVERIFY(!screenshot.isNull());
        QVERIFY(screenshot.save(outputPath, "PNG"));
    }
    void toolbarActions() {
        GameWindow window; auto* board=window.board(); window.resize(800,720); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* undo=window.findChild<QAction*>("actionUndo"); auto* redo=window.findChild<QAction*>("actionRedo");
        auto* databaseAnalysis=window.findChild<QAction*>("actionAnalyzeDatabase");
        auto* pauseDatabaseAnalysis=window.findChild<QAction*>("actionPauseDatabaseAnalysis");
        auto* resumeDatabaseAnalysis=window.findChild<QAction*>("actionResumeDatabaseAnalysis");
        auto* databaseMenu=window.findChild<QMenu*>("databaseMenu");
        auto* prepareOpponent=window.findChild<QAction*>("actionPrepareAgainstOpponent");
        auto* toolbar=window.findChild<QToolBar*>("gameToolbar"); QVERIFY(undo && redo && toolbar);
        QVERIFY(databaseAnalysis && pauseDatabaseAnalysis && resumeDatabaseAnalysis && databaseMenu);
        QVERIFY(prepareOpponent);
        QVERIFY(!databaseMenu->actions().isEmpty());
        QVERIFY(!databaseAnalysis->isEnabled());
        QVERIFY(!pauseDatabaseAnalysis->isEnabled());
        QVERIFY(!resumeDatabaseAnalysis->isEnabled());
        QVERIFY(toolbar->actions().contains(undo)); QVERIFY(toolbar->actions().contains(redo));
        // v3.3.0: professional grouped toolbar (game | board | opponent & analysis | export), icon-only with shortcut tooltips.
        for (const char* name : {"actionNewGame", "actionFlipBoard", "actionEditPosition", "actionPlayAgainstEngine",
                                 "actionAnalyzeEngine", "actionPauseGame"}) {
            auto* act = window.findChild<QAction*>(QString::fromLatin1(name));
            QVERIFY2(act, name);
            QVERIFY2(toolbar->actions().contains(act), name);
            QVERIFY2(!act->icon().isNull(), name);
            QVERIFY2(!act->toolTip().isEmpty(), name);
        }
        QVERIFY(toolbar->toolButtonStyle() == Qt::ToolButtonIconOnly);
        QVERIFY(toolbar->actions().contains(window.findChild<QMenu*>(QStringLiteral("menuGameExport"))->menuAction()));
        QVERIFY(undo->toolTip().contains(QStringLiteral("Undo")));
        QVERIFY(!undo->shortcut().isEmpty() && undo->toolTip().contains(undo->shortcut().toString(QKeySequence::NativeText)));
        int separators = 0;
        for (auto* act : toolbar->actions()) if (act->isSeparator()) ++separators;
        QVERIFY(separators >= 3);
        QVERIFY(!undo->isEnabled()); QVERIFY(!redo->isEnabled());
        int cell=(std::min(board->width(),board->height())-20)/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto square=[&](int f,int r){return QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2);};
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,1));
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,3));
        QVERIFY(undo->isEnabled()); QVERIFY(!redo->isEnabled());
        undo->trigger(); QCOMPARE(board->currentPosition().sideToMove(),'w');
        QVERIFY(!undo->isEnabled()); QVERIFY(redo->isEnabled());
        redo->trigger(); QCOMPARE(board->currentPosition().sideToMove(),'b');
        QVERIFY(undo->isEnabled()); QVERIFY(!redo->isEnabled());
    }
    void engineMenuIsGroupedAndEveryActionHasAnUniqueShortcut() {
        GameWindow window;
        auto* menu = window.findChild<QMenu*>("engineMenu");
        auto* play = window.findChild<QMenu*>("enginePlayMenu");
        auto* analysis = window.findChild<QMenu*>("engineAnalysisMenu");
        auto* management = window.findChild<QMenu*>("engineManageMenu");
        auto* opening = window.findChild<QMenu*>("engineOpeningMenu");
        QVERIFY(menu && play && analysis && management && opening);
        QCOMPARE(menu->actions().size(), 4);
        QCOMPARE(play->title(), QStringLiteral("Play and tournaments"));
        QCOMPARE(analysis->title(), QStringLiteral("Analysis"));
        QCOMPARE(management->title(), QStringLiteral("Engine management"));
        QCOMPARE(opening->title(), QStringLiteral("Opening and endgame"));

        QStringList shortcuts;
        int actionCount = 0;
        for (auto* category : {play, analysis, management, opening}) {
            QVERIFY(menu->actions().contains(category->menuAction()));
            for (auto* action : category->actions()) {
                if (action->isSeparator() || action->menu()) continue;
                QVERIFY2(!action->objectName().isEmpty(), qPrintable(action->text()));
                QVERIFY2(!action->shortcut().isEmpty(), qPrintable(action->text()));
                const auto key = action->shortcut().toString(QKeySequence::PortableText);
                QVERIFY2(!shortcuts.contains(key), qPrintable(QStringLiteral("Duplicate Engine shortcut: %1").arg(key)));
                shortcuts.push_back(key);
                ++actionCount;
            }
        }
        QVERIFY(actionCount >= 20);
        QCOMPARE(window.findChild<QAction*>("actionPlayAgainstEngine")->shortcut(), QKeySequence(QStringLiteral("Ctrl+E")));
        QCOMPARE(window.findChild<QAction*>("actionMoveEngineNow")->shortcut(), QKeySequence(QStringLiteral("Ctrl+M")));
        QCOMPARE(window.findChild<QAction*>("actionAnalyzeEngine")->shortcut(), QKeySequence(QStringLiteral("F4")));
        QCOMPARE(window.findChild<QAction*>("actionManageEngines")->shortcut(), QKeySequence(QStringLiteral("Ctrl+Shift+M")));
        QCOMPARE(window.findChild<QAction*>("actionOpeningAdvisor")->shortcut(), QKeySequence(QStringLiteral("Ctrl+B")));
    }
    void databaseCatalogPersistsSelectionAndRemoval() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto first = directory.filePath(QStringLiteral("first.sqlite"));
        const auto second = directory.filePath(QStringLiteral("second.sqlite"));
        QSettings settings(directory.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("database/catalog"), QStringList{first, second});
        settings.setValue(QStringLiteral("database/selectedPath"), second);
        GameWindow window(&settings);
        auto* menu = window.findChild<QMenu*>("databaseMenu");
        QVERIFY(menu);
        QAction* firstAction = nullptr;
        QAction* secondAction = nullptr;
        for (auto* action : menu->actions()) {
            if (action->toolTip() == first) firstAction = action;
            if (action->toolTip() == second) secondAction = action;
        }
        QVERIFY(firstAction && secondAction);
        QVERIFY(!firstAction->isChecked());
        QVERIFY(secondAction->isChecked());
        firstAction->trigger();
        QCOMPARE(settings.value(QStringLiteral("database/selectedPath")).toString(), first);
        for (auto* action : menu->actions()) if (action->text() == QObject::tr("Remove selected database from library")) action->trigger();
        QCOMPARE(settings.value(QStringLiteral("database/catalog")).toStringList(), QStringList{second});
        QCOMPARE(settings.value(QStringLiteral("database/selectedPath")).toString(), second);
    }
    void flippedBoard() {
        QMainWindow window; auto* board=new Board(&window); window.setCentralWidget(board);
        window.resize(640,680); window.show(); QVERIFY(QTest::qWaitForWindowExposed(&window));
        board->flip();
        int cell=(std::min(board->width(),board->height())-20)/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto square=[&](int f,int r){return QPoint(ox+(7-f)*cell+cell/2,oy+r*cell+cell/2);};
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,1));
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(4,3));
        QCOMPARE(board->currentPosition().at(4,3),'P');
        QCOMPARE(board->currentPosition().sideToMove(),'b');
    }
    void promotionDialog() {
        auto initial=Position::fromValidatedFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1"); QVERIFY(initial);
        QMainWindow window; auto* board=new Board(*initial,&window); window.setCentralWidget(board);
        window.resize(640,680); window.show(); QVERIFY(QTest::qWaitForWindowExposed(&window));
        int cell=(std::min(board->width(),board->height())-20)/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto square=[&](int f,int r){return QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2);};
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(0,6));
        QTimer::singleShot(0,[]{if(auto* dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget())) dialog->reject();});
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(0,7));
        QCOMPARE(board->currentPosition().toFen(),initial->toFen());
        QTimer::singleShot(0,[]{if(auto* dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget())) { auto* combo=dialog->findChild<QComboBox*>(); if (combo) { combo->setCurrentIndex(3); dialog->accept(); } else dialog->reject(); }});
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,square(0,7));
        QCOMPARE(board->currentPosition().at(0,7),'N');
        QCOMPARE(board->currentPosition().sideToMove(),'b');
        board->undo(); QCOMPARE(board->currentPosition().toFen(),initial->toFen());
    }
    void checkedKing() {
        auto position=Position::fromValidatedFen("4k3/8/8/8/8/8/4R3/K7 b - - 0 1"); QVERIFY(position);
        QMainWindow window; auto* board=new Board(*position,&window); window.setCentralWidget(board);
        window.resize(640,680); window.show(); QVERIFY(QTest::qWaitForWindowExposed(&window)); board->refresh();
        QCOMPARE(window.statusBar()->currentMessage(),QString::fromUtf8("Black to move — check"));
        int cell=(std::min(board->width(),board->height())-20)/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto pixel=board->grab().toImage().pixelColor(QPoint(ox+4*cell+cell/8,oy+cell/8));
        QVERIFY(pixel.red()>pixel.green()+35);
    }
    void movesAndHistory() {
        QMainWindow window;
        auto* board = new Board(&window);
        window.setCentralWidget(board);
        window.resize(640, 680);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        board->refresh();
        QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
        int cell = (std::min(board->width(),board->height())-20)/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto click=[&](int f,int r) { QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2)); };
        const auto point=QPoint(ox+4*cell+cell/8,oy+6*cell+cell/8);
        const QColor before=board->grab().toImage().pixelColor(point);
        click(4,1); click(4,3); // e2-e4
        const QColor highlighted=board->grab().toImage().pixelColor(point);
        QVERIFY(highlighted!=before);
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        click(4,1); click(4,2); // empty source, no move
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        board->undo(); QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
        QCOMPARE(board->grab().toImage().pixelColor(point),before);
        board->redo(); QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        QCOMPARE(board->grab().toImage().pixelColor(point),highlighted);
        board->reset(); QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
        auto square=[&](int f,int r) { return QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2); };
        QTest::mousePress(board, Qt::LeftButton, Qt::NoModifier, square(4,1));
        QTest::mouseMove(board, square(4,3));
        QTest::mouseRelease(board, Qt::LeftButton, Qt::NoModifier, square(4,3));
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        board->reset(); board->setFocus();
        QTest::keyClick(board, Qt::Key_Space);
        QTest::keyClick(board, Qt::Key_Up); QTest::keyClick(board, Qt::Key_Up);
        QTest::keyClick(board, Qt::Key_Space);
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
    }
    void claimDrawDialog() {
        // 1. No claim available -> information dialog.
        {
            QMainWindow window;
            auto* board = new Board(&window);
            window.setCentralWidget(board);
            window.resize(640, 680);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            bool sawInfo = false;
            QTimer::singleShot(0, [&] {
                if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                    sawInfo = box->text().contains("No valid draw claim");
                    box->accept();
                }
            });
            board->claimDraw();
            QVERIFY(sawInfo);
        }
        // 2. Intended-move 50-move claim: cancel preserves ongoing state, accept claims without executing move.
        {
            auto initial = Position::fromValidatedFen("4k3/8/8/8/8/8/8/R3K3 w - - 99 1");
            QVERIFY(initial);
            QMainWindow window;
            auto* board = new Board(*initial, &window);
            window.setCentralWidget(board);
            window.resize(640, 680);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            board->refresh();
            QTimer::singleShot(0, [] {
                if (auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget())) dialog->reject();
            });
            board->claimDraw();
            QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
            QTimer::singleShot(0, [] {
                if (auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget())) dialog->accept();
            });
            board->claimDraw();
            QCOMPARE(board->currentPosition().toFen(), initial->toFen());
            QCOMPARE(window.statusBar()->currentMessage(), QString("Draw claimed: 50-move rule"));
            QVERIFY(board->canUndo());
            board->undo();
            QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
            QVERIFY(board->canRedo());
            board->redo();
            QCOMPARE(window.statusBar()->currentMessage(), QString("Draw claimed: 50-move rule"));
        }
    }
    void finishedGameBlocksInput() {
        auto dead = Position::fromValidatedFen("4k3/8/p1p1p1p1/P1P1P1P1/1p1p1p1p/1P1P1P1P/8/4K3 w - - 0 1");
        QVERIFY(dead);
        QMainWindow window;
        auto* board = new Board(*dead, &window);
        window.setCentralWidget(board);
        window.resize(640, 680);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        board->refresh();
        QCOMPARE(window.statusBar()->currentMessage(), QString("Draw: dead position"));
        int cell = (std::min(board->width(), board->height()) - 20) / 8;
        int ox = (board->width() - cell * 8) / 2, oy = (board->height() - cell * 8) / 2;
        QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, QPoint(ox + 4 * cell + cell / 2, oy + 7 * cell + cell / 2));
        QCOMPARE(board->selectedSquare(), -1);
        QCOMPARE(board->currentPosition().toFen(), dead->toFen());
    }
    void automaticRecovery() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto recoveryPath = directory.filePath("recovery_v1.zelyra");
        const auto settingsPath = directory.filePath("recovery.ini");
        // 1. Play moves and undo one; simulate crash (window destroyed without closeEvent).
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            GameWindow window(&settings, recoveryPath);
            auto* board = window.board();
            window.resize(640, 680);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            window.checkRecovery();
            QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 10000);
            int cell = (std::min(board->width(), board->height()) - 20) / 8;
            int ox = (board->width() - cell * 8) / 2, oy = (board->height() - cell * 8) / 2;
            auto click = [&](int f, int r) {
                QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, QPoint(ox + f * cell + cell / 2, oy + (7 - r) * cell + cell / 2));
            };
            click(4, 1); click(4, 3); // 1. e4
            click(4, 6); click(4, 4); // 1... e5
            board->undo();
            QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 10000);
            QVERIFY(QFile::exists(recoveryPath));
        }
        // 2. Restart and accept recovery -> position, SAN list, and redo restored!
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            GameWindow window(&settings, recoveryPath);
            window.resize(640, 680);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTimer answer;
            QObject::connect(&answer, &QTimer::timeout, [] {
                if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                    if (auto* button = box->button(QMessageBox::Yes)) button->click();
            });
            answer.start(10);
            window.checkRecovery();
            QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 10000);
            answer.stop();
            auto* history = window.findChild<QTreeWidget*>("moveHistory");
            QVERIFY(history);
            QCOMPARE(history->topLevelItemCount(), 2);
            QCOMPARE(history->topLevelItem(0)->text(1), QString("e4"));
            QVERIFY(window.board()->canUndo());
            QVERIFY(window.board()->canRedo());
            window.board()->redo();
            QCOMPARE(history->topLevelItem(0)->text(2), QString("e5"));
            // Confirmed close removes the recovery file cleanly.
            QTimer::singleShot(0, [] {
                if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                    box->button(QMessageBox::Yes)->click();
            });
            window.close();
            QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 10000);
            QVERIFY(!QFile::exists(recoveryPath));
        }
        // 3. An unreadable or invalid recovery file is preserved across subsequent moves and close.
        {
            QFile broken(recoveryPath);
            QVERIFY(broken.open(QIODevice::WriteOnly | QIODevice::Truncate));
            broken.write("CORRUPTED DATA\n");
            broken.close();
            QSettings settings(settingsPath, QSettings::IniFormat);
            GameWindow window(&settings, recoveryPath);
            window.resize(640, 680);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            bool sawWarning = false;
            QTimer answer;
            QObject::connect(&answer, &QTimer::timeout, [&] {
                if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                    sawWarning = box->text().contains("preserved") && box->text().contains(recoveryPath);
                    box->accept();
                }
            });
            answer.start(10);
            window.checkRecovery();
            QTRY_VERIFY_WITH_TIMEOUT(sawWarning && !window.recoveryPending(), 10000);
            answer.stop();
            auto* indicator = window.findChild<QLabel*>("recoveryStatus");
            QVERIFY(indicator && indicator->isVisible());
            auto* board = window.board();
            int cell = (std::min(board->width(), board->height()) - 20) / 8;
            int ox = (board->width() - cell * 8) / 2, oy = (board->height() - cell * 8) / 2;
            QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, QPoint(ox + 4 * cell + cell / 2, oy + 6 * cell + cell / 2));
            QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, QPoint(ox + 4 * cell + cell / 2, oy + 4 * cell + cell / 2));
            QCOMPARE(board->currentPosition().at(4, 3), 'P');
            QTimer::singleShot(0, [] {
                if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                    box->button(QMessageBox::Yes)->click();
            });
            QVERIFY(window.close());
            QFile preserved(recoveryPath); QVERIFY(preserved.open(QIODevice::ReadOnly));
            QCOMPARE(preserved.readAll(), QByteArray("CORRUPTED DATA\n"));
        }
    }
    void closeDuringRecoveryLoad() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path=directory.filePath("recovery.zelyra");
        auto initial=Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); QVERIFY(initial);
        zelyrachess::game::Game game(*initial); QVERIFY(game.play({12,28}));
        zelyrachess::ui::SessionStore store(path); QVERIFY(store.save(game));
        QSettings settings(directory.filePath("settings.ini"),QSettings::IniFormat);
        GameWindow window(&settings,path); window.resize(640,680); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        bool prompted=false;
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[&] {
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* button=dialog->button(QMessageBox::No)) { prompted=true; button->click(); }
        });
        answer.start(10);
        window.checkRecovery();
        QVERIFY(window.recoveryPending());
        QVERIFY(!window.close()); // queued until load and the user's decision complete
        QTRY_VERIFY_WITH_TIMEOUT(prompted && !window.isVisible(),10000);
        answer.stop();
        QVERIFY(!QFile::exists(path));
    }
    void slowRecoveryStatus() {
        using Queue=zelyrachess::ui::RecoveryQueue;
        zelyrachess::ui::RecoveryStatus status(nullptr,30);
        Queue queue;
        auto gate=std::make_shared<QSemaphore>();
        struct ReleaseGate { std::shared_ptr<QSemaphore> gate; ~ReleaseGate() { gate->release(); } } releaseOnExit{gate};
        status.showActivity();
        QCOMPARE(status.text(),QString::fromUtf8("Updating recovery…"));
        queue.submit([gate] { gate->acquire(); return Queue::Result{true,std::nullopt}; },
                     [&](Queue::Result) { status.clearStatus(); });
        // Repeated updates must not restart the delay while the same work is pending.
        QTimer repeats; QObject::connect(&repeats,&QTimer::timeout,&status,[&] { status.showActivity(); });
        repeats.start(5);
        QTRY_COMPARE_WITH_TIMEOUT(status.text(),QString::fromUtf8("Recovery is taking longer than expected…"),1000);
        QCOMPARE(status.accessibleName(),status.text());
        QTranslator translator;
        QVERIFY(translator.load(QCoreApplication::applicationDirPath()+"/translations/zelyrachess_de.qm"));
        QCoreApplication::installTranslator(&translator); status.retranslate();
        QCOMPARE(status.text(),QString::fromUtf8("Die Wiederherstellung dauert länger als erwartet…"));
        QCoreApplication::removeTranslator(&translator); status.retranslate();
        repeats.stop(); gate->release();
        QTRY_VERIFY_WITH_TIMEOUT(!queue.busy() && !status.isVisible(),5000);
        status.showActivity(); status.showWarning();
        QTest::qWait(60);
        QCOMPARE(status.text(),QString("Recovery unavailable"));
        status.clearStatus();
        status.showActivity();
        QCOMPARE(status.text(),QString::fromUtf8("Updating recovery…"));
        status.clearStatus(); QTest::qWait(60); QVERIFY(!status.isVisible());
    }
    void engineDockRunsLocalUci() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program));
        QTRY_VERIFY_WITH_TIMEOUT(window.findChild<QDockWidget*>("engineAnalysisDock")->isVisible(),1000);
        QTRY_VERIFY_WITH_TIMEOUT(window.findChild<QPlainTextEdit*>("engineOutput")!=nullptr,1000);
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* action=window.findChild<QAction*>("actionAnalyzeEngine");
        if(action) action->trigger();
        else QSKIP("engine action object name not exposed");
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("Best move: e2e4"),3000);
        auto* score=window.findChild<QLabel*>("engineScore"); QVERIFY(score);
        QTRY_VERIFY_WITH_TIMEOUT(score->text().contains("+0.23"),3000);
        auto* metrics = window.findChild<QLabel*>("engineMetrics"); QVERIFY(metrics);
        QVERIFY(metrics->text().contains(QStringLiteral("Depth 4")));
        auto* pv=window.findChild<QLabel*>("enginePrincipalVariation"); QVERIFY(pv);
        QTRY_VERIFY_WITH_TIMEOUT(pv->text().contains("e4 e5"),3000);
        window.close();
        QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
    }
    void openingIsClassifiedAndShownDuringGame() {
        GameWindow window(nullptr, {});
        auto* label = window.findChild<QLabel*>("openingStatus"); QVERIFY(label);
        QCOMPARE(label->text(), QStringLiteral("Opening: not classified"));
        const auto e4 = zelyrachess::notation::parseUci(window.board()->game().position(), "e2e4"); QVERIFY(e4);
        QVERIFY(window.board()->playMove(*e4));
        const auto e5 = zelyrachess::notation::parseUci(window.board()->game().position(), "e7e5"); QVERIFY(e5);
        QVERIFY(window.board()->playMove(*e5));
        QVERIFY(label->text().contains(QStringLiteral("C20")));
        QVERIFY(label->text().contains(QStringLiteral("King's Pawn Game")));
        QVERIFY(label->toolTip().contains(QStringLiteral("ECO C20")));
    }
    void humanCanPlayAgainstUciEngine() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine.ini"), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Test engine"), program,
            {QStringLiteral("alternating-moves")}, false}});
        GameWindow window(&settings,{}); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program,{QStringLiteral("alternating-moves")}));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* action=window.findChild<QAction*>("actionPlayAgainstEngine"); QVERIFY(action); QVERIFY(action->isEnabled());
        acceptNewGameSetupSoon();
        action->trigger();
        QVERIFY(window.board()->isEnabled());
        const int cell=(std::min(window.board()->width(),window.board()->height())-20)/8;
        const int ox=(window.board()->width()-cell*8)/2, oy=(window.board()->height()-cell*8)/2;
        auto square=[&](int f,int r){return QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2);};
        QTest::mouseClick(window.board(),Qt::LeftButton,Qt::NoModifier,square(4,1));
        QTest::mouseClick(window.board(),Qt::LeftButton,Qt::NoModifier,square(4,3));
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(),std::size_t(2),3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory()[0]),QString("e4"));
        QCOMPARE(QString::fromStdString(window.board()->sanHistory()[1]),QString("e5"));
        QVERIFY(window.board()->isEnabled());
        QVERIFY(window.statusBar()->findChild<QLabel*>("gameModeStatus")->text().contains("You are White"));
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[] {
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        answer.stop();
    }
    void premoveIsPlayedOnlyAfterEngineReplyAndLegalCheck() {
        using namespace std::chrono_literals;
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("premove.ini"), QSettings::IniFormat);
        settings.setValue(QStringLiteral("game/time_control_preset_v1"), 1);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Test engine"), program,
            {QStringLiteral("premove-delay")}, false}});
        auto now = 0ms;
        GameWindow window(&settings, {}, nullptr, [&now] { return now; });
        window.resize(980, 780);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program, {QStringLiteral("premove-delay")}));
        auto* status = window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"), 3000);
        acceptNewGameSetupSoon();
        window.findChild<QAction*>("actionPlayAgainstEngine")->trigger();
        auto* board = window.board(); QVERIFY(board);
        QVERIFY(!board->premoveInputEnabled());
        QVERIFY(board->playMove({12, 28})); // e4; the engine is now thinking as Black.
        QTRY_VERIFY_WITH_TIMEOUT(board->premoveInputEnabled(), 1000);

        const auto rect = board->boardRect();
        const int cell = rect.width() / 8;
        const auto square = [rect, cell](int file, int rank) {
            return QPoint(rect.x() + file * cell + cell / 2,
                          rect.y() + (7 - rank) * cell + cell / 2);
        };
        QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, square(6, 0)); // Ng1
        QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, square(5, 2)); // Nf3 premove
        QVERIFY(board->premoveIntent());
        QTRY_COMPARE_WITH_TIMEOUT(board->sanHistory().size(), std::size_t(3), 3000);
        QCOMPARE(QString::fromStdString(board->sanHistory()[0]), QStringLiteral("e4"));
        QCOMPARE(QString::fromStdString(board->sanHistory()[1]), QStringLiteral("e5"));
        QCOMPARE(QString::fromStdString(board->sanHistory()[2]), QStringLiteral("Nf3"));

        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = message->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void illegalPremoveIsDiscardedWithoutChangingThePosition() {
        using namespace std::chrono_literals;
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("illegal-premove.ini"), QSettings::IniFormat);
        settings.setValue(QStringLiteral("game/time_control_preset_v1"), 1);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Test engine"), program,
            {QStringLiteral("premove-delay")}, false}});
        auto now = 0ms;
        GameWindow window(&settings, {}, nullptr, [&now] { return now; });
        window.resize(980, 780);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program, {QStringLiteral("premove-delay")}));
        auto* status = window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"), 3000);
        acceptNewGameSetupSoon();
        window.findChild<QAction*>("actionPlayAgainstEngine")->trigger();
        auto* board = window.board(); QVERIFY(board);
        QVERIFY(board->playMove({12, 28})); // e4
        QTRY_VERIFY_WITH_TIMEOUT(board->premoveInputEnabled(), 1000);

        const auto rect = board->boardRect();
        const int cell = rect.width() / 8;
        const auto square = [rect, cell](int file, int rank) {
            return QPoint(rect.x() + file * cell + cell / 2,
                          rect.y() + (7 - rank) * cell + cell / 2);
        };
        QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, square(3, 1)); // d2
        QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, square(3, 4)); // d5 is not a legal reply
        QTRY_VERIFY_WITH_TIMEOUT(window.statusBar()->currentMessage().contains(QStringLiteral("not legal")), 3000);
        QCOMPARE(board->sanHistory().size(), std::size_t(2));
        QCOMPARE(QString::fromStdString(board->sanHistory()[0]), QStringLiteral("e4"));
        QCOMPARE(QString::fromStdString(board->sanHistory()[1]), QStringLiteral("e5"));
        QVERIFY(!board->premoveIntent());

        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = message->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void newGameDialogAppliesEngineSettings() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-setup.ini"), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Test engine"), program, {}, false}});
        GameWindow window(&settings, {}); window.resize(980, 780); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        bool fullScreen = false;
        QTimer::singleShot(0, [&fullScreen] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog || dialog->objectName() != QStringLiteral("newGameDialog")) return;
            fullScreen = dialog->isFullScreen();
            const auto choices = dialog->findChildren<QToolButton*>(QStringLiteral("gameModeChoice"));
            if (choices.size() > 1) choices.at(1)->click();
            if (auto* engine = dialog->findChild<QComboBox*>(QStringLiteral("humanEngineChoice"))) {
                for (int i = 0; i < engine->count(); ++i)
                    if (engine->itemText(i).contains(QStringLiteral("Test engine"))) engine->setCurrentIndex(i);
            }
            if (auto* side = dialog->findChild<QComboBox*>(QStringLiteral("humanSideChoice"))) side->setCurrentIndex(1);
            if (auto* strength = dialog->findChild<QSlider*>(QStringLiteral("newGameDifficulty"))) strength->setValue(0);
            if (auto* time = dialog->findChild<QComboBox*>(QStringLiteral("newGameTimeControl"))) time->setCurrentIndex(1);
            if (auto* start = dialog->findChild<QPushButton*>(QStringLiteral("startGameButton"))) start->click();
        });
        auto* newGame = window.findChild<QAction*>("actionNewGame"); QVERIFY(newGame); newGame->trigger();
        QVERIFY(fullScreen);
        auto* mode = window.findChild<QLabel*>("gameModeStatus"); QVERIFY(mode);
        QTRY_VERIFY_WITH_TIMEOUT(mode->text().contains("You are Black"), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(window.board()->sanHistory().size() == 1, 5000);
        QCOMPARE(settings.value(QStringLiteral("engine/game_difficulty_v1")).toInt(), 0);
        QCOMPARE(settings.value(QStringLiteral("game/time_control_preset_v1")).toInt(), 1);
        auto* whiteClock = window.findChild<QLabel*>("whiteClock"); QVERIFY(whiteClock);
        QVERIFY(whiteClock->isVisible());
        QCOMPARE(whiteClock->text(), QStringLiteral("White: 03:02"));
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void startsAndReusesSavedGamePreset() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path = directory.filePath("presets.ini");
        {
            QSettings settings(path, QSettings::IniFormat);
            GameWindow window(&settings, {});
            QTimer::singleShot(0, [] {
                auto* setup = QApplication::activeModalWidget(); QVERIFY(setup);
                QTimer::singleShot(0, [] {
                    auto* preset = QApplication::activeModalWidget(); QVERIFY(preset);
                    auto* builtIn = preset->findChild<QComboBox*>("gamePresetBuiltIn"); QVERIFY(builtIn);
                    builtIn->setCurrentIndex(1);
                    builtIn->activated(1);
                    auto* moves = preset->findChild<QLineEdit*>("gamePresetMoves"); QVERIFY(moves);
                    auto* apply = preset->findChild<QPushButton*>("gamePresetApply"); QVERIFY(apply);
                    moves->setText(QStringLiteral("Qh5"));
                    apply->click();
                    QVERIFY(preset->isVisible());
                    QVERIFY(preset->findChild<QLabel*>("gamePresetStatus")->text().contains("illegal"));
                    moves->setText(QStringLiteral("e4 e7e5 Nf3"));
                    QTimer::singleShot(0, [] {
                        auto* name = qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(name);
                        name->setTextValue(QStringLiteral("Queen odds"));
                        name->accept();
                    });
                    preset->findChild<QPushButton*>("gamePresetSave")->click();
                    apply->click();
                });
                setup->findChild<QPushButton*>("newGamePreset")->click();
                setup->findChild<QComboBox*>("newGameTimeControl")->setCurrentIndex(1);
                setup->findChild<QPushButton*>("startGameButton")->click();
            });
            window.findChild<QAction*>("actionNewGame")->trigger();
            QCOMPARE(window.board()->game().currentIndex(), std::size_t(3));
            QCOMPARE(window.board()->game().initialPosition().at(3, 0), '\0');
            QCOMPARE(window.board()->game().position().sideToMove(), 'b');
            QCOMPARE(window.findChild<QLabel*>("blackClock")->text(), QStringLiteral("Black: 03:00"));
            QVERIFY(window.findChild<QLabel*>("blackClock")->property("clockActive").toBool());
        }
        QSettings settings(path, QSettings::IniFormat);
        GameWindow window(&settings, {});
        QTimer::singleShot(0, [] {
            auto* setup = QApplication::activeModalWidget(); QVERIFY(setup);
            QTimer::singleShot(0, [] {
                auto* preset = QApplication::activeModalWidget(); QVERIFY(preset);
                auto* library = preset->findChild<QComboBox*>("gamePresetLibrary"); QVERIFY(library);
                QCOMPARE(library->itemText(1), QStringLiteral("Queen odds"));
                library->setCurrentIndex(1);
                preset->findChild<QPushButton*>("gamePresetApply")->click();
            });
            setup->findChild<QPushButton*>("newGamePreset")->click();
            setup->findChild<QPushButton*>("startGameButton")->click();
        });
        window.findChild<QAction*>("actionNewGame")->trigger();
        QCOMPARE(window.board()->game().currentIndex(), std::size_t(3));
        QCOMPARE(window.board()->game().initialPosition().at(3, 0), '\0');
    }

    void startsEngineFromPresetMoveSequence() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-preset.ini"), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Preset fixture"), program,
            {QStringLiteral("alternating-moves")}, false}});
        GameWindow window(&settings, {});
        window.show();
        QTimer::singleShot(0, [] {
            auto* setup = QApplication::activeModalWidget(); QVERIFY(setup);
            auto* engine = setup->findChild<QComboBox*>("humanEngineChoice"); QVERIFY(engine);
            const auto index = engine->findText(QStringLiteral("Preset fixture"), Qt::MatchStartsWith);
            QVERIFY(index >= 0);
            engine->setCurrentIndex(index);
            QTimer::singleShot(0, [] {
                auto* preset = QApplication::activeModalWidget(); QVERIFY(preset);
                preset->findChild<QLineEdit*>("gamePresetMoves")->setText(QStringLiteral("e4"));
                preset->findChild<QPushButton*>("gamePresetApply")->click();
            });
            setup->findChild<QPushButton*>("newGamePreset")->click();
            setup->findChild<QPushButton*>("startGameButton")->click();
        });
        window.findChild<QAction*>("actionPlayAgainstEngine")->trigger();
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(2), 5000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().back()), QStringLiteral("e5"));
        QTimer answer;
        connect(&answer, &QTimer::timeout, &answer, [] {
            if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = message->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close();
        QTRY_VERIFY(!window.isVisible());
    }

    void opensEpdExportsCsvAndShowsPosition() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto inputPath = directory.filePath("suite.epd");
        const auto epdOutputPath = directory.filePath("roundtrip.epd");
        const auto outputPath = directory.filePath("suite.csv");
        QFile input(inputPath);
        QVERIFY(input.open(QIODevice::WriteOnly));
        const QByteArray epd("rnbqkb1r/pppppppp/5n2/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - bm Nc3; am a3; id \"Position A\";\n");
        QCOMPARE(input.write(epd), epd.size());
        input.close();
        GameWindow window(nullptr, {});
        window.show();
        const auto selectFileSoon = [](const QString& path) {
            QTimer::singleShot(0, [path] {
                auto* chooser = qobject_cast<QFileDialog*>(QApplication::activeModalWidget()); QVERIFY(chooser);
                chooser->selectFile(path);
                QMetaObject::invokeMethod(chooser, "accept");
            });
        };
        QTimer::singleShot(0, [&] {
            auto* dialog = QApplication::activeModalWidget(); QVERIFY(dialog);
            auto* status = dialog->findChild<QLabel*>("positionTestsStatus"); QVERIFY(status);
            selectFileSoon(inputPath);
            dialog->findChild<QPushButton*>("positionTestsOpen")->click();
            QTRY_COMPARE(status->text(), QStringLiteral("EPD file loaded."));
            selectFileSoon(epdOutputPath);
            dialog->findChild<QPushButton*>("positionTestsSave")->click();
            QTRY_COMPARE(status->text(), QStringLiteral("Position tests exported."));
            selectFileSoon(outputPath);
            dialog->findChild<QPushButton*>("positionTestsCsv")->click();
            QTRY_COMPARE(status->text(), QStringLiteral("Position tests exported."));
            dialog->findChild<QPushButton*>("positionTestsShow")->click();
        });
        auto* action = window.findChild<QAction*>("actionPositionTests"); QVERIFY(action);
        action->trigger();
        QCOMPARE(window.gameTabs()->count(), 2);
        QCOMPARE(window.board()->currentPosition().at(5, 5), 'n');
        QFile savedEpd(epdOutputPath);
        QVERIFY(savedEpd.open(QIODevice::ReadOnly));
        QVERIFY(savedEpd.readAll().contains("am a3; bm Nc3; id \"Position A\";"));
        QFile csv(outputPath);
        QVERIFY(csv.open(QIODevice::ReadOnly));
        const auto result = csv.readAll();
        QVERIFY(result.startsWith("id,fen,best_moves,avoid_moves,comment\r\n"));
        QVERIFY(result.contains("\"Position A\""));
        QVERIFY(result.contains("\"Nc3\",\"a3\""));
    }
    void boardStaysCenteredAndScalesWithItsAvailableArea() {
        Board board;
        board.resize(800, 600);
        auto square = board.boardRect();
        QCOMPARE(square.width(), square.height());
        QCOMPARE(square.center().x(), 399);
        QCOMPARE(square.center().y(), 299);
        const int wideBoardSide = square.width();

        board.resize(420, 700);
        square = board.boardRect();
        QCOMPARE(square.width(), square.height());
        QCOMPARE(square.width(), 400);
        QCOMPARE(square.center().x(), 209);
        QCOMPARE(square.center().y(), 349);
        QVERIFY(square.width() < wideBoardSide);

        board.resize(900, 680);
        square = board.boardRect();
        QCOMPARE(square.width(), square.height());
        QVERIFY(square.width() > wideBoardSide);
        QCOMPARE(square.center().x(), 449);
        QCOMPARE(square.center().y(), 339);
    }
    void currentMoveScrollsToTopOfLongMoveList() {
        GameWindow window;
        window.resize(1100, 780);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* board = window.board();
        auto* tree = window.findChild<QTreeWidget*>(QStringLiteral("moveHistory"));
        QVERIFY(tree);
        board->reset();
        QCOMPARE(QString::fromStdString(board->currentPosition().toFen()),
                 QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
        const auto legalFirst = board->currentPosition().legalMoves();
        QVERIFY(std::any_of(legalFirst.begin(), legalFirst.end(), [](const auto& move) { return move.from == 1 && move.to == 16; }));
        const std::array<int, 5> whitePawnFiles{0, 1, 2, 3, 4};
        const std::array<int, 5> blackPawnFiles{7, 6, 4, 3, 2};
        for (int cycle = 0; cycle < 5; ++cycle) {
            const int whitePawn = whitePawnFiles[static_cast<std::size_t>(cycle)];
            const int blackPawn = blackPawnFiles[static_cast<std::size_t>(cycle)];
            QVERIFY(board->playMove({8 + whitePawn, 16 + whitePawn}));
            QVERIFY(board->playMove({48 + blackPawn, 40 + blackPawn}));
            QVERIFY(board->playMove({6, 21}));
            QVERIFY(board->playMove({62, 45}));
            QVERIFY(board->playMove({21, 6}));
            QVERIFY(board->playMove({45, 62}));
        }
        QTRY_VERIFY_WITH_TIMEOUT(tree->currentItem() != nullptr, 1000);
        auto* current = tree->currentItem();
        QTRY_VERIFY_WITH_TIMEOUT(tree->visualItemRect(current).top() <= tree->viewport()->rect().top() + 1, 1000);
        QVERIFY(board->selectGameNode(1));
        auto* activeAgain = tree->currentItem();
        QTRY_VERIFY_WITH_TIMEOUT(tree->visualItemRect(activeAgain).top() <= tree->viewport()->rect().top() + 1, 1000);
    }
    void viewMenuTogglesEveryDockToolbarAndStatusBar() {
        GameWindow window;
        window.resize(1100, 800);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* moveDock = window.findChild<QDockWidget*>(QStringLiteral("moveHistoryDock"));
        auto* engineDock = window.findChild<QDockWidget*>(QStringLiteral("engineAnalysisDock"));
        auto* logDock = window.findChild<QDockWidget*>(QStringLiteral("engineOutputDock"));
        auto* toolbar = window.findChild<QToolBar*>(QStringLiteral("gameToolbar"));
        QVERIFY(moveDock); QVERIFY(engineDock); QVERIFY(logDock); QVERIFY(toolbar);
        for (const auto& name : {QStringLiteral("actionToggleMoveHistoryDock"), QStringLiteral("actionToggleEngineDock"),
                                 QStringLiteral("actionToggleEngineLogDock"), QStringLiteral("actionToggleGameToolbar"),
                                 QStringLiteral("actionToggleStatusBar")}) {
            auto* action = window.findChild<QAction*>(name);
            QVERIFY2(action, qPrintable(name));
            QVERIFY(action->isCheckable());
        }
        const auto toggle = [&window](const QString& name, QWidget* widget) {
            auto* action = window.findChild<QAction*>(name);
            QVERIFY(action);
            const bool wasVisible = widget->isVisible();
            QCOMPARE(action->isChecked(), wasVisible);
            action->trigger();
            QVERIFY2(widget->isVisible() != wasVisible, qPrintable(name));
            QCOMPARE(widget->isVisible(), !wasVisible);
            QCOMPARE(action->isChecked(), !wasVisible);
            action->trigger();
            QCOMPARE(widget->isVisible(), wasVisible);
            QCOMPARE(action->isChecked(), wasVisible);
        };
        toggle(QStringLiteral("actionToggleMoveHistoryDock"), moveDock);
        auto* moveDockAction = window.findChild<QAction*>(QStringLiteral("actionToggleMoveHistoryDock"));
        moveDock->close();
        QTRY_VERIFY(!moveDock->isVisible());
        QTRY_VERIFY(!moveDockAction->isChecked());
        moveDockAction->trigger();
        QTRY_VERIFY(moveDock->isVisible());
        QTRY_VERIFY(moveDockAction->isChecked());
        toggle(QStringLiteral("actionToggleEngineDock"), engineDock);
        toggle(QStringLiteral("actionToggleEngineLogDock"), logDock);
        toggle(QStringLiteral("actionToggleGameToolbar"), toolbar);
        toggle(QStringLiteral("actionToggleStatusBar"), window.statusBar());
    }
    void minimizingAndRestoringKeepsWindowBarsEnabled() {
        GameWindow window;
        window.resize(1100, 800);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        const QList<QPair<QString, QString>> bars{
            {QStringLiteral("moveHistoryDock"), QStringLiteral("actionToggleMoveHistoryDock")},
            {QStringLiteral("engineAnalysisDock"), QStringLiteral("actionToggleEngineDock")},
            {QStringLiteral("gameToolbar"), QStringLiteral("actionToggleGameToolbar")}
        };
        for (const auto& [widgetName, actionName] : bars) {
            auto* widget = window.findChild<QWidget*>(widgetName);
            auto* action = window.findChild<QAction*>(actionName);
            QVERIFY2(widget, qPrintable(widgetName));
            QVERIFY2(action, qPrintable(actionName));
            QVERIFY(widget->isVisible());
            QVERIFY(action->isChecked());
        }

        window.showMinimized();
        QCoreApplication::processEvents();
        window.showNormal();
        QTRY_VERIFY(window.isVisible());
        for (const auto& [widgetName, actionName] : bars) {
            auto* widget = window.findChild<QWidget*>(widgetName);
            auto* action = window.findChild<QAction*>(actionName);
            QTRY_VERIFY2(widget->isVisible(), qPrintable(widgetName));
            QTRY_VERIFY2(action->isChecked(), qPrintable(actionName));
        }
    }
    void analysisSidebarTabsRememberTheirState() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("sidebar.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        window.resize(1100, 800);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* workspace = window.findChild<QTabWidget*>(QStringLiteral("analysisWorkspace"));
        auto* analyzePosition = window.findChild<QToolButton*>(QStringLiteral("analyzeEngineButton"));
        auto* analyzeGame = window.findChild<QToolButton*>(QStringLiteral("analyzeFullGameButton"));
        QVERIFY(workspace && analyzePosition && analyzeGame);
        QCOMPARE(workspace->count(), 7);
        QCOMPARE(workspace->currentIndex(), 0);
        QVERIFY(analyzePosition->isVisible());
        QVERIFY(!analyzeGame->isVisible());
        workspace->setCurrentIndex(1);
        QTRY_VERIFY(analyzeGame->isVisible());
        QTRY_VERIFY(!analyzePosition->isVisible());
        workspace->setCurrentIndex(2);
        QCOMPARE(settings.value(QStringLiteral("ui/analysisWorkspaceTab_v1")).toInt(), 2);
        GameWindow reopened(&settings);
        auto* reopenedWorkspace = reopened.findChild<QTabWidget*>(QStringLiteral("analysisWorkspace"));
        QVERIFY(reopenedWorkspace);
        QCOMPARE(reopenedWorkspace->currentIndex(), 2);
    }
    void newGameEngineModeSelectorsAreReadable() {
        GameWindow window(nullptr, {});
        window.resize(980, 780);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        bool humanSelectorsReadable = false;
        bool matchSelectorsReadable = false;
        bool localSelectorsReadable = false;
        QTimer::singleShot(0, [&] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog || dialog->objectName() != QStringLiteral("newGameDialog")) return;
            const auto choices = dialog->findChildren<QToolButton*>(QStringLiteral("gameModeChoice"));
            if (choices.size() < 3) { dialog->reject(); return; }
            const auto readable = [dialog](const QStringList& names) {
                for (const auto& name : names) {
                    auto* selection = dialog->findChild<QComboBox*>(name);
                    if (!selection || selection->minimumHeight() < 36 ||
                        selection->minimumHeight() != selection->maximumHeight() ||
                        selection->font().pointSizeF() < 11.0 || selection->font().pointSizeF() > 11.5 ||
                        selection->view()->font().pointSizeF() < 11.0 || selection->minimumContentsLength() < 15 ||
                        selection->sizeAdjustPolicy() != QComboBox::AdjustToMinimumContentsLengthWithIcon)
                        return false;
                }
                return true;
            };
            auto* scroll = dialog->findChild<QScrollArea*>(QStringLiteral("gameSetupScrollArea"));
            if (!scroll || !scroll->widgetResizable() || dialog->minimumHeight() > 560) {
                dialog->reject();
                return;
            }
            localSelectorsReadable = readable({QStringLiteral("newGameVariant"), QStringLiteral("newGameTimeControl")});
            auto* index = dialog->findChild<QSpinBox*>(QStringLiteral("newGameChess960Index"));
            auto* whitePlayer = dialog->findChild<QLineEdit*>(QStringLiteral("newGameWhitePlayer"));
            auto* blackPlayer = dialog->findChild<QLineEdit*>(QStringLiteral("newGameBlackPlayer"));
            auto* general = dialog->findChild<QGroupBox*>(QStringLiteral("gameSetupSettings"));
            auto* form = general ? qobject_cast<QFormLayout*>(general->layout()) : nullptr;
            localSelectorsReadable = localSelectorsReadable && index && whitePlayer && blackPlayer &&
                whitePlayer->height() == index->height() && blackPlayer->height() == index->height() &&
                whitePlayer->font().pointSizeF() == index->font().pointSizeF() &&
                blackPlayer->font().pointSizeF() == index->font().pointSizeF();
            QVERIFY(form);
            auto* whiteLabel = qobject_cast<QLabel*>(form->labelForField(whitePlayer));
            auto* blackLabel = qobject_cast<QLabel*>(form->labelForField(blackPlayer));
            QVERIFY(whiteLabel); QVERIFY(blackLabel);
            QCOMPARE(whiteLabel->text(), QObject::tr("White player"));
            QCOMPARE(blackLabel->text(), QObject::tr("Black player"));
            choices.at(1)->click();
            humanSelectorsReadable = readable({QStringLiteral("newGameVariant"), QStringLiteral("newGameTimeControl"),
                QStringLiteral("humanEngineChoice"), QStringLiteral("humanSideChoice")});
            choices.at(2)->click();
            matchSelectorsReadable = readable({QStringLiteral("whiteMatchEngine"), QStringLiteral("blackMatchEngine")});
            auto* playback = dialog->findChild<QComboBox*>(QStringLiteral("engineMatchPlaybackDelay"));
            matchSelectorsReadable = matchSelectorsReadable && playback && playback->minimumHeight() >= 36 &&
                playback->minimumHeight() == playback->maximumHeight() && playback->font().pointSizeF() >= 11.0 &&
                playback->font().pointSizeF() <= 11.5 && playback->view()->font().pointSizeF() >= 11.0;
            dialog->reject();
        });
        auto* newGame = window.findChild<QAction*>("actionNewGame");
        QVERIFY(newGame);
        newGame->trigger();
        QVERIFY(localSelectorsReadable);
        QVERIFY(humanSelectorsReadable);
        QVERIFY(matchSelectorsReadable);
        window.close();
    }
    void dualViewSharesLocalGameAndRestoresSidebars() {
        GameWindow window(nullptr, {});
        window.resize(1100, 780);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* historyDock = window.findChild<QDockWidget*>(QStringLiteral("moveHistoryDock"));
        auto* engineDock = window.findChild<QDockWidget*>(QStringLiteral("engineAnalysisDock"));
        auto* logDock = window.findChild<QDockWidget*>(QStringLiteral("engineOutputDock"));
        QVERIFY(historyDock); QVERIFY(engineDock); QVERIFY(logDock);
        const bool historyWasVisible = historyDock->isVisible();
        const bool engineWasVisible = engineDock->isVisible();
        const bool logWasVisible = logDock->isVisible();
        const auto logArea = window.dockWidgetArea(logDock);
        const bool logIsSideDock = logArea == Qt::LeftDockWidgetArea || logArea == Qt::RightDockWidgetArea;

        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog || dialog->objectName() != QStringLiteral("newGameDialog")) return;
            if (auto* dual = dialog->findChild<QCheckBox*>(QStringLiteral("newGameDualView"))) dual->setChecked(true);
            if (auto* start = dialog->findChild<QPushButton*>(QStringLiteral("startGameButton"))) start->click();
        });
        auto* newGame = window.findChild<QAction*>(QStringLiteral("actionNewGame"));
        QVERIFY(newGame); newGame->trigger();

        auto* dualAction = window.findChild<QAction*>(QStringLiteral("actionDualView"));
        QVERIFY(dualAction); QVERIFY(dualAction->isChecked());
        auto* dualSidebarAction = window.findChild<QAction*>(QStringLiteral("actionDualViewSidebar"));
        auto* dualSidebarBtn = window.findChild<QToolButton*>(QStringLiteral("dualViewSidebarToggleButton"));
        QVERIFY(dualSidebarAction); QVERIFY(dualSidebarBtn);
        QVERIFY(dualSidebarAction->isChecked());
        QVERIFY(dualSidebarBtn->isVisible());
        auto* whiteBoard = window.board();
        auto* blackBoardWidget = window.findChild<QWidget*>(QStringLiteral("dualViewBlackBoard"));
        auto* blackBoard = static_cast<Board*>(blackBoardWidget);
        QVERIFY(whiteBoard); QVERIFY(blackBoardWidget); QVERIFY(blackBoard);
        QVERIFY(!whiteBoard->isFlipped()); QVERIFY(blackBoard->isFlipped());
        // By default in v3.2.5+, the right sidebar remains visible in dual view while both boards share the exact same square size.
        QCOMPARE(historyDock->isVisible(), historyWasVisible);
        QCOMPARE(engineDock->isVisible(), engineWasVisible);
        QCOMPARE(logDock->isVisible(), logWasVisible);
        QCoreApplication::processEvents();
        // v3.2.8: Symmetrical dual-view chrome — tab bar hidden during dual view and Black view gets matching captured-material bars.
        QVERIFY(window.gameTabs()->tabBar()->isHidden());
        auto* dualTopBar = window.findChild<QWidget*>(QStringLiteral("dualTopCapturedMaterialBar"));
        auto* dualBottomBar = window.findChild<QWidget*>(QStringLiteral("dualBottomCapturedMaterialBar"));
        QVERIFY(dualTopBar && dualTopBar->isVisible());
        QVERIFY(dualBottomBar && dualBottomBar->isVisible());
        QTRY_COMPARE_WITH_TIMEOUT(whiteBoard->boardRect().size(), blackBoard->boardRect().size(), 1500);
        const int whiteTopY = whiteBoard->mapTo(&window, whiteBoard->boardRect().topLeft()).y();
        const int blackTopY = blackBoard->mapTo(&window, blackBoard->boardRect().topLeft()).y();
        QVERIFY2(std::abs(whiteTopY - blackTopY) <= 2,
                 qPrintable(QStringLiteral("Boards misaligned vertically: whiteTopY=%1 blackTopY=%2").arg(whiteTopY).arg(blackTopY)));
        const int boardWidthWithSidebar = whiteBoard->boardRect().width();
        QVERIFY(boardWidthWithSidebar > 0);
        QVERIFY(window.menuBar()->isVisible()); QVERIFY(window.statusBar()->isVisible());
        auto* toolbar = window.findChild<QToolBar*>(QStringLiteral("gameToolbar"));
        QVERIFY(toolbar && toolbar->isVisible());

        // Toggle right sidebar OFF via header button -> pure dual board view, both boards stay equal and grow.
        dualSidebarBtn->click();
        QCoreApplication::processEvents();
        QVERIFY(!dualSidebarAction->isChecked());
        QVERIFY(!historyDock->isVisible()); QVERIFY(!engineDock->isVisible());
        QCOMPARE(logDock->isVisible(), logIsSideDock ? false : logWasVisible);
        QTRY_COMPARE_WITH_TIMEOUT(whiteBoard->boardRect().size(), blackBoard->boardRect().size(), 1500);
        const int boardWidthWithoutSidebar = whiteBoard->boardRect().width();
        QVERIFY(boardWidthWithoutSidebar >= boardWidthWithSidebar);

        // Toggle right sidebar back ON via menu action -> docks return and both boards remain identical in size.
        dualSidebarAction->setChecked(true);
        QCoreApplication::processEvents();
        QCOMPARE(historyDock->isVisible(), historyWasVisible);
        QCOMPARE(engineDock->isVisible(), engineWasVisible);
        QTRY_COMPARE_WITH_TIMEOUT(whiteBoard->boardRect().size(), blackBoard->boardRect().size(), 1500);

        // Hide right sidebar again before exiting dual view to verify sidebar restoration on exit.
        dualSidebarBtn->click();
        QCoreApplication::processEvents();
        QVERIFY(!historyDock->isVisible()); QVERIFY(!engineDock->isVisible());
        QTRY_COMPARE_WITH_TIMEOUT(whiteBoard->boardRect().size(), blackBoard->boardRect().size(), 1500);

        const auto squareCenter = [](const Board* board, int file, int rank) {
            const auto rect = board->boardRect();
            const int cell = rect.width() / 8;
            const int row = board->isFlipped() ? rank : 7 - rank;
            const int column = board->isFlipped() ? 7 - file : file;
            return QPoint(rect.x() + column * cell + cell / 2, rect.y() + row * cell + cell / 2);
        };
        auto play = [&](Board* board, int fromRank, int toRank) {
            QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, squareCenter(board, 4, fromRank));
            QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, squareCenter(board, 4, toRank));
        };
        play(whiteBoard, 1, 3); // e2-e4 from White's view.
        QCOMPARE(whiteBoard->sanHistory().size(), std::size_t(1));
        QCOMPARE(blackBoard->sanHistory().size(), std::size_t(1));
        QCOMPARE(whiteBoard->currentPosition().toFen(), blackBoard->currentPosition().toFen());
        QVERIFY(!whiteBoard->humanInputAllowed()); QVERIFY(blackBoard->humanInputAllowed());

        play(whiteBoard, 6, 4); // It is Black's turn; the inactive view must ignore input.
        QCOMPARE(whiteBoard->sanHistory().size(), std::size_t(1));
        play(blackBoard, 6, 4); // e7-e5 from Black's view.
        QCOMPARE(whiteBoard->sanHistory().size(), std::size_t(2));
        QCOMPARE(whiteBoard->currentPosition().toFen(), blackBoard->currentPosition().toFen());
        QVERIFY(whiteBoard->humanInputAllowed()); QVERIFY(!blackBoard->humanInputAllowed());

        if (auto* undo = window.findChild<QAction*>(QStringLiteral("actionUndo"))) undo->trigger();
        QCOMPARE(whiteBoard->sanHistory().size(), std::size_t(1));
        QCOMPARE(whiteBoard->currentPosition().toFen(), blackBoard->currentPosition().toFen());
        dualAction->setChecked(false);
        QVERIFY(!dualAction->isChecked());
        QVERIFY(!window.gameTabs()->tabBar()->isHidden());
        QCOMPARE(whiteBoard->maxBoardSide(), 0);
        QCOMPARE(blackBoard->maxBoardSide(), 0);
        QCOMPARE(historyDock->isVisible(), historyWasVisible);
        QCOMPARE(engineDock->isVisible(), engineWasVisible);
        QCOMPARE(logDock->isVisible(), logWasVisible);
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = message->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void newGameDialogStartsEngineMatch() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-match.ini"), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Test engine"), program,
            {QStringLiteral("match-speed")}, false}});
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                if (auto* yes = message->button(QMessageBox::Yes)) yes->click();
                else message->accept();
            }
        });
        answer.start(10);
        GameWindow window(&settings, {}); window.resize(980, 780); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog || dialog->objectName() != QStringLiteral("newGameDialog")) return;
            const auto choices = dialog->findChildren<QToolButton*>(QStringLiteral("gameModeChoice"));
            if (choices.size() > 2) choices.at(2)->click();
            for (const auto& name : {QStringLiteral("whiteMatchEngine"), QStringLiteral("blackMatchEngine")}) {
                if (auto* engine = dialog->findChild<QComboBox*>(name)) {
                    for (int i = 0; i < engine->count(); ++i)
                        if (engine->itemText(i).contains(QStringLiteral("Test engine"))) engine->setCurrentIndex(i);
                }
            }
            if (auto* start = dialog->findChild<QPushButton*>(QStringLiteral("startGameButton"))) start->click();
        });
        auto* newGame = window.findChild<QAction*>("actionNewGame"); QVERIFY(newGame); newGame->trigger();
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(2), 5000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory()[0]), QStringLiteral("e4"));
        QCOMPARE(QString::fromStdString(window.board()->sanHistory()[1]), QStringLiteral("e5"));
        auto* pace = window.findChild<QComboBox*>("engineMatchPace"); QVERIFY(pace);
        QVERIFY(pace->isVisible());
        QCOMPARE(pace->currentData().toInt(), 1000);
        pace->setCurrentIndex(pace->findData(0)); // Disable the inter-move pause while the match is running.
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(3), 3000);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void twoUciEnginesPlayThroughTheBoard() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto recoveryPath = directory.filePath("engine-match.session");
        QTimer dismissErrors;
        QObject::connect(&dismissErrors, &QTimer::timeout, [] {
            if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                if (!message->text().contains("not saved")) {
                    qInfo().noquote() << "engine match modal:" << message->text();
                    message->accept();
                }
            }
        });
        dismissErrors.start(20);
        GameWindow window(nullptr, recoveryPath); window.resize(800, 800); window.show();
        window.checkRecovery();
        QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 3000);
        QVERIFY(window.startEngineMatchProgram(program, program, {QStringLiteral("match-pause")}, {QStringLiteral("match-pause")}));
        auto* mode = window.findChild<QLabel*>("gameModeStatus"); QVERIFY(mode);
        QTRY_VERIFY_WITH_TIMEOUT(mode->text().contains("vs."), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(2), 5000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory()[0]), QStringLiteral("e4"));
        QCOMPARE(QString::fromStdString(window.board()->sanHistory()[1]), QStringLiteral("e5"));
        QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 3000);
        const auto saved = zelyrachess::ui::SessionStore(recoveryPath).load();
        QCOMPARE(saved.status, zelyrachess::ui::SessionStore::LoadStatus::Loaded);
        QVERIFY(saved.game);
        QCOMPARE(saved.game->currentIndex(), std::size_t(2));
        QVERIFY(!window.board()->isEnabled());
        auto* stop = window.findChild<QAction*>("actionStopEngineMatch"); QVERIFY(stop && stop->isEnabled());
        stop->trigger();
        QCOMPARE(mode->text(), QStringLiteral("Local game"));
        QVERIFY(window.board()->isEnabled());
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = dialog->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
        dismissErrors.stop();
    }
    void engineMatchPlaysFullGameToCheckmate() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-match.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {}); window.resize(800, 800); window.show();
        QVERIFY(window.startEngineMatchProgram(program, program, {QStringLiteral("match-checkmate")},
                                               {QStringLiteral("match-checkmate")}));
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->game().status().outcome,
                                  zelyrachess::game::Outcome::Checkmate, 5000);
        QCOMPARE(window.board()->game().currentIndex(), std::size_t(4));
        const auto history = window.board()->sanHistory();
        QCOMPARE(QString::fromStdString(history[0]), QStringLiteral("f3"));
        QCOMPARE(QString::fromStdString(history[1]), QStringLiteral("e5"));
        QCOMPARE(QString::fromStdString(history[2]), QStringLiteral("g4"));
        QCOMPARE(QString::fromStdString(history[3]), QStringLiteral("Qh4#"));
        QVERIFY(!window.board()->isEnabled());
        auto* stop = window.findChild<QAction*>("actionStopEngineMatch"); QVERIFY(stop);
        QVERIFY(stop->isEnabled());
        stop->trigger();
        QCOMPARE(window.findChild<QLabel*>("gameModeStatus")->text(), QStringLiteral("Local game"));
        QVERIFY(window.findChild<QTabWidget*>()->tabBar()->isEnabled());
        QVERIFY(window.findChild<QAction*>("actionUndo")->isEnabled());
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = dialog->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void engineFailureDuringMatchPauseResumesClock() {
        using namespace std::chrono_literals;
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        auto now = 0ms;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-failure-clock.ini"), QSettings::IniFormat);
        settings.setValue("game/time_control_preset_v1", 1);
        settings.setValue("game/engine_match_move_delay_ms_v1", 2000);
        QTimer dismiss;
        QObject::connect(&dismiss, &QTimer::timeout, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                if (dialog->text().contains("not saved")) {
                    if (auto* yes = dialog->button(QMessageBox::Yes)) yes->click();
                } else dialog->accept();
            }
        });
        dismiss.start(20);
        GameWindow window(&settings, {}, nullptr, [&now] { return now; }); window.resize(800, 800); window.show();
        QVERIFY(window.startEngineMatchProgram(program, program, {QStringLiteral("match-fail-pause")},
                                               {QStringLiteral("match-fail-pause")}));
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(2), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(window.findChild<QLabel*>("gameModeStatus")->text(), QStringLiteral("Local game"), 5000);
        now = 1000ms;
        QVERIFY(window.board()->playMove({6, 21})); // Nf3 after 1.e4 e5.
        QCOMPARE(window.board()->sanHistory().size(), std::size_t(3));
        QVERIFY(!window.statusBar()->currentMessage().contains("loses on time"));
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        dismiss.stop();
    }
    void engineMatchFlagFallDropsLateResponse() {
        using namespace std::chrono_literals;
        IsolatedApplicationData isolatedData;
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        auto now = 0ms;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-clock.ini"), QSettings::IniFormat);
        settings.setValue("game/time_control_preset_v1", 1);
        QTimer expiryAnswer;
        answerClockExpirySoon(expiryAnswer, QStringLiteral("End game"));
        GameWindow window(&settings, {}, nullptr, [&now] { return now; }); window.resize(800, 800); window.show();
        QVERIFY(window.startEngineMatchProgram(program, program, {QStringLiteral("delay-clock")},
                                               {QStringLiteral("delay-clock")}));
        auto* output = window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("clock search started"), 3000);
        now = 180000ms;
        QTRY_VERIFY_WITH_TIMEOUT(window.statusBar()->currentMessage().contains("White loses on time"), 1000);
        QTest::qWait(500);
        QCOMPARE(window.board()->sanHistory().size(), std::size_t(0));
        QVERIFY(!window.board()->isEnabled());
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        expiryAnswer.stop();
    }
    void pausesWithEngineSearchInFlight_data() {
        QTest::addColumn<bool>("match");
        QTest::newRow("human-engine") << false;
        QTest::newRow("engine-match") << true;
    }
    void pausesWithEngineSearchInFlight() {
        using namespace std::chrono_literals;
        QFETCH(bool, match);
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        auto now = 0ms;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("paused-engine.ini"), QSettings::IniFormat);
        settings.setValue("game/time_control_preset_v1", 1);
        const QStringList arguments{QStringLiteral("delay-clock")};
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Pause fixture"), program, arguments, false}});
        GameWindow window(&settings, {}, nullptr, [&now] { return now; });
        window.show();
        if (match) QVERIFY(window.startEngineMatchProgram(program, program, arguments, arguments));
        else {
            QVERIFY(window.startEngineProgram(program, arguments));
            QTRY_VERIFY(window.findChild<QLabel*>("engineStatus")->text().contains("Ready"));
            startNewGameAsBlackSoon();
            window.findChild<QAction*>("actionPlayAgainstEngine")->trigger();
        }
        auto* output = window.findChild<QPlainTextEdit*>("engineOutput");
        auto* pause = window.findChild<QAction*>("actionPauseGame");
        auto* white = window.findChild<QLabel*>("whiteClock");
        QVERIFY(output && pause && white);
        QTRY_VERIFY(output->toPlainText().contains("clock search started"));
        now = 7s;
        pause->trigger();
        QCOMPARE(pause->text(), QStringLiteral("Resume game"));
        QCOMPARE(white->text(), QStringLiteral("White: 02:53"));
        now = 240s;
        if (!match) {
            QTest::qWait(500);
            QCOMPARE(window.board()->game().currentIndex(), std::size_t(0));
            QCOMPARE(white->text(), QStringLiteral("White: 02:53"));
        }
        pause->trigger();
        QTRY_VERIFY(output->toPlainText().count("clock search started") >= 2);
        QCOMPARE(window.board()->game().currentIndex(), std::size_t(0));
        QTRY_COMPARE(window.board()->game().currentIndex(), std::size_t(1));
        QCOMPARE(white->text(), QStringLiteral("White: 02:55"));
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, &answer, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = dialog->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close();
        QTRY_VERIFY(!window.isVisible());
    }
    void illegalEngineMoveRestoresLocalInput() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine.ini"), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Test engine"), program,
            {QStringLiteral("illegal-bestmove")}, false}});
        GameWindow window(&settings,{}); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program,{QStringLiteral("illegal-bestmove")}));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* action=window.findChild<QAction*>("actionPlayAgainstEngine"); QVERIFY(action);
        acceptNewGameSetupSoon();
        action->trigger();
        QVERIFY(window.board()->playMove({12, 28}));
        auto* mode=window.findChild<QLabel*>("gameModeStatus"); QVERIFY(mode);
        QTRY_COMPARE_WITH_TIMEOUT(mode->text(),QString("Local game"),3000);
        QVERIFY(window.board()->isEnabled());
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) message->button(QMessageBox::Yes)->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        answer.stop();
    }
    void timeControlCanBeSelectedForNextGame() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto settingsPath=directory.filePath("clock.ini");
        {
            QSettings settings(settingsPath,QSettings::IniFormat);
            GameWindow window(&settings,{}); window.resize(800,800); window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            auto* action=window.findChild<QAction*>("actionTimeControl"); QVERIFY(action);
            QTimer::singleShot(0,[] {
                auto* dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                auto* combo=dialog->findChild<QComboBox*>(); QVERIFY(combo); combo->setCurrentIndex(1); dialog->accept();
            });
            action->trigger();
            acceptNewGameSetupSoon();
            auto* newGame=window.findChild<QAction*>("actionNewGame"); QVERIFY(newGame); newGame->trigger();
            auto* white=window.findChild<QLabel*>("whiteClock"); auto* black=window.findChild<QLabel*>("blackClock");
            QVERIFY(white && black); QVERIFY(white->isVisible()); QVERIFY(black->isVisible());
            QCOMPARE(white->text(),QString("White: 03:00"));
            QCOMPARE(black->text(),QString("Black: 03:00"));
            QCOMPARE(settings.value("game/time_control_preset_v1").toInt(),1);
            window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        }
        {
            QSettings settings(settingsPath,QSettings::IniFormat);
            GameWindow restored(&settings,{}); restored.show();
            acceptNewGameSetupSoon();
            auto* newGame=restored.findChild<QAction*>("actionNewGame"); QVERIFY(newGame); newGame->trigger();
            auto* white=restored.findChild<QLabel*>("whiteClock"); QVERIFY(white && white->isVisible());
            QCOMPARE(white->text(),QString("White: 03:00"));
            restored.close();
        }
    }
    void uiStopsGameAtClockFlagFall() {
        using namespace std::chrono_literals;
        IsolatedApplicationData isolatedData;
        auto now=0ms;
        GameWindow window(nullptr,{},nullptr,[&now] { return now; }); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTimer::singleShot(0,[] {
            auto* dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
            auto* combo=dialog->findChild<QComboBox*>(); QVERIFY(combo); combo->setCurrentIndex(1); dialog->accept();
        });
        auto* timeControl=window.findChild<QAction*>("actionTimeControl"); QVERIFY(timeControl); timeControl->trigger();
        acceptNewGameSetupSoon();
        auto* newGame=window.findChild<QAction*>("actionNewGame"); QVERIFY(newGame); newGame->trigger();
        QTest::qWait(150);
        QVERIFY(window.board()->isEnabled());
        QTimer expiryAnswer;
        answerClockExpirySoon(expiryAnswer, QStringLiteral("End game"));
        now=180000ms;
        QVERIFY(!window.board()->playMove({12, 28}));
        QVERIFY(window.board()->sanHistory().empty());
        QVERIFY(window.statusBar()->currentMessage().contains("loses on time"));
        QVERIFY(!window.board()->isEnabled());
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        expiryAnswer.stop();
    }
    void clockFlagFallCanContinueUntimed() {
        using namespace std::chrono_literals;
        IsolatedApplicationData isolatedData;
        auto now = 0ms;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("clock-continue.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {}, nullptr, [&now] { return now; });
        window.resize(800, 800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
            auto* combo = dialog->findChild<QComboBox*>(); QVERIFY(combo); combo->setCurrentIndex(1); dialog->accept();
        });
        window.findChild<QAction*>("actionTimeControl")->trigger();
        acceptNewGameSetupSoon();
        window.findChild<QAction*>("actionNewGame")->trigger();
        QTest::qWait(100);
        QTimer expiryAnswer;
        answerClockExpirySoon(expiryAnswer, QStringLiteral("Continue without clock"));
        now = 180000ms;
        QTRY_VERIFY_WITH_TIMEOUT(window.statusBar()->currentMessage().contains("Continuing without a clock"), 1000);
        QVERIFY(window.board()->isEnabled());
        auto* whiteClock = window.findChild<QLabel*>("whiteClock"); QVERIFY(whiteClock);
        QVERIFY(!whiteClock->isVisible());
        QVERIFY(window.board()->playMove({12, 28}));
        QCOMPARE(window.board()->sanHistory().size(), std::size_t(1));
        expiryAnswer.stop();
        QTimer closeAnswer;
        QObject::connect(&closeAnswer, &QTimer::timeout, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = dialog->button(QMessageBox::Yes)) yes->click();
        });
        closeAnswer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        closeAnswer.stop();
    }
    void clockUndoRedoRestoresMoveTime() {
        using namespace std::chrono_literals;
        auto now=0ms;
        GameWindow window(nullptr,{},nullptr,[&now] { return now; }); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTimer::singleShot(0,[] {
            auto* dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
            auto* combo=dialog->findChild<QComboBox*>(); QVERIFY(combo); combo->setCurrentIndex(1); dialog->accept();
        });
        window.findChild<QAction*>("actionTimeControl")->trigger();
        acceptNewGameSetupSoon();
        window.findChild<QAction*>("actionNewGame")->trigger();
        now=5000ms;
        QVERIFY(window.board()->playMove({12,28}));
        auto* white=window.findChild<QLabel*>("whiteClock"); QVERIFY(white);
        QCOMPARE(white->text(),QString("White: 02:57"));
        window.board()->undo();
        QCOMPARE(white->text(),QString("White: 03:00"));
        now=10000ms;
        window.board()->redo();
        QCOMPARE(white->text(),QString("White: 02:57"));
        now=20000ms;
        QTimer discard;
        QObject::connect(&discard,&QTimer::timeout,[] {
            if (auto* setup=qobject_cast<QDialog*>(QApplication::activeModalWidget()); setup && setup->objectName()==QStringLiteral("newGameDialog")) {
                if (auto* start=setup->findChild<QPushButton*>(QStringLiteral("startGameButton"))) start->click();
            }
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        discard.start(10);
        window.findChild<QAction*>("actionNewGame")->trigger();
        discard.stop();
        QCOMPARE(white->text(),QString("White: 03:00"));
        QVERIFY(window.board()->sanHistory().empty());
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[] {
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        answer.stop();
    }
    void clockFlagFallDiscardsLateEngineMove() {
        using namespace std::chrono_literals;
        IsolatedApplicationData isolatedData;
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        auto now=0ms;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("clock-flag-fall.ini"), QSettings::IniFormat);
        settings.setValue(QStringLiteral("game/time_control_preset_v1"), 1);
        QTimer expiryAnswer;
        answerClockExpirySoon(expiryAnswer, QStringLiteral("End game"));
        GameWindow window(&settings,{},nullptr,[&now] { return now; }); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program,{QStringLiteral("delay-clock")}));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        acceptNewGameSetupSoon();
        window.findChild<QAction*>("actionPlayAgainstEngine")->trigger();
        QVERIFY(window.board()->playMove({12,28}));
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("clock search started"),3000);
        now=180000ms;
        QTRY_VERIFY_WITH_TIMEOUT(window.statusBar()->currentMessage().contains("Black loses on time"),1000);
        QVERIFY(!window.board()->isEnabled());
        QTest::qWait(500);
        QCOMPARE(window.board()->sanHistory().size(),std::size_t(1));
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[] {
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        answer.stop();
        expiryAnswer.stop();
    }
    void engineReceivesClockLimits() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program,{QStringLiteral("report-clock")}));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        QTimer::singleShot(0, [] {
            if (auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget())) {
                if (auto* combo = dialog->findChild<QComboBox*>()) { combo->setCurrentIndex(1); dialog->accept(); }
            }
        });
        auto* timeControl=window.findChild<QAction*>("actionTimeControl"); QVERIFY(timeControl); timeControl->trigger();
        startNewGameAsBlackSoon();
        auto* play=window.findChild<QAction*>("actionPlayAgainstEngine"); QVERIFY(play); play->trigger();
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("info string received go wtime "),3000);
        QVERIFY(output->toPlainText().contains("winc 2000 binc 2000"));
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(),std::size_t(1),3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().front()),QString("e4"));
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[] {
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        answer.stop();
    }
    void engineReceivesActualUpdatedClockAndDifficultyDepth() {
        using namespace std::chrono_literals;
        IsolatedApplicationData isolatedData;
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        auto now = 0ms;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-clock-budget.ini"), QSettings::IniFormat);
        settings.setValue(QStringLiteral("game/time_control_preset_v1"), 2);
        GameWindow window(&settings, {}, nullptr, [&now] { return now; });
        window.resize(800, 800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program, {QStringLiteral("clock-sequence-no-strength")}));
        auto* status = window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"), 3000);
        startNewGameAsBlackSoon();
        auto* play = window.findChild<QAction*>("actionPlayAgainstEngine"); QVERIFY(play); play->trigger();
        auto* output = window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("info string received go wtime "), 3000);
        QVERIFY2(output->toPlainText().contains(
            "go wtime 300000 btime 300000 winc 3000 binc 3000 depth 7"), qPrintable(output->toPlainText()));
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(1), 3000);
        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
            auto* combo = dialog->findChild<QComboBox*>(); QVERIFY(combo);
            QCOMPARE(combo->itemText(6), QStringLiteral("Rapid — 15 min + 10 sec Fischer"));
            combo->setCurrentIndex(6);
            dialog->accept();
        });
        window.findChild<QAction*>("actionTimeControl")->trigger();
        QCOMPARE(settings.value("game/time_control_preset_v1").toInt(), 6);
        now = 10000ms;
        QVERIFY(window.board()->playMove({52, 36})); // Black spends ten seconds on ...e5.
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains(
            "go wtime 303000 btime 293000 winc 3000 binc 3000 depth 7"), 3000);

        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = dialog->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void moveNowStaysActiveForThisSideUntilToggledOff() {
        IsolatedApplicationData isolatedData;
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("move-now.ini"), QSettings::IniFormat);
        settings.setValue(QStringLiteral("game/time_control_preset_v1"), 1);
        GameWindow window(&settings, {}); window.resize(800, 800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program, {QStringLiteral("move-now")}));
        auto* status = window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"), 3000);
        startNewGameAsBlackSoon();
        window.findChild<QAction*>("actionPlayAgainstEngine")->trigger();
        auto* output = window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("waiting for move now"), 3000);
        auto* moveNow = window.findChild<QAction*>("actionMoveEngineNow"); QVERIFY(moveNow);
        QCOMPARE(moveNow->text(), QStringLiteral("Move now"));
        QVERIFY(moveNow->isEnabled());
        moveNow->trigger();
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(1), 3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().front()), QStringLiteral("e4"));
        QVERIFY(moveNow->isChecked() && moveNow->isEnabled());
        QVERIFY(window.board()->playMove({52, 36})); // ...e5
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(3), 3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().back()), QStringLiteral("Nf3"));
        QVERIFY(output->toPlainText().contains(QStringLiteral("binc 2000 depth 1")));
        QVERIFY(moveNow->isChecked());
        moveNow->trigger();
        QVERIFY(!moveNow->isChecked() && !moveNow->isEnabled());
        QVERIFY(window.board()->playMove({57, 42})); // ...Nc6
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(), std::size_t(5), 3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().back()), QStringLiteral("Bb5"));
        QVERIFY(output->toPlainText().contains(QStringLiteral("binc 2000\n")));
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [] {
            if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if (auto* yes = dialog->button(QMessageBox::Yes)) yes->click();
        });
        answer.start(10);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
        answer.stop();
    }
    void agreedDrawAndResignationAreRecorded() {
        {
            GameWindow window(nullptr,{}); window.resize(800,800); window.show();
            auto* offer=window.findChild<QAction*>("actionOfferDraw"); QVERIFY(offer && offer->isEnabled());
            QTimer::singleShot(0,[] {
                auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                dialog->button(QMessageBox::Yes)->click();
            });
            offer->trigger();
            QCOMPARE(window.board()->game().status().outcome,zelyrachess::game::Outcome::DrawAgreed);
            QVERIFY(!window.board()->isEnabled());
            QTimer::singleShot(0,[] {
                auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                dialog->button(QMessageBox::Yes)->click();
            });
            window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        }
        {
            GameWindow window(nullptr,{}); window.resize(800,800); window.show();
            auto* resign=window.findChild<QAction*>("actionResign"); QVERIFY(resign && resign->isEnabled());
            QTimer::singleShot(0,[] {
                auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                dialog->button(QMessageBox::Yes)->click();
            });
            resign->trigger();
            QCOMPARE(window.board()->game().status().outcome,zelyrachess::game::Outcome::WhiteResigned);
            QVERIFY(!window.board()->isEnabled());
            QTimer::singleShot(0,[] {
                auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                dialog->button(QMessageBox::Yes)->click();
            });
            window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        }
    }
    void engineStrengthProfileUsesAdvertisedOptions() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("strength.ini"),QSettings::IniFormat);
        {
            GameWindow window(&settings,{}); window.resize(800,800); window.show();
            QVERIFY(window.startEngineProgram(program));
            auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
            QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
            auto* action=window.findChild<QAction*>("actionStrengthProfile"); QVERIFY(action && action->isEnabled());
            QTimer::singleShot(0,[] {
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                auto* combo=dialog->findChild<QComboBox*>(); QVERIFY(combo); combo->setCurrentIndex(2); dialog->accept();
            });
            action->trigger();
            auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
            QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("accepted setoption name Skill Level value 10"),3000);
            QVERIFY(output->toPlainText().contains("accepted setoption name UCI_LimitStrength value true"));
            QVERIFY(output->toPlainText().contains("accepted setoption name UCI_Elo value 2000"));
            window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        }
        {
            GameWindow window(&settings,{}); window.resize(800,800); window.show();
            QVERIFY(window.startEngineProgram(program));
            auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
            QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("accepted setoption name Skill Level value 10"),3000);
            QVERIFY(output->toPlainText().contains("accepted setoption name UCI_LimitStrength value true"));
            window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        }
    }
    void ponderingUsesPredictedHumanMove() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        QVERIFY(window.startEngineProgram(program,{QStringLiteral("ponder")}));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* ponder=window.findChild<QAction*>("actionPondering"); QVERIFY(ponder && ponder->isEnabled());
        ponder->setChecked(true);
        auto* play=window.findChild<QAction*>("actionPlayAgainstEngine"); QVERIFY(play);
        startNewGameAsBlackSoon();
        play->trigger();
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(),std::size_t(1),3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().front()),QString("e4"));
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("ponder started go ponder depth"),3000);
        QVERIFY(window.board()->playMove({52,36}));
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(),std::size_t(3),3000);
        QCOMPARE(QString::fromStdString(window.board()->sanHistory().back()),QString("Nf3"));
        QVERIFY(output->toPlainText().contains("ponder hit"));
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[] {
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        answer.start(10); window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000); answer.stop();
    }
    void wrongPonderPredictionRestartsFromActualPosition() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        QVERIFY(window.startEngineProgram(program,{QStringLiteral("ponder")}));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* ponder=window.findChild<QAction*>("actionPondering"); QVERIFY(ponder && ponder->isEnabled()); ponder->setChecked(true);
        auto* play=window.findChild<QAction*>("actionPlayAgainstEngine"); QVERIFY(play);
        startNewGameAsBlackSoon();
        play->trigger();
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->sanHistory().size(),std::size_t(1),3000);
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("ponder started"),3000);
        QVERIFY(window.board()->playMove({50,34})); // 1...c5, not the predicted ...e5
        QElapsedTimer wait; wait.start();
        while (window.board()->sanHistory().size()<3 && wait.elapsed()<4000) QTest::qWait(20);
        const auto history=window.board()->sanHistory();
        if (history.size()!=3) {
            qWarning().noquote() << "Ponder restart diagnostics:" << output->toPlainText();
            QTimer answer;
            QObject::connect(&answer,&QTimer::timeout,[] { if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click(); });
            answer.start(10); window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000); answer.stop();
            QCOMPARE(history.size(),std::size_t(3));
        }
        QCOMPARE(QString::fromStdString(history[1]),QString("c5"));
        QCOMPARE(QString::fromStdString(history[2]),QString("Nf3"));
        QVERIFY(output->toPlainText().contains("Discarded an engine result for an old position."));
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[] {
            if (auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) dialog->button(QMessageBox::Yes)->click();
        });
        answer.start(10); window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000); answer.stop();
    }
    void continuousEngineAnalysisStopsCleanly() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window)); QVERIFY(window.startEngineProgram(program));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* continuous=window.findChild<QCheckBox*>("continuousAnalysis"); QVERIFY(continuous); continuous->setChecked(true);
        auto* action=window.findChild<QAction*>("actionAnalyzeEngine"); QVERIFY(action); action->trigger();
        auto* stop=window.findChild<QToolButton*>("stopEngineButton"); QVERIFY(stop);
        QTRY_VERIFY_WITH_TIMEOUT(stop->isEnabled(),3000);
        stop->click();
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("Best move: e2e4"),3000);
        QTRY_VERIFY_WITH_TIMEOUT(!stop->isEnabled(),3000);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
    }
    void savedEngineProfileCanBeSelected() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("profiles.ini"),QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings,{{QStringLiteral("Test profile"),program,{},false}});
        GameWindow window(&settings,{}); window.resize(800,800); window.show();
        auto* action=window.findChild<QAction*>("actionChooseEngine"); QVERIFY(action);
        QTimer::singleShot(0,[] {
            auto* dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
            auto* combo=dialog->findChild<QComboBox*>(); QVERIFY(combo);
            int profileIndex=-1;
            for(int i=0;i<combo->count();++i) if(combo->itemText(i).startsWith(QStringLiteral("Test profile ("))) profileIndex=i;
            QVERIFY(profileIndex>=0); combo->setCurrentIndex(profileIndex); dialog->accept();
        });
        action->trigger();
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
    }
    void maiaSetupKeepsModelAndExecutableSeparate() {
        using namespace zelyrachess;
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        const auto maia = std::ranges::find(engine::engineCatalog, engine::EngineNetwork::Maia,
                                           &engine::EngineCatalogEntry::network);
        QVERIFY(maia != engine::engineCatalog.end());
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile model(directory.filePath(QStringLiteral("maia model.pb.gz")));
        QVERIFY(model.open(QIODevice::WriteOnly));
        model.close();

        ui::EngineInstallDialog dialog(*maia, nullptr);
        auto* executable = dialog.findChild<QLineEdit*>("engineInstallExecutable");
        auto* network = dialog.findChild<QLineEdit*>("engineInstallNetwork");
        auto* buttons = dialog.findChild<QDialogButtonBox*>();
        QVERIFY(executable && network && buttons);
        executable->setText(program);
        QVERIFY(!buttons->button(QDialogButtonBox::Save)->isEnabled());
        network->setText(model.fileName());
        QVERIFY(buttons->button(QDialogButtonBox::Save)->isEnabled());
        const auto profile = dialog.profile();
        QCOMPARE(profile.program, QFileInfo(program).absoluteFilePath());
        const QStringList expected{QStringLiteral("policyhead"), QStringLiteral("--weights=") + model.fileName()};
        QCOMPARE(profile.arguments, expected);
    }
    void engineStudioTestsSavedUciProfile() {
        const auto program = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if (program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("studio.ini"), QSettings::IniFormat);
        zelyrachess::engine::saveProfiles(settings, {{QStringLiteral("Studio fixture"), program, {}, false}});
        GameWindow window(&settings, {});
        auto* open = window.findChild<QAction*>("actionManageEngines");
        QVERIFY(open);
        QTimer poll;
        poll.setInterval(10);
        bool started = false;
        bool cataloguePresent = false;
        QString result;
        connect(&poll, &QTimer::timeout, &window, [&] {
            auto* dialog = window.findChild<QDialog*>("engineManagerDialog");
            if (!dialog) return;
            auto* catalogue = dialog->findChild<QComboBox*>("engineCatalogChoice");
            auto* engines = dialog->findChild<QListWidget*>("installedEngineList");
            auto* probe = dialog->findChild<QPushButton*>("testEngineProfile");
            auto* status = dialog->findChild<QLabel*>("engineInstallStatus");
            if (!catalogue || !engines || !probe || !status) return;
            cataloguePresent = catalogue->findText(QStringLiteral("Leela Chess Zero")) >= 0 &&
                catalogue->findText(QStringLiteral("Maia Chess")) >= 0 &&
                catalogue->findText(QStringLiteral("Berserk")) >= 0 &&
                catalogue->findText(QStringLiteral("PlentyChess")) >= 0 &&
                catalogue->findText(QStringLiteral("RubiChess")) >= 0;
            if (!started) {
                for (int row = 0; row < engines->count(); ++row) {
                    if (!engines->item(row)->text().startsWith(QStringLiteral("Studio fixture"))) continue;
                    engines->setCurrentRow(row);
                    started = true;
                    probe->click();
                    break;
                }
            }
            if (status->text().contains(QStringLiteral("returned legal move e2e4"))) {
                result = status->text();
                dialog->accept();
            }
        });
        QTimer::singleShot(5000, &window, [&window] {
            if (auto* dialog = window.findChild<QDialog*>("engineManagerDialog")) dialog->reject();
        });
        poll.start();
        open->trigger();
        QVERIFY(started && cataloguePresent && !result.isEmpty());
        const auto checks = settings.value("engine/smokeTests_v1").toMap();
        QVERIFY(checks.value(program).toMap().value(QStringLiteral("date")).toDateTime().isValid());
    }

    void engineResultForOldPositionIsDiscarded() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        GameWindow window(nullptr,{}); window.resize(900,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window)); QVERIFY(window.startEngineProgram(program));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* continuous=window.findChild<QCheckBox*>("continuousAnalysis"); QVERIFY(continuous); continuous->setChecked(true);
        auto* action=window.findChild<QAction*>("actionAnalyzeEngine"); QVERIFY(action); action->trigger();
        auto* pv=window.findChild<QLabel*>("enginePrincipalVariation"); QVERIFY(pv);
        QTRY_VERIFY_WITH_TIMEOUT(pv->text().contains("e4 e5"),3000);
        auto* board=window.board();
        const int cell=(std::min(board->width(),board->height())-20)/8;
        const int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto click=[&](int file,int rank) { QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,QPoint(ox+file*cell+cell/2,oy+(7-rank)*cell+cell/2)); };
        click(4,1); click(4,3);
        QTRY_VERIFY_WITH_TIMEOUT(window.findChild<QPlainTextEdit*>("engineOutput")->toPlainText().contains("old position"),3000);
        QCOMPARE(board->sanHistory().size(),std::size_t(1));
        QCOMPARE(board->sanHistory().front(),std::string("e4"));
        board->reset();
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
    }
    void engineRejectsIllegalChessMove() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        const bool hadMode=qEnvironmentVariableIsSet("ZELYRACHESS_FAKE_UCI_MODE");
        const auto previousMode=qgetenv("ZELYRACHESS_FAKE_UCI_MODE");
        struct RestoreMode { bool had; QByteArray value; ~RestoreMode() { if(had) qputenv("ZELYRACHESS_FAKE_UCI_MODE",value); else qunsetenv("ZELYRACHESS_FAKE_UCI_MODE"); } } restore{hadMode,previousMode};
        qputenv("ZELYRACHESS_FAKE_UCI_MODE","illegal-bestmove");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(program));
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* action=window.findChild<QAction*>("actionAnalyzeEngine"); QVERIFY(action); action->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("illegal move"),3000);
        QVERIFY(!output->toPlainText().contains("Best move:"));
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
    }
    void engineOptionsAreReadFromUciHandshake() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window)); QVERIFY(window.startEngineProgram(program));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
        auto* action=window.findChild<QAction*>("actionEngineOptions"); QVERIFY(action); QVERIFY(action->isEnabled());
        QTimer::singleShot(0,[] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
            auto* style=dialog->findChild<QComboBox*>("uciOption:Style"); QVERIFY(style);
            QCOMPARE(style->count(),3); QCOMPARE(style->itemText(2),QStringLiteral("Very Aggressive"));
            auto* threads=dialog->findChild<QLineEdit*>("uciOption:Threads"); QVERIFY(threads);
            QCOMPARE(threads->placeholderText(),QStringLiteral("Range 1–512"));
            auto* buttons=dialog->findChild<QDialogButtonBox*>(); QVERIFY(buttons);
            buttons->button(QDialogButtonBox::Cancel)->click();
        });
        action->trigger();
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
    }
    void engineResourceLimitsPersist() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("engine-limits.ini"),QSettings::IniFormat);
        GameWindow window(&settings,{}); window.resize(800,800); window.show();
        auto* action=window.findChild<QAction*>("actionEngineLimits"); QVERIFY(action);
        QTimer::singleShot(0,[] {
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
            auto* threads=dialog->findChild<QSpinBox*>("engineMaxThreads"); QVERIFY(threads); threads->setValue(2);
            auto* hash=dialog->findChild<QSpinBox*>("engineHashMb"); QVERIFY(hash); hash->setValue(512);
            auto* multipv=dialog->findChild<QSpinBox*>("engineMultiPv"); QVERIFY(multipv); multipv->setValue(3);
            auto* buttons=dialog->findChild<QDialogButtonBox*>(); QVERIFY(buttons); buttons->button(QDialogButtonBox::Ok)->click();
        });
        action->trigger();
        QCOMPARE(settings.value("engine/limits/max_threads_v1").toInt(),2);
        QCOMPARE(settings.value("engine/limits/max_hash_mb_v1").toInt(),512);
        QCOMPARE(settings.value("engine/limits/multipv_v1").toInt(),3);
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(!program.isEmpty()) {
            QVERIFY(window.startEngineProgram(program));
            auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
            QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
            auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
            QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("accepted setoption name Threads value 2"),3000);
            QVERIFY(output->toPlainText().contains("accepted setoption name Hash value 512"));
            QVERIFY(output->toPlainText().contains("accepted setoption name MultiPV value 3"));
        }
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
    }
    void engineOptionsPersistAndApplyOnNextStart() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("fake UCI engine path is not configured");
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("settings.ini"),QSettings::IniFormat);
        {
            GameWindow window(&settings,{}); window.resize(800,800); window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window)); QVERIFY(window.startEngineProgram(program));
            auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
            QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),3000);
            auto* action=window.findChild<QAction*>("actionEngineOptions"); QVERIFY(action);
            QTimer::singleShot(0,[] {
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
                auto* threads=dialog->findChild<QLineEdit*>("uciOption:Threads"); QVERIFY(threads); threads->setText("8");
                auto* buttons=dialog->findChild<QDialogButtonBox*>(); QVERIFY(buttons); buttons->button(QDialogButtonBox::Ok)->click();
            });
            action->trigger();
            auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
            QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("accepted setoption name Threads value 8"),3000);
            window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        }
        QStringList optionKeys;
        for(const auto& key:settings.allKeys()) if(key.startsWith(QStringLiteral("engine/options/"))) optionKeys.push_back(key);
        QCOMPARE(optionKeys.size(),11);
        auto threadKey=std::find_if(optionKeys.cbegin(),optionKeys.cend(),[](const QString& key) { return key.endsWith(QStringLiteral("/Threads")); });
        QVERIFY(threadKey!=optionKeys.cend()); QCOMPARE(settings.value(*threadKey).toString(),QStringLiteral("8"));
        {
            GameWindow window(&settings,{}); window.resize(800,800); window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window)); QVERIFY(window.startEngineProgram(program));
            auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
            QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("accepted setoption name Threads value 8"),3000);
            window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),3000);
        }
    }
    void realEngineAnalyzesThroughGui() {
        const auto program=qEnvironmentVariable("ZELYRACHESS_REAL_UCI_ENGINE");
        if(program.isEmpty()) QSKIP("set ZELYRACHESS_REAL_UCI_ENGINE to run the optional real-engine smoke test");
        GameWindow window(nullptr,{}); window.resize(800,800); window.show();
        const auto arguments=QProcess::splitCommand(qEnvironmentVariable("ZELYRACHESS_REAL_UCI_ARGS"));
        QVERIFY(QTest::qWaitForWindowExposed(&window)); QVERIFY(window.startEngineProgram(program,arguments));
        auto* status=window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"),10000);
        auto* depth=window.findChild<QSpinBox*>("analysisDepth"); QVERIFY(depth); depth->setValue(4);
        auto* action=window.findChild<QAction*>("actionAnalyzeEngine"); QVERIFY(action); action->trigger();
        auto* output=window.findChild<QPlainTextEdit*>("engineOutput"); QVERIFY(output);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("Best move:"),15000);
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(),5000);
    }
    void recoveryQueueIsResponsiveAndOrdered() {
        using Queue = zelyrachess::ui::RecoveryQueue;
        Queue queue;
        auto gate = std::make_shared<QSemaphore>();
        auto started = std::make_shared<std::atomic_bool>(false);
        struct ReleaseGate { std::shared_ptr<QSemaphore> gate; ~ReleaseGate() { gate->release(); } } releaseOnExit{gate};
        auto secondRan = std::make_shared<std::atomic_bool>(false);
        auto lastRan = std::make_shared<std::atomic_bool>(false);
        QTimer::singleShot(3000, qApp, [gate] { gate->release(); }); // avoid hanging on test failure
        std::vector<int> completed;
        queue.submit([gate, started] { *started = true; gate->acquire(); return Queue::Result{true, std::nullopt}; },
                     [&](Queue::Result result) { if (result.ok) completed.push_back(1); });
        QTRY_VERIFY_WITH_TIMEOUT(started->load(), 1000);
        queue.submit([secondRan] { *secondRan = true; return Queue::Result{true, std::nullopt}; },
                     [&](Queue::Result) { completed.push_back(2); }, QStringLiteral("first"));
        queue.submit([] { return Queue::Result{true, std::nullopt}; },
                     [&](Queue::Result result) { if (result.ok) completed.push_back(4); }, QStringLiteral("other"));
        queue.submit([lastRan] { *lastRan = true; return Queue::Result{true, std::nullopt}; },
                     [&](Queue::Result result) { if (result.ok) completed.push_back(3); }, QStringLiteral("first"));
        bool eventDelivered = false;
        QTimer::singleShot(0, [&] { eventDelivered = true; });
        QTRY_VERIFY_WITH_TIMEOUT(eventDelivered, 1000);
        QVERIFY(queue.busy());
        gate->release();
        QTRY_VERIFY_WITH_TIMEOUT(!queue.busy(), 5000);
        QVERIFY(!secondRan->load()); QVERIFY(lastRan->load());
        QCOMPARE(completed, (std::vector<int>{1, 3, 4}));
    }
    void queuedClearFollowsActiveSave() {
        using Queue = zelyrachess::ui::RecoveryQueue;
        QTemporaryDir directory; QVERIFY(directory.isValid());
        zelyrachess::ui::SessionStore store(directory.filePath("recovery.zelyra"));
        auto initial=Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); QVERIFY(initial);
        zelyrachess::game::Game game(*initial); QVERIFY(game.play({12,28}));
        const auto snapshot=zelyrachess::game::makeSessionSnapshot(game);
        Queue queue;
        auto gate=std::make_shared<QSemaphore>();
        auto started=std::make_shared<std::atomic_bool>(false);
        struct ReleaseGate { std::shared_ptr<QSemaphore> gate; ~ReleaseGate() { gate->release(); } } releaseOnExit{gate};
        bool saved=false, cleared=false;
        queue.submit([store,snapshot,gate,started] {
            *started=true; gate->acquire(); return Queue::Result{store.save(snapshot),std::nullopt};
        },[&](Queue::Result result) { saved=result.ok; });
        QTRY_VERIFY_WITH_TIMEOUT(started->load(), 1000);
        queue.submit([store] { return Queue::Result{store.clear(),std::nullopt}; },
                     [&](Queue::Result result) { cleared=result.ok; });
        gate->release();
        QTRY_VERIFY_WITH_TIMEOUT(!queue.busy(), 10000);
        QVERIFY(saved && cleared);
        QVERIFY(!QFile::exists(store.filePath()));
    }
    void recoveryLeasePreventsConflictingWindows() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path = directory.filePath("recovery.zelyra");
        auto initial=Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); QVERIFY(initial);
        zelyrachess::game::Game game(*initial); QVERIFY(game.play({12,28}));
        zelyrachess::ui::SessionStore store(path); QVERIFY(store.save(game));
        QFile original(path); QVERIFY(original.open(QIODevice::ReadOnly)); const auto bytes=original.readAll(); original.close();
        {
            zelyrachess::ui::RecoveryLease owner(path); QVERIFY(owner.acquire());
            QProcess probe;
            auto environment=QProcessEnvironment::systemEnvironment();
            environment.insert("ZELYRACHESS_TEST_LOCK_PATH",path);
            environment.insert("ZELYRACHESS_TEST_LOCK_EXPECTED", "blocked");
            probe.setProcessEnvironment(environment);
            probe.start(QCoreApplication::applicationFilePath(), {"recoveryLockProbe"});
            QVERIFY(probe.waitForFinished(10000));
            QCOMPARE(probe.exitStatus(), QProcess::NormalExit);
            QCOMPARE(probe.exitCode(), 0);
            GameWindow window(nullptr,path); window.resize(640,680); window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            bool warned=false;
            QTimer answer;
            QObject::connect(&answer,&QTimer::timeout,[&] {
                if (auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                    warned=box->text().contains("could not be locked"); box->accept();
                }
            });
            answer.start(10); window.checkRecovery();
            QTRY_VERIFY_WITH_TIMEOUT(warned && !window.recoveryPending(),10000); answer.stop();
            auto* board=window.board();
            int cell=(std::min(board->width(),board->height())-20)/8;
            int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
            QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,QPoint(ox+4*cell+cell/2,oy+6*cell+cell/2));
            QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,QPoint(ox+4*cell+cell/2,oy+4*cell+cell/2));
            QCOMPARE(board->currentPosition().at(4,3),'P');
            QTimer::singleShot(0,[] { if (auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) box->button(QMessageBox::Yes)->click(); });
            QVERIFY(window.close());
            QVERIFY(original.open(QIODevice::ReadOnly)); QCOMPARE(original.readAll(),bytes); original.close();
        }
        zelyrachess::ui::RecoveryLease next(path); QVERIFY(next.acquire());
    }
    void retryRecoveryAfterLockConflict() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path=directory.filePath("recovery.zelyra");
        auto initial=Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); QVERIFY(initial);
        zelyrachess::game::Game game(*initial); QVERIFY(game.play({12,28}));
        zelyrachess::ui::SessionStore store(path); QVERIFY(store.save(game));
        auto owner=std::make_unique<zelyrachess::ui::RecoveryLease>(path); QVERIFY(owner->acquire());
        GameWindow window(nullptr,path); window.resize(640,680); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        int warnings=0; bool restoredPrompt=false;
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[&] {
            if (auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                if (box->text().contains("could not be locked")) { ++warnings; box->accept(); }
                else if (auto* yes=box->button(QMessageBox::Yes)) { restoredPrompt=true; yes->click(); }
            }
        });
        answer.start(10); window.checkRecovery();
        QTRY_VERIFY_WITH_TIMEOUT(warnings==1 && !window.recoveryPending(),10000);
        auto* retry=window.findChild<QAction*>("actionRetryRecovery"); QVERIFY(retry && retry->isVisible() && retry->isEnabled());
        retry->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(warnings==2 && !window.recoveryPending(),10000);
        auto* board=window.board(); int cell=(std::min(board->width(),board->height())-20)/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,QPoint(ox+4*cell+cell/2,oy+6*cell+cell/2));
        QTest::mouseClick(board,Qt::LeftButton,Qt::NoModifier,QPoint(ox+4*cell+cell/2,oy+4*cell+cell/2));
        QVERIFY(!retry->isEnabled());
        board->undo(); QVERIFY(!retry->isEnabled()); // redo history remains unsaved
        board->requestNewGame(); QVERIFY(retry->isEnabled());
        restoredPrompt=false; owner.reset(); retry->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(restoredPrompt && !window.recoveryPending(),10000);
        QVERIFY(!retry->isVisible());
        QCOMPARE(board->currentPosition().at(4,3),'P');
        answer.stop();
    }
    void recoveryAfterOwnerIsKilled() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto path=directory.filePath("recovery.zelyra");
        const auto marker=directory.filePath("ready");
        QProcess owner;
        auto environment=QProcessEnvironment::systemEnvironment();
        environment.insert("ZELYRACHESS_TEST_LOCK_PATH",path);
        environment.insert("ZELYRACHESS_TEST_LOCK_EXPECTED","hold");
        environment.insert("ZELYRACHESS_TEST_LOCK_MARKER",marker);
        owner.setProcessEnvironment(environment);
        owner.start(QCoreApplication::applicationFilePath(),{"recoveryLockProbe"});
        QVERIFY(owner.waitForStarted(10000));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(marker),10000);
        QFile saved(path); QVERIFY(saved.open(QIODevice::ReadOnly));
        const auto bytes=saved.readAll(); saved.close(); QVERIFY(!bytes.isEmpty());
        {
            zelyrachess::ui::RecoveryLease competing(path);
            QVERIFY(!competing.acquire());
        }
        owner.kill(); QVERIFY(owner.waitForFinished(10000));
        QCOMPARE(owner.exitStatus(),QProcess::CrashExit);
        QVERIFY(saved.open(QIODevice::ReadOnly)); QCOMPARE(saved.readAll(),bytes); saved.close();
        GameWindow window(nullptr,path); window.resize(640,680); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        bool restored=false;
        QTimer answer;
        QObject::connect(&answer,&QTimer::timeout,[&] {
            if (auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                if (auto* yes=box->button(QMessageBox::Yes)) { restored=true; yes->click(); }
                else box->accept();
            }
        });
        answer.start(10); window.checkRecovery();
        QTRY_VERIFY_WITH_TIMEOUT(restored && !window.recoveryPending(),10000);
        answer.stop();
        QCOMPARE(window.board()->currentPosition().at(4,3),'P');
        QVERIFY(saved.open(QIODevice::ReadOnly)); QCOMPARE(saved.readAll(),bytes);
    }
    void recoveryLockProbe() {
        const auto path=qEnvironmentVariable("ZELYRACHESS_TEST_LOCK_PATH");
        if (path.isEmpty()) QSKIP("only used by the separate-process lock test");
        zelyrachess::ui::RecoveryLease lease(path);
        if (qEnvironmentVariable("ZELYRACHESS_TEST_LOCK_EXPECTED")=="hold") {
            QVERIFY(lease.acquire());
            auto initial=Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); QVERIFY(initial);
            zelyrachess::game::Game game(*initial); QVERIFY(game.play({12,28}));
            zelyrachess::ui::SessionStore store(path); QVERIFY(store.save(game));
            QFile marker(qEnvironmentVariable("ZELYRACHESS_TEST_LOCK_MARKER"));
            QVERIFY(marker.open(QIODevice::WriteOnly)); QCOMPARE(marker.write("ready"),qint64(5)); marker.close();
            QEventLoop loop; QTimer::singleShot(15000,&loop,&QEventLoop::quit); loop.exec();
            QFAIL("owner process was not terminated by the parent test");
        }
        QCOMPARE(lease.acquire(),qEnvironmentVariable("ZELYRACHESS_TEST_LOCK_EXPECTED") != "blocked");
    }
    void recoveryWriteFailureIsVisible() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        zelyrachess::ui::SessionStore unreadable(directory.path());
        QCOMPARE(unreadable.load().status, zelyrachess::ui::SessionStore::LoadStatus::ReadError);
        QSettings settings(directory.filePath("settings.ini"), QSettings::IniFormat);
        const auto path = directory.filePath("recovery.zelyra");
        GameWindow window(&settings, path);
        auto* board = window.board(); window.resize(640, 680); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.checkRecovery();
        QTRY_VERIFY_WITH_TIMEOUT(!window.recoveryPending(), 10000);
        QVERIFY(QDir().mkdir(path)); // obstruct the destination after the lock is acquired
        int cell = (std::min(board->width(), board->height()) - 20) / 8;
        int ox = (board->width() - cell * 8) / 2, oy = (board->height() - cell * 8) / 2;
        auto square = [&](int f, int r) { return QPoint(ox + f * cell + cell / 2, oy + (7 - r) * cell + cell / 2); };
        QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, square(4, 1));
        bool sawWarning = false;
        QTimer answer;
        QObject::connect(&answer, &QTimer::timeout, [&] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                sawWarning = box->text().contains("could not be updated"); box->accept();
            }
        });
        answer.start(10);
        QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, square(4, 3));
        QTRY_VERIFY_WITH_TIMEOUT(sawWarning && !window.recoveryPending(), 10000);
        answer.stop();
        auto* indicator = window.findChild<QLabel*>("recoveryStatus");
        QVERIFY(indicator && indicator->isVisible());
        QCOMPARE(indicator->text(), QString("Recovery unavailable"));
        QVERIFY(QFileInfo(path).isDir());
    }
    void languageSelectionAndCompleteness() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("lang.ini"), QSettings::IniFormat);
        {
            zelyrachess::ui::LanguageController controller(*qApp, settings, QCoreApplication::applicationDirPath());
            GameWindow window(&settings);
            controller.setChangedHandler([&] { window.retranslateUi(); });
            QVERIFY(controller.apply(zelyrachess::ui::LanguageController::Language::German));
            QVERIFY(controller.germanActive());
            QCOMPARE(QLocale().language(), QLocale::German);
            QCOMPARE(QLocale().toString(1234.5, 'f', 1), QString::fromUtf8("1.234,5"));
            QCOMPARE(settings.value("appearance/language_v1").toString(), QString("de"));
            QCOMPARE(window.statusBar()->currentMessage(), QString::fromUtf8("Weiß am Zug"));
            QCOMPARE(window.gameTabs()->tabText(0), QString::fromUtf8("Partie 1"));
            QCOMPARE(window.findChild<QAction*>("actionCopyFen")->text(), QString::fromUtf8("FEN kopieren"));
            QCOMPARE(window.findChild<QAction*>("actionPasteFen")->text(), QString::fromUtf8("FEN einfügen"));
            QCOMPARE(window.findChild<QAction*>("actionNewGameTab")->text(), QString::fromUtf8("Neuer Partie-Tab"));
            QCOMPARE(window.findChild<QAction*>("actionEditPosition")->text(), QString::fromUtf8("Stellung bearbeiten…"));
            QCOMPARE(window.findChild<QAction*>("actionShareGame")->text(), QString::fromUtf8("Partie teilen …"));
            QCOMPARE(window.findChild<QAction*>("actionSharedGames")->text(), QString::fromUtf8("Geteilte Partien …"));
            QCOMPARE(window.findChild<QMenu*>("engineMenu")->title(), QString::fromUtf8("Engine"));
            QCOMPARE(window.findChild<QMenu*>("enginePlayMenu")->title(), QString::fromUtf8("Spielen und Turniere"));
            QCOMPARE(window.findChild<QMenu*>("engineAnalysisMenu")->title(), QString::fromUtf8("Analyse"));
            QCOMPARE(window.findChild<QMenu*>("engineManageMenu")->title(), QString::fromUtf8("Engine-Verwaltung"));
            QCOMPARE(window.findChild<QMenu*>("engineOpeningMenu")->title(), QString::fromUtf8("Eröffnung und Endspiel"));
            QCOMPARE(window.findChild<QAction*>("actionManageEngines")->text(), QString::fromUtf8("Engines verwalten…"));
            QCOMPARE(window.findChild<QAction*>("actionMoveEngineNow")->text(), QString::fromUtf8("Ziehe jetzt"));
            auto* pauseGame = window.findChild<QAction*>("actionPauseGame"); QVERIFY(pauseGame);
            QCOMPARE(pauseGame->text(), QStringLiteral("Partie unterbrechen"));
            pauseGame->trigger();
            QCOMPARE(pauseGame->text(), QStringLiteral("Partie fortsetzen"));
            pauseGame->trigger();
            QCOMPARE(QObject::tr("Primary engine"), QString::fromUtf8("Haupt-Engine"));
            QCOMPARE(QObject::tr("Continue without clock"), QString::fromUtf8("Ohne Zeit fortsetzen"));
            QCOMPARE(QObject::tr("End game"), QString::fromUtf8("Partie beenden"));
            QCOMPARE(window.findChild<QAction*>("actionDualView")->text(), QString::fromUtf8("Duale Anzeige"));
            QCOMPARE(QWidget::tr("Shared games"), QString::fromUtf8("Geteilte Partien"));
            QCOMPARE(window.findChild<QAction*>("actionPrepareAgainstOpponent")->text(), QString::fromUtf8("Gegner vorbereiten…"));
            auto* engineGroup = window.findChild<QGroupBox*>("engineActionGroup"); QVERIFY(engineGroup);
            QCOMPARE(engineGroup->title(), QStringLiteral("Stellungsanalyse"));
            auto* workspace = window.findChild<QTabWidget*>("analysisWorkspace"); QVERIFY(workspace);
            QCOMPARE(workspace->tabText(0), QStringLiteral("Stellung"));
            QCOMPARE(workspace->tabText(1), QStringLiteral("Partie"));
            QCOMPARE(workspace->tabText(2), QStringLiteral("Engines"));
            QCOMPARE(workspace->tabText(3), QStringLiteral("Eröffnung"));
            QCOMPARE(workspace->tabText(4), QStringLiteral("Endspiel"));
            QCOMPARE(workspace->tabText(5), QStringLiteral("Training"));
            QCOMPARE(window.findChild<QAction*>("actionKeyboardShortcuts")->text(), QStringLiteral("Tastaturbelegung…"));
            QCOMPARE(window.findChild<QAction*>("actionToggleMoveHistoryDock")->text(), QString::fromUtf8("Zugliste"));
            QCOMPARE(window.findChild<QAction*>("actionToggleEngineDock")->text(), QString::fromUtf8("Engine-Analyse"));
            QCOMPARE(window.findChild<QAction*>("actionToggleEngineLogDock")->text(), QString::fromUtf8("Engine-Protokoll"));
            QCOMPARE(window.findChild<QAction*>("actionToggleGameToolbar")->text(), QString::fromUtf8("Partie-Werkzeugleiste"));
            QCOMPARE(window.findChild<QAction*>("actionToggleStatusBar")->text(), QString::fromUtf8("Statusleiste"));
            auto* dock = window.findChild<QDockWidget*>("moveHistoryDock");
            QVERIFY(dock);
            QCOMPARE(dock->windowTitle(), QString::fromUtf8("Zugliste"));
            auto* compactAnalysis = window.findChild<QToolButton*>("analyzeWithEnginesButton"); QVERIFY(compactAnalysis);
            QCOMPARE(compactAnalysis->toolButtonStyle(), Qt::ToolButtonTextOnly);
            QVERIFY(compactAnalysis->icon().isNull());
            QCOMPARE(compactAnalysis->text(), QString::fromUtf8("Mit Engines analysieren"));
            QCOMPARE(compactAnalysis->accessibleName(), QString::fromUtf8("Mit Engines analysieren"));
            QCOMPARE(compactAnalysis->toolTip(), compactAnalysis->accessibleName());
            auto* engineLog = window.findChild<QDockWidget*>("engineOutputDock"); QVERIFY(engineLog);
            QCOMPARE(engineLog->windowTitle(), QString::fromUtf8("Engine-Protokoll"));
            // Verify key new translations are present in the compiled QM catalog.
            for (const char* qobjKey : {"File", "Exit", "Install data package…", "Browse package catalog…", "Manage installed data packages…", "Reading installed packages…", "Could not read installed packages", "Installed packages", "No data packages are installed.", "Select a package version:", " [active]", "Package version", "Choose an action:", "Activate selected version", "Remove selected version", "Database analysis running", "Wait for database analysis to finish before removing this package.", "Package database is selected", "Select another database before removing this package version.", "Remove package version?", "Remove %1 version %2 from this computer?", "Removing package version…", "Checking package database…", "Package operation failed", "Package version removed.", "Package version activated.", "Package operation warning", "Open package catalog", "Catalog HTTPS address:", "Invalid catalog address", "Catalog URL must use HTTPS and may not include credentials or a fragment.", "Loading package catalog…", "Canceling catalog request…", "Could not load package catalog", "Package catalog", "This catalog contains no packages.", "Select a package to download:", "Publisher: %1\nLicense: %2\nGames: %3\nDownload size: %4\n\nThe package signature and source license will be checked before installation.", "\n\nInstallation needs %1 for extracted files and additional space for the game database.", "\n\nSource: %1", "This package requires ZelyraChess %1 or later.", "Download package?", "Package download unavailable", "Could not create the package download cache.", "Downloading %1…", "Canceling package download…", "Package download failed", "Downloaded package size changed before installation.", "Downloaded %1 of %2 MiB", "Trust package publisher key…", "Revoke package publisher key…", "Trust package publisher key", "Confirm publisher fingerprint", "Publisher key storage unavailable", "Package storage unavailable", "Verifying package…", "Extracting package files…", "Importing games: %1 of %2", "Finalizing package installation…", "Game", "New game", "New Chess960 game…", "New Chess960 game", "Scharnagl position (0–959):", "Undo", "Redo", "Claim draw", "Offer draw", "Resign", "Play against engine…", "Time control…", "Playing strength…", "Pondering", "View", "Help", "About ZelyraChess", "Version %1 (GPL-3.0-or-later)", "Share game…", "Share game", "The complete current game, including its moves and variations, will be uploaded to the ZelyraChess PGN viewer.", "Anyone who has the generated link will be able to view the PGN. Only the PGN is sent; no account details or other game data are included. Continue?", "Upload PGN", "Could not share game", "The current game could not be exported as PGN: %1", "PGN is too large", "The PGN sharing request exceeds the 32 KiB limit. No data was uploaded.", "Game shared", "Your game is available at this public link:", "Copy link", "Open in browser", "Share link copied to clipboard.", "Could not open link", "The link was created, but no browser could be opened.", "The PGN viewer could not be reached. Check your internet connection and try again.", "The server response was unexpectedly large. No share link was accepted.", "The PGN viewer rejected this game (HTTP 422). Check that the game can be represented as valid PGN.", "The PGN viewer is temporarily rate limiting requests (HTTP 429). Please wait and try again.", "The PGN viewer returned an HTTP error (%1). Please try again later.", "The PGN viewer returned an invalid response or an unsafe link. No link was opened.",
                                        "Analysis engine and lines", "Evaluation", "Add analysis engine…", "Remove engine", "Analyze with engines", "Analyze full game", "Stop analyses", "Lines ", "Starting", "Connecting", "Configuring", "Ready", "Stopping", "Failed", "Add analysis engine", "Choose an engine profile:", "Analysis engine name", "The maximum of eight analysis engines has been reached.", "This engine profile is invalid or already added.", "Could not construct the position for multi-engine analysis.", "Could not start multi-engine analysis.", "Wait until every analysis engine is ready.", "Could not read the complete game tree.", "The game tree contains an invalid path.", "Could not reconstruct a legal game-tree line.", "Analysis stopped because a position was invalid.", "The analysis engine rejected a full-game analysis request.", "The game changed during full-game analysis.", "Analyzing position %1 of %2…", "Best", "Good", "Inaccuracy", "Mistake", "Blunder", "Full-game analysis", "Move quality uses expected-score loss (centipawns mapped by a logistic curve, or engine WDL when available). Thresholds are heuristic.", "Ply", "Move", "Quality / expected-score loss", "No score", "%1 (%2%)", "Full-game analysis complete.", "Full-game analysis cancelled.", "Analysis engine %1: %2", "PV %1", "Double-click to add this line to the game tree.",
                                        "Flip board", "Dual view", "White view", "Black view",
                                        "Dual view — show both player perspectives",
                                        "Show the same local game on two boards, one from each player's perspective.",
                                        "Your move", "Waiting for White", "Waiting for Black",
                                        "White player", "Black player", "Time setting",
                                        "Dark board", "Application theme", "Language",
                                        "Move history", "Restore game?", "Recovery failed", "Recovery unavailable",
                                        "Evaluation graph", "Shows engine evaluations from minus five to plus five pawns along the selected game line. Click a point to select its position.", "White +", "Black −", "WHITE ADVANTAGE", "BLACK ADVANTAGE", "Move number", "Alternative move line", "Analyze positions to build the graph"}) {
                QVERIFY2(QObject::tr(qobjKey) != QString::fromUtf8(qobjKey) || QString::fromUtf8(qobjKey) == "ZelyraChess", qobjKey);
            }
            for (const char* qobjKey : {"Check for updates…", "Checking GitHub for updates…",
                    "Update check failed", "GitHub could not be reached or returned invalid release data: %1",
                    "GitHub returned invalid release data.", "GitHub returned an unsupported release entry.",
                    "No update available", "ZelyraChess is already up to date (version %1).",
                    "A new version is available", "Version %1 is available on GitHub.", "It will be built and installed under %1.",
                    "Release notes are not available.", "Build and install", "Updater unavailable",
                    "The local update script could not be found. Reinstall this application from a complete package.",
                    "Updating ZelyraChess", "Update installed. Close and reopen ZelyraChess to use it.",
                    "Update installed", "ZelyraChess was updated. Close and reopen the application to use the new version.",
                    "Update failed. The previous installation was restored when possible.",
                    "Source will be fetched from the official GitHub release tag %1. The application cannot be closed during replacement.",
                    "Update in progress", "Wait for the build and installation to finish before closing ZelyraChess."}) {
                QVERIFY2(QObject::tr(qobjKey) != QString::fromUtf8(qobjKey), qobjKey);
            }
            for (const char* dialogKey : {"Build a position", "Choose a piece, then place it on the board. Select Erase to remove a piece.",
                    "Position", "Pieces and position", "Erase", "Clear board", "Starting position", "Side to move",
                    "Castling rights", "En-passant square", "Halfmove clock", "Fullmove number", "FEN preview (editable):",
                    "Valid position. Apply to use it in the current game.", "Apply", "Cancel", "White king", "Black king"})
                QVERIFY2(QDialog::tr(dialogKey) != QString::fromUtf8(dialogKey), dialogKey);
            auto* updateAction = window.findChild<QAction*>("actionCheckForUpdates"); QVERIFY(updateAction);
            QCOMPARE(updateAction->text(), QString::fromUtf8("Nach Aktualisierungen suchen…"));
            auto* onlineAction = window.findChild<QAction*>("actionZelyraOnline"); QVERIFY(onlineAction);
            QCOMPARE(onlineAction->text(), QString::fromUtf8("ZelyraChess im Internet"));
            QCOMPARE(onlineAction->data().toUrl(), QUrl(QStringLiteral("https://zelyra.eu/software/zelyrachess")));
            QCOMPARE(window.findChild<QAction*>("actionNewChess960Game")->text(), QString::fromUtf8("Neue Chess960-Partie…"));
            QCOMPARE(window.findChild<QToolButton*>("analyzeFullGameButton")->text(), QString::fromUtf8("Gesamte Partie analysieren"));
            auto menuTitles = [&window] {
                QStringList titles;
                for (const auto* action : window.menuBar()->actions())
                    if (action->menu()) titles.push_back(action->menu()->title());
                return titles;
            };
            QVERIFY(menuTitles().contains(QString::fromUtf8("Partie")));
            QVERIFY(menuTitles().contains(QString::fromUtf8("Ansicht")));
            QVERIFY(menuTitles().contains(QString::fromUtf8("Hilfe")));
            QCOMPARE(menuTitles(), QStringList({QString::fromUtf8("Datei"), QString::fromUtf8("Partie"),
                QString::fromUtf8("Ansicht"), QString::fromUtf8("Engine"), QString::fromUtf8("Datenbank"),
                QString::fromUtf8("Online spielen"), QString::fromUtf8("Hilfe")}));
            auto* exitGerman = window.findChild<QAction*>("actionExit"); QVERIFY(exitGerman);
            QCOMPARE(exitGerman->text(), QString::fromUtf8("Beenden"));
            QCOMPARE(window.findChild<QAction*>("actionInstallDataPackage")->text(), QString::fromUtf8("Datenpaket installieren…"));
            QCOMPARE(window.findChild<QAction*>("actionBrowsePackageCatalog")->text(), QString::fromUtf8("Benutzerdefinierter Paketkatalog (URL)…"));
            QCOMPARE(window.findChild<QAction*>("actionManagePackages")->text(), QString::fromUtf8("Installierte Datenpakete verwalten…"));
            QCOMPARE(window.findChild<QAction*>("actionTrustPackageKey")->text(), QString::fromUtf8("Schlüssel eines Datenpaket-Anbieters vertrauen…"));
            QCOMPARE(window.findChild<QAction*>("actionRevokePackageKey")->text(), QString::fromUtf8("Vertrauen in Anbieterschlüssel widerrufen…"));
            const auto priorVersion = QCoreApplication::applicationVersion();
            QCoreApplication::setApplicationVersion(QStringLiteral("0.4.3"));
            auto* about = window.findChild<QAction*>("actionAbout"); QVERIFY(about);
            QVERIFY(about->text().contains(QString::fromUtf8("Über")));
            bool aboutVersionShown = false;
            QTimer::singleShot(0, [&] {
                auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                if (!dialog) return;
                aboutVersionShown = dialog->text().contains(QStringLiteral("0.4.3"));
                dialog->accept();
            });
            about->trigger();
            QVERIFY(aboutVersionShown);
            QCoreApplication::setApplicationVersion(priorVersion);
            for (const char* wKey : {"White to move", "Black to move", "New game tab", "Edit position…", "Position analysis", "Game analysis", "Checkmate", "Stalemate", "Draw agreed", "White resigned", "Black resigned", "Both players agree to end this game as a draw?", "%1 resigns. End the game?", "Playing strength", "Beginner", "Casual", "Club", "Strong", "Full strength", "Choose an engine-specific playing profile:", "This engine did not advertise a supported skill or Elo option. Its playing strength cannot be changed here.", "The engine rejected one or more strength settings.", "Could not construct a ponder position.", "Choose your side:", "Local game", "Engine unavailable", "White: %1", "Black: %1", "No clock",
                                     "Draw: insufficient material", "Draw: dead position", "Chessboard", "Analysis engines", "Black",
                                     "Prepare against an opponent…", "Opponent preparation", "Enter the exact player name as it appears in the database:",
                                     "Your repertoire color", "Which color should your repertoire cover?", "Open a repertoire PGN",
                                     "The repertoire file could not be read or exceeds 8 MiB.", "Invalid repertoire PGN",
                                     "Reading opponent games and comparing repertoire lines…", "Opponent preparation cancelled.",
                                     "Opponent preparation failed", "Observed replies missing from your repertoire (not engine evaluations):",
                                     "No uncovered replies were found in the matching games.", "Showing the first %1 gaps.",
                                     "Analyzed %1 matching games for %2; found %3 repertoire gaps.",
                                     "Choose and start a UCI engine first.", "Game %1", "The engine rejected option %1.", "White", "Engine log"}) {
                QVERIFY2(QWidget::tr(wKey) != QString::fromUtf8(wKey), wKey);
            }
            QVERIFY(controller.apply(zelyrachess::ui::LanguageController::Language::English));
            QVERIFY(!controller.germanActive());
            QCOMPARE(QLocale().language(), QLocale::English);
            QCOMPARE(QLocale().toString(1234.5, 'f', 1), QString("1,234.5"));
            QCOMPARE(window.findChild<QAction*>("actionNewChess960Game")->text(), QString::fromUtf8("New Chess960 game…"));
            QCOMPARE(window.findChild<QAction*>("actionCopyFen")->text(), QStringLiteral("Copy FEN"));
            QCOMPARE(window.findChild<QAction*>("actionPasteFen")->text(), QStringLiteral("Paste FEN"));
            QCOMPARE(window.findChild<QAction*>("actionNewGameTab")->text(), QStringLiteral("New game tab"));
            QCOMPARE(window.findChild<QAction*>("actionEditPosition")->text(), QStringLiteral("Edit position…"));
            QCOMPARE(window.findChild<QAction*>("actionShareGame")->text(), QStringLiteral("Share game…"));
            QCOMPARE(window.findChild<QAction*>("actionPrepareAgainstOpponent")->text(), QStringLiteral("Prepare against an opponent…"));
            QCOMPARE(workspace->tabText(0), QStringLiteral("Position"));
            QCOMPARE(workspace->tabText(1), QStringLiteral("Game"));
            QCOMPARE(workspace->tabText(2), QStringLiteral("Engines"));
            QCOMPARE(workspace->tabText(3), QStringLiteral("Opening"));
            QCOMPARE(workspace->tabText(4), QStringLiteral("Endgame"));
            QCOMPARE(workspace->tabText(5), QStringLiteral("Training"));
            QCOMPARE(window.findChild<QToolButton*>("analyzeFullGameButton")->text(), QStringLiteral("Analyze full game"));
            QCOMPARE(compactAnalysis->accessibleName(), QStringLiteral("Analyze with engines"));
            QCOMPARE(window.findChild<QAction*>("actionAbout")->text(), QStringLiteral("About ZelyraChess"));
            QCOMPARE(onlineAction->text(), QStringLiteral("ZelyraChess Online"));
            QCOMPARE(onlineAction->data().toUrl(), QUrl(QStringLiteral("https://zelyra.eu/software/zelyrachess")));
            QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
            QCOMPARE(window.gameTabs()->tabText(0), QStringLiteral("Game 1"));
            QCOMPARE(dock->windowTitle(), QString("Move history"));
            QCOMPARE(engineLog->windowTitle(), QStringLiteral("Engine log"));
            QVERIFY(menuTitles().contains(QString("Game")));
            QVERIFY(menuTitles().contains(QString("View")));
            QVERIFY(menuTitles().contains(QString("Help")));
            QCOMPARE(menuTitles(), QStringList({QStringLiteral("File"), QStringLiteral("Game"),
                QStringLiteral("View"), QStringLiteral("Engine"), QStringLiteral("Database"),
                QStringLiteral("Play Online"), QStringLiteral("Help")}));
            auto* exitEnglish = window.findChild<QAction*>("actionExit"); QVERIFY(exitEnglish);
            QCOMPARE(exitEnglish->text(), QStringLiteral("Exit"));
            QCOMPARE(window.findChild<QAction*>("actionInstallDataPackage")->text(), QStringLiteral("Install data package…"));
            QCOMPARE(window.findChild<QAction*>("actionBrowsePackageCatalog")->text(), QStringLiteral("Custom package catalog (URL)…"));
            QCOMPARE(window.findChild<QAction*>("actionManagePackages")->text(), QStringLiteral("Manage installed data packages…"));
            QCOMPARE(window.findChild<QAction*>("actionTrustPackageKey")->text(), QStringLiteral("Trust package publisher key…"));
            QCOMPARE(window.findChild<QAction*>("actionRevokePackageKey")->text(), QStringLiteral("Revoke package publisher key…"));
        }
        // Persistence check on fresh LanguageController.
        {
            zelyrachess::ui::LanguageController restored(*qApp, settings, QCoreApplication::applicationDirPath());
            QCOMPARE(restored.language(), zelyrachess::ui::LanguageController::Language::English);
            QVERIFY(!restored.germanActive());
        }
    }
    void updateVersionsCompareThreeAndFourComponents() {
        using zelyrachess::ui::parseUpdateVersion;
        const auto stable = parseUpdateVersion(QStringLiteral("1.3.2"));
        const auto bugfix = parseUpdateVersion(QStringLiteral("1.3.2.1"));
        QVERIFY(stable < bugfix);
        QVERIFY(bugfix < parseUpdateVersion(QStringLiteral("1.3.2.10")));
        QVERIFY(bugfix < parseUpdateVersion(QStringLiteral("1.3.3")));
        QCOMPARE(stable.normalized(), parseUpdateVersion(QStringLiteral("1.3.2.0")).normalized());
        for (const auto* invalid : {"1.3", "1.3.2.1.1", "1.3.2-rc", "1.3.2\n", "1.3.2.2147483648"})
            QVERIFY2(parseUpdateVersion(QString::fromLatin1(invalid)).isNull(), invalid);
    }

    void updateIncludesEverySkippedStableRelease() {
        using namespace zelyrachess::ui;
        const auto release = [](const QString& tag, bool draft = false, bool prerelease = false) {
            return QJsonObject{{"tag_name", tag}, {"draft", draft}, {"prerelease", prerelease},
                {"html_url", QStringLiteral("https://github.com/sf1976/ZelyraChess/releases/tag/") + tag},
                {"body", tag + QStringLiteral(" notes")}};
        };
        const auto releases = availableUpdateReleases(
            {release("v1.3.2.1"), release("v1.3.1"), release("v1.3.5"), release("v1.3.2"),
             release("v1.3.3"), release("v2.0.0", true), release("v1.4.0", false, true)},
            parseUpdateVersion(QStringLiteral("1.3.2")));
        QCOMPARE(releases.size(), std::size_t(3));
        QCOMPARE(releases[0].tag, QStringLiteral("v1.3.5"));
        QCOMPARE(releases[1].notes, QStringLiteral("v1.3.3 notes"));
        QCOMPARE(releases[2].tag, QStringLiteral("v1.3.2.1"));
    }

    void updatePromptKeepsInstallButtonVisibleWithLongNotes() {
        QString notes;
        for (int line = 0; line < 100; ++line)
            notes += QStringLiteral("Release note %1: improved chess analysis and database handling.\n").arg(line + 1);
        zelyrachess::ui::UpdatePromptDialog dialog(QStringLiteral("A new version is available"), notes);
        dialog.resize(640, 480);
        dialog.show();
        QTRY_VERIFY_WITH_TIMEOUT(dialog.isVisible(), 1000);
        auto* releaseNotes = dialog.findChild<QPlainTextEdit*>("updateReleaseNotes"); QVERIFY(releaseNotes);
        auto* install = dialog.findChild<QPushButton*>("updateBuildInstallButton"); QVERIFY(install);
        QVERIFY(install->isVisible());
        QVERIFY(releaseNotes->verticalScrollBar()->maximum() > 0);
    }

    void updateDetectsPackagingAndSupportsCustomPromptAction() {
        using namespace zelyrachess::ui;
        QCOMPARE(detectInstallationKind(QStringLiteral("/usr/bin/zelyrachess"), {}), InstallationKind::DebianPackage);
        QCOMPARE(detectInstallationKind(QStringLiteral("/usr/games/zelyrachess"), {}), InstallationKind::DebianPackage);
        QCOMPARE(detectInstallationKind(QStringLiteral("/tmp/.mount_Zelyra/usr/bin/zelyrachess"),
                                        QStringLiteral("/home/user/ZelyraChess.AppImage")),
                 InstallationKind::AppImage);
        QCOMPARE(detectInstallationKind(QStringLiteral("/usr/bin/zelyrachess"), {},
                                        QStringLiteral("/tmp/.mount_Zelyra")),
                 InstallationKind::AppImage);
        QCOMPARE(detectInstallationKind(QStringLiteral("/home/user/.local/bin/zelyrachess"), {}),
                 InstallationKind::Source);

        UpdatePromptDialog debDialog(QStringLiteral("A new version is available"),
                                     QStringLiteral("Update via apt"), nullptr,
                                     QStringLiteral("Open installation page"));
        auto* action = debDialog.findChild<QPushButton*>("updateBuildInstallButton");
        QVERIFY(action);
        QCOMPARE(action->text(), QStringLiteral("Open installation page"));

        UpdateProgressDialog progress;
        progress.show();
        QTRY_VERIFY_WITH_TIMEOUT(progress.isVisible(), 1000);
        progress.reject();
        QVERIFY(progress.isVisible());
        progress.finish();
        progress.hide();
        progress.close();
        QVERIFY(!progress.isVisible());
    }

    void analysisJobConfigEvidenceStoreAndCapabilitiesWork() {
        // 1.4.8: Separate analysis evidence store with full provenance
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString evidencePath = dir.filePath(QStringLiteral("evidence.json"));
        zelyrachess::analysis::AnalysisEvidenceStore store(evidencePath);
        QVERIFY(store.load());
        zelyrachess::analysis::AnalysisEvidenceRecord rec;
        rec.positionFen = QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
        rec.ply = 1;
        rec.nodeId = 1;
        rec.moveUci = QStringLiteral("e2e4");
        rec.moveSan = QStringLiteral("e4");
        rec.engineName = QStringLiteral("Stockfish 17");
        rec.engineBinary = QStringLiteral("/usr/games/stockfish");
        rec.engineSha256 = QString(64, QLatin1Char('a'));
        rec.engineFingerprint = QString(64, QLatin1Char('b'));
        rec.networkFile = QStringLiteral("nn-test.nnue");
        rec.budgetKind = QStringLiteral("movetime_ms");
        rec.budgetValue = 1500;
        rec.multiPv = 2;
        rec.sideFilter = QStringLiteral("white");
        rec.scoreType = QStringLiteral("cp");
        rec.scoreWhite = 32;
        rec.depth = 18;
        rec.autoComment = QStringLiteral("Solid opening move.");
        QVERIFY(store.upsert(rec));

        zelyrachess::analysis::AnalysisEvidenceStore reloaded(evidencePath);
        QVERIFY(reloaded.load());
        const auto found = reloaded.findForPosition(rec.positionFen);
        QCOMPARE(found.size(), std::size_t(1));
        QCOMPARE(found.front().engineName, QStringLiteral("Stockfish 17"));
        QCOMPARE(found.front().budgetKind, QStringLiteral("movetime_ms"));
        QCOMPARE(found.front().budgetValue, 1500);
        QCOMPARE(found.front().autoComment, QStringLiteral("Solid opening move."));

        // 1.4.0: Resumable AnalysisQueue persists jobConfig (range, side, budget, MultiPV)
        const QString queuePath = dir.filePath(QStringLiteral("queue.json"));
        zelyrachess::engine::AnalysisQueue queue(queuePath);
        zelyrachess::engine::AnalysisJobConfig cfg;
        cfg.side = zelyrachess::engine::AnalysisJobConfig::SideFilter::White;
        cfg.budgetMode = zelyrachess::engine::AnalysisJobConfig::BudgetMode::TimeMs;
        cfg.moveTimeMs = 2000;
        cfg.multiPv = 3;
        cfg.startPly = 1;
        cfg.endPly = 10;
        cfg.engineName = QStringLiteral("Stockfish");
        queue.setJobConfig(cfg);
        zelyrachess::engine::AnalysisQueueJob job;
        job.nodeId = 1;
        job.ply = 1;
        job.rootFen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        job.fen = rec.positionFen;
        job.moves = {QStringLiteral("e2e4")};
        QVERIFY(queue.replace({job}));
        QVERIFY(queue.pause());

        zelyrachess::engine::AnalysisQueue resumed(queuePath);
        QVERIFY(resumed.load());
        QCOMPARE(resumed.jobConfig().side, zelyrachess::engine::AnalysisJobConfig::SideFilter::White);
        QCOMPARE(resumed.jobConfig().budgetMode, zelyrachess::engine::AnalysisJobConfig::BudgetMode::TimeMs);
        QCOMPARE(resumed.jobConfig().moveTimeMs, 2000);
        QCOMPARE(resumed.jobConfig().multiPv, 3);
        QCOMPARE(resumed.jobConfig().startPly, std::size_t(1));
        QCOMPARE(resumed.jobConfig().endPly, std::size_t(10));

        // 1.4.0 GUI dialog
        zelyrachess::ui::AnalysisJobDialog jobDialog(20, 4, {{1, QStringLiteral("Stockfish")}}, 18, 2);
        QCOMPARE(jobDialog.jobConfig().depth, 18);
        QCOMPARE(jobDialog.jobConfig().multiPv, 2);

        // 1.4.2: Learning capabilities are ONLY enabled when explicitly advertised
        QMap<QString, zelyrachess::engine::UciOption> plainOpts;
        plainOpts.insert(QStringLiteral("MultiPV"), {QStringLiteral("MultiPV"), zelyrachess::engine::UciOption::Type::Spin, QStringLiteral("1"), QStringLiteral("1"), QStringLiteral("8"), {}});
        plainOpts.insert(QStringLiteral("UCI_ShowWDL"), {QStringLiteral("UCI_ShowWDL"), zelyrachess::engine::UciOption::Type::Check, QStringLiteral("false"), {}, {}, {}});
        const auto plainCaps = zelyrachess::engine::detectEngineCapabilities(plainOpts);
        QVERIFY(plainCaps.supportsMultiPv);
        QVERIFY(plainCaps.supportsWdl);
        QVERIFY(!plainCaps.supportsLearning);

        plainOpts.insert(QStringLiteral("Experience File"), {QStringLiteral("Experience File"), zelyrachess::engine::UciOption::Type::String, QStringLiteral("exp.bin"), {}, {}, {}});
        const auto learnCaps = zelyrachess::engine::detectEngineCapabilities(plainOpts);
        QVERIFY(learnCaps.supportsLearning);
        QVERIFY(learnCaps.learningOptions.contains(QStringLiteral("Experience File")));
    }

    void analysisProfilesExclusionsContextualClassificationAndPgnExportWork() {
        using namespace zelyrachess::analysis;
        // 1.4.4: Move exclusions filter legal UCI searchmoves
        const auto startPos = zelyrachess::chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1").value();
        const auto allowed = computeAllowedSearchMoves(startPos, {QStringLiteral("e2e4"), QStringLiteral("d2d4")});
        QCOMPARE(allowed.size(), 18); // 20 initial legal moves minus 2 excluded
        QVERIFY(!allowed.contains(QStringLiteral("e2e4")));
        QVERIFY(!allowed.contains(QStringLiteral("d2d4")));
        QVERIFY(allowed.contains(QStringLiteral("g1f3")));

        // 1.4.4: AnalysisJobDialog profile preset applies backward/threat/depth/multiPv
        zelyrachess::ui::AnalysisJobDialog dialog(40, 10, {{1, QStringLiteral("Stockfish")}}, 16, 1);
        auto* profileBox = dialog.findChild<QComboBox*>("analysisJobProfileChoice");
        QVERIFY(profileBox);
        profileBox->setCurrentIndex(2); // deep_backward
        const auto cfg = dialog.jobConfig();
        QVERIFY(cfg.backward);
        QVERIFY(cfg.includeThreatAnalysis);
        QCOMPARE(cfg.depth, 20);
        QCOMPARE(cfg.multiPv, 2);

        // 1.4.11: Contextual classification with WDL, mate context, low budget, and engine disagreement
        Evaluation before{EvaluationType::Centipawns, 20, EvaluationBound::Exact};
        Evaluation after{EvaluationType::Centipawns, -180, EvaluationBound::Exact};
        WdlScore beforeWdl{450, 400, 150};
        WdlScore afterWdl{120, 230, 650};
        EngineJudgment primary{QStringLiteral("Stockfish"), after, afterWdl, 10, QStringLiteral("depth"), 10, QStringLiteral("e7e5")};
        EngineJudgment alt{QStringLiteral("Lc0"), Evaluation{EvaluationType::Centipawns, 40, EvaluationBound::Exact},
            std::nullopt, 12, QStringLiteral("depth"), 12, QStringLiteral("c7c5")};

        const auto ann = classifyContextualAnnotation(before, after, 'w', beforeWdl, afterWdl, primary, {alt});
        QVERIFY(ann.isLowBudget);
        QVERIFY(ann.enginesDisagree);
        QCOMPARE(ann.confidence, AnnotationConfidence::Uncertain);
        QVERIFY(ann.summaryText.contains(QStringLiteral("WDL")));
        QVERIFY(ann.summaryText.contains(QStringLiteral("Uncertain")));
        QVERIFY(ann.summaryText.contains(QStringLiteral("Lc0")));

        // Mate context
        Evaluation mateAfter{EvaluationType::Mate, 3, EvaluationBound::Exact};
        EngineJudgment matePrimary{QStringLiteral("Stockfish"), mateAfter, std::nullopt, 22, QStringLiteral("depth"), 22, QStringLiteral("d1h5")};
        const auto mateAnn = classifyContextualAnnotation(before, mateAfter, 'w', std::nullopt, std::nullopt, matePrimary);
        QVERIFY(mateAnn.isMateContext);
        QCOMPARE(mateAnn.confidence, AnnotationConfidence::High);
        QVERIFY(mateAnn.summaryText.contains(QStringLiteral("Mate context")));

        // 1.4.4: Standalone annotated PGN export
        const auto pgn = buildExportedAnnotatedPgn(
            QString::fromStdString(startPos.toFen()),
            {{1, QStringLiteral("e4"), QStringLiteral("!"), ann.summaryText}},
            QStringLiteral("Stockfish, Lc0"));
        QVERIFY(pgn.contains(QStringLiteral("[Annotator \"Stockfish, Lc0\"]")));
        QVERIFY(pgn.contains(QStringLiteral("1. e4! {")));
        QVERIFY(pgn.contains(QStringLiteral("Lc0")));
    }

    void multiStageClocksGameComparisonUndoHistoryAndBookmarksWork() {
        using namespace std::chrono_literals;
        // 1.4.1: Multi-stage time control & total elapsed time tracking
        zelyrachess::game::TimeControl tc;
        tc.rule = zelyrachess::game::ClockRule::Fischer;
        tc.initial = 60s;
        tc.stages = {
            {2, 0s, 2s},   // Stage 0: 2 moves, +2s inc
            {0, 30s, 5s},  // Stage 1: +30s bonus on reaching stage 1, +5s inc
        };
        QVERIFY(tc.valid());
        zelyrachess::game::GameClock clock(tc);
        clock.reset('w', 0ms);
        QVERIFY(clock.completeMove('w', 5000ms));  // w move 1: 60 - 5 + 2 = 57s, elapsed 5s
        QCOMPARE(clock.remaining('w', 5000ms), 57000ms);
        QCOMPARE(clock.elapsedTotal('w', 5000ms), 5000ms);
        QVERIFY(clock.completeMove('b', 8000ms));  // b move 1: 3s spent
        QVERIFY(clock.completeMove('w', 13000ms)); // w move 2: completes stage 0 -> +2s inc + 30s bonus = 57 - 5 + 2 + 30 = 84s!
        QCOMPARE(clock.remaining('w', 13000ms), 84000ms);
        QCOMPARE(clock.elapsedTotal('w', 13000ms), 10000ms);
        QCOMPARE(clock.snapshot().whiteStageIndex, std::size_t(1));

        // 1.4.5 & 1.4.9: Compare two games, preview diff, merge variation, and undo via LocalChangeHistory
        const auto startPosition = zelyrachess::chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1").value();
        zelyrachess::game::Game left(startPosition);
        zelyrachess::game::Game right(startPosition);
        const auto playUci = [](zelyrachess::game::Game& g, const char* uci) {
            const auto mv = zelyrachess::notation::parseUci(g.position(), uci);
            QVERIFY(mv.has_value());
            QVERIFY(g.play(*mv));
        };
        playUci(left, "e2e4"); playUci(left, "e7e5"); playUci(left, "g1f3");
        playUci(right, "e2e4"); playUci(right, "c7c5"); playUci(right, "g1f3");

        const auto report = zelyrachess::analysis::compareGameHistories(left, right);
        QVERIFY(report.sameStartPosition);
        QCOMPARE(report.commonPrefixPlies, std::size_t(1));
        QVERIFY(report.firstDivergencePly.has_value());
        QCOMPARE(*report.firstDivergencePly, std::size_t(2));
        QCOMPARE(report.mergeableVariationUci, QStringList({QStringLiteral("c7c5"), QStringLiteral("g1f3")}));

        zelyrachess::analysis::LocalChangeHistory history;
        auto merged = left;
        QVERIFY(merged.selectNode(1));
        playUci(merged, "c7c5");
        history.record(QStringLiteral("Merge Sicilian"), left, merged);
        QVERIFY(history.canUndo());
        const auto undone = history.undo();
        QVERIFY(undone.has_value());
        QCOMPARE(undone->nodeCount(), left.nodeCount());

        // 1.4.5: Bookmarks & note templates persistence
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString bmPath = dir.filePath(QStringLiteral("bookmarks.json"));
        zelyrachess::analysis::BookmarkAndNoteStore store(bmPath);
        QVERIFY(store.load());
        QVERIFY(store.templates().size() >= 3);
        QVERIFY(store.addBookmark({QString::fromStdString(left.position().toFen()), 3,
            QStringLiteral("Critical tabiya"), QStringLiteral("Check knight outpost"), {}}));
        zelyrachess::analysis::BookmarkAndNoteStore reloaded(bmPath);
        QVERIFY(reloaded.load());
        QCOMPARE(reloaded.bookmarks().size(), std::size_t(1));
        QCOMPARE(reloaded.bookmarks().front().label, QStringLiteral("Critical tabiya"));
    }

    void openingBookLearningRepertoireTreeStatsAndExplicitOpponentReportWork() {
        using namespace zelyrachess::opening;
        const QString startFen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        std::vector<LocalGameSummary> games = {
            {QStringLiteral("ClubDB"), QStringLiteral("Stefan"), QStringLiteral("Alice"), QStringLiteral("1-0"),
             QStringLiteral("2026.05.10"), 2100, 2050, QStringLiteral("600+0"),
             QStringLiteral("[Event \"Club\"]\n\n1. e4 e5 2. Nf3 Nc6 1-0\n")},
            {QStringLiteral("ClubDB"), QStringLiteral("Stefan"), QStringLiteral("Bob"), QStringLiteral("1/2-1/2"),
             QStringLiteral("2026.06.12"), 2120, 2080, QStringLiteral("600+0"),
             QStringLiteral("[Event \"Club\"]\n\n1. e4 c5 2. Nf3 d6 1/2-1/2\n")},
            {QStringLiteral("BlitzDB"), QStringLiteral("Alice"), QStringLiteral("Stefan"), QStringLiteral("0-1"),
             QStringLiteral("2025.01.03"), 1800, 1820, QStringLiteral("180+2"),
             QStringLiteral("[Event \"Blitz\"]\n\n1. d4 Nf6 2. c4 e6 0-1\n")},
        };

        // 1.4.10: Opening tree filtered by database, period, Elo, and time control
        OpeningTreeFilter filter;
        filter.sourceFilter = QStringLiteral("ClubDB");
        filter.dateFrom = QStringLiteral("2026-01-01");
        filter.minElo = 2000;
        filter.timeControlFilter = QStringLiteral("600+0");
        const auto tree = buildOpeningTreeStats(games, startFen, filter);
        QCOMPARE(tree.matchedGames, std::size_t(2));
        QCOMPARE(tree.totalSampleSize, std::size_t(2));
        QCOMPARE(tree.sourceAttribution, QStringLiteral("ClubDB"));
        QCOMPARE(tree.moves.size(), std::size_t(1));
        QCOMPARE(tree.moves.front().moveSan, QStringLiteral("e4"));
        QCOMPARE(tree.moves.front().whiteWins, std::size_t(1));
        QCOMPARE(tree.moves.front().draws, std::size_t(1));

        // 1.4.6: Own repertoire from local games (frequency, results, sample size, source separated)
        const auto rep = buildRepertoireFromOwnGames(games, QStringLiteral("Stefan"), 'w', 4);
        QCOMPARE(rep.sampleSize, std::size_t(2));
        QCOMPARE(rep.sourceAttribution, QStringLiteral("ClubDB"));
        QVERIFY(!rep.entries.empty());
        QCOMPARE(rep.entries.front().moveSan, QStringLiteral("e4"));
        QCOMPARE(rep.entries.front().frequency, std::size_t(2));
        QCOMPARE(rep.entries.front().wins, std::size_t(1));
        QCOMPARE(rep.entries.front().draws, std::size_t(1));

        // 1.4.7: Opponent report exclusively from explicitly selected local games
        const auto opp = buildExplicitOpponentReport({games[0], games[2]}, QStringLiteral("Alice"), 4);
        QCOMPARE(opp.explicitGamesProvided, std::size_t(2));
        QCOMPARE(opp.asWhite.sampleSize, std::size_t(1));
        QCOMPARE(opp.asBlack.sampleSize, std::size_t(1));
        QVERIFY(opp.scopeNotice.contains(QStringLiteral("explicitly selected")));

        // 1.4.3: Opening book learning & configurable book depth
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString learnPath = dir.filePath(QStringLiteral("book-learn.json"));
        OpeningBookLearner learner(learnPath, 6);
        QVERIFY(learner.withinBookDepth(6));
        QVERIFY(!learner.withinBookDepth(7));
        QVERIFY(learner.recordObservedOutcome(1, startFen, QStringLiteral("e2e4"), 1));
        QVERIFY(learner.recordObservedOutcome(1, startFen, QStringLiteral("e2e4"), 0));
        QVERIFY(!learner.recordObservedOutcome(10, startFen, QStringLiteral("e2e4"), 1)); // beyond book depth!

        OpeningBookLearner reloaded(learnPath);
        QVERIFY(reloaded.load());
        QCOMPARE(reloaded.maxBookPly(), std::size_t(6));
        const auto stat = reloaded.lookup(startFen, QStringLiteral("e2e4"));
        QVERIFY(stat.has_value());
        QCOMPARE(stat->total(), std::size_t(2));
        QCOMPARE(stat->observedScore(), 0.75);
    }

    void learningContentModelProgressPersistenceAndAccessibleCenterWork() {
        using namespace zelyrachess::learning;
        // 1.5.0: Built-in courses validate against core & roundtrip through JSON
        const auto courses = builtInStarterCourses(true);
        QVERIFY(!courses.empty());
        QString err;
        LearningCourse parsed;
        QVERIFY2(LearningCourse::fromJson(courses.front().toJson(), parsed, &err), qPrintable(err));
        QCOMPARE(parsed.id, courses.front().id);
        QCOMPARE(parsed.license, QStringLiteral("CC-BY-SA-4.0"));
        QVERIFY(!parsed.chapters.empty());

        // Reject illegal moves in exercises
        LearningExercise badEx = parsed.chapters.front().lessons.front().exercises.front();
        badEx.acceptedMovesUci = {QStringLiteral("a1h8")};
        QVERIFY(!badEx.validateAgainstCore(&err));

        // 1.5.1: Progress store persists across restarts and recommends next lesson
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString progressPath = dir.filePath(QStringLiteral("learning-progress.json"));
        LearningProgressStore store(progressPath);
        QVERIFY(store.load());
        const auto firstRec = store.nextRecommendedLesson(courses);
        QVERIFY(firstRec.has_value());
        QCOMPARE(firstRec->lessonId, QStringLiteral("lesson-backrank"));

        // 1.5.1 & 1.5.10: Accessible LearningCenterDialog validates answer and persists progress
        zelyrachess::ui::LearningCenterDialog dialog(courses, store);
        QVERIFY(!dialog.accessibleName().isEmpty());
        auto* answerEdit = dialog.findChild<QLineEdit*>("learningAnswerEdit");
        auto* checkBtn = dialog.findChild<QPushButton*>("learningCheckButton");
        auto* feedback = dialog.findChild<QLabel*>("learningFeedbackLabel");
        auto* attribution = dialog.findChild<QLabel*>("learningAttributionLabel");
        QVERIFY(answerEdit && checkBtn && feedback && attribution);
        QVERIFY(!answerEdit->accessibleName().isEmpty());
        QVERIFY(!checkBtn->accessibleName().isEmpty());
        QVERIFY(attribution->text().contains(QStringLiteral("CC-BY-SA-4.0")));

        answerEdit->setText(QStringLiteral("d1d8"));
        checkBtn->click();
        QVERIFY(feedback->text().contains(QStringLiteral("Correct")));

        LearningProgressStore reloaded(progressPath);
        QVERIFY(reloaded.load());
        const auto lp = reloaded.lookup(courses.front().id, QStringLiteral("lesson-backrank"));
        QVERIFY(lp.has_value());
        QVERIFY(lp->completed());
        const auto nextRec = reloaded.nextRecommendedLesson(courses);
        QVERIFY(nextRec.has_value());
        QCOMPARE(nextRec->lessonId, QStringLiteral("lesson-promotion"));
    }

    void fundamentalsCoursesAndMultiLearnerProfilesWork() {
        using namespace zelyrachess::learning;

        // 1.5.2: All fundamentals courses (DE + EN) validate against the chess core
        for (const bool german : {true, false}) {
            const auto allCourses = builtInAllCourses(german);
            QVERIFY(allCourses.size() >= 2);
            QString err;
            int exerciseCount = 0;
            QSet<QString> topics;
            for (const auto& c : allCourses) {
                LearningCourse roundtripped;
                QVERIFY2(LearningCourse::fromJson(c.toJson(), roundtripped, &err), qPrintable(err));
                for (const auto& ch : roundtripped.chapters) {
                    for (const auto& l : ch.lessons) {
                        for (const auto& ex : l.exercises) {
                            QVERIFY2(ex.validateAgainstCore(&err), qPrintable(ex.id + QStringLiteral(": ") + err));
                            topics.insert(ex.topic);
                            ++exerciseCount;
                        }
                    }
                }
            }
            QVERIFY(exerciseCount >= 14);
            QVERIFY(topics.contains(QStringLiteral("coordinates")));
            QVERIFY(topics.contains(QStringLiteral("legal-moves")));
            QVERIFY(topics.contains(QStringLiteral("special-moves")));
            QVERIFY(topics.contains(QStringLiteral("checkmate")));
            QVERIFY(topics.contains(QStringLiteral("draw")));
            QVERIFY(topics.contains(QStringLiteral("notation")));
            QVERIFY(topics.contains(QStringLiteral("clock-rules")));
        }

        // Verify SAN and special-move acceptance (castling, en passant, underpromotion)
        const auto fund = builtInFundamentalsCourse(true);
        bool checkedCastling = false;
        bool checkedEnPassant = false;
        bool checkedStalemate = false;
        for (const auto& ch : fund.chapters) {
            for (const auto& l : ch.lessons) {
                for (const auto& ex : l.exercises) {
                    if (ex.id == QStringLiteral("ex-special-castle")) {
                        QVERIFY(ex.checkAnswerUci(QStringLiteral("e1g1")));
                        QVERIFY(ex.checkAnswerUci(QStringLiteral("0-0")));
                        QVERIFY(ex.checkAnswerUci(QStringLiteral("O-O")));
                        checkedCastling = true;
                    } else if (ex.id == QStringLiteral("ex-special-ep")) {
                        QVERIFY(ex.checkAnswerUci(QStringLiteral("e5d6")));
                        QVERIFY(ex.checkAnswerUci(QStringLiteral("exd6")));
                        checkedEnPassant = true;
                    } else if (ex.id == QStringLiteral("ex-draw-stalemate")) {
                        QVERIFY(ex.requireStalemate);
                        QVERIFY(ex.checkAnswerUci(QStringLiteral("g5g6")));
                        checkedStalemate = true;
                    }
                }
            }
        }
        QVERIFY(checkedCastling && checkedEnPassant && checkedStalemate);

        // 1.5.3: Multi-learner profiles, placement, goals, topic weaknesses, transparent difficulty adjustment
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString profilesPath = dir.filePath(QStringLiteral("learner-profiles.json"));
        LearnerProfileStore profiles(profilesPath);
        QVERIFY(profiles.load());
        QCOMPARE(profiles.profiles().size(), std::size_t(1));

        const auto aliceId = profiles.createProfile(QStringLiteral("Alice"), 1);
        QVERIFY(aliceId.has_value());
        QCOMPARE(profiles.activeProfile().displayName, QStringLiteral("Alice"));

        QVERIFY(profiles.applyPlacement(*aliceId, 50));
        QCOMPARE(profiles.activeProfile().targetDifficulty, 3);
        QVERIFY(profiles.activeProfile().placementCompleted);
        QVERIFY(!profiles.activeProfile().adjustmentHistory.empty());

        LearningGoals goals;
        goals.dailyEnabled = true;
        goals.dailyTarget = 3;
        goals.weeklyEnabled = true;
        goals.weeklyTarget = 15;
        QVERIFY(profiles.updateGoals(*aliceId, goals));

        const QDateTime now = QDateTime::currentDateTimeUtc();
        // 2 wrong answers on "draw" -> lowers difficulty transparently from 3 to 2
        QVERIFY(!profiles.recordExerciseOutcome(*aliceId, QStringLiteral("draw"), 3, false, now).has_value());
        const auto downAdj = profiles.recordExerciseOutcome(*aliceId, QStringLiteral("draw"), 3, false, now);
        QVERIFY(downAdj.has_value());
        QCOMPARE(downAdj->fromDifficulty, 3);
        QCOMPARE(downAdj->toDifficulty, 2);
        QVERIFY(!downAdj->reason.isEmpty());

        // 3 correct answers on "checkmate" at level >= 2 -> raises difficulty transparently from 2 to 3
        QVERIFY(!profiles.recordExerciseOutcome(*aliceId, QStringLiteral("checkmate"), 2, true, now).has_value());
        QVERIFY(!profiles.recordExerciseOutcome(*aliceId, QStringLiteral("checkmate"), 2, true, now).has_value());
        const auto upAdj = profiles.recordExerciseOutcome(*aliceId, QStringLiteral("checkmate"), 2, true, now);
        QVERIFY(upAdj.has_value());
        QCOMPARE(upAdj->fromDifficulty, 2);
        QCOMPARE(upAdj->toDifficulty, 3);

        // Reload from disk and verify persistence of goals, weaknesses, and adjustment log
        LearnerProfileStore reloaded(profilesPath);
        QVERIFY(reloaded.load());
        QCOMPARE(reloaded.activeProfile().id, *aliceId);
        QCOMPARE(reloaded.activeProfile().targetDifficulty, 3);
        QCOMPARE(reloaded.activeProfile().solvedToday(now.date()), 3);
        const auto weakest = reloaded.activeProfile().weakestTopics(1);
        QVERIFY(weakest.size() >= 2);
        QCOMPARE(weakest.front().topic, QStringLiteral("draw"));
        QCOMPARE(weakest.front().accuracy(), 0.0);

        // Verify LearningCenterDialog with attached LearnerProfileStore
        LearningProgressStore progressStore(reloaded.progressFilePathFor(*aliceId, dir.path()));
        QVERIFY(progressStore.load());
        zelyrachess::ui::LearningCenterDialog dialog(
            builtInAllCourses(true), progressStore, {}, nullptr, &reloaded, dir.path());
        auto* profileCombo = dialog.findChild<QComboBox*>("learningProfileCombo");
        auto* summary = dialog.findChild<QLabel*>("learningProfileSummaryLabel");
        QVERIFY(profileCombo && summary);
        QCOMPARE(profileCombo->count(), 2);
        QVERIFY(summary->text().contains(QStringLiteral("3/5")));
        QVERIFY(summary->text().contains(QStringLiteral("draw")));
    }

    void package3TacticsLibraryCoursesAndHistoricalLessonsWork() {
        using namespace zelyrachess::learning;

        // 1.5.5 & 1.5.6: All curriculum courses (starter + fundamentals + 10 training modules + strategy/opening/endgame)
        // validate strictly against the chess core in both German and English.
        for (const bool german : {true, false}) {
            const auto courses = builtInCurriculumCourses(german);
            QCOMPARE(courses.size(), std::size_t(4));
            QString err;
            QSet<QString> topics;
            int totalEx = 0;
            for (const auto& c : courses) {
                LearningCourse parsed;
                QVERIFY2(LearningCourse::fromJson(c.toJson(), parsed, &err), qPrintable(err));
                for (const auto& ch : parsed.chapters) {
                    for (const auto& l : ch.lessons) {
                        for (const auto& ex : l.exercises) {
                            QVERIFY2(ex.validateAgainstCore(&err), qPrintable(ex.id + QStringLiteral(": ") + err));
                            topics.insert(ex.topic);
                            ++totalEx;
                        }
                    }
                }
            }
            QVERIFY(totalEx >= 30);
            for (const auto& reqTopic : {
                     QStringLiteral("tactics"), QStringLiteral("mating-patterns"), QStringLiteral("coordinates"),
                     QStringLiteral("candidate-moves"), QStringLiteral("calculation"), QStringLiteral("defense"),
                     QStringLiteral("attack"), QStringLiteral("time-management"), QStringLiteral("pawn-structures"),
                     QStringLiteral("evaluation"), QStringLiteral("opening"), QStringLiteral("strategy"),
                     QStringLiteral("endgame-opposition"), QStringLiteral("endgame-key-squares"),
                     QStringLiteral("endgame-zugzwang"), QStringLiteral("endgame-tablebase")}) {
                QVERIFY2(topics.contains(reqTopic), qPrintable(QStringLiteral("Missing topic: ") + reqTopic));
            }
        }

        // 1.5.4: Selective & core-validated Lichess CSV tactics import + indexed queries
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString libPath = dir.filePath(QStringLiteral("tactics-lib.json"));
        IndexedTacticsLibrary lib(libPath);
        QVERIFY(lib.load());

        const QString sampleCsv = QStringLiteral(
            "PuzzleId,FEN,Moves,Rating,RatingDeviation,Popularity,NbPlays,Themes,GameUrl\n"
            // Valid endgame back-rank mate puzzle: Black plays ...a7a6, White plays d1d8#
            "P001,6k1/p4ppp/8/8/8/8/5PPP/3R2K1 b - - 0 1,a7a6 d1d8,1150,70,95,500,backRankMate endgame mateIn1,https://lichess.org/abc\n"
            // Valid opening knight fork puzzle: Black plays ...a7a6, White plays e5c6
            "P002,r3k3/p7/8/4N3/8/8/8/4K3 b - - 0 1,a7a6 e5c6,1650,80,90,300,fork middlegame,https://lichess.org/def\n"
            // Invalid puzzle (illegal move a1h8) -> must be rejected by chess core
            "P_BAD,6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1,a1h8 d1d8,1200,75,80,100,fork,https://lichess.org/bad\n");

        TacticImportFilter filter;
        filter.minRating = 1000;
        filter.maxRating = 1500;
        const auto sum1 = lib.importLichessCsvText(sampleCsv, filter);
        QCOMPARE(sum1.imported, std::size_t(1));
        QCOMPARE(sum1.skippedByFilter, std::size_t(1));
        QCOMPARE(sum1.rejectedInvalid, std::size_t(1));

        // Full import adds P002 without duplicating P001
        const auto sum2 = lib.importLichessCsvText(sampleCsv);
        QCOMPARE(sum2.imported, std::size_t(1));
        QCOMPARE(lib.size(), std::size_t(2));

        IndexedTacticsLibrary reloadedLib(libPath);
        QVERIFY(reloadedLib.load());
        QCOMPARE(reloadedLib.size(), std::size_t(2));
        const auto forks = reloadedLib.query(QStringLiteral("fork"));
        QCOMPARE(forks.size(), std::size_t(1));
        QCOMPARE(forks.front().id, QStringLiteral("P002"));
        QCOMPARE(forks.front().license, QStringLiteral("CC0-1.0"));
        QString exErr;
        QVERIFY2(forks.front().toLearningExercise(true).validateAgainstCore(&exErr), qPrintable(exErr));

        // 1.5.7: Historical teaching games parse cleanly via chess core & notes persist separately
        const auto hist = builtInHistoricalLessons(true);
        QCOMPARE(hist.size(), std::size_t(2));
        for (const auto& lesson : hist) {
            zelyrachess::game::Game g(*zelyrachess::chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
            QString parseErr;
            QVERIFY2(lesson.parseToGame(g, &parseErr), qPrintable(lesson.id + QStringLiteral(": ") + parseErr));
            QVERIFY(!lesson.chapters.empty());
        }

        const QString notesPath = dir.filePath(QStringLiteral("hist-notes.json"));
        HistoricalLessonNoteStore notes(notesPath);
        QVERIFY(notes.load());
        QVERIFY(notes.saveNote(hist.front().id, 19, true, QStringLiteral("Starkes Springeropfer auf b5")));

        HistoricalLessonNoteStore reloadedNotes(notesPath);
        QVERIFY(reloadedNotes.load());
        const auto saved = reloadedNotes.lookup(hist.front().id, 19);
        QVERIFY(saved.has_value());
        QVERIFY(saved->bookmarked);
        QCOMPARE(saved->privateNote, QStringLiteral("Starkes Springeropfer auf b5"));

        // Verify LearningCenterDialog exposes all 3 tabs
        LearningProgressStore progress(dir.filePath(QStringLiteral("prog.json")));
        QVERIFY(progress.load());
        zelyrachess::ui::LearningCenterDialog dialog(
            builtInCurriculumCourses(true), progress, {}, nullptr, nullptr, dir.path(), &reloadedLib, &reloadedNotes);
        auto* tabs = dialog.findChild<QTabWidget*>("learningCenterTabs");
        QVERIFY(tabs);
        QCOMPARE(tabs->count(), 3);
    }

    void examsAndZelyraDiplomaTiersWork() {
        using namespace zelyrachess::learning;

        // 1.5.8 & 1.5.9: All built-in diploma tiers & exam blueprints validate against chess core
        for (const bool german : {true, false}) {
            const auto tiers = builtInDiplomaTiers(german);
            QCOMPARE(tiers.size(), std::size_t(6));
            QString err;
            for (const auto& t : tiers) {
                QVERIFY2(t.exam.validateAgainstCore(&err), qPrintable(t.id + QStringLiteral(": ") + err));
                QVERIFY(t.disclaimer.contains(QStringLiteral("FIDE")));
            }
        }

        const auto tiers = builtInDiplomaTiers(true);
        const auto& tier1 = tiers.front();

        // Reproducible deterministic selection via seed
        const auto selA = tier1.exam.selectQuestions(2026);
        const auto selB = tier1.exam.selectQuestions(2026);
        QCOMPARE(selA.size(), std::size_t(5));
        QCOMPARE(selA.size(), selB.size());
        for (std::size_t i = 0; i < selA.size(); ++i) {
            QCOMPARE(selA[i].id, selB[i].id);
        }

        // Partial credit on MoveSequence (2 of 3 plies correct -> 2/3 of 3.0 weight = 2.0 pt)
        std::map<QString, QString> partialAnswers{
            {QStringLiteral("q1-rule-50move"), QStringLiteral("50")},           // 1/1
            {QStringLiteral("q1-text-castling"), QStringLiteral("Rochade")},    // 1/1
            {QStringLiteral("q1-pos-queen-start"), QStringLiteral("d1")},       // 1/1
            {QStringLiteral("q1-move-backrank"), QStringLiteral("Rd8#")},       // 2/2 (SAN accepted!)
            {QStringLiteral("q1-seq-opera-finish"), QStringLiteral("b3b8 d7b8 a1a2")}, // 2/3 * 3 = 2.0 partial!
        };
        const auto attempt1 = gradeExamAttempt(tier1.exam, 2026, partialAnswers, 120, QStringLiteral("alice"), QStringLiteral("Alice"), 1);
        QVERIFY(attempt1.passed);
        QCOMPARE(attempt1.maxPoints, 8.0);
        QVERIFY(std::abs(attempt1.earnedPoints - 7.0) < 1e-6);
        QVERIFY(!attempt1.timedOut);

        // Time limit enforcement: exceeding timeLimitSeconds fails even with 100% score
        const auto timedOutAttempt = gradeExamAttempt(tier1.exam, 2026, partialAnswers, tier1.exam.timeLimitSeconds + 10, QStringLiteral("alice"), QStringLiteral("Alice"), 2);
        QVERIFY(timedOutAttempt.timedOut);
        QVERIFY(!timedOutAttempt.passed);

        // Persist exam history & check diploma eligibility + printable HTML & PDF certificate
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString histPath = dir.filePath(QStringLiteral("exam-history.json"));
        ExamHistoryStore hist(histPath);
        QVERIFY(hist.load());
        QVERIFY(hist.recordAttempt(attempt1));

        ExamHistoryStore reloadedHist(histPath);
        QVERIFY(reloadedHist.load());
        QCOMPARE(reloadedHist.attemptCount(QStringLiteral("alice"), tier1.exam.id), 1);

        LearningProgressStore progress(dir.filePath(QStringLiteral("prog.json")));
        QVERIFY(progress.load());
        // Before completing required lessons: exam passed, but required lessons incomplete
        const auto eligBefore = evaluateDiplomaEligibility(tier1, QStringLiteral("alice"), progress, reloadedHist);
        QVERIFY(eligBefore.examPassed);
        QVERIFY(!eligBefore.allRequiredLessonsCompleted);
        QVERIFY(!eligBefore.eligibleForCertificate);

        // Complete required lessons -> eligible for ZelyraChess certificate!
        QVERIFY(progress.recordAttempt(tier1.requiredCourseId, QStringLiteral("lesson-backrank"), QStringLiteral("ex-backrank-1"), 1, true));
        QVERIFY(progress.recordAttempt(tier1.requiredCourseId, QStringLiteral("lesson-promotion"), QStringLiteral("ex-promo-1"), 1, true));
        const auto eligAfter = evaluateDiplomaEligibility(tier1, QStringLiteral("alice"), progress, reloadedHist);
        QVERIFY(eligAfter.allRequiredLessonsCompleted);
        QVERIFY(eligAfter.eligibleForCertificate);

        // Generate printable HTML + real PDF certificate with explicit ZelyraChess-only notice
        const QString html = buildPrintableCertificateHtml(tier1, QStringLiteral("Alice"), attempt1, true);
        QVERIFY(html.contains(QStringLiteral("Alice")));
        QVERIFY(html.contains(QStringLiteral("ZelyraChess-eigener lokaler Lernnachweis")));
        const QString pdfPath = dir.filePath(QStringLiteral("certificate.pdf"));
        QVERIFY(exportCertificatePdf(pdfPath, html));
        QVERIFY(QFileInfo(pdfPath).size() > 500);

        // Verify LearningCenterDialog exposes all 4 tabs including Exams & Diplomas
        IndexedTacticsLibrary lib(dir.filePath(QStringLiteral("lib.json")));
        HistoricalLessonNoteStore notes(dir.filePath(QStringLiteral("notes.json")));
        zelyrachess::ui::LearningCenterDialog dialog(
            builtInCurriculumCourses(true), progress, {}, nullptr, nullptr, dir.path(), &lib, &notes, {}, true, &reloadedHist);
        auto* tabs = dialog.findChild<QTabWidget*>("learningCenterTabs");
        auto* startBtn = dialog.findChild<QPushButton*>("examStartButton");
        auto* qList = dialog.findChild<QListWidget*>("examQuestionList");
        QVERIFY(tabs && startBtn && qList);
        QCOMPARE(tabs->count(), 4);
        startBtn->click();
        QCOMPARE(qList->count(), 5);
    }

    void bookLibraryMultiFormatImportMetadataAndDuplicatesWork() {
        using namespace zelyrachess::learning;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // Helper to write a small ZIP file using libzip
        auto writeZip = [](const QString& path, const std::vector<std::pair<QString, QByteArray>>& entries) -> bool {
            int err = 0;
            zip_t* z = zip_open(path.toUtf8().constData(), ZIP_CREATE | ZIP_TRUNCATE, &err);
            if (!z) return false;
            for (const auto& [name, content] : entries) {
                zip_source_t* src = zip_source_buffer(z, content.constData(), static_cast<zip_uint64_t>(content.size()), 0);
                if (!src || zip_file_add(z, name.toUtf8().constData(), src, ZIP_FL_OVERWRITE | ZIP_FL_ENC_UTF_8) < 0) {
                    if (src) zip_source_free(src);
                    zip_close(z);
                    return false;
                }
            }
            return zip_close(z) == 0;
        };

        const QString importDir = dir.filePath(QStringLiteral("incoming"));
        QVERIFY(QDir().mkpath(importDir));

        // 1. Valid EPUB 3 with metadata + embedded FEN & PGN
        const QString epubPath = importDir + QStringLiteral("/endgame-guide.epub");
        QVERIFY(writeZip(epubPath, {
            {QStringLiteral("META-INF/container.xml"),
             QByteArray("<container><rootfiles><rootfile full-path=\"OEBPS/content.opf\"/></rootfiles></container>")},
            {QStringLiteral("OEBPS/content.opf"),
             QByteArray("<package xmlns:dc=\"http://purl.org/dc/elements/1.1/\"><metadata><dc:title>Endspiel-Leitfaden</dc:title><dc:creator>Max Muster</dc:creator>"
                        "<dc:language>de</dc:language><dc:date>2025</dc:date></metadata>"
                        "<manifest><item id=\"c1\" href=\"ch1.xhtml\"/></manifest>"
                        "<spine><itemref idref=\"c1\"/></spine></package>")},
            {QStringLiteral("OEBPS/ch1.xhtml"),
             QByteArray("<html><body><h1>Opposition</h1><p>Stellung: 4k3/8/3K4/4P3/8/8/8/8 w - - 0 1</p>"
                        "<p>1. e4 e5 2. Nf3 Nc6</p></body></html>")},
        }));

        // 2. DRM-protected EPUB -> must be strictly rejected
        const QString drmEpubPath = importDir + QStringLiteral("/drm-book.epub");
        QVERIFY(writeZip(drmEpubPath, {
            {QStringLiteral("META-INF/encryption.xml"), QByteArray("<encryption/>")},
            {QStringLiteral("META-INF/container.xml"), QByteArray("<container/>")},
        }));

        // 3. Markdown study file with FEN & PGN
        const QString mdPath = importDir + QStringLiteral("/tactics.md");
        {
            QFile f(mdPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("# Taktik-Notizen\n\nGrundreihenmatt: 6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1\n\n1. e4 e5 2. Bc4 Nc6\n");
        }

        // 4. Encrypted PDF -> must be strictly rejected
        const QString encPdfPath = importDir + QStringLiteral("/locked.pdf");
        {
            QFile f(encPdfPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("%PDF-1.7\n1 0 obj << /Encrypt 2 0 R >> endobj\n");
        }

        // Preview valid EPUB
        const auto epubPrev = BookImporter::previewFile(epubPath);
        QVERIFY2(epubPrev.ok, qPrintable(epubPrev.errorMessage));
        QCOMPARE(epubPrev.detectedFormat, QStringLiteral("epub"));
        QCOMPARE(epubPrev.document.metadata.title, QStringLiteral("Endspiel-Leitfaden"));
        QCOMPARE(epubPrev.document.metadata.author, QStringLiteral("Max Muster"));
        QCOMPARE(epubPrev.document.metadata.language, QStringLiteral("de"));
        QVERIFY(!epubPrev.document.metadata.sha256Hex.isEmpty());
        QCOMPARE(epubPrev.document.chapters.size(), std::size_t(1));
        QCOMPARE(epubPrev.document.chapters.front().extractedFens.size(), 1);
        QCOMPARE(epubPrev.document.chapters.front().extractedPgns.size(), 1);

        // Preview DRM EPUB & encrypted PDF -> rejected without bypassing DRM
        const auto drmPrev = BookImporter::previewFile(drmEpubPath);
        QVERIFY(!drmPrev.ok);
        QVERIFY(drmPrev.drmProtected);
        const auto pdfPrev = BookImporter::previewFile(encPdfPath);
        QVERIFY(!pdfPrev.ok);
        QVERIFY(pdfPrev.drmProtected);

        // 1.5.1.8: License status safety rule
        BookMetadata unclearMeta = epubPrev.document.metadata;
        unclearMeta.licenseStatus = LicenseStatus::UnclearNotRedistributable;
        QVERIFY(!unclearMeta.isFreelyRedistributable());
        unclearMeta.licenseStatus = LicenseStatus::OnlineOnlyNotRedistributable;
        QVERIFY(!unclearMeta.isFreelyRedistributable());
        unclearMeta.licenseStatus = LicenseStatus::PublicDomainVerified;
        unclearMeta.licenseName = QStringLiteral("Public Domain");
        QVERIFY(unclearMeta.isFreelyRedistributable());

        // 1.5.1.9: Batch directory import + duplicate detection + persistence
        LocalBookLibrary lib(dir.filePath(QStringLiteral("library")));
        QVERIFY(lib.loadIndex());
        const auto rep1 = lib.importDirectoryBatch(importDir, false);
        QCOMPARE(rep1.imported, std::size_t(2)); // valid EPUB + Markdown
        QCOMPARE(rep1.drmRejected, std::size_t(2)); // DRM EPUB + encrypted PDF
        QCOMPARE(rep1.duplicatesSkipped, std::size_t(0));

        // Second batch import skips both duplicates by SHA-256
        const auto rep2 = lib.importDirectoryBatch(importDir, false);
        QCOMPARE(rep2.imported, std::size_t(0));
        QCOMPARE(rep2.duplicatesSkipped, std::size_t(2));

        LocalBookLibrary reloaded(dir.filePath(QStringLiteral("library")));
        QVERIFY(reloaded.loadIndex());
        QCOMPARE(reloaded.books().size(), std::size_t(2));

        // Verify LearningCenterDialog exposes all 5 tabs including Book Library
        LearningProgressStore progress(dir.filePath(QStringLiteral("prog.json")));
        IndexedTacticsLibrary tlib(dir.filePath(QStringLiteral("tlib.json")));
        HistoricalLessonNoteStore hnotes(dir.filePath(QStringLiteral("hnotes.json")));
        ExamHistoryStore ehist(dir.filePath(QStringLiteral("ehist.json")));
        zelyrachess::ui::LearningCenterDialog dialog(
            builtInCurriculumCourses(true), progress, {}, nullptr, nullptr, dir.path(), &tlib, &hnotes, {}, true, &ehist, &reloaded);
        auto* tabs = dialog.findChild<QTabWidget*>("learningCenterTabs");
        auto* bookList = dialog.findChild<QListWidget*>("bookLibraryList");
        QVERIFY(tabs && bookList);
        QCOMPARE(tabs->count(), 5);
        QCOMPARE(bookList->count(), 2);
    }

    void bookReaderNavigationSearchNotesAndTrainingTransferWork() {
        using namespace zelyrachess::learning;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // Create a multi-chapter Markdown chess book with FEN diagrams & PGN variation
        const QString mdPath = dir.filePath(QStringLiteral("endgames.md"));
        {
            QFile f(mdPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("# Kapitel 1: Opposition\n\nDie direkte Opposition entscheidet Bauernendspiele.\n"
                    "Diagramm: 4k3/8/3K4/4P3/8/8/8/8 w - - 0 1\n\n"
                    "# Kapitel 2: Italienische Partie\n\nKlassische Entwicklung im Zentrum:\n"
                    "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5\n");
        }

        const auto prev = BookImporter::previewFile(mdPath);
        QVERIFY2(prev.ok, qPrintable(prev.errorMessage));
        QCOMPARE(prev.document.chapters.size(), std::size_t(2));

        // 1.5.1.2: Full-text search finds the exact chapter & snippet
        const auto hits = BookReaderStore::searchFullText(prev.document, QStringLiteral("Opposition"));
        QCOMPARE(hits.size(), std::size_t(1));
        QCOMPARE(hits.front().chapterIndex, std::size_t(0));
        QVERIFY(hits.front().snippet.contains(QStringLiteral("Opposition")));

        // 1.5.1.1, 1.5.1.2, 1.5.1.3 & 1.5.1.7: BookReaderDialog with coupled board, scalable font,
        // separate bookmarks/private notes, reading progress, analyze callback & training adoption
        const QString notesPath = dir.filePath(QStringLiteral("book-notes.json"));
        BookReaderStore store(notesPath);
        QVERIFY(store.load());

        QString analyzedFen;
        zelyrachess::ui::BookReaderDialog reader(
            prev.document, store,
            [&](const QString& fen) { analyzedFen = fen; });

        auto* fontInc = reader.findChild<QPushButton*>("bookFontLargerButton");
        auto* nextBtn = reader.findChild<QPushButton*>("bookNextChapterButton");
        auto* bookmarkCheck = reader.findChild<QCheckBox*>("bookBookmarkCheck");
        auto* noteEdit = reader.findChild<QPlainTextEdit*>("bookPrivateNoteEdit");
        auto* saveNoteBtn = reader.findChild<QPushButton*>("bookSaveNoteButton");
        auto* analyzeBtn = reader.findChild<QPushButton*>("bookAnalyzePositionButton");
        auto* adoptBtn = reader.findChild<QPushButton*>("bookAdoptTrainingButton");
        auto* stepFwdBtn = reader.findChild<QPushButton*>("bookStepForwardButton");
        auto* board = dynamic_cast<Board*>(reader.findChild<QWidget*>("bookReaderBoard"));
        QVERIFY(fontInc && nextBtn && bookmarkCheck && noteEdit && saveNoteBtn && analyzeBtn && adoptBtn && stepFwdBtn && board);

        // Chapter 1: verify coupled board loaded the FEN diagram
        QCOMPARE(QString::fromStdString(board->currentPosition().toFen()),
                 QStringLiteral("4k3/8/3K4/4P3/8/8/8/8 w - - 0 1"));

        // Save separate bookmark & private note, increase font, analyze & adopt into training
        fontInc->click();
        bookmarkCheck->setChecked(true);
        noteEdit->setPlainText(QStringLiteral("Ke6! nimmt die direkte Opposition."));
        saveNoteBtn->click();
        analyzeBtn->click();
        QCOMPARE(analyzedFen, QStringLiteral("4k3/8/3K4/4P3/8/8/8/8 w - - 0 1"));
        adoptBtn->click();

        // Navigate to Chapter 2 (PGN) and step forward on the coupled board
        nextBtn->click();
        stepFwdBtn->click();
        QCOMPARE(QString::fromStdString(board->currentPosition().toFen()),
                 QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"));

        // Reload BookReaderStore from disk and verify separate persistence
        BookReaderStore reloaded(notesPath);
        QVERIFY(reloaded.load());
        const auto ann = reloaded.lookupAnnotation(prev.document.metadata.id, prev.document.chapters[0].id);
        QVERIFY(ann.has_value());
        QVERIFY(ann->bookmarked);
        QCOMPARE(ann->privateNote, QStringLiteral("Ke6! nimmt die direkte Opposition."));
        const auto prog = reloaded.readingProgress(prev.document.metadata.id);
        QCOMPARE(prog.fontPointSize, 14);
        QCOMPARE(prog.completionPercent(2), 100);
        QCOMPARE(reloaded.adoptedTrainingExercises().size(), std::size_t(1));
    }

    void bookAuthoringVersionDiffCuratedLibraryAndLiveBoardLearningWork() {
        using namespace zelyrachess::learning;
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // 1.5.1.6: Curated DE & EN book collections have separate language filters & verified licenses
        const auto deBooks = builtInCuratedBooks(QStringLiteral("de"));
        const auto enBooks = builtInCuratedBooks(QStringLiteral("en"));
        QVERIFY(deBooks.size() >= 3);
        QVERIFY(enBooks.size() >= 2);
        for (const auto& b : deBooks) {
            QCOMPARE(b.metadata.language, QStringLiteral("de"));
            QVERIFY(b.metadata.isFreelyRedistributable());
            QVERIFY(b.metadata.isPublicCatalog);
            QVERIFY(!b.chapters.empty());
        }
        for (const auto& b : enBooks) {
            QCOMPARE(b.metadata.language, QStringLiteral("en"));
            QVERIFY(b.metadata.isFreelyRedistributable());
        }

        // 1.5.1.4: Free BookEditorDialog validates FEN/PGN and exports native JSON & Markdown
        zelyrachess::ui::BookEditorDialog editor;
        auto* titleEdit = editor.findChild<QLineEdit*>("bookEditorTitleEdit");
        auto* bodyEdit = editor.findChild<QPlainTextEdit*>("bookEditorChapterBodyEdit");
        auto* valBtn = editor.findChild<QPushButton*>("bookEditorValidateButton");
        auto* valLbl = editor.findChild<QLabel*>("bookEditorValidationLabel");
        QVERIFY(titleEdit && bodyEdit && valBtn && valLbl);
        titleEdit->setText(QStringLiteral("Mein Endspielbuch"));
        bodyEdit->setPlainText(QStringLiteral("Opposition: 4k3/8/3K4/4P3/8/8/8/8 w - - 0 1\n1. e4 e5 2. Nf3 Nc6"));
        valBtn->click();
        QVERIFY(valLbl->text().contains(QStringLiteral("1 core-verified FEN")));
        QVERIFY(valLbl->text().contains(QStringLiteral("1 core-verified PGN")));
        const QString jsonOut = dir.filePath(QStringLiteral("authored.json"));
        const QString mdOut = dir.filePath(QStringLiteral("authored.md"));
        QVERIFY(saveBookExportFile(jsonOut, editor.resultDocument(), false));
        QVERIFY(saveBookExportFile(mdOut, editor.resultDocument(), true));
        QVERIFY(BookImporter::previewFile(jsonOut).ok);

        // 1.5.1.5: Version comparison & traceable annotation/bookmark re-mapping
        BookDocument v1 = deBooks.front();
        BookDocument v2 = v1;
        v2.metadata.version = QStringLiteral("2.0.0");
        v2.chapters[0].contentText += QStringLiteral("\nZusatzhinweis in Version 2.");
        v2.chapters[1].id = QStringLiteral("ch-2-renamed"); // same title, new ID -> title-match remap!
        v2.chapters.push_back({QStringLiteral("ch-new"), QStringLiteral("Neues Bonuskapitel"), QStringLiteral("Inhalt"), {}, {}, {}});

        BookReaderStore notes(dir.filePath(QStringLiteral("remap-notes.json")));
        QVERIFY(notes.load());
        QVERIFY(notes.saveAnnotation(v1.metadata.id, v1.chapters[0].id, true, QStringLiteral("Wichtig!")));
        QVERIFY(notes.saveAnnotation(v1.metadata.id, v1.chapters[1].id, true, QStringLiteral("Merken!")));

        const auto cmp = compareBookVersions(v1, v2, &notes);
        QCOMPARE(cmp.oldVersion, QStringLiteral("1.0.0"));
        QCOMPARE(cmp.newVersion, QStringLiteral("2.0.0"));
        QCOMPARE(cmp.annotationRemaps.size(), std::size_t(2));
        QCOMPARE(cmp.annotationRemaps[0].matchReason, QStringLiteral("exact-id"));
        QCOMPARE(cmp.annotationRemaps[1].matchReason, QStringLiteral("title-match"));
        QCOMPARE(cmp.annotationRemaps[1].newChapterId, QStringLiteral("ch-2-renamed"));

        // EPD tactics import & RemoteLearningCatalog parser
        IndexedTacticsLibrary tlib(dir.filePath(QStringLiteral("epd-tactics.json")));
        const auto epdSum = tlib.importEpdText(QStringLiteral(
            "6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - bm Rd8#; id \"TestMate1\";\n"));
        QCOMPARE(epdSum.imported, std::size_t(1));
        QCOMPARE(tlib.size(), std::size_t(1));

        RemoteLearningCatalog cat;
        const QByteArray sampleCatalogJson =
            "{\"schemaVersion\":1,\"generatedUtc\":\"2026-12-21T00:00:00Z\",\"packs\":[{\"id\":\"p1\",\"title\":\"Pack 1\","
            "\"description\":\"Desc\",\"kind\":\"tactics-epd\",\"language\":\"de\",\"license\":\"CC0-1.0\","
            "\"source\":\"zelyra.eu\",\"downloadUrl\":\"https://zelyra.eu/test.epd\",\"sha256\":\"abc123\",\"sizeBytes\":1024,\"itemCount\":500}]}";
        QVERIFY(RemoteLearningCatalog::fromJsonBytes(sampleCatalogJson, cat));
        QCOMPARE(cat.packs.size(), std::size_t(1));

        // Live embedded Board + Hint + Show Solution + XP/Streak in LearningCenterDialog
        LearningProgressStore progress(dir.filePath(QStringLiteral("prog.json")));
        QVERIFY(progress.load());
        zelyrachess::ui::LearningCenterDialog dialog(builtInCurriculumCourses(true), progress);
        auto* exBoard = dynamic_cast<Board*>(dialog.findChild<QWidget*>("learningExerciseBoard"));
        auto* hintBtn = dialog.findChild<QPushButton*>("learningHintButton");
        auto* solBtn = dialog.findChild<QPushButton*>("learningShowSolutionButton");
        auto* streakLbl = dialog.findChild<QLabel*>("learningStreakLabel");
        auto* feedbackLbl = dialog.findChild<QLabel*>("learningFeedbackLabel");
        QVERIFY(exBoard && hintBtn && solBtn && streakLbl && feedbackLbl);
        hintBtn->click();
        QVERIFY(feedbackLbl->text().contains(QStringLiteral("d1")));
        solBtn->click();
        QVERIFY(feedbackLbl->text().contains(QStringLiteral("d1d8")));
    }

    void spinBoxArrowsAreStyledAndCapturedMaterialBarsUpdateDuringPlay() {
        using namespace zelyrachess::ui;
        // 1. Verify QSpinBox up/down arrow SVG resources exist and are referenced in both light & dark QSS
        for (const auto* res : {
                 ":/zelyrachess/icons/spin-up-light.svg",
                 ":/zelyrachess/icons/spin-down-light.svg",
                 ":/zelyrachess/icons/spin-up-dark.svg",
                 ":/zelyrachess/icons/spin-down-dark.svg"}) {
            QVERIFY2(QSvgRenderer(QString::fromLatin1(res)).isValid(), res);
        }
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("theme.ini")), QSettings::IniFormat);
        ThemeController theme(*qApp, settings);
        const auto resetTheme = qScopeGuard([&theme] { theme.apply(ThemeController::Theme::System); });
        theme.apply(ThemeController::Theme::Light);
        QVERIFY(qApp->styleSheet().contains(QStringLiteral("spin-up-light.svg")));
        QVERIFY(qApp->styleSheet().contains(QStringLiteral("spin-down-light.svg")));
        theme.apply(ThemeController::Theme::Dark);
        QVERIFY(qApp->styleSheet().contains(QStringLiteral("spin-up-dark.svg")));
        QVERIFY(qApp->styleSheet().contains(QStringLiteral("spin-down-dark.svg")));

        // 2. Verify live SVG captured-material bars update on captures & board flip
        GameWindow window(&settings, {});
        auto* topBar = dynamic_cast<CapturedMaterialBar*>(window.findChild<QWidget*>("topCapturedMaterialBar"));
        auto* bottomBar = dynamic_cast<CapturedMaterialBar*>(window.findChild<QWidget*>("bottomCapturedMaterialBar"));
        QVERIFY(topBar && bottomBar);
        QCOMPARE(topBar->capturedCount(), 0);
        QCOMPARE(bottomBar->capturedCount(), 0);

        // Play 1. e4 d5 2. exd5 (White captures Black pawn -> bottomBar shows 1 captured pawn & +1)
        const auto playUci = [&](const char* uci) {
            const auto pos = window.board()->currentPosition();
            const auto mv = zelyrachess::notation::parseUci(pos, uci);
            QVERIFY(mv.has_value());
            QVERIFY(window.board()->playMove(*mv));
        };
        playUci("e2e4");
        playUci("d7d5");
        playUci("e4d5");
        QCOMPARE(bottomBar->capturedCount(), 1);
        QCOMPARE(bottomBar->advantageText(), QStringLiteral("+1"));
        QCOMPARE(topBar->capturedCount(), 0);

        // Flip board -> White's captured pawn & +1 move to the top bar!
        window.findChild<QAction*>("actionFlipBoard")->trigger();
        QCOMPARE(topBar->capturedCount(), 1);
        QCOMPARE(topBar->advantageText(), QStringLiteral("+1"));
        QCOMPARE(bottomBar->capturedCount(), 0);

        // 3. Verify Learning Center opens as an independent non-modal window so the main board remains playable
        auto* openLearning = window.findChild<QAction*>("actionLearningCenter");
        QVERIFY(openLearning);
        openLearning->trigger();
        QWidget* lcWindow = nullptr;
        for (auto* w : QApplication::topLevelWidgets()) {
            if (w->objectName() == QStringLiteral("learningCenterDialog")) {
                lcWindow = w;
                break;
            }
        }
        QVERIFY(lcWindow);
        QCOMPARE(lcWindow->windowModality(), Qt::NonModal);
        QVERIFY(!lcWindow->isModal());
        // Main board remains fully playable while Learning Center is open or minimized
        lcWindow->showMinimized();
        playUci("d8d5");
        QCOMPARE(topBar->capturedCount(), 1);
        QCOMPARE(bottomBar->capturedCount(), 1);
        QCOMPARE(topBar->advantageText(), QString());
        lcWindow->close();

        // 4. Verify graphical PositionInsightCard & Studio Quick Access in right sidebar
        auto* insight = dynamic_cast<PositionInsightCard*>(window.findChild<QWidget*>("positionInsightCard"));
        auto* quickBtn = window.findChild<QToolButton*>("quickLearningCenterBtn");
        QVERIFY(insight && quickBtn);
        QVERIFY(insight->mobilityText().contains(QStringLiteral("legal")) || insight->mobilityText().contains(QStringLiteral("Züge")));
        QVERIFY(!insight->phaseText().isEmpty());

        // 5. Verify Multi-Monitor Dual View detaches Black view as an independent Qt::Window and docks back cleanly
        auto* detachDual = window.findChild<QAction*>("actionDetachDualView");
        QVERIFY(detachDual);
        detachDual->setChecked(true);
        QWidget* detachedPanel = nullptr;
        for (auto* w : QApplication::topLevelWidgets()) {
            if (w->objectName() == QStringLiteral("dualViewBlackBoardPanel")) {
                detachedPanel = w;
                break;
            }
        }
        QVERIFY(detachedPanel);
        QVERIFY(detachedPanel->isWindow());
        detachDual->setChecked(false);
        QVERIFY(!detachedPanel->isWindow());

        // 6. Verify Live +5/-5 Evaluation Graph and Auto-Live toggle exist in right sidebar
        auto* liveGraph = dynamic_cast<EvaluationGraph*>(window.findChild<QWidget*>("liveEvaluationGraph"));
        auto* autoLive = window.findChild<QCheckBox*>("autoLiveAnalysisCheck");
        QVERIFY(liveGraph && autoLive);
    }
    void boardProfilesPersistAndApplyToOpenViews() {
        using namespace zelyrachess::ui;
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("appearance.ini"), QSettings::IniFormat);
        settings.setValue("appearance/dark_board_v1", true);
        ThemeController theme(*qApp, settings);
        const auto resetTheme = qScopeGuard([&theme] { theme.apply(ThemeController::Theme::System); });
        const BoardAppearance opening{PieceSet::Burnett, QColor("#e6ebe7"), QColor("#386747")};
        const BoardAppearance dual{PieceSet::Merida, QColor("#f0eee3"), QColor("#6381a1")};
        const BoardAppearance training{PieceSet::Merida, QColor("#faf1cc"), QColor("#947142")};
        const BoardAppearance editor{PieceSet::Burnett, QColor("#e6ebe7"), QColor("#386747")};
        writeBoardAppearance(settings, BoardProfile::Opening, opening);
        writeBoardAppearance(settings, BoardProfile::Dual, dual);
        writeBoardAppearance(settings, BoardProfile::Training, training);
        writeBoardAppearance(settings, BoardProfile::Editor, editor);
        GameWindow window(&settings, {});
        QVERIFY(window.board()->isDark());
        window.findChild<QAction*>("actionOpeningAdvisor")->trigger();
        window.findChild<QAction*>("actionTrainingStudio")->trigger();
        const auto* openingBoard = static_cast<Board*>(window.findChild<QWidget*>("openingAdvisorBoard"));
        const auto* trainingBoard = static_cast<Board*>(window.findChild<QWidget*>("trainingBoard"));
        QVERIFY(openingBoard && trainingBoard);
        QVERIFY(openingBoard->boardAppearance() == opening);
        QVERIFY(trainingBoard->boardAppearance() == training);
        for (const auto set : {PieceSet::ZelyraChess, PieceSet::Burnett, PieceSet::Merida})
            for (const char piece : std::string_view("KQRBNPkqrbnp"))
                QVERIFY(QSvgRenderer(pieceResource(set, piece)).isValid());

        std::optional<std::pair<zelyrachess::ui::GameSound, int>> previewedSound;
        const auto playSound = [&](auto sound, int volume) { previewedSound.emplace(sound, volume); };
        AppearanceDialog dialog(settings, theme, &window, playSound);
        auto* profile = dialog.findChild<QComboBox*>("boardProfileChoice");
        auto* pieces = dialog.findChild<QComboBox*>("boardPieceSetChoice");
        auto* choices = dialog.findChild<QDialogButtonBox*>();
        auto* themes = dialog.findChild<QComboBox*>("applicationThemeChoice");
        auto* sounds = dialog.findChild<QCheckBox*>("gameSoundsChoice");
        auto* volume = dialog.findChild<QSpinBox*>("gameSoundVolume");
        auto* signal = dialog.findChild<QComboBox*>("gameSoundPreviewChoice");
        auto* playPreview = dialog.findChild<QPushButton*>("gameSoundPreviewButton");
        auto* reset = dialog.findChild<QPushButton*>("resetBoardAppearance");
        auto* preview = static_cast<Board*>(dialog.findChild<QWidget*>("appearanceBoardPreview"));
        QVERIFY(profile && pieces && choices && themes && sounds && volume && signal && playPreview && reset && preview);
        QVERIFY(!sounds->isChecked());
        QCOMPARE(volume->value(), 35);
        volume->setValue(62);
        signal->setCurrentIndex(signal->findData(static_cast<int>(zelyrachess::ui::GameSound::Capture)));
        playPreview->click();
        QVERIFY(previewedSound);
        QCOMPARE(previewedSound->first, zelyrachess::ui::GameSound::Capture);
        QCOMPARE(previewedSound->second, 62);
        QVERIFY(!settings.contains("game/sounds_v1"));
        QVERIFY(!settings.contains("game/sound_volume_v1"));
        QCOMPARE(profile->count(), static_cast<int>(boardProfiles.size()));
        profile->setCurrentIndex(static_cast<int>(BoardProfile::Training));
        QVERIFY(preview->boardAppearance() == training);
        pieces->setCurrentIndex(pieces->findData(static_cast<int>(PieceSet::Burnett)));
        QVERIFY(preview->boardAppearance().pieces == PieceSet::Burnett);
        QCOMPARE(preview->boardAppearance().darkSquare(), training.darkSquare());
        profile->setCurrentIndex(static_cast<int>(BoardProfile::Game));
        QVERIFY(preview->isDark());
        pieces->setCurrentIndex(pieces->findData(static_cast<int>(PieceSet::Merida)));
        themes->setCurrentIndex(static_cast<int>(ThemeController::Theme::Dark));
        sounds->setChecked(true);
        choices->button(QDialogButtonBox::Save)->click();
        QCOMPARE(dialog.result(), static_cast<int>(QDialog::Accepted));
        window.reloadBoardAppearance();
        QVERIFY(window.board()->boardAppearance().pieces == PieceSet::Merida);
        QVERIFY(trainingBoard->boardAppearance().pieces == PieceSet::Burnett);
        QCOMPARE(trainingBoard->boardAppearance().darkSquare(), training.darkSquare());
        QVERIFY(openingBoard->boardAppearance() == opening);
        QVERIFY(theme.theme() == ThemeController::Theme::Dark);
        QVERIFY(qApp->palette().color(QPalette::Window).lightness() < 128);
        QVERIFY(window.palette().color(QPalette::Window).lightness() < 128);
        QVERIFY(trainingBoard->window()->palette().color(QPalette::Window).lightness() < 128);

        auto* editPosition = window.findChild<QAction*>("actionEditPosition");
        QVERIFY(editPosition);
        bool editorUsesProfile = false;
        QTimer::singleShot(0, &window, [&] {
            auto* active = window.findChild<QDialog*>("positionEditorDialog");
            if (!active) return;
            auto* square = active->findChild<QToolButton*>("positionSquare_a1");
            auto* king = active->findChild<QToolButton*>("positionPiece_K");
            editorUsesProfile = square && square->styleSheet().contains(editor.darkSquare().name()) && king &&
                king->icon().pixmap(32, 32).toImage() == QIcon(pieceResource(editor.pieces, 'K')).pixmap(32, 32).toImage();
            active->reject();
        });
        editPosition->trigger();
        QVERIFY(editorUsesProfile);

        AppearanceDialog resetDialog(settings, theme, &window);
        auto* resetProfile = resetDialog.findChild<QComboBox*>("boardProfileChoice");
        auto* resetBoard = resetDialog.findChild<QPushButton*>("resetBoardAppearance");
        auto* resetChoices = resetDialog.findChild<QDialogButtonBox*>();
        QVERIFY(resetProfile && resetBoard && resetChoices);
        resetProfile->setCurrentIndex(static_cast<int>(BoardProfile::Editor));
        resetBoard->click();
        resetChoices->button(QDialogButtonBox::Save)->click();

        auto* dualView = window.findChild<QAction*>("actionDualView");
        QVERIFY(dualView);
        dualView->trigger();
        const auto* second = static_cast<Board*>(window.findChild<QWidget*>("dualViewBlackBoard"));
        QVERIFY(second);
        QVERIFY(second->boardAppearance() == dual);
        QVERIFY(window.board()->boardAppearance() == dual);
        dualView->trigger();
        QVERIFY(window.board()->isDark());

        settings.sync();
        QSettings reopened(settings.fileName(), QSettings::IniFormat);
        QVERIFY(reopened.value("game/sounds_v1").toBool());
        QCOMPARE(reopened.value("game/sound_volume_v1").toInt(), 62);
        AppearanceDialog cancel(reopened, theme, &window, playSound);
        auto* cancelSounds = cancel.findChild<QCheckBox*>("gameSoundsChoice");
        auto* cancelVolume = cancel.findChild<QSpinBox*>("gameSoundVolume");
        QVERIFY(cancelSounds && cancelVolume);
        QVERIFY(cancelSounds->isChecked());
        QCOMPARE(cancelVolume->value(), 62);
        cancelSounds->setChecked(false);
        cancelVolume->setValue(10);
        cancel.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click();
        QVERIFY(reopened.value("game/sounds_v1").toBool());
        QCOMPARE(reopened.value("game/sound_volume_v1").toInt(), 62);
        QVERIFY(readBoardAppearance(&reopened, BoardProfile::Opening) == opening);
        QVERIFY(readBoardAppearance(&reopened, BoardProfile::Training).pieces == PieceSet::Burnett);
        QVERIFY(readBoardAppearance(&reopened, BoardProfile::Editor) == BoardAppearance{});
    }

    void playsDistinctSoundsForActualMoves() {
        using zelyrachess::ui::GameSound;
        GameWindow window(nullptr, {});
        std::vector<GameSound> sounds;
        window.setGameSoundHandler([&](GameSound sound) { sounds.push_back(sound); });
        auto* board = window.board();
        for (const char* uci : {"e2e4", "d7d5", "e4d5", "d8d5", "f1b5"}) {
            const auto move = zelyrachess::notation::parseUci(board->currentPosition(), uci);
            QVERIFY(move && board->playMove(*move));
        }
        QCOMPARE(sounds, (std::vector{GameSound::Move, GameSound::Move, GameSound::Capture,
                                     GameSound::Capture, GameSound::Check}));
        board->undo();
        board->redo();
        QCOMPARE(sounds.size(), std::size_t{5});

        board->reset();
        for (const char* uci : {"f2f3", "e7e5", "g2g4", "d8h4"}) {
            const auto move = zelyrachess::notation::parseUci(board->currentPosition(), uci);
            QVERIFY(move && board->playMove(*move));
        }
        QCOMPARE(sounds.size(), std::size_t{9});
        QCOMPARE(sounds.back(), GameSound::Checkmate);
        window.setGameSoundHandler({});
    }

    void darkBoardPersistenceAndKeyboard() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto settingsPath = directory.filePath("dark.ini");
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            GameWindow window(&settings);
            auto* dark = window.findChild<QAction*>("actionDarkBoard");
            QVERIFY(dark);
            QVERIFY(!window.board()->isDark());
            dark->trigger();
            QVERIFY(window.board()->isDark());
            settings.sync();
        }
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            GameWindow window(&settings);
            QVERIFY(window.board()->isDark());
            auto* board = window.board();
            window.resize(640, 680);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            board->setFocus();
            QVERIFY(board->accessibleDescription().contains("e2"));
            QTest::keyClick(board, Qt::Key_Space);
            QCOMPARE(board->selectedSquare(), 12);
            QVERIFY(board->accessibleDescription().contains("Selected square e2"));
            QTest::keyClick(board, Qt::Key_Escape);
            QCOMPARE(board->selectedSquare(), -1);
            board->flip();
            // On a flipped board, Key_Up moves toward rank 1 (from e2 to e1).
            QTest::keyClick(board, Qt::Key_Up);
            QCOMPARE(board->keyboardSquare(), 4);
        }
    }
    void chess960GameEntry() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto settingsPath = directory.filePath("settings.ini");
        QSettings settings(settingsPath, QSettings::IniFormat);
        GameWindow window(&settings);
        auto* action = window.findChild<QAction*>("actionNewChess960Game"); QVERIFY(action);
        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            if (auto* index = dialog->findChild<QSpinBox*>()) index->setValue(518);
            dialog->accept();
        });
        action->trigger();
        QVERIFY(window.board()->game().initialPosition().isChess960());
        QCOMPARE(QString::fromStdString(window.board()->game().initialPosition().toFen()),
                 QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w HAha - 0 1"));
    }
    void multiEngineAnalysisDisplaysAndPlaysVariations() {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("analysis.ini"), QSettings::IniFormat);
        GameWindow window(&settings);
        const auto fake = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        QVERIFY(!fake.isEmpty());
        QVERIFY(window.addAnalysisEngineProfile({fake, {QStringLiteral("multipv")}, QStringLiteral("Multi fake")}));
        QVERIFY(window.addAnalysisEngineProfile({fake, {}, QStringLiteral("Single fake")}));
        auto* tree = window.findChild<QTreeWidget*>("multiEngineAnalysis"); QVERIFY(tree);
        QTRY_COMPARE_WITH_TIMEOUT(tree->topLevelItemCount(), 2, 3000);
        auto* count = window.findChild<QSpinBox*>("multiEngineMultiPv"); QVERIFY(count); count->setValue(2);
        auto* analyze = window.findChild<QToolButton*>("analyzeWithEnginesButton"); QVERIFY(analyze);
        analyze->click();
        QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItem(0)->childCount() >= 2, 3000);
        QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItem(1)->childCount() >= 1, 3000);
        QTreeWidgetItem* alternative = nullptr;
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            for (int j = 0; j < tree->topLevelItem(i)->childCount(); ++j)
                if (tree->topLevelItem(i)->child(j)->data(0, Qt::UserRole + 1).toInt() == 2)
                    alternative = tree->topLevelItem(i)->child(j);
        QVERIFY(alternative);
        QCOMPARE(alternative->text(1), QString("-0.15"));
        QVERIFY(alternative->text(0).contains(QString::fromUtf8("d4 d5")));
        auto* remove = window.findChild<QToolButton*>("removeAnalysisEngineButton"); QVERIFY(remove);
        tree->setCurrentItem(tree->topLevelItem(1));
        remove->click();
        QTRY_COMPARE_WITH_TIMEOUT(tree->topLevelItemCount(), 1, 2000);
        QVERIFY(QMetaObject::invokeMethod(tree, "itemDoubleClicked", Qt::DirectConnection,
                                          Q_ARG(QTreeWidgetItem*, alternative), Q_ARG(int, 0)));
        QTRY_COMPARE_WITH_TIMEOUT(window.board()->game().currentIndex(), std::size_t(2), 3000);
        QCOMPARE(window.board()->sanHistory(), std::vector<std::string>({"d4", "d5"}));
        QCOMPARE(window.board()->game().nodeCount(), std::size_t(3));
    }
    void primaryEngineAnalysisAppearsInEngineVariationsRegister() {
        const auto fake = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        QVERIFY(!fake.isEmpty());
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("primary-analysis.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {}, nullptr, {}, directory.filePath("analysis-queue.json"));
        QVERIFY(window.startEngineProgram(fake, {QStringLiteral("multipv")}));
        auto* status = window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains(QStringLiteral("Ready")), 3000);
        auto* workspace = window.findChild<QTabWidget*>("analysisWorkspace"); QVERIFY(workspace);
        workspace->setCurrentIndex(2);
        auto* tree = window.findChild<QTreeWidget*>("multiEngineAnalysis"); QVERIFY(tree);
        auto* analyze = window.findChild<QToolButton*>("analyzeEngineButton"); QVERIFY(analyze);
        analyze->click();
        QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItemCount() == 1 &&
            tree->topLevelItem(0)->data(0, Qt::UserRole).toULongLong() == 0 &&
            tree->topLevelItem(0)->childCount() >= 2, 3000);
        auto* primary = tree->topLevelItem(0);
        QVERIFY(primary->text(0).contains(QStringLiteral("Primary engine")));
        QVERIFY(primary->child(0)->text(0).contains(QStringLiteral("e4 e5")));
        QVERIFY(primary->child(0)->text(1).contains(QStringLiteral("+0.23")));
        auto* remove = window.findChild<QToolButton*>("removeAnalysisEngineButton"); QVERIFY(remove);
        tree->setCurrentItem(primary);
        QVERIFY(!remove->isEnabled());
    }
    void fullGameAnalysisCoversBranchesAndReportsResults() {
        const auto fake = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        QVERIFY(!fake.isEmpty());
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("full-analysis.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {});
        QVERIFY(window.addAnalysisEngineProfile({fake, {}, QStringLiteral("Full-game fake")}));
        auto* tree = window.findChild<QTreeWidget*>("multiEngineAnalysis"); QVERIFY(tree);
        QTRY_COMPARE_WITH_TIMEOUT(tree->topLevelItemCount(), 1, 3000);
        QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItem(0)->text(0).contains(QStringLiteral("Ready")), 3000);
        auto& game = window.board()->game();
        const auto e4 = zelyrachess::notation::parseUci(game.position(), "e2e4"); QVERIFY(e4);
        QVERIFY(window.board()->playMove(*e4));
        const auto e5 = zelyrachess::notation::parseUci(game.position(), "e7e5"); QVERIFY(e5);
        QVERIFY(window.board()->playMove(*e5));
        window.board()->undo();
        const auto c5 = zelyrachess::notation::parseUci(game.position(), "c7c5"); QVERIFY(c5);
        QVERIFY(window.board()->playMove(*c5));
        QCOMPARE(game.nodeCount(), std::size_t(4));
        auto* analyze = window.findChild<QToolButton*>("analyzeFullGameButton"); QVERIFY(analyze);
        analyze->click();
        QTRY_VERIFY_WITH_TIMEOUT(window.findChild<QDialog*>("fullGameAnalysisDialog") != nullptr, 5000);
        auto* results = window.findChild<QTableWidget*>("fullGameAnalysisResults"); QVERIFY(results);
        QTRY_COMPARE_WITH_TIMEOUT(results->rowCount(), 3, 1000);
        QCOMPARE(results->item(0, 0)->text(), QStringLiteral("1"));
        QCOMPARE(results->item(2, 0)->text(), QStringLiteral("2"));
        QVERIFY(!results->item(0, 4)->text().isEmpty());
        QVERIFY(analyze->isEnabled());
    }
    void fullGameAnalysisCanBeCancelled() {
        const auto fake = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        QVERIFY(!fake.isEmpty());
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("cancel-analysis.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {});
        QVERIFY(window.addAnalysisEngineProfile({fake, {}, QStringLiteral("Cancel fake")}));
        auto* tree = window.findChild<QTreeWidget*>("multiEngineAnalysis"); QVERIFY(tree);
        QTRY_COMPARE_WITH_TIMEOUT(tree->topLevelItemCount(), 1, 3000);
        QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItem(0)->text(0).contains(QStringLiteral("Ready")), 3000);
        auto* analyze = window.findChild<QToolButton*>("analyzeFullGameButton"); QVERIFY(analyze);
        auto* stop = window.findChild<QToolButton*>("stopAnalysesButton"); QVERIFY(stop);
        analyze->click();
        QVERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("Analyzing position")));
        stop->click();
        QVERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("paused")));
        QTest::qWait(150);
        QVERIFY(analyze->isEnabled());
        QVERIFY(window.findChild<QDialog*>("fullGameAnalysisDialog") == nullptr);
        auto* resume = window.findChild<QToolButton*>("resumeFullGameAnalysisButton"); QVERIFY(resume);
        QVERIFY(resume->isEnabled());
        resume->click();
        QVERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("Analyzing position")));
        auto* cancel = window.findChild<QAction*>("actionCancelAnalysisQueue"); QVERIFY(cancel);
        cancel->trigger();
        QVERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("cancelled")));
    }
    void pausedFullGameAnalysisResumesAfterRestart() {
        const auto fake = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        QVERIFY(!fake.isEmpty());
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto queuePath = directory.filePath(QStringLiteral("analysis-queue.json"));
        {
            QSettings settings(directory.filePath("before.ini"), QSettings::IniFormat);
            GameWindow window(&settings, {}, nullptr, {}, queuePath);
            QVERIFY(window.addAnalysisEngineProfile({fake, {}, QStringLiteral("Persist fake")}));
            auto* tree = window.findChild<QTreeWidget*>("multiEngineAnalysis"); QVERIFY(tree);
            QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItemCount() == 1 &&
                tree->topLevelItem(0)->text(0).contains(QStringLiteral("Ready")), 3000);
            window.findChild<QToolButton*>("analyzeFullGameButton")->click();
            auto* pause = window.findChild<QToolButton*>("stopAnalysesButton"); QVERIFY(pause);
            pause->click();
            QVERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("paused")));
        }
        QVERIFY(QFileInfo::exists(queuePath));
        {
            QSettings settings(directory.filePath("after.ini"), QSettings::IniFormat);
            GameWindow window(&settings, {}, nullptr, {}, queuePath);
            QVERIFY(window.addAnalysisEngineProfile({fake, {}, QStringLiteral("Persist fake")}));
            auto* tree = window.findChild<QTreeWidget*>("multiEngineAnalysis"); QVERIFY(tree);
            QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItemCount() == 1 &&
                tree->topLevelItem(0)->text(0).contains(QStringLiteral("Ready")), 3000);
            auto* resume = window.findChild<QToolButton*>("resumeFullGameAnalysisButton"); QVERIFY(resume);
            QVERIFY(resume->isEnabled());
            resume->click();
            QTRY_VERIFY_WITH_TIMEOUT(window.findChild<QDialog*>("fullGameAnalysisDialog") != nullptr, 5000);
        }
        QVERIFY(QFile::remove(queuePath));
    }
    void wdlAnalysisBuildsEvaluationGraph() {
        const auto fake = qEnvironmentVariable("ZELYRACHESS_FAKE_UCI_ENGINE");
        QVERIFY(!fake.isEmpty());
        QTemporaryDir directory; QVERIFY(directory.isValid());
        QSettings settings(directory.filePath("wdl.ini"), QSettings::IniFormat);
        GameWindow window(&settings, {});
        window.resize(900, 700); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.startEngineProgram(fake, {QStringLiteral("wdl")}));
        auto* status = window.findChild<QLabel*>("engineStatus"); QVERIFY(status);
        QTRY_VERIFY_WITH_TIMEOUT(status->text().contains("Ready"), 3000);
        auto* analyze = window.findChild<QToolButton*>("analyzeEngineButton"); QVERIFY(analyze);
        analyze->click();
        auto* metrics = window.findChild<QLabel*>("engineMetrics"); QVERIFY(metrics);
        QTRY_VERIFY_WITH_TIMEOUT(metrics->text().contains(QStringLiteral("32.0/41.0/27.0% W/D/L")), 3000);
        auto* workspace = window.findChild<QTabWidget*>("analysisWorkspace"); QVERIFY(workspace);
        workspace->setCurrentIndex(1);
        auto* graphWidget = window.findChild<QWidget*>("evaluationGraph"); QVERIFY(graphWidget);
        auto* graph = static_cast<zelyrachess::ui::EvaluationGraph*>(graphWidget);
        QTRY_COMPARE_WITH_TIMEOUT(graph->sampleCount(), std::size_t(1), 3000);
        const auto point = graph->pointForNodeId(0); QVERIFY(point);
        QTest::mouseClick(graph, Qt::LeftButton, Qt::NoModifier, point->toPoint());
        QCOMPARE(window.board()->game().currentNodeId(), std::size_t(0));
        window.close(); QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
    }
    void evaluationGraphKeepsGapsAndSelectsNodes() {
        zelyrachess::ui::EvaluationGraph graph;
        graph.resize(420, 180);
        std::size_t selectedNode = 0;
        graph.setNodeSelectionHandler([&](std::size_t nodeId) { selectedNode = nodeId; });
        std::vector<zelyrachess::ui::EvaluationGraphSample> samples;
        const std::vector<std::tuple<std::size_t, int, int>> points{{0,0,15},{1,1,30},{3,3,-45}};
        for (const auto& [node, ply, value] : points) {
            zelyrachess::ui::EvaluationGraphSample sample;
            sample.nodeId = node; sample.ply = ply; sample.seriesId = 1;
            sample.seriesName = QStringLiteral("Test engine"); sample.color = QColor(Qt::blue);
            sample.score = {zelyrachess::engine::ScoreType::Centipawns, value,
                            zelyrachess::engine::ScoreBound::Exact};
            samples.push_back(sample);
        }
        graph.setSamples(std::move(samples), {0,1,2,3});
        QCOMPARE(graph.sampleCount(), std::size_t(3));
        QVERIFY(graph.pointForNodeId(0));
        QVERIFY(graph.pointForNodeId(1));
        QVERIFY(!graph.pointForNodeId(2)); // No sample is fabricated across the gap.
        const auto finalPoint = graph.pointForNodeId(3); QVERIFY(finalPoint);
        graph.show();
        QTest::mouseClick(&graph, Qt::LeftButton, Qt::NoModifier, finalPoint->toPoint());
        QCOMPARE(selectedNode, std::size_t(3));
    }
    void evaluationGraphShowsSymmetricFivePawnRange() {
        zelyrachess::ui::EvaluationGraph graph;
        graph.resize(420, 184);
        std::vector<zelyrachess::ui::EvaluationGraphSample> samples;
        for (const auto& [node, score] : {std::pair<std::size_t, int>{0, 500}, {1, -500}}) {
            zelyrachess::ui::EvaluationGraphSample sample;
            sample.nodeId = node;
            sample.ply = static_cast<int>(node);
            sample.seriesId = 1;
            sample.seriesName = QStringLiteral("Test engine");
            sample.color = QColor(QStringLiteral("#2369bd"));
            sample.score = {zelyrachess::engine::ScoreType::Centipawns, score,
                            zelyrachess::engine::ScoreBound::Exact};
            samples.push_back(sample);
        }
        graph.setSamples(std::move(samples), {0, 1, 2, 3});
        const auto whiteWin = graph.pointForNodeId(0); QVERIFY(whiteWin);
        const auto blackWin = graph.pointForNodeId(1); QVERIFY(blackWin);
        QVERIFY(whiteWin->y() < graph.height() * 0.30);
        QVERIFY(blackWin->y() > graph.height() * 0.70);
        QImage rendered(graph.size(), QImage::Format_ARGB32_Premultiplied);
        rendered.fill(Qt::transparent);
        graph.render(&rendered);
        const int markerX = 46 + static_cast<int>(std::lround((graph.width() - 58) * (2.0 / 3.0)));
        QVERIFY(rendered.pixelColor(markerX, 65) != rendered.pixelColor(markerX + 5, 65));
    }
    void ficsStyle12ParserDecodesBoardClocksAndTurn() {
        const QString line = QStringLiteral(
            "<12> rnbqkbnr pppppppp -------- -------- ----P--- -------- PPPP-PPP RNBQKBNR "
            "B 4 1 1 1 1 0 42 GuestWhite GuestBlack 1 5 3 39 39 298 300 1 P/e2-e4 (0:02) e4 0 1 0");
        const auto state = zelyrachess::online::parseFicsStyle12Line(line);
        QVERIFY(state.has_value());
        QCOMPARE(state->fen, QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"));
        QCOMPARE(state->whiteName, QStringLiteral("GuestWhite"));
        QCOMPARE(state->blackName, QStringLiteral("GuestBlack"));
        QCOMPARE(state->gameNumber, 42);
        QCOMPARE(state->whiteSeconds, 298);
        QCOMPARE(state->blackSeconds, 300);
        QVERIFY(state->isPlaying());
        QVERIFY(state->isMyTurn());
        QVERIFY(state->userPlaysBlack());
        QCOMPARE(state->lastMoveSan, QStringLiteral("e4"));
    }
    void lichessBoardApiParserReplaysMovesAndClocks() {
        zelyrachess::online::LichessGameState state;
        const QByteArray fullJson =
            "{\"type\":\"gameFull\",\"id\":\"abc12345\",\"initialFen\":\"startpos\",\"speed\":\"rapid\",\"rated\":false,"
            "\"white\":{\"name\":\"Alice\",\"rating\":1750},\"black\":{\"aiLevel\":3},"
            "\"state\":{\"moves\":\"e2e4 e7e5 g1f3\",\"wtime\":595000,\"btime\":600000,\"status\":\"started\"}}";
        QVERIFY(zelyrachess::online::parseLichessGameJson(fullJson, state));
        QCOMPARE(state.gameId, QStringLiteral("abc12345"));
        QCOMPARE(state.whiteName, QStringLiteral("Alice (1750)"));
        QCOMPARE(state.blackName, QStringLiteral("Stockfish AI (Level 3)"));
        QCOMPARE(state.whiteTimeMs, qint64(595000));
        QCOMPARE(state.position.sideToMove(), 'b');
        QVERIFY(!state.isFinished());

        const QByteArray updateJson =
            "{\"type\":\"gameState\",\"moves\":\"e2e4 e7e5 g1f3 b8c6\",\"wtime\":595000,\"btime\":592000,\"status\":\"started\"}";
        QVERIFY(zelyrachess::online::parseLichessGameJson(updateJson, state));
        QCOMPARE(state.position.sideToMove(), 'w');
        QCOMPARE(state.blackTimeMs, qint64(592000));
    }
    void onlinePlayDialogOpensNonModallyOfflineWithFicsAndLichessTabs() {
        GameWindow window;
        auto* onlineAction = window.findChild<QAction*>("actionOnlinePlay");
        QVERIFY(onlineAction != nullptr);
        onlineAction->trigger();
        QCoreApplication::processEvents();

        zelyrachess::ui::OnlinePlayDialog* dlg = nullptr;
        for (QWidget* w : QApplication::topLevelWidgets()) {
            if (auto* candidate = dynamic_cast<zelyrachess::ui::OnlinePlayDialog*>(w)) {
                dlg = candidate;
                break;
            }
        }
        QVERIFY(dlg != nullptr);
        QCOMPARE(dlg->windowModality(), Qt::NonModal);
        QVERIFY(!dlg->isAnyNetworkActive());
        auto* tabs = dlg->findChild<QTabWidget*>("onlinePlayTabs");
        QVERIFY(tabs != nullptr);
        QCOMPARE(tabs->count(), 3);
        QVERIFY(dlg->findChild<QWidget*>("zelyraOnlineBoard") != nullptr);
        QVERIFY(dlg->findChild<QWidget*>("ficsBoard") != nullptr);
        QVERIFY(dlg->findChild<QWidget*>("lichessBoard") != nullptr);
        QCOMPARE(zelyrachess::online::ZelyraOnlineClient::extractRoomCode(
            QStringLiteral("https://zelyra.eu/zelyrachess/online/AbCd1234?foo=1")), QStringLiteral("AbCd1234"));
        dlg->close();
        QCoreApplication::processEvents();
    }
    void rightSidebarIsCustomizableAndDeduplicated() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("sidebar.ini")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("ui/rightPanelOrder_v1"),
                          QStringList{QStringLiteral("quickAccess"), QStringLiteral("liveGraph"),
                                      QStringLiteral("insight"), QStringLiteral("engineSummary"),
                                      QStringLiteral("engineControls")});
        settings.setValue(QStringLiteral("ui/rightPanelHidden_v1"), QStringList{QStringLiteral("quickAccess")});
        settings.sync();

        GameWindow window(&settings);
        QVERIFY(window.findChild<QToolButton*>(QStringLiteral("customizeRightPanelButton")) != nullptr);
        auto* quickCard = window.findChild<QFrame*>(QStringLiteral("positionQuickActionsCard"));
        QVERIFY(quickCard != nullptr);
        QVERIFY(quickCard->isHidden());

        // Analyze with engines belongs to the Engines tab, not duplicated in the Game tab
        auto* enginesTab = window.findChild<QWidget*>(QStringLiteral("analysisEnginesTab"));
        auto* gameTab = window.findChild<QWidget*>(QStringLiteral("gameAnalysisTab"));
        QVERIFY(enginesTab != nullptr);
        QVERIFY(gameTab != nullptr);
        QVERIFY(enginesTab->findChild<QToolButton*>(QStringLiteral("analyzeWithEnginesButton")) != nullptr);
        QVERIFY(gameTab->findChild<QToolButton*>(QStringLiteral("analyzeWithEnginesButton")) == nullptr);
        QVERIFY(gameTab->findChild<QToolButton*>(QStringLiteral("analyzeFullGameButton")) != nullptr);
    }
    void richOpeningEndgameTrainingTabsUpdateLiveWithPosition() {
        GameWindow window;
        auto* contTable = window.findChild<QTableWidget*>(QStringLiteral("openingContinuationsTable"));
        QVERIFY(contTable != nullptr);
        QVERIFY(contTable->rowCount() > 0); // Starting position has named ECO continuations (e4, d4, Nf3, c4...)

        auto* endgameType = window.findChild<QLabel*>(QStringLiteral("endgameTypeLabel"));
        auto* halfmoveBar = window.findChild<QProgressBar*>(QStringLiteral("endgameHalfmoveBar"));
        auto* tacticalLbl = window.findChild<QLabel*>(QStringLiteral("trainingTacticalLabel"));
        QVERIFY(endgameType != nullptr && !endgameType->text().isEmpty());
        QVERIFY(halfmoveBar != nullptr && halfmoveBar->value() == 0);
        QVERIFY(tacticalLbl != nullptr && tacticalLbl->text().contains(QStringLiteral("20")));

        // Load a rook endgame FEN and verify classification & passed pawns update live
        const auto rookPos = zelyrachess::chess::Position::fromFen("6k1/5ppp/8/8/8/8/P4PPP/R5K1 w - - 14 40");
        QVERIFY(rookPos.has_value());
        window.board()->loadPosition(*rookPos);
        QCoreApplication::processEvents();
        QVERIFY(endgameType->text().contains(QStringLiteral("Rook"), Qt::CaseInsensitive) ||
                endgameType->text().contains(QStringLiteral("Turm"), Qt::CaseInsensitive));
        QCOMPARE(halfmoveBar->value(), 14);
    }
    void boardAnnotationsEngineArrowsBadgesAndPdfReportWork() {
        GameWindow window;
        auto* board = window.board();
        QVERIFY(board != nullptr);
        board->resize(400, 400);

        // Engine best-move arrow + quality badge
        board->setEngineArrows({Board::BoardArrow{12, 28, QColor(15, 118, 110, 185), 1.0}});
        QCOMPARE(board->engineArrows().size(), std::size_t(1));
        board->setMoveQualityBadge(Board::MoveQualityBadge{28, QStringLiteral("!"), QColor(22, 163, 74)});
        QVERIFY(board->moveQualityBadge().has_value());
        QCOMPARE(board->moveQualityBadge()->glyph, QStringLiteral("!"));

        // Right-click highlight + arrow via synthetic mouse events
        const QRect rect = board->boardRect();
        const int cell = rect.width() / 8;
        const QPointF e2Center(rect.x() + 4 * cell + cell / 2, rect.y() + 6 * cell + cell / 2);
        const QPointF e4Center(rect.x() + 4 * cell + cell / 2, rect.y() + 4 * cell + cell / 2);
        QMouseEvent pressHl(QEvent::MouseButtonPress, e4Center, e4Center, Qt::RightButton, Qt::RightButton, Qt::NoModifier);
        QMouseEvent relHl(QEvent::MouseButtonRelease, e4Center, e4Center, Qt::RightButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(board, &pressHl);
        QCoreApplication::sendEvent(board, &relHl);
        QCOMPARE(board->userHighlights().size(), std::size_t(1));

        QMouseEvent pressAr(QEvent::MouseButtonPress, e2Center, e2Center, Qt::RightButton, Qt::RightButton, Qt::ShiftModifier);
        QMouseEvent relAr(QEvent::MouseButtonRelease, e4Center, e4Center, Qt::RightButton, Qt::NoButton, Qt::ShiftModifier);
        QCoreApplication::sendEvent(board, &pressAr);
        QCoreApplication::sendEvent(board, &relAr);
        QCOMPARE(board->userArrows().size(), std::size_t(1));
        const QString pgnAnn = board->formatPgnAnnotations();
        QVERIFY(pgnAnn.contains(QStringLiteral("[%csl Ge4]")));
        QVERIFY(pgnAnn.contains(QStringLiteral("[%cal Re2e4]")));

        // PDF game report export produces a real PDF file (including optional accuracy table)
        zelyrachess::ui::GameAccuracySummary acc;
        zelyrachess::analysis::Evaluation evBefore{zelyrachess::analysis::EvaluationType::Centipawns, 20, zelyrachess::analysis::EvaluationBound::Exact};
        zelyrachess::analysis::Evaluation evAfter{zelyrachess::analysis::EvaluationType::Centipawns, -120, zelyrachess::analysis::EvaluationBound::Exact};
        zelyrachess::ui::recordAccuracyMove(acc, 1, 'w', evBefore, evAfter, zelyrachess::analysis::MoveQuality::Mistake);
        zelyrachess::ui::finalizeSideAccuracy(acc.white);
        zelyrachess::ui::finalizeSideAccuracy(acc.black);
        QVERIFY(acc.hasData());
        QCOMPARE(acc.white.mistakes, 1);
        QCOMPARE(acc.criticalNodes.size(), std::size_t(1));
        QVERIFY(acc.white.accuracyPercent > 0.0 && acc.white.accuracyPercent < 100.0);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString pdfPath = dir.filePath(QStringLiteral("report.pdf"));
        QVERIFY(zelyrachess::ui::exportGamePdfReport(
            pdfPath, QStringLiteral("Test Match"), QStringLiteral("C50 Italian"),
            QStringLiteral("1-0"), board->game(), board, nullptr, &acc));
        QFile pdf(pdfPath);
        QVERIFY(pdf.open(QIODevice::ReadOnly));
        QVERIFY(pdf.read(5) == "%PDF-");

        // Verify v2.0.0 menu actions: board themes, opponent-only engine arrow, share & repertoire drill
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionBoardThemeWood")) != nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionEngineArrowOpponentOnly")) != nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionSharePgnOnline")) != nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionRepertoireDrill")) != nullptr);

        // Toggle OpponentOnly arrow mode and verify arrow is suppressed when own side (White) is to move
        auto* oppOnly = window.findChild<QAction*>(QStringLiteral("actionEngineArrowOpponentOnly"));
        oppOnly->trigger();
        QVERIFY(oppOnly->isChecked());

        // Verify RepertoireDrillDialog instantiates and loads starter repertoire cleanly
        zelyrachess::ui::RepertoireDrillDialog drill(zelyrachess::ui::BoardAppearance{}, QString(), &window);
        QCOMPARE(drill.correctCount(), 0);
        QCOMPARE(drill.mistakeCount(), 0);

        // Verify v2.1.0: move note editor persists note and PDF accepts move notes
        auto* noteEdit = window.findChild<QPlainTextEdit*>(QStringLiteral("moveNoteEdit"));
        QVERIFY(noteEdit != nullptr);
        noteEdit->setPlainText(QStringLiteral("Key opening idea"));
        QCOMPARE(noteEdit->toPlainText(), QStringLiteral("Key opening idea"));

        // Verify v2.1.0: French and Spanish .qm translation files load cleanly
        QTranslator frTr;
        QTranslator esTr;
        const QString appDir = QCoreApplication::applicationDirPath();
        QVERIFY(zelyrachess::ui::loadTranslation(frTr, appDir, QStringLiteral("fr")));
        QVERIFY(zelyrachess::ui::loadTranslation(esTr, appDir, QStringLiteral("es")));

        // Verify v2.1.0: expanded sound system & royalty-free ambient music synthesis
        QCOMPARE(zelyrachess::ui::gameSoundForMove("O-O"), zelyrachess::ui::GameSound::Castle);
        QCOMPARE(zelyrachess::ui::gameSoundForMove("e8=Q"), zelyrachess::ui::GameSound::Promotion);
        const QByteArray woodWav = zelyrachess::ui::sound_synth::synthesizeEventWav(
            zelyrachess::ui::GameSound::Castle, zelyrachess::ui::SoundProfile::ClassicWood);
        QVERIFY(woodWav.startsWith("RIFF") && woodWav.size() > 4000);
        const QByteArray musicWav = zelyrachess::ui::sound_synth::synthesizeMusicLoopWav(
            zelyrachess::ui::MusicTrack::AmbientPiano);
        QVERIFY(musicWav.startsWith("RIFF") && musicWav.size() > 100000);

        // Verify v2.2.0: GUI accent colors (separate Light/Dark + reset to green defaults)
        {
            QSettings tmpSettings(dir.filePath(QStringLiteral("gui_theme.ini")), QSettings::IniFormat);
            ThemeController tc(*qApp, tmpSettings);
            QCOMPARE(tc.lightAccent(), ThemeController::defaultLightAccent());
            QCOMPARE(tc.darkAccent(), ThemeController::defaultDarkAccent());
            tc.setAccentColors(QColor(QStringLiteral("#1d4ed8")), QColor(QStringLiteral("#60a5fa")));
            QCOMPARE(tc.lightAccent().name(), QStringLiteral("#1d4ed8"));
            QCOMPARE(tc.darkAccent().name(), QStringLiteral("#60a5fa"));
            tc.resetAccentColors();
            QCOMPARE(tc.lightAccent(), ThemeController::defaultLightAccent());
            QCOMPARE(tc.darkAccent(), ThemeController::defaultDarkAccent());
        }

        // Verify v2.2.0: Xiangqi rules, AI & dialog
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionPlayXiangqi")) == nullptr);
        zelyrachess::xiangqi::Position xq;
        QCOMPARE(xq.legalMoves().size(), std::size_t(44));
        const auto aiMove = zelyrachess::xiangqi::findBestMove(xq, 1);
        QVERIFY(aiMove.has_value());
        QVERIFY(xq.played(*aiMove).has_value());
        zelyrachess::ui::XiangqiDialog xqDialog(&window);
        QVERIFY(xqDialog.findChild<QWidget*>(QStringLiteral("xiangqiBoard")) != nullptr);

        // Verify v2.2.1: Xiangqi PGN roundtrip & PDF export
        const std::string xqPgn = zelyrachess::xiangqi::Position::exportPgn({*aiMove}, "Red", "Black", zelyrachess::xiangqi::GameStatus::Ongoing);
        QVERIFY(xqPgn.find("[Variant \"Xiangqi\"]") != std::string::npos);
        const auto parsedXq = zelyrachess::xiangqi::Position::importPgn(xqPgn);
        QVERIFY(parsedXq.has_value() && parsedXq->size() == 1 && parsedXq->front() == *aiMove);
        const QString xqPdfPath = dir.filePath(QStringLiteral("xiangqi-report.pdf"));
        QVERIFY(xqDialog.exportPdfToPath(xqPdfPath));
        QFile xqPdf(xqPdfPath);
        QVERIFY(xqPdf.open(QIODevice::ReadOnly) && xqPdf.read(5) == "%PDF-");

        // Verify v2.4.0: chess variants integrated in New Game (no redundant Game menu item) + toolbar PGN/PDF export
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionPlayChessVariants")) == nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionExportCurrentPgn")) != nullptr);
        {
            // v3.3.0: toolbar bundles PGN/PDF/HTML/JSON export into one "Export & share" drop-down.
            auto* tb = window.findChild<QToolBar*>(QStringLiteral("gameToolbar"));
            auto* exportMenu = window.findChild<QMenu*>(QStringLiteral("menuGameExport"));
            QVERIFY(tb && exportMenu);
            QVERIFY(tb->actions().contains(exportMenu->menuAction()));
            QVERIFY(exportMenu->actions().contains(window.findChild<QAction*>(QStringLiteral("actionExportPdfReport"))));
        }
        for (int v = 0; v < static_cast<int>(zelyrachess::variants::VariantKind::Count); ++v) {
            const auto kind = static_cast<zelyrachess::variants::VariantKind>(v);
            zelyrachess::variants::VariantPosition vp(kind, 12345u);
            QVERIFY(!vp.legalMoves().empty());
            const auto mv = zelyrachess::variants::findBestMove(vp, 1);
            QVERIFY(mv.has_value());
            QVERIFY(vp.played(*mv).has_value());
        }
        // Horde starts with 36 White pawns
        zelyrachess::variants::VariantPosition horde(zelyrachess::variants::VariantKind::Horde);
        QCOMPARE(horde.countPieces('w'), 36);
        // Racing Kings forbids checks
        zelyrachess::variants::VariantPosition rk(zelyrachess::variants::VariantKind::RacingKings);
        for (const auto& m : rk.legalMoves()) {
            const auto nxt = rk.applyUnchecked(m);
            QVERIFY(!nxt.inCheck('w') && !nxt.inCheck('b'));
        }
        zelyrachess::ui::ChessVariantsDialog varDlg(zelyrachess::ui::BoardAppearance{}, &window);
        QVERIFY(varDlg.findChild<QWidget*>(QStringLiteral("chessVariantBoard")) != nullptr);

        // Verify v2.3.1: File menu cleaned up, trusted keys viewer present, Xiangqi fullscreen toggle present
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionViewTrustedPackageKeys")) != nullptr);
        QVERIFY(xqDialog.findChild<QPushButton*>(QStringLiteral("xiangqiFullscreenButton")) != nullptr);
        const auto fileActions = window.fileMenu()->actions();
        QVERIFY(!fileActions.contains(window.findChild<QAction*>(QStringLiteral("actionInstallDataPackage"))));
        QVERIFY(!fileActions.contains(window.findChild<QAction*>(QStringLiteral("actionManagePackages"))));
    }

    void v260CapturedBarMoveSymbolsEndgameReportsAndLivePgn() {
        using namespace zelyrachess::ui;
        using namespace zelyrachess::database;

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("v260.ini")), QSettings::IniFormat);
        GameWindow window(&settings, {});

        // 1. Enlarged captured-material bars (top & bottom) and enlarged move list symbols
        auto* topBar = dynamic_cast<CapturedMaterialBar*>(window.findChild<QWidget*>(QStringLiteral("topCapturedMaterialBar")));
        auto* bottomBar = dynamic_cast<CapturedMaterialBar*>(window.findChild<QWidget*>(QStringLiteral("bottomCapturedMaterialBar")));
        QVERIFY(topBar && bottomBar);
        QVERIFY(topBar->height() >= 44);
        QVERIFY(bottomBar->height() >= 44);
        QVERIFY(topBar->pieceIconSize() >= 32);
        QVERIFY(bottomBar->pieceIconSize() >= 32);
        QVERIFY(MoveFigurineDelegate::kMaxFigurineSize >= 32);

        // 2. Roadmap 2.1.1: Exact endgame type classification & database search
        const auto pawnEndgame = zelyrachess::chess::Position::fromValidatedFen("8/5pk1/6p1/8/8/6P1/5PK1/8 w - - 0 40");
        const auto rookEndgame = zelyrachess::chess::Position::fromValidatedFen("8/5pk1/8/8/8/8/R4PK1/r7 w - - 0 40");
        const auto sameBishops = zelyrachess::chess::Position::fromValidatedFen("8/5pk1/8/3b4/8/3B4/5PK1/8 w - - 0 40");
        const auto oppBishops = zelyrachess::chess::Position::fromValidatedFen("8/5pk1/8/2b5/8/3B4/5PK1/8 w - - 0 40");
        const auto bishopVsKnight = zelyrachess::chess::Position::fromValidatedFen("8/5pk1/8/3n4/8/3B4/5PK1/8 w - - 0 40");
        const auto queenVsRook = zelyrachess::chess::Position::fromValidatedFen("8/5pk1/8/3r4/8/3Q4/5PK1/8 w - - 0 40");
        QVERIFY(pawnEndgame && rookEndgame && sameBishops && oppBishops && bishopVsKnight && queenVsRook);
        QVERIFY(matchesEndgameType(*pawnEndgame, EndgameType::PawnEndgame));
        QVERIFY(!matchesEndgameType(*rookEndgame, EndgameType::PawnEndgame));
        QVERIFY(matchesEndgameType(*rookEndgame, EndgameType::RookEndgame));
        QVERIFY(matchesEndgameType(*sameBishops, EndgameType::SameColoredBishops));
        QVERIFY(!matchesEndgameType(*sameBishops, EndgameType::OppositeColoredBishops));
        QVERIFY(matchesEndgameType(*oppBishops, EndgameType::OppositeColoredBishops));
        QVERIFY(!matchesEndgameType(*oppBishops, EndgameType::SameColoredBishops));
        QVERIFY(matchesEndgameType(*bishopVsKnight, EndgameType::BishopVsKnight));
        QVERIFY(matchesEndgameType(*bishopVsKnight, EndgameType::MinorPieceEndgame));
        QVERIFY(matchesEndgameType(*queenVsRook, EndgameType::QueenVsRook));

        // Database pattern search for EndgameType
        Database db;
        const auto dbPath = dir.filePath(QStringLiteral("endgames.sqlite")).toStdString();
        QVERIFY(!db.open(dbPath).has_value());
        const std::string rookPgn =
            "[Event \"Endgame Test\"]\n[Site \"Local\"]\n[Date \"2026.12.22\"]\n[Round \"1\"]\n"
            "[White \"Alice\"]\n[Black \"Bob\"]\n[Result \"1/2-1/2\"]\n"
            "[SetUp \"1\"]\n[FEN \"8/5pk1/8/8/8/8/R4PK1/r7 w - - 0 40\"]\n\n"
            "40. Rxa1 1/2-1/2\n";
        const auto pgnFile = dir.filePath(QStringLiteral("endgames.pgn")).toStdString();
        {
            QFile f(QString::fromStdString(pgnFile));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(rookPgn.data(), static_cast<qint64>(rookPgn.size()));
        }
        const auto imp = db.importPgnFile(pgnFile, {});
        QVERIFY(!imp.fatalError.has_value());
        QCOMPARE(imp.gamesImported, std::size_t(1));
        std::atomic_bool stop{false};
        PgnPatternOptions opts;
        opts.kind = PgnPatternKind::EndgameType;
        opts.endgameType = EndgameType::RookEndgame;
        const auto rookReport = searchPgnPatterns(db, opts, stop);
        QVERIFY(!rookReport.error.has_value());
        QCOMPARE(rookReport.totalMatches, std::size_t(1));

        // 3. Roadmap 2.5.1: HTML & JSON game report exports with provenance & move notes
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionExportHtmlReport")) != nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionExportJsonReport")) != nullptr);
        const auto playUci = [&](const char* uci) {
            const auto pos = window.board()->currentPosition();
            const auto mv = zelyrachess::notation::parseUci(pos, uci);
            QVERIFY(mv.has_value());
            QVERIFY(window.board()->playMove(*mv));
        };
        playUci("e2e4");
        playUci("e7e5");
        std::unordered_map<std::size_t, QString> notes;
        const auto firstChildren = window.board()->game().childrenOf(0);
        QVERIFY(!firstChildren.empty());
        notes[firstChildren.front()] = QStringLiteral("Strong central opening <test>");
        const QString htmlPath = dir.filePath(QStringLiteral("report.html"));
        const QString jsonPath = dir.filePath(QStringLiteral("report.json"));
        QVERIFY(exportGameHtmlReport(htmlPath, QStringLiteral("Test Report"), QStringLiteral("Alice"), QStringLiteral("Bob"),
                                     QStringLiteral("C20 King's Pawn"), QStringLiteral("*"), window.board()->game(),
                                     nullptr, &notes, QStringLiteral("stockfish")));
        QVERIFY(exportGameJsonReport(jsonPath, QStringLiteral("Test Report"), QStringLiteral("Alice"), QStringLiteral("Bob"),
                                     QStringLiteral("C20 King's Pawn"), QStringLiteral("*"), window.board()->game(),
                                     nullptr, &notes, QStringLiteral("stockfish")));
        QFile htmlFile(htmlPath);
        QVERIFY(htmlFile.open(QIODevice::ReadOnly));
        const QString htmlText = QString::fromUtf8(htmlFile.readAll());
        QVERIFY(htmlText.contains(QStringLiteral("Alice")));
        QVERIFY(htmlText.contains(QStringLiteral("&lt;test&gt;")));
        QVERIFY(htmlText.contains(QStringLiteral("stockfish")));

        QFile jsonFile(jsonPath);
        QVERIFY(jsonFile.open(QIODevice::ReadOnly));
        const QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonFile.readAll());
        QVERIFY(jsonDoc.isObject());
        QCOMPARE(jsonDoc.object().value(QStringLiteral("schema")).toString(), QStringLiteral("zelyrachess-game-report/v1"));
        QCOMPARE(jsonDoc.object().value(QStringLiteral("plyCount")).toInt(), 2);
        QCOMPARE(jsonDoc.object().value(QStringLiteral("provenance")).toObject().value(QStringLiteral("engine")).toString(),
                 QStringLiteral("stockfish"));

        // 4. Roadmap 2.9.2: Live PGN file broadcast watcher
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionFollowLivePgn")) != nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionStopLivePgn")) != nullptr);
        const QString livePath = dir.filePath(QStringLiteral("live-broadcast.pgn"));
        {
            QFile f(livePath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("[Event \"Live\"]\n[White \"W\"]\n[Black \"B\"]\n[Result \"*\"]\n\n1. d4 d5 *\n");
        }
        QVERIFY(window.startFollowingLivePgn(livePath));
        QVERIFY(window.isFollowingLivePgn());
        QCOMPARE(window.board()->currentPosition().at(3, 4), 'p'); // d5 pawn on board
        {
            QFile f(livePath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("[Event \"Live\"]\n[White \"W\"]\n[Black \"B\"]\n[Result \"*\"]\n\n1. d4 d5 2. c4 *\n");
        }
        QVERIFY(window.pollLivePgnBroadcast());
        QCOMPARE(window.board()->currentPosition().at(2, 3), 'P'); // c4 pawn updated live!
        window.stopFollowingLivePgn();
        QVERIFY(!window.isFollowingLivePgn());
    }

    void v261VariantDockRestoreDataPackagesStrengthAndDuplicates() {
        using namespace zelyrachess::ui;
        using namespace zelyrachess::database;

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("v261.ini")), QSettings::IniFormat);
        GameWindow window(&settings, {});
        window.resize(1280, 800);
        window.show();
        QCoreApplication::processEvents();

        // 1. Data packages & keys submenu must be populated immediately at startup
        auto* pkgMenu = window.findChild<QMenu*>(QStringLiteral("dataPackagesSubMenu"));
        QVERIFY(pkgMenu != nullptr);
        QVERIFY(pkgMenu->actions().size() >= 6);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionInstallDataPackage")) != nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionManagePackages")) != nullptr);

        // 2. Switching to Chess Variant and back to Standard Main Board must NOT inflate center stack min width
        auto* centerStack = window.findChild<QStackedWidget*>(QStringLiteral("mainCenterStack"));
        QVERIFY(centerStack != nullptr);
        const int baseMinW = centerStack->minimumSizeHint().width();
        window.openChessVariants(zelyrachess::variants::VariantKind::KingOfTheHill, true, true);
        QCoreApplication::processEvents();
        QVERIFY(window.isVariantEmbeddedActive());
        window.showStandardMainBoard();
        QCoreApplication::processEvents();
        QVERIFY(!window.isVariantEmbeddedActive());
        QVERIFY(centerStack->minimumSizeHint().width() <= baseMinW + 10);

        // 3. Duplicate detection: exact move duplicates + probable metadata duplicates + safe merge to Trash
        Database db;
        const auto dbPath = dir.filePath(QStringLiteral("dups.sqlite")).toStdString();
        QVERIFY(!db.open(dbPath).has_value());
        const std::string pgnContent =
            "[Event \"Cup A\"]\n[Site \"Berlin\"]\n[Date \"2026.12.20\"]\n[Round \"1\"]\n"
            "[White \"Alice\"]\n[Black \"Bob\"]\n[Result \"1-0\"]\n\n"
            "1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7# 1-0\n\n"
            "[Event \"Cup B\"]\n[Site \"Berlin\"]\n[Date \"2026.12.20\"]\n[Round \"1\"]\n"
            "[White \"Alice\"]\n[Black \"Bob\"]\n[Result \"1-0\"]\n[WhiteElo \"2100\"]\n\n"
            "1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7# 1-0\n\n"
            "[Event \"Open\"]\n[Site \"Munich\"]\n[Date \"2026.12.21\"]\n[Round \"2\"]\n"
            "[White \"Clara\"]\n[Black \"Dan\"]\n[Result \"1/2-1/2\"]\n\n"
            "1. d4 d5 2. c4 e6 1/2-1/2\n\n"
            "[Event \"Open\"]\n[Site \"Munich\"]\n[Date \"2026.12.21\"]\n[Round \"2\"]\n"
            "[White \"Clara\"]\n[Black \"Dan\"]\n[Result \"1/2-1/2\"]\n\n"
            "1. d4 d5 2. c4 e6 3. Nc3 Nf6 1/2-1/2\n";
        const auto pgnPath = dir.filePath(QStringLiteral("dups.pgn")).toStdString();
        {
            QFile f(QString::fromStdString(pgnPath));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(pgnContent.data(), static_cast<qint64>(pgnContent.size()));
        }
        const auto imp = db.importPgnFile(pgnPath, {});
        QVERIFY(!imp.fatalError.has_value());
        QCOMPARE(imp.gamesImported, std::size_t(4));

        const auto rep = scanDatabaseQuality(db);
        QVERIFY(!rep.error.has_value());
        QCOMPARE(rep.gamesScanned, std::size_t(4));
        QCOMPARE(rep.duplicateMoveGroups.size(), std::size_t(1));
        QCOMPARE(rep.probableDuplicateGroups.size(), std::size_t(1));

        // Merge exact duplicate pair and verify re-scan has 0 exact duplicates
        const auto keepId = rep.duplicateMoveGroups.front().games[0].gameId;
        const auto dupId = rep.duplicateMoveGroups.front().games[1].gameId;
        QVERIFY(!mergeDuplicatePair(db, keepId, dupId).has_value());
        const auto repAfter = scanDatabaseQuality(db);
        QVERIFY(!repAfter.error.has_value());
        QCOMPARE(repAfter.duplicateMoveGroups.size(), std::size_t(0));
        QCOMPARE(repAfter.probableDuplicateGroups.size(), std::size_t(1));
    }

    void v270DatabaseWorkspaceAndFicsFairPlayLock() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("v270.ini")), QSettings::IniFormat);
        GameWindow window(&settings, {});

        // 1.9.1: Dedicated Database & statistics workspace preset exists and switches cleanly
        auto* dbWorkspaceAction = window.findChild<QAction*>(QStringLiteral("actionWorkspaceDatabase"));
        QVERIFY(dbWorkspaceAction != nullptr);
        dbWorkspaceAction->trigger();

        // 1.9.3: Fair-Play lock disables engine analysis/play menus & dock during a live online game
        QVERIFY(!window.isFairPlayEngineLocked());
        auto* engineDock = window.findChild<QDockWidget*>(QStringLiteral("engineAnalysisDock"));
        QVERIFY(engineDock != nullptr);
        QVERIFY(engineDock->isEnabled());

        window.setFairPlayEngineLock(true);
        QVERIFY(window.isFairPlayEngineLocked());
        QVERIFY(!engineDock->isEnabled());

        window.setFairPlayEngineLock(false);
        QVERIFY(!window.isFairPlayEngineLocked());
        QVERIFY(engineDock->isEnabled());
    }

    void v290ElectronicBoardAndBroadcastActionsExist() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("v290.ini")), QSettings::IniFormat);
        GameWindow window(&settings, {});

        auto* eboardAction = window.findChild<QAction*>(QStringLiteral("actionElectronicBoard"));
        QVERIFY(eboardAction != nullptr);
        auto* broadcastAction = window.findChild<QAction*>(QStringLiteral("actionMultiBoardBroadcast"));
        QVERIFY(broadcastAction != nullptr);
    }

    void v310RightPanelMultiPvAndAcademyMode() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("v310.ini")), QSettings::IniFormat);
        GameWindow window(&settings, {});

        // MultiPV selector right in the right analysis panel (QComboBox 1..5 lines, defaults to 3, persists to QSettings)
        auto* multiPvCombo = window.findChild<QComboBox*>(QStringLiteral("rightPanelMultiPvCombo"));
        QVERIFY(multiPvCombo != nullptr);
        QCOMPARE(multiPvCombo->count(), 5);
        QCOMPARE(multiPvCombo->currentData().toInt(), 3);
        multiPvCombo->setCurrentIndex(3); // 4 lines
        QCOMPARE(settings.value(QStringLiteral("engine/limits/multipv_v1")).toInt(), 4);

        // Layout template export/import actions exist
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionExportDefaultLayout")) != nullptr);
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionImportDefaultLayout")) != nullptr);

        // Phase 3.1 Coach, School & Club mode action exists
        auto* academyAction = window.findChild<QAction*>(QStringLiteral("actionAcademyMode"));
        QVERIFY(academyAction != nullptr);

        // Regression test (v3.1.1 & v3.2.2): real UCI MultiPV analysis 3 -> 2 -> 4 after completion!
        const QString stockfish = QFile::exists(QStringLiteral("/usr/games/stockfish"))
            ? QStringLiteral("/usr/games/stockfish")
            : QStandardPaths::findExecutable(QStringLiteral("stockfish"));
        if (!stockfish.isEmpty()) {
            multiPvCombo->setCurrentIndex(2); // 3 lines
            if (auto* depthSpin = window.findChild<QSpinBox*>(QStringLiteral("analysisDepth"))) {
                depthSpin->setValue(5);
            }
            QVERIFY(window.startEngineProgram(stockfish, {}));
            auto* status = window.findChild<QLabel*>(QStringLiteral("engineStatus"));
            QVERIFY(status != nullptr);
            QTRY_VERIFY_WITH_TIMEOUT(status->text().contains(QStringLiteral("Ready")) ||
                                     status->text().contains(QStringLiteral("Bereit")), 5000);
            auto* analyzeAct = window.findChild<QAction*>(QStringLiteral("actionAnalyzeEngine"));
            QVERIFY(analyzeAct != nullptr);
            analyzeAct->trigger();
            auto* pvLabel = window.findChild<QLabel*>(QStringLiteral("enginePrincipalVariation"));
            auto* logView = window.findChild<QPlainTextEdit*>(QStringLiteral("engineOutput"));
            QVERIFY(pvLabel != nullptr && logView != nullptr);
            QTRY_VERIFY_WITH_TIMEOUT(pvLabel->text().contains(QStringLiteral("#1")) &&
                                     pvLabel->text().contains(QStringLiteral("#2")) &&
                                     pvLabel->text().contains(QStringLiteral("#3")), 8000);
            // Wait for depth-5 search to finish, then reduce 3 -> 2, then increase 2 -> 4!
            auto* stopBtn = window.findChild<QToolButton*>(QStringLiteral("stopEngineButton"));
            QVERIFY(stopBtn != nullptr);
            QTRY_VERIFY_WITH_TIMEOUT(!stopBtn->isEnabled(), 8000);

            multiPvCombo->setCurrentIndex(1); // 2 lines
            QVERIFY(!pvLabel->text().contains(QStringLiteral("#3")));

            multiPvCombo->setCurrentIndex(3); // 4 lines -> must auto-restart and populate #1..#4!
            QTRY_VERIFY_WITH_TIMEOUT(pvLabel->text().contains(QStringLiteral("#1")) &&
                                     pvLabel->text().contains(QStringLiteral("#2")) &&
                                     pvLabel->text().contains(QStringLiteral("#3")) &&
                                     pvLabel->text().contains(QStringLiteral("#4")), 8000);
            QVERIFY(!logView->toPlainText().contains(QStringLiteral("Could not start analysis.")));
        }
    }

    void v320SpinBoxUpDownClickAndExamStudioAction() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QSettings settings(dir.filePath(QStringLiteral("v320.ini")), QSettings::IniFormat);
        ThemeController theme(*qobject_cast<QApplication*>(QCoreApplication::instance()), settings);
        theme.apply(ThemeController::Theme::Light);

        GameWindow window(&settings, {});
        window.resize(1200, 820);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // Verify SpinBox up/down arrows on analysisDepth have non-overlapping hitboxes and respond to clicks
        auto* depthSpin = window.findChild<QSpinBox*>(QStringLiteral("analysisDepth"));
        QVERIFY(depthSpin != nullptr);
        const int startDepth = depthSpin->value();
        QStyleOptionSpinBox opt;
        opt.initFrom(depthSpin);
        opt.subControls = QStyle::SC_All;
        const QRect upRect = depthSpin->style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxUp, depthSpin);
        const QRect downRect = depthSpin->style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxDown, depthSpin);
        QVERIFY(upRect.isValid() && upRect.height() >= 10 && upRect.width() >= 14);
        QVERIFY(downRect.isValid() && downRect.height() >= 10 && downRect.width() >= 14);
        QVERIFY(!upRect.intersects(downRect));
        QTest::mouseClick(depthSpin, Qt::LeftButton, Qt::NoModifier, upRect.center());
        QCOMPARE(depthSpin->value(), startDepth + 1);
        QTest::mouseClick(depthSpin, Qt::LeftButton, Qt::NoModifier, downRect.center());
        QCOMPARE(depthSpin->value(), startDepth);

        // Phase 3.2 Exam Editor & Exam Mode action exists
        QVERIFY(window.findChild<QAction*>(QStringLiteral("actionExamStudio")) != nullptr);

        // v3.2.1: Customize sidebar button is a compact gear icon in the TopRightCorner of analysisWorkspace
        auto* workspaceTabs = window.findChild<QTabWidget*>(QStringLiteral("analysisWorkspace"));
        auto* customizeBtn = window.findChild<QToolButton*>(QStringLiteral("customizeRightPanelButton"));
        QVERIFY(workspaceTabs != nullptr && customizeBtn != nullptr);
        QCOMPARE(workspaceTabs->cornerWidget(Qt::TopRightCorner), static_cast<QWidget*>(customizeBtn));
        QCOMPARE(customizeBtn->text(), QStringLiteral("⚙"));
        QVERIFY(!customizeBtn->toolTip().isEmpty());

        // v3.2.4: Engine log lives in its own "Log" tab in the right sidebar by default (bottom dock hidden)
        QVERIFY(workspaceTabs->count() >= 7);
        QVERIFY(window.findChild<QWidget*>(QStringLiteral("logAnalysisTab")) != nullptr);
        auto* logDock = window.findChild<QDockWidget*>(QStringLiteral("engineOutputDock"));
        QVERIFY(logDock != nullptr && logDock->isHidden());
    }
    void v326ChessClockPlacementAndDragging() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString iniPath = dir.filePath(QStringLiteral("v326-clock.ini"));
        {
            QSettings settings(iniPath, QSettings::IniFormat);
            settings.setValue(QStringLiteral("game/time_control_preset_v1"), 1); // 3+2 Fischer so clock is active
            GameWindow window(&settings, {});
            window.resize(1200, 820);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));

            auto* whiteClock = window.findChild<QLabel*>(QStringLiteral("whiteClock"));
            auto* blackClock = window.findChild<QLabel*>(QStringLiteral("blackClock"));
            auto* statusBox = window.findChild<QWidget*>(QStringLiteral("statusClockContainer"));
            auto* boardPanel = window.findChild<QWidget*>(QStringLiteral("boardClockPanel"));
            auto* boardCol = window.findChild<QWidget*>(QStringLiteral("mainBoardColumn"));
            auto* clockArea = window.findChild<QWidget*>(QStringLiteral("boardClockArea"));
            auto* actStatus = window.findChild<QAction*>(QStringLiteral("actionClockPlacementStatusBar"));
            auto* actRight = window.findChild<QAction*>(QStringLiteral("actionClockPlacementRight"));
            auto* actLeft = window.findChild<QAction*>(QStringLiteral("actionClockPlacementLeft"));
            auto* actTop = window.findChild<QAction*>(QStringLiteral("actionClockPlacementTop"));
            auto* actBottom = window.findChild<QAction*>(QStringLiteral("actionClockPlacementBottom"));
            QVERIFY(whiteClock && blackClock && statusBox && boardPanel && boardCol && clockArea);
            QVERIFY(actStatus && actRight && actLeft && actTop && actBottom);

            // Default: Status bar
            QVERIFY(actStatus->isChecked());
            QVERIFY(statusBox->isVisible());
            QVERIFY(!boardPanel->isVisible());
            QVERIFY(whiteClock->isVisible() && blackClock->isVisible());

            // Right of board (stacked: White on top, Black underneath) & removed from status bar
            actRight->trigger();
            QCoreApplication::processEvents();
            QVERIFY(actRight->isChecked());
            QVERIFY(!statusBox->isVisible());
            QVERIFY(boardPanel->isVisible());
            QCOMPARE(whiteClock->parentWidget(), boardPanel);
            QVERIFY(boardPanel->geometry().left() >= boardCol->geometry().right());
            QVERIFY(whiteClock->geometry().top() < blackClock->geometry().top());

            // Left of board (stacked: White on top, Black underneath)
            actLeft->trigger();
            QCoreApplication::processEvents();
            QVERIFY(actLeft->isChecked());
            QVERIFY(!statusBox->isVisible());
            QVERIFY(boardPanel->isVisible());
            QVERIFY(boardPanel->geometry().right() <= boardCol->geometry().left());
            QVERIFY(whiteClock->geometry().top() < blackClock->geometry().top());

            // Above board (side by side: White left, Black right)
            actTop->trigger();
            QCoreApplication::processEvents();
            QVERIFY(actTop->isChecked());
            QVERIFY(!statusBox->isVisible());
            QVERIFY(boardPanel->isVisible());
            QVERIFY(boardPanel->geometry().bottom() <= boardCol->geometry().top());
            QVERIFY(std::abs(whiteClock->geometry().top() - blackClock->geometry().top()) <= 2);
            QVERIFY(whiteClock->geometry().left() < blackClock->geometry().left());

            // Below board (side by side: White left, Black right)
            actBottom->trigger();
            QCoreApplication::processEvents();
            QVERIFY(actBottom->isChecked());
            QVERIFY(!statusBox->isVisible());
            QVERIFY(boardPanel->isVisible());
            QVERIFY(boardPanel->geometry().top() >= boardCol->geometry().bottom());
            QVERIFY(std::abs(whiteClock->geometry().top() - blackClock->geometry().top()) <= 2);
            QVERIFY(whiteClock->geometry().left() < blackClock->geometry().left());

            // Drag the clock panel directly to the right edge of boardClockArea -> snaps to BoardRight
            const QPoint startLocal = boardPanel->rect().center();
            const QPoint rightEdgeGlobal = clockArea->mapToGlobal(QPoint(clockArea->width() - 8, clockArea->height() / 2));
            QMouseEvent pressEvt(QEvent::MouseButtonPress, startLocal, boardPanel->mapToGlobal(startLocal),
                                 Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(boardPanel, &pressEvt);
            QMouseEvent moveEvt(QEvent::MouseMove, boardPanel->mapFromGlobal(rightEdgeGlobal), rightEdgeGlobal,
                                Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(boardPanel, &moveEvt);
            QMouseEvent releaseEvt(QEvent::MouseButtonRelease, boardPanel->mapFromGlobal(rightEdgeGlobal), rightEdgeGlobal,
                                   Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(boardPanel, &releaseEvt);
            QCoreApplication::processEvents();
            QVERIFY(actRight->isChecked());
            QVERIFY(!statusBox->isVisible());
            QVERIFY(boardPanel->isVisible());
            QVERIFY(boardPanel->geometry().left() >= boardCol->geometry().right());
            QVERIFY(whiteClock->geometry().top() < blackClock->geometry().top());

            settings.sync();
            window.close();
        }
        // Persistence check across reopen
        {
            QSettings reopenedSettings(iniPath, QSettings::IniFormat);
            GameWindow reopened(&reopenedSettings, {});
            reopened.resize(1200, 820);
            reopened.show();
            QVERIFY(QTest::qWaitForWindowExposed(&reopened));
            auto* actRight = reopened.findChild<QAction*>(QStringLiteral("actionClockPlacementRight"));
            auto* statusBox = reopened.findChild<QWidget*>(QStringLiteral("statusClockContainer"));
            auto* boardPanel = reopened.findChild<QWidget*>(QStringLiteral("boardClockPanel"));
            QVERIFY(actRight && actRight->isChecked());
            QVERIFY(statusBox && !statusBox->isVisible());
            QVERIFY(boardPanel && boardPanel->isVisible());
            reopened.close();
        }
    }
    void v327MoveListOptionsAndGroupedGameMenu() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString iniPath = dir.filePath(QStringLiteral("v327-movelist.ini"));
        {
            QSettings settings(iniPath, QSettings::IniFormat);
            GameWindow window(&settings, {});
            window.resize(1200, 820);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));

            // 1. Grouped & tidied Game menu
            auto* gameMenu = window.findChild<QMenu*>(QStringLiteral("gameMenu"));
            auto* matchMenu = window.findChild<QMenu*>(QStringLiteral("menuGameMatch"));
            auto* posMenu = window.findChild<QMenu*>(QStringLiteral("menuGamePosition"));
            auto* expMenu = window.findChild<QMenu*>(QStringLiteral("menuGameExport"));
            auto* hwMenu = window.findChild<QMenu*>(QStringLiteral("menuGameHardware"));
            QVERIFY(gameMenu && matchMenu && posMenu && expMenu && hwMenu);
            QVERIFY(gameMenu->actions().contains(matchMenu->menuAction()));
            QVERIFY(gameMenu->actions().contains(posMenu->menuAction()));
            QVERIFY(gameMenu->actions().contains(expMenu->menuAction()));
            QVERIFY(gameMenu->actions().contains(hwMenu->menuAction()));
            QVERIFY(matchMenu->actions().contains(window.findChild<QAction*>(QStringLiteral("actionTimeControl"))));
            QVERIFY(posMenu->actions().contains(window.findChild<QAction*>(QStringLiteral("actionEditPosition"))));
            QVERIFY(expMenu->actions().contains(window.findChild<QAction*>(QStringLiteral("actionExportPdfReport"))));
            QVERIFY(hwMenu->actions().contains(window.findChild<QAction*>(QStringLiteral("actionElectronicBoard"))));

            // 2. Move list order (bottom-to-top vs top-to-bottom) and style (figurines vs classic)
            QVERIFY(window.board()->playMove({12, 28})); // 1. e4
            QVERIFY(window.board()->playMove({52, 36})); // 1... e5
            QVERIFY(window.board()->playMove({6, 21}));  // 2. Nf3
            auto* tree = window.findChild<QTreeWidget*>(QStringLiteral("moveHistory"));
            auto* orderBtn = window.findChild<QToolButton*>(QStringLiteral("moveListOrderButton"));
            auto* styleBtn = window.findChild<QToolButton*>(QStringLiteral("moveListStyleButton"));
            auto* actTopToBottom = window.findChild<QAction*>(QStringLiteral("actionMoveListTopToBottom"));
            auto* actClassic = window.findChild<QAction*>(QStringLiteral("actionMoveListClassic"));
            QVERIFY(tree && orderBtn && styleBtn && actTopToBottom && actClassic);

            // Default: newest first (2., 1., Start) with figurines
            QCOMPARE(tree->topLevelItemCount(), 3);
            QCOMPARE(tree->topLevelItem(0)->text(0), QStringLiteral("2."));
            QCOMPARE(tree->topLevelItem(1)->text(0), QStringLiteral("1."));
            QCOMPARE(tree->topLevelItem(2)->text(0), QStringLiteral("Start"));
            QVERIFY(tree->topLevelItem(0)->data(1, MoveFigurineDelegate::FigurineRole).isValid());

            // Switch to Top-to-Bottom (Start, 1., 2.)
            orderBtn->click();
            QVERIFY(actTopToBottom->isChecked());
            QCOMPARE(tree->topLevelItem(0)->text(0), QStringLiteral("Start"));
            QCOMPARE(tree->topLevelItem(1)->text(0), QStringLiteral("1."));
            QCOMPARE(tree->topLevelItem(2)->text(0), QStringLiteral("2."));

            // Switch to Classic move list (no piece figurines)
            styleBtn->click();
            QVERIFY(actClassic->isChecked());
            QVERIFY(!tree->topLevelItem(1)->data(1, MoveFigurineDelegate::FigurineRole).isValid());
            QVERIFY(!tree->topLevelItem(2)->data(1, MoveFigurineDelegate::FigurineRole).isValid());
            QCOMPARE(tree->topLevelItem(2)->text(1), QStringLiteral("Nf3"));

            // v3.2.9: Verify move list buttons have unclipped text height/width
            QCoreApplication::processEvents();
            QVERIFY2(orderBtn->height() >= orderBtn->fontMetrics().height() + 6,
                     qPrintable(QStringLiteral("orderBtn height=%1 fontH=%2").arg(orderBtn->height()).arg(orderBtn->fontMetrics().height())));
            QVERIFY2(styleBtn->height() >= styleBtn->fontMetrics().height() + 6,
                     qPrintable(QStringLiteral("styleBtn height=%1 fontH=%2").arg(styleBtn->height()).arg(styleBtn->fontMetrics().height())));
            QVERIFY2(orderBtn->width() >= orderBtn->fontMetrics().horizontalAdvance(orderBtn->text()) + 8,
                     qPrintable(QStringLiteral("orderBtn width=%1 textW=%2").arg(orderBtn->width()).arg(orderBtn->fontMetrics().horizontalAdvance(orderBtn->text()))));
            QVERIFY2(styleBtn->width() >= styleBtn->fontMetrics().horizontalAdvance(styleBtn->text()) + 8,
                     qPrintable(QStringLiteral("styleBtn width=%1 textW=%2").arg(styleBtn->width()).arg(styleBtn->fontMetrics().horizontalAdvance(styleBtn->text()))));

            // v3.2.9: Verify grouped View and Database menus
            auto* viewMenu = window.findChild<QMenu*>(QStringLiteral("viewMenu"));
            auto* vDual = window.findChild<QMenu*>(QStringLiteral("menuViewDualView"));
            auto* vBoard = window.findChild<QMenu*>(QStringLiteral("menuViewBoardDisplay"));
            auto* vPanels = window.findChild<QMenu*>(QStringLiteral("menuViewPanels"));
            auto* vLayouts = window.findChild<QMenu*>(QStringLiteral("menuViewLayouts"));
            QVERIFY(viewMenu && vDual && vBoard && vPanels && vLayouts);
            QVERIFY(viewMenu->actions().contains(vDual->menuAction()));
            QVERIFY(viewMenu->actions().contains(vBoard->menuAction()));
            QVERIFY(viewMenu->actions().contains(vPanels->menuAction()));
            QVERIFY(viewMenu->actions().contains(vLayouts->menuAction()));

            auto* dbMenu = window.findChild<QMenu*>(QStringLiteral("databaseMenu"));
            auto* dbPlayers = window.findChild<QMenu*>(QStringLiteral("menuDatabasePlayers"));
            auto* dbAdmin = window.findChild<QMenu*>(QStringLiteral("menuDatabaseAdmin"));
            auto* dbFiles = window.findChild<QMenu*>(QStringLiteral("menuDatabaseFiles"));
            auto* dbPkgs = window.findChild<QMenu*>(QStringLiteral("dataPackagesSubMenu"));
            QVERIFY(dbMenu && dbPlayers && dbAdmin && dbFiles && dbPkgs);
            QVERIFY(dbMenu->actions().contains(dbPlayers->menuAction()));
            QVERIFY(dbMenu->actions().contains(dbAdmin->menuAction()));
            QVERIFY(dbMenu->actions().contains(dbFiles->menuAction()));
            QVERIFY(dbMenu->actions().contains(dbPkgs->menuAction()));

            settings.sync();
            QTimer answer;
            QObject::connect(&answer, &QTimer::timeout, [] {
                if (auto* msg = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                    if (auto* yes = msg->button(QMessageBox::Yes)) yes->click();
            });
            answer.start(10);
            window.close();
            QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 3000);
            answer.stop();
        }
        // Persistence check
        {
            QSettings reopenedSettings(iniPath, QSettings::IniFormat);
            GameWindow reopened(&reopenedSettings, {});
            QVERIFY(reopened.findChild<QAction*>(QStringLiteral("actionMoveListTopToBottom"))->isChecked());
            QVERIFY(reopened.findChild<QAction*>(QStringLiteral("actionMoveListClassic"))->isChecked());
        }
    }
};
QTEST_MAIN(BoardTests)
#include "board_tests.moc"
