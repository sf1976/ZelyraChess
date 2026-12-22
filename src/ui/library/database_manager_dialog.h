#pragma once

#include "database/database.h"
#include "database/database_maintenance.h"
#include "services/report_engine.h"
#include "ui/widgets/dialog_window.h"

#include <QDateTime>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <filesystem>
#include <functional>

namespace zelyrachess::ui {

class DatabaseManagerDialog final : public QDialog {
public:
    explicit DatabaseManagerDialog(
        QString databasePath,
        std::function<void()> onDatabaseChanged,
        QWidget* parent = nullptr)
        : QDialog(parent)
        , databasePath_(std::move(databasePath))
        , onDatabaseChanged_(std::move(onDatabaseChanged)) {
        setObjectName(QStringLiteral("databaseManagerDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Database Manager & Maintenance"));
        resize(920, 620);
        enableDialogMaximizing(*this);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(10);

        pathLabel_ = new QLabel(QObject::tr("Active database: %1").arg(databasePath_), this);
        pathLabel_->setWordWrap(true);
        pathLabel_->setStyleSheet(QStringLiteral("font-weight: 600;"));
        root->addWidget(pathLabel_);

        tabs_ = new QTabWidget(this);
        tabs_->setObjectName(QStringLiteral("databaseManagerTabs"));
        tabs_->addTab(buildOverviewTab(), QObject::tr("Statistics & Maintenance"));
        tabs_->addTab(buildTrashTab(), QObject::tr("Trash (Deleted Games)"));
        root->addWidget(tabs_, 1);

        logView_ = new QPlainTextEdit(this);
        logView_->setObjectName(QStringLiteral("databaseManagerLog"));
        logView_->setReadOnly(true);
        logView_->setMaximumHeight(130);
        root->addWidget(logView_);

        refreshAll();
    }

private:
    static std::filesystem::path toFsPath(const QString& path) {
        const auto encoded = QFile::encodeName(path);
        return std::filesystem::path(encoded.constData());
    }

    QWidget* buildOverviewTab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);

        auto* statsBox = new QGroupBox(QObject::tr("Database Statistics"), page);
        auto* form = new QFormLayout(statsBox);
        activeGamesLabel_ = new QLabel(QStringLiteral("—"), statsBox);
        deletedGamesLabel_ = new QLabel(QStringLiteral("—"), statsBox);
        playersEventsLabel_ = new QLabel(QStringLiteral("—"), statsBox);
        resultsLabel_ = new QLabel(QStringLiteral("—"), statsBox);
        eloDateLabel_ = new QLabel(QStringLiteral("—"), statsBox);
        ecoIndexLabel_ = new QLabel(QStringLiteral("—"), statsBox);
        fileSizeLabel_ = new QLabel(QStringLiteral("—"), statsBox);
        form->addRow(QObject::tr("Active games:"), activeGamesLabel_);
        form->addRow(QObject::tr("Deleted games (trash):"), deletedGamesLabel_);
        form->addRow(QObject::tr("Players / Events:"), playersEventsLabel_);
        form->addRow(QObject::tr("Results (1-0 / 0-1 / ½-½ / *):"), resultsLabel_);
        form->addRow(QObject::tr("Average Elo / Date span:"), eloDateLabel_);
        form->addRow(QObject::tr("ECO coverage / Position index:"), ecoIndexLabel_);
        form->addRow(QObject::tr("Database file size:"), fileSizeLabel_);
        layout->addWidget(statsBox);

