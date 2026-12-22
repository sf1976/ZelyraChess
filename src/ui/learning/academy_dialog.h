#pragma once

#include "learning/academy_store.h"
#include "ui/widgets/dialog_window.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPdfWriter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextDocument>
#include <QVBoxLayout>
#include <functional>

namespace zelyrachess::ui {

class AcademyDialog final : public QDialog {
public:
    explicit AcademyDialog(
        QString storagePath,
        std::function<void(const chess::Position&)> openPositionOnMainBoard,
        QWidget* parent = nullptr)
        : QDialog(parent)
        , store_(std::move(storagePath))
        , openPositionOnMainBoard_(std::move(openPositionOnMainBoard)) {
        setObjectName(QStringLiteral("academyDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Coach, School & Club Mode (Local Academy)"));
        resize(1040, 680);
        enableDialogMaximizing(*this);

        (void)store_.load();

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(10);

        // Top role & privacy bar
        auto* roleBar = new QHBoxLayout();
        roleCombo_ = new QComboBox(this);
        roleCombo_->setObjectName(QStringLiteral("academyRoleCombo"));
        roleCombo_->addItem(QObject::tr("Coach / Teacher"), static_cast<int>(learning::AcademyRole::Coach));
        roleCombo_->addItem(QObject::tr("Student"), static_cast<int>(learning::AcademyRole::Student));

        activeStudentCombo_ = new QComboBox(this);
        activeStudentCombo_->setObjectName(QStringLiteral("academyActiveStudentCombo"));
        activeStudentCombo_->setVisible(false);

        pinBtn_ = new QPushButton(QObject::tr("Set coach PIN…"), this);
        connect(pinBtn_, &QPushButton::clicked, this, [this] { configureCoachPin(); });
        connect(roleCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { onRoleChanged(); });
        connect(activeStudentCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { refreshAllViews(); });

        roleBar->addWidget(new QLabel(QObject::tr("Active role:"), this));
        roleBar->addWidget(roleCombo_);
        roleBar->addWidget(activeStudentCombo_);
        roleBar->addStretch(1);
        roleBar->addWidget(pinBtn_);
        root->addLayout(roleBar);

        tabs_ = new QTabWidget(this);
        tabs_->setObjectName(QStringLiteral("academyTabs"));
        root->addWidget(tabs_, 1);

        buildGroupsAndStudentsTab();
        buildHomeworkTab();
        buildLearningPlansTab();
        buildWorksheetsAndBackupTab();

        statusLabel_ = new QLabel(QObject::tr("100% offline local academy storage: %1").arg(store_.storagePath()), this);
        statusLabel_->setWordWrap(true);
        root->addWidget(statusLabel_);

        refreshAllViews();
        applyRolePermissions();
    }

    static bool exportWorksheetPdf(
        const QString& pdfPath,
        const learning::HomeworkAssignment& assignment,
        const QString& groupOrStudentLabel,
        bool includeSolutions) {
        if (pdfPath.trimmed().isEmpty()) return false;
        QPdfWriter writer(pdfPath);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setResolution(96);
        writer.setTitle(assignment.title);
        writer.setCreator(QStringLiteral("ZelyraChess Local Academy"));

        QTextDocument doc;
        doc.setHtml(learning::AcademyStore::renderWorksheetHtml(assignment, groupOrStudentLabel, includeSolutions));
        doc.setPageSize(QSizeF(writer.width(), writer.height()));
        doc.print(&writer);
        return QFileInfo::exists(pdfPath) && QFileInfo(pdfPath).size() > 0;
    }

private:
    [[nodiscard]] learning::AcademyRole activeRole() const {
        return static_cast<learning::AcademyRole>(roleCombo_->currentData().toInt());
    }

    [[nodiscard]] QString groupNameFor(const QString& groupId) const {
        for (const auto& g : store_.state().groups) {
            if (g.id == groupId) return g.name;
        }
        return QObject::tr("(No group)");
    }

