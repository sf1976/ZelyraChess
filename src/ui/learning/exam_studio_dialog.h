#pragma once

#include "learning/exam_editor_store.h"
#include "ui/widgets/dialog_window.h"

#include <QComboBox>
#include <QDialog>
#include <QEvent>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <functional>

namespace zelyrachess::ui {

class ExamStudioDialog final : public QDialog {
public:
    explicit ExamStudioDialog(
        QString storagePath,
        std::function<void(const chess::Position&)> openPositionOnMainBoard,
        std::function<void(bool locked)> setExamEngineLock,
        QWidget* parent = nullptr)
        : QDialog(parent)
        , store_(std::move(storagePath))
        , openPositionOnMainBoard_(std::move(openPositionOnMainBoard))
        , setExamEngineLock_(std::move(setExamEngineLock))
        , examTimer_(new QTimer(this)) {
        setObjectName(QStringLiteral("examStudioDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Exam Editor, Weighted Question Pools & Exam Mode"));
        resize(1060, 700);
        enableDialogMaximizing(*this);

        (void)store_.load();

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(10);

        auto* notice = new QLabel(
            QObject::tr("<b>Offline integrity boundary:</b> The local exam mode logs answers, elapsed time, and window focus loss inside ZelyraChess "
                        "and locks local engine analysis during an active session. It cannot prevent external aids (other devices, books, or external engines)."),
            this);
        notice->setWordWrap(true);
        notice->setStyleSheet(QStringLiteral("padding: 8px 10px; border-radius: 6px; background: rgba(40, 122, 80, 0.12);"));
        root->addWidget(notice);

        tabs_ = new QTabWidget(this);
        tabs_->setObjectName(QStringLiteral("examStudioTabs"));
        root->addWidget(tabs_, 1);

        buildEditorTab();
        buildLiveExamTab();
        buildGradingTab();
        buildPrintTab();

        statusLabel_ = new QLabel(QObject::tr("Exam studio storage: %1").arg(store_.storagePath()), this);
        statusLabel_->setWordWrap(true);
        root->addWidget(statusLabel_);

        examTimer_->setInterval(1000);
        connect(examTimer_, &QTimer::timeout, this, [this] { onExamTimerTick(); });

        refreshAll();
    }

    ~ExamStudioDialog() override {
        if (examRunning_ && setExamEngineLock_) setExamEngineLock_(false);
    }

protected:
    bool event(QEvent* ev) override {
        if (examRunning_ && activeAttempt_.has_value()) {
            if (ev->type() == QEvent::WindowDeactivate) {
                ++activeAttempt_->focusLossCount;
                activeAttempt_->auditLog.push_back({
                    QDateTime::currentDateTimeUtc().toString(Qt::ISODate),
                    QStringLiteral("FocusLost"),
                    QStringLiteral("Exam window lost focus (count=%1)").arg(activeAttempt_->focusLossCount),
                });
                updateLiveExamHeader();
            } else if (ev->type() == QEvent::WindowActivate) {
                activeAttempt_->auditLog.push_back({
                    QDateTime::currentDateTimeUtc().toString(Qt::ISODate),
                    QStringLiteral("FocusRegained"),
                    QStringLiteral("Exam window regained focus"),
                });
            }
        }
        return QDialog::event(ev);
    }

private:
    learning::CustomExamBlueprint* currentBlueprint() {
        const int idx = bpCombo_->currentIndex();
        if (idx < 0 || idx >= static_cast<int>(store_.blueprints().size())) return nullptr;
        return &store_.blueprints()[static_cast<std::size_t>(idx)];
    }

