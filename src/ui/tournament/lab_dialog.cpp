#include "ui/tournament/lab_dialog.h"
#include "ui/widgets/dialog_window.h"

#include <QAbstractItemModel>
#include <QCheckBox>
#include <QCoreApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <map>
#include <optional>
#include <utility>

namespace zelyrachess::ui {
using namespace zelyrachess::tournament;
namespace {
constexpr int gamesPerPage = 100;

unsigned scheduledGameCount(const LabSession& session) {
    unsigned count = 0;
    for (const auto& round : session.plan().rounds()) count += static_cast<unsigned>(round.games.size());
    return count;
}

QSpinBox* integer(QWidget* parent, int from, int to, int value) {
    auto* box = new QSpinBox(parent);
    box->setMinimumWidth(112);
    box->setRange(from, to);
    box->setValue(value);
    return box;
}

QDoubleSpinBox* fraction(QWidget* parent, double low, double high, double value) {
    auto* box = new QDoubleSpinBox(parent);
    box->setRange(low, high);
    box->setSingleStep(.01);
    box->setValue(value);
    return box;
}

QLabel* text(QWidget* parent, const QString& value = {}) {
    auto* label = new QLabel(value, parent);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

QTableWidget* table(QWidget* parent, const QStringList& headings, bool editable = false) {
    auto* grid = new QTableWidget(0, headings.size(), parent);
    grid->setHorizontalHeaderLabels(headings);
    grid->setAlternatingRowColors(true);
    grid->setSelectionBehavior(QAbstractItemView::SelectRows);
    grid->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    grid->horizontalHeader()->setStretchLastSection(true);
    grid->verticalHeader()->setVisible(false);
    if (!editable) grid->setEditTriggers(QAbstractItemView::NoEditTriggers);
    return grid;
}

void item(QTableWidget* grid, int row, int column, const QString& value) {
    auto* cell = new QTableWidgetItem(value);
    cell->setToolTip(value);
    grid->setItem(row, column, cell);
}

QString argumentsText(const QStringList& arguments) {
    QStringList fields;
    for (auto argument : arguments) {
        argument.replace('"', QStringLiteral("\"\"\""));
        fields.push_back(QChar('"') + argument + QChar('"'));
    }
    return fields.join(QChar(' '));
}

QString optionalNumber(std::optional<double> value, int digits = 1) {
    return value ? QLocale().toString(*value, 'f', digits) : QStringLiteral("—");
}

QString score(Result result) {
    if (result == Result::WhiteWin) return QStringLiteral("1–0");
    if (result == Result::BlackWin) return QStringLiteral("0–1");
    return QStringLiteral("½–½");
}

QString formatLabel(Format format) {
    switch (format) {
    case Format::RoundRobin: return QCoreApplication::translate("zelyrachess::ui::LabDialog", "Round robin");
    case Format::Gauntlet: return QCoreApplication::translate("zelyrachess::ui::LabDialog", "Gauntlet");
    case Format::Knockout: return QCoreApplication::translate("zelyrachess::ui::LabDialog", "Knockout");
    case Format::Swiss: return QCoreApplication::translate("zelyrachess::ui::LabDialog", "Swiss");
    }
    return QCoreApplication::translate("zelyrachess::ui::LabDialog", "Unknown");
}

QString failureLabel(FailurePolicy policy) {
    switch (policy) {
    case FailurePolicy::Pause: return QCoreApplication::translate("zelyrachess::ui::LabDialog", "pause");
    case FailurePolicy::RetryOnce: return QCoreApplication::translate("zelyrachess::ui::LabDialog", "retry once, then pause");
    case FailurePolicy::Forfeit: return QCoreApplication::translate("zelyrachess::ui::LabDialog", "forfeit failing engine");
    }
    return QCoreApplication::translate("zelyrachess::ui::LabDialog", "unknown");
}
} // namespace

LabDialog::LabDialog(QVector<engine::EngineProfile> profiles, QWidget* parent, ReplayHandler replay)
    : QDialog(parent), profiles_(std::move(profiles)), replay_(std::move(replay)) {
    enableDialogMaximizing(*this);
    setObjectName(QStringLiteral("engineLaboratory"));
    setWindowTitle(tr("Engine laboratory"));
    resize(1120, 800);
    setMinimumSize(820, 620);
    auto* layout = new QVBoxLayout(this);
    auto* actions = new QHBoxLayout;
    openButton_ = new QPushButton(tr("Open tournament…"), this);
    openButton_->setObjectName(QStringLiteral("openTournament"));
    startButton_ = new QPushButton(tr("Start or resume…"), this);
    startButton_->setObjectName(QStringLiteral("startTournament"));
    pauseButton_ = new QPushButton(tr("Pause"), this);
    actions->addWidget(openButton_);
    actions->addWidget(startButton_);
    actions->addWidget(pauseButton_);
    actions->addStretch();
    layout->addLayout(actions);
    status_ = text(this, tr("Create a plan or open a saved tournament."));
    status_->setObjectName(QStringLiteral("tournamentStatus"));
    auto* statusRow = new QHBoxLayout;
    statusRow->addWidget(status_, 1);
    activity_ = new QProgressBar(this);
    activity_->setObjectName(QStringLiteral("tournamentActivity"));
    activity_->setRange(0, 0);
    activity_->setTextVisible(false);
    activity_->setMaximumWidth(180);
    activity_->hide();
    statusRow->addWidget(activity_);
    layout->addLayout(statusRow);
    tabs_ = new QTabWidget(this);
    tabs_->addTab(setupPage(), tr("1. Setup"));
    tabs_->addTab(resultsPage(), tr("2. Games and standings"));
    tabs_->addTab(statisticsPage(), tr("3. Engine comparison"));
    layout->addWidget(tabs_, 1);

    connect(openButton_, &QPushButton::clicked, this, &LabDialog::open);
    connect(startButton_, &QPushButton::clicked, this, &LabDialog::run);
    connect(pauseButton_, &QPushButton::clicked, this, [this] {
        if (job_) job_->stop.store(true);
        pauseButton_->setEnabled(false);
        status_->setText(tr("Pausing after saving confirmed games…"));
    });
    connect(&watcher_, &QFutureWatcher<JobResult>::finished, this, &LabDialog::completed);
    connect(&progressTimer_, &QTimer::timeout, this, &LabDialog::refreshProgress);
    setBusy(false);
}

LabDialog::~LabDialog() {
    if (job_) job_->stop.store(true);
}

void LabDialog::closeEvent(QCloseEvent* event) {
    if (watcher_.isRunning()) {
        if (job_) {
            job_->stop.store(true);
            status_->setText(tr("Pausing after saving confirmed games…"));
        }
        event->ignore();
        return;
    }
    QDialog::closeEvent(event);
}
void LabDialog::reject() {
    if (watcher_.isRunning()) {
        close();
        return;
    }
    QDialog::reject();
}

QWidget* LabDialog::setupPage() {
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget(scroll);
    scroll->setWidget(content);
    auto* layout = new QVBoxLayout(content);
    layout->addWidget(text(content, tr("Set the tournament rules and participants, preview the schedule, then start. A preview never starts an engine. Saved tournaments can be opened and resumed.")));
    auto* settings = new QGroupBox(tr("Pairings"), content);
    auto* form = new QFormLayout(settings);
    title_ = new QLineEdit(tr("Engine tournament"), settings);
    title_->setMaxLength(120);
    format_ = new QComboBox(settings);
    format_->setMinimumWidth(220);
    format_->addItems({tr("Round robin"), tr("Gauntlet"), tr("Knockout"), tr("Swiss")});
    cycles_ = integer(settings, 1, 4, 1);
    returnGames_ = new QCheckBox(tr("Play return games with reversed colors"), settings);
    returnGames_->setChecked(true);
    swissRounds_ = integer(settings, 1, 63, 3);
    anchor_ = integer(settings, 1, 64, 1);
    form->addRow(tr("Tournament name"), title_);
    form->addRow(tr("Format"), format_);
    form->addRow(tr("Cycles"), cycles_);
    form->addRow(QString(), returnGames_);
    form->addRow(tr("Swiss rounds"), swissRounds_);
    form->addRow(tr("Gauntlet reference row"), anchor_);
    form->addRow(text(settings, tr("Round robin and gauntlet schedules are fixed in advance. Knockout and Swiss rounds are added after the previous round is complete.")));
    auto syncFormat = [this] {
        const auto format = static_cast<Format>(format_->currentIndex());
        const bool fixed = format == Format::RoundRobin || format == Format::Gauntlet;
        cycles_->setEnabled(fixed);
        returnGames_->setEnabled(fixed);
        swissRounds_->setEnabled(format == Format::Swiss);
        anchor_->setEnabled(format == Format::Gauntlet);
    };
    connect(format_, &QComboBox::currentIndexChanged, this, syncFormat);
    syncFormat();

    auto* openingRow = new QWidget(settings);
    auto* openingLayout = new QHBoxLayout(openingRow);
    openingLayout->setContentsMargins(0, 0, 0, 0);
    openingFile_ = new QLineEdit(openingRow);
    openingFile_->setPlaceholderText(tr("Optional PGN or FEN file"));
    auto* chooseOpening = new QPushButton(tr("Browse…"), openingRow);
    openingLayout->addWidget(openingFile_, 1);
    openingLayout->addWidget(chooseOpening);
    connect(chooseOpening, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getOpenFileName(this, tr("Open opening file"), {},
                                                       tr("Opening files (*.pgn *.fen *.txt)"));
        if (!path.isEmpty()) openingFile_->setText(path);
    });
    form->addRow(tr("Paired openings"), openingRow);
    openingPlies_ = integer(settings, 1, 80, 12);
    form->addRow(tr("Plies to use from each PGN"), openingPlies_);
    layout->addWidget(settings);

