#pragma once

#include "database/database.h"
#include "database/player_encyclopedia.h"
#include "ui/widgets/dialog_window.h"

#include <QDialog>
#include <QFile>
#include <QFutureWatcher>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <algorithm>
#include <filesystem>

namespace zelyrachess::ui {

class EloTrendChartWidget final : public QWidget {
public:
    explicit EloTrendChartWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(130);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setPoints(std::vector<database::PlayerEloPoint> points) {
        points_ = std::move(points);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = rect().adjusted(8, 8, -8, -8);
        p.fillRect(r, palette().base());
        p.setPen(QPen(palette().mid().color(), 1));
        p.drawRoundedRect(r, 6, 6);

        if (points_.size() < 2) {
            p.setPen(palette().placeholderText().color());
            p.drawText(r, Qt::AlignCenter, QObject::tr("Not enough Elo data points for chart"));
            return;
        }

        int minElo = points_.front().elo;
        int maxElo = points_.front().elo;
        for (const auto& pt : points_) {
            minElo = std::min(minElo, pt.elo);
            maxElo = std::max(maxElo, pt.elo);
        }
        if (maxElo - minElo < 40) {
            minElo -= 20;
            maxElo += 20;
        }

        const QRectF plot = r.adjusted(44, 14, -14, -22);
        p.setPen(QPen(palette().midlight().color(), 1, Qt::DashLine));
        p.drawLine(QPointF(plot.left(), plot.top()), QPointF(plot.right(), plot.top()));
        p.drawLine(QPointF(plot.left(), plot.bottom()), QPointF(plot.right(), plot.bottom()));

        p.setPen(palette().text().color());
        QFont small = font();
        small.setPointSizeF(std::max(8.0, small.pointSizeF() - 1.5));
        p.setFont(small);
        p.drawText(QRectF(r.left() + 4, plot.top() - 7, 38, 14), Qt::AlignRight | Qt::AlignVCenter, QString::number(maxElo));
        p.drawText(QRectF(r.left() + 4, plot.bottom() - 7, 38, 14), Qt::AlignRight | Qt::AlignVCenter, QString::number(minElo));
        p.drawText(QRectF(plot.left(), plot.bottom() + 3, 90, 16), Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromStdString(points_.front().date.substr(0, std::min<std::size_t>(10, points_.front().date.size()))));
        p.drawText(QRectF(plot.right() - 90, plot.bottom() + 3, 90, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString::fromStdString(points_.back().date.substr(0, std::min<std::size_t>(10, points_.back().date.size()))));

        QPainterPath path;
        for (std::size_t i = 0; i < points_.size(); ++i) {
            const double x = plot.left() + plot.width() * (static_cast<double>(i) / static_cast<double>(points_.size() - 1));
            const double norm = static_cast<double>(points_[i].elo - minElo) / static_cast<double>(maxElo - minElo);
            const double y = plot.bottom() - plot.height() * norm;
            if (i == 0) path.moveTo(x, y);
            else path.lineTo(x, y);
        }
        p.setPen(QPen(QColor(QStringLiteral("#0f766e")), 2.2));
        p.drawPath(path);
    }

private:
    std::vector<database::PlayerEloPoint> points_;
};

class PlayerEncyclopediaDialog final : public QDialog {
public:
    explicit PlayerEncyclopediaDialog(QString databasePath, QWidget* parent = nullptr)
        : QDialog(parent), databasePath_(std::move(databasePath)) {
        setObjectName(QStringLiteral("playerEncyclopediaDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Player Encyclopedia & Database Statistics"));
        resize(1080, 700);
        enableDialogMaximizing(*this);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(10, 10, 10, 10);
        tabs_ = new QTabWidget(this);
        tabs_->setObjectName(QStringLiteral("playerEncyclopediaTabs"));
        tabs_->addTab(buildPlayersTab(), QObject::tr("Player Encyclopedia"));
        tabs_->addTab(buildStatsTab(), QObject::tr("Database Statistics"));
        root->addWidget(tabs_, 1);

        loadDirectory();
        loadDatabaseStats();
    }

private:
    static std::filesystem::path toFsPath(const QString& p) {
        const auto enc = QFile::encodeName(p);
        return std::filesystem::path(enc.constData());
    }