    void buildEditorTab() {
        auto* page = new QWidget(tabs_);
        auto* lay = new QVBoxLayout(page);

        auto* topRow = new QHBoxLayout();
        bpCombo_ = new QComboBox(page);
        bpCombo_->setObjectName(QStringLiteral("examBlueprintCombo"));
        connect(bpCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { refreshEditorTables(); });
        auto* newBpBtn = new QPushButton(QObject::tr("New exam…"), page);
        auto* freezeBtn = new QPushButton(QObject::tr("Freeze new revision"), page);
        auto* addPoolBtn = new QPushButton(QObject::tr("Add weighted pool…"), page);
        auto* addQBtn = new QPushButton(QObject::tr("Add question…"), page);
        connect(newBpBtn, &QPushButton::clicked, this, [this] { promptNewBlueprint(); });
        connect(freezeBtn, &QPushButton::clicked, this, [this] { freezeRevision(); });
        connect(addPoolBtn, &QPushButton::clicked, this, [this] { promptAddPool(); });
        connect(addQBtn, &QPushButton::clicked, this, [this] { promptAddQuestion(); });
        topRow->addWidget(new QLabel(QObject::tr("Exam:"), page));
        topRow->addWidget(bpCombo_, 1);
        topRow->addWidget(newBpBtn);
        topRow->addWidget(freezeBtn);
        topRow->addWidget(addPoolBtn);
        topRow->addWidget(addQBtn);
        lay->addLayout(topRow);

        bpMetaLabel_ = new QLabel(page);
        lay->addWidget(bpMetaLabel_);

        poolsTable_ = new QTableWidget(0, 5, page);
        poolsTable_->setHorizontalHeaderLabels({QObject::tr("Pool"), QObject::tr("Topic"), QObject::tr("Weight"), QObject::tr("Draw count"), QObject::tr("Questions")});
        poolsTable_->verticalHeader()->hide();
        poolsTable_->horizontalHeader()->setStretchLastSection(true);
        poolsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        poolsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        poolsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        poolsTable_->setMaximumHeight(160);
        connect(poolsTable_, &QTableWidget::currentCellChanged, this, [this](int, int, int, int) { refreshQuestionsTable(); });
        lay->addWidget(poolsTable_);

        questionsTable_ = new QTableWidget(0, 5, page);
        questionsTable_->setHorizontalHeaderLabels({QObject::tr("ID"), QObject::tr("Type"), QObject::tr("Weight"), QObject::tr("FEN"), QObject::tr("Prompt")});
        questionsTable_->verticalHeader()->hide();
        questionsTable_->horizontalHeader()->setStretchLastSection(true);
        questionsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        lay->addWidget(questionsTable_, 1);

        tabs_->addTab(page, QObject::tr("Exam Editor & Pools"));
    }

    void buildLiveExamTab() {
        auto* page = new QWidget(tabs_);
        auto* lay = new QVBoxLayout(page);

        auto* startRow = new QHBoxLayout();
        candidateEdit_ = new QLineEdit(page);
        candidateEdit_->setPlaceholderText(QObject::tr("Candidate name…"));
        seedSpin_ = new QSpinBox(page);
        seedSpin_->setRange(1, 999999999);
        seedSpin_->setValue(20261222);
        seedSpin_->setPrefix(QObject::tr("Seed: "));
        startExamBtn_ = new QPushButton(QObject::tr("Start logged exam"), page);
        startExamBtn_->setObjectName(QStringLiteral("examStartBtn"));
        submitExamBtn_ = new QPushButton(QObject::tr("Submit & auto-grade"), page);
        submitExamBtn_->setEnabled(false);
        connect(startExamBtn_, &QPushButton::clicked, this, [this] { startLoggedExam(); });
        connect(submitExamBtn_, &QPushButton::clicked, this, [this] { finishLoggedExam(); });
        startRow->addWidget(candidateEdit_, 1);
        startRow->addWidget(seedSpin_);
        startRow->addWidget(startExamBtn_);
        startRow->addWidget(submitExamBtn_);
        lay->addLayout(startRow);

        liveHeaderLabel_ = new QLabel(QObject::tr("Not started. Select an exam and click 'Start logged exam'."), page);
        liveHeaderLabel_->setStyleSheet(QStringLiteral("font-weight: 700;"));
        lay->addWidget(liveHeaderLabel_);

        liveTable_ = new QTableWidget(0, 4, page);
        liveTable_->setHorizontalHeaderLabels({QObject::tr("#"), QObject::tr("Max Pts"), QObject::tr("Prompt"), QObject::tr("Your Answer (Text / SAN / UCI)")});
        liveTable_->verticalHeader()->hide();
        liveTable_->horizontalHeader()->setStretchLastSection(true);
        lay->addWidget(liveTable_, 1);

        auto* showPosBtn = new QPushButton(QObject::tr("Show selected question position on main board"), page);
        connect(showPosBtn, &QPushButton::clicked, this, [this] {
            const int row = liveTable_->currentRow();
            if (row < 0 || row >= static_cast<int>(drawnQuestions_.size()) || !openPositionOnMainBoard_) return;
            const auto& fen = drawnQuestions_[static_cast<std::size_t>(row)].question.fen;
            if (!fen.isEmpty()) {
                if (const auto pos = chess::Position::fromFen(fen.toStdString())) openPositionOnMainBoard_(*pos);
            }
        });
        lay->addWidget(showPosBtn);

        tabs_->addTab(page, QObject::tr("Logged Exam Mode"));
    }