    [[nodiscard]] QString studentNameFor(const QString& studentId) const {
        for (const auto& s : store_.state().students) {
            if (s.id == studentId) return s.displayName;
        }
        return {};
    }

    void onRoleChanged() {
        if (activeRole() == learning::AcademyRole::Coach && store_.state().hasCoachPin()) {
            bool ok = false;
            const QString entered = QInputDialog::getText(
                this, QObject::tr("Coach PIN"),
                QObject::tr("Enter local coach PIN (organizational classroom guard):"),
                QLineEdit::Password, {}, &ok);
            if (!ok || !store_.state().verifyCoachPin(entered)) {
                QMessageBox::warning(this, QObject::tr("Coach PIN"), QObject::tr("Incorrect PIN. Staying in Student mode."));
                roleCombo_->blockSignals(true);
                roleCombo_->setCurrentIndex(1);
                roleCombo_->blockSignals(false);
            }
        }
        applyRolePermissions();
        refreshAllViews();
    }

    void configureCoachPin() {
        bool ok = false;
        const QString pin = QInputDialog::getText(
            this, QObject::tr("Set coach PIN"),
            QObject::tr("Optional local PIN for switching back to Coach mode (leave empty to remove).\n"
                        "Note: Stored locally as salted SHA-256 hash; intended for classroom organization, not cryptographic DRM."),
            QLineEdit::Password, {}, &ok);
        if (!ok) return;
        store_.state().setCoachPin(pin);
        (void)store_.save();
        statusLabel_->setText(pin.isEmpty() ? QObject::tr("Coach PIN removed.") : QObject::tr("Coach PIN saved."));
    }

    void applyRolePermissions() {
        const bool isCoach = (activeRole() == learning::AcademyRole::Coach);
        activeStudentCombo_->setVisible(!isCoach);
        pinBtn_->setVisible(isCoach);
        if (addGroupBtn_) addGroupBtn_->setEnabled(isCoach);
        if (addStudentBtn_) addStudentBtn_->setEnabled(isCoach);
        if (eraseStudentBtn_) eraseStudentBtn_->setEnabled(isCoach);
        if (createHwBtn_) createHwBtn_->setEnabled(isCoach);
        if (addPlanItemBtn_) addPlanItemBtn_->setEnabled(isCoach);
        if (exportCoachPdfBtn_) exportCoachPdfBtn_->setEnabled(isCoach);
        if (backupBtn_) backupBtn_->setEnabled(isCoach);
        if (restoreBtn_) restoreBtn_->setEnabled(isCoach);
    }

    void buildGroupsAndStudentsTab() {
        auto* page = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(page);

        auto* topActions = new QHBoxLayout();
        addGroupBtn_ = new QPushButton(QObject::tr("Add group / class…"), page);
        addStudentBtn_ = new QPushButton(QObject::tr("Add student…"), page);
        eraseStudentBtn_ = new QPushButton(QObject::tr("Erase student data completely (GDPR)…"), page);
        eraseStudentBtn_->setObjectName(QStringLiteral("academyEraseStudentBtn"));
        connect(addGroupBtn_, &QPushButton::clicked, this, [this] { promptAddGroup(); });
        connect(addStudentBtn_, &QPushButton::clicked, this, [this] { promptAddStudent(); });
        connect(eraseStudentBtn_, &QPushButton::clicked, this, [this] { promptEraseStudent(); });
        topActions->addWidget(addGroupBtn_);
        topActions->addWidget(addStudentBtn_);
        topActions->addStretch(1);
        topActions->addWidget(eraseStudentBtn_);
        layout->addLayout(topActions);

        groupsTable_ = new QTableWidget(0, 4, page);
        groupsTable_->setHorizontalHeaderLabels({QObject::tr("Group / Class"), QObject::tr("Coach"), QObject::tr("Students"), QObject::tr("Description")});
        groupsTable_->verticalHeader()->hide();
        groupsTable_->horizontalHeader()->setStretchLastSection(true);
        groupsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        groupsTable_->setMaximumHeight(160);
        layout->addWidget(groupsTable_);

        studentsTable_ = new QTableWidget(0, 5, page);
        studentsTable_->setObjectName(QStringLiteral("academyStudentsTable"));
        studentsTable_->setHorizontalHeaderLabels({QObject::tr("Student"), QObject::tr("Group"), QObject::tr("Est. Rating"), QObject::tr("Plan Goals"), QObject::tr("Notes")});
        studentsTable_->verticalHeader()->hide();
        studentsTable_->horizontalHeader()->setStretchLastSection(true);
        studentsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        studentsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        studentsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(studentsTable_, 1);

        tabs_->addTab(page, QObject::tr("Groups & Students"));
    }

