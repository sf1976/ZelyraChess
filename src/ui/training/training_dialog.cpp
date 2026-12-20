#include "ui/training/training_dialog.h"
#include "ui/widgets/dialog_window.h"

#include "ui/board/board.h"
#include "core/game/game_preset.h"
#include "core/notation/epd.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QListWidget>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTimer>
#include <QtConcurrentRun>

#include <algorithm>
#include <iterator>
#include <utility>

namespace zelyrachess::ui {
using namespace training;

namespace {
QString label(const char* key) { return QCoreApplication::translate("TrainingContent", key); }
QString explanation(const QString& key) {
    return QCoreApplication::translate("TrainingErrors", key.toUtf8().constData());
}

QString topicName(Topic topic) {
    switch (topic) {
    case Topic::Tactics: return label("Tactics");
    case Topic::Mate: return label("Mate");
    case Topic::Opening: return label("Opening");
    case Topic::Endgame: return label("Endgame");
    case Topic::Review: return label("Game review");
    case Topic::Practice: return label("Engine practice");
    }
    return {};
}

QString phaseName(Phase phase) {
    switch (phase) {
    case Phase::Opening: return label("Opening");
    case Phase::Middlegame: return label("Middlegame");
    case Phase::Endgame: return label("Endgame");
    }
    return {};
}

QString displayMove(const chess::Position& position, const chess::Move& move) {
    return QString::fromStdString(notation::formatSan(position, move).value_or("?"));
}

QLabel* textLabel(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}
} // namespace

TrainingDialog::TrainingDialog(QVector<engine::EngineProfile> engines, std::optional<PlayedMove> currentMove,
                               bool dark, QWidget* parent, QString profilePath)
    : QDialog(parent), profilePath_(profilePath.isEmpty() ?
          QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/training/profile.json")
          : std::move(profilePath)), engines_(std::move(engines)), currentMove_(std::move(currentMove)) {
    enableDialogMaximizing(*this);
    setObjectName("trainingStudio");
    setWindowTitle(tr("Training studio"));
    resize(960, 680);
    auto* layout = new QVBoxLayout(this);
    auto* heading = new QLabel(tr("Training studio"), this);
    auto font = heading->font();
    font.setPointSizeF(font.pointSizeF() * 1.45);
    font.setBold(true);
    heading->setFont(font);
    layout->addWidget(heading);

    auto* content = new QHBoxLayout;
    board_ = new Board(this);
    board_->setObjectName("trainingBoard");
    auto appearance = board_->boardAppearance();
    appearance.shaded = dark;
    board_->setBoardAppearance(appearance);
    board_->setGameChangedHandler([this](bool) { boardChanged(); });
    auto* controls = new QWidget(this);
    auto* controlsLayout = new QVBoxLayout(controls);
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->addLayout(enginePicker(controls));
    tabs_ = new QTabWidget(controls);
    tabs_->addTab(exerciseTab(), tr("Exercises"));
    tabs_->addTab(practiceTab(), tr("Practice"));
    tabs_->addTab(profileTab(), tr("Profile"));
    controlsLayout->addWidget(tabs_, 1);
    content->addWidget(board_, 5);
    content->addWidget(controls, 4);
    layout->addLayout(content, 1);

    status_ = textLabel({}, this);
    status_->setObjectName("trainingStatus");
    status_->setAccessibleName(tr("Training status"));
    layout->addWidget(status_);
    auto* actions = new QHBoxLayout;
    retrySave_ = new QPushButton(tr("Retry save"), this);
    connect(retrySave_, &QPushButton::clicked, this, [this] { persist(tr("Training saved.")); });
    auto* close = new QPushButton(tr("Close"), this);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    actions->addWidget(retrySave_);
    cancelJob_ = new QPushButton(tr("Cancel operation"), this);
    connect(cancelJob_, &QPushButton::clicked, this, [this] {
        stop_->store(true);
        cancelJob_->setEnabled(false);
        showStatus(tr("Cancelling…"));
    });
    actions->addWidget(cancelJob_);
    actions->addStretch();
    actions->addWidget(close);
    layout->addLayout(actions);
    auto* reviews = new QTimer(this);
    connect(reviews, &QTimer::timeout, this, [this] {
        if (!busy_ && !unsaved_) refresh();
    });
    reviews->start(60'000);
    run(tr("Loading local training profile…"), [path = profilePath_](const auto&) {
        auto profile = loadProfile(path);
        auto exercises = profile ? builtInExercises() : std::vector<Exercise>{};
        return std::pair(std::move(profile), std::move(exercises));
    }, [this](auto loaded) {
        auto& [result, exercises] = loaded;
        loadingProfile_ = false;
        const auto pending = std::exchange(pendingEpd_, {});
        if (!result) { showStatus(tr("Could not load training profile. %1").arg(explanation(result.error()))); return; }
        profile_ = std::move(*result);
        exercises_ = std::move(exercises);
        if (!profile_->revision) profile_->name = tr("Local player");
        name_->setText(profile_->name);
        goal_->setValue(static_cast<int>(profile_->dailyGoal));
        seconds_->setValue(static_cast<int>(profile_->targetSeconds));
        refresh();
        showStatus(tr("Choose an exercise or start an engine practice game."));
        if (!pending.isEmpty()) importEpd(pending);
    });
}

TrainingDialog::~TrainingDialog() {
    if (stop_) stop_->store(true);
}

void TrainingDialog::reject() {
    if (saving_) return;
    if (unsaved_ && QMessageBox::question(this, tr("Unsaved training progress"),
        tr("Close without saving the latest changes?"), QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    if (stop_) stop_->store(true);
    QDialog::reject();
}

void TrainingDialog::setBoardAppearance(const BoardAppearance& appearance) {
    board_->setBoardAppearance(appearance);
}

void TrainingDialog::setCurrentMove(std::optional<PlayedMove> move) {
    currentMove_ = std::move(move);
    refreshEnabled();
}

QLayout* TrainingDialog::enginePicker(QWidget* parent) {
    engine_ = new QComboBox(parent);
    for (const auto& engine : engines_) engine_->addItem(engine.name, engine.program);
    auto* choose = new QPushButton(tr("Browse…"), parent);
    auto* engineRow = new QHBoxLayout;
    engineRow->addWidget(engine_, 1);
    engineRow->addWidget(choose);
    auto* form = new QFormLayout;
    form->addRow(tr("UCI engine"), engineRow);
    connect(engine_, &QComboBox::currentIndexChanged, this, [this] { refreshEnabled(); });
    connect(choose, &QPushButton::clicked, this, [this] {
        const auto file = QFileDialog::getOpenFileName(this, tr("Choose a local UCI engine"));
        const QFileInfo program(file);
        if (file.isEmpty()) return;
        if (!program.isFile() || !program.isExecutable()) { showStatus(tr("Select an executable engine file.")); return; }
        engines_.push_back({program.fileName(), program.absoluteFilePath(), {}, false});
        engine_->addItem(program.fileName(), program.absoluteFilePath());
        engine_->setCurrentIndex(engine_->count() - 1);
    });
    return form;
}

QWidget* TrainingDialog::exerciseTab() {
    auto* page = new QWidget(tabs_);
    auto* layout = new QVBoxLayout(page);
    auto* form = new QFormLayout;
    topics_ = new QComboBox(page);
    topics_->addItem(tr("All topics"), -1);
    for (const auto topic : {Topic::Tactics, Topic::Mate, Topic::Opening, Topic::Endgame, Topic::Review})
        topics_->addItem(topicName(topic), static_cast<int>(topic));
    form->addRow(tr("Daily study plan"), topics_);
    layout->addLayout(form);
    progress_ = textLabel({}, page);
    layout->addWidget(progress_);
    plans_ = new QListWidget(page);
    plans_->setObjectName("trainingPlan");
    layout->addWidget(plans_, 1);
    exerciseDetails_ = textLabel({}, page);
    layout->addWidget(exerciseDetails_);
    auto* row = new QHBoxLayout;
    startExercise_ = new QPushButton(tr("Start exercise"), page);
    startExercise_->setObjectName("trainingStartExercise");
    hint_ = new QPushButton(tr("Hint"), page);
    skip_ = new QPushButton(tr("Skip"), page);
    for (auto* button : {startExercise_, hint_, skip_}) row->addWidget(button);
    layout->addLayout(row);

    auto* import = new QFormLayout;
    importSide_ = new QComboBox(page);
    importSide_->setAccessibleName(tr("Opening repertoire side"));
    importSide_->addItem(tr("White"), 'w');
    importSide_->addItem(tr("Black"), 'b');
    importOpenings_ = new QPushButton(tr("Import opening PGN…"), page);
    import->addRow(importSide_, importOpenings_);
    pgnPly_ = new QSpinBox(page);
    pgnPly_->setRange(1, 2000);
    pgnPly_->setAccessibleName(tr("Half-move number"));
    pgnPly_->setToolTip(tr("Half-move number, counting from 1"));
    reviewFile_ = new QPushButton(tr("Review PGN move…"), page);
    import->addRow(pgnPly_, reviewFile_);
    layout->addLayout(import);
    reviewCurrent_ = new QPushButton(tr("Review move selected in main game"), page);
    layout->addWidget(reviewCurrent_);

    connect(topics_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(plans_, &QListWidget::currentRowChanged, this, [this] {
        const auto* item = plans_->currentItem();
        exerciseDetails_->setText(item ? item->data(Qt::UserRole + 1).toString() : QString());
        refreshEnabled();
    });
    connect(startExercise_, &QPushButton::clicked, this, &TrainingDialog::startExercise);
    connect(plans_, &QListWidget::itemDoubleClicked, this, [this] { if (startExercise_->isEnabled()) startExercise(); });
    connect(hint_, &QPushButton::clicked, this, &TrainingDialog::hint);
    connect(skip_, &QPushButton::clicked, this, [this] { finishExercise(false); });
    connect(importOpenings_, &QPushButton::clicked, this, [this] { importPgn(false); });
    connect(reviewFile_, &QPushButton::clicked, this, [this] { importPgn(true); });
    connect(reviewCurrent_, &QPushButton::clicked, this, &TrainingDialog::reviewCurrent);
    return page;
}

QWidget* TrainingDialog::practiceTab() {
    auto* page = new QWidget(tabs_);
    auto* layout = new QVBoxLayout(page);
    auto* form = new QFormLayout;
    side_ = new QComboBox(page);
    side_->addItem(tr("White"), 'w');
    side_->addItem(tr("Black"), 'b');
    form->addRow(tr("Play as"), side_);
    setup_ = new QComboBox(page);
    setup_->addItem(tr("Standard starting position"), QString::fromLatin1(game::standardStartFen.data()));
    setup_->addItem(tr("White without queen"), QString::fromLatin1(game::noWhiteQueenFen.data()));
    setup_->addItem(tr("White without queenside rook"), QString::fromLatin1(game::noWhiteQueensideRookFen.data()));
    setup_->addItem(tr("Rook and pawns vs. pawn"), QString::fromLatin1(game::rookAndPawnsFen.data()));
    setup_->addItem(tr("Custom FEN"));
    form->addRow(tr("Starting position"), setup_);
    fen_ = new QLineEdit(page);
    fen_->setAccessibleName(tr("Custom FEN"));
    fen_->setMaxLength(256);
    fen_->hide();
    form->addRow(fen_);
    level_ = new QComboBox(page);
    level_->addItem(tr("Unrestricted engine"), 0);
    level_->addItem(tr("Simulated beginner · 1200"), 1200);
    level_->addItem(tr("Simulated club player · 1600"), 1600);
    level_->addItem(tr("Simulated advanced player · 2000"), 2000);
    level_->addItem(tr("Custom Elo target"), -1);
    form->addRow(tr("Engine strength"), level_);
    elo_ = new QSpinBox(page);
    elo_->setAccessibleName(tr("Custom Elo target"));
    elo_->setRange(100, 10000);
    elo_->setValue(1600);
    elo_->hide();
    form->addRow(elo_);
    layout->addLayout(form);
    adapt_ = new QCheckBox(tr("Adjust target using recent practice"), page);
    warnings_ = new QCheckBox(tr("Show mistakes after my move"), page);
    suggestions_ = new QCheckBox(tr("Show a stronger alternative after my move"), page);
    for (auto* box : {adapt_, warnings_, suggestions_}) layout->addWidget(box);

    layout->addWidget(textLabel(tr("Simulated Elo uses the engine's supported range. It is not a FIDE rating."), page));
    startPractice_ = new QPushButton(tr("Start practice game"), page);
    startPractice_->setObjectName("trainingStartPractice");
    retryEngine_ = new QPushButton(tr("Retry engine turn"), page);
    practiceHint_ = new QPushButton(tr("Engine hint"), page);
    practiceHint_->setObjectName("trainingPracticeHint");
    layout->addWidget(startPractice_);
    auto* actions = new QHBoxLayout;
    actions->addWidget(practiceHint_);
    actions->addWidget(retryEngine_);
    layout->addLayout(actions);
    layout->addStretch();

    connect(setup_, &QComboBox::currentIndexChanged, this, [this] { fen_->setVisible(!setup_->currentData().isValid()); });
    connect(level_, &QComboBox::currentIndexChanged, this, [this] {
        elo_->setVisible(level_->currentData().toInt() == -1);
        refreshEnabled();
    });
    connect(startPractice_, &QPushButton::clicked, this, &TrainingDialog::startPractice);
    connect(retryEngine_, &QPushButton::clicked, this, &TrainingDialog::engineTurn);
    connect(practiceHint_, &QPushButton::clicked, this, &TrainingDialog::hint);
    return page;
}

QWidget* TrainingDialog::profileTab() {
    auto* page = new QWidget(tabs_);
    auto* layout = new QVBoxLayout(page);
    auto* form = new QFormLayout;
    name_ = new QLineEdit(page);
    name_->setMaxLength(80);
    goal_ = new QSpinBox(page);
    goal_->setRange(1, 50);
    seconds_ = new QSpinBox(page);
    seconds_->setRange(5, 600);
    form->addRow(tr("Local profile name"), name_);
    form->addRow(tr("Daily exercise goal"), goal_);
    form->addRow(tr("Target time per answer (seconds)"), seconds_);
    layout->addLayout(form);
    saveSettings_ = new QPushButton(tr("Save profile settings"), page);
    layout->addWidget(saveSettings_);
    profileMetrics_ = textLabel({}, page);
    layout->addWidget(profileMetrics_);
    layout->addWidget(new QLabel(tr("Recent attempts"), page));
    history_ = new QListWidget(page);
    layout->addWidget(history_, 1);
    connect(saveSettings_, &QPushButton::clicked, this, [this] {
        const auto name = name_->text().trimmed();
        if (name.isEmpty()) { showStatus(tr("Enter a profile name.")); return; }
        profile_->name = name;
        profile_->dailyGoal = static_cast<unsigned>(goal_->value());
        profile_->targetSeconds = static_cast<unsigned>(seconds_->value());
        persist(tr("Profile settings saved."));
    });
    return page;
}

void TrainingDialog::refresh() {
    if (!profile_) return;
    auto all = exercises_;
    all.insert(all.end(), profile_->library.begin(), profile_->library.end());
    const auto now = QDateTime::currentDateTime();
    const auto today = now.date();
    const auto done = static_cast<unsigned>(std::ranges::count_if(profile_->history, [&](const auto& a) {
        return a.topic != Topic::Practice && QDateTime::fromSecsSinceEpoch(a.completedUtc).date() == today;
    }));
    const auto selected = topics_->currentData().toInt();
    const auto topic = selected < 0 ? std::nullopt : std::optional(static_cast<Topic>(selected));
    const auto remaining = done < profile_->dailyGoal ? profile_->dailyGoal - done : 0;
    const auto due = studyPlan(all, profile_->history, topic, now.toSecsSinceEpoch(), all.size(),
                               remaining, today.startOfDay().toSecsSinceEpoch());
    progress_->setText(tr("Today: %1 / %2 exercises · %3 available")
        .arg(done).arg(profile_->dailyGoal).arg(due.size()));
    const auto selectedId = plans_->currentItem() ? plans_->currentItem()->data(Qt::UserRole).toString() : QString();
    plans_->clear();
    int selectedRow = 0;
    for (const auto& id : due) {
        const auto match = std::ranges::find(all, id, &Exercise::id);
        if (match == all.end()) continue;
        const auto title = label(match->title.c_str());
        const auto recommended = plans_->count() < static_cast<int>(remaining);
        auto* item = new QListWidgetItem(recommended ? tr("%1 · %2 (plan)").arg(title, topicName(match->topic))
                                                      : tr("%1 · %2").arg(title, topicName(match->topic)), plans_);
        item->setData(Qt::UserRole, QString::fromStdString(id));
        item->setData(Qt::UserRole + 1, match->source.empty() ? tr("Difficulty %1 / 5").arg(match->difficulty)
            : tr("Difficulty %1 / 5 · %2").arg(match->difficulty).arg(QString::fromStdString(match->source)));
        if (item->data(Qt::UserRole).toString() == selectedId) selectedRow = plans_->count() - 1;
    }
    plans_->setCurrentRow(plans_->count() ? selectedRow : -1);
    QStringList metrics;
    for (const auto phase : {Phase::Opening, Phase::Middlegame, Phase::Endgame}) {
        const auto s = summarize(profile_->history, phase);
        metrics << tr("%1: %2 correct / %3 attempts · %4 over time · %5 s avg.")
            .arg(phaseName(phase)).arg(s.correct).arg(s.total).arg(s.overtime).arg(s.averageSeconds, 0, 'f', 1);
    }
    profileMetrics_->setText(metrics.join(u'\n'));
    history_->clear();
    for (auto it = profile_->history.rbegin(); it != profile_->history.rend() && history_->count() < 60; ++it) {
        const auto stamp = QDateTime::fromSecsSinceEpoch(it->completedUtc);
        const auto outcome = !it->correct ? tr("Needs review") : it->usedHint ? tr("With hint") : tr("Correct");
        history_->addItem(tr("%1 · %2 · %3 · %4 s").arg(QLocale().toString(stamp, QLocale::ShortFormat),
            topicName(it->topic), outcome).arg(it->durationMs / 1000.0, 0, 'f', 1));
    }
    refreshEnabled();
}

bool playable(const Board& board, char side) {
    return board.game().status().outcome == game::Outcome::Ongoing && board.currentPosition().sideToMove() == side;
}

void TrainingDialog::refreshEnabled() {
    if (!status_) return;
    const bool ready = profile_ && !busy_ && !unsaved_;
    const bool engineAvailable = selectedEngine().has_value();
    const bool human = practice_ && playable(*board_, practice_->side);
    board_->setEnabled(ready && (exercise_.has_value() || human));
    startExercise_->setEnabled(ready && plans_->currentItem() && !exercise_);
    hint_->setEnabled(ready && exercise_.has_value());
    skip_->setEnabled(ready && exercise_.has_value());
    importOpenings_->setEnabled(ready);
    reviewCurrent_->setEnabled(ready && engineAvailable && currentMove_.has_value());
    reviewFile_->setEnabled(ready && engineAvailable);
    startPractice_->setEnabled(ready && engineAvailable && !exercise_);
    retryEngine_->setEnabled(ready && practice_ && (practice_->played.has_value() ||
        (!human && board_->game().status().outcome == game::Outcome::Ongoing)));
    practiceHint_->setEnabled(ready && human);
    adapt_->setEnabled(level_->currentData().toInt() != 0);
    saveSettings_->setEnabled(ready);
    retrySave_->setVisible(unsaved_);
    retrySave_->setEnabled(!busy_);
    cancelJob_->setVisible(busy_ && !saving_ && profile_.has_value());
    cancelJob_->setEnabled(stop_ && !stop_->load());
}

void TrainingDialog::showStatus(const QString& text) {
    status_->setText(text);
}

template<class Work, class Receive>
void TrainingDialog::run(const QString& status, Work work, Receive receive, bool saving) {
    using Result = std::invoke_result_t<Work, const std::atomic_bool&>;
    auto* watcher = new QFutureWatcher<Result>(this);
    stop_ = std::make_shared<std::atomic_bool>(false);
    busy_ = true;
    saving_ = saving;
    showStatus(status);
    refreshEnabled();
    connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher, receive] {
        busy_ = false;
        saving_ = false;
        if (stop_->load()) showStatus(tr("Operation cancelled."));
        else receive(watcher->result());
        refreshEnabled();
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([work, stop = stop_] { return work(*stop); }));
}

void TrainingDialog::setPosition(const chess::Position& position, char side) {
    QScopedValueRollback guard(changingBoard_, true);
    if (const auto flip = side == 'b'; flip != flipped_) { board_->flip(); flipped_ = flip; }
    board_->loadPosition(position);
    clock_.start();
}

void TrainingDialog::startExercise() {
    const auto id = plans_->currentItem()->data(Qt::UserRole).toString().toStdString();
    const auto fromLibrary = std::ranges::find(profile_->library, id, &Exercise::id);
    const auto builtIn = std::ranges::find(exercises_, id, &Exercise::id);
    if (fromLibrary == profile_->library.end() && builtIn == exercises_.end()) return;
    exercise_ = fromLibrary != profile_->library.end() ? *fromLibrary : *builtIn;
    practice_.reset();
    missed_ = usedHint_ = false;
    mateLeft_ = exercise_->mateMoves;
    setPosition(exercise_->position, exercise_->position.sideToMove());
    showStatus(label(exercise_->title.c_str()));
    refreshEnabled();
    board_->setFocus();
}

void TrainingDialog::boardChanged() {
    if (changingBoard_ || busy_ || !profile_ || unsaved_) return;
    const auto move = board_->game().lastMove();
    if (!move) return;
    if (exercise_) {
        const auto parent = board_->game().parentNodeId();
        if (!parent) return;
        const auto before = board_->game().positionAt(*parent);
        if (!before) return;
        const auto answers = mateLeft_ ? matingMoves(*before, mateLeft_) : exercise_->answers;
        if (std::ranges::find(answers, *move) == answers.end()) {
            missed_ = true;
            QScopedValueRollback guard(changingBoard_, true);
            board_->loadPosition(*before);
            showStatus(tr("This move does not complete the task. Try again."));
            return;
        }
        if (mateLeft_ > 1 && board_->game().status().outcome == game::Outcome::Ongoing) {
            --mateLeft_;
            if (const auto reply = mateDefense(board_->currentPosition(), mateLeft_)) {
                QScopedValueRollback guard(changingBoard_, true);
                const auto san = displayMove(board_->currentPosition(), *reply);
                if (board_->playMove(*reply)) {
                    showStatus(tr("Defence played: %1. Finish the mate.").arg(san));
                    return;
                }
            }
        }
        finishExercise(true);
    } else if (practice_ && humanPosition_ && !practice_->played &&
               board_->currentPosition().sideToMove() != practice_->side) {
        practice_->played = PlayedMove{*humanPosition_, *move, static_cast<unsigned>(board_->game().currentIndex() - 1)};
        practice_->durationMs = elapsedMs();
        engineTurn();
    }
}

unsigned TrainingDialog::elapsedMs() const {
    return static_cast<unsigned>(std::clamp<qint64>(clock_.elapsed(), 0, 3600000));
}

void TrainingDialog::finishExercise(bool correct) {
    const auto ms = elapsedMs();
    const auto threshold = profile_->targetSeconds * 1000;
    Attempt attempt{exercise_->id, exercise_->topic, exercise_->phase, correct && !missed_, usedHint_,
                    ms > threshold, QDateTime::currentSecsSinceEpoch(), ms};
    exercise_.reset();
    record(std::move(attempt), correct ? (missed_ ? tr("Solved after a retry. Scheduled for review.")
                                                : tr("Exercise solved.")) : tr("Exercise skipped. Scheduled for review."));
}

void TrainingDialog::hint() {
    if (exercise_) {
        const auto& position = board_->currentPosition();
        const auto moves = mateLeft_ ? matingMoves(position, mateLeft_) : exercise_->answers;
        QStringList san;
        for (const auto& move : moves) san << displayMove(position, move);
        usedHint_ = true;
        showStatus(tr("Accepted continuations: %1").arg(san.join(QStringLiteral(", "))));
    } else if (practice_ && playable(*board_, practice_->side)) {
        const auto position = board_->currentPosition();
        run(tr("Finding a hint…"), [position, engine = practice_->engine](const auto& stop) {
            return analyzeForTraining(engine, position, stop);
        }, [this, position](const auto& result) {
            if (!result || !result->best) {
                showStatus(result ? tr("No hint is available.") : tr("Engine: %1").arg(explanation(result.error())));
                return;
            }
            usedHint_ = true;
            showStatus(tr("Engine suggests %1.").arg(displayMove(position, *result->best)));
        });
    }
}

std::optional<engine::EngineProfile> TrainingDialog::selectedEngine() const {
    const auto index = engine_->currentIndex();
    return index >= 0 && index < engines_.size() ? std::optional(engines_[index]) : std::nullopt;
}

void TrainingDialog::importEpd(const QString& path) {
    if (loadingProfile_) {
        pendingEpd_ = path;
        return;
    }
    if (!profile_ || busy_ || unsaved_) {
        showStatus(tr("Finish the current training operation before importing positions."));
        return;
    }
    run(tr("Reading EPD positions…"), [path](const auto& stop) -> std::expected<std::vector<Exercise>, QString> {
        QFile file(path);
        if (!QFileInfo(file).isFile() || !file.open(QIODevice::ReadOnly))
            return std::unexpected(tr("The EPD file could not be opened."));
        const auto data = file.read(static_cast<qint64>(notation::epdMaxBytes + 1));
        if (file.error() != QFileDevice::NoError) return std::unexpected(file.errorString());
        auto records = notation::parseEpd(data.toStdString());
        if (!records) return std::unexpected(tr("The EPD file contains an invalid entry (line %1).").arg(records.error().line));
        std::vector<Exercise> result;
        for (auto& record : *records) {
            if (stop.load()) break;
            if (record.bestMoves.empty()) continue;
            const auto title = QString::fromStdString(record.id.value_or("")).trimmed();
            const auto phase = classifyPhase(record.position);
            Exercise exercise{{}, Topic::Tactics, phase, 2, std::move(record.position),
                              std::move(record.bestMoves), 0,
                              (title.isEmpty() ? label("Tactics") : title).toStdString(),
                              QFileInfo(path).fileName().toStdString()};
            if (validExercise(exercise)) result.push_back(std::move(exercise));
        }
        return result;
    }, [this](const auto& result) {
        if (result) addExercises(*result);
        else showStatus(result.error());
    });
}

void TrainingDialog::importPgn(bool review) {
    const auto path = QFileDialog::getOpenFileName(this, tr("Choose a local PGN file"), {},
                                                   tr("Chess games (*.pgn);;All files (*)"));
    if (path.isEmpty()) return;
    const auto engine = selectedEngine();
    const auto side = static_cast<char>(importSide_->currentData().toInt());
    const auto ply = static_cast<unsigned>(pgnPly_->value());
    run(tr("Reading PGN…"), [path, review, engine, side, ply](const auto& stop)
        -> std::expected<std::vector<Exercise>, QString> {
        const auto parsed = loadTrainingPgn(path);
        if (!parsed) return std::unexpected(parsed.error());
        if (!review) {
            auto result = openingExercises(*parsed, side);
            for (auto& exercise : result) exercise.source = "PGN";
            return result;
        }
        if (!engine || ply > parsed->mainline.plies.size())
            return std::unexpected(QStringLiteral("The requested half-move is not in this PGN"));
        auto position = parsed->initialPosition;
        for (unsigned i = 0; i + 1 < ply; ++i) {
            if (stop.load()) return std::vector<Exercise>{};
            const auto next = position.played(parsed->mainline.plies[i].move);
            if (!next) return std::unexpected(QStringLiteral("The recorded move is illegal"));
            position = *next;
        }
        const auto entry = reviewGameMove(*engine, position, parsed->mainline.plies[ply - 1].move, ply - 1, stop);
        if (!entry) return std::unexpected(entry.error());
        return std::vector{*entry};
    }, [this](const auto& result) {
        if (result) addExercises(*result);
        else showStatus(tr("Could not import an exercise. %1").arg(explanation(result.error())));
    });
}

void TrainingDialog::reviewCurrent() {
    const auto engine = selectedEngine();
    if (!engine || !currentMove_) return;
    run(tr("Checking alternatives with the engine…"), [engine = *engine, played = *currentMove_](const auto& stop) {
        return reviewGameMove(engine, played.before, played.move, played.ply, stop);
    }, [this](const auto& result) {
        if (result) addExercises({*result});
        else showStatus(tr("Could not create an exercise. %1").arg(explanation(result.error())));
    });
}

void TrainingDialog::addExercises(std::vector<Exercise> added) {
    unsigned count = 0;
    for (auto& exercise : added) {
        if (profile_->library.size() >= trainingLibraryLimit) break;
        exercise.id = exerciseId(exercise);
        if (std::ranges::find(profile_->library, exercise.id, &Exercise::id) != profile_->library.end()) continue;
        profile_->library.push_back(std::move(exercise));
        ++count;
    }
    if (count) persist(tr("Added %1 exercises to the local study plan.").arg(count));
    else showStatus(profile_->library.size() >= trainingLibraryLimit ? tr("The training library is full.")
                                                                    : tr("No new exercises to add."));
}

void TrainingDialog::startPractice() {
    const auto engine = selectedEngine();
    if (!engine) return;
    const auto fen = setup_->currentData().isValid() ? setup_->currentData().toString() : fen_->text().trimmed();
    const auto position = chess::Position::fromValidatedFen(fen.toStdString());
    if (!position || game::Game(*position).status().outcome != game::Outcome::Ongoing) {
        showStatus(tr("Enter a valid, playable standard-chess FEN."));
        return;
    }
    const auto level = level_->currentData().toInt();
    const auto target = level == -1 ? elo_->value() : level;
    const auto side = static_cast<char>(side_->currentData().toInt());
    practice_ = Practice{*engine, side, target ? std::optional(target) : std::nullopt,
                         adapt_->isChecked(), warnings_->isChecked(), suggestions_->isChecked(), {}, 0};
    setPosition(*position, side);
    usedHint_ = false;
    humanPosition_.reset();
    if (playable(*board_, side)) {
        humanPosition_ = *position;
        showStatus(tr("Your turn. The engine strength is checked on its first turn."));
        refreshEnabled();
        board_->setFocus();
    } else {
        engineTurn();
    }
}

void TrainingDialog::engineTurn() {
    if (!practice_ || busy_) return;
    const auto position = board_->currentPosition();
    const auto before = practice_->played ? std::optional(practice_->played->before) : std::nullopt;
    auto target = practice_->elo;
    if (target && practice_->adaptive) *target = adaptiveElo(*target, profile_->history);
    const bool terminal = board_->game().status().outcome != game::Outcome::Ongoing;
    run(tr("Engine is thinking…"), [position, before, target, terminal, engine = practice_->engine](const auto& stop) {
        return practiceTurn(engine, position, before, target, stop, terminal);
    }, [this](const auto& result) {
        if (result) completeTurn(*result);
        else showStatus(tr("Engine: %1").arg(explanation(result.error())));
    });
}

void TrainingDialog::completeTurn(const PracticeAnswer& result) {
    QStringList feedback;
    std::optional<Attempt> attempt;
    if (const auto& played = practice_->played) {
        const auto quality = result.quality;
        const bool poor = quality == analysis::MoveQuality::Mistake || quality == analysis::MoveQuality::Blunder;
        if (practice_->warnings && poor)
            feedback << (quality == analysis::MoveQuality::Blunder ? tr("The last move was a blunder.")
                                                                   : tr("The last move was a mistake."));
        if (practice_->suggestions && (poor || quality == analysis::MoveQuality::Inaccuracy) &&
            result.suggestion && *result.suggestion != played->move)
            feedback << tr("Consider %1.").arg(displayMove(played->before, *result.suggestion));
        if (quality == analysis::MoveQuality::Unknown && (practice_->warnings || practice_->suggestions))
            feedback << tr("The engine returned no comparable exact evaluation.");
        if (quality != analysis::MoveQuality::Unknown) {
            const auto ms = practice_->durationMs;
            attempt = Attempt{"engine-practice", Topic::Practice, classifyPhase(played->before, played->ply),
                !poor, usedHint_, ms > profile_->targetSeconds * 1000, QDateTime::currentSecsSinceEpoch(), ms};
        }
    }
    if (result.response.best) {
        QScopedValueRollback guard(changingBoard_, true);
        const auto san = displayMove(board_->currentPosition(), *result.response.best);
        if (board_->playMove(*result.response.best)) feedback << tr("%1 played %2.").arg(result.response.engine, san);
    }
    if (result.response.appliedElo) feedback << tr("Applied UCI Elo: %1.").arg(*result.response.appliedElo);
    const auto yourTurn = playable(*board_, practice_->side);
    if (yourTurn) humanPosition_ = board_->currentPosition();
    else humanPosition_.reset();
    const auto outcome = board_->game().status().outcome;
    if (yourTurn) feedback << tr("Your turn.");
    else if (outcome == game::Outcome::Checkmate)
        feedback << (board_->currentPosition().sideToMove() == practice_->side
            ? tr("Checkmate. The engine wins.") : tr("Checkmate. You win."));
    else if (outcome != game::Outcome::Ongoing) feedback << tr("Practice game drawn.");
    practice_->played.reset();
    usedHint_ = false;
    if (attempt) {
        clock_.invalidate();
        record(*attempt, feedback.join(u' '));
    }
    else { showStatus(feedback.join(u' ')); clock_.start(); }
}

void TrainingDialog::record(Attempt attempt, const QString& status) {
    profile_->history.push_back(std::move(attempt));
    persist(status);
}

void TrainingDialog::persist(const QString& status) {
    unsaved_ = true;
    run(tr("Saving local training progress…"), [path = profilePath_, profile = *profile_](const auto&) {
        return saveProfile(path, profile);
    }, [this, status](const auto& result) {
        if (result) {
            profile_ = *result;
            unsaved_ = false;
            refresh();
            showStatus(status);
            if (practice_ && humanPosition_ && !practice_->played && !clock_.isValid()) clock_.start();
        } else {
            showStatus(tr("Training progress could not be saved. %1").arg(explanation(result.error())));
        }
    }, true);
}

} // namespace zelyrachess::ui