    auto* engineBox = new QGroupBox(tr("Engines in seed order"), content);
    auto* engineLayout = new QVBoxLayout(engineBox);
    engines_ = table(engineBox, {tr("Label"), tr("Executable"), tr("Arguments"), tr("Protocol")}, true);
    engines_->setObjectName(QStringLiteral("labEngineTable"));
    engines_->setMinimumHeight(155);
    engines_->setMinimumWidth(920);
    engines_->setColumnWidth(0, 180);
    engines_->setColumnWidth(1, 260);
    engines_->setColumnWidth(2, 360);
    engines_->setColumnWidth(3, 260);
    engines_->horizontalHeader()->setMinimumSectionSize(160);
    engineLayout->addWidget(engines_);
    engineLayout->addWidget(text(engineBox, tr("Rows are the seed order. Add at least two profiles to preview automatically; engines remain stopped until you start the tournament. Arguments are split into process parameters and are never passed through a shell.")));
    auto* engineActions = new QHBoxLayout;
    installed_ = new QComboBox(engineBox);
    installed_->setObjectName(QStringLiteral("labEngineProfiles"));
    installed_->setMinimumWidth(240);
    for (const auto& entry : profiles_) installed_->addItem(entry.name);
    auto* addProfile = new QPushButton(tr("Add profile"), engineBox);
    addProfile->setObjectName(QStringLiteral("labAddProfile"));
    addProfile->setEnabled(!profiles_.isEmpty());
    auto* addBinary = new QPushButton(tr("Add executable…"), engineBox);
    auto* remove = new QPushButton(tr("Remove selected"), engineBox);
    auto* moveUp = new QPushButton(tr("Move up"), engineBox);
    moveUp->setObjectName(QStringLiteral("labMoveEngineUp"));
    auto* moveDown = new QPushButton(tr("Move down"), engineBox);
    moveDown->setObjectName(QStringLiteral("labMoveEngineDown"));
    engineActions->addWidget(installed_);
    engineActions->addWidget(addProfile);
    engineActions->addWidget(addBinary);
    engineActions->addWidget(remove);
    engineActions->addWidget(moveUp);
    engineActions->addWidget(moveDown);
    engineLayout->addLayout(engineActions);
    connect(addProfile, &QPushButton::clicked, this, [this] {
        if (installed_->currentIndex() >= 0) addEngine(profiles_.at(installed_->currentIndex()));
    });
    connect(addBinary, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getOpenFileName(this, tr("Select a trusted chess engine"));
        if (!path.isEmpty()) addEngine({QFileInfo(path).fileName(), path, {}, false});
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        if (engines_->currentRow() >= 0) engines_->removeRow(engines_->currentRow());
    });
    connect(moveUp, &QPushButton::clicked, this, [this] { moveSelectedEngine(-1); });
    connect(moveDown, &QPushButton::clicked, this, [this] { moveSelectedEngine(1); });
    const auto updateOrderActions = [this, moveUp, moveDown] {
        const auto row = engines_->currentRow();
        moveUp->setEnabled(row > 0);
        moveDown->setEnabled(row >= 0 && row + 1 < engines_->rowCount());
    };
    connect(engines_->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            [updateOrderActions] { updateOrderActions(); });
    connect(engines_->model(), &QAbstractItemModel::rowsInserted, this,
            [updateOrderActions] { updateOrderActions(); });
    connect(engines_->model(), &QAbstractItemModel::rowsRemoved, this,
            [updateOrderActions] { updateOrderActions(); });
    updateOrderActions();
    layout->addWidget(engineBox);