    void buildHomeworkTab() {
        auto* page = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(page);

        auto* btnRow = new QHBoxLayout();
        createHwBtn_ = new QPushButton(QObject::tr("Create homework assignment…"), page);
        auto* markDoneBtn = new QPushButton(QObject::tr("Record submission / feedback…"), page);
        auto* openFenBtn = new QPushButton(QObject::tr("Open exercise position on board"), page);
        connect(createHwBtn_, &QPushButton::clicked, this, [this] { promptCreateHomework(); });
        connect(markDoneBtn, &QPushButton::clicked, this, [this] { promptRecordSubmission(); });
        connect(openFenBtn, &QPushButton::clicked, this, [this] { openSelectedAssignmentOnBoard(); });
        btnRow->addWidget(createHwBtn_);
        btnRow->addWidget(markDoneBtn);
        btnRow->addWidget(openFenBtn);
        btnRow->addStretch(1);
        layout->addLayout(btnRow);

        hwTable_ = new QTableWidget(0, 6, page);
        hwTable_->setObjectName(QStringLiteral("academyHomeworkTable"));
        hwTable_->setHorizontalHeaderLabels({
            QObject::tr("Title"), QObject::tr("Target"), QObject::tr("Topic"),
            QObject::tr("Due Date"), QObject::tr("Exercises"), QObject::tr("Status")});
        hwTable_->verticalHeader()->hide();
        hwTable_->horizontalHeader()->setStretchLastSection(true);
        hwTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        hwTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        hwTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(hwTable_, 1);

        tabs_->addTab(page, QObject::tr("Homework & Deadlines"));
    }

    void buildLearningPlansTab() {
        auto* page = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(page);

        auto* top = new QHBoxLayout();
        planStudentCombo_ = new QComboBox(page);
        connect(planStudentCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { refreshPlanTable(); });
        addPlanItemBtn_ = new QPushButton(QObject::tr("Add learning plan goal…"), page);
        connect(addPlanItemBtn_, &QPushButton::clicked, this, [this] { promptAddPlanGoal(); });
        top->addWidget(new QLabel(QObject::tr("Student:"), page));
        top->addWidget(planStudentCombo_, 1);
        top->addWidget(addPlanItemBtn_);
        layout->addLayout(top);

        planTable_ = new QTableWidget(0, 4, page);
        planTable_->setHorizontalHeaderLabels({QObject::tr("Topic"), QObject::tr("Goal"), QObject::tr("Weekly target"), QObject::tr("Progress")});
        planTable_->verticalHeader()->hide();
        planTable_->horizontalHeader()->setStretchLastSection(true);
        planTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(planTable_, 1);

        tabs_->addTab(page, QObject::tr("Individual Learning Plans"));
    }

