#pragma once

#include "database/database.h"
#include "database/duplicate_detector.h"
#include "ui/widgets/dialog_window.h"

#include <QDialog>
#include <QFile>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <filesystem>
#include <functional>

namespace zelyrachess::ui {

class DuplicateCleanupDialog final : public QDialog {
public:
    explicit DuplicateCleanupDialog(
        QString databasePath,
        std::function<void()> onDatabaseChanged,
        QWidget* parent = nullptr)
        : QDialog(parent)
        , databasePath_(std::move(databasePath))
        , onDatabaseChanged_(std::move(onDatabaseChanged)) {
        setObjectName(QStringLiteral("duplicateCleanupDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Duplicate Detection & Data Cleanup"));
        resize(1020, 640);
        enableDialogMaximizing(*this);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);

        auto* topRow = new QHBoxLayout();
        statusLabel_ = new QLabel(QObject::tr("Ready to scan database for duplicates and data quality issues."), this);
        statusLabel_->setWordWrap(true);
        scanBtn_ = new QPushButton(QObject::tr("Run Quality & Duplicate Scan"), this);
        scanBtn_->setObjectName(QStringLiteral("runDuplicateScanBtn"));
        connect(scanBtn_, &QPushButton::clicked, this, [this] { startScan(); });
        topRow->addWidget(statusLabel_, 1);
        topRow->addWidget(scanBtn_);
        root->addLayout(topRow);

        tabs_ = new QTabWidget(this);
        tabs_->addTab(buildDuplicatesTab(), QObject::tr("Identical Move Sequences"));
        tabs_->addTab(buildIssuesTab(incompleteTable_), QObject::tr("Incomplete Games"));
        tabs_->addTab(buildIssuesTab(malformedTable_), QObject::tr("Malformed PGNs"));
        tabs_->addTab(buildIssuesTab(conflictTable_), QObject::tr("Conflicting Results"));
        root->addWidget(tabs_, 1);
    }

private:
    static std::filesystem::path toFsPath(const QString& p) {
        const auto enc = QFile::encodeName(p);
        return std::filesystem::path(enc.constData());
    }