    auto* limits = new QGroupBox(tr("Resources and adjudication"), content);
    auto* limitForm = new QFormLayout(limits);
    parallel_ = integer(limits, 1, 16, 1);
    cpu_ = integer(limits, 2, 512, 2);
    memory_ = integer(limits, 256, 262144, 1024);
    memoryEngine_ = integer(limits, 128, 16384, 512);
    depth_ = integer(limits, 1, 64, 8);
    initialSeconds_ = integer(limits, 0, 3600, 0);
    incrementSeconds_ = integer(limits, 0, 60, 0);
    timeout_ = integer(limits, 250, 300000, 10000);
    maxPlies_ = integer(limits, 2, 1500, 500);
    maxPlies_->setObjectName(QStringLiteral("labMaximumPlies"));
    drawWindow_ = integer(limits, 0, 80, 0);
    drawCp_ = integer(limits, 0, 500, 20);
    winWindow_ = integer(limits, 0, 80, 0);
    winCp_ = integer(limits, 100, 5000, 650);
    failure_ = new QComboBox(limits);
    failure_->setMinimumWidth(240);
    failure_->addItems({tr("Pause tournament"), tr("Retry once, then pause"), tr("Forfeit failing engine")});
    limitForm->addRow(tr("Parallel games"), parallel_);
    limitForm->addRow(tr("CPU budget (one core per engine)"), cpu_);
    limitForm->addRow(tr("Total address space budget (MiB)"), memory_);
    limitForm->addRow(tr("Address space per engine (MiB)"), memoryEngine_);
    limitForm->addRow(tr("Search depth without clock"), depth_);
    limitForm->addRow(tr("Initial time per side (s, 0 for fixed depth)"), initialSeconds_);
    limitForm->addRow(tr("Fischer increment (s)"), incrementSeconds_);
    limitForm->addRow(tr("Move timeout (ms)"), timeout_);
    limitForm->addRow(tr("Draw after maximum plies"), maxPlies_);
    limitForm->addRow(tr("Draw confirmation plies (0 disables)"), drawWindow_);
    limitForm->addRow(tr("Draw threshold (centipawns)"), drawCp_);
    limitForm->addRow(tr("Win confirmation plies (0 disables)"), winWindow_);
    limitForm->addRow(tr("Win threshold (centipawns)"), winCp_);
    limitForm->addRow(tr("Engine failure"), failure_);
    layout->addWidget(limits);
    auto* planButton = new QPushButton(tr("Preview pairings"), content);
    planButton->setObjectName(QStringLiteral("previewTournament"));
    connect(planButton, &QPushButton::clicked, this, &LabDialog::plan);
    layout->addWidget(planButton, 0, Qt::AlignRight);
    for (auto* field : content->findChildren<QSpinBox*>())
        connect(field, &QSpinBox::valueChanged, this, &LabDialog::invalidatePreview);
    for (auto* field : content->findChildren<QComboBox*>())
        if (field != installed_) {
            field->setMinimumWidth(std::max(field->minimumWidth(), 140));
            connect(field, &QComboBox::currentIndexChanged, this, &LabDialog::invalidatePreview);
        }
    connect(returnGames_, &QCheckBox::toggled, this, &LabDialog::invalidatePreview);
    connect(title_, &QLineEdit::textChanged, this, &LabDialog::invalidatePreview);
    connect(openingFile_, &QLineEdit::textChanged, this, &LabDialog::invalidatePreview);
    connect(engines_, &QTableWidget::cellChanged, this, &LabDialog::invalidatePreview);
    connect(engines_->model(), &QAbstractItemModel::rowsInserted, this, &LabDialog::invalidatePreview);
    connect(engines_->model(), &QAbstractItemModel::rowsRemoved, this, &LabDialog::invalidatePreview);
    return scroll;
}