    static QString pctText(std::int64_t wins, std::int64_t draws, std::int64_t total) {
        if (total <= 0) return QStringLiteral("—");
        const double pct = (static_cast<double>(wins) + 0.5 * static_cast<double>(draws)) * 100.0 / static_cast<double>(total);
        return QStringLiteral("%1%").arg(pct, 0, 'f', 1);
    }

    QWidget* buildPlayersTab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);
        auto* splitter = new QSplitter(Qt::Horizontal, page);
        layout->addWidget(splitter, 1);

        // Left: search + player directory
        auto* left = new QWidget(splitter);
        auto* leftLayout = new QVBoxLayout(left);
        auto* searchRow = new QHBoxLayout();
        searchEdit_ = new QLineEdit(left);
        searchEdit_->setObjectName(QStringLiteral("playerSearchEdit"));
        searchEdit_->setPlaceholderText(QObject::tr("Filter player name…"));
        auto* searchBtn = new QPushButton(QObject::tr("Search"), left);
        connect(searchBtn, &QPushButton::clicked, this, [this] { loadDirectory(); });
        connect(searchEdit_, &QLineEdit::returnPressed, this, [this] { loadDirectory(); });
        searchRow->addWidget(searchEdit_, 1);
        searchRow->addWidget(searchBtn);
        leftLayout->addLayout(searchRow);

        playerTable_ = new QTableWidget(0, 4, left);
        playerTable_->setObjectName(QStringLiteral("playerDirectoryTable"));
        playerTable_->setHorizontalHeaderLabels({QObject::tr("Player"), QObject::tr("Games"), QObject::tr("Score"), QObject::tr("Peak Elo")});
        playerTable_->verticalHeader()->hide();
        playerTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        playerTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        playerTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        playerTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        playerTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        connect(playerTable_, &QTableWidget::itemSelectionChanged, this, [this] {
            const int row = playerTable_->currentRow();
            if (row >= 0 && playerTable_->item(row, 0)) {
                loadProfile(playerTable_->item(row, 0)->text());
            }
        });
        leftLayout->addWidget(playerTable_, 1);

        // Right: profile card, Elo chart, openings, opponents & alias actions
        auto* right = new QWidget(splitter);
        auto* rightLayout = new QVBoxLayout(right);
        profileTitle_ = new QLabel(QObject::tr("Select a player to view profile"), right);
        profileTitle_->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 700;"));
        rightLayout->addWidget(profileTitle_);

        profileSummary_ = new QLabel(QStringLiteral("—"), right);
        profileSummary_->setWordWrap(true);
        rightLayout->addWidget(profileSummary_);

        auto* actionRow = new QHBoxLayout();
        addAliasBtn_ = new QPushButton(QObject::tr("Merge spelling alias…"), right);
        addAliasBtn_->setEnabled(false);
        setFideBtn_ = new QPushButton(QObject::tr("Set FIDE ID…"), right);
        setFideBtn_->setEnabled(false);
        connect(addAliasBtn_, &QPushButton::clicked, this, [this] { promptAddAlias(); });
        connect(setFideBtn_, &QPushButton::clicked, this, [this] { promptSetFideId(); });
        actionRow->addWidget(addAliasBtn_);
        actionRow->addWidget(setFideBtn_);
        actionRow->addStretch();
        rightLayout->addLayout(actionRow);

        eloChart_ = new EloTrendChartWidget(right);
        rightLayout->addWidget(eloChart_);

