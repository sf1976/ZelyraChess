#pragma once

#include "packages/library_catalog.h"
#include "ui/widgets/dialog_window.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace zelyrachess::ui {

class OnlineLibraryDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(OnlineLibraryDialog)

public:
    OnlineLibraryDialog(const std::vector<packages::LibraryDataset>& datasets, QWidget* parent)
        : QDialog(parent), datasets_(datasets) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("onlineLibraryCatalog"));
        setWindowTitle(tr("Online catalog"));
        resize(820, 440);
        auto* layout = new QVBoxLayout(this);
        list_ = new QTreeWidget(this);
        list_->setObjectName(QStringLiteral("onlineLibraryDatasets"));
        list_->setRootIsDecorated(false);
        list_->setUniformRowHeights(true);
        list_->setHeaderLabels({tr("Dataset"), tr("Download size"), tr("License")});
        list_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        for (const auto& item : datasets_) {
            const auto license = item.kind == packages::LibraryKind::Tablebase ? tr("Public domain") : item.license;
            new QTreeWidgetItem(list_, {item.title, QLocale().formattedDataSize(static_cast<qint64>(item.size)), license});
        }
        layout->addWidget(list_, 1);

        auto* description = new QLabel(this);
        description->setWordWrap(true);
        description->setTextFormat(Qt::PlainText);
        layout->addWidget(description);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
        auto* use = buttons->addButton(tr("Download and use"), QDialogButtonBox::AcceptRole);
        use->setObjectName(QStringLiteral("downloadLibraryDataset"));
        auto* source = buttons->addButton(tr("Source"), QDialogButtonBox::ActionRole);
        auto* rights = buttons->addButton(tr("License"), QDialogButtonBox::ActionRole);
        layout->addWidget(buttons);
        connect(list_, &QTreeWidget::currentItemChanged, this, [this, description, use, source, rights] {
            const auto* item = selectedDataset();
            description->setText(item ? item->description : QString{});
            use->setEnabled(item);
            source->setEnabled(item);
            rights->setEnabled(item);
        });
        connect(source, &QPushButton::clicked, this, [this] {
            if (const auto* item = selectedDataset()) QDesktopServices::openUrl(item->source);
        });
        connect(rights, &QPushButton::clicked, this, [this] {
            if (const auto* item = selectedDataset()) QDesktopServices::openUrl(item->licenseUrl);
        });
        connect(buttons, &QDialogButtonBox::accepted, this, [this] { if (selectedDataset()) accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        list_->setCurrentItem(list_->topLevelItem(0));
    }

    [[nodiscard]] const packages::LibraryDataset* selectedDataset() const {
        const auto index = list_->indexOfTopLevelItem(list_->currentItem());
        return index >= 0 ? &datasets_[static_cast<std::size_t>(index)] : nullptr;
    }

private:
    const std::vector<packages::LibraryDataset>& datasets_;
    QTreeWidget* list_{};
};

} // namespace zelyrachess::ui