QWidget* LabDialog::resultsPage() {
    auto* content = new QWidget(this);
    auto* layout = new QVBoxLayout(content);
    overview_ = text(content);
    layout->addWidget(overview_);
    layout->addWidget(text(content, tr("Select a completed game and choose Replay, or double-click its row. Games without recorded moves (for example an engine startup forfeit) cannot be replayed.")));
    standings_ = table(content, {tr("Engine"), tr("Points"), tr("Played"), tr("Byes")});
    standings_->setMaximumHeight(210);
    layout->addWidget(standings_, 1);
    fixtures_ = table(content, {tr("Game"), tr("Round"), tr("White"), tr("Black"), tr("Opening"), tr("Result")});
    fixtures_->setObjectName(QStringLiteral("tournamentFixtures"));
    layout->addWidget(fixtures_, 3);

    auto* actions = new QHBoxLayout;
    auto* pageLabel = new QLabel(tr("Page"), content);
    page_ = integer(content, 1, 1, 1);
    pageLabel->setBuddy(page_);
    actions->addWidget(pageLabel);
    actions->addWidget(page_);
    actions->addStretch();
    pgnButton_ = new QPushButton(tr("Export PGN…"), content);
    csvButton_ = new QPushButton(tr("Export CSV…"), content);
    replayButton_ = new QPushButton(tr("Replay selected game"), content);
    replayButton_->setObjectName(QStringLiteral("replayTournamentGame"));
    replayButton_->setEnabled(false);
    actions->addWidget(replayButton_);
    actions->addWidget(pgnButton_);
    actions->addWidget(csvButton_);
    layout->addLayout(actions);
    connect(page_, &QSpinBox::valueChanged, this, &LabDialog::refreshResults);
    connect(fixtures_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { replaySelectedGame(); });
    connect(fixtures_->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &LabDialog::updateReplayAction);
    connect(fixtures_->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &LabDialog::updateReplayAction);
    connect(replayButton_, &QPushButton::clicked, this, &LabDialog::replaySelectedGame);
    connect(pgnButton_, &QPushButton::clicked, this, [this] { writeReport(false); });
    connect(csvButton_, &QPushButton::clicked, this, [this] { writeReport(true); });
    return content;
}

QWidget* LabDialog::statisticsPage() {
    auto* content = new QWidget(this);
    auto* layout = new QVBoxLayout(content);
    auto* form = new QFormLayout;
    first_ = new QComboBox(content);
    second_ = new QComboBox(content);
    elo0_ = integer(content, -400, 400, 0);
    elo1_ = integer(content, -400, 400, 10);
    draws_ = fraction(content, 0, .95, .35);
    alpha_ = fraction(content, .01, .49, .05);
    beta_ = fraction(content, .01, .49, .05);
    form->addRow(tr("First engine"), first_);
    form->addRow(tr("Second engine"), second_);
    form->addRow(tr("SPRT null hypothesis (Elo)"), elo0_);
    form->addRow(tr("SPRT alternative (Elo)"), elo1_);
    form->addRow(tr("Assumed draw probability"), draws_);
    form->addRow(tr("False-positive risk α"), alpha_);
    form->addRow(tr("False-negative risk β"), beta_);
    layout->addLayout(form);
    statistics_ = text(content);
    layout->addWidget(statistics_);
    layout->addWidget(text(content, tr("The interval and likelihood are approximations. Paired openings can correlate results. The SPRT uses fixed hypotheses and a fixed draw probability and only advises; it does not stop the tournament.")));
    layout->addStretch();
    for (auto* combo : {first_, second_}) connect(combo, &QComboBox::currentIndexChanged, this, &LabDialog::refreshComparisons);
    for (auto* box : {elo0_, elo1_}) connect(box, &QSpinBox::valueChanged, this, &LabDialog::refreshComparisons);
    for (auto* box : {draws_, alpha_, beta_}) connect(box, &QDoubleSpinBox::valueChanged, this, &LabDialog::refreshComparisons);
    return content;
}

