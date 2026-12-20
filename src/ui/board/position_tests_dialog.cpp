#include "ui/board/position_tests_dialog.h"

#include "core/notation/epd.h"
#include "ui/widgets/dialog_window.h"

#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QTextBlock>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include <type_traits>

namespace zelyrachess::ui {
namespace {
QString describeEpdError(notation::EpdError error) {
    using Reason = notation::EpdError::Reason;
    QString message;
    switch (error.reason) {
    case Reason::Limit: message = QObject::tr("The EPD size or record limit was exceeded."); break;
    case Reason::Empty: message = QObject::tr("No EPD positions were found."); break;
    case Reason::Position: message = QObject::tr("Invalid EPD position or move counters."); break;
    case Reason::Operation: message = QObject::tr("Missing semicolon or unclosed quoted EPD operand."); break;
    case Reason::Unsupported: message = QObject::tr("Unsupported EPD operation. Use bm, am, id, c0, hmvc or fmvn."); break;
    case Reason::Duplicate: message = QObject::tr("An EPD operation occurs more than once."); break;
    case Reason::Operand: message = QObject::tr("Invalid EPD operation operand."); break;
    case Reason::Move: message = QObject::tr("Invalid, repeated or conflicting EPD move."); break;
    }
    return error.line == 0 ? message : QObject::tr("Line %1: %2").arg(error.line).arg(message);
}
} // namespace

PositionTestsDialog::PositionTestsDialog(chess::Position current, OpenPosition openPosition, QWidget* parent)
    : QDialog(parent), current_(std::move(current)), openPosition_(std::move(openPosition)) {
    setObjectName("positionTestsDialog");
    setWindowTitle(QObject::tr("Position tests"));
    enableDialogMaximizing(*this);
    resize(760, 500);
    auto* layout = new QVBoxLayout(this);
    auto* inputActions = new QHBoxLayout;
    load_ = new QPushButton(QObject::tr("Open EPD…"), this);
    load_->setObjectName("positionTestsOpen");
    add_ = new QPushButton(QObject::tr("Add board position"), this);
    add_->setObjectName("positionTestsAdd");
    inputActions->addWidget(load_);
    inputActions->addWidget(add_);
    inputActions->addStretch();
    layout->addLayout(inputActions);

    editor_ = new QPlainTextEdit(this);
    editor_->setObjectName("positionTestsEpd");
    editor_->setAccessibleName(QObject::tr("EPD position records"));
    editor_->setLineWrapMode(QPlainTextEdit::NoWrap);
    layout->addWidget(editor_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("positionTestsStatus");
    status_->setWordWrap(true);
    layout->addWidget(status_);

    auto* actions = new QDialogButtonBox(QDialogButtonBox::Close, this);
    show_ = actions->addButton(QObject::tr("Show selected position"), QDialogButtonBox::ActionRole);
    show_->setObjectName("positionTestsShow");
    save_ = actions->addButton(QObject::tr("Export EPD…"), QDialogButtonBox::ActionRole);
    save_->setObjectName("positionTestsSave");
    csv_ = actions->addButton(QObject::tr("Export tests as CSV…"), QDialogButtonBox::ActionRole);
    csv_->setObjectName("positionTestsCsv");
    layout->addWidget(actions);
    connect(actions, &QDialogButtonBox::rejected, this, &PositionTestsDialog::reject);
    connect(load_, &QPushButton::clicked, this, [this] { openEpd(); });
    connect(add_, &QPushButton::clicked, this, [this] { addCurrentPosition(); });
    connect(show_, &QPushButton::clicked, this, [this] { openSelectedPosition(); });
    connect(save_, &QPushButton::clicked, this, [this] { exportFile(false); });
    connect(csv_, &QPushButton::clicked, this, [this] { exportFile(true); });
    connect(editor_, &QPlainTextEdit::textChanged, this, [this] {
        const bool available = !editor_->document()->isEmpty();
        for (auto* button : {show_, save_, csv_}) button->setEnabled(available);
        status_->clear();
    });
    setBusy(false);
    if (current_.isChess960()) add_->setToolTip(QObject::tr("EPD export uses standard-chess positions."));
}

bool PositionTestsDialog::confirmDiscard() {
    return !editor_->document()->isModified() ||
        QMessageBox::question(this, QObject::tr("Discard EPD changes?"),
            QObject::tr("The position test document has unsaved changes."),
            QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Discard;
}

void PositionTestsDialog::reject() {
    if (confirmDiscard()) QDialog::reject();
}

void PositionTestsDialog::setBusy(bool busy) {
    editor_->setReadOnly(busy);
    load_->setEnabled(!busy);
    add_->setEnabled(!busy && !current_.isChess960());
    const bool available = !busy && !editor_->document()->isEmpty();
    for (auto* button : {show_, save_, csv_}) button->setEnabled(available);
    if (busy) status_->setText(QObject::tr("Checking position tests…"));
}

template<class Work, class Complete>
void PositionTestsDialog::run(Work work, Complete complete) {
    setBusy(true);
    auto* watcher = new QFutureWatcher<std::invoke_result_t<Work>>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, complete = std::move(complete)] {
        setBusy(false);
        complete(watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run(std::move(work)));
}

void PositionTestsDialog::addCurrentPosition() {
    const auto text = notation::formatEpdRecord({current_, {}, {}, {}, {}});
    if (!text) {
        status_->setText(QObject::tr("The board position could not be represented in EPD."));
        return;
    }
    editor_->appendPlainText(QString::fromStdString(*text));
    editor_->moveCursor(QTextCursor::End);
}

void PositionTestsDialog::openEpd() {
    if (!confirmDiscard()) return;
    const auto path = QFileDialog::getOpenFileName(this, QObject::tr("Open EPD…"), {},
        QObject::tr("EPD files (*.epd);;All files (*)"));
    if (path.isEmpty()) return;
    run([path]() -> std::expected<QString, QString> {
        QFile file(path);
        if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly))
            return std::unexpected(QObject::tr("The EPD file could not be opened."));
        const auto data = file.read(static_cast<qint64>(notation::epdMaxBytes + 1));
        if (file.error() != QFileDevice::NoError) return std::unexpected(file.errorString());
        const auto check = notation::parseEpd(data.toStdString());
        if (!check) return std::unexpected(describeEpdError(check.error()));
        auto text = QString::fromUtf8(data);
        if (text.startsWith(QChar::ByteOrderMark)) text.remove(0, 1);
        return text;
    }, [this](const auto& result) {
        if (!result) {
            status_->setText(result.error());
            return;
        }
        editor_->setPlainText(*result);
        status_->setText(QObject::tr("EPD file loaded."));
    });
}

void PositionTestsDialog::exportFile(bool csv) {
    QFileDialog chooser(this, csv ? QObject::tr("Export tests as CSV…") : QObject::tr("Export EPD…"));
    chooser.setAcceptMode(QFileDialog::AcceptSave);
    chooser.setNameFilter(csv ? QObject::tr("CSV files (*.csv)") : QObject::tr("EPD files (*.epd)"));
    chooser.setDefaultSuffix(csv ? QStringLiteral("csv") : QStringLiteral("epd"));
    if (chooser.exec() != QDialog::Accepted || chooser.selectedFiles().isEmpty()) return;
    const auto path = chooser.selectedFiles().front();
    run([input = editor_->toPlainText().toStdString(), path, csv] {
        const auto records = notation::parseEpd(input);
        if (!records) return describeEpdError(records.error());
        const auto output = csv ? notation::formatPositionTestCsv(*records) : notation::formatEpd(*records);
        if (!output) return QObject::tr("The test suite could not be exported within the format limits.");
        QSaveFile file(path);
        const auto size = static_cast<qint64>(output->size());
        if (!file.open(QIODevice::WriteOnly) || file.write(output->data(), size) != size || !file.commit())
            return file.errorString();
        return QString{};
    }, [this, csv](const QString& error) {
        if (error.isEmpty() && !csv) editor_->document()->setModified(false);
        status_->setText(error.isEmpty() ? QObject::tr("Position tests exported.") : error);
    });
}

void PositionTestsDialog::openSelectedPosition() {
    const auto block = editor_->textCursor().block();
    const auto input = block.text().toStdString();
    run([input] { return notation::parseEpdRecord(input); },
        [this, line = static_cast<std::size_t>(block.blockNumber() + 1)](const auto& record) {
            if (!record) {
                status_->setText(describeEpdError({record.error(), line}));
                return;
            }
            if (!confirmDiscard()) return;
            const auto error = openPosition_(record->position);
            if (error.isEmpty()) accept();
            else status_->setText(error);
        });
}

} // namespace zelyrachess::ui
