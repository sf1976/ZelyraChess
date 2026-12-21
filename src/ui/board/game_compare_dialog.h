#pragma once

#include "analysis/game_comparison.h"
#include "ui/widgets/dialog_window.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <functional>

namespace zelyrachess::ui {

class GameCompareDialog final : public QDialog {
public:
    GameCompareDialog(const QString& leftLabel, const QString& rightLabel,
                      const analysis::GameComparisonReport& report,
                      std::function<bool()> onMerge,
                      std::function<bool()> onUndo,
                      bool canUndoInitial,
                      QWidget* parent = nullptr)
        : QDialog(parent) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("gameCompareDialog"));
        setWindowTitle(QObject::tr("Compare games & variations"));
        resize(760, 480);

        auto* root = new QVBoxLayout(this);
        auto* summary = new QLabel(this);
        summary->setWordWrap(true);
        if (!report.sameStartPosition) {
            summary->setText(QObject::tr("The two games have different starting positions and cannot be merged directly."));
        } else if (!report.firstDivergencePly) {
            summary->setText(QObject::tr("Both games are identical (%1 plies).").arg(static_cast<qulonglong>(report.commonPrefixPlies)));
        } else {
            summary->setText(QObject::tr("Common prefix: %1 plies. First divergence at ply %2. Previewing %3 move(s) available to merge as a side variation:")
                .arg(static_cast<qulonglong>(report.commonPrefixPlies))
                .arg(static_cast<qulonglong>(*report.firstDivergencePly))
                .arg(report.mergeableVariationSan.size()));
        }
        root->addWidget(summary);

        auto* table = new QTableWidget(this);
        table->setObjectName(QStringLiteral("gameCompareTable"));
        table->setColumnCount(4);
        table->setHorizontalHeaderLabels({QObject::tr("Ply"), leftLabel, rightLabel, QObject::tr("Diff")});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        table->horizontalHeader()->setStretchLastSection(true);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        for (const auto& diff : report.diffs) {
            const int row = table->rowCount();
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(QString::number(static_cast<qulonglong>(diff.ply))));
            table->setItem(row, 1, new QTableWidgetItem(diff.leftSan));
            table->setItem(row, 2, new QTableWidgetItem(diff.rightSan));
            table->setItem(row, 3, new QTableWidgetItem(diff.identical ? QObject::tr("Same") : QObject::tr("Differs")));
        }
        root->addWidget(table, 1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        auto* mergeBtn = buttons->addButton(QObject::tr("Merge variation into current game"), QDialogButtonBox::ActionRole);
        mergeBtn->setObjectName(QStringLiteral("mergeVariationButton"));
        mergeBtn->setEnabled(report.sameStartPosition && !report.mergeableVariationUci.isEmpty() && static_cast<bool>(onMerge));

        auto* undoBtn = buttons->addButton(QObject::tr("Undo last merge"), QDialogButtonBox::ActionRole);
        undoBtn->setObjectName(QStringLiteral("undoMergeButton"));
        undoBtn->setEnabled(canUndoInitial && static_cast<bool>(onUndo));

        QObject::connect(mergeBtn, &QPushButton::clicked, this, [mergeBtn, undoBtn, onMerge = std::move(onMerge)] {
            if (onMerge && onMerge()) {
                mergeBtn->setEnabled(false);
                undoBtn->setEnabled(true);
            }
        });
        QObject::connect(undoBtn, &QPushButton::clicked, this, [mergeBtn, undoBtn, onUndo = std::move(onUndo)] {
            if (onUndo && onUndo()) {
                undoBtn->setEnabled(false);
                mergeBtn->setEnabled(true);
            }
        });
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
        root->addWidget(buttons);
    }
};

class BookmarksNotesDialog final : public QDialog {
public:
    BookmarksNotesDialog(analysis::BookmarkAndNoteStore& store, const QString& currentFen, std::size_t currentPly,
                         QWidget* parent = nullptr)
        : QDialog(parent), store_(store), currentFen_(currentFen), currentPly_(currentPly) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("bookmarksNotesDialog"));
        setWindowTitle(QObject::tr("Bookmarks & note templates"));
        resize(620, 440);

        auto* root = new QVBoxLayout(this);
        list_ = new QListWidget(this);
        list_->setObjectName(QStringLiteral("bookmarksList"));
        root->addWidget(list_, 1);

        auto* templateBox = new QComboBox(this);
        templateBox->setObjectName(QStringLiteral("noteTemplateChoice"));
        templateBox->addItem(QObject::tr("Insert note template…"));
        for (const auto& t : store_.templates()) {
            templateBox->addItem(t.title, t.body);
        }
        root->addWidget(templateBox);

        labelEdit_ = new QLineEdit(this);
        labelEdit_->setObjectName(QStringLiteral("bookmarkLabelEdit"));
        labelEdit_->setPlaceholderText(QObject::tr("Bookmark label for current position (ply %1)").arg(static_cast<qulonglong>(currentPly)));
        root->addWidget(labelEdit_);

        noteEdit_ = new QPlainTextEdit(this);
        noteEdit_->setObjectName(QStringLiteral("bookmarkNoteEdit"));
        noteEdit_->setPlaceholderText(QObject::tr("Optional note…"));
        noteEdit_->setMaximumHeight(90);
        root->addWidget(noteEdit_);

        QObject::connect(templateBox, &QComboBox::currentIndexChanged, this, [this, templateBox](int idx) {
            if (idx <= 0) return;
            const auto body = templateBox->currentData().toString();
            if (!body.isEmpty()) noteEdit_->setPlainText(body);
        });

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        auto* addBtn = buttons->addButton(QObject::tr("Add bookmark"), QDialogButtonBox::ActionRole);
        addBtn->setObjectName(QStringLiteral("addBookmarkButton"));
        auto* removeBtn = buttons->addButton(QObject::tr("Remove selected"), QDialogButtonBox::ActionRole);
        QObject::connect(addBtn, &QPushButton::clicked, this, [this] {
            const auto label = labelEdit_->text().trimmed();
            if (label.isEmpty()) return;
            if (store_.addBookmark({currentFen_, currentPly_, label, noteEdit_->toPlainText().trimmed(), {}})) {
                labelEdit_->clear();
                noteEdit_->clear();
                refreshList();
            }
        });
        QObject::connect(removeBtn, &QPushButton::clicked, this, [this] {
            const int row = list_->currentRow();
            if (row >= 0 && store_.removeBookmark(static_cast<std::size_t>(row))) {
                refreshList();
            }
        });
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
        root->addWidget(buttons);
        refreshList();
    }

private:
    void refreshList() {
        list_->clear();
        for (const auto& bm : store_.bookmarks()) {
            list_->addItem(QStringLiteral("Ply %1 — %2%3")
                .arg(static_cast<qulonglong>(bm.ply))
                .arg(bm.label)
                .arg(bm.note.isEmpty() ? QString() : QStringLiteral(" · ") + bm.note));
        }
    }

    analysis::BookmarkAndNoteStore& store_;
    QString currentFen_;
    std::size_t currentPly_ = 0;
    QListWidget* list_ = nullptr;
    QLineEdit* labelEdit_ = nullptr;
    QPlainTextEdit* noteEdit_ = nullptr;
};

} // namespace zelyrachess::ui