void LabDialog::addEngine(const engine::EngineProfile& profile) {
    if (engines_->rowCount() >= 64) return;
    const auto row = engines_->rowCount();
    engines_->insertRow(row);
    item(engines_, row, 0, profile.name);
    item(engines_, row, 1, profile.program);
    item(engines_, row, 2, argumentsText(profile.arguments));
    auto* protocol = new QComboBox(engines_);
    protocol->addItems({QStringLiteral("UCI"), QStringLiteral("CECP v2")});
    protocol->setMinimumWidth(240);
    protocol->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    engines_->setCellWidget(row, 3, protocol);
    connect(protocol, &QComboBox::currentIndexChanged, this, &LabDialog::invalidatePreview);
    status_->setText(row == 0 ? tr("Profile added. Add another profile to preview pairings automatically.")
                              : tr("Profile added. Pairings are being previewed; engines remain stopped until you start the tournament."));
    scheduleAutomaticPreview();
}

void LabDialog::moveSelectedEngine(int delta) {
    const auto from = engines_->currentRow();
    const auto to = from + delta;
    if (from < 0 || to < 0 || to >= engines_->rowCount()) return;
    auto* firstProtocol = qobject_cast<QComboBox*>(engines_->cellWidget(from, 3));
    auto* secondProtocol = qobject_cast<QComboBox*>(engines_->cellWidget(to, 3));
    if (!firstProtocol || !secondProtocol) return;

    const QSignalBlocker tableSignals(engines_);
    const QSignalBlocker firstProtocolSignals(firstProtocol);
    const QSignalBlocker secondProtocolSignals(secondProtocol);
    for (int column = 0; column < 3; ++column) {
        const auto first = engines_->item(from, column)->text();
        engines_->item(from, column)->setText(engines_->item(to, column)->text());
        engines_->item(to, column)->setText(first);
    }
    const auto firstProtocolIndex = firstProtocol->currentIndex();
    firstProtocol->setCurrentIndex(secondProtocol->currentIndex());
    secondProtocol->setCurrentIndex(firstProtocolIndex);
    engines_->setCurrentCell(to, 0);
    invalidatePreview();
    scheduleAutomaticPreview();
}

void LabDialog::scheduleAutomaticPreview() {
    if (engines_->rowCount() < 2) return;
    QTimer::singleShot(0, this, [this] {
        if (watcher_.isRunning() || !path_.isEmpty() || engines_->rowCount() < 2) return;
        plan();
    });
}

void LabDialog::invalidatePreview() {
    if (anchor_) anchor_->setMaximum(std::max(1, engines_->rowCount()));
    if (!session_ || !path_.isEmpty() || watcher_.isRunning()) return;
    session_.reset();
    fixtures_->setRowCount(0);
    standings_->setRowCount(0);
    overview_->clear();
    statistics_->clear();
    status_->setText(tr("Settings changed. Preview the pairings again before starting."));
    setBusy(false);
}

void LabDialog::plan() {
    LabSettings config;
    config.title = title_->text().trimmed();
    config.plan.format = static_cast<Format>(format_->currentIndex());
    if (config.plan.format == Format::Gauntlet)
        config.plan.gauntletAnchor = ParticipantId{static_cast<unsigned>(anchor_->value())};
    const bool fixed = config.plan.format == Format::RoundRobin || config.plan.format == Format::Gauntlet;
    config.plan.returnGames = fixed && returnGames_->isChecked();
    config.plan.cycles = fixed ? cycles_->value() : 1;
    config.plan.swissRounds = config.plan.format == Format::Swiss ? swissRounds_->value() : 0;
    for (int row = 0; row < engines_->rowCount(); ++row) {
        const auto* protocol = qobject_cast<QComboBox*>(engines_->cellWidget(row, 3));
        if (!protocol || !engines_->item(row, 0) || !engines_->item(row, 1) || !engines_->item(row, 2)) {
            status_->setText(tr("Complete every engine row before previewing the schedule."));
            return;
        }
        config.engines.push_back({engines_->item(row, 0)->text().trimmed(), engines_->item(row, 1)->text().trimmed(),
                                  QProcess::splitCommand(engines_->item(row, 2)->text()),
                                  static_cast<Protocol>(protocol->currentIndex())});
    }
    config.parallelGames = parallel_->value();
    config.cpuBudget = cpu_->value();
    config.memoryBudgetMiB = memory_->value();
    config.memoryPerEngineMiB = memoryEngine_->value();
    config.depth = depth_->value();
    config.initialMs = initialSeconds_->value() * 1000;
    config.incrementMs = incrementSeconds_->value() * 1000;
    config.moveTimeoutMs = timeout_->value();
    config.maxPlies = maxPlies_->value();
    config.drawWindow = drawWindow_->value();
    config.drawMaxCp = drawCp_->value();
    config.winWindow = winWindow_->value();
    config.winMinCp = winCp_->value();
    config.failures = static_cast<FailurePolicy>(failure_->currentIndex());
    const auto opening = openingFile_->text().trimmed();
    const auto plies = static_cast<unsigned>(openingPlies_->value());
    execute([config = std::move(config), opening, plies]() mutable -> JobResult {
        if (!opening.isEmpty()) {
            auto openings = readOpenings(opening, plies);
            if (!openings) return {{}, {}, openings.error(), true};
            config.openings = std::move(*openings);
        }
        auto session = LabSession::create(std::move(config));
        if (!session) return {{}, {}, session.error(), true};
        return {std::make_shared<LabSession>(std::move(*session)), {}, tr("Plan ready. Start the tournament to create its autosave file."), false};
    }, tr("Creating pairings… engines remain stopped until you start the tournament."));
}

