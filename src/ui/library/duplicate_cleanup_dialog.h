#pragma once

#include "database/database.h"
#include "database/database_maintenance.h"
#include "database/duplicate_detector.h"
#include "ui/widgets/dialog_window.h"

#include <QComboBox>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <vector>

namespace zelyrachess::ui {

class DuplicateCleanupDialog final : public QDialog {
public:
    explicit DuplicateCleanupDialog(
        QString databasePath,
        std::function<void()> onDatabaseChanged,
        QWidget* parent = nullptr,
        const QStringList& availableDatabases = {})
        : QDialog(parent)
        , databasePath_(std::move(databasePath))
        , onDatabaseChanged_(std::move(onDatabaseChanged)) {
        setObjectName(QStringLiteral("duplicateCleanupDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Duplicate Detection & Data Cleanup"));
        resize(1080, 680);
        enableDialogMaximizing(*this);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(8);

        // Database selection row so the user always sees & can switch which DB is scanned
        auto* dbRow = new QHBoxLayout();
        dbRow->addWidget(new QLabel(QObject::tr("Database:"), this));
        dbSelector_ = new QComboBox(this);
        dbSelector_->setObjectName(QStringLiteral("duplicateDbSelector"));
        dbSelector_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        dbSelector_->setMinimumContentsLength(28);
        QStringList uniquePaths;
        auto addCandidate = [&](const QString& p) {
            const QString clean = p.trimmed();
            if (clean.isEmpty() || uniquePaths.contains(clean)) return;
            uniquePaths.push_back(clean);
            const QFileInfo fi(clean);
            dbSelector_->addItem(QStringLiteral("%1  (%2)").arg(fi.fileName(), fi.absolutePath()), clean);
        };
        addCandidate(databasePath_);
        for (const auto& p : availableDatabases) addCandidate(p);
        dbRow->addWidget(dbSelector_, 1);

        auto* browseBtn = new QPushButton(QObject::tr("Choose file…"), this);
        connect(browseBtn, &QPushButton::clicked, this, [this] {
            const QString picked = QFileDialog::getOpenFileName(
                this, QObject::tr("Select database to scan"), databasePath_,
                QObject::tr("ZelyraChess databases (*.sqlite *.db);;All files (*)"));
            if (picked.isEmpty()) return;
            int idx = dbSelector_->findData(picked);
            if (idx < 0) {
                const QFileInfo fi(picked);
                dbSelector_->addItem(QStringLiteral("%1  (%2)").arg(fi.fileName(), fi.absolutePath()), picked);
                idx = dbSelector_->count() - 1;
            }
            dbSelector_->setCurrentIndex(idx);
        });
        dbRow->addWidget(browseBtn);

        scanBtn_ = new QPushButton(QObject::tr("Rescan database"), this);
        scanBtn_->setObjectName(QStringLiteral("runDuplicateScanBtn"));
        connect(scanBtn_, &QPushButton::clicked, this, [this] { startScan(); });
        dbRow->addWidget(scanBtn_);

        cancelBtn_ = new QPushButton(QObject::tr("Cancel"), this);
        cancelBtn_->setEnabled(false);
        connect(cancelBtn_, &QPushButton::clicked, this, [this] {
            if (stopFlag_) stopFlag_->store(true, std::memory_order_relaxed);
        });
        dbRow->addWidget(cancelBtn_);
        root->addLayout(dbRow);

        statusLabel_ = new QLabel(QObject::tr("Preparing database scan…"), this);
        statusLabel_->setObjectName(QStringLiteral("duplicateStatusLabel"));
        statusLabel_->setWordWrap(true);
        statusLabel_->setStyleSheet(QStringLiteral("font-weight: 600; padding: 4px 2px;"));
        root->addWidget(statusLabel_);

        tabs_ = new QTabWidget(this);
        tabs_->addTab(buildPairTab(dupTable_, swapExactBtn_, mergeSelectedBtn_, &mergeAllExactBtn_, true),
                      QObject::tr("Exact Move Duplicates (0)"));
        tabs_->addTab(buildPairTab(probableTable_, swapProbableBtn_, mergeProbableBtn_, nullptr, false),
                      QObject::tr("Probable Duplicates (0)"));
        tabs_->addTab(buildIssuesTab(incompleteTable_, trashIncompleteBtn_), QObject::tr("Incomplete Games (0)"));
        tabs_->addTab(buildIssuesTab(malformedTable_, trashMalformedBtn_), QObject::tr("Malformed PGNs (0)"));
        tabs_->addTab(buildIssuesTab(conflictTable_, trashConflictBtn_), QObject::tr("Conflicting Results (0)"));
        root->addWidget(tabs_, 1);

        auto* footer = new QLabel(
            QObject::tr("Safe cleanup: Every merge backfills missing metadata onto the kept game and moves duplicates to Trash (recoverable in Database Manager)."),
            this);
        footer->setWordWrap(true);
        footer->setStyleSheet(QStringLiteral("opacity: 0.85; font-size: 9pt;"));
        root->addWidget(footer);

        connect(dbSelector_, &QComboBox::currentIndexChanged, this, [this](int idx) {
            if (idx < 0) return;
            databasePath_ = dbSelector_->itemData(idx).toString();
            startScan();
        });

        // Auto-scan immediately on open so results appear without extra clicks
        QTimer::singleShot(0, this, [this] { startScan(); });
    }