    void buildWorksheetsAndBackupTab() {
        auto* page = new QWidget(tabs_);
        auto* layout = new QVBoxLayout(page);

        auto* wsBox = new QGroupBox(QObject::tr("Printable Worksheets (PDF & HTML with Chess Diagrams)"), page);
        auto* wsLayout = new QVBoxLayout(wsBox);
        wsAssignmentCombo_ = new QComboBox(wsBox);
        wsLayout->addWidget(wsAssignmentCombo_);
        auto* wsBtns = new QHBoxLayout();
        auto* exportStudentPdfBtn = new QPushButton(QObject::tr("Export student worksheet (PDF)…"), wsBox);
        exportCoachPdfBtn_ = new QPushButton(QObject::tr("Export coach solution key (PDF)…"), wsBox);
        auto* exportHtmlBtn = new QPushButton(QObject::tr("Export worksheet (HTML)…"), wsBox);
        connect(exportStudentPdfBtn, &QPushButton::clicked, this, [this] { doExportWorksheet(true, false); });
        connect(exportCoachPdfBtn_, &QPushButton::clicked, this, [this] { doExportWorksheet(true, true); });
        connect(exportHtmlBtn, &QPushButton::clicked, this, [this] { doExportWorksheet(false, false); });
        wsBtns->addWidget(exportStudentPdfBtn);
        wsBtns->addWidget(exportCoachPdfBtn_);
        wsBtns->addWidget(exportHtmlBtn);
        wsLayout->addLayout(wsBtns);
        layout->addWidget(wsBox);

        auto* bakBox = new QGroupBox(QObject::tr("Full Academy Backup & Restore (SHA-256 verified)"), page);
        auto* bakLayout = new QHBoxLayout(bakBox);
        backupBtn_ = new QPushButton(QObject::tr("Create full backup…"), bakBox);
        restoreBtn_ = new QPushButton(QObject::tr("Restore from backup…"), bakBox);
        connect(backupBtn_, &QPushButton::clicked, this, [this] { doCreateBackup(); });
        connect(restoreBtn_, &QPushButton::clicked, this, [this] { doRestoreBackup(); });
        bakLayout->addWidget(backupBtn_);
        bakLayout->addWidget(restoreBtn_);
        bakLayout->addStretch(1);
        layout->addWidget(bakBox);
        layout->addStretch(1);

        tabs_->addTab(page, QObject::tr("Worksheets & Backup"));
    }

    void promptAddGroup() {
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("New Group / Class"));
        auto* form = new QFormLayout(&dlg);
        auto* nameEdit = new QLineEdit(&dlg);
        auto* coachEdit = new QLineEdit(&dlg);
        auto* descEdit = new QLineEdit(&dlg);
        form->addRow(QObject::tr("Group name"), nameEdit);
        form->addRow(QObject::tr("Coach / Teacher"), coachEdit);
        form->addRow(QObject::tr("Description"), descEdit);
        auto* btns = new QHBoxLayout();
        auto* ok = new QPushButton(QObject::tr("Create"), &dlg);
        auto* cancel = new QPushButton(QObject::tr("Cancel"), &dlg);
        connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        btns->addStretch(1); btns->addWidget(ok); btns->addWidget(cancel);
        form->addRow(btns);
        if (dlg.exec() == QDialog::Accepted && !nameEdit->text().trimmed().isEmpty()) {
            (void)store_.createGroup(nameEdit->text(), coachEdit->text(), descEdit->text());
            refreshAllViews();
        }
    }

    void promptAddStudent() {
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Add Student"));
        auto* form = new QFormLayout(&dlg);
        auto* nameEdit = new QLineEdit(&dlg);
        auto* groupCombo = new QComboBox(&dlg);
        groupCombo->addItem(QObject::tr("(No group)"), QString{});
        for (const auto& g : store_.state().groups) groupCombo->addItem(g.name, g.id);
        auto* ratingSpin = new QSpinBox(&dlg);
        ratingSpin->setRange(100, 3500); ratingSpin->setValue(1000);
        auto* notesEdit = new QLineEdit(&dlg);
        form->addRow(QObject::tr("Student name"), nameEdit);
        form->addRow(QObject::tr("Group"), groupCombo);
        form->addRow(QObject::tr("Estimated rating"), ratingSpin);
        form->addRow(QObject::tr("Notes"), notesEdit);
        auto* btns = new QHBoxLayout();
        auto* ok = new QPushButton(QObject::tr("Add"), &dlg);
        auto* cancel = new QPushButton(QObject::tr("Cancel"), &dlg);
        connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        btns->addStretch(1); btns->addWidget(ok); btns->addWidget(cancel);
        form->addRow(btns);
        if (dlg.exec() == QDialog::Accepted && !nameEdit->text().trimmed().isEmpty()) {
            (void)store_.addStudent(nameEdit->text(), groupCombo->currentData().toString(), ratingSpin->value(), notesEdit->text());
            refreshAllViews();
        }
    }