    void buildGradingTab() {
        auto* page = new QWidget(tabs_);
        auto* lay = new QVBoxLayout(page);

        attemptsTable_ = new QTableWidget(0, 7, page);
        attemptsTable_->setHorizontalHeaderLabels({
            QObject::tr("Candidate"), QObject::tr("Exam"), QObject::tr("Rev / Seed"),
            QObject::tr("Score"), QObject::tr("Status"), QObject::tr("Focus Losses"), QObject::tr("Submitted")});
        attemptsTable_->verticalHeader()->hide();
        attemptsTable_->horizontalHeader()->setStretchLastSection(true);
        attemptsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        attemptsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        attemptsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        attemptsTable_->setMaximumHeight(180);
        connect(attemptsTable_, &QTableWidget::currentCellChanged, this, [this](int, int, int, int) { refreshAttemptAnswers(); });
        lay->addWidget(attemptsTable_);

        answersTable_ = new QTableWidget(0, 6, page);
        answersTable_->setHorizontalHeaderLabels({
            QObject::tr("Question ID"), QObject::tr("Submitted"), QObject::tr("Auto Pts"),
            QObject::tr("Manual Override"), QObject::tr("Max Pts"), QObject::tr("Coach Note")});
        answersTable_->verticalHeader()->hide();
        answersTable_->horizontalHeader()->setStretchLastSection(true);
        answersTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        answersTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        answersTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        lay->addWidget(answersTable_, 1);

        auto* regradeBtn = new QPushButton(QObject::tr("Manual re-grade selected answer…"), page);
        connect(regradeBtn, &QPushButton::clicked, this, [this] { promptManualRegrade(); });
        lay->addWidget(regradeBtn);

        tabs_->addTab(page, QObject::tr("Manual Re-grading & Audit Log"));
    }

    void buildPrintTab() {
        auto* page = new QWidget(tabs_);
        auto* lay = new QVBoxLayout(page);

        auto* box = new QGroupBox(QObject::tr("Printable Reproducible Exam Papers (PDF & HTML)"), page);
        auto* v = new QVBoxLayout(box);
        printSeedSpin_ = new QSpinBox(box);
        printSeedSpin_->setRange(1, 999999999);
        printSeedSpin_->setValue(20261222);
        printSeedSpin_->setPrefix(QObject::tr("Draw seed: "));
        v->addWidget(printSeedSpin_);

        auto* row = new QHBoxLayout();
        auto* pdfStudentBtn = new QPushButton(QObject::tr("Export exam paper (PDF)…"), box);
        auto* pdfKeyBtn = new QPushButton(QObject::tr("Export answer key (PDF)…"), box);
        auto* htmlBtn = new QPushButton(QObject::tr("Export exam paper (HTML)…"), box);
        connect(pdfStudentBtn, &QPushButton::clicked, this, [this] { doExportPaper(true, false); });
        connect(pdfKeyBtn, &QPushButton::clicked, this, [this] { doExportPaper(true, true); });
        connect(htmlBtn, &QPushButton::clicked, this, [this] { doExportPaper(false, false); });
        row->addWidget(pdfStudentBtn);
        row->addWidget(pdfKeyBtn);
        row->addWidget(htmlBtn);
        v->addLayout(row);
        lay->addWidget(box);
        lay->addStretch(1);

        tabs_->addTab(page, QObject::tr("Printable Exam Papers"));
    }