        auto* subTabs = new QTabWidget(right);
        openingsTable_ = new QTableWidget(0, 5, right);
        openingsTable_->setHorizontalHeaderLabels({QObject::tr("ECO"), QObject::tr("Games"), QObject::tr("W"), QObject::tr("D"), QObject::tr("L")});
        openingsTable_->verticalHeader()->hide();
        openingsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        openingsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        opponentsTable_ = new QTableWidget(0, 5, right);
        opponentsTable_->setHorizontalHeaderLabels({QObject::tr("Opponent"), QObject::tr("Games"), QObject::tr("W"), QObject::tr("D"), QObject::tr("L")});
        opponentsTable_->verticalHeader()->hide();
        opponentsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        opponentsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        eventsTable_ = new QTableWidget(0, 4, right);
        eventsTable_->setHorizontalHeaderLabels({QObject::tr("Event"), QObject::tr("Year"), QObject::tr("Games"), QObject::tr("Score")});
        eventsTable_->verticalHeader()->hide();
        eventsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        eventsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        subTabs->addTab(openingsTable_, QObject::tr("Openings"));
        subTabs->addTab(opponentsTable_, QObject::tr("Opponents"));
        subTabs->addTab(eventsTable_, QObject::tr("Tournaments"));
        rightLayout->addWidget(subTabs, 1);

        splitter->setStretchFactor(0, 2);
        splitter->setStretchFactor(1, 3);
        return page;
    }

