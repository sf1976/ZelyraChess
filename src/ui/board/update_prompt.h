#pragma once

#include <QDialog>
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>
#include <QVersionNumber>
#include "ui/widgets/dialog_window.h"

namespace zelyrachess::ui {

inline QVersionNumber parseUpdateVersion(const QString& text) {
    static const QRegularExpression format(QStringLiteral("\\A[0-9]+\\.[0-9]+\\.[0-9]+(?:\\.[0-9]+)?\\z"));
    if (!format.match(text).hasMatch()) return {};
    qsizetype suffixIndex = 0;
    const auto version = QVersionNumber::fromString(text, &suffixIndex);
    return suffixIndex == text.size() ? version : QVersionNumber{};
}

class UpdatePromptDialog final : public QDialog {
public:
    UpdatePromptDialog(const QString& title, const QString& message, QWidget* parent = nullptr)
        : QDialog(parent) {
        zelyrachess::ui::enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("updatePromptDialog"));
        setWindowTitle(title);
        setWindowModality(Qt::WindowModal);
        setMinimumSize(480, 360);
        resize(680, 520);

        auto* layout = new QVBoxLayout(this);
        auto* releaseNotes = new QPlainTextEdit(this);
        releaseNotes->setObjectName(QStringLiteral("updateReleaseNotes"));
        releaseNotes->setReadOnly(true);
        releaseNotes->setPlainText(message);
        layout->addWidget(releaseNotes, 1);

        auto* buttons = new QDialogButtonBox(this);
        auto* installButton = buttons->addButton(QObject::tr("Build and install"), QDialogButtonBox::AcceptRole);
        installButton->setObjectName(QStringLiteral("updateBuildInstallButton"));
        auto* cancelButton = buttons->addButton(QDialogButtonBox::Cancel);
        cancelButton->setObjectName(QStringLiteral("updateCancelButton"));
        layout->addWidget(buttons);
        QObject::connect(installButton, &QPushButton::clicked, this, &QDialog::accept);
        QObject::connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    }
};

} // namespace zelyrachess::ui
