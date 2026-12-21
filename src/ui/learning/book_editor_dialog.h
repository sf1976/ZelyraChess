#pragma once

#include "learning/book_authoring_and_catalog.h"
#include "ui/widgets/dialog_window.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <optional>

namespace zelyrachess::ui {

// 1.5.1.4: Free interactive Chess Book Editor with live preview, chess-core rule
// validation (FEN/PGN), rights/source/translation-origin fields, and JSON/Markdown export.
class BookEditorDialog final : public QDialog {
public:
    explicit BookEditorDialog(std::optional<learning::BookDocument> existing = std::nullopt,
                              QWidget* parent = nullptr)
        : QDialog(parent) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("bookEditorDialog"));
        setWindowTitle(QObject::tr("Chess Book Editor"));
        setAccessibleName(QObject::tr("Free Chess Book Authoring Editor"));
        resize(1120, 700);

        if (existing) {
            doc_ = std::move(*existing);
        } else {
            doc_.metadata.title = QObject::tr("My Chess Study Book");
            doc_.metadata.language = QStringLiteral("de");
            doc_.metadata.version = QStringLiteral("1.0.0");
            doc_.metadata.source = QStringLiteral("Own Work");
            doc_.metadata.licenseName = QStringLiteral("CC-BY-SA-4.0");
            doc_.metadata.licenseStatus = learning::LicenseStatus::VerifiedFreeRedistributable;
            doc_.chapters.push_back({QStringLiteral("ch-1"), QObject::tr("Chapter 1"),
                                     QObject::tr("Write study text here. Embed any FEN or PGN line to validate against the chess core."), {}, {}, {}});
        }

        auto* root = new QVBoxLayout(this);

        // Metadata header form (including multilingual translation origin & rights)
        auto* metaForm = new QFormLayout();
        titleEdit_ = new QLineEdit(doc_.metadata.title, this);
        titleEdit_->setObjectName(QStringLiteral("bookEditorTitleEdit"));
        authorEdit_ = new QLineEdit(doc_.metadata.author, this);
        translatorEdit_ = new QLineEdit(doc_.metadata.translator, this);
        translatorEdit_->setPlaceholderText(QObject::tr("Translator / translation origin (optional)"));
        langCombo_ = new QComboBox(this);
        langCombo_->addItems({QStringLiteral("de"), QStringLiteral("en"), QStringLiteral("fr"), QStringLiteral("es")});
        langCombo_->setEditable(true);
        langCombo_->setCurrentText(doc_.metadata.language.isEmpty() ? QStringLiteral("de") : doc_.metadata.language);
        versionEdit_ = new QLineEdit(doc_.metadata.version, this);
        sourceEdit_ = new QLineEdit(doc_.metadata.source, this);
        licenseEdit_ = new QLineEdit(doc_.metadata.licenseName, this);

        auto* row1 = new QHBoxLayout();
        row1->addWidget(titleEdit_, 2);
        row1->addWidget(new QLabel(QObject::tr("Author:"), this));
        row1->addWidget(authorEdit_, 1);
        row1->addWidget(new QLabel(QObject::tr("Lang:"), this));
        row1->addWidget(langCombo_);
        row1->addWidget(new QLabel(QObject::tr("Version:"), this));
        row1->addWidget(versionEdit_);
        metaForm->addRow(QObject::tr("Title:"), row1);

        auto* row2 = new QHBoxLayout();
        row2->addWidget(translatorEdit_, 1);
        row2->addWidget(new QLabel(QObject::tr("Source:"), this));
        row2->addWidget(sourceEdit_, 1);
        row2->addWidget(new QLabel(QObject::tr("License:"), this));
        row2->addWidget(licenseEdit_, 1);
        metaForm->addRow(QObject::tr("Origin/Rights:"), row2);
        root->addLayout(metaForm);

        // Main 3-pane editor: Chapters | Markdown/Text Editor | Live Preview
        auto* splitter = new QSplitter(Qt::Horizontal, this);