    void promptNewBlueprint() {
        bool ok = false;
        const QString title = QInputDialog::getText(this, QObject::tr("New Exam"), QObject::tr("Exam title:"), QLineEdit::Normal, {}, &ok);
        if (!ok || title.trimmed().isEmpty()) return;
        learning::CustomExamBlueprint bp;
        bp.id = QStringLiteral("bp_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(10);
        bp.title = title.trimmed();
        bp.author = QStringLiteral("Coach");
        bp.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        bp.revisionHash = bp.computeRevisionHash();
        store_.blueprints().push_back(std::move(bp));
        (void)store_.save();
        refreshAll();
        bpCombo_->setCurrentIndex(static_cast<int>(store_.blueprints().size()) - 1);
    }

    void freezeRevision() {
        auto* bp = currentBlueprint();
        if (!bp) return;
        bp->freezeNewRevision();
        (void)store_.save();
        refreshEditorTables();
        statusLabel_->setText(QObject::tr("Frozen revision v%1 (SHA-256 %2…)").arg(bp->revision).arg(bp->revisionHash.left(12)));
    }

    void promptAddPool() {
        auto* bp = currentBlueprint();
        if (!bp) return;
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Add Weighted Question Pool"));
        auto* form = new QFormLayout(&dlg);
        auto* nameEdit = new QLineEdit(&dlg);
        auto* topicEdit = new QLineEdit(QStringLiteral("tactics"), &dlg);
        auto* weightSpin = new QSpinBox(&dlg); weightSpin->setRange(1, 20); weightSpin->setValue(1);
        auto* drawSpin = new QSpinBox(&dlg); drawSpin->setRange(1, 50); drawSpin->setValue(2);
        form->addRow(QObject::tr("Pool name"), nameEdit);
        form->addRow(QObject::tr("Topic"), topicEdit);
        form->addRow(QObject::tr("Weight multiplier"), weightSpin);
        form->addRow(QObject::tr("Questions drawn per exam"), drawSpin);
        auto* ok = new QPushButton(QObject::tr("Add"), &dlg);
        connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
        form->addRow(ok);
        if (dlg.exec() != QDialog::Accepted || nameEdit->text().trimmed().isEmpty()) return;
        learning::WeightedQuestionPool p;
        p.id = QStringLiteral("pool_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
        p.name = nameEdit->text().trimmed();
        p.topic = topicEdit->text().trimmed();
        p.poolWeight = static_cast<double>(weightSpin->value());
        p.drawCount = drawSpin->value();
        bp->pools.push_back(std::move(p));
        bp->revisionHash = bp->computeRevisionHash();
        (void)store_.save();
        refreshEditorTables();
    }

    void promptAddQuestion() {
        auto* bp = currentBlueprint();
        const int poolRow = poolsTable_->currentRow();
        if (!bp || poolRow < 0 || poolRow >= static_cast<int>(bp->pools.size())) {
            QMessageBox::information(this, QObject::tr("Select pool"), QObject::tr("Select a question pool first."));
            return;
        }
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Add Exam Question"));
        dlg.resize(560, 420);
        auto* form = new QFormLayout(&dlg);
        auto* typeCombo = new QComboBox(&dlg);
        typeCombo->addItem(QObject::tr("Rule question (Text)"), static_cast<int>(learning::QuestionType::Rule));
        typeCombo->addItem(QObject::tr("Single best move (FEN + UCI)"), static_cast<int>(learning::QuestionType::SingleMove));
        typeCombo->addItem(QObject::tr("Move sequence (FEN + UCI sequence)"), static_cast<int>(learning::QuestionType::MoveSequence));
        auto* promptEdit = new QLineEdit(&dlg);
        auto* fenEdit = new QLineEdit(&dlg);
        fenEdit->setPlaceholderText(QObject::tr("Required for SingleMove / MoveSequence"));
        auto* answerEdit = new QLineEdit(&dlg);
        answerEdit->setPlaceholderText(QObject::tr("Rule: semicolon-separated answers; Move: UCI e.g. e1e8; Sequence: e2e4 e7e5"));
        auto* weightSpin = new QSpinBox(&dlg); weightSpin->setRange(1, 20); weightSpin->setValue(1);
        auto* explEdit = new QLineEdit(&dlg);
        form->addRow(QObject::tr("Question type"), typeCombo);
        form->addRow(QObject::tr("Prompt"), promptEdit);
        form->addRow(QObject::tr("Position FEN"), fenEdit);
        form->addRow(QObject::tr("Expected answer(s)"), answerEdit);
        form->addRow(QObject::tr("Question weight"), weightSpin);
        form->addRow(QObject::tr("Explanation"), explEdit);
        auto* ok = new QPushButton(QObject::tr("Validate & Add"), &dlg);
        connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
        form->addRow(ok);

        if (dlg.exec() != QDialog::Accepted) return;
        learning::ExamQuestion q;
        q.id = QStringLiteral("q_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
        q.type = static_cast<learning::QuestionType>(typeCombo->currentData().toInt());
        q.prompt = promptEdit->text().trimmed();
        q.fen = fenEdit->text().trimmed();
        q.weight = static_cast<double>(weightSpin->value());
        q.explanation = explEdit->text().trimmed();
        q.source = bp->author.isEmpty() ? QStringLiteral("Local Coach") : bp->author;
        q.license = QStringLiteral("CC-BY-SA-4.0");
        if (q.type == learning::QuestionType::Rule || q.type == learning::QuestionType::Text) {
            q.acceptedTextAnswers = answerEdit->text().split(QLatin1Char(';'), Qt::SkipEmptyParts);
        } else if (q.type == learning::QuestionType::SingleMove) {
            q.acceptedSingleMovesUci = answerEdit->text().split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
        } else if (q.type == learning::QuestionType::MoveSequence) {
            q.expectedMoveSequenceUci = answerEdit->text().split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
        }
        QString err;
        if (!q.validateAgainstCore(&err)) {
            QMessageBox::warning(this, QObject::tr("Validation failed"), err);
            return;
        }
        bp->pools[static_cast<std::size_t>(poolRow)].questions.push_back(std::move(q));
        bp->revisionHash = bp->computeRevisionHash();
        (void)store_.save();
        refreshEditorTables();
    }

    void startLoggedExam() {
        auto* bp = currentBlueprint();
        if (!bp) return;
        const auto seed = static_cast<std::uint64_t>(seedSpin_->value());
        drawnQuestions_ = learning::ExamEditorStore::drawDeterministicPaper(*bp, seed);
        if (drawnQuestions_.empty()) {
            QMessageBox::information(this, QObject::tr("Empty exam"), QObject::tr("Add at least one pool with questions first."));
            return;
        }
        learning::ExamAttemptRecord att;
        att.attemptId = QStringLiteral("att_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(10);
        att.blueprintId = bp->id;
        att.blueprintTitle = bp->title;
        att.blueprintRevision = bp->revision;
        att.revisionHash = bp->revisionHash;
        att.seed = seed;
        att.candidateName = candidateEdit_->text().trimmed().isEmpty() ? QObject::tr("Anonymous Candidate") : candidateEdit_->text().trimmed();
        att.startedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        att.passThresholdPercent = bp->passThresholdPercent;
        att.offlineBoundaryNotice = QString::fromLatin1(learning::ExamEditorStore::kOfflineBoundaryNotice);
        att.auditLog.push_back({att.startedUtc, QStringLiteral("Started"),
            QStringLiteral("Rev v%1, Seed %2, %3 questions").arg(bp->revision).arg(static_cast<qulonglong>(seed)).arg(drawnQuestions_.size())});

        activeAttempt_ = std::move(att);
        remainingSeconds_ = bp->timeLimitMinutes * 60;
        examRunning_ = true;
        if (setExamEngineLock_) setExamEngineLock_(true);
        startExamBtn_->setEnabled(false);
        submitExamBtn_->setEnabled(true);

        liveTable_->setRowCount(static_cast<int>(drawnQuestions_.size()));
        for (int r = 0; r < static_cast<int>(drawnQuestions_.size()); ++r) {
            const auto& d = drawnQuestions_[static_cast<std::size_t>(r)];
            auto* numItem = new QTableWidgetItem(QString::number(r + 1));
            auto* ptsItem = new QTableWidgetItem(QString::number(d.effectiveMaxPoints, 'f', 1));
            auto* prmItem = new QTableWidgetItem(d.question.prompt);
            numItem->setFlags(numItem->flags() & ~Qt::ItemIsEditable);
            ptsItem->setFlags(ptsItem->flags() & ~Qt::ItemIsEditable);
            prmItem->setFlags(prmItem->flags() & ~Qt::ItemIsEditable);
            liveTable_->setItem(r, 0, numItem);
            liveTable_->setItem(r, 1, ptsItem);
            liveTable_->setItem(r, 2, prmItem);
            liveTable_->setItem(r, 3, new QTableWidgetItem());
        }
        examTimer_->start();
        updateLiveExamHeader();
    }

    void onExamTimerTick() {
        if (!examRunning_) return;
        --remainingSeconds_;
        updateLiveExamHeader();
        if (remainingSeconds_ <= 0) finishLoggedExam();
    }

    void updateLiveExamHeader() {
        if (!activeAttempt_) return;
        const int mins = std::max(0, remainingSeconds_) / 60;
        const int secs = std::max(0, remainingSeconds_) % 60;
        liveHeaderLabel_->setText(
            QObject::tr("ACTIVE EXAM: %1  |  Time left: %2:%3  |  Focus losses logged: %4")
                .arg(activeAttempt_->blueprintTitle)
                .arg(mins, 2, 10, QLatin1Char('0'))
                .arg(secs, 2, 10, QLatin1Char('0'))
                .arg(activeAttempt_->focusLossCount));
    }

    void finishLoggedExam() {
        if (!examRunning_ || !activeAttempt_) return;
        examTimer_->stop();
        examRunning_ = false;
        if (setExamEngineLock_) setExamEngineLock_(false);
        startExamBtn_->setEnabled(true);
        submitExamBtn_->setEnabled(false);

        activeAttempt_->submittedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        activeAttempt_->answers.clear();
        for (int r = 0; r < static_cast<int>(drawnQuestions_.size()); ++r) {
            const auto& d = drawnQuestions_[static_cast<std::size_t>(r)];
            const QString submitted = liveTable_->item(r, 3) ? liveTable_->item(r, 3)->text().trimmed() : QString{};
            const double autoPts = learning::ExamEditorStore::evaluateAutoAnswer(d, submitted);
            activeAttempt_->answers.push_back({
                d.question.id, d.question.prompt, submitted, autoPts, d.effectiveMaxPoints, std::nullopt, {}
            });
        }
        activeAttempt_->recomputeTotals();
        activeAttempt_->auditLog.push_back({
            activeAttempt_->submittedUtc, QStringLiteral("Submitted"),
            QStringLiteral("Score %1/%2 (%3%)").arg(activeAttempt_->earnedPoints, 0, 'f', 1)
                .arg(activeAttempt_->maxPoints, 0, 'f', 1).arg(activeAttempt_->scorePercent(), 0, 'f', 1)
        });
        const QString summary = QObject::tr("Exam submitted: %1 / %2 pts (%3%) — %4")
            .arg(activeAttempt_->earnedPoints, 0, 'f', 1)
            .arg(activeAttempt_->maxPoints, 0, 'f', 1)
            .arg(activeAttempt_->scorePercent(), 0, 'f', 1)
            .arg(activeAttempt_->passed ? QObject::tr("PASSED") : QObject::tr("NOT PASSED"));
        store_.attempts().push_back(std::move(*activeAttempt_));
        activeAttempt_.reset();
        (void)store_.save();
        liveHeaderLabel_->setText(summary);
        refreshAttemptsTable();
    }

    void promptManualRegrade() {
        const int attRow = attemptsTable_->currentRow();
        const int ansRow = answersTable_->currentRow();
        if (attRow < 0 || attRow >= static_cast<int>(store_.attempts().size())) return;
        const auto& att = store_.attempts()[static_cast<std::size_t>(attRow)];
        if (ansRow < 0 || ansRow >= static_cast<int>(att.answers.size())) return;
        const auto& ans = att.answers[static_cast<std::size_t>(ansRow)];

        bool okPts = false;
        const double pts = QInputDialog::getDouble(
            this, QObject::tr("Manual Re-grading"),
            QObject::tr("Override points for question %1 (0 – %2):").arg(ans.questionId).arg(ans.maxPoints, 0, 'f', 1),
            ans.finalPoints(), 0.0, ans.maxPoints, 1, &okPts);
        if (!okPts) return;
        bool okNote = false;
        const QString note = QInputDialog::getText(
            this, QObject::tr("Coach comment"), QObject::tr("Justification for manual grade:"),
            QLineEdit::Normal, ans.manualGradeNote, &okNote);
        if (!okNote) return;
        if (store_.applyManualGradeOverride(att.attemptId, ans.questionId, pts, note)) {
            refreshAttemptsTable();
            attemptsTable_->selectRow(attRow);
            refreshAttemptAnswers();
        }
    }

    void doExportPaper(bool asPdf, bool includeSolutions) {
        auto* bp = currentBlueprint();
        if (!bp) return;
        const auto seed = static_cast<std::uint64_t>(printSeedSpin_->value());
        const auto drawn = learning::ExamEditorStore::drawDeterministicPaper(*bp, seed);
        if (drawn.empty()) return;
        const QString filter = asPdf ? QObject::tr("PDF files (*.pdf)") : QObject::tr("HTML files (*.html)");
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Export exam paper"), {}, filter);
        if (path.isEmpty()) return;
        bool ok = false;
        if (asPdf) {
            ok = learning::ExamEditorStore::exportExamPaperPdf(path, *bp, drawn, seed, includeSolutions);
        } else {
            const QByteArray bytes = learning::ExamEditorStore::renderExamPaperHtml(*bp, drawn, seed, includeSolutions).toUtf8();
            QSaveFile f(path);
            ok = f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
        }
        statusLabel_->setText(ok ? QObject::tr("Exam paper exported to %1").arg(path)
                                 : QObject::tr("Export failed."));
    }

    void refreshAll() {
        bpCombo_->blockSignals(true);
        bpCombo_->clear();
        for (const auto& bp : store_.blueprints()) {
            bpCombo_->addItem(QStringLiteral("%1 (v%2)").arg(bp.title).arg(bp.revision), bp.id);
        }
        bpCombo_->blockSignals(false);
        refreshEditorTables();
        refreshAttemptsTable();
    }

    void refreshEditorTables() {
        auto* bp = currentBlueprint();
        if (!bp) {
            poolsTable_->setRowCount(0);
            questionsTable_->setRowCount(0);
            return;
        }
        bpMetaLabel_->setText(QObject::tr("Revision v%1  |  Hash: %2…  |  Time limit: %3 min  |  Pass threshold: %4%")
            .arg(bp->revision).arg(bp->revisionHash.left(12)).arg(bp->timeLimitMinutes).arg(bp->passThresholdPercent, 0, 'f', 0));
        poolsTable_->setRowCount(static_cast<int>(bp->pools.size()));
        for (int r = 0; r < static_cast<int>(bp->pools.size()); ++r) {
            const auto& p = bp->pools[static_cast<std::size_t>(r)];
            poolsTable_->setItem(r, 0, new QTableWidgetItem(p.name));
            poolsTable_->setItem(r, 1, new QTableWidgetItem(p.topic));
            poolsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(p.poolWeight, 'f', 1)));
            poolsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(p.drawCount)));
            poolsTable_->setItem(r, 4, new QTableWidgetItem(QString::number(p.questions.size())));
        }
        if (!bp->pools.empty() && poolsTable_->currentRow() < 0) poolsTable_->selectRow(0);
        refreshQuestionsTable();
    }