    QWidget* buildStatsTab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);

        statsHeader_ = new QLabel(QObject::tr("Loading database statistics…"), page);
        statsHeader_->setStyleSheet(QStringLiteral("font-weight: 600;"));
        layout->addWidget(statsHeader_);

        auto* tablesRow = new QSplitter(Qt::Horizontal, page);
        eloStatsTable_ = new QTableWidget(0, 5, tablesRow);
        eloStatsTable_->setHorizontalHeaderLabels({QObject::tr("Elo Group"), QObject::tr("Games"), QObject::tr("1-0"), QObject::tr("½-½"), QObject::tr("0-1")});
        eloStatsTable_->verticalHeader()->hide();
        eloStatsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        eloStatsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        yearStatsTable_ = new QTableWidget(0, 5, tablesRow);
        yearStatsTable_->setHorizontalHeaderLabels({QObject::tr("Year"), QObject::tr("Games"), QObject::tr("1-0"), QObject::tr("½-½"), QObject::tr("0-1")});
        yearStatsTable_->verticalHeader()->hide();
        yearStatsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        yearStatsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        ecoStatsTable_ = new QTableWidget(0, 5, tablesRow);
        ecoStatsTable_->setHorizontalHeaderLabels({QObject::tr("ECO"), QObject::tr("Games"), QObject::tr("1-0"), QObject::tr("½-½"), QObject::tr("0-1")});
        ecoStatsTable_->verticalHeader()->hide();
        ecoStatsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        ecoStatsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        layout->addWidget(tablesRow, 1);
        return page;
    }

    void loadDirectory() {
        const QString path = databasePath_;
        const std::string filter = searchEdit_->text().trimmed().toStdString();
        auto* watcher = new QFutureWatcher<database::PlayerDirectoryReport>(this);
        connect(watcher, &QFutureWatcher<database::PlayerDirectoryReport>::finished, this, [this, watcher] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            playerTable_->setRowCount(static_cast<int>(rep.players.size()));
            for (int r = 0; r < static_cast<int>(rep.players.size()); ++r) {
                const auto& p = rep.players[static_cast<std::size_t>(r)];
                playerTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(p.name)));
                playerTable_->setItem(r, 1, new QTableWidgetItem(QString::number(static_cast<qlonglong>(p.games))));
                playerTable_->setItem(r, 2, new QTableWidgetItem(pctText(p.wins, p.draws, p.games)));
                playerTable_->setItem(r, 3, new QTableWidgetItem(p.peakElo ? QString::number(*p.peakElo) : QStringLiteral("—")));
            }
        });
        watcher->setFuture(QtConcurrent::run([path, filter] {
            database::Database db;
            database::PlayerDirectoryReport rep;
            if (const auto err = db.openReadOnly(toFsPath(path))) { rep.error = err; return rep; }
            return database::listPlayerDirectory(db, filter, 250, 0);
        }));
    }

    void loadProfile(const QString& playerName) {
        const QString path = databasePath_;
        const std::string name = playerName.toStdString();
        auto* watcher = new QFutureWatcher<database::PlayerProfileReport>(this);
        connect(watcher, &QFutureWatcher<database::PlayerProfileReport>::finished, this, [this, watcher] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            if (!rep.found) return;
            const auto& p = rep.profile;
            currentCanonicalPlayerId_ = p.canonicalPlayerId;
            currentPlayerName_ = QString::fromStdString(p.name);
            addAliasBtn_->setEnabled(true);
            setFideBtn_->setEnabled(true);

            QString title = currentPlayerName_;
            if (p.fideId && !p.fideId->empty()) title += QStringLiteral("  [FIDE %1]").arg(QString::fromStdString(*p.fideId));
            profileTitle_->setText(title);

            QStringList aliasesQt;
            for (const auto& a : p.aliases) aliasesQt.append(QString::fromStdString(a));
            profileSummary_->setText(
                QObject::tr("Total: %1 games (+%2 =%3 -%4 · %5)  |  White: %6 (%7)  |  Black: %8 (%9)  |  Peak Elo: %10%11")
                    .arg(p.totalGames).arg(p.wins).arg(p.draws).arg(p.losses).arg(pctText(p.wins, p.draws, p.totalGames))
                    .arg(p.whiteGames).arg(pctText(p.whiteWins, p.whiteDraws, p.whiteGames))
                    .arg(p.blackGames).arg(pctText(p.blackWins, p.blackDraws, p.blackGames))
                    .arg(p.peakElo ? QString::number(*p.peakElo) : QStringLiteral("—"))
                    .arg(aliasesQt.isEmpty() ? QString() : QObject::tr("\nMerged aliases: %1").arg(aliasesQt.join(QStringLiteral(", ")))));

            eloChart_->setPoints(p.eloHistory);

            openingsTable_->setRowCount(static_cast<int>(p.topOpenings.size()));
            for (int r = 0; r < static_cast<int>(p.topOpenings.size()); ++r) {
                const auto& o = p.topOpenings[static_cast<std::size_t>(r)];
                openingsTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(o.eco)));
                openingsTable_->setItem(r, 1, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.games))));
                openingsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.wins))));
                openingsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.draws))));
                openingsTable_->setItem(r, 4, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.losses))));
            }
            opponentsTable_->setRowCount(static_cast<int>(p.topOpponents.size()));
            for (int r = 0; r < static_cast<int>(p.topOpponents.size()); ++r) {
                const auto& o = p.topOpponents[static_cast<std::size_t>(r)];
                opponentsTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(o.opponent)));
                opponentsTable_->setItem(r, 1, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.games))));
                opponentsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.wins))));
                opponentsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.draws))));
                opponentsTable_->setItem(r, 4, new QTableWidgetItem(QString::number(static_cast<qlonglong>(o.losses))));
            }
            eventsTable_->setRowCount(static_cast<int>(p.tournaments.size()));
            for (int r = 0; r < static_cast<int>(p.tournaments.size()); ++r) {
                const auto& e = p.tournaments[static_cast<std::size_t>(r)];
                eventsTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(e.event)));
                eventsTable_->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(e.year)));
                eventsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(static_cast<qlonglong>(e.games))));
                eventsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(e.score, 'f', 1)));
            }
        });
        watcher->setFuture(QtConcurrent::run([path, name] {
            database::Database db;
            database::PlayerProfileReport rep;
            if (const auto err = db.openReadOnly(toFsPath(path))) { rep.error = err; return rep; }
            return database::buildPlayerProfile(db, name);
        }));
    }

    void loadDatabaseStats() {
        const QString path = databasePath_;
        auto* watcher = new QFutureWatcher<database::FilteredStatisticsReport>(this);
        connect(watcher, &QFutureWatcher<database::FilteredStatisticsReport>::finished, this, [this, watcher] {
            const auto rep = watcher->result();
            watcher->deleteLater();
            statsHeader_->setText(
                QObject::tr("Analyzed %1 games — White wins: %2 · Draws: %3 · Black wins: %4")
                    .arg(rep.totalGames).arg(rep.whiteWins).arg(rep.draws).arg(rep.blackWins));
            eloStatsTable_->setRowCount(static_cast<int>(rep.byEloGroup.size()));
            for (int r = 0; r < static_cast<int>(rep.byEloGroup.size()); ++r) {
                const auto& b = rep.byEloGroup[static_cast<std::size_t>(r)];
                eloStatsTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(b.label)));
                eloStatsTable_->setItem(r, 1, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.games))));
                eloStatsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.whiteWins))));
                eloStatsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.draws))));
                eloStatsTable_->setItem(r, 4, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.blackWins))));
            }
            yearStatsTable_->setRowCount(static_cast<int>(rep.byYear.size()));
            for (int r = 0; r < static_cast<int>(rep.byYear.size()); ++r) {
                const auto& b = rep.byYear[static_cast<std::size_t>(r)];
                yearStatsTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(b.year)));
                yearStatsTable_->setItem(r, 1, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.games))));
                yearStatsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.whiteWins))));
                yearStatsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.draws))));
                yearStatsTable_->setItem(r, 4, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.blackWins))));
            }
            ecoStatsTable_->setRowCount(static_cast<int>(rep.topEcos.size()));
            for (int r = 0; r < static_cast<int>(rep.topEcos.size()); ++r) {
                const auto& b = rep.topEcos[static_cast<std::size_t>(r)];
                ecoStatsTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(b.eco)));
                ecoStatsTable_->setItem(r, 1, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.games))));
                ecoStatsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.whiteWins))));
                ecoStatsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.draws))));
                ecoStatsTable_->setItem(r, 4, new QTableWidgetItem(QString::number(static_cast<qlonglong>(b.blackWins))));
            }
        });
        watcher->setFuture(QtConcurrent::run([path] {
            database::Database db;
            database::FilteredStatisticsReport rep;
            if (const auto err = db.openReadOnly(toFsPath(path))) { rep.error = err; return rep; }
            return database::computeFilteredStatistics(db);
        }));
    }

    void promptAddAlias() {
        if (currentCanonicalPlayerId_ <= 0) return;
        bool ok = false;
        const QString alias = QInputDialog::getText(
            this, QObject::tr("Merge player spelling alias"),
            QObject::tr("Alternate spelling to merge into \"%1\" (original PGNs remain unchanged):").arg(currentPlayerName_),
            QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || alias.isEmpty()) return;
        database::Database db;
        if (!db.open(toFsPath(databasePath_))) {
            (void)database::addPlayerAlias(db, alias.toStdString(), currentCanonicalPlayerId_);
            loadProfile(currentPlayerName_);
        }
    }

    void promptSetFideId() {
        if (currentCanonicalPlayerId_ <= 0) return;
        bool ok = false;
        const QString fide = QInputDialog::getText(
            this, QObject::tr("Set FIDE ID"),
            QObject::tr("FIDE ID for \"%1\":").arg(currentPlayerName_),
            QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok) return;
        database::Database db;
        if (!db.open(toFsPath(databasePath_))) {
            const std::string s = fide.toStdString();
            (void)database::setPlayerFideId(db, currentCanonicalPlayerId_, s.empty() ? std::nullopt : std::optional<std::string_view>(s));
            loadProfile(currentPlayerName_);
        }
    }

    QString databasePath_;
    std::int64_t currentCanonicalPlayerId_ = 0;
    QString currentPlayerName_;
    QTabWidget* tabs_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
    QTableWidget* playerTable_ = nullptr;
    QLabel* profileTitle_ = nullptr;
    QLabel* profileSummary_ = nullptr;
    QPushButton* addAliasBtn_ = nullptr;
    QPushButton* setFideBtn_ = nullptr;
    EloTrendChartWidget* eloChart_ = nullptr;
    QTableWidget* openingsTable_ = nullptr;
    QTableWidget* opponentsTable_ = nullptr;
    QTableWidget* eventsTable_ = nullptr;
    QLabel* statsHeader_ = nullptr;
    QTableWidget* eloStatsTable_ = nullptr;
    QTableWidget* yearStatsTable_ = nullptr;
    QTableWidget* ecoStatsTable_ = nullptr;
};

} // namespace zelyrachess::ui