        auto* actionsBox = new QGroupBox(QObject::tr("Batch Operations & Maintenance"), page);
        auto* actionsLayout = new QVBoxLayout(actionsBox);
        auto* row1 = new QHBoxLayout();
        importDirBtn_ = new QPushButton(QObject::tr("Import PGN directory…"), actionsBox);
        importDirBtn_->setObjectName(QStringLiteral("dbImportDirBtn"));
        mergeBtn_ = new QPushButton(QObject::tr("Merge another database…"), actionsBox);
        mergeBtn_->setObjectName(QStringLiteral("dbMergeBtn"));
        refreshBtn_ = new QPushButton(QObject::tr("Refresh statistics"), actionsBox);
        connect(importDirBtn_, &QPushButton::clicked, this, [this] { runImportDirectory(); });
        connect(mergeBtn_, &QPushButton::clicked, this, [this] { runMergeDatabase(); });
        connect(refreshBtn_, &QPushButton::clicked, this, [this] { refreshAll(); });
        row1->addWidget(importDirBtn_);
        row1->addWidget(mergeBtn_);
        row1->addWidget(refreshBtn_);
        actionsLayout->addLayout(row1);

        auto* row2 = new QHBoxLayout();
        integrityBtn_ = new QPushButton(QObject::tr("Verify integrity"), actionsBox);
        backupBtn_ = new QPushButton(QObject::tr("Backup database…"), actionsBox);
        compactBtn_ = new QPushButton(QObject::tr("Compact database (VACUUM)"), actionsBox);
        connect(integrityBtn_, &QPushButton::clicked, this, [this] { runVerifyIntegrity(); });
        connect(backupBtn_, &QPushButton::clicked, this, [this] { runBackup(); });
        connect(compactBtn_, &QPushButton::clicked, this, [this] { runCompact(); });
        row2->addWidget(integrityBtn_);
        row2->addWidget(backupBtn_);
        row2->addWidget(compactBtn_);
        actionsLayout->addLayout(row2);

