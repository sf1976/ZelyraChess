#pragma once

#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>
#include <QVersionNumber>
#include <algorithm>
#include <functional>
#include <vector>
#include "ui/widgets/dialog_window.h"

namespace zelyrachess::ui {

enum class InstallationKind {
    Source,
    DebianPackage,
    AppImage,
};

inline InstallationKind detectInstallationKind(const QString& executablePath,
                                               const QString& appImageEnv,
                                               const QString& appDirEnv = {}) {
    if (!appImageEnv.trimmed().isEmpty() || !appDirEnv.trimmed().isEmpty()) {
        return InstallationKind::AppImage;
    }
    const auto normalized = QDir::cleanPath(executablePath);
    if (normalized.startsWith(QStringLiteral("/usr/bin/")) ||
        normalized.startsWith(QStringLiteral("/usr/games/"))) {
        return InstallationKind::DebianPackage;
    }
    return InstallationKind::Source;
}

inline QVersionNumber parseUpdateVersion(const QString& text) {
    static const QRegularExpression format(QStringLiteral("\\A[0-9]+\\.[0-9]+\\.[0-9]+(?:\\.[0-9]+)?\\z"));
    if (!format.match(text).hasMatch()) return {};
    qsizetype suffixIndex = 0;
    const auto version = QVersionNumber::fromString(text, &suffixIndex);
    return suffixIndex == text.size() ? version : QVersionNumber{};
}

struct UpdateRelease {
    QVersionNumber version;
    QString tag;
    QString notes;
};

inline std::vector<UpdateRelease> availableUpdateReleases(const QJsonArray& entries,
                                                          const QVersionNumber& current) {
    std::vector<UpdateRelease> updates;
    for (const auto& entry : entries) {
        const auto release = entry.toObject();
        if (release.value("draft").toBool(true) || release.value("prerelease").toBool(true)) continue;
        const auto tag = release.value("tag_name").toString();
        if (!tag.startsWith(QLatin1Char('v')) ||
            release.value("html_url").toString() != QStringLiteral("https://github.com/sf1976/ZelyraChess/releases/tag/") + tag)
            continue;
        const auto version = parseUpdateVersion(tag.mid(1)).normalized();
        if (!version.isNull() && version > current.normalized())
            updates.push_back({version, tag, release.value("body").toString()});
    }
    std::ranges::sort(updates, std::greater{}, &UpdateRelease::version);
    const auto duplicates = std::ranges::unique(updates, {}, &UpdateRelease::version);
    updates.erase(duplicates.begin(), duplicates.end());
    return updates;
}

class UpdateProgressDialog final : public QDialog {
public:
    using QDialog::QDialog;
    void finish() { running_ = false; }
    void reject() override { if (!running_) QDialog::reject(); }

private:
    bool running_ = true;
};

class UpdatePromptDialog final : public QDialog {
public:
    UpdatePromptDialog(const QString& title, const QString& message, QWidget* parent = nullptr,
                       const QString& acceptLabel = {})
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
        const auto actionText = acceptLabel.isEmpty() ? QObject::tr("Build and install") : acceptLabel;
        auto* installButton = buttons->addButton(actionText, QDialogButtonBox::AcceptRole);
        installButton->setObjectName(QStringLiteral("updateBuildInstallButton"));
        auto* cancelButton = buttons->addButton(QDialogButtonBox::Cancel);
        cancelButton->setObjectName(QStringLiteral("updateCancelButton"));
        layout->addWidget(buttons);
        QObject::connect(installButton, &QPushButton::clicked, this, &QDialog::accept);
        QObject::connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    }
};

} // namespace zelyrachess::ui
