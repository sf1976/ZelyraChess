#pragma once

#include "database/database.h"
#include "ui/widgets/dialog_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHeaderView>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>

namespace zelyrachess::ui {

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
        const auto metadata = settings_ ? settings_->value(metadataKey()).toMap() : QVariantMap{};
        int selectedRow = -1;
        for (int row = 0; row < paths.size(); ++row) {
            const auto& path = paths.at(row);
            const auto record = metadata.value(path).toMap();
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

        auto* watcher = new QFutureWatcher<std::vector<FileDetails>>(this);
        connect(watcher, &QFutureWatcher<std::vector<FileDetails>>::finished, this, [this, watcher, use] {
            const auto results = watcher->result();
            watcher->deleteLater();
            const QLocale locale;
            for (int row = 0; row < table_->rowCount(); ++row) {
                const auto& item = results.at(static_cast<std::size_t>(row));
                auto* format = table_->item(row, Format);
                format->setData(Qt::UserRole, item.valid);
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
    };

    static QString metadataKey() { return QStringLiteral("database/registryMetadata_v1"); }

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
        return details;
    }

    [[nodiscard]] bool canUseSelection() const {
        const int row = table_->currentRow();
        return row >= 0 && table_->item(row, Format)->data(Qt::UserRole).toBool();
    }

    void save() {
        if (!settings_) return;
        auto metadata = settings_->value(metadataKey()).toMap();
        for (int row = 0; row < table_->rowCount(); ++row) {
            const auto* role = qobject_cast<QComboBox*>(table_->cellWidget(row, Role));
            const auto* tags = qobject_cast<QLineEdit*>(table_->cellWidget(row, Tags));
            const auto* favorite = qobject_cast<QCheckBox*>(table_->cellWidget(row, Favorite));
            metadata.insert(table_->item(row, Path)->text(), QVariantMap{
                {QStringLiteral("role"), role->currentData()},
                {QStringLiteral("tags"), tags->text().trimmed()},
                {QStringLiteral("favorite"), favorite->isChecked()}});
        }
        settings_->setValue(metadataKey(), metadata);
    }

    QSettings* settings_ = nullptr;
    QTableWidget* table_ = nullptr;
    QString selectedDatabase_;
};

} // namespace zelyrachess::ui
