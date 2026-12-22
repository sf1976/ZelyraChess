#pragma once

#include "online/multi_board_broadcast.h"
#include "ui/board/board.h"
#include "ui/widgets/dialog_window.h"

#include <QDialog>
#include <QFileDialog>
#include <QFileSystemWatcher>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <functional>

namespace zelyrachess::ui {

class MultiBoardBroadcastDialog final : public QDialog {
public:
    explicit MultiBoardBroadcastDialog(
        BoardAppearance appearance,
        QString defaultArchiveDbPath,
        std::function<void(const std::string& pgnText)> openOnMainBoard,
        std::function<void()> onDatabaseArchived,
        QWidget* parent = nullptr)
        : QDialog(parent)
        , defaultArchiveDbPath_(std::move(defaultArchiveDbPath))
        , openOnMainBoard_(std::move(openOnMainBoard))
        , onDatabaseArchived_(std::move(onDatabaseArchived))
        , watcher_(new QFileSystemWatcher(this))
        , pollTimer_(new QTimer(this)) {
        setObjectName(QStringLiteral("multiBoardBroadcastDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Multi-Board Live Tournament Broadcast"));
        resize(1120, 680);
        enableDialogMaximizing(*this);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(8);

        auto* topRow = new QHBoxLayout();
        auto* pickFileBtn = new QPushButton(QObject::tr("Watch multi-game PGN file…"), this);
        auto* pickDirBtn = new QPushButton(QObject::tr("Watch PGN directory…"), this);
        auto* refreshBtn = new QPushButton(QObject::tr("Refresh now"), this);
        archiveBtn_ = new QPushButton(QObject::tr("Archive all to database"), this);
        archiveBtn_->setEnabled(false);
        connect(pickFileBtn, &QPushButton::clicked, this, [this] {
            const QString p = QFileDialog::getOpenFileName(
                this, QObject::tr("Select multi-game broadcast PGN"), {},
                QObject::tr("PGN files (*.pgn);;All files (*)"));
            if (!p.isEmpty()) setSourcePath(p);
        });
        connect(pickDirBtn, &QPushButton::clicked, this, [this] {
            const QString d = QFileDialog::getExistingDirectory(this, QObject::tr("Select broadcast PGN directory"));
            if (!d.isEmpty()) setSourcePath(d);
        });
        connect(refreshBtn, &QPushButton::clicked, this, [this] { reloadBroadcast(); });
        connect(archiveBtn_, &QPushButton::clicked, this, [this] { archiveAll(); });
        topRow->addWidget(pickFileBtn);
        topRow->addWidget(pickDirBtn);
        topRow->addWidget(refreshBtn);
        topRow->addStretch(1);
        topRow->addWidget(archiveBtn_);
        root->addLayout(topRow);

        statusLabel_ = new QLabel(QObject::tr("Select a multi-game PGN file or directory to monitor live tournament boards."), this);
        statusLabel_->setWordWrap(true);
        statusLabel_->setStyleSheet(QStringLiteral("font-weight: 600;"));
        root->addWidget(statusLabel_);

        auto* splitter = new QSplitter(Qt::Horizontal, this);

        auto* leftTabs = new QTabWidget(splitter);
        boardsTable_ = new QTableWidget(0, 6, leftTabs);
        boardsTable_->setObjectName(QStringLiteral("broadcastBoardsTable"));
        boardsTable_->setHorizontalHeaderLabels({
            QObject::tr("Board"), QObject::tr("White"), QObject::tr("Black"),
            QObject::tr("Plies"), QObject::tr("Last move"), QObject::tr("Result")});
        boardsTable_->verticalHeader()->hide();
        boardsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        boardsTable_->horizontalHeader()->setStretchLastSection(true);
        boardsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        boardsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        boardsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        leftTabs->addTab(boardsTable_, QObject::tr("Live Boards"));

        standingsTable_ = new QTableWidget(0, 6, leftTabs);
        standingsTable_->setObjectName(QStringLiteral("broadcastStandingsTable"));
        standingsTable_->setHorizontalHeaderLabels({
            QObject::tr("Rank"), QObject::tr("Player"), QObject::tr("Points"),
            QObject::tr("Games"), QObject::tr("W / D / L"), QObject::tr("Score %")});
        standingsTable_->verticalHeader()->hide();
        standingsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        standingsTable_->horizontalHeader()->setStretchLastSection(true);
        standingsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        leftTabs->addTab(standingsTable_, QObject::tr("Live Standings"));

        auto* rightPane = new QWidget(splitter);
        auto* rightLayout = new QVBoxLayout(rightPane);
        rightLayout->setContentsMargins(6, 0, 0, 0);
        previewTitle_ = new QLabel(QObject::tr("Select a board to preview"), rightPane);
        previewTitle_->setStyleSheet(QStringLiteral("font-weight: 600;"));
        rightLayout->addWidget(previewTitle_);
        previewBoard_ = new ::Board(rightPane);
        previewBoard_->setMinimumSize(360, 360);
        previewBoard_->setBoardAppearance(appearance);
        previewBoard_->setHumanInputAllowed(false);
        rightLayout->addWidget(previewBoard_, 1);
        openMainBtn_ = new QPushButton(QObject::tr("Open selected board on main board"), rightPane);
        openMainBtn_->setEnabled(false);
        connect(openMainBtn_, &QPushButton::clicked, this, [this] {
            const int row = boardsTable_->currentRow();
            if (row < 0 || row >= static_cast<int>(boards_.size())) return;
            if (openOnMainBoard_) openOnMainBoard_(boards_[static_cast<std::size_t>(row)].rawPgn);
        });
        rightLayout->addWidget(openMainBtn_);

        splitter->setStretchFactor(0, 3);
        splitter->setStretchFactor(1, 2);
        root->addWidget(splitter, 1);

        connect(boardsTable_, &QTableWidget::currentCellChanged, this, [this](int row, int, int, int) {
            updatePreview(row);
        });
        connect(watcher_, &QFileSystemWatcher::fileChanged, this, [this](const QString&) { reloadBroadcast(); });
        connect(watcher_, &QFileSystemWatcher::directoryChanged, this, [this](const QString&) { reloadBroadcast(); });
        pollTimer_->setInterval(3000);
        connect(pollTimer_, &QTimer::timeout, this, [this] { reloadBroadcast(); });
    }

