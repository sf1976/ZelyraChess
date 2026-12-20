#pragma once

#include "ui/widgets/dialog_window.h"

#include <QDialogButtonBox>
#include <QDesktopServices>
#include <QDir>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <optional>
#include <vector>

namespace zelyrachess::ui {

class LocalLibraryDialog final : public QDialog {
public:
    enum class Kind { Book, Tablebase, Database, Pgn };
    struct Entry { Kind kind; QString path; };

    LocalLibraryDialog(const QDir& root, QWidget* parent) : QDialog(parent) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("localDataLibrary"));
        setWindowTitle(QObject::tr("Local data library"));
        resize(620, 420);
        auto* layout = new QVBoxLayout(this);
        auto* location = new QLabel(root.absolutePath(), this);
        location->setTextFormat(Qt::PlainText);
        location->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(location);

        list_ = new QTreeWidget(this);
        list_->setObjectName(QStringLiteral("localLibraryEntries"));
        list_->setRootIsDecorated(false);
        list_->setUniformRowHeights(true);
        list_->setHeaderLabels({QObject::tr("Name"), QObject::tr("Type"), QObject::tr("File size")});
        list_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        layout->addWidget(list_);

        const auto files = QDir::Files | QDir::Readable | QDir::NoSymLinks;
        for (const auto& file : QDir(root.filePath("openings")).entryInfoList({"*.bin"}, files))
            addEntry(Kind::Book, file, QObject::tr("Opening book"));
        for (const auto& directory : QDir(root.filePath("tablebases")).entryInfoList(
                 QDir::Dirs | QDir::Readable | QDir::NoDotAndDotDot | QDir::NoSymLinks)) {
            if (!QDir(directory.absoluteFilePath()).entryList({"*.rtbw"}, files).isEmpty())
                addEntry(Kind::Tablebase, directory, QObject::tr("Syzygy tablebases"));
        }
        for (const auto& file : QDir(root.filePath("games")).entryInfoList({"*.sqlite", "*.db"}, files))
            addEntry(Kind::Database, file, QObject::tr("Game database"));
        for (const auto& file : QDir(root.filePath("games")).entryInfoList({"*.pgn"}, files))
            addEntry(Kind::Pgn, file, QObject::tr("PGN collection"));

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        auto* openFolder = buttons->addButton(QObject::tr("Open library folder"), QDialogButtonBox::ActionRole);
        auto* use = buttons->addButton(QObject::tr("Use selected"), QDialogButtonBox::AcceptRole);
        use->setObjectName(QStringLiteral("useLocalLibraryEntry"));
        use->setEnabled(false);
        layout->addWidget(buttons);
        connect(openFolder, &QPushButton::clicked, this, [root] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(root.absolutePath()));
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(use, &QPushButton::clicked, this, &QDialog::accept);
        connect(list_, &QTreeWidget::currentItemChanged, this, [this, use] {
            const auto entry = selectedEntry();
            use->setEnabled(entry.has_value());
            use->setText(entry && entry->kind == Kind::Pgn ? QObject::tr("Import PGN…") : QObject::tr("Use selected"));
        });
        connect(list_, &QTreeWidget::itemActivated, this, [this] { if (selectedEntry()) accept(); });
        if (list_->topLevelItemCount() > 0) list_->setCurrentItem(list_->topLevelItem(0));
    }

    [[nodiscard]] std::optional<Entry> selectedEntry() const {
        if (!list_->currentItem()) return std::nullopt;
        return entries_.at(static_cast<std::size_t>(list_->currentItem()->data(0, Qt::UserRole).toUInt()));
    }

private:
    void addEntry(Kind kind, const QFileInfo& file, const QString& type) {
        const auto size = file.isFile() ? QLocale().formattedDataSize(file.size()) : QString{};
        auto* item = new QTreeWidgetItem(list_, {file.fileName(), type, size});
        item->setData(0, Qt::UserRole, static_cast<uint>(entries_.size()));
        item->setToolTip(0, file.absoluteFilePath());
        entries_.push_back({kind, file.absoluteFilePath()});
    }

    QTreeWidget* list_;
    std::vector<Entry> entries_;
};

} // namespace zelyrachess::ui