        auto* left = new QWidget(splitter);
        auto* leftLay = new QVBoxLayout(left);
        chapterList_ = new QListWidget(left);
        chapterList_->setObjectName(QStringLiteral("bookEditorChapterList"));
        auto* addChBtn = new QPushButton(QObject::tr("+ Add chapter"), left);
        addChBtn->setObjectName(QStringLiteral("bookEditorAddChapterButton"));
        leftLay->addWidget(chapterList_, 1);
        leftLay->addWidget(addChBtn);

        auto* mid = new QWidget(splitter);
        auto* midLay = new QVBoxLayout(mid);
        chTitleEdit_ = new QLineEdit(mid);
        chTitleEdit_->setObjectName(QStringLiteral("bookEditorChapterTitleEdit"));
        chBodyEdit_ = new QPlainTextEdit(mid);
        chBodyEdit_->setObjectName(QStringLiteral("bookEditorChapterBodyEdit"));
        midLay->addWidget(chTitleEdit_);
        midLay->addWidget(chBodyEdit_, 1);

        previewBrowser_ = new QTextBrowser(splitter);
        previewBrowser_->setObjectName(QStringLiteral("bookEditorPreviewBrowser"));

        splitter->addWidget(left);
        splitter->addWidget(mid);
        splitter->addWidget(previewBrowser_);
        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 2);
        splitter->setStretchFactor(2, 2);
        root->addWidget(splitter, 1);

        validationLabel_ = new QLabel(this);
        validationLabel_->setObjectName(QStringLiteral("bookEditorValidationLabel"));
        validationLabel_->setWordWrap(true);
        root->addWidget(validationLabel_);

        auto* actionRow = new QHBoxLayout();
        auto* validateBtn = new QPushButton(QObject::tr("Validate chess rules & preview"), this);
        validateBtn->setObjectName(QStringLiteral("bookEditorValidateButton"));
        auto* exportJsonBtn = new QPushButton(QObject::tr("Export native package (.json)…"), this);
        auto* exportMdBtn = new QPushButton(QObject::tr("Export Markdown (.md)…"), this);
        actionRow->addWidget(validateBtn);
        actionRow->addWidget(exportJsonBtn);
        actionRow->addWidget(exportMdBtn);
        actionRow->addStretch(1);
        auto* box = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        actionRow->addWidget(box);
        root->addLayout(actionRow);

        QObject::connect(addChBtn, &QPushButton::clicked, this, [this] {
            saveActiveChapterEdits();
            const int n = static_cast<int>(doc_.chapters.size()) + 1;
            doc_.chapters.push_back({QStringLiteral("ch-%1").arg(n), QObject::tr("Chapter %1").arg(n), QString(), {}, {}, {}});
            rebuildChapterList();
            chapterList_->setCurrentRow(n - 1);
        });
        QObject::connect(chapterList_, &QListWidget::currentRowChanged, this, [this](int row) {
            if (activeIdx_ >= 0 && static_cast<std::size_t>(activeIdx_) < doc_.chapters.size()) {
                saveActiveChapterEdits();
            }
            activeIdx_ = row;
            loadActiveChapter();
        });
        QObject::connect(validateBtn, &QPushButton::clicked, this, [this] { syncAndValidate(); });
        QObject::connect(exportJsonBtn, &QPushButton::clicked, this, [this] { exportFile(false); });
        QObject::connect(exportMdBtn, &QPushButton::clicked, this, [this] { exportFile(true); });
        QObject::connect(box, &QDialogButtonBox::accepted, this, [this] {
            if (syncAndValidate().valid) accept();
        });
        QObject::connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);

        rebuildChapterList();
        if (!doc_.chapters.empty()) chapterList_->setCurrentRow(0);
        syncAndValidate();
    }

    [[nodiscard]] const learning::BookDocument& resultDocument() const { return doc_; }