    void promptEraseStudent() {
        const int row = studentsTable_->currentRow();
        if (row < 0 || row >= static_cast<int>(store_.state().students.size())) return;
        const auto student = store_.state().students[static_cast<std::size_t>(row)];
        const auto ans = QMessageBox::warning(
            this, QObject::tr("Erase student data permanently"),
            QObject::tr("Permanently erase ALL local data for student '%1' (profile, learning plan, individual homework, submissions, and coach feedback)?\nThis cannot be undone.")
                .arg(student.displayName),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (ans != QMessageBox::Yes) return;
        if (store_.eraseStudentCompletely(student.id)) {
            statusLabel_->setText(QObject::tr("All local records for '%1' were permanently erased.").arg(student.displayName));
            refreshAllViews();
        }
    }

    void promptCreateHomework() {
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Create Homework Assignment"));
        dlg.resize(560, 420);
        auto* form = new QFormLayout(&dlg);
        auto* titleEdit = new QLineEdit(&dlg);
        auto* targetCombo = new QComboBox(&dlg);
        for (const auto& g : store_.state().groups) {
            targetCombo->addItem(QObject::tr("Group: %1").arg(g.name), QStringLiteral("G:") + g.id);
        }
        for (const auto& s : store_.state().students) {
            targetCombo->addItem(QObject::tr("Student: %1").arg(s.displayName), QStringLiteral("S:") + s.id);
        }
        auto* topicEdit = new QLineEdit(QObject::tr("Tactics / Mate in 1"), &dlg);
        auto* dueEdit = new QDateEdit(QDate::currentDate().addDays(7), &dlg);
        dueEdit->setCalendarPopup(true);
        dueEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        auto* instrEdit = new QLineEdit(QObject::tr("Solve the position and write down the winning move."), &dlg);
        auto* fenEdit = new QLineEdit(QStringLiteral("6k1/5ppp/8/8/8/8/5PPP/4R1K1 w - - 0 1"), &dlg);
        auto* solEdit = new QLineEdit(QStringLiteral("Re8#"), &dlg);
        form->addRow(QObject::tr("Title"), titleEdit);
        form->addRow(QObject::tr("Assign to"), targetCombo);
        form->addRow(QObject::tr("Topic"), topicEdit);
        form->addRow(QObject::tr("Due date"), dueEdit);
        form->addRow(QObject::tr("Instructions"), instrEdit);
        form->addRow(QObject::tr("Exercise FEN"), fenEdit);
        form->addRow(QObject::tr("Solution (SAN)"), solEdit);
        auto* btns = new QHBoxLayout();
        auto* ok = new QPushButton(QObject::tr("Create"), &dlg);
        auto* cancel = new QPushButton(QObject::tr("Cancel"), &dlg);
        connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        btns->addStretch(1); btns->addWidget(ok); btns->addWidget(cancel);
        form->addRow(btns);

        if (dlg.exec() != QDialog::Accepted || titleEdit->text().trimmed().isEmpty()) return;
        if (!chess::Position::fromFen(fenEdit->text().trimmed().toStdString())) {
            QMessageBox::warning(this, QObject::tr("Invalid FEN"), QObject::tr("The entered FEN is not a valid chess position."));
            return;
        }
        learning::HomeworkAssignment hw;
        hw.title = titleEdit->text().trimmed();
        hw.topic = topicEdit->text().trimmed();
        hw.dueDateIso = dueEdit->date().toString(Qt::ISODate);
        hw.instructions = instrEdit->text().trimmed();
        const QString target = targetCombo->currentData().toString();
        if (target.startsWith(QStringLiteral("G:"))) hw.groupId = target.mid(2);
        else if (target.startsWith(QStringLiteral("S:"))) hw.studentId = target.mid(2);
        hw.exercises.push_back({hw.title, fenEdit->text().trimmed(), hw.instructions, solEdit->text().trimmed(), {}});
        (void)store_.createAssignment(std::move(hw));
        refreshAllViews();
    }

    void promptRecordSubmission() {
        const int row = hwTable_->currentRow();
        if (row < 0 || row >= static_cast<int>(store_.state().assignments.size())) return;
        const auto& hw = store_.state().assignments[static_cast<std::size_t>(row)];
        if (store_.state().students.empty()) return;

        QString studentId = activeRole() == learning::AcademyRole::Student
            ? activeStudentCombo_->currentData().toString()
            : store_.state().students.front().id;
        if (activeRole() == learning::AcademyRole::Coach) {
            QStringList names;
            for (const auto& s : store_.state().students) names.push_back(s.displayName);
            bool ok = false;
            const QString picked = QInputDialog::getItem(this, QObject::tr("Select student"), QObject::tr("Student:"), names, 0, false, &ok);
            if (!ok) return;
            for (const auto& s : store_.state().students) {
                if (s.displayName == picked) { studentId = s.id; break; }
            }
        }
        bool okAns = false;
        const QString answer = QInputDialog::getText(this, QObject::tr("Homework submission"),
            QObject::tr("Solution / moves:"), QLineEdit::Normal, {}, &okAns);
        if (!okAns) return;
        learning::HomeworkSubmission sub;
        sub.studentId = studentId;
        sub.status = learning::HomeworkStatus::Completed;
        sub.studentAnswer = answer.trimmed();
        sub.scorePercent = 100;
        if (activeRole() == learning::AcademyRole::Coach) {
            sub.coachFeedback = QInputDialog::getText(this, QObject::tr("Coach feedback"), QObject::tr("Feedback (optional):"));
        }
        (void)store_.recordSubmission(hw.id, sub);
        refreshAllViews();
    }

    void openSelectedAssignmentOnBoard() {
        const int row = hwTable_->currentRow();
        if (row < 0 || row >= static_cast<int>(store_.state().assignments.size())) return;
        const auto& hw = store_.state().assignments[static_cast<std::size_t>(row)];
        if (hw.exercises.empty() || !openPositionOnMainBoard_) return;
        if (const auto pos = chess::Position::fromFen(hw.exercises.front().fen.toStdString())) {
            openPositionOnMainBoard_(*pos);
        }
    }

    void promptAddPlanGoal() {
        const QString sid = planStudentCombo_->currentData().toString();
        if (sid.isEmpty()) return;
        bool ok1 = false, ok2 = false;
        const QString topic = QInputDialog::getText(this, QObject::tr("Learning plan"), QObject::tr("Topic (e.g., Rook endgames):"), QLineEdit::Normal, {}, &ok1);
        if (!ok1 || topic.trimmed().isEmpty()) return;
        const QString goal = QInputDialog::getText(this, QObject::tr("Learning plan"), QObject::tr("Goal description:"), QLineEdit::Normal, {}, &ok2);
        if (!ok2) return;
        (void)store_.addLearningPlanItem(sid, topic, goal, 10);
        refreshPlanTable();
        refreshAllViews();
    }

    void doExportWorksheet(bool asPdf, bool includeSolutions) {
        const int idx = wsAssignmentCombo_->currentIndex();
        if (idx < 0 || idx >= static_cast<int>(store_.state().assignments.size())) return;
        const auto& hw = store_.state().assignments[static_cast<std::size_t>(idx)];
        const QString targetLabel = !hw.groupId.isEmpty() ? groupNameFor(hw.groupId) : studentNameFor(hw.studentId);
        const QString filter = asPdf ? QObject::tr("PDF files (*.pdf)") : QObject::tr("HTML files (*.html)");
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Export worksheet"), {}, filter);
        if (path.isEmpty()) return;
        bool ok = false;
        if (asPdf) {
            ok = exportWorksheetPdf(path, hw, targetLabel, includeSolutions);
        } else {
            const QByteArray bytes = learning::AcademyStore::renderWorksheetHtml(hw, targetLabel, includeSolutions).toUtf8();
            QSaveFile f(path);
            ok = f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
        }
        statusLabel_->setText(ok ? QObject::tr("Worksheet exported to %1").arg(path)
                                 : QObject::tr("Failed to export worksheet."));
    }

    void doCreateBackup() {
        const QString path = QFileDialog::getSaveFileName(this, QObject::tr("Create full academy backup"), {},
            QObject::tr("Zelyra Academy Backup (*.json)"));
        if (path.isEmpty()) return;
        const bool ok = store_.exportFullBackup(path);
        statusLabel_->setText(ok ? QObject::tr("Full SHA-256 verified backup created: %1").arg(path)
                                 : QObject::tr("Backup export failed."));
    }

    void doRestoreBackup() {
        const QString path = QFileDialog::getOpenFileName(this, QObject::tr("Restore academy backup"), {},
            QObject::tr("Zelyra Academy Backup (*.json);;All files (*)"));
        if (path.isEmpty()) return;
        QString err;
        if (store_.importFullBackup(path, &err)) {
            statusLabel_->setText(QObject::tr("Academy backup restored cleanly."));
            refreshAllViews();
        } else {
            QMessageBox::warning(this, QObject::tr("Restore failed"), err);
        }
    }

    void refreshAllViews() {
        const QString prevActiveStudent = activeStudentCombo_->currentData().toString();
        activeStudentCombo_->blockSignals(true);
        activeStudentCombo_->clear();
        for (const auto& s : store_.state().students) activeStudentCombo_->addItem(s.displayName, s.id);
        const int idxStu = activeStudentCombo_->findData(prevActiveStudent);
        if (idxStu >= 0) activeStudentCombo_->setCurrentIndex(idxStu);
        activeStudentCombo_->blockSignals(false);

        const QString prevPlanStudent = planStudentCombo_->currentData().toString();
        planStudentCombo_->blockSignals(true);
        planStudentCombo_->clear();
        for (const auto& s : store_.state().students) planStudentCombo_->addItem(s.displayName, s.id);
        const int idxPlan = planStudentCombo_->findData(prevPlanStudent);
        if (idxPlan >= 0) planStudentCombo_->setCurrentIndex(idxPlan);
        planStudentCombo_->blockSignals(false);

        groupsTable_->setRowCount(static_cast<int>(store_.state().groups.size()));
        for (int r = 0; r < static_cast<int>(store_.state().groups.size()); ++r) {
            const auto& g = store_.state().groups[static_cast<std::size_t>(r)];
            int count = 0;
            for (const auto& s : store_.state().students) if (s.groupId == g.id) ++count;
            groupsTable_->setItem(r, 0, new QTableWidgetItem(g.name));
            groupsTable_->setItem(r, 1, new QTableWidgetItem(g.coachName));
            groupsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(count)));
            groupsTable_->setItem(r, 3, new QTableWidgetItem(g.description));
        }

