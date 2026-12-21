#pragma once

#include "learning/learning_model.h"
#include "ui/widgets/dialog_window.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <functional>
#include <vector>

namespace zelyrachess::ui {

// 1.5.1 & 1.5.10: Offline, keyboard-navigable, screenreader-accessible Learning Center.
class LearningCenterDialog final : public QDialog {
public:
    LearningCenterDialog(std::vector<learning::LearningCourse> courses,
                         learning::LearningProgressStore& store,
                         std::function<void(const QString& fen)> onLoadPosition = {},
                         QWidget* parent = nullptr)
        : QDialog(parent), courses_(std::move(courses)), store_(store), onLoadPosition_(std::move(onLoadPosition)) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("learningCenterDialog"));
        setWindowTitle(QObject::tr("Learning center"));
        setAccessibleName(QObject::tr("ZelyraChess Learning Center"));
        setAccessibleDescription(QObject::tr("Offline chess courses, learning paths, progress tracking, and interactive exercises."));
        resize(880, 560);

        auto* root = new QVBoxLayout(this);

        // Top progress & next-lesson bar
        auto* topBar = new QHBoxLayout();
        progressBar_ = new QProgressBar(this);
        progressBar_->setObjectName(QStringLiteral("learningProgressBar"));
        progressBar_->setAccessibleName(QObject::tr("Course completion progress"));
        topBar->addWidget(progressBar_, 1);

        nextBtn_ = new QPushButton(QObject::tr("Next lesson"), this);
        nextBtn_->setObjectName(QStringLiteral("learningNextLessonButton"));
        nextBtn_->setAccessibleName(QObject::tr("Jump to next recommended or due review lesson"));
        topBar->addWidget(nextBtn_);
        root->addLayout(topBar);

        auto* splitter = new QSplitter(Qt::Horizontal, this);
        tree_ = new QTreeWidget(splitter);
        tree_->setObjectName(QStringLiteral("learningCourseTree"));
        tree_->setAccessibleName(QObject::tr("Course and lesson navigation"));
        tree_->setHeaderLabels({QObject::tr("Course / Lesson"), QObject::tr("Status")});
        tree_->setMinimumWidth(280);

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
        answerEdit_->setAccessibleName(QObject::tr("Enter UCI move answer"));
        answerEdit_->setPlaceholderText(QObject::tr("Enter UCI move (e.g. d1d8 or e7e8q) and press Enter"));
        checkBtn_ = new QPushButton(QObject::tr("Check move"), detailPane);
        checkBtn_->setObjectName(QStringLiteral("learningCheckButton"));
        checkBtn_->setAccessibleName(QObject::tr("Verify entered move against chess core"));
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
        root->addWidget(splitter, 1);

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

        rebuildTree();
        selectNextRecommended();
    }

private:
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
        if (ok) {
            feedbackLabel_->setText(QObject::tr("Correct! %1").arg(ex->explanation));
            rebuildTree();
        } else {
            feedbackLabel_->setText(QObject::tr("Not the expected move. Try again or inspect the position on the board."));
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
    std::size_t activeCourseIdx_ = 0;
    std::size_t activeChapterIdx_ = 0;
    std::size_t activeLessonIdx_ = 0;

    QProgressBar* progressBar_ = nullptr;
    QPushButton* nextBtn_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* lessonTitle_ = nullptr;
    QLabel* objectiveLabel_ = nullptr;
    QLabel* fenLabel_ = nullptr;
    QLineEdit* answerEdit_ = nullptr;
    QPushButton* checkBtn_ = nullptr;
    QPushButton* loadBoardBtn_ = nullptr;
    QLabel* feedbackLabel_ = nullptr;
    QLabel* attributionLabel_ = nullptr;
};

} // namespace zelyrachess::ui