    ~DuplicateCleanupDialog() override {
        if (stopFlag_) stopFlag_->store(true, std::memory_order_relaxed);
    }

    void triggerScanNow() { startScan(); }
    [[nodiscard]] int exactDuplicateRowCount() const { return dupTable_ ? dupTable_->rowCount() : 0; }
    [[nodiscard]] int probableDuplicateRowCount() const { return probableTable_ ? probableTable_->rowCount() : 0; }

private:
    static std::filesystem::path toFsPath(const QString& p) {
        const auto enc = QFile::encodeName(p);
        return std::filesystem::path(enc.constData());
    }

    static QString formatGameSummary(const database::DuplicateGameEntry& e) {
        return QStringLiteral("%1 vs %2 (%3, %4, %5 plies)")
            .arg(QString::fromStdString(e.white.empty() ? "?" : e.white),
                 QString::fromStdString(e.black.empty() ? "?" : e.black),
                 QString::fromStdString(e.playedOn.empty() ? "—" : e.playedOn),
                 QString::fromStdString(e.result.empty() ? "*" : e.result))
            .arg(static_cast<qlonglong>(e.plyCount));
    }

    QWidget* buildPairTab(
        QTableWidget*& tableOut,
        QPushButton*& swapBtnOut,
        QPushButton*& mergeBtnOut,
        QPushButton** mergeAllBtnOut,
        bool isExact) {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);

        tableOut = new QTableWidget(0, 6, page);
        tableOut->setObjectName(isExact ? QStringLiteral("duplicateGroupsTable") : QStringLiteral("probableDuplicatesTable"));
        tableOut->setHorizontalHeaderLabels({
            QObject::tr("Keep ID"), QObject::tr("Duplicate ID"),
            QObject::tr("Keep Game"), QObject::tr("Duplicate Game"),
            QObject::tr("Differences / Reason"), QObject::tr("Plies")});
        tableOut->verticalHeader()->hide();
        tableOut->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        tableOut->horizontalHeader()->setStretchLastSection(true);
        tableOut->setSelectionBehavior(QAbstractItemView::SelectRows);
        tableOut->setSelectionMode(QAbstractItemView::SingleSelection);
        tableOut->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(tableOut, 1);

        auto* btnRow = new QHBoxLayout();
        swapBtnOut = new QPushButton(QObject::tr("Swap Keep / Duplicate"), page);
        swapBtnOut->setEnabled(false);
        connect(swapBtnOut, &QPushButton::clicked, this, [this, tableOut] { swapSelectedPair(tableOut); });
        btnRow->addWidget(swapBtnOut);