private:
    void rebuildChapterList() {
        chapterList_->clear();
        for (const auto& ch : doc_.chapters) chapterList_->addItem(ch.title);
    }

    void saveActiveChapterEdits() {
        if (activeIdx_ < 0 || static_cast<std::size_t>(activeIdx_) >= doc_.chapters.size()) return;
        auto& ch = doc_.chapters[static_cast<std::size_t>(activeIdx_)];
        ch.title = chTitleEdit_->text().trimmed();
        ch.contentText = chBodyEdit_->toPlainText();
        if (auto* item = chapterList_->item(activeIdx_)) item->setText(ch.title);
    }

    void loadActiveChapter() {
        if (activeIdx_ < 0 || static_cast<std::size_t>(activeIdx_) >= doc_.chapters.size()) return;
        const auto& ch = doc_.chapters[static_cast<std::size_t>(activeIdx_)];
        chTitleEdit_->setText(ch.title);
        chBodyEdit_->setPlainText(ch.contentText);
        updatePreview();
    }

    void updatePreview() {
        if (activeIdx_ < 0 || static_cast<std::size_t>(activeIdx_) >= doc_.chapters.size()) return;
        const auto& ch = doc_.chapters[static_cast<std::size_t>(activeIdx_)];
        const QString body = ch.contentText.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>"));
        previewBrowser_->setHtml(QStringLiteral(
            "<html><body style=\"font-family:sans-serif;line-height:1.6;margin:10px;\">"
            "<h3>%1</h3><p>%2</p></body></html>").arg(ch.title.toHtmlEscaped(), body));
    }

    learning::BookValidationReport syncAndValidate() {
        saveActiveChapterEdits();
        doc_.metadata.title = titleEdit_->text().trimmed();
        doc_.metadata.author = authorEdit_->text().trimmed();
        doc_.metadata.translator = translatorEdit_->text().trimmed();
        doc_.metadata.language = langCombo_->currentText().trimmed();
        doc_.metadata.version = versionEdit_->text().trimmed();
        doc_.metadata.source = sourceEdit_->text().trimmed();
        doc_.metadata.licenseName = licenseEdit_->text().trimmed();
        doc_.metadata.originalFormat = QStringLiteral("zelyra-book");
        doc_.metadata.importedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);

        const auto rep = learning::validateBookDraft(doc_);
        const auto bytes = QJsonDocument(doc_.toJson()).toJson(QJsonDocument::Compact);
        doc_.metadata.sha256Hex = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
        if (doc_.metadata.id.isEmpty()) doc_.metadata.id = QStringLiteral("authored-%1").arg(doc_.metadata.sha256Hex.left(12));

        updatePreview();
        validationLabel_->setText(
            rep.valid
                ? QObject::tr("Valid book draft · %1 chapter(s) · %2 core-verified FEN(s) · %3 core-verified PGN(s)")
                      .arg(static_cast<qulonglong>(doc_.chapters.size()))
                      .arg(rep.totalFens)
                      .arg(rep.totalPgns)
                : QObject::tr("Validation errors: %1").arg(rep.errors.join(QStringLiteral("; "))));
        return rep;
    }

    void exportFile(bool asMarkdown) {
        if (!syncAndValidate().valid) return;
        const auto path = QFileDialog::getSaveFileName(
            this, asMarkdown ? QObject::tr("Export Markdown") : QObject::tr("Export native ZelyraChess book"),
            doc_.metadata.id + (asMarkdown ? QStringLiteral(".md") : QStringLiteral(".json")),
            asMarkdown ? QObject::tr("Markdown (*.md)") : QObject::tr("ZelyraChess Book (*.json)"));
        if (!path.isEmpty()) (void)learning::saveBookExportFile(path, doc_, asMarkdown);
    }

    learning::BookDocument doc_;
    int activeIdx_ = -1;
    QLineEdit* titleEdit_ = nullptr;
    QLineEdit* authorEdit_ = nullptr;
    QLineEdit* translatorEdit_ = nullptr;
    QComboBox* langCombo_ = nullptr;
    QLineEdit* versionEdit_ = nullptr;
    QLineEdit* sourceEdit_ = nullptr;
    QLineEdit* licenseEdit_ = nullptr;
    QListWidget* chapterList_ = nullptr;
    QLineEdit* chTitleEdit_ = nullptr;
    QPlainTextEdit* chBodyEdit_ = nullptr;
    QTextBrowser* previewBrowser_ = nullptr;
    QLabel* validationLabel_ = nullptr;
};

} // namespace zelyrachess::ui