        studentsTable_->setRowCount(static_cast<int>(store_.state().students.size()));
        for (int r = 0; r < static_cast<int>(store_.state().students.size()); ++r) {
            const auto& s = store_.state().students[static_cast<std::size_t>(r)];
            studentsTable_->setItem(r, 0, new QTableWidgetItem(s.displayName));
            studentsTable_->setItem(r, 1, new QTableWidgetItem(groupNameFor(s.groupId)));
            studentsTable_->setItem(r, 2, new QTableWidgetItem(QString::number(s.ratingEstimate)));
            studentsTable_->setItem(r, 3, new QTableWidgetItem(QString::number(s.learningPlan.size())));
            studentsTable_->setItem(r, 4, new QTableWidgetItem(s.notes));
        }

        hwTable_->setRowCount(static_cast<int>(store_.state().assignments.size()));
        wsAssignmentCombo_->clear();
        for (int r = 0; r < static_cast<int>(store_.state().assignments.size()); ++r) {
            const auto& hw = store_.state().assignments[static_cast<std::size_t>(r)];
            const QString target = !hw.groupId.isEmpty()
                ? QObject::tr("Group: %1").arg(groupNameFor(hw.groupId))
                : QObject::tr("Student: %1").arg(studentNameFor(hw.studentId));
            int completed = 0;
            for (const auto& [sid, sub] : hw.submissions) {
                if (sub.status == learning::HomeworkStatus::Completed) ++completed;
            }
            const QString statusStr = hw.isOverdue() && completed == 0
                ? QObject::tr("Overdue (%1 completed)").arg(completed)
                : QObject::tr("%1 submission(s) completed").arg(completed);
            hwTable_->setItem(r, 0, new QTableWidgetItem(hw.title));
            hwTable_->setItem(r, 1, new QTableWidgetItem(target));
            hwTable_->setItem(r, 2, new QTableWidgetItem(hw.topic));
            hwTable_->setItem(r, 3, new QTableWidgetItem(hw.dueDateIso));
            hwTable_->setItem(r, 4, new QTableWidgetItem(QString::number(hw.exercises.size())));
            hwTable_->setItem(r, 5, new QTableWidgetItem(statusStr));
            wsAssignmentCombo_->addItem(QStringLiteral("%1 (%2)").arg(hw.title, hw.dueDateIso), hw.id);
        }