        auto* row3 = new QHBoxLayout();
        repairReindexBtn_ = new QPushButton(QObject::tr("Backup, repair & reindex database…"), actionsBox);
        repairReindexBtn_->setObjectName(QStringLiteral("dbRepairReindexBtn"));
        exportReportBtn_ = new QPushButton(QObject::tr("Export database report (HTML / JSON / CSV)…"), actionsBox);
        exportReportBtn_->setObjectName(QStringLiteral("dbExportReportBtn"));
        connect(repairReindexBtn_, &QPushButton::clicked, this, [this] { runRepairAndReindex(); });
        connect(exportReportBtn_, &QPushButton::clicked, this, [this] { runExportDatabaseReport(); });
        row3->addWidget(repairReindexBtn_);
        row3->addWidget(exportReportBtn_);
        actionsLayout->addLayout(row3);
        layout->addWidget(actionsBox);
        layout->addStretch(1);
        return page;
    }

    QWidget* buildTrashTab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);

        trashTable_ = new QTableWidget(0, 6, page);
        trashTable_->setObjectName(QStringLiteral("dbTrashTable"));
        trashTable_->setHorizontalHeaderLabels({
            QObject::tr("ID"), QObject::tr("Date"), QObject::tr("White"),
            QObject::tr("Black"), QObject::tr("Result"), QObject::tr("Event")});
        trashTable_->verticalHeader()->hide();
        trashTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        trashTable_->horizontalHeader()->setStretchLastSection(true);
        trashTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        trashTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(trashTable_, 1);

        auto* btns = new QHBoxLayout();
        auto* restoreSelBtn = new QPushButton(QObject::tr("Restore selected"), page);
        auto* restoreAllBtn = new QPushButton(QObject::tr("Restore all"), page);
        auto* purgeBtn = new QPushButton(QObject::tr("Empty trash permanently"), page);
        connect(restoreSelBtn, &QPushButton::clicked, this, [this] { runRestoreTrash(false); });
        connect(restoreAllBtn, &QPushButton::clicked, this, [this] { runRestoreTrash(true); });
        connect(purgeBtn, &QPushButton::clicked, this, [this] { runPurgeTrash(); });
        btns->addWidget(restoreSelBtn);
        btns->addWidget(restoreAllBtn);
        btns->addStretch();
        btns->addWidget(purgeBtn);
        layout->addLayout(btns);
        return page;
    }

    void setBusy(bool busy) {
        importDirBtn_->setEnabled(!busy);
        mergeBtn_->setEnabled(!busy);
        refreshBtn_->setEnabled(!busy);
        integrityBtn_->setEnabled(!busy);
        backupBtn_->setEnabled(!busy);
        compactBtn_->setEnabled(!busy);
        if (repairReindexBtn_) repairReindexBtn_->setEnabled(!busy);
        if (exportReportBtn_) exportReportBtn_->setEnabled(!busy);
    }

    void appendLog(const QString& msg) {
        logView_->appendPlainText(msg);
    }

    void refreshAll() {
        if (databasePath_.isEmpty()) return;
        const QString path = databasePath_;
        struct RefreshResult {
            database::DatabaseStatisticsReport stats;
            database::GameSearchReport trash;
            QString openError;
        };
        auto* watcher = new QFutureWatcher<RefreshResult>(this);
        connect(watcher, &QFutureWatcher<RefreshResult>::finished, this, [this, watcher] {
            const auto res = watcher->result();
            watcher->deleteLater();
            if (!res.openError.isEmpty()) {
                appendLog(QObject::tr("Could not open database: %1").arg(res.openError));
                return;
            }
            const QLocale loc;
            const auto& s = res.stats.stats;
            activeGamesLabel_->setText(loc.toString(static_cast<qlonglong>(s.activeGames)));
            deletedGamesLabel_->setText(loc.toString(static_cast<qlonglong>(s.deletedGames)));
            playersEventsLabel_->setText(QStringLiteral("%1 / %2")
                .arg(loc.toString(static_cast<qlonglong>(s.playerCount)),
                     loc.toString(static_cast<qlonglong>(s.eventCount))));
            resultsLabel_->setText(QStringLiteral("%1 / %2 / %3 / %4")
                .arg(loc.toString(static_cast<qlonglong>(s.whiteWins)),
                     loc.toString(static_cast<qlonglong>(s.blackWins)),
                     loc.toString(static_cast<qlonglong>(s.draws)),
                     loc.toString(static_cast<qlonglong>(s.unfinishedGames))));
            const QString eloStr = s.averageElo ? QString::number(*s.averageElo, 'f', 0) : QStringLiteral("—");
            const QString dateStr = (s.earliestDate && s.latestDate)
                ? QStringLiteral("%1 – %2").arg(QString::fromStdString(*s.earliestDate), QString::fromStdString(*s.latestDate))
                : QStringLiteral("—");
            eloDateLabel_->setText(QStringLiteral("%1  •  %2").arg(eloStr, dateStr));
            ecoIndexLabel_->setText(QObject::tr("%1 with ECO  •  %2 indexed positions (%3 pending)")
                .arg(loc.toString(static_cast<qlonglong>(s.gamesWithEco)),
                     loc.toString(static_cast<qlonglong>(s.indexedPositionRows)),
                     loc.toString(static_cast<qlonglong>(s.pendingPositionIndexGames))));
            fileSizeLabel_->setText(loc.formattedDataSize(static_cast<qint64>(s.fileSizeBytes)));

            trashTable_->setRowCount(static_cast<int>(res.trash.games.size()));
            for (int r = 0; r < static_cast<int>(res.trash.games.size()); ++r) {
                const auto& g = res.trash.games[static_cast<std::size_t>(r)];
                auto* idItem = new QTableWidgetItem(QString::number(static_cast<qlonglong>(g.id)));
                idItem->setData(Qt::UserRole, static_cast<qlonglong>(g.id));
                trashTable_->setItem(r, 0, idItem);
                trashTable_->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(g.playedOn.value_or(""))));
                trashTable_->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(g.white.value_or(""))));
                trashTable_->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(g.black.value_or(""))));
                trashTable_->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(g.result)));
                trashTable_->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(g.event.value_or(""))));
            }
        });
        watcher->setFuture(QtConcurrent::run([path] {
            RefreshResult r;
            database::Database db;
            if (const auto err = db.open(toFsPath(path))) {
                r.openError = QString::fromStdString(err->message);
                return r;
            }
            r.stats = database::computeDatabaseStatistics(db);
            r.trash = database::listDeletedGames(db, 200, 0);
            return r;
        }));
    }

    void runImportDirectory() {
        const QString dir = QFileDialog::getExistingDirectory(this, QObject::tr("Select PGN directory to import"));
        if (dir.isEmpty()) return;
        setBusy(true);
        appendLog(QObject::tr("Importing PGN files from %1…").arg(dir));
        const QString dbPath = databasePath_;
        auto* watcher = new QFutureWatcher<database::DirectoryPgnImportReport>(this);
        connect(watcher, &QFutureWatcher<database::DirectoryPgnImportReport>::finished, this, [this, watcher] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            setBusy(false);
            if (rep.fatalError) {
                appendLog(QObject::tr("Directory import failed: %1").arg(QString::fromStdString(rep.fatalError->message)));
            } else {
                appendLog(QObject::tr("Directory import done: %1/%2 files, %3 imported, %4 duplicates, %5 rejected.")
                    .arg(rep.filesProcessed).arg(rep.filesDiscovered).arg(rep.gamesImported)
                    .arg(rep.duplicates).arg(rep.gamesRejected));
                if (onDatabaseChanged_) onDatabaseChanged_();
            }
            refreshAll();
        });
        watcher->setFuture(QtConcurrent::run([dbPath, dir] {
            database::Database db;
            database::DirectoryPgnImportReport rep;
            if (const auto err = db.open(toFsPath(dbPath))) {
                rep.fatalError = err;
                return rep;
            }
            database::PgnImportOptions opts;
            return database::importPgnDirectory(db, toFsPath(dir), opts, true);
        }));
    }

    void runMergeDatabase() {
        const QString src = QFileDialog::getOpenFileName(
            this, QObject::tr("Select source database to merge into current database"),
            QString(), QObject::tr("ZelyraChess Databases (*.sqlite *.db);;All files (*)"));
        if (src.isEmpty()) return;
        setBusy(true);
        appendLog(QObject::tr("Merging database %1…").arg(src));
        const QString dst = databasePath_;
        auto* watcher = new QFutureWatcher<database::DatabaseTransferReport>(this);
        connect(watcher, &QFutureWatcher<database::DatabaseTransferReport>::finished, this, [this, watcher] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            setBusy(false);
            if (rep.error) {
                appendLog(QObject::tr("Merge failed: %1").arg(QString::fromStdString(rep.error->message)));
            } else {
                appendLog(QObject::tr("Merge complete: %1 games copied, %2 duplicates skipped.")
                    .arg(rep.gamesCopied).arg(rep.duplicatesSkipped));
                if (onDatabaseChanged_) onDatabaseChanged_();
            }
            refreshAll();
        });
        watcher->setFuture(QtConcurrent::run([src, dst] {
            database::Database sourceDb;
            database::Database targetDb;
            database::DatabaseTransferReport rep;
            if (const auto err = sourceDb.openReadOnly(toFsPath(src))) { rep.error = err; return rep; }
            if (const auto err = targetDb.open(toFsPath(dst))) { rep.error = err; return rep; }
            return database::mergeDatabase(sourceDb, targetDb, true);
        }));
    }

    void runVerifyIntegrity() {
        setBusy(true);
        const QString path = databasePath_;
        auto* watcher = new QFutureWatcher<QString>(this);
        connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher] {
            const QString msg = watcher->result();
            watcher->deleteLater();
            setBusy(false);
            appendLog(msg);
        });
        watcher->setFuture(QtConcurrent::run([path] {
            database::Database db;
            if (const auto err = db.openReadOnly(toFsPath(path)))
                return QObject::tr("Integrity check failed: %1").arg(QString::fromStdString(err->message));
            if (const auto err = db.verifyIntegrity())
                return QObject::tr("Integrity check failed: %1").arg(QString::fromStdString(err->message));
            return QObject::tr("Integrity check passed: database is healthy (SQLite schema v%1).").arg(db.schemaVersion());
        }));
    }

    void runBackup() {
        const QString dest = QFileDialog::getSaveFileName(
            this, QObject::tr("Save database backup"),
            databasePath_ + QStringLiteral(".backup.sqlite"),
            QObject::tr("ZelyraChess Databases (*.sqlite)"));
        if (dest.isEmpty()) return;
        setBusy(true);
        const QString src = databasePath_;
        auto* watcher = new QFutureWatcher<QString>(this);
        connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher] {
            const QString msg = watcher->result();
            watcher->deleteLater();
            setBusy(false);
            appendLog(msg);
        });
        watcher->setFuture(QtConcurrent::run([src, dest] {
            database::Database db;
            if (const auto err = db.openReadOnly(toFsPath(src)))
                return QObject::tr("Backup failed: %1").arg(QString::fromStdString(err->message));
            if (const auto err = db.backupTo(toFsPath(dest)))
                return QObject::tr("Backup failed: %1").arg(QString::fromStdString(err->message));
            return QObject::tr("Backup written to %1.").arg(dest);
        }));
    }

    void runCompact() {
        setBusy(true);
        appendLog(QObject::tr("Compacting database (VACUUM)…"));
        const QString path = databasePath_;
        auto* watcher = new QFutureWatcher<QString>(this);
        connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher] {
            const QString msg = watcher->result();
            watcher->deleteLater();
            setBusy(false);
            appendLog(msg);
            refreshAll();
        });
        watcher->setFuture(QtConcurrent::run([path] {
            database::Database db;
            if (const auto err = db.open(toFsPath(path)))
                return QObject::tr("Compact failed: %1").arg(QString::fromStdString(err->message));
            if (const auto err = database::compactDatabase(db))
                return QObject::tr("Compact failed: %1").arg(QString::fromStdString(err->message));
            return QObject::tr("Database compacted successfully.");
        }));
    }

    void runRepairAndReindex() {
        const QFileInfo fi(databasePath_);
        const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
        const QString defaultBackup = fi.absolutePath() + QLatin1Char('/') +
                                      fi.completeBaseName() + QStringLiteral(".pre-repair-") + stamp + QStringLiteral(".sqlite");
        const QString backupPath = QFileDialog::getSaveFileName(
            this, QObject::tr("Choose mandatory pre-repair backup file"), defaultBackup,
            QObject::tr("ZelyraChess Databases (*.sqlite *.db)"));
        if (backupPath.isEmpty()) return;

        setBusy(true);
        appendLog(QObject::tr("Starting backup, repair & reindex (backup: %1)…").arg(backupPath));
        const QString path = databasePath_;
        auto* watcher = new QFutureWatcher<database::DatabaseRepairReport>(this);
        connect(watcher, &QFutureWatcher<database::DatabaseRepairReport>::finished, this, [this, watcher] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            setBusy(false);
            for (const auto& line : rep.diagnostics) {
                appendLog(QString::fromStdString(line));
            }
            if (rep.error) {
                appendLog(QObject::tr("Repair failed: %1").arg(QString::fromStdString(rep.error->message)));
            } else {
                appendLog(QObject::tr("Repair & reindex complete: %1 scanned, %2 ply count(s) fixed, %3 hash(es) repaired, %4 game(s) indexed, %5 malformed.")
                    .arg(rep.gamesScanned).arg(rep.plyCountsRepaired).arg(rep.hashesRepaired)
                    .arg(rep.positionsIndexed).arg(rep.malformedGameIds.size()));
                if (onDatabaseChanged_) onDatabaseChanged_();
            }
            refreshAll();
        });
        watcher->setFuture(QtConcurrent::run([path, backupPath] {
            database::Database db;
            database::DatabaseRepairReport rep;
            if (const auto err = db.open(toFsPath(path))) {
                rep.error = err;
                return rep;
            }
            return database::repairAndReindexDatabase(db, toFsPath(backupPath));
        }));
    }

    void runExportDatabaseReport() {
        const QString dest = QFileDialog::getSaveFileName(
            this, QObject::tr("Export database report"),
            QStringLiteral("zelyrachess-database-report.html"),
            QObject::tr("HTML Report (*.html);;JSON Report (*.json);;CSV Table (*.csv)"));
        if (dest.isEmpty()) return;

        database::Database db;
        if (const auto err = db.openReadOnly(toFsPath(databasePath_))) {
            appendLog(QObject::tr("Report export failed: %1").arg(QString::fromStdString(err->message)));
            return;
        }
        const auto statsRep = database::computeDatabaseStatistics(db);
        if (statsRep.error) {
            appendLog(QObject::tr("Report export failed: %1").arg(QString::fromStdString(statsRep.error->message)));
            return;
        }
        const auto unified = services::ReportEngine::buildDatabaseSummaryReport(statsRep.stats, databasePath_);
        bool ok = false;
        if (dest.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive)) {
            ok = services::ReportEngine::exportReportJson(dest, unified);
        } else if (dest.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive)) {
            ok = services::ReportEngine::exportReportCsv(dest, unified);
        } else {
            ok = services::ReportEngine::exportReportHtml(dest, unified);
        }
        appendLog(ok ? QObject::tr("Database report exported to %1.").arg(dest)
                     : QObject::tr("Could not write database report to %1.").arg(dest));
    }

    void runRestoreTrash(bool all) {
        std::vector<std::int64_t> ids;
        if (!all) {
            for (const auto& idx : trashTable_->selectionModel()->selectedRows()) {
                if (auto* item = trashTable_->item(idx.row(), 0)) {
                    ids.push_back(item->data(Qt::UserRole).toLongLong());
                }
            }
            if (ids.empty()) return;
        }
        database::Database db;
        if (const auto err = db.open(toFsPath(databasePath_))) {
            appendLog(QString::fromStdString(err->message));
            return;
        }
        const auto rep = database::restoreDeletedGames(db, ids);
        if (rep.error) appendLog(QString::fromStdString(rep.error->message));
        else {
            appendLog(QObject::tr("Restored %1 game(s) from trash.").arg(rep.affectedRows));
            if (onDatabaseChanged_) onDatabaseChanged_();
        }
        refreshAll();
    }

    void runPurgeTrash() {
        if (QMessageBox::question(
                this, QObject::tr("Empty trash"),
                QObject::tr("Permanently remove all deleted games in the trash? This cannot be undone.")) != QMessageBox::Yes) {
            return;
        }
        database::Database db;
        if (const auto err = db.open(toFsPath(databasePath_))) {
            appendLog(QString::fromStdString(err->message));
            return;
        }
        const auto rep = database::purgeDeletedGames(db);
        if (rep.error) appendLog(QString::fromStdString(rep.error->message));
        else appendLog(QObject::tr("Permanently removed %1 game(s) from trash.").arg(rep.affectedRows));
        refreshAll();
    }

    QString databasePath_;
    std::function<void()> onDatabaseChanged_;
    QLabel* pathLabel_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QPlainTextEdit* logView_ = nullptr;
    QLabel* activeGamesLabel_ = nullptr;
    QLabel* deletedGamesLabel_ = nullptr;
    QLabel* playersEventsLabel_ = nullptr;
    QLabel* resultsLabel_ = nullptr;
    QLabel* eloDateLabel_ = nullptr;
    QLabel* ecoIndexLabel_ = nullptr;
    QLabel* fileSizeLabel_ = nullptr;
    QPushButton* importDirBtn_ = nullptr;
    QPushButton* mergeBtn_ = nullptr;
    QPushButton* refreshBtn_ = nullptr;
    QPushButton* integrityBtn_ = nullptr;
    QPushButton* backupBtn_ = nullptr;
    QPushButton* compactBtn_ = nullptr;
    QPushButton* repairReindexBtn_ = nullptr;
    QPushButton* exportReportBtn_ = nullptr;
    QTableWidget* trashTable_ = nullptr;
};

} // namespace zelyrachess::ui