        mergeBtnOut = new QPushButton(QObject::tr("Merge selected & move duplicate to Trash"), page);
        mergeBtnOut->setEnabled(false);
        connect(mergeBtnOut, &QPushButton::clicked, this, [this, tableOut] { mergeSelectedPair(tableOut); });
        btnRow->addWidget(mergeBtnOut);

        btnRow->addStretch(1);
        if (mergeAllBtnOut) {
            *mergeAllBtnOut = new QPushButton(QObject::tr("Merge ALL exact duplicates to Trash…"), page);
            (*mergeAllBtnOut)->setObjectName(QStringLiteral("mergeAllExactDuplicatesBtn"));
            (*mergeAllBtnOut)->setEnabled(false);
            connect(*mergeAllBtnOut, &QPushButton::clicked, this, [this] { mergeAllExactDuplicates(); });
            btnRow->addWidget(*mergeAllBtnOut);
        }

        connect(tableOut, &QTableWidget::itemSelectionChanged, this, [tableOut, swapBtnOut, mergeBtnOut] {
            const bool hasSel = tableOut->currentRow() >= 0;
            swapBtnOut->setEnabled(hasSel);
            mergeBtnOut->setEnabled(hasSel);
        });
        layout->addLayout(btnRow);
        return page;
    }

    QWidget* buildIssuesTab(QTableWidget*& tableOut, QPushButton*& trashBtnOut) {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);
        tableOut = new QTableWidget(0, 5, page);
        tableOut->setHorizontalHeaderLabels({
            QObject::tr("Game ID"), QObject::tr("White"), QObject::tr("Black"),
            QObject::tr("Result"), QObject::tr("Issue")});
        tableOut->verticalHeader()->hide();
        tableOut->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        tableOut->horizontalHeader()->setStretchLastSection(true);
        tableOut->setSelectionBehavior(QAbstractItemView::SelectRows);
        tableOut->setSelectionMode(QAbstractItemView::ExtendedSelection);
        tableOut->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(tableOut, 1);