void LabDialog::open() {
    const auto path = QFileDialog::getOpenFileName(this, tr("Open tournament"), {},
                                                   tr("ZelyraChess tournament (*.zct.json);;JSON (*.json)"));
    if (path.isEmpty()) return;
    execute([path]() -> JobResult {
        auto session = LabSession::load(path);
        if (!session) return {{}, {}, session.error(), true};
        return {std::make_shared<LabSession>(std::move(*session)), path, tr("Tournament opened."), false};
    }, tr("Loading…"));
}

void LabDialog::run() {
    if (!session_ || session_->plan().finished()) return;
    auto path = path_;
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(this, tr("Save tournament"), QStringLiteral("tournament.zct.json"),
                                            tr("ZelyraChess tournament (*.zct.json)"));
        if (path.isEmpty()) return;
        if (!path.endsWith(QStringLiteral(".zct.json"), Qt::CaseInsensitive)) path += QStringLiteral(".zct.json");
        if (QFileInfo::exists(path)) {
            status_->setText(tr("Choose a new file to avoid replacing an existing tournament."));
            return;
        }
    }

    const auto& config = session_->config();
    QStringList details{
        tr("Tournament: %1").arg(config.title),
        tr("Format: %1").arg(formatLabel(config.plan.format)),
        tr("Games currently scheduled: %1").arg(scheduledGameCount(*session_)),
        config.initialMs == 0 ? tr("Time control: fixed depth %1").arg(config.depth)
                             : tr("Time control: %1 s + %2 s per move").arg(config.initialMs / 1000).arg(config.incrementMs / 1000),
        tr("Parallel games: %1 · CPU budget: %2 cores · memory budget: %3 MiB")
            .arg(config.parallelGames).arg(config.cpuBudget).arg(config.memoryBudgetMiB),
        tr("Opening positions: %1 · engine failure: %2")
            .arg(config.openings.size()).arg(failureLabel(config.failures)),
        tr("Only run local engines you trust. The tournament file is saved after every confirmed game."),
        QString{}
    };
    for (const auto& engine : config.engines)
        details.push_back(engine.label + QStringLiteral(": ") + engine.program + QChar(' ') + argumentsText(engine.arguments));
    QMessageBox confirm(QMessageBox::Question, tr("Review and start tournament"),
                        tr("Review the tournament and local executables before starting."),
                        QMessageBox::Ok | QMessageBox::Cancel, this);
    confirm.setDefaultButton(QMessageBox::Cancel);
    confirm.setTextFormat(Qt::PlainText);
    confirm.setDetailedText(details.join(QChar('\n')));
    if (confirm.exec() != QMessageBox::Ok) return;

    job_ = std::make_shared<JobState>();
    shownResults_ = static_cast<unsigned>(session_->records().size());
    const auto state = job_;
    auto settings = path_.isEmpty() ? std::optional(session_->config()) : std::nullopt;
    execute([path, state, settings = std::move(settings)]() mutable -> JobResult {
        auto result = runLab(path, std::move(settings), state->stop, [state](const LabProgress& progress) {
            const std::lock_guard lock(state->mutex);
            state->progress = progress;
        });
        if (result)
            return {std::make_shared<LabSession>(std::move(*result)), path, tr("Tournament saved."), false};
        if (auto latest = LabSession::load(path); latest)
            return {std::make_shared<LabSession>(std::move(*latest)), path, result.error(), true};
        return {{}, {}, result.error(), true};
    }, tr("Preparing engines…"));
}

void LabDialog::writeReport(bool csv) {
    if (!session_ || session_->records().empty()) return;
    auto path = QFileDialog::getSaveFileName(this, csv ? tr("Export CSV") : tr("Export PGN"),
        csv ? QStringLiteral("results.csv") : QStringLiteral("games.pgn"), csv ? tr("CSV (*.csv)") : tr("PGN (*.pgn)"));
    if (path.isEmpty()) return;
    const auto suffix = csv ? QStringLiteral(".csv") : QStringLiteral(".pgn");
    if (!path.endsWith(suffix, Qt::CaseInsensitive)) path += suffix;
    if (!path_.isEmpty() && QFileInfo(path).canonicalFilePath() == QFileInfo(path_).canonicalFilePath()) {
        status_->setText(tr("Choose a different file for the report."));
        return;
    }
    const auto session = session_;
    execute([session, path, csv]() -> JobResult {
        const auto result = session->report(path, csv);
        return {{}, {}, result ? tr("Report saved.") : result.error(), !result};
    }, tr("Writing report…"));
}

void LabDialog::execute(std::function<JobResult()> task, const QString& status) {
    status_->setText(status);
    setBusy(true);
    watcher_.setFuture(QtConcurrent::run(std::move(task)));
    if (job_) progressTimer_.start(100);
}