        refreshPlanTable();
    }

    void refreshPlanTable() {
        planTable_->setRowCount(0);
        const QString sid = planStudentCombo_->currentData().toString();
        for (const auto& s : store_.state().students) {
            if (s.id != sid) continue;
            planTable_->setRowCount(static_cast<int>(s.learningPlan.size()));
            for (int r = 0; r < static_cast<int>(s.learningPlan.size()); ++r) {
                const auto& p = s.learningPlan[static_cast<std::size_t>(r)];
                planTable_->setItem(r, 0, new QTableWidgetItem(p.topic));
                planTable_->setItem(r, 1, new QTableWidgetItem(p.goalDescription));
                planTable_->setItem(r, 2, new QTableWidgetItem(QString::number(p.weeklyTargetExercises)));
                planTable_->setItem(r, 3, new QTableWidgetItem(QStringLiteral("%1 / %2").arg(p.completedExercises).arg(p.weeklyTargetExercises)));
            }
            break;
        }
    }

    learning::AcademyStore store_;
    std::function<void(const chess::Position&)> openPositionOnMainBoard_;
    QComboBox* roleCombo_ = nullptr;
    QComboBox* activeStudentCombo_ = nullptr;
    QPushButton* pinBtn_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QTableWidget* groupsTable_ = nullptr;
    QTableWidget* studentsTable_ = nullptr;
    QTableWidget* hwTable_ = nullptr;
    QComboBox* planStudentCombo_ = nullptr;
    QTableWidget* planTable_ = nullptr;
    QComboBox* wsAssignmentCombo_ = nullptr;
    QPushButton* addGroupBtn_ = nullptr;
    QPushButton* addStudentBtn_ = nullptr;
    QPushButton* eraseStudentBtn_ = nullptr;
    QPushButton* createHwBtn_ = nullptr;
    QPushButton* addPlanItemBtn_ = nullptr;
    QPushButton* exportCoachPdfBtn_ = nullptr;
    QPushButton* backupBtn_ = nullptr;
    QPushButton* restoreBtn_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace zelyrachess::ui
