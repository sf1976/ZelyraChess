#pragma once

#include "learning/book_authoring_and_catalog.h"
#include "learning/book_library.h"
#include "learning/book_reader_store.h"
#include "learning/exam_and_diploma.h"
#include "ui/learning/book_editor_dialog.h"
#include "ui/learning/book_reader_dialog.h"
#include "ui/board/board.h"
#include <QCryptographicHash>
#include <QEventLoop>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include "learning/historical_lessons.h"
#include "learning/learner_profile.h"
#include "learning/learning_model.h"
#include "learning/tactics_library.h"
#include "ui/widgets/dialog_window.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <functional>
#include <vector>

namespace zelyrachess::ui {

// 1.5.1–1.5.7 & 1.5.10: Offline, keyboard-navigable, screenreader-accessible
// Learning Center with multi-learner profiles, courses/training modules,
// indexed Lichess tactics library, and interactive historical teaching games.
class LearningCenterDialog final : public QDialog {
public:
    LearningCenterDialog(std::vector<learning::LearningCourse> courses,
                         learning::LearningProgressStore& store,
                         std::function<void(const QString& fen)> onLoadPosition = {},
                         QWidget* parent = nullptr,
                         learning::LearnerProfileStore* profileStore = nullptr,
                         QString progressBaseDir = {},
                         learning::IndexedTacticsLibrary* tacticsLibrary = nullptr,
                         learning::HistoricalLessonNoteStore* historicalNotes = nullptr,
                         std::function<void(const learning::HistoricalGameLesson&, int plyIndex)> onLoadHistoricalGame = {},
                         bool german = true,
                         learning::ExamHistoryStore* examHistory = nullptr,
                         learning::LocalBookLibrary* bookLibrary = nullptr,
                         learning::BookReaderStore* bookReaderStore = nullptr)
        : QDialog(parent), courses_(std::move(courses)), store_(store),
          onLoadPosition_(std::move(onLoadPosition)),
          profileStore_(profileStore), progressBaseDir_(std::move(progressBaseDir)),
          tacticsLibrary_(tacticsLibrary), historicalNotes_(historicalNotes),
          onLoadHistoricalGame_(std::move(onLoadHistoricalGame)), german_(german),
          examHistory_(examHistory), bookLibrary_(bookLibrary), bookReaderStore_(bookReaderStore) {
        enableDialogMaximizing(*this);
        setWindowModality(Qt::NonModal);
        setWindowFlag(Qt::Window, true);
        setObjectName(QStringLiteral("learningCenterDialog"));
        setWindowTitle(QObject::tr("Learning center"));
        setAccessibleName(QObject::tr("ZelyraChess Learning Center"));
        setAccessibleDescription(QObject::tr("Offline chess courses, learning paths, tactics library, historical teaching games, learner profiles, and interactive exercises."));
        resize(1180, 780);

        if (!progressBaseDir_.isEmpty()) {
            historicalLibrary_ = std::make_unique<learning::HistoricalLessonLibrary>(
                progressBaseDir_ + QStringLiteral("/historical_lessons.json"));
            (void)historicalLibrary_->load();
            examQuestionBank_ = std::make_unique<learning::ExamQuestionBankStore>(
                progressBaseDir_ + QStringLiteral("/exam_question_bank.json"));
            (void)examQuestionBank_->load();
        }

        auto* root = new QVBoxLayout(this);

        // 1.5.3: Multi-learner profile bar
        if (profileStore_) {
            auto* profileBar = new QHBoxLayout();
            auto* profileLbl = new QLabel(QObject::tr("Learner:"), this);
            profileCombo_ = new QComboBox(this);
            profileCombo_->setObjectName(QStringLiteral("learningProfileCombo"));
            profileCombo_->setAccessibleName(QObject::tr("Active learner profile"));
            profileLbl->setBuddy(profileCombo_);

            addProfileBtn_ = new QPushButton(QObject::tr("New learner…"), this);
            addProfileBtn_->setObjectName(QStringLiteral("learningAddProfileButton"));
            addProfileBtn_->setAccessibleName(QObject::tr("Create a new local learner profile"));

            placementBtn_ = new QPushButton(QObject::tr("Placement…"), this);
            placementBtn_->setObjectName(QStringLiteral("learningPlacementButton"));
            placementBtn_->setAccessibleName(QObject::tr("Set or update learner placement level"));

            goalsBtn_ = new QPushButton(QObject::tr("Goals…"), this);
            goalsBtn_->setObjectName(QStringLiteral("learningGoalsButton"));
            goalsBtn_->setAccessibleName(QObject::tr("Configure optional daily and weekly learning goals"));

            profileBar->addWidget(profileLbl);
            profileBar->addWidget(profileCombo_, 1);
            profileBar->addWidget(addProfileBtn_);
            profileBar->addWidget(placementBtn_);
            profileBar->addWidget(goalsBtn_);
            root->addLayout(profileBar);

            profileSummaryLabel_ = new QLabel(this);
            profileSummaryLabel_->setObjectName(QStringLiteral("learningProfileSummaryLabel"));
            profileSummaryLabel_->setAccessibleName(QObject::tr("Learner level, goals, weak topics, and difficulty log"));
            profileSummaryLabel_->setWordWrap(true);
            root->addWidget(profileSummaryLabel_);

            QObject::connect(profileCombo_, &QComboBox::currentIndexChanged, this, [this](int index) {
                if (updatingProfileUi_ || index < 0 || !profileStore_) return;
                const auto id = profileCombo_->itemData(index).toString();
                if (id.isEmpty()) return;
                if (profileStore_->setActiveProfile(id)) {
                    if (!progressBaseDir_.isEmpty()) {
                        store_.setFilePath(profileStore_->progressFilePathFor(id, progressBaseDir_));
                        (void)store_.load();
                    }
                    rebuildTree();
                    refreshProfileSummary();
                    selectNextRecommended();
                }
            });
            QObject::connect(addProfileBtn_, &QPushButton::clicked, this, [this] { createNewProfile(); });
            QObject::connect(placementBtn_, &QPushButton::clicked, this, [this] { runPlacementDialog(); });
            QObject::connect(goalsBtn_, &QPushButton::clicked, this, [this] { runGoalsDialog(); });
        }

        tabs_ = new QTabWidget(this);
        tabs_->setObjectName(QStringLiteral("learningCenterTabs"));
        tabs_->setAccessibleName(QObject::tr("Learning center sections"));
        root->addWidget(tabs_, 1);

        // ===== TAB 1: Courses & Training Modules (1.5.1, 1.5.2, 1.5.5, 1.5.6) =====
        auto* coursesTab = new QWidget(tabs_);
        auto* coursesLayout = new QVBoxLayout(coursesTab);

        auto* topBar = new QHBoxLayout();
        progressBar_ = new QProgressBar(coursesTab);
        progressBar_->setObjectName(QStringLiteral("learningProgressBar"));
        progressBar_->setAccessibleName(QObject::tr("Course completion progress"));
        topBar->addWidget(progressBar_, 1);

        streakLabel_ = new QLabel(coursesTab);
        streakLabel_->setObjectName(QStringLiteral("learningStreakLabel"));
        streakLabel_->setAccessibleName(QObject::tr("Learning XP, streak, and rank"));
        topBar->addWidget(streakLabel_);

        nextBtn_ = new QPushButton(QObject::tr("Next lesson"), coursesTab);
        nextBtn_->setObjectName(QStringLiteral("learningNextLessonButton"));
        nextBtn_->setAccessibleName(QObject::tr("Jump to next recommended or due review lesson"));
        topBar->addWidget(nextBtn_);
        coursesLayout->addLayout(topBar);

        auto* splitter = new QSplitter(Qt::Horizontal, coursesTab);
        tree_ = new QTreeWidget(splitter);
        tree_->setObjectName(QStringLiteral("learningCourseTree"));
        tree_->setAccessibleName(QObject::tr("Course and lesson navigation"));
        tree_->setHeaderLabels({QObject::tr("Course / Lesson"), QObject::tr("Status")});
        tree_->setMinimumWidth(300);
        tree_->setColumnWidth(0, 230);

        auto* detailPane = new QWidget(splitter);
        auto* detailLayout = new QVBoxLayout(detailPane);
        detailLayout->setContentsMargins(6, 4, 6, 4);
        detailLayout->setSpacing(6);

        lessonTitle_ = new QLabel(detailPane);
        lessonTitle_->setObjectName(QStringLiteral("learningLessonTitle"));
        lessonTitle_->setAccessibleName(QObject::tr("Current lesson title"));
        auto titleFont = lessonTitle_->font();
        titleFont.setBold(true);
        titleFont.setPointSize(titleFont.pointSize() + 2);
        lessonTitle_->setFont(titleFont);
        detailLayout->addWidget(lessonTitle_);

        metaLabel_ = new QLabel(detailPane);
        metaLabel_->setObjectName(QStringLiteral("learningMetaLabel"));
        metaLabel_->setAccessibleName(QObject::tr("Exercise topic and difficulty"));
        metaLabel_->setWordWrap(true);
        detailLayout->addWidget(metaLabel_);

        objectiveLabel_ = new QLabel(detailPane);
        objectiveLabel_->setWordWrap(true);
        objectiveLabel_->setAccessibleName(QObject::tr("Lesson learning objective"));
        detailLayout->addWidget(objectiveLabel_);

        fenLabel_ = new QLabel(detailPane);
        fenLabel_->setObjectName(QStringLiteral("learningFenLabel"));
        fenLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        fenLabel_->setWordWrap(true);
        fenLabel_->setAccessibleName(QObject::tr("Exercise position FEN"));
        auto fenFont = fenLabel_->font();
        fenFont.setPointSize(std::max(8, fenFont.pointSize() - 1));
        fenLabel_->setFont(fenFont);
        detailLayout->addWidget(fenLabel_);

        // Embedded live interactive chessboard — expands to fill the available vertical and horizontal space.
        exerciseBoard_ = new Board(detailPane);
        exerciseBoard_->setObjectName(QStringLiteral("learningExerciseBoard"));
        exerciseBoard_->setMinimumSize(340, 340);
        exerciseBoard_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        exerciseBoard_->setMoveRequestHandler([this](zelyrachess::chess::Move m) -> bool {
            const auto* ex = currentExercise();
            if (!ex) return false;
            const auto pos = exerciseBoard_->currentPosition();
            if (const auto uciOpt = zelyrachess::notation::formatUci(pos, m)) {
                answerEdit_->setText(QString::fromStdString(*uciOpt));
                checkCurrentAnswer();
                return ex->checkAnswerUci(QString::fromStdString(*uciOpt));
            }
            return false;
        });
        detailLayout->addWidget(exerciseBoard_, 1);

        feedbackLabel_ = new QLabel(detailPane);
        feedbackLabel_->setObjectName(QStringLiteral("learningFeedbackLabel"));
        feedbackLabel_->setAccessibleName(QObject::tr("Exercise feedback and explanation"));
        feedbackLabel_->setWordWrap(true);
        detailLayout->addWidget(feedbackLabel_);

        attributionLabel_ = new QLabel(detailPane);
        attributionLabel_->setObjectName(QStringLiteral("learningAttributionLabel"));
        attributionLabel_->setAccessibleName(QObject::tr("Exercise source, license, and version"));
        attributionLabel_->setWordWrap(true);
        auto attrFont = attributionLabel_->font();
        attrFont.setPointSize(std::max(8, attrFont.pointSize() - 1));
        attributionLabel_->setFont(attrFont);
        detailLayout->addWidget(attributionLabel_);

        // Answer & action bar pinned at the very bottom so the chessboard gets maximum vertical room.
        auto* answerRow = new QHBoxLayout();
        answerEdit_ = new QLineEdit(detailPane);
        answerEdit_->setObjectName(QStringLiteral("learningAnswerEdit"));
        answerEdit_->setAccessibleName(QObject::tr("Enter move or exercise answer"));
        answerEdit_->setPlaceholderText(QObject::tr("Play directly on the board or enter UCI/SAN move (e.g. d1d8, O-O)"));
        checkBtn_ = new QPushButton(QObject::tr("Check answer"), detailPane);
        checkBtn_->setObjectName(QStringLiteral("learningCheckButton"));
        checkBtn_->setAccessibleName(QObject::tr("Verify entered answer against chess core"));
        hintBtn_ = new QPushButton(QObject::tr("Hint"), detailPane);
        hintBtn_->setObjectName(QStringLiteral("learningHintButton"));
        hintBtn_->setAccessibleName(QObject::tr("Show a helpful hint for the current exercise"));
        showSolutionBtn_ = new QPushButton(QObject::tr("Show solution"), detailPane);
        showSolutionBtn_->setObjectName(QStringLiteral("learningShowSolutionButton"));
        showSolutionBtn_->setAccessibleName(QObject::tr("Play the solution move on the board and show explanation"));
        loadBoardBtn_ = new QPushButton(QObject::tr("Load on board"), detailPane);
        loadBoardBtn_->setObjectName(QStringLiteral("learningLoadBoardButton"));
        loadBoardBtn_->setAccessibleName(QObject::tr("Load exercise position onto the main board"));
        answerRow->addWidget(answerEdit_, 1);
        answerRow->addWidget(checkBtn_);
        answerRow->addWidget(hintBtn_);
        answerRow->addWidget(showSolutionBtn_);
        answerRow->addWidget(loadBoardBtn_);
        detailLayout->addLayout(answerRow);

        splitter->addWidget(tree_);
        splitter->addWidget(detailPane);
        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 3);
        coursesLayout->addWidget(splitter, 1);
        tabs_->addTab(coursesTab, QObject::tr("Courses & Training"));

