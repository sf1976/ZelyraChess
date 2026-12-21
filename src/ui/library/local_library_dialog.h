#pragma once

#include "ui/widgets/dialog_window.h"

#include <QDialogButtonBox>
#include <QDesktopServices>
#include <QDir>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <optional>
#include <vector>

namespace zelyrachess::ui {

class LocalLibraryDialog final : public QDialog {
public:
    enum class Kind { Book, Tablebase, Database, Pgn, Epd };
    enum class Action { Use, Online, SignedPackages, ImportOwn, SaveCurrent, ViewOwn, OpenRegistry };
    struct Entry { Kind kind; QString path; };

    LocalLibraryDialog(const QDir& root, QWidget* parent) : QDialog(parent) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("localDataLibrary"));
        setWindowTitle(QObject::tr("Local data library"));
        resize(780, 440);
        auto* layout = new QVBoxLayout(this);
        auto* hint = new QLabel(
            QObject::tr("The local data library lists all chess files (opening books, Syzygy tablebases, PGN/EPD & SQLite databases) stored inside your local library folder. Choosing \"Use selected\" on a SQLite database automatically registers it in the Database Registry."),
            this);
        hint->setWordWrap(true);
        layout->addWidget(hint);
        auto* location = new QLabel(QObject::tr("Library folder: %1").arg(root.absolutePath()), this);
        location->setTextFormat(Qt::PlainText);
        location->setTextInteractionFlags(Qt::TextSelectableByMouse);
        location->setStyleSheet(QStringLiteral("font-weight: 600;"));
        layout->addWidget(location);

        list_ = new QTreeWidget(this);
        list_->setObjectName(QStringLiteral("localLibraryEntries"));
        list_->setRootIsDecorated(false);
        list_->setUniformRowHeights(true);
        list_->setHeaderLabels({QObject::tr("Name"), QObject::tr("Type"), QObject::tr("File size")});
        list_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        layout->addWidget(list_);

        const auto files = QDir::Files | QDir::Readable | QDir::NoSymLinks;
        const auto scan = [&](const char* folder, const QStringList& patterns, Kind kind, const QString& type) {
            const QDir category(root.filePath(QString::fromLatin1(folder)));
            for (const auto& file : category.entryInfoList(patterns, files)) addEntry(kind, file, type);
            for (const auto& subfolder : category.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks))
                for (const auto& file : QDir(subfolder.absoluteFilePath()).entryInfoList(patterns, files)) addEntry(kind, file, type);
        };
        scan("openings", {"*.bin"}, Kind::Book, QObject::tr("Opening book"));
        for (const auto& directory : QDir(root.filePath("tablebases")).entryInfoList(
                 QDir::Dirs | QDir::Readable | QDir::NoDotAndDotDot | QDir::NoSymLinks)) {
            if (!QDir(directory.absoluteFilePath()).entryList({"*.rtbw"}, files).isEmpty())
                addEntry(Kind::Tablebase, directory, QObject::tr("Syzygy tablebases"));
        }
        scan("games", {"*.sqlite", "*.db"}, Kind::Database, QObject::tr("Game database"));
        scan("games", {"*.pgn"}, Kind::Pgn, QObject::tr("PGN collection"));
        scan("positions", {"*.epd"}, Kind::Epd, QObject::tr("Training positions"));

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        auto* openFolder = buttons->addButton(QObject::tr("Open library folder"), QDialogButtonBox::ActionRole);
        auto* openRegistry = buttons->addButton(QObject::tr("Database registry…"), QDialogButtonBox::ActionRole);
        connect(openRegistry, &QPushButton::clicked, this, [this] { action_ = Action::OpenRegistry; accept(); });
        auto* online = buttons->addButton(QObject::tr("Online catalog…"), QDialogButtonBox::ActionRole);
        auto* signedPackages = buttons->addButton(QObject::tr("Signed packages…"), QDialogButtonBox::ActionRole);
        signedPackages->setObjectName(QStringLiteral("browseOfficialSignedPackages"));
        auto* own = buttons->addButton(QObject::tr("Own games"), QDialogButtonBox::ActionRole);
        auto* ownMenu = new QMenu(own);
        own->setMenu(ownMenu);
        const auto choose = [this](Action action) { action_ = action; accept(); };
        ownMenu->addAction(QObject::tr("View own games…"), this, [choose] { choose(Action::ViewOwn); });
        auto* importOwn = ownMenu->addAction(QObject::tr("Import own PGN…"), this, [choose] { choose(Action::ImportOwn); });
        importOwn->setObjectName(QStringLiteral("importOwnPgnFromLibrary"));
        auto* saveCurrent = ownMenu->addAction(QObject::tr("Save current game"), this, [choose] { choose(Action::SaveCurrent); });
        saveCurrent->setObjectName(QStringLiteral("saveCurrentGameFromLibrary"));
        connect(online, &QPushButton::clicked, this, [choose] { choose(Action::Online); });
        connect(signedPackages, &QPushButton::clicked, this, [choose] { choose(Action::SignedPackages); });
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

    [[nodiscard]] Action action() const noexcept { return action_; }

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
    Action action_ = Action::Use;
};

} // namespace zelyrachess::ui
