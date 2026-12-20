#pragma once

#include "engine/uci/engine_registry.h"
#include "ui/widgets/dialog_window.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProcess>
#include <QPushButton>
#include <QVBoxLayout>

namespace zelyrachess::ui {

class EngineInstallDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(EngineInstallDialog)

public:
    EngineInstallDialog(const engine::EngineCatalogEntry& entry, QWidget* parent)
        : QDialog(parent), entry_(entry) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("engineInstallDialog"));
        setWindowTitle(tr("Set up %1").arg(QString::fromLatin1(entry.name)));

        auto* layout = new QVBoxLayout(this);
        auto* source = new QLabel(tr("Download and extract the Linux build from the <a href=\"%1\">official project</a>. "
                                     "Select its executable below.").arg(QString::fromLatin1(entry.projectUrl)), this);
        if (entry.network == engine::EngineNetwork::Maia) {
            source->setText(tr("Download a <a href=\"%1\">Maia network</a> and select an executable from "
                               "<a href=\"https://github.com/LeelaChessZero/lc0/releases\">Lc0 0.32 or newer</a>.")
                                .arg(QString::fromLatin1(entry.projectUrl)));
        }
        source->setTextFormat(Qt::RichText);
        source->setOpenExternalLinks(true);
        source->setWordWrap(true);
        layout->addWidget(source);

        auto* fields = new QFormLayout;
        program_ = fileField(*fields, tr("Executable"), QStringLiteral("engineInstallExecutable"));
        auto executable = QStandardPaths::findExecutable(QString::fromLatin1(entry.binary));
        if (executable.isEmpty())
            executable = QStandardPaths::findExecutable(QString::fromLatin1(entry.binary), {QStringLiteral("/usr/games")});
        program_->setText(executable);
        if (entry.network != engine::EngineNetwork::None)
            network_ = fileField(*fields, tr("Network file"), QStringLiteral("engineInstallNetwork"));
        arguments_ = new QLineEdit(this);
        fields->addRow(tr("Additional arguments"), arguments_);
        if (QString::fromLatin1(entry.binary) == QStringLiteral("gnuchess")) arguments_->setText(QStringLiteral("--uci"));
        layout->addLayout(fields);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        auto* save = buttons->button(QDialogButtonBox::Save);
        const auto validate = [this, save] {
            const QFileInfo program(program_->text());
            const QFileInfo network(network_ ? network_->text() : QString{});
            const bool needsNetwork = entry_.network == engine::EngineNetwork::Maia ||
                (network_ && !network_->text().isEmpty());
            save->setEnabled(program.isFile() && program.isExecutable() &&
                (!needsNetwork || (network.isFile() && network.isReadable())));
        };
        connect(program_, &QLineEdit::textChanged, this, validate);
        if (network_) connect(network_, &QLineEdit::textChanged, this, validate);
        validate();
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        layout->addWidget(buttons);
        resize(620, sizeHint().height());
    }

    [[nodiscard]] engine::EngineProfile profile() const {
        auto name = QString::fromLatin1(entry_.name);
        QStringList args;
        if (entry_.network == engine::EngineNetwork::Maia) {
            args.append(QStringLiteral("policyhead"));
            name += QStringLiteral(" (%1)").arg(QFileInfo(network_->text()).baseName());
        }
        if (network_ && !network_->text().isEmpty())
            args.append(QStringLiteral("--weights=") + QFileInfo(network_->text()).absoluteFilePath());
        args.append(QProcess::splitCommand(arguments_->text()));
        return {name.left(128), QFileInfo(program_->text()).absoluteFilePath(), args, false};
    }

private:
    QLineEdit* fileField(QFormLayout& fields, const QString& label, const QString& objectName) {
        auto* row = new QHBoxLayout;
        auto* edit = new QLineEdit(this);
        edit->setObjectName(objectName);
        edit->setAccessibleName(label);
        auto* choose = new QPushButton(tr("Browse…"), this);
        choose->setAccessibleName(label + QStringLiteral(" — ") + choose->text());
        connect(choose, &QPushButton::clicked, this, [this, edit, label] {
            const auto path = QFileDialog::getOpenFileName(this, label, edit->text());
            if (!path.isEmpty()) edit->setText(path);
        });
        row->addWidget(edit, 1);
        row->addWidget(choose);
        fields.addRow(label, row);
        return edit;
    }

    engine::EngineCatalogEntry entry_;
    QLineEdit* program_{};
    QLineEdit* network_{};
    QLineEdit* arguments_{};
};

} // namespace zelyrachess::ui