        // ===== TAB 2: Indexed Tactics Library (Lichess CSV Import, 1.5.4) =====
        if (tacticsLibrary_) {
            buildTacticsTab();
        }

        // ===== TAB 3: Historical Teaching Games (1.5.7) =====
        buildHistoricalTab();

        // ===== TAB 4: Versioned Exams & ZelyraChess Diploma Tiers (1.5.8 & 1.5.9) =====
        if (examHistory_) {
            buildExamsAndDiplomasTab();
        }

        // ===== TAB 5: Local Chess Book Library & Importer (1.5.1.0, 1.5.1.8, 1.5.1.9) =====
        if (bookLibrary_) {
            buildBookLibraryTab();
        }

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
        root->addWidget(buttons);

        QObject::connect(tree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* current) {
            onTreeSelectionChanged(current);
        });
        QObject::connect(checkBtn_, &QPushButton::clicked, this, [this] { checkCurrentAnswer(); });
        QObject::connect(answerEdit_, &QLineEdit::returnPressed, this, [this] { checkCurrentAnswer(); });
        QObject::connect(hintBtn_, &QPushButton::clicked, this, [this] { showCurrentHint(); });
        QObject::connect(showSolutionBtn_, &QPushButton::clicked, this, [this] { playSolutionOnBoard(); });
        QObject::connect(nextBtn_, &QPushButton::clicked, this, [this] { selectNextRecommended(); });
        QObject::connect(loadBoardBtn_, &QPushButton::clicked, this, [this] {
            if (const auto* ex = currentExercise(); ex && onLoadPosition_) {
                onLoadPosition_(ex->fen);
            }
        });

        rebuildProfileCombo();
        refreshProfileSummary();
        refreshStreakBanner();
        rebuildTree();
        selectNextRecommended();
    }