void LabDialog::completed() {
    progressTimer_.stop();
    job_.reset();
    QString failure;
    try {
        auto result = watcher_.result();
        if (result.session) {
            session_ = std::move(result.session);
            path_ = std::move(result.path);
            page_->setValue(1);
            {
                const QSignalBlocker first(first_), second(second_);
                first_->clear();
                second_->clear();
                for (const auto& engine : session_->config().engines) {
                    first_->addItem(engine.label);
                    second_->addItem(engine.label);
                }
                second_->setCurrentIndex(1);
            }
            refreshResults();
            refreshComparisons();
            tabs_->setCurrentIndex(1);
        }
        if (result.error) {
            failure = result.message;
            status_->setText(tr("Tournament needs attention: %1").arg(result.message));
        } else {
            status_->setText(result.message);
        }
    } catch (const std::exception& error) {
        failure = QString::fromUtf8(error.what());
        status_->setText(tr("Tournament job failed: %1").arg(failure));
    }
    setBusy(false);
    if (!failure.isEmpty()) {
        QMessageBox warning(QMessageBox::Warning, tr("Tournament action failed"),
            tr("The operation did not complete. Previously confirmed results are preserved; unfinished games remain pending.\n\n%1")
                .arg(failure), QMessageBox::Ok, this);
        warning.setObjectName(QStringLiteral("tournamentFailureMessage"));
        warning.exec();
    }
}

void LabDialog::setBusy(bool busy) {
    activity_->setVisible(busy);
    tabs_->setTabEnabled(0, !busy && path_.isEmpty());
    openButton_->setEnabled(!busy);
    startButton_->setEnabled(!busy && session_ && !session_->plan().finished());
    startButton_->setText(path_.isEmpty() ? tr("Start tournament…")
                                          : session_ && session_->plan().finished()
                                                ? tr("Tournament complete") : tr("Resume tournament…"));
    pauseButton_->setEnabled(busy && job_);
    const bool canExport = !busy && session_ && !session_->records().empty();
    pgnButton_->setEnabled(canExport);
    csvButton_->setEnabled(canExport);
    updateReplayAction();
}

void LabDialog::refreshProgress() {
    if (!job_ || job_->stop.load()) return;
    LabProgress p;
    {
        const std::lock_guard lock(job_->mutex);
        p = job_->progress;
    }
    if (p.current == QStringLiteral("verify-engines")) {
        status_->setText(tr("Checking engine files and preparing the tournament…"));
    } else if (p.current == QStringLiteral("start-engines")) {
        status_->setText(tr("Starting engines for %1 game(s)…").arg(p.active));
    } else if (p.scheduled)
        status_->setText(tr("%1 of %2 scheduled games saved · %3 running").arg(p.completed).arg(p.scheduled).arg(p.active));
    if (p.completed != shownResults_ && !p.standings.empty()) {
        shownResults_ = p.completed;
        showStandings(p.standings);
    }
}

void LabDialog::showStandings(const std::vector<Standing>& rows) {
    if (!session_) return;
    standings_->setRowCount(static_cast<int>(rows.size()));
    for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
        const auto& entry = rows[row];
        item(standings_, row, 0, session_->engine(entry.participant).label);
        item(standings_, row, 1, QLocale().toString(entry.halfPoints / 2.0, 'f', 1));
        item(standings_, row, 2, QString::number(entry.gamesPlayed));
        item(standings_, row, 3, QString::number(entry.byes));
    }
}

void LabDialog::refreshResults() {
    if (!session_) return;
    showStandings(session_->plan().standings());
    const auto count = scheduledGameCount(*session_);
    const QSignalBlocker blocked(page_);
    page_->setMaximum(std::max(1u, (count + gamesPerPage - 1) / gamesPerPage));
    const auto start = static_cast<unsigned>((page_->value() - 1) * gamesPerPage);
    fixtures_->setRowCount(static_cast<int>(std::min<unsigned>(gamesPerPage, count - start)));
    std::map<GameId, const LabRecord*> saved;
    for (const auto& record : session_->records()) saved.emplace(record.id, &record);
    unsigned position = 0, roundNumber = 0;
    for (const auto& round : session_->plan().rounds()) {
        ++roundNumber;
        for (const auto& game : round.games) {
            const auto offset = position++;
            if (offset < start || offset >= start + gamesPerPage) continue;
            const auto row = static_cast<int>(offset - start);
            item(fixtures_, row, 0, QString::number(static_cast<unsigned>(game.id)));
            item(fixtures_, row, 1, QString::number(roundNumber));
            item(fixtures_, row, 2, session_->engine(game.white).label);
            item(fixtures_, row, 3, session_->engine(game.black).label);
            const auto opening = session_->opening(game);
            item(fixtures_, row, 4, opening.moves.empty() ? QString::fromStdString(opening.fen)
                : tr("%1 opening plies").arg(opening.moves.size()));
            QStringList openingMoves;
            for (const auto& move : opening.moves) openingMoves.push_back(QString::fromStdString(move));
            fixtures_->item(row, 4)->setToolTip(QString::fromStdString(opening.fen) + QChar('\n') + openingMoves.join(QChar(' ')));
            item(fixtures_, row, 5, game.result ? score(*game.result) : tr("Pending"));
            if (const auto record = saved.find(game.id); record != saved.end()) {
                fixtures_->item(row, 2)->setToolTip(record->second->whiteVersion);
                fixtures_->item(row, 3)->setToolTip(record->second->blackVersion);
                fixtures_->item(row, 5)->setToolTip(record->second->termination);
            }
        }
    }
    QString overview;
    if (path_.isEmpty()) {
        overview = tr("Preview ready · %1 engines · %2 scheduled games · no engines have started")
            .arg(session_->config().engines.size()).arg(count);
    } else if (session_->plan().finished()) {
        overview = tr("Tournament complete · %1 of %2 games saved")
            .arg(session_->records().size()).arg(count);
    } else {
        const auto remaining = session_->pending(count).size();
        overview = tr("Saved tournament · %1 games complete · %2 remaining")
            .arg(session_->records().size()).arg(remaining);
    }
    overview.prepend(session_->config().title + QStringLiteral("\n"));
    if (const auto winner = session_->plan().knockoutWinner())
        overview += tr(" · Winner: %1").arg(session_->engine(*winner).label);
    if (!path_.isEmpty()) overview += QChar('\n') + path_;
    overview_->setText(overview);
    updateReplayAction();
}