        auto* btnRow = new QHBoxLayout();
        btnRow->addStretch(1);
        trashBtnOut = new QPushButton(QObject::tr("Move selected game(s) to Trash"), page);
        trashBtnOut->setEnabled(false);
        connect(trashBtnOut, &QPushButton::clicked, this, [this, tableOut] { moveSelectedIssuesToTrash(tableOut); });
        connect(tableOut, &QTableWidget::itemSelectionChanged, this, [tableOut, trashBtnOut] {
            trashBtnOut->setEnabled(!tableOut->selectionModel()->selectedRows().isEmpty());
        });
        btnRow->addWidget(trashBtnOut);
        layout->addLayout(btnRow);
        return page;
    }

    void fillIssues(QTableWidget* tbl, const std::vector<database::QualityIssueEntry>& items) {
        tbl->setRowCount(static_cast<int>(items.size()));
        for (int r = 0; r < static_cast<int>(items.size()); ++r) {
            const auto& e = items[static_cast<std::size_t>(r)];
            auto* idItem = new QTableWidgetItem(QString::number(static_cast<qlonglong>(e.gameId)));
            idItem->setData(Qt::UserRole, static_cast<qlonglong>(e.gameId));
            tbl->setItem(r, 0, idItem);
            tbl->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(e.white)));
            tbl->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(e.black)));
            tbl->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(e.result)));
            tbl->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(e.reason)));
        }
    }

    void updateTabTitles() {
        tabs_->setTabText(0, QObject::tr("Exact Move Duplicates (%1)").arg(dupTable_->rowCount()));
        tabs_->setTabText(1, QObject::tr("Probable Duplicates (%1)").arg(probableTable_->rowCount()));
        tabs_->setTabText(2, QObject::tr("Incomplete Games (%1)").arg(incompleteTable_->rowCount()));
        tabs_->setTabText(3, QObject::tr("Malformed PGNs (%1)").arg(malformedTable_->rowCount()));
        tabs_->setTabText(4, QObject::tr("Conflicting Results (%1)").arg(conflictTable_->rowCount()));
        if (mergeAllExactBtn_) mergeAllExactBtn_->setEnabled(dupTable_->rowCount() > 0);
    }

    void startScan() {
        if (databasePath_.trimmed().isEmpty()) {
            statusLabel_->setText(QObject::tr("No database selected. Choose a database file above to scan."));
            return;
        }
        if (stopFlag_) stopFlag_->store(true, std::memory_order_relaxed);
        stopFlag_ = std::make_shared<std::atomic_bool>(false);
        scanBtn_->setEnabled(false);
        cancelBtn_->setEnabled(true);
        dbSelector_->setEnabled(false);
        statusLabel_->setText(QObject::tr("Scanning %1…").arg(QFileInfo(databasePath_).fileName()));

        const QString path = databasePath_;
        const auto stop = stopFlag_;
        auto* watcher = new QFutureWatcher<database::DatabaseQualityReport>(this);
        connect(watcher, &QFutureWatcher<database::DatabaseQualityReport>::finished, this, [this, watcher, stop] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            if (stop != stopFlag_) return;
            scanBtn_->setEnabled(true);
            cancelBtn_->setEnabled(false);
            dbSelector_->setEnabled(true);

            if (rep.error) {
                statusLabel_->setText(QObject::tr("Scan failed: %1").arg(QString::fromStdString(rep.error->message)));
                return;
            }
            if (rep.cancelled) {
                statusLabel_->setText(QObject::tr("Scan cancelled."));
                return;
            }

            dupTable_->setRowCount(0);
            for (const auto& grp : rep.duplicateMoveGroups) {
                if (grp.games.size() < 2) continue;
                const auto& keep = grp.games.front();
                for (std::size_t i = 1; i < grp.games.size(); ++i) {
                    const auto& dup = grp.games[i];
                    const int r = dupTable_->rowCount();
                    dupTable_->insertRow(r);
                    auto* keepItem = new QTableWidgetItem(QString::number(static_cast<qlonglong>(keep.gameId)));
                    keepItem->setData(Qt::UserRole, static_cast<qlonglong>(keep.gameId));
                    auto* dupItem = new QTableWidgetItem(QString::number(static_cast<qlonglong>(dup.gameId)));
                    dupItem->setData(Qt::UserRole, static_cast<qlonglong>(dup.gameId));
                    dupTable_->setItem(r, 0, keepItem);
                    dupTable_->setItem(r, 1, dupItem);
                    dupTable_->setItem(r, 2, new QTableWidgetItem(formatGameSummary(keep)));
                    dupTable_->setItem(r, 3, new QTableWidgetItem(formatGameSummary(dup)));
                    QStringList diffs;
                    if (grp.differsInPlayers) diffs << QObject::tr("Players differ");
                    if (grp.differsInMetadata) diffs << QObject::tr("Metadata differs");
                    if (diffs.isEmpty()) diffs << QObject::tr("Identical moves & metadata");
                    dupTable_->setItem(r, 4, new QTableWidgetItem(diffs.join(QStringLiteral(", "))));
                    dupTable_->setItem(r, 5, new QTableWidgetItem(QString::number(static_cast<qlonglong>(keep.plyCount))));
                }
            }

            probableTable_->setRowCount(0);
            for (const auto& grp : rep.probableDuplicateGroups) {
                if (grp.games.size() < 2) continue;
                const auto& keep = grp.games.front();
                for (std::size_t i = 1; i < grp.games.size(); ++i) {
                    const auto& dup = grp.games[i];
                    const int r = probableTable_->rowCount();
                    probableTable_->insertRow(r);
                    auto* keepItem = new QTableWidgetItem(QString::number(static_cast<qlonglong>(keep.gameId)));
                    keepItem->setData(Qt::UserRole, static_cast<qlonglong>(keep.gameId));
                    auto* dupItem = new QTableWidgetItem(QString::number(static_cast<qlonglong>(dup.gameId)));
                    dupItem->setData(Qt::UserRole, static_cast<qlonglong>(dup.gameId));
                    probableTable_->setItem(r, 0, keepItem);
                    probableTable_->setItem(r, 1, dupItem);
                    probableTable_->setItem(r, 2, new QTableWidgetItem(formatGameSummary(keep)));
                    probableTable_->setItem(r, 3, new QTableWidgetItem(formatGameSummary(dup)));
                    probableTable_->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(grp.reason)));
                    probableTable_->setItem(r, 5, new QTableWidgetItem(
                        QStringLiteral("%1 / %2").arg(static_cast<qlonglong>(keep.plyCount)).arg(static_cast<qlonglong>(dup.plyCount))));
                }
            }

            fillIssues(incompleteTable_, rep.incompleteGames);
            fillIssues(malformedTable_, rep.malformedPgnGames);
            fillIssues(conflictTable_, rep.conflictingResultGames);
            updateTabTitles();

            statusLabel_->setText(
                QObject::tr("Scanned %1 games in %2: %3 exact duplicate pair(s), %4 probable duplicate(s), %5 incomplete, %6 malformed, %7 conflicting result(s).")
                    .arg(rep.gamesScanned)
                    .arg(QFileInfo(databasePath_).fileName())
                    .arg(dupTable_->rowCount())
                    .arg(probableTable_->rowCount())
                    .arg(rep.incompleteGames.size())
                    .arg(rep.malformedPgnGames.size())
                    .arg(rep.conflictingResultGames.size()));

            // Auto-select first tab that has findings so the user sees actionable items immediately
            if (dupTable_->rowCount() > 0) tabs_->setCurrentIndex(0);
            else if (probableTable_->rowCount() > 0) tabs_->setCurrentIndex(1);
            else if (incompleteTable_->rowCount() > 0) tabs_->setCurrentIndex(2);
            else if (malformedTable_->rowCount() > 0) tabs_->setCurrentIndex(3);
            else if (conflictTable_->rowCount() > 0) tabs_->setCurrentIndex(4);
        });
        watcher->setFuture(QtConcurrent::run([path, stop] {
            database::Database db;
            database::DatabaseQualityReport rep;
            if (const auto err = db.open(toFsPath(path))) { rep.error = err; return rep; }
            return database::scanDatabaseQuality(db, stop.get());
        }));
    }

    void swapSelectedPair(QTableWidget* table) {
        const int row = table->currentRow();
        if (row < 0) return;
        const auto id0 = table->item(row, 0)->data(Qt::UserRole);
        const auto id1 = table->item(row, 1)->data(Qt::UserRole);
        const QString text0 = table->item(row, 0)->text();
        const QString text1 = table->item(row, 1)->text();
        const QString game0 = table->item(row, 2)->text();
        const QString game1 = table->item(row, 3)->text();
        table->item(row, 0)->setText(text1);
        table->item(row, 0)->setData(Qt::UserRole, id1);
        table->item(row, 1)->setText(text0);
        table->item(row, 1)->setData(Qt::UserRole, id0);
        table->item(row, 2)->setText(game1);
        table->item(row, 3)->setText(game0);
    }

    void mergeSelectedPair(QTableWidget* table) {
        const int row = table->currentRow();
        if (row < 0) return;
        const auto keepId = table->item(row, 0)->data(Qt::UserRole).toLongLong();
        const auto dupId = table->item(row, 1)->data(Qt::UserRole).toLongLong();
        database::Database db;
        if (const auto err = db.open(toFsPath(databasePath_))) {
            QMessageBox::warning(this, QObject::tr("Merge failed"), QString::fromStdString(err->message));
            return;
        }
        if (const auto err = database::mergeDuplicatePair(db, keepId, dupId)) {
            QMessageBox::warning(this, QObject::tr("Merge failed"), QString::fromStdString(err->message));
            return;
        }
        table->removeRow(row);
        updateTabTitles();
        statusLabel_->setText(QObject::tr("Merged game #%1 into #%2 (duplicate moved to Trash).").arg(dupId).arg(keepId));
        if (onDatabaseChanged_) onDatabaseChanged_();
    }

    void mergeAllExactDuplicates() {
        const int count = dupTable_->rowCount();
        if (count <= 0) return;
        if (QMessageBox::question(
                this, QObject::tr("Merge all exact duplicates"),
                QObject::tr("Merge %1 exact duplicate pair(s) by backfilling missing metadata onto each kept game and moving the duplicates to Trash?").arg(count),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
        database::Database db;
        if (const auto err = db.open(toFsPath(databasePath_))) {
            QMessageBox::warning(this, QObject::tr("Merge failed"), QString::fromStdString(err->message));
            return;
        }
        int merged = 0;
        for (int row = 0; row < dupTable_->rowCount(); ++row) {
            const auto keepId = dupTable_->item(row, 0)->data(Qt::UserRole).toLongLong();
            const auto dupId = dupTable_->item(row, 1)->data(Qt::UserRole).toLongLong();
            if (!database::mergeDuplicatePair(db, keepId, dupId)) {
                ++merged;
            }
        }
        statusLabel_->setText(QObject::tr("Merged %1 exact duplicate(s) safely into Trash.").arg(merged));
        if (onDatabaseChanged_) onDatabaseChanged_();
        startScan();
    }

    void moveSelectedIssuesToTrash(QTableWidget* table) {
        const auto rows = table->selectionModel()->selectedRows();
        if (rows.isEmpty()) return;
        std::vector<std::int64_t> ids;
        ids.reserve(static_cast<std::size_t>(rows.size()));
        for (const auto& idx : rows) {
            ids.push_back(table->item(idx.row(), 0)->data(Qt::UserRole).toLongLong());
        }
        database::Database db;
        if (const auto err = db.open(toFsPath(databasePath_))) {
            QMessageBox::warning(this, QObject::tr("Cleanup failed"), QString::fromStdString(err->message));
            return;
        }
        const auto rep = database::softDeleteGames(db, ids);
        if (rep.error) {
            QMessageBox::warning(this, QObject::tr("Cleanup failed"), QString::fromStdString(rep.error->message));
            return;
        }
        statusLabel_->setText(QObject::tr("Moved %1 selected game(s) to Trash.").arg(rep.affectedRows));
        if (onDatabaseChanged_) onDatabaseChanged_();
        startScan();
    }

    QString databasePath_;
    std::function<void()> onDatabaseChanged_;
    QComboBox* dbSelector_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* scanBtn_ = nullptr;
    QPushButton* cancelBtn_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QTableWidget* dupTable_ = nullptr;
    QPushButton* swapExactBtn_ = nullptr;
    QPushButton* mergeSelectedBtn_ = nullptr;
    QPushButton* mergeAllExactBtn_ = nullptr;
    QTableWidget* probableTable_ = nullptr;
    QPushButton* swapProbableBtn_ = nullptr;
    QPushButton* mergeProbableBtn_ = nullptr;
    QTableWidget* incompleteTable_ = nullptr;
    QPushButton* trashIncompleteBtn_ = nullptr;
    QTableWidget* malformedTable_ = nullptr;
    QPushButton* trashMalformedBtn_ = nullptr;
    QTableWidget* conflictTable_ = nullptr;
    QPushButton* trashConflictBtn_ = nullptr;
    std::shared_ptr<std::atomic_bool> stopFlag_;
};

} // namespace zelyrachess::ui