    void refreshQuestionsTable() {
        auto* bp = currentBlueprint();
        const int r = poolsTable_->currentRow();
        if (!bp || r < 0 || r >= static_cast<int>(bp->pools.size())) {
            questionsTable_->setRowCount(0);
            return;
        }
        const auto& qs = bp->pools[static_cast<std::size_t>(r)].questions;
        questionsTable_->setRowCount(static_cast<int>(qs.size()));
        for (int i = 0; i < static_cast<int>(qs.size()); ++i) {
            const auto& q = qs[static_cast<std::size_t>(i)];
            questionsTable_->setItem(i, 0, new QTableWidgetItem(q.id));
            questionsTable_->setItem(i, 1, new QTableWidgetItem(learning::questionTypeToString(q.type)));
            questionsTable_->setItem(i, 2, new QTableWidgetItem(QString::number(q.weight, 'f', 1)));
            questionsTable_->setItem(i, 3, new QTableWidgetItem(q.fen));
            questionsTable_->setItem(i, 4, new QTableWidgetItem(q.prompt));
        }
    }

    void refreshAttemptsTable() {
        attemptsTable_->setRowCount(static_cast<int>(store_.attempts().size()));
        for (int r = 0; r < static_cast<int>(store_.attempts().size()); ++r) {
            const auto& a = store_.attempts()[static_cast<std::size_t>(r)];
            attemptsTable_->setItem(r, 0, new QTableWidgetItem(a.candidateName));
            attemptsTable_->setItem(r, 1, new QTableWidgetItem(a.blueprintTitle));
            attemptsTable_->setItem(r, 2, new QTableWidgetItem(QStringLiteral("v%1 / %2").arg(a.blueprintRevision).arg(static_cast<qulonglong>(a.seed))));
            attemptsTable_->setItem(r, 3, new QTableWidgetItem(QStringLiteral("%1 / %2 (%3%)").arg(a.earnedPoints, 0, 'f', 1).arg(a.maxPoints, 0, 'f', 1).arg(a.scorePercent(), 0, 'f', 1)));
            attemptsTable_->setItem(r, 4, new QTableWidgetItem(a.passed ? QObject::tr("PASSED") : QObject::tr("NOT PASSED")));
            attemptsTable_->setItem(r, 5, new QTableWidgetItem(QString::number(a.focusLossCount)));
            attemptsTable_->setItem(r, 6, new QTableWidgetItem(a.submittedUtc));
        }
        refreshAttemptAnswers();
    }

