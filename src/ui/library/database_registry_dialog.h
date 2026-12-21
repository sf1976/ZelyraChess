#pragma once

#include "database/database.h"
#include "database/pgn_import.h"
#include "ui/widgets/dialog_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QHeaderView>
#include <QLineEdit>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>

namespace zelyrachess::ui {

inline constexpr auto registryMetadataKey = "database/registryMetadata_v1";

class DatabaseRegistryDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(DatabaseRegistryDialog)

public:
    DatabaseRegistryDialog(const QStringList& paths, const QString& selected, const QString& privateDatabase,
                           QSettings* settings, QWidget* parent)
        : QDialog(parent), settings_(settings) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("databaseRegistry"));
        setWindowTitle(tr("Database registry"));
        resize(1060, 480);

        auto* layout = new QVBoxLayout(this);
        auto* hint = new QLabel(
            tr("The Database Registry tracks your registered SQLite game databases from any folder on disk (independent of the Local Data Library folder) together with role, tags, favorites, and provenance."),
            this);
        hint->setWordWrap(true);
        layout->addWidget(hint);
        table_ = new QTableWidget(paths.size(), ColumnCount, this);
        table_->setObjectName(QStringLiteral("databaseRegistryEntries"));
        table_->setHorizontalHeaderLabels({tr("Database path"), tr("Format"), tr("Size"), tr("Games"), tr("Modified"),
                                           tr("Access"), tr("Role"), tr("Tags"), tr("Favorite")});
        table_->verticalHeader()->hide();
        table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        table_->horizontalHeader()->setSectionResizeMode(Path, QHeaderView::Stretch);
        table_->setSelectionBehavior(QAbstractItemView::SelectRows);
        table_->setSelectionMode(QAbstractItemView::SingleSelection);
        table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(table_, 1);
        metadata_ = settings_ ? settings_->value(QLatin1String(registryMetadataKey)).toMap() : QVariantMap{};
        int selectedRow = -1;
        for (int row = 0; row < paths.size(); ++row) {
            const auto& path = paths.at(row);
            const auto record = metadata_.value(path).toMap();
            table_->setItem(row, Path, new QTableWidgetItem(path));
            table_->setItem(row, Format, new QTableWidgetItem(tr("Reading…")));
            auto* role = new QComboBox(table_);
            role->addItem(tr("Personal"), QStringLiteral("personal"));
            role->addItem(tr("Reference"), QStringLiteral("reference"));
            role->addItem(tr("Training"), QStringLiteral("training"));
            const auto defaultRole = path == privateDatabase ? QStringLiteral("personal") : QStringLiteral("reference");
            auto roleIndex = role->findData(record.value(QStringLiteral("role"), defaultRole));
            if (roleIndex < 0) roleIndex = role->findData(defaultRole);
            role->setCurrentIndex(roleIndex);
            role->setAccessibleName(tr("Role"));
            const auto naturalSize = role->sizeHint();
            role->setMinimumSize(naturalSize * 2);
            table_->setRowHeight(row, std::max(table_->rowHeight(row), role->minimumHeight()));
            table_->setCellWidget(row, Role, role);
            auto* tags = new QLineEdit(record.value(QStringLiteral("tags")).toString(), table_);
            tags->setAccessibleName(tr("Tags for %1").arg(path));
            tags->setMaxLength(512);
            table_->setCellWidget(row, Tags, tags);
            auto* favorite = new QCheckBox(table_);
            favorite->setAccessibleName(tr("Favorite database %1").arg(path));
            favorite->setChecked(record.value(QStringLiteral("favorite")).toBool());
            table_->setCellWidget(row, Favorite, favorite);
            if (path == selected) selectedRow = row;
        }
        if (!paths.isEmpty()) table_->selectRow(selectedRow >= 0 ? selectedRow : 0);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        auto* use = buttons->addButton(tr("Save and use selected"), QDialogButtonBox::ActionRole);
        use->setObjectName(QStringLiteral("useRegistryDatabase"));
        use->setEnabled(false);
        auto* provenance = buttons->addButton(tr("Provenance…"), QDialogButtonBox::ActionRole);
        provenance->setEnabled(!paths.isEmpty());
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] { save(); accept(); });
        connect(use, &QPushButton::clicked, this, [this] {
            if (!canUseSelection()) return;
            selectedDatabase_ = table_->item(table_->currentRow(), Path)->text();
            save();
            accept();
        });
        connect(table_, &QTableWidget::itemSelectionChanged, this, [this, use] { use->setEnabled(canUseSelection()); });
        connect(provenance, &QPushButton::clicked, this, [this] { editProvenance(); });

        auto* watcher = new QFutureWatcher<std::vector<FileDetails>>(this);
        connect(watcher, &QFutureWatcher<std::vector<FileDetails>>::finished, this, [this, watcher, use] {
            const auto results = watcher->result();
            watcher->deleteLater();
            const QLocale locale;
            for (int row = 0; row < table_->rowCount(); ++row) {
                const auto& item = results.at(static_cast<std::size_t>(row));
                auto* format = table_->item(row, Format);
                format->setData(Qt::UserRole, item.valid);
                format->setData(Qt::UserRole + 1, item.importHistory);
                format->setText(item.valid ? tr("ZelyraChess SQLite v%1").arg(item.schema) : tr("Unavailable"));
                format->setToolTip(item.error);
                if (!item.modified.isValid()) continue;
                table_->setItem(row, Size, new QTableWidgetItem(locale.formattedDataSize(item.size)));
                table_->setItem(row, Modified, new QTableWidgetItem(locale.toString(item.modified, QLocale::ShortFormat)));
                if (!item.valid) continue;
                table_->setItem(row, Games, new QTableWidgetItem(locale.toString(item.games)));
                table_->setItem(row, Access, new QTableWidgetItem(item.writable ? tr("Read/write") : tr("Read-only")));
            }
            use->setEnabled(canUseSelection());
        });
        watcher->setFuture(QtConcurrent::run([paths] {
            std::vector<FileDetails> results;
            results.reserve(static_cast<std::size_t>(paths.size()));
            for (const auto& path : paths) results.push_back(readDetails(path));
            return results;
        }));
    }

    [[nodiscard]] QString selectedDatabase() const { return selectedDatabase_; }