    QWidget* buildDuplicatesTab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);

        dupTable_ = new QTableWidget(0, 6, page);
        dupTable_->setObjectName(QStringLiteral("duplicateGroupsTable"));
        dupTable_->setHorizontalHeaderLabels({
            QObject::tr("Keep ID"), QObject::tr("Duplicate ID"),
            QObject::tr("Keep Game"), QObject::tr("Duplicate Game"),
            QObject::tr("Differences"), QObject::tr("Plies")});
        dupTable_->verticalHeader()->hide();
        dupTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        dupTable_->horizontalHeader()->setStretchLastSection(true);
        dupTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        dupTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        dupTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(dupTable_, 1);

        auto* btnRow = new QHBoxLayout();
        mergeSelectedBtn_ = new QPushButton(QObject::tr("Merge metadata & move duplicate to trash"), page);
        mergeSelectedBtn_->setEnabled(false);
        connect(mergeSelectedBtn_, &QPushButton::clicked, this, [this] { mergeSelectedPair(); });
        connect(dupTable_, &QTableWidget::itemSelectionChanged, this, [this] {
            mergeSelectedBtn_->setEnabled(dupTable_->currentRow() >= 0);
        });
        btnRow->addWidget(new QLabel(QObject::tr("No automatic deletion — every merge moves duplicates safely to Trash."), page));
        btnRow->addStretch();
        btnRow->addWidget(mergeSelectedBtn_);
        layout->addLayout(btnRow);
        return page;
    }

    QWidget* buildIssuesTab(QTableWidget*& tableOut) {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);
        tableOut = new QTableWidget(0, 5, page);
        tableOut->setHorizontalHeaderLabels({
            QObject::tr("Game ID"), QObject::tr("White"), QObject::tr("Black"),
            QObject::tr("Result"), QObject::tr("Issue")});
        tableOut->verticalHeader()->hide();
        tableOut->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        tableOut->horizontalHeader()->setStretchLastSection(true);
        tableOut->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(tableOut, 1);
        return page;
    }

    void fillIssues(QTableWidget* tbl, const std::vector<database::QualityIssueEntry>& items) {
        tbl->setRowCount(static_cast<int>(items.size()));
        for (int r = 0; r < static_cast<int>(items.size()); ++r) {
            const auto& e = items[static_cast<std::size_t>(r)];
            tbl->setItem(r, 0, new QTableWidgetItem(QString::number(static_cast<qlonglong>(e.gameId))));
            tbl->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(e.white)));
            tbl->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(e.black)));
            tbl->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(e.result)));
            tbl->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(e.reason)));
        }
    }

    void startScan() {
        scanBtn_->setEnabled(false);
        statusLabel_->setText(QObject::tr("Scanning database…"));
        const QString path = databasePath_;
        auto* watcher = new QFutureWatcher<database::DatabaseQualityReport>(this);
        connect(watcher, &QFutureWatcher<database::DatabaseQualityReport>::finished, this, [this, watcher] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            scanBtn_->setEnabled(true);
            if (rep.error) {
                statusLabel_->setText(QObject::tr("Scan failed: %1").arg(QString::fromStdString(rep.error->message)));
                return;
            }
            statusLabel_->setText(
                QObject::tr("Scanned %1 games: %2 duplicate move group(s), %3 incomplete, %4 malformed, %5 conflicting result(s).")
                    .arg(rep.gamesScanned)
                    .arg(rep.duplicateMoveGroups.size())
                    .arg(rep.incompleteGames.size())
                    .arg(rep.malformedPgnGames.size())
                    .arg(rep.conflictingResultGames.size()));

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
                    dupTable_->setItem(r, 2, new QTableWidgetItem(QStringLiteral("%1 vs %2 (%3, %4)")
                        .arg(QString::fromStdString(keep.white), QString::fromStdString(keep.black),
                             QString::fromStdString(keep.playedOn), QString::fromStdString(keep.result))));
                    dupTable_->setItem(r, 3, new QTableWidgetItem(QStringLiteral("%1 vs %2 (%3, %4)")
                        .arg(QString::fromStdString(dup.white), QString::fromStdString(dup.black),
                             QString::fromStdString(dup.playedOn), QString::fromStdString(dup.result))));
                    QStringList diffs;
                    if (grp.differsInPlayers) diffs << QObject::tr("Players differ");
                    if (grp.differsInMetadata) diffs << QObject::tr("Metadata differs");
                    if (diffs.isEmpty()) diffs << QObject::tr("Identical");
                    dupTable_->setItem(r, 4, new QTableWidgetItem(diffs.join(QStringLiteral(", "))));
                    dupTable_->setItem(r, 5, new QTableWidgetItem(QString::number(static_cast<qlonglong>(keep.plyCount))));
                }
            }
            fillIssues(incompleteTable_, rep.incompleteGames);
            fillIssues(malformedTable_, rep.malformedPgnGames);
            fillIssues(conflictTable_, rep.conflictingResultGames);
        });
        watcher->setFuture(QtConcurrent::run([path] {
            database::Database db;
            database::DatabaseQualityReport rep;
            if (const auto err = db.open(toFsPath(path))) { rep.error = err; return rep; }
            return database::scanDatabaseQuality(db);
        }));
    }

    void mergeSelectedPair() {
        const int row = dupTable_->currentRow();
        if (row < 0) return;
        const auto keepId = dupTable_->item(row, 0)->data(Qt::UserRole).toLongLong();
        const auto dupId = dupTable_->item(row, 1)->data(Qt::UserRole).toLongLong();
        database::Database db;
        if (const auto err = db.open(toFsPath(databasePath_))) {
            QMessageBox::warning(this, QObject::tr("Merge failed"), QString::fromStdString(err->message));
            return;
        }
        if (const auto err = database::mergeDuplicatePair(db, keepId, dupId)) {
            QMessageBox::warning(this, QObject::tr("Merge failed"), QString::fromStdString(err->message));
            return;
        }
        dupTable_->removeRow(row);
        statusLabel_->setText(QObject::tr("Merged game #%1 into #%2 (duplicate moved to trash).").arg(dupId).arg(keepId));
        if (onDatabaseChanged_) onDatabaseChanged_();
    }

    QString databasePath_;
    std::function<void()> onDatabaseChanged_;
    QLabel* statusLabel_ = nullptr;
    QPushButton* scanBtn_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QTableWidget* dupTable_ = nullptr;
    QPushButton* mergeSelectedBtn_ = nullptr;
    QTableWidget* incompleteTable_ = nullptr;
    QTableWidget* malformedTable_ = nullptr;
    QTableWidget* conflictTable_ = nullptr;
};

} // namespace zelyrachess::ui