    void refreshAttemptAnswers() {
        const int r = attemptsTable_->currentRow();
        if (r < 0 || r >= static_cast<int>(store_.attempts().size())) {
            answersTable_->setRowCount(0);
            return;
        }
        const auto& answers = store_.attempts()[static_cast<std::size_t>(r)].answers;
        answersTable_->setRowCount(static_cast<int>(answers.size()));
        for (int i = 0; i < static_cast<int>(answers.size()); ++i) {
            const auto& ans = answers[static_cast<std::size_t>(i)];
            answersTable_->setItem(i, 0, new QTableWidgetItem(ans.questionId));
            answersTable_->setItem(i, 1, new QTableWidgetItem(ans.submittedAnswer));
            answersTable_->setItem(i, 2, new QTableWidgetItem(QString::number(ans.autoPoints, 'f', 1)));
            answersTable_->setItem(i, 3, new QTableWidgetItem(ans.manualOverridePoints ? QString::number(*ans.manualOverridePoints, 'f', 1) : QStringLiteral("—")));
            answersTable_->setItem(i, 4, new QTableWidgetItem(QString::number(ans.maxPoints, 'f', 1)));
            answersTable_->setItem(i, 5, new QTableWidgetItem(ans.manualGradeNote));
        }
    }

    learning::ExamEditorStore store_;
    std::function<void(const chess::Position&)> openPositionOnMainBoard_;
    std::function<void(bool)> setExamEngineLock_;
    QTabWidget* tabs_ = nullptr;
    QComboBox* bpCombo_ = nullptr;
    QLabel* bpMetaLabel_ = nullptr;
    QTableWidget* poolsTable_ = nullptr;
    QTableWidget* questionsTable_ = nullptr;
    QLineEdit* candidateEdit_ = nullptr;
    QSpinBox* seedSpin_ = nullptr;
    QPushButton* startExamBtn_ = nullptr;
    QPushButton* submitExamBtn_ = nullptr;
    QLabel* liveHeaderLabel_ = nullptr;
    QTableWidget* liveTable_ = nullptr;
    QTableWidget* attemptsTable_ = nullptr;
    QTableWidget* answersTable_ = nullptr;
    QSpinBox* printSeedSpin_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QTimer* examTimer_ = nullptr;
    bool examRunning_ = false;
    int remainingSeconds_ = 0;
    std::vector<learning::DrawnExamQuestion> drawnQuestions_;
    std::optional<learning::ExamAttemptRecord> activeAttempt_;
};

} // namespace zelyrachess::ui