    void setSourcePath(const QString& path) {
        if (!sourcePath_.isEmpty()) {
            watcher_->removePath(sourcePath_);
        }
        sourcePath_ = path;
        if (!sourcePath_.isEmpty() && QFileInfo::exists(sourcePath_)) {
            watcher_->addPath(sourcePath_);
            pollTimer_->start();
        } else {
            pollTimer_->stop();
        }
        reloadBroadcast();
    }

private:
    void reloadBroadcast() {
        if (sourcePath_.isEmpty()) return;
        if (QFileInfo::exists(sourcePath_) &&
            !watcher_->files().contains(sourcePath_) &&
            !watcher_->directories().contains(sourcePath_)) {
            watcher_->addPath(sourcePath_);
        }
        const int prevRow = boardsTable_->currentRow();
        const auto rep = online::loadMultiBoardBroadcast(sourcePath_);
        if (!rep.error.isEmpty()) {
            statusLabel_->setText(rep.error);
            return;
        }
        boards_ = rep.boards;
        boardsTable_->setRowCount(static_cast<int>(boards_.size()));
        for (int r = 0; r < static_cast<int>(boards_.size()); ++r) {
            const auto& b = boards_[static_cast<std::size_t>(r)];
            boardsTable_->setItem(r, 0, new QTableWidgetItem(QString::number(b.boardNumber)));
            boardsTable_->setItem(r, 1, new QTableWidgetItem(b.white));
            boardsTable_->setItem(r, 2, new QTableWidgetItem(b.black));
            boardsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(b.plyCount)));
            boardsTable_->setItem(r, 4, new QTableWidgetItem(b.lastMoveSan));
            boardsTable_->setItem(r, 5, new QTableWidgetItem(b.result));
        }

