#include "ui/library/game_search_dialog.h"

#include "ui/widgets/dialog_window.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

namespace zelyrachess::ui {
namespace {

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

} // namespace

GameSearchDialog::GameSearchDialog(const QStringList& paths, const QString& ownGames,
                                   const QString& activeDatabase, QWidget* parent) : QDialog(parent) {
    enableDialogMaximizing(*this);
    setObjectName(QStringLiteral("gameSearchDialog"));
    setWindowTitle(tr("Search games"));
    resize(1080, 680);
    auto* layout = new QVBoxLayout(this);
    auto* splitter = new QSplitter(Qt::Horizontal, this);
    layout->addWidget(splitter);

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

    results_ = new QTableWidget(0, 9, this);
    results_->setObjectName(QStringLiteral("gameSearchResults"));
    results_->setHorizontalHeaderLabels({tr("Source"), tr("Date"), tr("White"), tr("Black"), tr("Result"),
        tr("Event"), tr("Site"), tr("Round"), tr("ECO")});
    results_->setSelectionBehavior(QAbstractItemView::SelectRows);
    results_->setSelectionMode(QAbstractItemView::SingleSelection);
    results_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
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
    load_ = buttons->addButton(tr("Load game"), QDialogButtonBox::AcceptRole);
    load_->setObjectName(QStringLiteral("gameSearchLoad"));
    layout->addWidget(buttons);

    connect(sources_, &QListWidget::itemChanged, this, &GameSearchDialog::updateActions);
    connect(results_, &QTableWidget::itemSelectionChanged, this, &GameSearchDialog::updateActions);
    connect(results_, &QTableWidget::cellDoubleClicked, load_, &QPushButton::click);
    connect(search_, &QPushButton::clicked, this, &GameSearchDialog::startSearch);
    connect(cancelSearch_, &QPushButton::clicked, this, [this] {
        if (!stop_) return;
        stop_->store(true, std::memory_order_relaxed);
        status_->setText(tr("Cancelling search…"));
        updateActions();
    });
    connect(load_, &QPushButton::clicked, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(&watcher_, &QFutureWatcherBase::finished, this, &GameSearchDialog::showResults);
    updateActions();
}

GameSearchDialog::~GameSearchDialog() {
    if (stop_) stop_->store(true, std::memory_order_relaxed);
}

std::optional<GameSearchDialog::Selection> GameSearchDialog::selectedGame() const {
    const auto row = results_->currentRow();
    if (row < 0 || row >= selections_.size() || !results_->selectionModel()->hasSelection()) return std::nullopt;
    return selections_.at(row);
}

void GameSearchDialog::updateActions() {
    bool hasSources = false;
    for (int index = 0; index < sources_->count(); ++index)
        if (sources_->item(index)->checkState() == Qt::Checked) { hasSources = true; break; }
    search_->setEnabled(!stop_ && hasSources);
    cancelSearch_->setEnabled(stop_ && !stop_->load(std::memory_order_relaxed));
    load_->setEnabled(!stop_ && selectedGame().has_value());
}

void GameSearchDialog::startSearch() {
    if (stop_) return;
    std::vector<std::filesystem::path> paths;
    searchedPaths_.clear();
    searchedNames_.clear();
    for (int index = 0; index < sources_->count(); ++index) {
        const auto* item = sources_->item(index);
        if (item->checkState() != Qt::Checked) continue;
        const auto path = item->data(Qt::UserRole).toString();
        paths.emplace_back(QFile::encodeName(path).constData());
        searchedPaths_.append(path);
        searchedNames_.append(item->text());
    }
    if (paths.empty()) return;
    database::GameSearchOptions options;
    options.limit = 250;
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

    results_->setRowCount(0);
    selections_.clear();
    errors_->hide();
    status_->setText(tr("Searching the selected databases…"));
    stop_ = std::make_shared<std::atomic_bool>(false);
    updateActions();
    watcher_.setFuture(QtConcurrent::run([paths = std::move(paths), options = std::move(options), stop = stop_] {
        return database::searchGameDatabases(paths, options, *stop);
    }));
}

void GameSearchDialog::showResults() {
    auto report = watcher_.result();
    const bool cancelled = stop_ && stop_->load(std::memory_order_relaxed);
    stop_.reset();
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
            QString::fromStdString(game.result), display(game.event), display(game.site), display(game.round), display(game.eco)};
        for (int column = 0; column < cells.size(); ++column)
            results_->setItem(row, column, new QTableWidgetItem(cells.at(column)));
        results_->item(row, 0)->setToolTip(path);
        selections_.append({path, game.id});
    }
    auto summary = tr("Showing %1 of %2 matching games.").arg(results_->rowCount()).arg(report.totalMatches);
    if (!failures.isEmpty()) summary += QLatin1Char(' ') + tr("Some sources could not be searched.");
    status_->setText(summary);
    if (results_->rowCount() > 0) results_->selectRow(0);
    updateActions();
}

} // namespace zelyrachess::ui
