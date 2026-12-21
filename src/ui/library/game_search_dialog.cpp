#include "ui/library/game_search_dialog.h"

#include "ui/widgets/dialog_window.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryFile>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <array>
#include <numeric>
#include <utility>

namespace zelyrachess::ui {
namespace {

using database::GameSearchField;
using database::GameSearchJoin;
using database::GameSearchSort;

constexpr std::array columns{GameSearchSort::Source, GameSearchSort::Date, GameSearchSort::White,
    GameSearchSort::Black, GameSearchSort::Result, GameSearchSort::Event, GameSearchSort::Site,
    GameSearchSort::Round, GameSearchSort::Eco, GameSearchSort::Length};
constexpr auto savedKey = "database/gameSearch/v1/saved";
constexpr auto historyKey = "database/gameSearch/v1/history";
constexpr auto columnsKey = "database/gameSearch/v1/columns";
constexpr int maxRules = 16;

std::optional<std::string> inputText(const QLineEdit* editor) {
    const auto text = editor->text().trimmed();
    if (text.isEmpty()) return std::nullopt;
    return text.toStdString();
}

std::optional<int> inputNumber(const QSpinBox* editor) {
    if (editor->value() == -1) return std::nullopt;
    return editor->value();
}

std::optional<bool> inputPresence(const QComboBox* editor) {
    if (editor->currentIndex() == 0) return std::nullopt;
    return editor->currentIndex() == 1;
}

database::PgnExportReport exportGames(const QString& path, const QStringList& sources,
    const database::GameSearchOptions& options, const QVector<GameSearchDialog::Selection>& selection,
    const std::atomic_bool& stop) {
    using namespace database;
    PgnExportReport report;
    const auto fail = [&](QString message) {
        report.error = DatabaseError{ErrorCode::Backup, 0, message.toStdString()};
    };
    const QFileInfo target(path);
    if (target.exists() || target.isSymLink()) {
        fail(QCoreApplication::translate("GameSearchDialog", "Choose a new PGN file. Existing files are kept."));
        return report;
    }
    QTemporaryFile output(QDir(target.absolutePath()).filePath(QStringLiteral(".zelyra-export-XXXXXX")));
    if (!output.open()) { fail(output.errorString()); return report; }
    const auto maximum = PgnExportOptions{}.maximumOutputBytes;
    const auto append = [&](std::string_view pgn) {
        if (stop.load(std::memory_order_relaxed)) {
            report.cancelled = true;
            return false;
        }
        if (pgn.size() + 2 > maximum - report.bytesWritten) {
            fail(QCoreApplication::translate("GameSearchDialog", "The export would exceed 1 GiB."));
            return false;
        }
        const auto size = static_cast<qint64>(pgn.size());
        if (output.write(pgn.data(), size) != size || output.write("\n\n", 2) != 2) {
            fail(output.errorString());
            return false;
        }
        report.bytesWritten += pgn.size() + 2;
        ++report.gamesWritten;
        return true;
    };
    for (const auto& source : sources) {
        if (stop.load(std::memory_order_relaxed)) {
            report.cancelled = true;
            return report;
        }
        Database db;
        const auto encodedPath = QFile::encodeName(source);
        if (auto error = db.openReadOnly(encodedPath.constData())) { report.error = std::move(error); return report; }
        if (selection.isEmpty()) {
            auto visited = db.visitGamePgns(options, [&](std::int64_t, std::string_view pgn) { return append(pgn); }, &stop);
            if (visited.error) report.error = std::move(visited.error);
            if (visited.cancelled && !report.error) report.cancelled = true;
            if (report.error || report.cancelled) return report;
        } else {
            for (const auto& game : selection) {
                if (game.path != source) continue;
                auto result = db.gamePgn(game.gameId);
                if (result.error) { report.error = std::move(result.error); return report; }
                if (!append(result.pgn)) return report;
            }
        }
    }
    if (stop.load(std::memory_order_relaxed)) { report.cancelled = true; return report; }
    if (!output.flush()) { fail(output.errorString()); return report; }
    output.close();
    std::error_code error;
    std::filesystem::create_hard_link(QFile::encodeName(output.fileName()).constData(),
                                     QFile::encodeName(target.absoluteFilePath()).constData(), error);
    if (error) fail(QString::fromStdString(error.message()));
    return report;
}

} // namespace

GameSearchDialog::GameSearchDialog(const QStringList& paths, const QString& ownGames,
                                   const QString& activeDatabase, QSettings* settings, QWidget* parent)
    : QDialog(parent), settings_(settings) {
    if (settings_) {
        savedQueries_ = settings_->value(QLatin1String(savedKey)).toList().mid(0, 40);
        history_ = settings_->value(QLatin1String(historyKey)).toList().mid(0, 30);
    }
    enableDialogMaximizing(*this);
    setObjectName(QStringLiteral("gameSearchDialog"));
    setWindowTitle(tr("Search database"));
    resize(1080, 700);
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(8, 8, 8, 8);
    searchTabs_ = new QTabWidget(this);
    searchTabs_->setObjectName(QStringLiteral("databaseSearchTabs"));
    outerLayout->addWidget(searchTabs_, 1);
    auto* gamesTab = new QWidget(searchTabs_);
    auto* layout = new QVBoxLayout(gamesTab);
    auto* splitter = new QSplitter(Qt::Horizontal, gamesTab);
    layout->addWidget(splitter);
    searchTabs_->addTab(gamesTab, tr("Games & Metadata"));

    auto* sourcePanel = new QWidget(splitter);
    auto* sourceLayout = new QVBoxLayout(sourcePanel);
    auto* sourceLabel = new QLabel(tr("Search sources"), sourcePanel);
    sourceLayout->addWidget(sourceLabel);
    sources_ = new QListWidget(sourcePanel);
    sources_->setObjectName(QStringLiteral("gameSearchSources"));
    sources_->setMinimumWidth(210);
    sourceLabel->setBuddy(sources_);
    sourceLayout->addWidget(sources_, 1);
    const auto canonicalPath = [](const QString& path) {
        const QFileInfo file(path);
        const auto canonical = file.canonicalFilePath();
        return canonical.isEmpty() ? file.absoluteFilePath() : canonical;
    };
    QStringList seen;
    const auto addSource = [&](const QString& path, const QString& title, bool checked) {
        if (path.isEmpty()) return;
        const auto canonical = canonicalPath(path);
        if (seen.contains(canonical)) return;
        seen.append(canonical);
        auto* item = new QListWidgetItem(title, sources_);
        item->setData(Qt::UserRole, path);
        item->setToolTip(path);
        item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    };
    if (!ownGames.isEmpty() && QFileInfo::exists(ownGames)) addSource(ownGames, tr("Own games"), true);
    for (const auto& path : paths)
        addSource(path, QFileInfo(path).fileName(), !activeDatabase.isEmpty() && canonicalPath(activeDatabase) == canonicalPath(path));
    if (sources_->count() == 1) sources_->item(0)->setCheckState(Qt::Checked);

    auto* filters = new QWidget(splitter);
    auto* forms = new QHBoxLayout(filters);
    auto* identity = new QFormLayout;
    auto* content = new QFormLayout;
    forms->addLayout(identity, 1);
    forms->addLayout(content, 1);
    const auto textFilter = [&](QFormLayout* form, const QString& label, const char* name, int maximum = 512) {
        auto* editor = new QLineEdit(filters);
        editor->setObjectName(QString::fromLatin1(name));
        editor->setMaxLength(maximum);
        form->addRow(label, editor);
        return editor;
    };
    const auto numberFilter = [&](int maximum) {
        auto* editor = new QSpinBox(filters);
        editor->setRange(-1, maximum);
        editor->setSpecialValueText(tr("Any"));
        editor->setValue(-1);
        return editor;
    };
    const auto range = [&](QFormLayout* form, const QString& label, QWidget* low, QWidget* high) {
        auto* row = new QHBoxLayout;
        row->addWidget(low);
        row->addWidget(high);
        form->addRow(label, row);
    };
    player_ = textFilter(identity, tr("Player (either color)"), "gameSearchPlayer");
    event_ = textFilter(identity, tr("Event"), "gameSearchEvent");
    site_ = textFilter(identity, tr("Site"), "gameSearchSite");
    round_ = textFilter(identity, tr("Round"), "gameSearchRound");
    minimumElo_ = numberFilter(4000);
    maximumElo_ = numberFilter(4000);
    minimumElo_->setAccessibleName(tr("Minimum Elo"));
    maximumElo_->setAccessibleName(tr("Maximum Elo"));
    range(identity, tr("Elo range"), minimumElo_, maximumElo_);
    dateFrom_ = textFilter(identity, tr("Date from"), "gameSearchDateFrom", 10);
    dateTo_ = textFilter(identity, tr("Date to"), "gameSearchDateTo", 10);
    for (auto* editor : {dateFrom_, dateTo_}) editor->setPlaceholderText(QStringLiteral("YYYY-MM-DD"));

    result_ = new QComboBox(filters);
    result_->addItems({tr("Any"), QStringLiteral("1-0"), QStringLiteral("0-1"), QStringLiteral("1/2-1/2"), QStringLiteral("*")});
    content->addRow(tr("Result"), result_);
    eco_ = textFilter(content, tr("ECO"), "gameSearchEco", 4);
    minimumPlies_ = numberFilter(250000);
    maximumPlies_ = numberFilter(250000);
    minimumPlies_->setAccessibleName(tr("Minimum half-moves"));
    maximumPlies_->setAccessibleName(tr("Maximum half-moves"));
    range(content, tr("Main line half-moves"), minimumPlies_, maximumPlies_);
    comments_ = new QComboBox(filters);
    comments_->setObjectName(QStringLiteral("gameSearchComments"));
    variations_ = new QComboBox(filters);
    variations_->setObjectName(QStringLiteral("gameSearchVariations"));
    for (auto* box : {comments_, variations_}) box->addItems({tr("Any"), tr("Present"), tr("Absent")});
    content->addRow(tr("Comments"), comments_);
    content->addRow(tr("Variations"), variations_);
    tagName_ = textFilter(content, tr("PGN tag"), "gameSearchTagName");
    tagValue_ = textFilter(content, tr("Tag value"), "gameSearchTagValue");
    tagValue_->setPlaceholderText(tr("Leave blank to match any value"));
    splitter->setStretchFactor(1, 1);

    auto* controls = new QHBoxLayout;
    auto* addRuleButton = new QPushButton(tr("Add filter rule"), this);
    addRuleButton->setObjectName(QStringLiteral("gameSearchAddRule"));
    removeRule_ = new QPushButton(tr("Remove rule"), this);
    auto* queryButton = new QPushButton(tr("Saved searches"), this);
    queryButton->setObjectName(QStringLiteral("gameSearchSaved"));
    auto* historyButton = new QPushButton(tr("Search history"), this);
    historyButton->setObjectName(QStringLiteral("gameSearchHistory"));
    auto* columnButton = new QPushButton(tr("Columns"), this);
    columnButton->setObjectName(QStringLiteral("gameSearchColumns"));
    auto* savedMenu = new QMenu(queryButton);
    auto* historyMenu = new QMenu(historyButton);
    auto* columnMenu = new QMenu(columnButton);
    queryButton->setMenu(savedMenu);
    historyButton->setMenu(historyMenu);
    columnButton->setMenu(columnMenu);
    for (auto* button : {addRuleButton, removeRule_, queryButton, historyButton, columnButton}) controls->addWidget(button);
    controls->addStretch(1);
    layout->addLayout(controls);
    rules_ = new QTableWidget(0, 3, this);
    rules_->setObjectName(QStringLiteral("gameSearchRules"));
    rules_->setHorizontalHeaderLabels({tr("Combine"), tr("Field"), tr("Value")});
    rules_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    rules_->verticalHeader()->setSectionsClickable(true);
    rules_->setMaximumHeight(140);
    rules_->setSelectionBehavior(QAbstractItemView::SelectRows);
    rules_->setSelectionMode(QAbstractItemView::SingleSelection);
    rules_->hide();
    layout->addWidget(rules_);

    results_ = new QTableWidget(0, static_cast<int>(columns.size()), this);
    results_->setObjectName(QStringLiteral("gameSearchResults"));
    results_->setHorizontalHeaderLabels({tr("Source"), tr("Date"), tr("White"), tr("Black"), tr("Result"),
        tr("Event"), tr("Site"), tr("Round"), tr("ECO"), tr("Half-moves")});
    results_->setSelectionBehavior(QAbstractItemView::SelectRows);
    results_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    results_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    auto* header = results_->horizontalHeader();
    header->setSectionsClickable(true);
    header->setSectionsMovable(true);
    if (settings_) header->restoreState(settings_->value(QLatin1String(columnsKey)).toByteArray());
    header->setSortIndicator(1, Qt::DescendingOrder);
    header->setSortIndicatorShown(true);
    if (header->hiddenSectionCount() == results_->columnCount()) results_->showColumn(1);
    for (int col = 0; col < results_->columnCount(); ++col) {
        auto* action = columnMenu->addAction(results_->horizontalHeaderItem(col)->text());
        action->setCheckable(true);
        action->setChecked(!results_->isColumnHidden(col));
        connect(action, &QAction::toggled, this, [this, action, col] (bool visible) {
            if (!visible && results_->horizontalHeader()->hiddenSectionCount() == results_->columnCount() - 1) {
                action->setChecked(true);
                return;
            }
            results_->setColumnHidden(col, !visible);
            if (settings_) settings_->setValue(QLatin1String(columnsKey), results_->horizontalHeader()->saveState());
        });
    }
    connect(header, &QHeaderView::sectionMoved, this, [this, header] {
        if (settings_) settings_->setValue(QLatin1String(columnsKey), header->saveState());
    });
    layout->addWidget(results_, 1);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("gameSearchStatus"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    status_->setText(sources_->count() ? tr("Select the databases to search.") : tr("Add a database or import games to start searching."));
    layout->addWidget(status_);
    errors_ = new QPlainTextEdit(this);
    errors_->setObjectName(QStringLiteral("gameSearchSourceErrors"));
    errors_->setReadOnly(true);
    errors_->setMaximumHeight(90);
    errors_->hide();
    layout->addWidget(errors_);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    search_ = buttons->addButton(tr("Search"), QDialogButtonBox::ActionRole);
    search_->setObjectName(QStringLiteral("gameSearchStart"));
    search_->setDefault(true);
    cancelSearch_ = buttons->addButton(tr("Cancel search"), QDialogButtonBox::ActionRole);
    previous_ = buttons->addButton(tr("Previous page"), QDialogButtonBox::ActionRole);
    previous_->setObjectName(QStringLiteral("gameSearchPrevious"));
    next_ = buttons->addButton(tr("Next page"), QDialogButtonBox::ActionRole);
    next_->setObjectName(QStringLiteral("gameSearchNext"));
    load_ = buttons->addButton(tr("Load game"), QDialogButtonBox::AcceptRole);
    load_->setObjectName(QStringLiteral("gameSearchLoad"));
    auto* exportButton = buttons->addButton(tr("Export PGN"), QDialogButtonBox::ActionRole);
    exportButton->setObjectName(QStringLiteral("gameSearchExport"));
    auto* exportMenu = new QMenu(exportButton);
    exportSelected_ = exportMenu->addAction(tr("Export selected games…"), this, [this] { startExport(true); });
    exportFiltered_ = exportMenu->addAction(tr("Export all matching games…"), this, [this] { startExport(false); });
    exportButton->setMenu(exportMenu);
    layout->addWidget(buttons);

    connect(sources_, &QListWidget::itemChanged, this, &GameSearchDialog::updateActions);
    connect(rules_, &QTableWidget::itemSelectionChanged, this, &GameSearchDialog::updateActions);
    connect(rules_->verticalHeader(), &QHeaderView::sectionClicked, this, [this](int row) { rules_->setCurrentCell(row, 0); });
    connect(results_, &QTableWidget::itemSelectionChanged, this, &GameSearchDialog::updateActions);
    connect(results_, &QTableWidget::cellDoubleClicked, load_, &QPushButton::click);
    connect(search_, &QPushButton::clicked, this, &GameSearchDialog::startSearch);
    connect(addRuleButton, &QPushButton::clicked, this, [this] { addRule(); });
    connect(removeRule_, &QPushButton::clicked, this, [this] {
        if (rules_->currentRow() < 0) return;
        rules_->removeRow(rules_->currentRow());
        rules_->setVisible(rules_->rowCount() > 0);
        updateActions();
    });
    connect(savedMenu, &QMenu::aboutToShow, this, [this, savedMenu] { populateSavedMenu(savedMenu); });
    connect(historyMenu, &QMenu::aboutToShow, this, [this, historyMenu] { populateHistoryMenu(historyMenu); });
    connect(previous_, &QPushButton::clicked, this, [this] {
        if (stop_ || options_.offset == 0) return;
        options_.offset -= options_.limit;
        runPage();
    });
    connect(next_, &QPushButton::clicked, this, [this] {
        if (stop_ || static_cast<std::int64_t>(options_.offset + options_.limit) >= totalMatches_) return;
        options_.offset += options_.limit;
        runPage();
    });
    connect(header, &QHeaderView::sectionClicked, this, [this, header](int index) {
        if (stop_ || index < 0 || index >= results_->columnCount()) return;
        const auto sort = columns.at(index);
        options_.descending = options_.sort == sort && !options_.descending;
        options_.sort = sort;
        header->setSortIndicator(index, options_.descending ? Qt::DescendingOrder : Qt::AscendingOrder);
        options_.offset = 0;
        if (hasResult_) runPage();
    });
    connect(cancelSearch_, &QPushButton::clicked, this, [this] {
        if (!stop_) return;
        stop_->store(true, std::memory_order_relaxed);
        status_->setText(exportWatcher_.isRunning() ? tr("Cancelling export…") : tr("Cancelling search…"));
        updateActions();
    });
    connect(load_, &QPushButton::clicked, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(&watcher_, &QFutureWatcherBase::finished, this, &GameSearchDialog::showResults);
    connect(&exportWatcher_, &QFutureWatcherBase::finished, this, [this] {
        const auto report = exportWatcher_.result();
        stop_.reset();
        if (report.error) status_->setText(tr("PGN export failed: %1").arg(QString::fromStdString(report.error->message)));
        else if (report.cancelled) status_->setText(tr("PGN export cancelled."));
        else status_->setText(report.gamesWritten == 1 ? tr("Exported one game to PGN.")
                                                       : tr("Exported %1 games to PGN.").arg(report.gamesWritten));
        updateActions();
    });
    updateActions();
}

GameSearchDialog::~GameSearchDialog() {
    if (stop_) stop_->store(true, std::memory_order_relaxed);
}

void GameSearchDialog::attachPositionSearchTab(QWidget* positionSearchWidget, const QString& label) {
    if (searchTabs_ && positionSearchWidget) {
        searchTabs_->addTab(positionSearchWidget, label);
    }
}

QVector<GameSearchDialog::Selection> GameSearchDialog::selectedGames() const {
    auto selected = results_->selectionModel()->selectedRows();
    std::ranges::sort(selected, {}, &QModelIndex::row);
    QVector<Selection> games;
    for (const auto& index : selected) {
        if (index.row() < selections_.size()) games.append(selections_.at(index.row()));
    }
    return games;
}

void GameSearchDialog::updateActions() {
    bool hasSources = false;
    for (int index = 0; index < sources_->count(); ++index)
        if (sources_->item(index)->checkState() == Qt::Checked) { hasSources = true; break; }
    search_->setEnabled(!stop_ && hasSources);
    cancelSearch_->setEnabled(stop_ && !stop_->load(std::memory_order_relaxed));
    const auto count = selectedGames().size();
    exportSelected_->setEnabled(!stop_ && count > 0);
    exportFiltered_->setEnabled(!stop_ && hasResult_ && totalMatches_ > 0);
    load_->setEnabled(!stop_ && count > 0);
    load_->setText(count > 1 ? tr("Load selected games") : tr("Load game"));
    previous_->setEnabled(!stop_ && hasResult_ && options_.offset > 0);
    next_->setEnabled(!stop_ && hasResult_ && static_cast<std::int64_t>(options_.offset + options_.limit) < totalMatches_);
    removeRule_->setEnabled(rules_->currentRow() >= 0);
    results_->horizontalHeader()->setSectionsClickable(!stop_);
}

void GameSearchDialog::startExport(bool selectedOnly) {
    if (stop_ || !hasResult_) return;
    const auto selection = selectedOnly ? selectedGames() : QVector<Selection>{};
    if (selectedOnly && selection.isEmpty()) return;
    auto destination = QFileDialog::getSaveFileName(this, tr("Export games to PGN"), {}, tr("PGN files (*.pgn)"),
                                                    nullptr, QFileDialog::DontConfirmOverwrite);
    if (destination.isEmpty()) return;
    if (QFileInfo(destination).suffix().isEmpty()) destination += QStringLiteral(".pgn");
    auto paths = searchedPaths_;
    if (selectedOnly) {
        paths.clear();
        for (const auto& game : selection)
            if (!paths.contains(game.path)) paths.append(game.path);
    }
    stop_ = std::make_shared<std::atomic_bool>(false);
    status_->setText(tr("Exporting games…"));
    exportWatcher_.setFuture(QtConcurrent::run([destination, paths, options = options_, selection, stop = stop_] {
        return exportGames(destination, paths, options, selection, *stop);
    }));
    updateActions();
}

void GameSearchDialog::startSearch() {
    if (stop_) return;
    queryPaths_.clear();
    queryNames_.clear();
    for (int index = 0; index < sources_->count(); ++index) {
        const auto* item = sources_->item(index);
        if (item->checkState() != Qt::Checked) continue;
        const auto path = item->data(Qt::UserRole).toString();
        queryPaths_.append(path);
        queryNames_.append(item->text());
    }
    if (queryPaths_.isEmpty()) return;
    database::GameSearchOptions options;
    options.limit = 100;
    const auto* header = results_->horizontalHeader();
    options.sort = columns.at(header->sortIndicatorSection());
    options.descending = header->sortIndicatorOrder() == Qt::DescendingOrder;
    options.playerName = inputText(player_);
    options.eventName = inputText(event_);
    options.site = inputText(site_);
    options.round = inputText(round_);
    options.minimumElo = inputNumber(minimumElo_);
    options.maximumElo = inputNumber(maximumElo_);
    options.dateFrom = inputText(dateFrom_);
    options.dateTo = inputText(dateTo_);
    if (result_->currentIndex() != 0) options.result = result_->currentText().toStdString();
    options.eco = inputText(eco_);
    options.minimumPlies = inputNumber(minimumPlies_);
    options.maximumPlies = inputNumber(maximumPlies_);
    options.hasComments = inputPresence(comments_);
    options.hasVariations = inputPresence(variations_);
    options.tagName = inputText(tagName_);
    if (!tagValue_->text().isEmpty()) options.tagValue = tagValue_->text().toStdString();
    for (int row = 0; row < rules_->rowCount(); ++row) {
        const auto* operation = static_cast<QComboBox*>(rules_->cellWidget(row, 0));
        const auto* field = static_cast<QComboBox*>(rules_->cellWidget(row, 1));
        const auto* value = static_cast<QLineEdit*>(rules_->cellWidget(row, 2));
        options.rules.push_back({static_cast<GameSearchJoin>(operation->currentIndex()),
            static_cast<GameSearchField>(field->currentIndex()), value->text().trimmed().toStdString()});
    }
    options_ = std::move(options);
    pendingHistory_ = snapshot();
    runPage();
}

void GameSearchDialog::runPage() {
    std::vector<int> order(queryPaths_.size());
    std::iota(order.begin(), order.end(), 0);
    if (options_.sort == GameSearchSort::Source) std::ranges::stable_sort(order, [this](int a, int b) {
        return QString::localeAwareCompare(queryNames_.at(a), queryNames_.at(b)) < 0;
    });
    searchedPaths_.clear();
    searchedNames_.clear();
    std::vector<std::filesystem::path> paths;
    for (const auto index : order) {
        searchedPaths_.append(queryPaths_.at(index));
        searchedNames_.append(queryNames_.at(index));
        paths.emplace_back(QFile::encodeName(queryPaths_.at(index)).constData());
    }
    results_->setRowCount(0);
    selections_.clear();
    hasResult_ = false;
    errors_->hide();
    status_->setText(tr("Searching the selected databases…"));
    stop_ = std::make_shared<std::atomic_bool>(false);
    updateActions();
    watcher_.setFuture(QtConcurrent::run([paths = std::move(paths), options = options_, stop = stop_] {
        return database::searchGameDatabases(paths, options, *stop);
    }));
}

void GameSearchDialog::showResults() {
    auto report = watcher_.result();
    const bool cancelled = stop_ && stop_->load(std::memory_order_relaxed);
    stop_.reset();
    auto query = std::exchange(pendingHistory_, std::nullopt);
    if (cancelled || report.cancelled) {
        status_->setText(tr("Search cancelled."));
        updateActions();
        return;
    }
    if (report.error) {
        status_->setText(tr("Search failed: %1").arg(QString::fromStdString(report.error->message)));
        updateActions();
        return;
    }
    hasResult_ = true;
    totalMatches_ = report.totalMatches;
    if (query && report.sourceErrors.size() < static_cast<std::size_t>(searchedPaths_.size())) rememberQuery(*query);
    if (totalMatches_ > 0 && options_.offset >= static_cast<std::size_t>(totalMatches_)) {
        options_.offset = ((static_cast<std::size_t>(totalMatches_) - 1) / options_.limit) * options_.limit;
        runPage();
        return;
    }
    QStringList failures;
    for (const auto& failure : report.sourceErrors) {
        failures.append(QStringLiteral("%1: %2").arg(searchedPaths_.at(failure.sourceIndex), QString::fromStdString(failure.error.message)));
    }
    errors_->setPlainText(failures.join(QLatin1Char('\n')));
    errors_->setVisible(!failures.isEmpty());
    const auto display = [](const std::optional<std::string>& text) {
        return text ? QString::fromStdString(*text) : QStringLiteral("—");
    };
    results_->setRowCount(static_cast<int>(report.games.size()));
    for (int row = 0; row < results_->rowCount(); ++row) {
        const auto& hit = report.games.at(row);
        const auto& game = hit.game;
        const auto path = searchedPaths_.at(hit.sourceIndex);
        const QStringList cells{searchedNames_.at(hit.sourceIndex), display(game.playedOn), display(game.white), display(game.black),
            QString::fromStdString(game.result), display(game.event), display(game.site), display(game.round), display(game.eco),
            QString::number(game.plyCount)};
        for (int column = 0; column < cells.size(); ++column)
            results_->setItem(row, column, new QTableWidgetItem(cells.at(column)));
        results_->item(row, 0)->setToolTip(path);
        selections_.append({path, game.id});
    }
    auto summary = results_->rowCount() == 0 ? tr("No matching games.") :
        tr("Showing %1–%2 of %3 matching games.").arg(options_.offset + 1).arg(options_.offset + results_->rowCount()).arg(totalMatches_);
    if (!failures.isEmpty()) summary += QLatin1Char(' ') + tr("Some sources could not be searched.");
    status_->setText(summary);
    if (results_->rowCount() > 0) results_->selectRow(0);
    updateActions();
}

void GameSearchDialog::addRule(const database::GameSearchRule& rule) {
    if (rules_->rowCount() >= maxRules) {
        status_->setText(tr("A search can contain up to 16 additional rules."));
        return;
    }
    const int row = rules_->rowCount();
    rules_->insertRow(row);
    auto* operation = new QComboBox(rules_);
    operation->setAccessibleName(tr("Combine"));
    operation->addItems({tr("AND"), tr("OR"), tr("AND NOT")});
    operation->setCurrentIndex(static_cast<int>(rule.join));
    auto* field = new QComboBox(rules_);
    field->setAccessibleName(tr("Field"));
    field->addItems({tr("Player (either color)"), tr("Minimum Elo"), tr("Maximum Elo"), tr("ECO"),
        tr("Date from"), tr("Date to"), tr("Result"), tr("Event"), tr("Site"), tr("Round"),
        tr("Minimum half-moves"), tr("Maximum half-moves"), tr("Comments"), tr("Variations"), tr("PGN tag")});
    field->setCurrentIndex(static_cast<int>(rule.field));
    auto* value = new QLineEdit(QString::fromStdString(rule.value), rules_);
    value->setAccessibleName(tr("Value"));
    value->setMaxLength(512);
    const auto hint = [value](int index) {
        using Field = database::GameSearchField;
        switch (static_cast<Field>(index)) {
        case Field::DateFrom: case Field::DateTo: value->setPlaceholderText(QStringLiteral("YYYY-MM-DD")); break;
        case Field::Comments: case Field::Variations: value->setPlaceholderText(tr("1 for present, 0 for absent")); break;
        case Field::Tag: value->setPlaceholderText(tr("Name or Name=value")); break;
        default: value->setPlaceholderText({}); break;
        }
    };
    connect(field, &QComboBox::currentIndexChanged, this, hint);
    hint(field->currentIndex());
    rules_->setCellWidget(row, 0, operation);
    rules_->setCellWidget(row, 1, field);
    rules_->setCellWidget(row, 2, value);
    rules_->show();
    rules_->setCurrentCell(row, 0);
    updateActions();
}

QList<QLineEdit*> GameSearchDialog::textFilters() const {
    return {player_, event_, site_, round_, dateFrom_, dateTo_, eco_, tagName_, tagValue_};
}
QList<QSpinBox*> GameSearchDialog::numericFilters() const {
    return {minimumElo_, maximumElo_, minimumPlies_, maximumPlies_};
}
QList<QComboBox*> GameSearchDialog::choiceFilters() const {
    return {result_, comments_, variations_};
}

QVariantMap GameSearchDialog::snapshot() const {
    QStringList paths;
    for (int i = 0; i < sources_->count(); ++i) {
        const auto* item = sources_->item(i);
        if (item->checkState() == Qt::Checked) paths.append(item->data(Qt::UserRole).toString());
    }
    QStringList texts;
    for (const auto* editor : textFilters()) texts.append(editor->text());
    QVariantList numbers;
    for (const auto* editor : numericFilters()) numbers.append(editor->value());
    QVariantList choices;
    for (const auto* editor : choiceFilters()) choices.append(editor->currentIndex());
    QVariantList rules;
    for (int row = 0; row < rules_->rowCount(); ++row) {
        rules.append(QVariant(QVariantList{static_cast<QComboBox*>(rules_->cellWidget(row, 0))->currentIndex(),
            static_cast<QComboBox*>(rules_->cellWidget(row, 1))->currentIndex(),
            static_cast<QLineEdit*>(rules_->cellWidget(row, 2))->text()}));
    }
    const auto* header = results_->horizontalHeader();
    return {{QStringLiteral("paths"), paths}, {QStringLiteral("texts"), texts}, {QStringLiteral("numbers"), numbers},
        {QStringLiteral("choices"), choices}, {QStringLiteral("rules"), rules},
        {QStringLiteral("sort"), header->sortIndicatorSection()}, {QStringLiteral("descending"), header->sortIndicatorOrder() == Qt::DescendingOrder}};
}

void GameSearchDialog::restoreQuery(const QVariantMap& query) {
    if (stop_) return;
    const auto paths = query.value(QStringLiteral("paths")).toStringList();
    QStringList present;
    for (int i = 0; i < sources_->count(); ++i) {
        auto* item = sources_->item(i);
        const auto path = item->data(Qt::UserRole).toString();
        present.append(path);
        item->setCheckState(paths.contains(path) ? Qt::Checked : Qt::Unchecked);
    }
    const auto texts = query.value(QStringLiteral("texts")).toStringList();
    const auto numbers = query.value(QStringLiteral("numbers")).toList();
    const auto choices = query.value(QStringLiteral("choices")).toList();
    const auto textEditors = textFilters();
    const auto numberEditors = numericFilters();
    const auto choiceEditors = choiceFilters();
    for (qsizetype i = 0; i < textEditors.size(); ++i) textEditors.at(i)->setText(texts.value(i));
    for (qsizetype i = 0; i < numberEditors.size(); ++i) numberEditors.at(i)->setValue(numbers.value(i, -1).toInt());
    for (qsizetype i = 0; i < choiceEditors.size(); ++i) {
        auto* editor = choiceEditors.at(i);
        editor->setCurrentIndex(std::clamp(choices.value(i, 0).toInt(), 0, editor->count() - 1));
    }
    rules_->setRowCount(0);
    rules_->hide();
    for (const auto& entry : query.value(QStringLiteral("rules")).toList().mid(0, maxRules)) {
        const auto rule = entry.toList();
        if (rule.size() != 3) continue;
        const int join = rule[0].toInt();
        const int field = rule[1].toInt();
        if (join < 0 || join > static_cast<int>(GameSearchJoin::AndNot) || field < 0 || field > static_cast<int>(GameSearchField::Tag)) continue;
        addRule({static_cast<GameSearchJoin>(join), static_cast<GameSearchField>(field), rule[2].toString().left(512).toStdString()});
    }
    const int column = std::clamp(query.value(QStringLiteral("sort"), 1).toInt(), 0, results_->columnCount() - 1);
    const bool desc = query.value(QStringLiteral("descending"), true).toBool();
    results_->horizontalHeader()->setSortIndicator(column, desc ? Qt::DescendingOrder : Qt::AscendingOrder);
    results_->setRowCount(0);
    selections_.clear();
    hasResult_ = false;
    errors_->hide();
    updateActions();
    if (std::ranges::any_of(paths, [&](const auto& path) { return !present.contains(path); })) {
        status_->setText(tr("Some saved sources are missing from the database registry. Review the selection before searching."));
    } else if (search_->isEnabled()) {
        startSearch();
    }
}

void GameSearchDialog::saveQuery() {
    if (stop_) return;
    auto query = snapshot();
    if (query.value(QStringLiteral("paths")).toStringList().isEmpty()) {
        status_->setText(tr("Select the databases to search."));
        return;
    }
    bool accepted = false;
    const auto name = QInputDialog::getText(this, tr("Save search"), tr("Search name"), QLineEdit::Normal, {}, &accepted).trimmed().left(128);
    if (!accepted || name.isEmpty()) return;
    for (qsizetype index = 0; index < savedQueries_.size(); ++index) {
        if (savedQueries_.at(index).toMap().value(QStringLiteral("name")).toString().compare(name, Qt::CaseInsensitive) == 0) {
            savedQueries_.removeAt(index);
            break;
        }
    }
    if (savedQueries_.size() >= 40) {
        status_->setText(tr("Remove a saved search before saving another one."));
        return;
    }
    savedQueries_.prepend(QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("query"), query}});
    if (settings_) settings_->setValue(QLatin1String(savedKey), savedQueries_);
    status_->setText(tr("Search saved: %1").arg(name));
}

void GameSearchDialog::populateSavedMenu(QMenu* menu) {
    menu->clear();
    menu->addAction(tr("Save current search…"), this, [this] { saveQuery(); })->setEnabled(!stop_);
    if (savedQueries_.isEmpty()) return;
    menu->addSeparator();
    for (const auto& entry : savedQueries_) {
        const auto saved = entry.toMap();
        auto* action = menu->addAction(saved.value(QStringLiteral("name")).toString(), this, [this, saved] {
            restoreQuery(saved.value(QStringLiteral("query")).toMap());
        });
        action->setEnabled(!stop_);
    }
    auto* remove = menu->addMenu(tr("Remove saved search"));
    for (qsizetype index = 0; index < savedQueries_.size(); ++index) {
        remove->addAction(savedQueries_.at(index).toMap().value(QStringLiteral("name")).toString(), this, [this, index] {
            savedQueries_.removeAt(index);
            if (settings_) settings_->setValue(QLatin1String(savedKey), savedQueries_);
        });
    }
}

void GameSearchDialog::rememberQuery(const QVariantMap& query) {
    for (qsizetype index = 0; index < history_.size(); ++index) {
        if (history_.at(index).toMap().value(QStringLiteral("query")).toMap() == query) {
            history_.removeAt(index);
            break;
        }
    }
    history_.prepend(QVariantMap{{QStringLiteral("query"), query}, {QStringLiteral("time"), QDateTime::currentDateTime()}});
    if (history_.size() > 30) history_.removeLast();
    if (settings_) settings_->setValue(QLatin1String(historyKey), history_);
}

void GameSearchDialog::populateHistoryMenu(QMenu* menu) {
    menu->clear();
    if (history_.isEmpty()) {
        menu->addAction(tr("No searches yet"))->setEnabled(false);
        return;
    }
    for (const auto& item : history_) {
        const auto entry = item.toMap();
        const auto query = entry.value(QStringLiteral("query")).toMap();
        const auto texts = query.value(QStringLiteral("texts")).toStringList();
        const auto time = QLocale().toString(entry.value(QStringLiteral("time")).toDateTime(), QLocale::ShortFormat);
        auto summary = tr("%1 databases").arg(query.value(QStringLiteral("paths")).toStringList().size());
        for (const auto& text : texts) if (!text.trimmed().isEmpty()) { summary = text.left(60); break; }
        menu->addAction(QStringLiteral("%1 · %2").arg(time, summary), this, [this, query] { restoreQuery(query); })->setEnabled(!stop_);
    }
    menu->addSeparator();
    menu->addAction(tr("Clear search history"), this, [this] {
        history_.clear();
        if (settings_) settings_->remove(QLatin1String(historyKey));
    });
}

} // namespace zelyrachess::ui