        const auto standings = online::computeBroadcastStandings(boards_);
        standingsTable_->setRowCount(static_cast<int>(standings.size()));
        for (int r = 0; r < static_cast<int>(standings.size()); ++r) {
            const auto& s = standings[static_cast<std::size_t>(r)];
            const double pct = s.gamesPlayed > 0 ? (100.0 * s.points / static_cast<double>(s.gamesPlayed)) : 0.0;
            standingsTable_->setItem(r, 0, new QTableWidgetItem(QString::number(r + 1)));
            standingsTable_->setItem(r, 1, new QTableWidgetItem(s.player));
            standingsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(s.points, 'f', 1)));
            standingsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(s.gamesPlayed)));
            standingsTable_->setItem(r, 4, new QTableWidgetItem(
                QStringLiteral("%1 / %2 / %3").arg(s.wins).arg(s.draws).arg(s.losses)));
            standingsTable_->setItem(r, 5, new QTableWidgetItem(QString::number(pct, 'f', 1) + QLatin1Char('%')));
        }

        archiveBtn_->setEnabled(!boards_.empty() && !defaultArchiveDbPath_.isEmpty());
        statusLabel_->setText(
            QObject::tr("Live Broadcast (%1): %2 board(s) active, %3 player(s) in standings.")
                .arg(QFileInfo(sourcePath_).fileName())
                .arg(boards_.size())
                .arg(standings.size()));
        if (!boards_.empty()) {
            const int targetRow = (prevRow >= 0 && prevRow < static_cast<int>(boards_.size())) ? prevRow : 0;
            boardsTable_->selectRow(targetRow);
            updatePreview(targetRow);
        }
    }

    void updatePreview(int row) {
        if (row < 0 || row >= static_cast<int>(boards_.size())) {
            openMainBtn_->setEnabled(false);
            return;
        }
        const auto& b = boards_[static_cast<std::size_t>(row)];
        previewBoard_->loadPosition(b.currentPosition);
        previewTitle_->setText(QObject::tr("Board %1: %2 vs %3 (%4) — %5")
            .arg(b.boardNumber).arg(b.white, b.black, b.result, b.lastMoveSan));
        openMainBtn_->setEnabled(true);
    }

    void archiveAll() {
        if (boards_.empty() || defaultArchiveDbPath_.isEmpty()) return;
        const auto rep = online::archiveBroadcastToDatabase(defaultArchiveDbPath_, boards_);
        if (rep.fatalError) {
            QMessageBox::warning(this, QObject::tr("Archive failed"), QString::fromStdString(rep.fatalError->message));
            return;
        }
        statusLabel_->setText(QObject::tr("Archived broadcast: %1 imported, %2 duplicate(s) skipped.")
            .arg(rep.gamesImported).arg(rep.duplicates));
        if (onDatabaseArchived_) onDatabaseArchived_();
    }

    QString sourcePath_;
    QString defaultArchiveDbPath_;
    std::function<void(const std::string&)> openOnMainBoard_;
    std::function<void()> onDatabaseArchived_;
    std::vector<online::BroadcastBoardSnapshot> boards_;
    QFileSystemWatcher* watcher_ = nullptr;
    QTimer* pollTimer_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QTableWidget* boardsTable_ = nullptr;
    QTableWidget* standingsTable_ = nullptr;
    QLabel* previewTitle_ = nullptr;
    ::Board* previewBoard_ = nullptr;
    QPushButton* openMainBtn_ = nullptr;
    QPushButton* archiveBtn_ = nullptr;
};

} // namespace zelyrachess::ui