void LabDialog::updateReplayAction() {
    if (!replayButton_) return;
    const auto row = fixtures_ ? fixtures_->currentRow() : -1;
    if (!session_ || row < 0 || !fixtures_->item(row, 0)) {
        replayButton_->setEnabled(false);
        replayButton_->setToolTip(tr("Select a completed game with recorded moves."));
        return;
    }
    bool ok = false;
    const auto id = fixtures_->item(row, 0)->text().toUInt(&ok);
    const auto record = ok ? std::ranges::find(session_->records(), GameId{id}, &LabRecord::id)
                           : session_->records().end();
    if (!replay_) {
        replayButton_->setEnabled(false);
        replayButton_->setToolTip(tr("Replay is unavailable in this window."));
        return;
    }
    if (record == session_->records().end()) {
        replayButton_->setEnabled(false);
        replayButton_->setToolTip(tr("This game is still pending. Replay will be available after moves are saved."));
        return;
    }
    const bool replayable = !record->pgn.isEmpty();
    replayButton_->setEnabled(replayable);
    replayButton_->setToolTip(replayable ? tr("Open this recorded game in a new game tab.")
        : tr("This result has no recorded moves, so it cannot be replayed."));
}

void LabDialog::replaySelectedGame() {
    updateReplayAction();
    if (!replayButton_->isEnabled() || !session_) return;
    bool ok = false;
    const auto id = fixtures_->item(fixtures_->currentRow(), 0)->text().toUInt(&ok);
    if (!ok) return;
    const auto record = std::ranges::find(session_->records(), GameId{id}, &LabRecord::id);
    if (record == session_->records().end() || record->pgn.isEmpty()) return;
    QString error;
    if (!replay_(record->pgn, &error)) {
        QMessageBox::warning(this, tr("Could not replay game"), error.isEmpty()
            ? tr("The recorded game could not be opened.") : error);
        return;
    }
    status_->setText(tr("Game %1 opened in a new game tab for replay.").arg(id));
}

void LabDialog::refreshComparisons() {
    if (!session_ || first_->currentIndex() < 0 || second_->currentIndex() < 0) return;
    if (first_->currentIndex() == second_->currentIndex()) {
        statistics_->setText(tr("Select two different engines."));
        return;
    }
    const auto first = ParticipantId{static_cast<unsigned>(first_->currentIndex() + 1)};
    const auto second = ParticipantId{static_cast<unsigned>(second_->currentIndex() + 1)};
    const auto counts = session_->compare(first, second);
    const auto stats = estimateMatch(counts);
    const auto history = session_->comparisonHistory(first, second);
    const auto sprt = sequentialSprt(history, {static_cast<double>(elo0_->value()), static_cast<double>(elo1_->value()),
                                               draws_->value(), alpha_->value(), beta_->value()});
    const auto p = [](std::optional<double> number) {
        return number ? optionalNumber(*number * 100) + QStringLiteral(" %") : QStringLiteral("—");
    };
    QString summary = tr("Wins: %1 · Draws: %2 · Losses: %3").arg(counts.wins).arg(counts.draws).arg(counts.losses);
    summary += QChar('\n') + tr("Score: %1 · Elo difference: %2 · 95% interval: %3 to %4")
        .arg(p(stats.score), optionalNumber(stats.elo), optionalNumber(stats.eloLower95), optionalNumber(stats.eloUpper95));
    summary += QChar('\n') + tr("Likelihood of superiority: %1").arg(p(stats.superiorityProbability));
    if (sprt) {
        const auto verdict = sprt->decision == SprtDecision::AcceptNull ? tr("Null hypothesis accepted")
            : sprt->decision == SprtDecision::AcceptAlternative ? tr("Alternative hypothesis accepted") : tr("Collect more games");
        summary += QChar('\n') + tr("SPRT: %1 after %2 games · LLR %3 [%4, %5]").arg(verdict).arg(sprt->gamesUsed)
            .arg(optionalNumber(sprt->logLikelihoodRatio, 2), optionalNumber(sprt->lowerBoundary, 2),
                 optionalNumber(sprt->upperBoundary, 2));
    } else {
        summary += QChar('\n') + tr("SPRT unavailable for the selected assumptions.");
    }
    statistics_->setText(summary);
}

} // namespace zelyrachess::ui
