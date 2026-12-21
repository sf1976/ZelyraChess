#pragma once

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
                         bool german = true)
        : QDialog(parent), courses_(std::move(courses)), store_(store),
          onLoadPosition_(std::move(onLoadPosition)),
          profileStore_(profileStore), progressBaseDir_(std::move(progressBaseDir)),
          tacticsLibrary_(tacticsLibrary), historicalNotes_(historicalNotes),
          onLoadHistoricalGame_(std::move(onLoadHistoricalGame)), german_(german) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("learningCenterDialog"));
        setWindowTitle(QObject::tr("Learning center"));
        setAccessibleName(QObject::tr("ZelyraChess Learning Center"));
        setAccessibleDescription(QObject::tr("Offline chess courses, learning paths, tactics library, historical teaching games, learner profiles, and interactive exercises."));
        resize(1080, 680);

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
        tree_->setMinimumWidth(420);
        tree_->setColumnWidth(0, 300);

        auto* detailPane = new QWidget(splitter);
        auto* detailLayout = new QVBoxLayout(detailPane);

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
        detailLayout->addWidget(fenLabel_);

        auto* answerRow = new QHBoxLayout();
        answerEdit_ = new QLineEdit(detailPane);
        answerEdit_->setObjectName(QStringLiteral("learningAnswerEdit"));
        answerEdit_->setAccessibleName(QObject::tr("Enter move or exercise answer"));
        answerEdit_->setPlaceholderText(QObject::tr("Enter move (UCI/SAN, e.g. d1d8, O-O) or answer and press Enter"));
        checkBtn_ = new QPushButton(QObject::tr("Check answer"), detailPane);
        checkBtn_->setObjectName(QStringLiteral("learningCheckButton"));
        checkBtn_->setAccessibleName(QObject::tr("Verify entered answer against chess core"));
        loadBoardBtn_ = new QPushButton(QObject::tr("Load on board"), detailPane);
        loadBoardBtn_->setObjectName(QStringLiteral("learningLoadBoardButton"));
        loadBoardBtn_->setAccessibleName(QObject::tr("Load exercise position onto the main board"));
        answerRow->addWidget(answerEdit_, 1);
        answerRow->addWidget(checkBtn_);
        answerRow->addWidget(loadBoardBtn_);
        detailLayout->addLayout(answerRow);

        feedbackLabel_ = new QLabel(detailPane);
        feedbackLabel_->setObjectName(QStringLiteral("learningFeedbackLabel"));
        feedbackLabel_->setAccessibleName(QObject::tr("Exercise feedback and explanation"));
        feedbackLabel_->setWordWrap(true);
        detailLayout->addWidget(feedbackLabel_);

        attributionLabel_ = new QLabel(detailPane);
        attributionLabel_->setObjectName(QStringLiteral("learningAttributionLabel"));
        attributionLabel_->setAccessibleName(QObject::tr("Exercise source, license, and version"));
        attributionLabel_->setWordWrap(true);
        detailLayout->addWidget(attributionLabel_);
        detailLayout->addStretch(1);

        splitter->addWidget(tree_);
        splitter->addWidget(detailPane);
        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 2);
        coursesLayout->addWidget(splitter, 1);
        tabs_->addTab(coursesTab, QObject::tr("Courses & Training"));

        // ===== TAB 2: Indexed Tactics Library (Lichess CSV Import, 1.5.4) =====
        if (tacticsLibrary_) {
            buildTacticsTab();
        }

        // ===== TAB 3: Historical Teaching Games (1.5.7) =====
        buildHistoricalTab();

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
        root->addWidget(buttons);

        QObject::connect(tree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* current) {
            onTreeSelectionChanged(current);
        });
        QObject::connect(checkBtn_, &QPushButton::clicked, this, [this] { checkCurrentAnswer(); });
        QObject::connect(answerEdit_, &QLineEdit::returnPressed, this, [this] { checkCurrentAnswer(); });
        QObject::connect(nextBtn_, &QPushButton::clicked, this, [this] { selectNextRecommended(); });
        QObject::connect(loadBoardBtn_, &QPushButton::clicked, this, [this] {
            if (const auto* ex = currentExercise(); ex && onLoadPosition_) {
                onLoadPosition_(ex->fen);
            }
        });

        rebuildProfileCombo();
        refreshProfileSummary();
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

        filterBar->addWidget(tacticsImportBtn_);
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
            100);
        tacticsList_->clear();
        for (const auto& rec : visibleTactics_) {
            tacticsList_->addItem(QStringLiteral("%1 · Rating %2 · %3 · %4 [%5]")
                .arg(rec.id)
                .arg(rec.rating)
                .arg(rec.gamePhase, rec.themes.join(QStringLiteral(", ")), rec.license));
        }
        if (tacticsStatusLabel_->text().isEmpty()) {
            tacticsStatusLabel_->setText(
                QObject::tr("Indexed puzzles: %1 (showing %2). Import a local Lichess CSV file to expand.")
                    .arg(static_cast<qulonglong>(tacticsLibrary_->size()))
                    .arg(static_cast<qulonglong>(visibleTactics_.size())));
        }
    }

    void buildHistoricalTab() {
        historicalLessons_ = learning::builtInHistoricalLessons(german_);
        auto* tab = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(tab);

        auto* topRow = new QHBoxLayout();
        histLessonCombo_ = new QComboBox(tab);
        histLessonCombo_->setObjectName(QStringLiteral("historicalLessonCombo"));
        for (const auto& l : historicalLessons_) {
            histLessonCombo_->addItem(QStringLiteral("%1 (%2)").arg(l.title).arg(l.year), l.id);
        }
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
            if (li < 0 || static_cast<std::size_t>(li) >= historicalLessons_.size()) return;
            const auto& lesson = historicalLessons_[static_cast<std::size_t>(li)];
            if (ci < 0 || static_cast<std::size_t>(ci) >= lesson.chapters.size()) return;
            const int ply = lesson.chapters[static_cast<std::size_t>(ci)].plyIndex;
            (void)historicalNotes_->saveNote(lesson.id, ply, histBookmarkCheck_->isChecked(), histPrivateNoteEdit_->toPlainText());
        });
        QObject::connect(openBoardBtn, &QPushButton::clicked, this, [this] {
            const int li = histLessonCombo_->currentIndex();
            if (li < 0 || static_cast<std::size_t>(li) >= historicalLessons_.size() || !onLoadHistoricalGame_) return;
            const auto& lesson = historicalLessons_[static_cast<std::size_t>(li)];
            const int ci = histChaptersList_->currentRow();
            const int ply = (ci >= 0 && static_cast<std::size_t>(ci) < lesson.chapters.size())
                ? lesson.chapters[static_cast<std::size_t>(ci)].plyIndex : 0;
            onLoadHistoricalGame_(lesson, ply);
        });

        refreshHistoricalLesson();
        tabs_->addTab(tab, QObject::tr("Historical Teaching Games"));
    }

    void refreshHistoricalLesson() {
        const int li = histLessonCombo_->currentIndex();
        if (li < 0 || static_cast<std::size_t>(li) >= historicalLessons_.size()) return;
        const auto& lesson = historicalLessons_[static_cast<std::size_t>(li)];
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
        if (li < 0 || static_cast<std::size_t>(li) >= historicalLessons_.size()) return;
        const auto& lesson = historicalLessons_[static_cast<std::size_t>(li)];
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
            answerEdit_->setEnabled(true);
            checkBtn_->setEnabled(true);
            loadBoardBtn_->setEnabled(static_cast<bool>(onLoadPosition_));
        }
        feedbackLabel_->clear();
        answerEdit_->clear();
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
            feedbackLabel_->setText(QObject::tr("Correct! %1").arg(ex->explanation) + adjustmentNote);
            rebuildTree();
        } else {
            feedbackLabel_->setText(QObject::tr("Not the expected answer. Try again or inspect the position on the board.") + adjustmentNote);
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
    bool updatingProfileUi_ = false;
    std::size_t activeCourseIdx_ = 0;
    std::size_t activeChapterIdx_ = 0;
    std::size_t activeLessonIdx_ = 0;
    std::vector<learning::TacticPuzzleRecord> visibleTactics_;
    std::vector<learning::HistoricalGameLesson> historicalLessons_;

    QTabWidget* tabs_ = nullptr;
    QComboBox* profileCombo_ = nullptr;
    QPushButton* addProfileBtn_ = nullptr;
    QPushButton* placementBtn_ = nullptr;
    QPushButton* goalsBtn_ = nullptr;
    QLabel* profileSummaryLabel_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QPushButton* nextBtn_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* lessonTitle_ = nullptr;
    QLabel* metaLabel_ = nullptr;
    QLabel* objectiveLabel_ = nullptr;
    QLabel* fenLabel_ = nullptr;
    QLineEdit* answerEdit_ = nullptr;
    QPushButton* checkBtn_ = nullptr;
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

    QComboBox* histLessonCombo_ = nullptr;
    QListWidget* histChaptersList_ = nullptr;
    QLabel* histSummaryLabel_ = nullptr;
    QLabel* histCommentaryLabel_ = nullptr;
    QLabel* histVariationLabel_ = nullptr;
    QCheckBox* histBookmarkCheck_ = nullptr;
    QPlainTextEdit* histPrivateNoteEdit_ = nullptr;
    QLabel* histAttributionLabel_ = nullptr;
};

} // namespace zelyrachess::ui