private:
    void buildTacticsTab() {
        auto* tab = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(tab);

        auto* filterBar = new QHBoxLayout();
        tacticsImportBtn_ = new QPushButton(QObject::tr("Import Lichess CSV…"), tab);
        tacticsImportBtn_->setObjectName(QStringLiteral("tacticsImportCsvButton"));
        tacticsThemeCombo_ = new QComboBox(tab);
        tacticsThemeCombo_->setObjectName(QStringLiteral("tacticsThemeFilterCombo"));
        tacticsPhaseCombo_ = new QComboBox(tab);
        tacticsPhaseCombo_->setObjectName(QStringLiteral("tacticsPhaseFilterCombo"));
        tacticsPhaseCombo_->addItem(QObject::tr("All phases"), QString());
        tacticsPhaseCombo_->addItem(QObject::tr("Opening"), QStringLiteral("opening"));
        tacticsPhaseCombo_->addItem(QObject::tr("Middlegame"), QStringLiteral("middlegame"));
        tacticsPhaseCombo_->addItem(QObject::tr("Endgame"), QStringLiteral("endgame"));
        tacticsMinRating_ = new QSpinBox(tab);
        tacticsMinRating_->setRange(0, 3500);
        tacticsMinRating_->setValue(600);
        tacticsMinRating_->setPrefix(QObject::tr("Min: "));
        tacticsMaxRating_ = new QSpinBox(tab);
        tacticsMaxRating_->setRange(0, 4000);
        tacticsMaxRating_->setValue(2600);
        tacticsMaxRating_->setPrefix(QObject::tr("Max: "));
        auto* applyBtn = new QPushButton(QObject::tr("Filter"), tab);
        auto* tacDownloadBtn = new QPushButton(QObject::tr("Download packs from zelyra.eu…"), tab);
        tacDownloadBtn->setObjectName(QStringLiteral("tacticsDownloadCatalogButton"));

        filterBar->addWidget(tacticsImportBtn_);
        filterBar->addWidget(tacDownloadBtn);
        filterBar->addWidget(tacticsThemeCombo_, 1);
        filterBar->addWidget(tacticsPhaseCombo_);
        filterBar->addWidget(tacticsMinRating_);
        filterBar->addWidget(tacticsMaxRating_);
        filterBar->addWidget(applyBtn);
        layout->addLayout(filterBar);

        tacticsStatusLabel_ = new QLabel(tab);
        tacticsStatusLabel_->setObjectName(QStringLiteral("tacticsStatusLabel"));
        tacticsStatusLabel_->setWordWrap(true);
        layout->addWidget(tacticsStatusLabel_);

        tacticsList_ = new QListWidget(tab);
        tacticsList_->setObjectName(QStringLiteral("tacticsPuzzleList"));
        layout->addWidget(tacticsList_, 1);

        auto* actionRow = new QHBoxLayout();
        auto* loadTacticBtn = new QPushButton(QObject::tr("Load puzzle on board"), tab);
        actionRow->addWidget(loadTacticBtn);
        actionRow->addStretch(1);
        layout->addLayout(actionRow);

        QObject::connect(tacticsImportBtn_, &QPushButton::clicked, this, [this] {
            const auto path = QFileDialog::getOpenFileName(
                this, QObject::tr("Import Lichess tactics CSV"), QString(),
                QObject::tr("CSV files (*.csv);;All files (*)"));
            if (path.isEmpty() || !tacticsLibrary_) return;
            learning::TacticImportFilter f;
            f.minRating = tacticsMinRating_->value();
            f.maxRating = tacticsMaxRating_->value();
            f.gamePhase = tacticsPhaseCombo_->currentData().toString();
            const auto summary = tacticsLibrary_->importLichessCsvFile(path, f);
            tacticsStatusLabel_->setText(
                QObject::tr("Imported: %1 · Filtered: %2 · Rejected invalid: %3 · Total indexed: %4")
                    .arg(static_cast<qulonglong>(summary.imported))
                    .arg(static_cast<qulonglong>(summary.skippedByFilter))
                    .arg(static_cast<qulonglong>(summary.rejectedInvalid))
                    .arg(static_cast<qulonglong>(tacticsLibrary_->size())));
            refreshTacticsList();
        });
        QObject::connect(applyBtn, &QPushButton::clicked, this, [this] { refreshTacticsList(); });
        QObject::connect(tacDownloadBtn, &QPushButton::clicked, this, [this] { openZelyraCatalogDownloader(); });
        QObject::connect(loadTacticBtn, &QPushButton::clicked, this, [this] {
            const int row = tacticsList_->currentRow();
            if (row >= 0 && static_cast<std::size_t>(row) < visibleTactics_.size() && onLoadPosition_) {
                onLoadPosition_(visibleTactics_[static_cast<std::size_t>(row)].puzzleFen);
            }
        });

        refreshTacticsList();
        tabs_->addTab(tab, QObject::tr("Tactics Library"));
    }

    void refreshTacticsList() {
        if (!tacticsLibrary_ || !tacticsList_) return;
        const auto currentTheme = tacticsThemeCombo_->currentData().toString();
        tacticsThemeCombo_->clear();
        tacticsThemeCombo_->addItem(QObject::tr("All themes"), QString());
        for (const auto& t : tacticsLibrary_->availableThemes()) {
            tacticsThemeCombo_->addItem(t, t);
        }
        const int idx = tacticsThemeCombo_->findData(currentTheme);
        if (idx >= 0) tacticsThemeCombo_->setCurrentIndex(idx);

        visibleTactics_ = tacticsLibrary_->query(
            tacticsThemeCombo_->currentData().toString(),
            tacticsPhaseCombo_->currentData().toString(),
            tacticsMinRating_->value(),
            tacticsMaxRating_->value(),
            500);
        tacticsList_->clear();
        for (const auto& rec : visibleTactics_) {
            tacticsList_->addItem(QStringLiteral("%1 · Rating %2 · %3 · %4 [%5]")
                .arg(rec.id)
                .arg(rec.rating)
                .arg(rec.gamePhase, rec.themes.join(QStringLiteral(", ")), rec.license));
        }
        tacticsStatusLabel_->setText(
            QObject::tr("Indexed puzzles: %1 (showing %2). Download packs from zelyra.eu or import a local Lichess CSV file.")
                .arg(static_cast<qulonglong>(tacticsLibrary_->size()))
                .arg(static_cast<qulonglong>(visibleTactics_.size())));
    }

    void reloadHistoricalLessonsList() {
        historicalLessons_ = historicalLibrary_
            ? historicalLibrary_->allLessons(german_)
            : learning::builtInHistoricalLessons(german_);
        if (!histLessonCombo_) return;
        const QString q = histSearchEdit_ ? histSearchEdit_->text().trimmed().toLower() : QString();
        histLessonCombo_->blockSignals(true);
        histLessonCombo_->clear();
        visibleHistoricalIndices_.clear();
        std::size_t matched = 0;
        for (std::size_t i = 0; i < historicalLessons_.size(); ++i) {
            const auto& l = historicalLessons_[i];
            if (!q.isEmpty()) {
                const bool hit = l.title.toLower().contains(q) || l.players.toLower().contains(q)
                    || l.event.toLower().contains(q) || l.summary.toLower().contains(q);
                if (!hit) continue;
            }
            ++matched;
            if (visibleHistoricalIndices_.size() < 500) {
                visibleHistoricalIndices_.push_back(i);
                histLessonCombo_->addItem(QStringLiteral("%1 (%2)").arg(l.title).arg(l.year), l.id);
            }
        }
        histLessonCombo_->blockSignals(false);
        if (histCountLabel_) {
            histCountLabel_->setText(
                QObject::tr("Teaching games: %1 total · %2 matching (showing %3)")
                    .arg(static_cast<qulonglong>(historicalLessons_.size()))
                    .arg(static_cast<qulonglong>(matched))
                    .arg(static_cast<qulonglong>(visibleHistoricalIndices_.size())));
        }
        refreshHistoricalLesson();
    }

    void buildHistoricalTab() {
        auto* tab = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(tab);

        auto* filterRow = new QHBoxLayout();
        histSearchEdit_ = new QLineEdit(tab);
        histSearchEdit_->setObjectName(QStringLiteral("historicalSearchEdit"));
        histSearchEdit_->setPlaceholderText(QObject::tr("Search player, ECO, opening, or event…"));
        auto* histDownloadBtn = new QPushButton(QObject::tr("Download packs from zelyra.eu…"), tab);
        histDownloadBtn->setObjectName(QStringLiteral("historicalDownloadCatalogButton"));
        filterRow->addWidget(histSearchEdit_, 1);
        filterRow->addWidget(histDownloadBtn);
        layout->addLayout(filterRow);

        histCountLabel_ = new QLabel(tab);
        histCountLabel_->setWordWrap(true);
        layout->addWidget(histCountLabel_);

        auto* topRow = new QHBoxLayout();
        histLessonCombo_ = new QComboBox(tab);
        histLessonCombo_->setObjectName(QStringLiteral("historicalLessonCombo"));
        auto* openBoardBtn = new QPushButton(QObject::tr("Replay game on board"), tab);
        openBoardBtn->setObjectName(QStringLiteral("historicalReplayBoardButton"));
        topRow->addWidget(histLessonCombo_, 1);
        topRow->addWidget(openBoardBtn);
        layout->addLayout(topRow);

        auto* splitter = new QSplitter(Qt::Horizontal, tab);
        histChaptersList_ = new QListWidget(splitter);
        histChaptersList_->setObjectName(QStringLiteral("historicalChaptersList"));
        histChaptersList_->setMinimumWidth(280);

        auto* right = new QWidget(splitter);
        auto* rightLayout = new QVBoxLayout(right);
        histSummaryLabel_ = new QLabel(right);
        histSummaryLabel_->setWordWrap(true);
        rightLayout->addWidget(histSummaryLabel_);

        histCommentaryLabel_ = new QLabel(right);
        histCommentaryLabel_->setObjectName(QStringLiteral("historicalCommentaryLabel"));
        histCommentaryLabel_->setWordWrap(true);
        rightLayout->addWidget(histCommentaryLabel_);

        histVariationLabel_ = new QLabel(right);
        histVariationLabel_->setWordWrap(true);
        rightLayout->addWidget(histVariationLabel_);

        histBookmarkCheck_ = new QCheckBox(QObject::tr("Bookmark this chapter"), right);
        histBookmarkCheck_->setObjectName(QStringLiteral("historicalBookmarkCheck"));
        rightLayout->addWidget(histBookmarkCheck_);

        histPrivateNoteEdit_ = new QPlainTextEdit(right);
        histPrivateNoteEdit_->setObjectName(QStringLiteral("historicalPrivateNoteEdit"));
        histPrivateNoteEdit_->setPlaceholderText(QObject::tr("Private learner notes (stored separately from source material)…"));
        histPrivateNoteEdit_->setMaximumHeight(110);
        rightLayout->addWidget(histPrivateNoteEdit_);

        auto* saveNoteBtn = new QPushButton(QObject::tr("Save bookmark & private note"), right);
        saveNoteBtn->setObjectName(QStringLiteral("historicalSaveNoteButton"));
        rightLayout->addWidget(saveNoteBtn);

        histAttributionLabel_ = new QLabel(right);
        histAttributionLabel_->setWordWrap(true);
        rightLayout->addWidget(histAttributionLabel_);
        rightLayout->addStretch(1);

        splitter->addWidget(histChaptersList_);
        splitter->addWidget(right);
        layout->addWidget(splitter, 1);

        QObject::connect(histSearchEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
            reloadHistoricalLessonsList();
        });
        QObject::connect(histDownloadBtn, &QPushButton::clicked, this, [this] {
            openZelyraCatalogDownloader();
        });
        QObject::connect(histLessonCombo_, &QComboBox::currentIndexChanged, this, [this](int) {
            refreshHistoricalLesson();
        });
        QObject::connect(histChaptersList_, &QListWidget::currentRowChanged, this, [this](int) {
            refreshHistoricalChapter();
        });
        QObject::connect(saveNoteBtn, &QPushButton::clicked, this, [this] {
            if (!historicalNotes_) return;
            const int li = histLessonCombo_->currentIndex();
            const int ci = histChaptersList_->currentRow();
            if (li < 0 || static_cast<std::size_t>(li) >= visibleHistoricalIndices_.size()) return;
            const auto& lesson = historicalLessons_[visibleHistoricalIndices_[static_cast<std::size_t>(li)]];
            if (ci < 0 || static_cast<std::size_t>(ci) >= lesson.chapters.size()) return;
            const int ply = lesson.chapters[static_cast<std::size_t>(ci)].plyIndex;
            (void)historicalNotes_->saveNote(lesson.id, ply, histBookmarkCheck_->isChecked(), histPrivateNoteEdit_->toPlainText());
        });
        QObject::connect(openBoardBtn, &QPushButton::clicked, this, [this] {
            const int li = histLessonCombo_->currentIndex();
            if (li < 0 || static_cast<std::size_t>(li) >= visibleHistoricalIndices_.size() || !onLoadHistoricalGame_) return;
            const auto& lesson = historicalLessons_[visibleHistoricalIndices_[static_cast<std::size_t>(li)]];
            const int ci = histChaptersList_->currentRow();
            const int ply = (ci >= 0 && static_cast<std::size_t>(ci) < lesson.chapters.size())
                ? lesson.chapters[static_cast<std::size_t>(ci)].plyIndex : 0;
            onLoadHistoricalGame_(lesson, ply);
        });

        reloadHistoricalLessonsList();
        tabs_->addTab(tab, QObject::tr("Historical Teaching Games"));
    }

    void refreshHistoricalLesson() {
        const int li = histLessonCombo_->currentIndex();
        if (li < 0 || static_cast<std::size_t>(li) >= visibleHistoricalIndices_.size()) {
            histSummaryLabel_->clear();
            histCommentaryLabel_->clear();
            histVariationLabel_->clear();
            histAttributionLabel_->clear();
            histChaptersList_->clear();
            return;
        }
        const auto& lesson = historicalLessons_[visibleHistoricalIndices_[static_cast<std::size_t>(li)]];
        histSummaryLabel_->setText(QStringLiteral("<b>%1</b> (%2)<br>%3").arg(lesson.players, lesson.event, lesson.summary));
        histAttributionLabel_->setText(QObject::tr("Source: %1 · License: %2").arg(lesson.source, lesson.license));
        histChaptersList_->clear();
        for (const auto& ch : lesson.chapters) {
            histChaptersList_->addItem(ch.title);
        }
        if (!lesson.chapters.empty()) histChaptersList_->setCurrentRow(0);
    }

    void refreshHistoricalChapter() {
        const int li = histLessonCombo_->currentIndex();
        const int ci = histChaptersList_->currentRow();
        if (li < 0 || static_cast<std::size_t>(li) >= visibleHistoricalIndices_.size()) return;
        const auto& lesson = historicalLessons_[visibleHistoricalIndices_[static_cast<std::size_t>(li)]];
        if (ci < 0 || static_cast<std::size_t>(ci) >= lesson.chapters.size()) return;
        const auto& ch = lesson.chapters[static_cast<std::size_t>(ci)];
        histCommentaryLabel_->setText(ch.commentary);
        histVariationLabel_->setText(ch.variationSan.isEmpty()
            ? QString()
            : QObject::tr("Variation: %1").arg(ch.variationSan));
        if (historicalNotes_) {
            const auto note = historicalNotes_->lookup(lesson.id, ch.plyIndex);
            histBookmarkCheck_->setChecked(note && note->bookmarked);
            histPrivateNoteEdit_->setPlainText(note ? note->privateNote : QString());
        } else {
            histBookmarkCheck_->setChecked(false);
            histPrivateNoteEdit_->clear();
        }
    }

    void reloadDiplomaTiers() {
        const int prevIdx = diplomaTierCombo_ ? diplomaTierCombo_->currentIndex() : 0;
        diplomaTiers_ = learning::builtInDiplomaTiers(german_);
        if (examQuestionBank_) {
            examQuestionBank_->mergeIntoTiers(diplomaTiers_);
        }
        if (diplomaTierCombo_) {
            diplomaTierCombo_->blockSignals(true);
            diplomaTierCombo_->clear();
            for (const auto& t : diplomaTiers_) {
                diplomaTierCombo_->addItem(
                    QStringLiteral("%1 (%2 %3)").arg(t.title).arg(t.exam.questionPool.size()).arg(QObject::tr("questions")),
                    t.id);
            }
            if (prevIdx >= 0 && prevIdx < diplomaTierCombo_->count()) {
                diplomaTierCombo_->setCurrentIndex(prevIdx);
            }
            diplomaTierCombo_->blockSignals(false);
        }
        refreshDiplomaOverview();
    }

    void buildExamsAndDiplomasTab() {
        auto* tab = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(tab);

        auto* tierRow = new QHBoxLayout();
        diplomaTierCombo_ = new QComboBox(tab);
        diplomaTierCombo_->setObjectName(QStringLiteral("diplomaTierCombo"));
        examSeedSpin_ = new QSpinBox(tab);
        examSeedSpin_->setObjectName(QStringLiteral("examSeedSpin"));
        examSeedSpin_->setRange(1, 999999);
        examSeedSpin_->setValue(2026);
        examSeedSpin_->setPrefix(QObject::tr("Seed: "));

        auto* startBtn = new QPushButton(QObject::tr("Start / Retake exam"), tab);
        startBtn->setObjectName(QStringLiteral("examStartButton"));
        auto* exportBtn = new QPushButton(QObject::tr("Export certificate (PDF)…"), tab);
        exportBtn->setObjectName(QStringLiteral("diplomaExportCertificateButton"));
        auto* examDownloadBtn = new QPushButton(QObject::tr("Download packs from zelyra.eu…"), tab);
        examDownloadBtn->setObjectName(QStringLiteral("examDownloadCatalogButton"));
        diplomaExportBtn_ = exportBtn;

        tierRow->addWidget(diplomaTierCombo_, 1);
        tierRow->addWidget(examSeedSpin_);
        tierRow->addWidget(startBtn);
        tierRow->addWidget(exportBtn);
        tierRow->addWidget(examDownloadBtn);
        layout->addLayout(tierRow);

        diplomaInfoLabel_ = new QLabel(tab);
        diplomaInfoLabel_->setObjectName(QStringLiteral("diplomaInfoLabel"));
        diplomaInfoLabel_->setWordWrap(true);
        layout->addWidget(diplomaInfoLabel_);

        auto* splitter = new QSplitter(Qt::Horizontal, tab);
        examQuestionList_ = new QListWidget(splitter);
        examQuestionList_->setObjectName(QStringLiteral("examQuestionList"));
        examQuestionList_->setMinimumWidth(260);

        auto* right = new QWidget(splitter);
        auto* rightLayout = new QVBoxLayout(right);
        rightLayout->setContentsMargins(6, 4, 6, 4);
        rightLayout->setSpacing(6);
        examPromptLabel_ = new QLabel(right);
        examPromptLabel_->setObjectName(QStringLiteral("examPromptLabel"));
        examPromptLabel_->setWordWrap(true);
        auto promptFont = examPromptLabel_->font();
        promptFont.setBold(true);
        examPromptLabel_->setFont(promptFont);
        rightLayout->addWidget(examPromptLabel_);

        examFenLabel_ = new QLabel(right);
        examFenLabel_->setWordWrap(true);
        examFenLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        auto examFenFont = examFenLabel_->font();
        examFenFont.setPointSize(std::max(8, examFenFont.pointSize() - 1));
        examFenLabel_->setFont(examFenFont);
        rightLayout->addWidget(examFenLabel_);

        // Large interactive chessboard matching Courses & Training so exam moves can be played directly on the board.
        examBoard_ = new Board(right);
        examBoard_->setObjectName(QStringLiteral("examQuestionBoard"));
        examBoard_->setMinimumSize(340, 340);
        examBoard_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        examBoard_->setMoveRequestHandler([this](zelyrachess::chess::Move m) -> bool {
            const int row = examQuestionList_ ? examQuestionList_->currentRow() : -1;
            if (row < 0 || static_cast<std::size_t>(row) >= activeExamQuestions_.size()) return false;
            const auto& q = activeExamQuestions_[static_cast<std::size_t>(row)];
            const auto pos = examBoard_->currentPosition();
            const auto uciOpt = zelyrachess::notation::formatUci(pos, m);
            if (!uciOpt) return false;
            const QString uci = QString::fromStdString(*uciOpt);
            if (q.type == learning::QuestionType::MoveSequence) {
                const QString existing = examAnswerEdit_->text().trimmed();
                examAnswerEdit_->setText(existing.isEmpty() ? uci : (existing + QLatin1Char(' ') + uci));
            } else {
                examAnswerEdit_->setText(uci);
            }
            saveCurrentExamAnswer();
            return true;
        });
        examBoard_->hide();
        rightLayout->addWidget(examBoard_, 1);

        examResultLabel_ = new QLabel(right);
        examResultLabel_->setObjectName(QStringLiteral("examResultLabel"));
        examResultLabel_->setWordWrap(true);
        rightLayout->addWidget(examResultLabel_);

        auto* ansRow = new QHBoxLayout();
        examAnswerEdit_ = new QLineEdit(right);
        examAnswerEdit_->setObjectName(QStringLiteral("examAnswerEdit"));
        examAnswerEdit_->setPlaceholderText(QObject::tr("Play directly on the board or enter UCI/SAN move (e.g. d1d8, O-O)"));
        auto* saveAnsBtn = new QPushButton(QObject::tr("Save answer"), right);
        saveAnsBtn->setObjectName(QStringLiteral("examSaveAnswerButton"));
        auto* submitBtn = new QPushButton(QObject::tr("Submit & grade exam"), right);
        submitBtn->setObjectName(QStringLiteral("examSubmitButton"));
        ansRow->addWidget(examAnswerEdit_, 1);
        ansRow->addWidget(saveAnsBtn);
        ansRow->addWidget(submitBtn);
        rightLayout->addLayout(ansRow);

        splitter->addWidget(examQuestionList_);
        splitter->addWidget(right);
        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 3);
        layout->addWidget(splitter, 1);

        QObject::connect(diplomaTierCombo_, &QComboBox::currentIndexChanged, this, [this](int) {
            refreshDiplomaOverview();
        });
        QObject::connect(startBtn, &QPushButton::clicked, this, [this] { startCurrentExam(); });
        QObject::connect(examQuestionList_, &QListWidget::currentRowChanged, this, [this](int row) {
            showExamQuestion(row);
        });
        QObject::connect(saveAnsBtn, &QPushButton::clicked, this, [this] { saveCurrentExamAnswer(); });
        QObject::connect(examAnswerEdit_, &QLineEdit::returnPressed, this, [this] { saveCurrentExamAnswer(); });
        QObject::connect(submitBtn, &QPushButton::clicked, this, [this] { submitCurrentExam(); });
        QObject::connect(exportBtn, &QPushButton::clicked, this, [this] { exportCurrentCertificate(); });
        QObject::connect(examDownloadBtn, &QPushButton::clicked, this, [this] { openZelyraCatalogDownloader(); });

        reloadDiplomaTiers();
        tabs_->addTab(tab, QObject::tr("Exams & Diplomas"));
    }

    QString activeLearnerId() const {
        return profileStore_ ? profileStore_->activeProfile().id : QStringLiteral("default");
    }

    QString activeLearnerName() const {
        return profileStore_ ? profileStore_->activeProfile().displayName : QStringLiteral("Standard");
    }

    void refreshDiplomaOverview() {
        const int idx = diplomaTierCombo_ ? diplomaTierCombo_->currentIndex() : -1;
        if (idx < 0 || static_cast<std::size_t>(idx) >= diplomaTiers_.size() || !examHistory_) return;
        const auto& tier = diplomaTiers_[static_cast<std::size_t>(idx)];
        const auto elig = learning::evaluateDiplomaEligibility(tier, activeLearnerId(), store_, *examHistory_);
        diplomaInfoLabel_->setText(
            QStringLiteral("<b>%1</b><br>%2<br>%3<br><b>%4:</b> %5/%6 · <b>%7:</b> %8<br><i>%9</i>")
                .arg(tier.goalsSummary.toHtmlEscaped(),
                     tier.preparationNotes.toHtmlEscaped(),
                     QObject::tr("Question pool: %1 · Pass threshold: %2% · Time limit: %3 min")
                         .arg(static_cast<qulonglong>(tier.exam.questionPool.size()))
                         .arg(QString::number(tier.exam.passThresholdPercent, 'f', 0))
                         .arg(tier.exam.timeLimitSeconds / 60),
                     QObject::tr("Required lessons"),
                     QString::number(elig.completedRequiredLessons),
                     QString::number(elig.totalRequiredLessons),
                     QObject::tr("Exam status"),
                     elig.examPassed ? QObject::tr("Passed (%1%)").arg(QString::number(elig.bestExamScorePercent, 'f', 1))
                                     : QObject::tr("Not yet passed"),
                     tier.disclaimer.toHtmlEscaped()));
        if (diplomaExportBtn_) {
            diplomaExportBtn_->setEnabled(elig.examPassed);
        }
    }

    void startCurrentExam() {
        const int idx = diplomaTierCombo_ ? diplomaTierCombo_->currentIndex() : -1;
        if (idx < 0 || static_cast<std::size_t>(idx) >= diplomaTiers_.size()) return;
        const auto& tier = diplomaTiers_[static_cast<std::size_t>(idx)];
        activeExamSeed_ = static_cast<std::uint64_t>(examSeedSpin_->value());
        activeExamQuestions_ = tier.exam.selectQuestions(activeExamSeed_);
        activeExamAnswers_.clear();
        activeExamStartedUtc_ = QDateTime::currentDateTimeUtc();
        examQuestionList_->clear();
        for (std::size_t i = 0; i < activeExamQuestions_.size(); ++i) {
            const auto& q = activeExamQuestions_[i];
            examQuestionList_->addItem(QStringLiteral("%1. [%2 · %3 pt] %4")
                .arg(static_cast<int>(i + 1))
                .arg(learning::questionTypeToString(q.type))
                .arg(QString::number(q.weight, 'f', 1), q.id));
        }
        examResultLabel_->clear();
        if (!activeExamQuestions_.empty()) examQuestionList_->setCurrentRow(0);
    }

    void showExamQuestion(int row) {
        if (row < 0 || static_cast<std::size_t>(row) >= activeExamQuestions_.size()) return;
        const auto& q = activeExamQuestions_[static_cast<std::size_t>(row)];
        examPromptLabel_->setText(q.prompt);
        examFenLabel_->setText(q.fen.isEmpty() ? QString() : QObject::tr("Position (FEN): %1").arg(q.fen));
        if (examBoard_) {
            if (!q.fen.trimmed().isEmpty()) {
                if (const auto pos = zelyrachess::chess::Position::fromFen(q.fen.toStdString())) {
                    examBoard_->loadPosition(*pos);
                    examBoard_->setFlipped(pos->sideToMove() == 'b');
                    examBoard_->show();
                } else {
                    examBoard_->hide();
                }
            } else {
                examBoard_->hide();
            }
        }
        const auto it = activeExamAnswers_.find(q.id);
        examAnswerEdit_->setText(it == activeExamAnswers_.end() ? QString() : it->second);
    }

    void saveCurrentExamAnswer() {
        const int row = examQuestionList_->currentRow();
        if (row < 0 || static_cast<std::size_t>(row) >= activeExamQuestions_.size()) return;
        activeExamAnswers_[activeExamQuestions_[static_cast<std::size_t>(row)].id] = examAnswerEdit_->text().trimmed();
    }

    void submitCurrentExam() {
        saveCurrentExamAnswer();
        const int idx = diplomaTierCombo_ ? diplomaTierCombo_->currentIndex() : -1;
        if (idx < 0 || static_cast<std::size_t>(idx) >= diplomaTiers_.size() || !examHistory_ || activeExamQuestions_.empty()) return;
        const auto& tier = diplomaTiers_[static_cast<std::size_t>(idx)];
        const int elapsed = static_cast<int>(activeExamStartedUtc_.secsTo(QDateTime::currentDateTimeUtc()));
        const int attemptNum = examHistory_->attemptCount(activeLearnerId(), tier.exam.id) + 1;
        const auto res = learning::gradeExamAttempt(
            tier.exam, activeExamSeed_, activeExamAnswers_, elapsed,
            activeLearnerId(), activeLearnerName(), attemptNum);
        (void)examHistory_->recordAttempt(res);
        examResultLabel_->setText(
            QObject::tr("Attempt #%1 · Score: %2% (%3/%4 pt) · %5")
                .arg(res.attemptNumber)
                .arg(QString::number(res.scorePercent, 'f', 1))
                .arg(QString::number(res.earnedPoints, 'f', 1))
                .arg(QString::number(res.maxPoints, 'f', 1))
                .arg(res.passed ? QObject::tr("PASSED") : QObject::tr("NOT PASSED (retake available)")));
        refreshDiplomaOverview();
    }

    void exportCurrentCertificate() {
        const int idx = diplomaTierCombo_ ? diplomaTierCombo_->currentIndex() : -1;
        if (idx < 0 || static_cast<std::size_t>(idx) >= diplomaTiers_.size() || !examHistory_) return;
        const auto& tier = diplomaTiers_[static_cast<std::size_t>(idx)];
        const auto best = examHistory_->bestPassedAttempt(activeLearnerId(), tier.exam.id);
        if (!best) return;
        const auto pdfPath = QFileDialog::getSaveFileName(
            this, QObject::tr("Export ZelyraChess certificate"),
            QStringLiteral("ZelyraChess-%1.pdf").arg(tier.id),
            QObject::tr("PDF files (*.pdf)"));
        if (pdfPath.isEmpty()) return;
        const auto html = learning::buildPrintableCertificateHtml(tier, activeLearnerName(), *best, german_);
        (void)learning::exportCertificatePdf(pdfPath, html);
    }

    void buildBookLibraryTab() {
        auto* tab = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(tab);

        auto* topRow = new QHBoxLayout();
        bookLangCombo_ = new QComboBox(tab);
        bookLangCombo_->setObjectName(QStringLiteral("bookLanguageFilterCombo"));
        bookLangCombo_->addItem(QObject::tr("All languages"), QStringLiteral("all"));
        bookLangCombo_->addItem(QObject::tr("German (de)"), QStringLiteral("de"));
        bookLangCombo_->addItem(QObject::tr("English (en)"), QStringLiteral("en"));
        bookSearchEdit_ = new QLineEdit(tab);
        bookSearchEdit_->setObjectName(QStringLiteral("bookSearchEdit"));
        bookSearchEdit_->setPlaceholderText(QObject::tr("Search title, ECO, or author…"));
        auto* importFileBtn = new QPushButton(QObject::tr("Import book file…"), tab);
        importFileBtn->setObjectName(QStringLiteral("bookImportFileButton"));
        auto* importDirBtn = new QPushButton(QObject::tr("Batch import folder…"), tab);
        importDirBtn->setObjectName(QStringLiteral("bookImportFolderButton"));
        auto* openReaderBtn = new QPushButton(QObject::tr("Open in Reader…"), tab);
        openReaderBtn->setObjectName(QStringLiteral("bookOpenReaderButton"));
        topRow->addWidget(bookLangCombo_);
        topRow->addWidget(bookSearchEdit_, 1);
        topRow->addWidget(importFileBtn);
        topRow->addWidget(importDirBtn);
        topRow->addWidget(openReaderBtn);
        layout->addLayout(topRow);

        auto* secondRow = new QHBoxLayout();
        auto* curatedBtn = new QPushButton(QObject::tr("Add curated DE/EN books"), tab);
        curatedBtn->setObjectName(QStringLiteral("bookLoadCuratedButton"));
        auto* editorBtn = new QPushButton(QObject::tr("Write / Edit book…"), tab);
        editorBtn->setObjectName(QStringLiteral("bookEditorButton"));
        auto* diffBtn = new QPushButton(QObject::tr("Compare versions…"), tab);
        diffBtn->setObjectName(QStringLiteral("bookCompareVersionsButton"));
        auto* remoteBtn = new QPushButton(QObject::tr("Download packs from zelyra.eu…"), tab);
        remoteBtn->setObjectName(QStringLiteral("bookDownloadCatalogButton"));
        secondRow->addWidget(curatedBtn);
        secondRow->addWidget(editorBtn);
        secondRow->addWidget(diffBtn);
        secondRow->addWidget(remoteBtn);
        secondRow->addStretch(1);
        layout->addLayout(secondRow);

        bookStatusLabel_ = new QLabel(tab);
        bookStatusLabel_->setObjectName(QStringLiteral("bookStatusLabel"));
        bookStatusLabel_->setWordWrap(true);
        layout->addWidget(bookStatusLabel_);

        auto* splitter = new QSplitter(Qt::Horizontal, tab);
        bookList_ = new QListWidget(splitter);
        bookList_->setObjectName(QStringLiteral("bookLibraryList"));
        bookList_->setMinimumWidth(280);

        bookMetaLabel_ = new QLabel(splitter);
        bookMetaLabel_->setObjectName(QStringLiteral("bookMetadataLabel"));
        bookMetaLabel_->setWordWrap(true);
        bookMetaLabel_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        bookMetaLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);

        splitter->addWidget(bookList_);
        splitter->addWidget(bookMetaLabel_);
        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 2);
        layout->addWidget(splitter, 1);

        QObject::connect(bookLangCombo_, &QComboBox::currentIndexChanged, this, [this](int) { refreshBookLibraryList(); });
        QObject::connect(bookSearchEdit_, &QLineEdit::textChanged, this, [this](const QString&) { refreshBookLibraryList(); });
        QObject::connect(importFileBtn, &QPushButton::clicked, this, [this] { importSingleBookWithPreview(); });
        QObject::connect(importDirBtn, &QPushButton::clicked, this, [this] { importBookFolderBatch(); });
        QObject::connect(openReaderBtn, &QPushButton::clicked, this, [this] { openSelectedBookInReader(); });
        QObject::connect(curatedBtn, &QPushButton::clicked, this, [this] { installCuratedBooks(); });
        QObject::connect(editorBtn, &QPushButton::clicked, this, [this] { openBookEditor(); });
        QObject::connect(diffBtn, &QPushButton::clicked, this, [this] { compareSelectedBookWithFile(); });
        QObject::connect(remoteBtn, &QPushButton::clicked, this, [this] { openZelyraCatalogDownloader(); });
        QObject::connect(bookList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { openSelectedBookInReader(); });
        QObject::connect(bookList_, &QListWidget::currentRowChanged, this, [this](int row) { showBookMetadata(row); });

        refreshBookLibraryList();
        tabs_->addTab(tab, QObject::tr("Book Library"));
    }

    void refreshBookLibraryList() {
        if (!bookLibrary_ || !bookList_) return;
        const QString langFilter = bookLangCombo_ ? bookLangCombo_->currentData().toString() : QStringLiteral("all");
        const QString q = bookSearchEdit_ ? bookSearchEdit_->text().trimmed().toLower() : QString();
        bookList_->clear();
        visibleBookIndices_.clear();
        const auto& all = bookLibrary_->books();
        std::size_t matched = 0;
        for (std::size_t i = 0; i < all.size(); ++i) {
            const auto& b = all[i];
            if (langFilter != QStringLiteral("all") && !b.language.isEmpty()
                && b.language.compare(langFilter, Qt::CaseInsensitive) != 0) {
                continue;
            }
            if (!q.isEmpty()) {
                const bool hit = b.title.toLower().contains(q) || b.author.toLower().contains(q)
                    || b.source.toLower().contains(q);
                if (!hit) continue;
            }
            ++matched;
            if (visibleBookIndices_.size() < 500) {
                visibleBookIndices_.push_back(i);
                const QString tag = b.isPublicCatalog ? QObject::tr("[Curated]") : QObject::tr("[Own]");
                bookList_->addItem(QStringLiteral("%1 %2 (%3 · %4)")
                    .arg(tag, b.title, b.originalFormat.toUpper(), b.language.isEmpty() ? QStringLiteral("–") : b.language));
            }
        }
        if (bookStatusLabel_) {
            bookStatusLabel_->setText(
                QObject::tr("Books in library: %1 total · %2 matching (showing %3)")
                    .arg(static_cast<qulonglong>(all.size()))
                    .arg(static_cast<qulonglong>(matched))
                    .arg(static_cast<qulonglong>(visibleBookIndices_.size())));
        }
        if (visibleBookIndices_.empty()) {
            bookMetaLabel_->setText(QObject::tr("No matching books yet. Click \"Add curated DE/EN books\", \"Download packs from zelyra.eu…\", or import your own files."));
        } else {
            bookList_->setCurrentRow(0);
        }
    }

    void showBookMetadata(int row) {
        if (!bookLibrary_ || !bookMetaLabel_) return;
        const auto& all = bookLibrary_->books();
        if (row < 0 || static_cast<std::size_t>(row) >= visibleBookIndices_.size()) return;
        const auto& m = all[visibleBookIndices_[static_cast<std::size_t>(row)]];
        const auto loaded = bookLibrary_->loadBook(m.id);
        int fenCount = 0;
        int pgnCount = 0;
        int chCount = 0;
        if (loaded) {
            chCount = static_cast<int>(loaded->chapters.size());
            for (const auto& ch : loaded->chapters) {
                fenCount += static_cast<int>(ch.extractedFens.size());
                pgnCount += static_cast<int>(ch.extractedPgns.size());
            }
        }
        const QString redistNote = m.isFreelyRedistributable()
            ? QObject::tr("Freely redistributable (verified)")
            : QObject::tr("Personal/local use only — NOT marked as freely redistributable");
        bookMetaLabel_->setText(
            QStringLiteral("<b>%1</b><br>"
                           "Author: %2 · Translator: %3<br>"
                           "Language: %4 · Year/Edition: %5 %6<br>"
                           "Format: %7 · Chapters: %8 · Core-verified FENs: %9 · PGNs: %10<br>"
                           "Source: %11<br>"
                           "License: %12 (%13)<br>"
                           "Imported (UTC): %14<br>"
                           "SHA-256: <code>%15</code>")
                .arg(m.title.toHtmlEscaped(),
                     m.author.isEmpty() ? QStringLiteral("–") : m.author.toHtmlEscaped(),
                     m.translator.isEmpty() ? QStringLiteral("–") : m.translator.toHtmlEscaped(),
                     m.language.isEmpty() ? QStringLiteral("–") : m.language.toHtmlEscaped(),
                     m.publicationYear.isEmpty() ? QStringLiteral("–") : m.publicationYear.toHtmlEscaped(),
                     m.edition.toHtmlEscaped(),
                     m.originalFormat.toUpper().toHtmlEscaped(),
                     QString::number(chCount),
                     QString::number(fenCount),
                     QString::number(pgnCount),
                     m.source.toHtmlEscaped(),
                     m.licenseName.toHtmlEscaped(),
                     redistNote.toHtmlEscaped(),
                     m.importedUtc.toHtmlEscaped(),
                     m.sha256Hex.toHtmlEscaped()));
    }

    void importSingleBookWithPreview() {
        if (!bookLibrary_) return;
        const auto path = QFileDialog::getOpenFileName(
            this, QObject::tr("Import book or chess material"), QString(),
            QObject::tr("Books & Chess (*.epub *.fb2 *.mobi *.azw3 *.pdf *.html *.htm *.md *.txt *.docx *.odt *.pgn *.fen *.epd *.json);;All files (*)"));
        if (path.isEmpty()) return;

        auto preview = learning::BookImporter::previewFile(path);
        if (!preview.ok) {
            bookStatusLabel_->setText(QObject::tr("Import rejected: %1").arg(preview.errorMessage));
            return;
        }
        if (bookLibrary_->findDuplicateBySha256(preview.document.metadata.sha256Hex).has_value()) {
            bookStatusLabel_->setText(QObject::tr("Duplicate detected (matching SHA-256); book is already in library."));
            return;
        }

        // Metadata review & edit dialog before committing managed copy
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Review book metadata before import"));
        auto* lay = new QVBoxLayout(&dlg);
        auto* form = new QFormLayout();
        auto* titleEdit = new QLineEdit(preview.document.metadata.title, &dlg);
        auto* authorEdit = new QLineEdit(preview.document.metadata.author, &dlg);
        auto* transEdit = new QLineEdit(preview.document.metadata.translator, &dlg);
        auto* langEdit = new QLineEdit(preview.document.metadata.language, &dlg);
        auto* yearEdit = new QLineEdit(preview.document.metadata.publicationYear, &dlg);
        auto* sourceEdit = new QLineEdit(preview.document.metadata.source, &dlg);
        auto* licEdit = new QLineEdit(preview.document.metadata.licenseName, &dlg);
        form->addRow(QObject::tr("Title:"), titleEdit);
        form->addRow(QObject::tr("Author:"), authorEdit);
        form->addRow(QObject::tr("Translator:"), transEdit);
        form->addRow(QObject::tr("Language:"), langEdit);
        form->addRow(QObject::tr("Year:"), yearEdit);
        form->addRow(QObject::tr("Source:"), sourceEdit);
        form->addRow(QObject::tr("License:"), licEdit);
        lay->addLayout(form);
        auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        QObject::connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        lay->addWidget(box);

        if (dlg.exec() == QDialog::Accepted) {
            preview.document.metadata.title = titleEdit->text().trimmed();
            preview.document.metadata.author = authorEdit->text().trimmed();
            preview.document.metadata.translator = transEdit->text().trimmed();
            preview.document.metadata.language = langEdit->text().trimmed();
            preview.document.metadata.publicationYear = yearEdit->text().trimmed();
            preview.document.metadata.source = sourceEdit->text().trimmed();
            preview.document.metadata.licenseName = licEdit->text().trimmed();
            if (bookLibrary_->commitBook(std::move(preview.document), true).has_value()) {
                bookStatusLabel_->setText(QObject::tr("Book imported into local library (original file untouched)."));
                refreshBookLibraryList();
            }
        }
    }

    void importBookFolderBatch() {
        if (!bookLibrary_) return;
        const auto dir = QFileDialog::getExistingDirectory(this, QObject::tr("Select folder for batch book import"));
        if (dir.isEmpty()) return;
        const auto rep = bookLibrary_->importDirectoryBatch(dir, true);
        bookStatusLabel_->setText(
            QObject::tr("Batch import finished · Imported: %1 · Duplicates skipped: %2 · DRM rejected: %3 · Failed: %4")
                .arg(static_cast<qulonglong>(rep.imported))
                .arg(static_cast<qulonglong>(rep.duplicatesSkipped))
                .arg(static_cast<qulonglong>(rep.drmRejected))
                .arg(static_cast<qulonglong>(rep.failed)));
        refreshBookLibraryList();
    }

    void openSelectedBookInReader() {
        if (!bookLibrary_ || !bookReaderStore_ || !bookList_) return;
        const int row = bookList_->currentRow();
        const auto& all = bookLibrary_->books();
        if (row < 0 || static_cast<std::size_t>(row) >= visibleBookIndices_.size()) return;
        const auto loaded = bookLibrary_->loadBook(all[visibleBookIndices_[static_cast<std::size_t>(row)]].id);
        if (!loaded) return;
        auto* reader = new BookReaderDialog(*loaded, *bookReaderStore_, onLoadPosition_, nullptr);
        reader->setAttribute(Qt::WA_DeleteOnClose, true);
        reader->setWindowModality(Qt::NonModal);
        reader->setWindowFlag(Qt::Window, true);
        reader->show();
        reader->raise();
        reader->activateWindow();
    }

    void installCuratedBooks() {
        if (!bookLibrary_) return;
        const QString langFilter = bookLangCombo_ ? bookLangCombo_->currentData().toString() : QStringLiteral("all");
        const auto curated = learning::builtInCuratedBooks(langFilter);
        int added = 0;
        for (const auto& doc : curated) {
            if (bookLibrary_->commitBook(doc, true).has_value()) ++added;
        }
        bookStatusLabel_->setText(QObject::tr("Added %1 curated book(s) (verified CC-BY-SA-4.0 / Public Domain).").arg(added));
        refreshBookLibraryList();
    }

    void openBookEditor() {
        if (!bookLibrary_) return;
        BookEditorDialog editor(std::nullopt, this);
        if (editor.exec() == QDialog::Accepted) {
            if (bookLibrary_->commitBook(editor.resultDocument(), false).has_value()) {
                bookStatusLabel_->setText(QObject::tr("Authored book saved into local library."));
                refreshBookLibraryList();
            }
        }
    }

    void compareSelectedBookWithFile() {
        if (!bookLibrary_ || !bookList_) return;
        const int row = bookList_->currentRow();
        if (row < 0 || static_cast<std::size_t>(row) >= visibleBookIndices_.size()) return;
        const auto& meta = bookLibrary_->books()[visibleBookIndices_[static_cast<std::size_t>(row)]];
        const auto oldDoc = bookLibrary_->loadBook(meta.id);
        if (!oldDoc) return;
        const auto path = QFileDialog::getOpenFileName(
            this, QObject::tr("Select updated book version to compare"), QString(),
            QObject::tr("Books (*.json *.md *.epub *.html *.txt);;All files (*)"));
        if (path.isEmpty()) return;
        const auto prev = learning::BookImporter::previewFile(path);
        if (!prev.ok) {
            bookStatusLabel_->setText(QObject::tr("Comparison failed: %1").arg(prev.errorMessage));
            return;
        }
        const auto cmp = learning::compareBookVersions(*oldDoc, prev.document, bookReaderStore_);
        QStringList lines;
        lines.push_back(QObject::tr("Version comparison: %1 -> %2").arg(cmp.oldVersion, cmp.newVersion));
        for (const auto& d : cmp.chapterDiffs) {
            lines.push_back(QStringLiteral("• %1: %2").arg(d.title, d.summary));
        }
        if (!cmp.annotationRemaps.empty()) {
            lines.push_back(QObject::tr("Annotation re-mapping (%1 item(s)):").arg(static_cast<qulonglong>(cmp.annotationRemaps.size())));
            for (const auto& r : cmp.annotationRemaps) {
                lines.push_back(QStringLiteral("  %1 -> %2 (%3)").arg(r.oldChapterId, r.newChapterId.isEmpty() ? QStringLiteral("–") : r.newChapterId, r.matchReason));
            }
        }
        QMessageBox::information(this, QObject::tr("Book version comparison"), lines.join(QLatin1Char('\n')));
    }

    void openZelyraCatalogDownloader() {
        if (!bookLibrary_) return;
        QNetworkAccessManager nam;
        auto fetchSync = [&](const QUrl& url, QByteArray& outBytes, QString& errOut) -> bool {
            QNetworkRequest req(url);
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ZelyraChess-LearningCatalog/1.5"));
            QNetworkReply* reply = nam.get(req);
            QEventLoop loop;
            QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
            loop.exec();
            const bool ok = (reply->error() == QNetworkReply::NoError);
            if (ok) outBytes = reply->readAll();
            else errOut = reply->errorString();
            reply->deleteLater();
            return ok;
        };

        QByteArray catBytes;
        QString err;
        if (!fetchSync(QUrl(QString::fromLatin1(learning::RemoteLearningCatalog::kDefaultCatalogUrl)), catBytes, err)) {
            bookStatusLabel_->setText(QObject::tr("Could not reach zelyra.eu catalog: %1").arg(err));
            return;
        }
        learning::RemoteLearningCatalog catalog;
        if (!learning::RemoteLearningCatalog::fromJsonBytes(catBytes, catalog) || catalog.packs.empty()) {
            bookStatusLabel_->setText(QObject::tr("Catalog on zelyra.eu is empty or invalid."));
            return;
        }

        QStringList items;
        items.push_back(QObject::tr("★ Install ALL packs from zelyra.eu (Tactics, Teaching Games, Exams & Books)"));
        for (const auto& p : catalog.packs) {
            items.push_back(QStringLiteral("%1 [%2 · %3 · %4 KB · %5]")
                .arg(p.title, p.language.toUpper(), p.license)
                .arg(std::max<qint64>(1, p.sizeBytes / 1024))
                .arg(p.description));
        }
        bool ok = false;
        const QString chosen = QInputDialog::getItem(
            this, QObject::tr("Download learning & book packs from zelyra.eu"),
            QObject::tr("Select a SHA-256 verified offline pack to download and install:"),
            items, 0, false, &ok);
        if (!ok) return;
        const int chosenIdx = items.indexOf(chosen);
        if (chosenIdx < 0) return;

        std::vector<const learning::RemoteLearningPackEntry*> toInstall;
        if (chosenIdx == 0) {
            for (const auto& p : catalog.packs) toInstall.push_back(&p);
        } else {
            const std::size_t pIdx = static_cast<std::size_t>(chosenIdx - 1);
            if (pIdx >= catalog.packs.size()) return;
            toInstall.push_back(&catalog.packs[pIdx]);
        }

        QStringList reportLines;
        for (const auto* packPtr : toInstall) {
            const auto& pack = *packPtr;
            QByteArray packBytes;
            if (!fetchSync(QUrl(pack.downloadUrl), packBytes, err)) {
                reportLines.push_back(QObject::tr("Download failed (%1): %2").arg(pack.title, err));
                continue;
            }
            const QString actualSha = QString::fromLatin1(QCryptographicHash::hash(packBytes, QCryptographicHash::Sha256).toHex());
            if (actualSha.compare(pack.sha256Hex, Qt::CaseInsensitive) != 0) {
                reportLines.push_back(QObject::tr("SHA-256 mismatch (%1): rejected.").arg(pack.title));
                continue;
            }

            if (pack.kind == QStringLiteral("tactics-csv") && tacticsLibrary_) {
                const auto summary = tacticsLibrary_->importLichessCsvText(
                    QString::fromUtf8(packBytes), {}, pack.source, pack.license);
                reportLines.push_back(QObject::tr("Installed %1: %2 tactics").arg(pack.title).arg(static_cast<qulonglong>(summary.imported)));
                refreshTacticsList();
            } else if (pack.kind == QStringLiteral("tactics-epd") && tacticsLibrary_) {
                const auto summary = tacticsLibrary_->importEpdText(
                    QString::fromUtf8(packBytes), pack.source, pack.license);
                reportLines.push_back(QObject::tr("Installed %1: %2 tactics").arg(pack.title).arg(static_cast<qulonglong>(summary.imported)));
                refreshTacticsList();
            } else if (pack.kind == QStringLiteral("historical-json") && historicalLibrary_) {
                const auto added = historicalLibrary_->importFromJsonBytes(packBytes);
                reportLines.push_back(QObject::tr("Installed %1: %2 teaching games").arg(pack.title).arg(static_cast<qulonglong>(added)));
                reloadHistoricalLessonsList();
            } else if (pack.kind == QStringLiteral("exam-json") && examQuestionBank_) {
                const auto added = examQuestionBank_->importFromJsonBytes(packBytes);
                reportLines.push_back(QObject::tr("Installed %1: %2 exam questions").arg(pack.title).arg(static_cast<qulonglong>(added)));
                reloadDiplomaTiers();
            } else if (pack.kind == QStringLiteral("book-json") && bookLibrary_) {
                const auto jdoc = QJsonDocument::fromJson(packBytes);
                std::vector<learning::BookDocument> docs;
                if (jdoc.isObject() && jdoc.object().contains(QStringLiteral("books"))) {
                    for (const auto& bVal : jdoc.object().value(QStringLiteral("books")).toArray()) {
                        learning::BookDocument bd;
                        if (bVal.isObject() && learning::BookDocument::fromJson(bVal.toObject(), bd)) {
                            docs.push_back(std::move(bd));
                        }
                    }
                } else if (jdoc.isObject()) {
                    learning::BookDocument bd;
                    if (learning::BookDocument::fromJson(jdoc.object(), bd)) docs.push_back(std::move(bd));
                }
                const auto added = bookLibrary_->commitBooksBulk(std::move(docs), true);
                reportLines.push_back(QObject::tr("Installed %1: %2 books").arg(pack.title).arg(static_cast<qulonglong>(added)));
                refreshBookLibraryList();
            }
        }
        const QString summaryText = reportLines.join(QLatin1Char('\n'));
        if (bookStatusLabel_) bookStatusLabel_->setText(summaryText);
        if (!reportLines.isEmpty()) {
            QMessageBox::information(this, QObject::tr("Learning packs installed"), summaryText);
        }
    }

    void rebuildProfileCombo() {
        if (!profileStore_ || !profileCombo_) return;
        updatingProfileUi_ = true;
        profileCombo_->clear();
        const auto activeId = profileStore_->activeProfile().id;
        int activeIdx = 0;
        const auto& all = profileStore_->profiles();
        for (std::size_t i = 0; i < all.size(); ++i) {
            profileCombo_->addItem(all[i].displayName, all[i].id);
            if (all[i].id == activeId) activeIdx = static_cast<int>(i);
        }
        profileCombo_->setCurrentIndex(activeIdx);
        updatingProfileUi_ = false;
    }

    void refreshProfileSummary() {
        if (!profileStore_ || !profileSummaryLabel_) return;
        const auto& p = profileStore_->activeProfile();
        QStringList parts;
        parts.push_back(QObject::tr("Level: %1/5").arg(p.targetDifficulty));
        if (p.goals.dailyEnabled) {
            parts.push_back(QObject::tr("Daily goal: %1/%2").arg(p.solvedToday()).arg(p.goals.dailyTarget));
        }
        if (p.goals.weeklyEnabled) {
            parts.push_back(QObject::tr("Weekly goal: %1/%2").arg(p.solvedLast7Days()).arg(p.goals.weeklyTarget));
        }
        const auto weak = p.weakestTopics(1);
        if (!weak.empty()) {
            QStringList weakList;
            const std::size_t limit = std::min<std::size_t>(2, weak.size());
            for (std::size_t i = 0; i < limit; ++i) {
                weakList.push_back(QStringLiteral("%1 (%2%)")
                    .arg(weak[i].topic)
                    .arg(static_cast<int>(weak[i].accuracy() * 100.0 + 0.5)));
            }
            parts.push_back(QObject::tr("Focus topics: %1").arg(weakList.join(QStringLiteral(", "))));
        }
        if (!p.adjustmentHistory.empty()) {
            const auto& last = p.adjustmentHistory.back();
            parts.push_back(QObject::tr("Last level change: %1").arg(last.reason));
        }
        profileSummaryLabel_->setText(parts.join(QStringLiteral(" · ")));
    }

    void createNewProfile() {
        if (!profileStore_) return;
        bool ok = false;
        const auto name = QInputDialog::getText(
            this, QObject::tr("New learner profile"),
            QObject::tr("Learner name:"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        if (const auto id = profileStore_->createProfile(name)) {
            if (!progressBaseDir_.isEmpty()) {
                store_.setFilePath(profileStore_->progressFilePathFor(*id, progressBaseDir_));
                (void)store_.load();
            }
            rebuildProfileCombo();
            refreshProfileSummary();
            rebuildTree();
            selectNextRecommended();
        }
    }

    void runPlacementDialog() {
        if (!profileStore_) return;
        const auto& p = profileStore_->activeProfile();
        bool ok = false;
        const int score = QInputDialog::getInt(
            this, QObject::tr("Learner placement"),
            QObject::tr("Estimated placement score (0–100%, determines starting difficulty 1–5):"),
            p.placementCompleted ? p.placementScore : 25, 0, 100, 5, &ok);
        if (!ok) return;
        (void)profileStore_->applyPlacement(p.id, score);
        refreshProfileSummary();
    }

    void runGoalsDialog() {
        if (!profileStore_) return;
        const auto& p = profileStore_->activeProfile();
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Learning goals"));
        auto* layout = new QVBoxLayout(&dlg);
        auto* form = new QFormLayout();
        auto* dailyCheck = new QCheckBox(QObject::tr("Enable daily goal"), &dlg);
        dailyCheck->setChecked(p.goals.dailyEnabled);
        auto* dailySpin = new QSpinBox(&dlg);
        dailySpin->setRange(1, 500);
        dailySpin->setValue(p.goals.dailyTarget);
        auto* weeklyCheck = new QCheckBox(QObject::tr("Enable weekly goal"), &dlg);
        weeklyCheck->setChecked(p.goals.weeklyEnabled);
        auto* weeklySpin = new QSpinBox(&dlg);
        weeklySpin->setRange(1, 3500);
        weeklySpin->setValue(p.goals.weeklyTarget);
        form->addRow(dailyCheck, dailySpin);
        form->addRow(weeklyCheck, weeklySpin);
        layout->addLayout(form);
        auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        QObject::connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        layout->addWidget(box);
        if (dlg.exec() == QDialog::Accepted) {
            learning::LearningGoals g;
            g.dailyEnabled = dailyCheck->isChecked();
            g.dailyTarget = dailySpin->value();
            g.weeklyEnabled = weeklyCheck->isChecked();
            g.weeklyTarget = weeklySpin->value();
            (void)profileStore_->updateGoals(p.id, g);
            refreshProfileSummary();
        }
    }

    void rebuildTree() {
        tree_->clear();
        int totalLessons = 0;
        int completedLessons = 0;
        for (std::size_t ci = 0; ci < courses_.size(); ++ci) {
            const auto& course = courses_[ci];
            auto* courseItem = new QTreeWidgetItem(tree_, {course.title, course.version});
            courseItem->setData(0, Qt::UserRole, QStringLiteral("course"));
            for (std::size_t chi = 0; chi < course.chapters.size(); ++chi) {
                const auto& ch = course.chapters[chi];
                auto* chItem = new QTreeWidgetItem(courseItem, {ch.title, QString()});
                chItem->setData(0, Qt::UserRole, QStringLiteral("chapter"));
                for (std::size_t li = 0; li < ch.lessons.size(); ++li) {
                    const auto& lesson = ch.lessons[li];
                    ++totalLessons;
                    const auto lp = store_.lookup(course.id, lesson.id);
                    const bool done = lp && lp->completed();
                    if (done) ++completedLessons;
                    const QString status = done
                        ? QObject::tr("Completed")
                        : QObject::tr("Open (%1/%2)")
                            .arg(lp ? lp->solvedExerciseIds.size() : 0)
                            .arg(static_cast<qulonglong>(lesson.exercises.size()));
                    auto* lItem = new QTreeWidgetItem(chItem, {lesson.title, status});
                    lItem->setData(0, Qt::UserRole, QStringLiteral("lesson"));
                    lItem->setData(0, Qt::UserRole + 1, static_cast<qulonglong>(ci));
                    lItem->setData(0, Qt::UserRole + 2, static_cast<qulonglong>(chi));
                    lItem->setData(0, Qt::UserRole + 3, static_cast<qulonglong>(li));
                }
            }
            courseItem->setExpanded(true);
            for (int i = 0; i < courseItem->childCount(); ++i) courseItem->child(i)->setExpanded(true);
        }
        progressBar_->setRange(0, std::max(1, totalLessons));
        progressBar_->setValue(completedLessons);
        progressBar_->setFormat(QObject::tr("%1 / %2 lessons completed (%p%)").arg(completedLessons).arg(totalLessons));
    }

    const learning::LearningExercise* currentExercise() const {
        if (activeCourseIdx_ >= courses_.size()) return nullptr;
        const auto& c = courses_[activeCourseIdx_];
        if (activeChapterIdx_ >= c.chapters.size()) return nullptr;
        const auto& ch = c.chapters[activeChapterIdx_];
        if (activeLessonIdx_ >= ch.lessons.size()) return nullptr;
        const auto& l = ch.lessons[activeLessonIdx_];
        if (l.exercises.empty()) return nullptr;
        return &l.exercises.front();
    }

    void onTreeSelectionChanged(QTreeWidgetItem* item) {
        if (!item || item->data(0, Qt::UserRole).toString() != QStringLiteral("lesson")) return;
        activeCourseIdx_ = static_cast<std::size_t>(item->data(0, Qt::UserRole + 1).toULongLong());
        activeChapterIdx_ = static_cast<std::size_t>(item->data(0, Qt::UserRole + 2).toULongLong());
        activeLessonIdx_ = static_cast<std::size_t>(item->data(0, Qt::UserRole + 3).toULongLong());
        const auto& lesson = courses_[activeCourseIdx_].chapters[activeChapterIdx_].lessons[activeLessonIdx_];
        lessonTitle_->setText(lesson.title);
        objectiveLabel_->setText(lesson.objective + QStringLiteral("\n") + lesson.summary);
        if (const auto* ex = currentExercise()) {
            metaLabel_->setText(QObject::tr("Topic: %1 · Difficulty: %2/5 · Type: %3")
                .arg(ex->topic).arg(ex->difficulty).arg(ex->exerciseKind));
            fenLabel_->setText(QObject::tr("Position (FEN): %1").arg(ex->fen));
            attributionLabel_->setText(QObject::tr("Source: %1 · License: %2 · Version: %3")
                .arg(ex->source, ex->license, ex->dataVersion));
            if (exerciseBoard_) {
                if (const auto pos = zelyrachess::chess::Position::fromFen(ex->fen.toStdString())) {
                    exerciseBoard_->loadGame(zelyrachess::game::Game(*pos));
                }
            }
            answerEdit_->setEnabled(true);
            checkBtn_->setEnabled(true);
            if (hintBtn_) hintBtn_->setEnabled(true);
            if (showSolutionBtn_) showSolutionBtn_->setEnabled(true);
            loadBoardBtn_->setEnabled(static_cast<bool>(onLoadPosition_));
        }
        feedbackLabel_->clear();
        answerEdit_->clear();
    }

    void refreshStreakBanner() {
        if (!streakLabel_) return;
        QString rank = german_ ? QStringLiteral("Schach-Entdecker") : QStringLiteral("Chess Explorer");
        if (sessionXp_ >= 200) rank = german_ ? QStringLiteral("Endspiel-Meister") : QStringLiteral("Endgame Master");
        else if (sessionXp_ >= 100) rank = german_ ? QStringLiteral("Taktik-Fuchs") : QStringLiteral("Tactics Fox");
        else if (sessionXp_ >= 50) rank = german_ ? QStringLiteral("Vereinsspieler") : QStringLiteral("Club Player");
        streakLabel_->setText(QStringLiteral("⭐ %1 XP · 🔥 %2× · %3").arg(sessionXp_).arg(sessionStreak_).arg(rank));
    }

    void showCurrentHint() {
        const auto* ex = currentExercise();
        if (!ex) return;
        if (!ex->acceptedMovesUci.isEmpty()) {
            const QString uci = ex->acceptedMovesUci.front();
            const QString fromSq = uci.left(2);
            feedbackLabel_->setText(
                german_ ? QStringLiteral("💡 Tipp: Schau dir genau die Figur auf Feld %1 an (Thema: %2).").arg(fromSq, ex->topic)
                        : QStringLiteral("💡 Hint: Look closely at the piece on square %1 (Topic: %2).").arg(fromSq, ex->topic));
        } else if (!ex->acceptedTextAnswers.isEmpty()) {
            const QString firstChar = ex->acceptedTextAnswers.front().left(1);
            feedbackLabel_->setText(
                german_ ? QStringLiteral("💡 Tipp: Die Antwort beginnt mit „%1…“ (Thema: %2).").arg(firstChar, ex->topic)
                        : QStringLiteral("💡 Hint: The answer starts with \"%1…\" (Topic: %2).").arg(firstChar, ex->topic));
        }
    }

    void playSolutionOnBoard() {
        const auto* ex = currentExercise();
        if (!ex) return;
        if (exerciseBoard_ && !ex->acceptedMovesUci.isEmpty()) {
            if (const auto pos = zelyrachess::chess::Position::fromFen(ex->fen.toStdString())) {
                zelyrachess::game::Game g(*pos);
                if (const auto m = zelyrachess::notation::parseUci(*pos, ex->acceptedMovesUci.front().toStdString())) {
                    (void)g.play(*m);
                    exerciseBoard_->loadGame(g);
                }
            }
        }
        const QString sol = !ex->acceptedMovesUci.isEmpty() ? ex->acceptedMovesUci.front() : ex->acceptedTextAnswers.value(0);
        feedbackLabel_->setText(
            german_ ? QStringLiteral("📘 Lösung (%1): %2").arg(sol, ex->explanation)
                    : QStringLiteral("📘 Solution (%1): %2").arg(sol, ex->explanation));
    }

    void checkCurrentAnswer() {
        const auto* ex = currentExercise();
        if (!ex) return;
        const auto answer = answerEdit_->text().trimmed();
        if (answer.isEmpty()) return;
        const auto& course = courses_[activeCourseIdx_];
        const auto& lesson = course.chapters[activeChapterIdx_].lessons[activeLessonIdx_];
        const bool ok = ex->checkAnswerUci(answer);
        (void)store_.recordAttempt(course.id, lesson.id, ex->id, lesson.exercises.size(), ok);
        QString adjustmentNote;
        if (profileStore_) {
            const auto adj = profileStore_->recordExerciseOutcome(
                profileStore_->activeProfile().id, ex->topic, ex->difficulty, ok);
            if (adj) {
                adjustmentNote = QStringLiteral("\n") + QObject::tr("Difficulty adjusted: %1").arg(adj->reason);
            }
            refreshProfileSummary();
        }
        if (ok) {
            sessionXp_ += 25;
            ++sessionStreak_;
            refreshStreakBanner();
            if (exerciseBoard_ && !ex->acceptedMovesUci.isEmpty()) {
                if (const auto pos = zelyrachess::chess::Position::fromFen(ex->fen.toStdString())) {
                    zelyrachess::game::Game g(*pos);
                    if (const auto m = zelyrachess::notation::parseUci(*pos, ex->acceptedMovesUci.front().toStdString())) {
                        (void)g.play(*m);
                        exerciseBoard_->loadGame(g);
                    }
                }
            }
            feedbackLabel_->setText(QObject::tr("Correct! %1").arg(ex->explanation) + adjustmentNote);
            rebuildTree();
        } else {
            sessionStreak_ = 0;
            refreshStreakBanner();
            feedbackLabel_->setText(QObject::tr("Not the expected answer. Try again or use Hint / Show solution.") + adjustmentNote);
        }
    }

    void selectNextRecommended() {
        const auto rec = store_.nextRecommendedLesson(courses_);
        if (!rec) return;
        for (int ci = 0; ci < tree_->topLevelItemCount(); ++ci) {
            auto* cItem = tree_->topLevelItem(ci);
            for (int chi = 0; chi < cItem->childCount(); ++chi) {
                auto* chItem = cItem->child(chi);
                for (int li = 0; li < chItem->childCount(); ++li) {
                    auto* lItem = chItem->child(li);
                    const auto cIdx = static_cast<std::size_t>(lItem->data(0, Qt::UserRole + 1).toULongLong());
                    const auto chIdx = static_cast<std::size_t>(lItem->data(0, Qt::UserRole + 2).toULongLong());
                    const auto lIdx = static_cast<std::size_t>(lItem->data(0, Qt::UserRole + 3).toULongLong());
                    if (courses_[cIdx].id == rec->courseId
                        && courses_[cIdx].chapters[chIdx].id == rec->chapterId
                        && courses_[cIdx].chapters[chIdx].lessons[lIdx].id == rec->lessonId) {
                        tree_->setCurrentItem(lItem);
                        return;
                    }
                }
            }
        }
    }

    std::vector<learning::LearningCourse> courses_;
    learning::LearningProgressStore& store_;
    std::function<void(const QString& fen)> onLoadPosition_;
    learning::LearnerProfileStore* profileStore_ = nullptr;
    QString progressBaseDir_;
    learning::IndexedTacticsLibrary* tacticsLibrary_ = nullptr;
    learning::HistoricalLessonNoteStore* historicalNotes_ = nullptr;
    std::function<void(const learning::HistoricalGameLesson&, int plyIndex)> onLoadHistoricalGame_;
    bool german_ = true;
    learning::ExamHistoryStore* examHistory_ = nullptr;
    learning::LocalBookLibrary* bookLibrary_ = nullptr;
    learning::BookReaderStore* bookReaderStore_ = nullptr;
    bool updatingProfileUi_ = false;
    std::size_t activeCourseIdx_ = 0;
    std::size_t activeChapterIdx_ = 0;
    std::size_t activeLessonIdx_ = 0;
    std::vector<learning::TacticPuzzleRecord> visibleTactics_;
    std::unique_ptr<learning::HistoricalLessonLibrary> historicalLibrary_;
    std::unique_ptr<learning::ExamQuestionBankStore> examQuestionBank_;
    std::vector<learning::HistoricalGameLesson> historicalLessons_;
    std::vector<std::size_t> visibleHistoricalIndices_;
    std::vector<learning::DiplomaTier> diplomaTiers_;
    std::uint64_t activeExamSeed_ = 2026;
    std::vector<learning::ExamQuestion> activeExamQuestions_;
    std::map<QString, QString> activeExamAnswers_;
    QDateTime activeExamStartedUtc_;
    std::vector<std::size_t> visibleBookIndices_;
    int sessionXp_ = 0;
    int sessionStreak_ = 0;

    QTabWidget* tabs_ = nullptr;
    QComboBox* profileCombo_ = nullptr;
    QPushButton* addProfileBtn_ = nullptr;
    QPushButton* placementBtn_ = nullptr;
    QPushButton* goalsBtn_ = nullptr;
    QLabel* profileSummaryLabel_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QLabel* streakLabel_ = nullptr;
    QPushButton* nextBtn_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* lessonTitle_ = nullptr;
    QLabel* metaLabel_ = nullptr;
    QLabel* objectiveLabel_ = nullptr;
    QLabel* fenLabel_ = nullptr;
    Board* exerciseBoard_ = nullptr;
    QLineEdit* answerEdit_ = nullptr;
    QPushButton* checkBtn_ = nullptr;
    QPushButton* hintBtn_ = nullptr;
    QPushButton* showSolutionBtn_ = nullptr;
    QPushButton* loadBoardBtn_ = nullptr;
    QLabel* feedbackLabel_ = nullptr;
    QLabel* attributionLabel_ = nullptr;

    QPushButton* tacticsImportBtn_ = nullptr;
    QComboBox* tacticsThemeCombo_ = nullptr;
    QComboBox* tacticsPhaseCombo_ = nullptr;
    QSpinBox* tacticsMinRating_ = nullptr;
    QSpinBox* tacticsMaxRating_ = nullptr;
    QLabel* tacticsStatusLabel_ = nullptr;
    QListWidget* tacticsList_ = nullptr;

    QLineEdit* histSearchEdit_ = nullptr;
    QLabel* histCountLabel_ = nullptr;
    QComboBox* histLessonCombo_ = nullptr;
    QListWidget* histChaptersList_ = nullptr;
    QLabel* histSummaryLabel_ = nullptr;
    QLabel* histCommentaryLabel_ = nullptr;
    QLabel* histVariationLabel_ = nullptr;
    QCheckBox* histBookmarkCheck_ = nullptr;
    QPlainTextEdit* histPrivateNoteEdit_ = nullptr;
    QLabel* histAttributionLabel_ = nullptr;

    QComboBox* diplomaTierCombo_ = nullptr;
    QSpinBox* examSeedSpin_ = nullptr;
    QPushButton* diplomaExportBtn_ = nullptr;
    QLabel* diplomaInfoLabel_ = nullptr;
    QListWidget* examQuestionList_ = nullptr;
    QLabel* examPromptLabel_ = nullptr;
    QLabel* examFenLabel_ = nullptr;
    Board* examBoard_ = nullptr;
    QLineEdit* examAnswerEdit_ = nullptr;
    QLabel* examResultLabel_ = nullptr;

    QComboBox* bookLangCombo_ = nullptr;
    QLineEdit* bookSearchEdit_ = nullptr;
    QLabel* bookStatusLabel_ = nullptr;
    QListWidget* bookList_ = nullptr;
    QLabel* bookMetaLabel_ = nullptr;
};

} // namespace zelyrachess::ui
