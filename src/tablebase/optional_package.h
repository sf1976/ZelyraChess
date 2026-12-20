#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

#include <functional>
#include <optional>
#include <vector>

namespace zelyrachess::tablebase::package {

struct File final {
    QString path;
    quint64 bytes = 0;
    QByteArray sha256;
};

struct Descriptor final {
    QString id;
    QString version;
    QString title;
    QUrl archiveUrl;
    quint64 archiveBytes = 0;
    QByteArray archiveSha256;
    quint64 uncompressedBytes = 0;
    std::vector<File> files;
};

struct DescriptorResult final {
    std::optional<Descriptor> descriptor;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return descriptor.has_value(); }
};

enum class Phase { Downloading, Verifying, Installing };
struct Progress final { Phase phase = Phase::Downloading; quint64 completed = 0; quint64 total = 0; };
using Cancelled = std::function<bool()>;
using ProgressHandler = std::function<void(const Progress&)>;

struct Result final {
    QString installedPath;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return error.isEmpty() && !installedPath.isEmpty(); }
};

[[nodiscard]] DescriptorResult parseDescriptor(const QByteArray& descriptorJson,
                                               const QByteArray& sourceManifestJson);
[[nodiscard]] Result verifyAndInstallArchive(const Descriptor& descriptor, const QString& archivePath,
                                             const QString& installRoot, Cancelled cancelled = {},
                                             ProgressHandler progress = {});
[[nodiscard]] Result downloadAndInstall(const Descriptor& descriptor, const QString& cacheDirectory,
                                        const QString& installRoot, Cancelled cancelled = {},
                                        ProgressHandler progress = {});
[[nodiscard]] bool removeInstalledPackage(const QString& installRoot, QString* error = nullptr);
[[nodiscard]] bool isInstalled(const QString& installRoot);

} // namespace zelyrachess::tablebase::package