private:
    enum Column { Path, Format, Size, Games, Modified, Access, Role, Tags, Favorite, ColumnCount };
    struct FileDetails {
        bool valid = false;
        int schema = 0;
        qint64 size = 0;
        qlonglong games = 0;
        QDateTime modified;
        bool writable = false;
        QString error;
        QString importHistory;
    };

    static FileDetails readDetails(const QString& path) {
        FileDetails details;
        const QFileInfo file(path);
        if (!file.isFile()) return details;
        details.size = file.size();
        details.modified = file.lastModified();
        details.writable = file.isWritable() && QFileInfo(file.absolutePath()).isWritable();
        database::Database db;
        const auto nativePath = QFile::encodeName(path);
        auto error = db.openReadOnly(std::filesystem::path(nativePath.constData()));
        std::int64_t count = 0;
        if (!error) error = db.scalarInt64("SELECT count(*) FROM games", count);
        if (error) {
            details.error = QString::fromStdString(error->message);
            return details;
        }
        details.valid = true;
        details.schema = db.schemaVersion();
        details.games = count;
        const auto imports = db.recentPgnImportSources();
        QStringList history;
        for (const auto& entry : imports.sources) {
            history.append(tr("%1 · %2\n%3\nSHA-256 %4")
                .arg(QString::fromStdString(entry.importedAt), entry.complete ? tr("Completed") : tr("In progress"),
                     QFile::decodeName(entry.path.c_str()), QString::fromStdString(entry.sha256)));
        }
        details.importHistory = history.join(QStringLiteral("\n\n"));
        return details;
    }

    [[nodiscard]] bool canUseSelection() const {
        const int row = table_->currentRow();
        return row >= 0 && table_->item(row, Format)->data(Qt::UserRole).toBool();
    }

    void save() {
        if (!settings_) return;
        const auto key = QLatin1String(registryMetadataKey);
        auto current = settings_->value(key).toMap();
        for (int row = 0; row < table_->rowCount(); ++row) {
            const auto* role = qobject_cast<QComboBox*>(table_->cellWidget(row, Role));
            const auto* tags = qobject_cast<QLineEdit*>(table_->cellWidget(row, Tags));
            const auto* favorite = qobject_cast<QCheckBox*>(table_->cellWidget(row, Favorite));
            const auto path = table_->item(row, Path)->text();
            auto record = current.value(path).toMap();
            if (editedProvenance_.contains(path)) {
                const auto edited = metadata_.value(path).toMap();
                record.insert(QStringLiteral("source"), edited.value(QStringLiteral("source")));
                record.insert(QStringLiteral("license"), edited.value(QStringLiteral("license")));
            }
            record.insert(QStringLiteral("role"), role->currentData());
            record.insert(QStringLiteral("tags"), tags->text().trimmed());
            record.insert(QStringLiteral("favorite"), favorite->isChecked());
            current.insert(path, record);
        }
        settings_->setValue(key, current);
    }

    void editProvenance() {
        const int row = table_->currentRow();
        if (row < 0) return;
        const auto path = table_->item(row, Path)->text();
        auto record = metadata_.value(path).toMap();
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Collection provenance"));
        dialog.resize(640, 380);
        auto* layout = new QFormLayout(&dialog);
        auto* source = new QLineEdit(record.value(QStringLiteral("source")).toString(), &dialog);
        auto* license = new QLineEdit(record.value(QStringLiteral("license")).toString(), &dialog);
        source->setMaxLength(2048);
        license->setMaxLength(512);
        layout->addRow(tr("Source"), source);
        layout->addRow(tr("License"), license);
        QStringList entries;
        for (const auto& key : {QStringLiteral("retrievedAt"), QStringLiteral("checksum")}) {
            const auto value = record.value(key).toString();
            if (!value.isEmpty()) entries.append(value);
        }
        const auto imports = table_->item(row, Format)->data(Qt::UserRole + 1).toString();
        if (!imports.isEmpty()) entries.append(imports);
        auto* history = new QPlainTextEdit(entries.join(QStringLiteral("\n\n")), &dialog);
        history->setReadOnly(true);
        layout->addRow(tr("Recent imports and checksums"), history);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout->addRow(buttons);
        if (dialog.exec() != QDialog::Accepted) return;
        record.insert(QStringLiteral("source"), source->text().trimmed());
        record.insert(QStringLiteral("license"), license->text().trimmed());
        metadata_.insert(path, record);
        editedProvenance_.append(path);
    }

    QSettings* settings_ = nullptr;
    QVariantMap metadata_;
    QStringList editedProvenance_;
    QTableWidget* table_ = nullptr;
    QString selectedDatabase_;
};

} // namespace zelyrachess::ui
