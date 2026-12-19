#pragma once

#include "packages/package_install.h"

#include <filesystem>
#include <chrono>
#include <vector>

namespace zelyrachess::packages {

struct InstalledPackage final {
    QString id;
    QString version;
    QString title;
    QString description;
    QString publisher;
    QString sourceId;
    QString sourceVersion;
    QString licenseSpdx;
    QString licenseFile;
    QString installedAt;
    quint64 sourceGameCount = 0;
    quint64 storedGameCount = 0;
    bool active = false;
    std::filesystem::path databasePath;
};

struct PackageStoreReport final {
    std::vector<InstalledPackage> packages;
    QString error;
    QString warning;
    [[nodiscard]] explicit operator bool() const noexcept { return error.isEmpty(); }
};

struct PackageStoreRecoveryReport final {
    std::size_t staleStagingRemoved = 0;
    std::size_t orphanedPromotionsRemoved = 0;
    std::size_t interruptedRemovalsRestored = 0;
    std::size_t committedRemovalsCleaned = 0;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return error.isEmpty(); }
};

// Installs an authenticated PGN package below dataDirectory. The registry is
// replaced atomically only after the verified database has been promoted.
// Versions are retained so a previous version can be reactivated or removed.
// This operation is synchronous and must run on a worker thread in GUI code.
[[nodiscard]] PackageStoreReport installPgnPackage(
    const std::filesystem::path& archivePath,
    const QHash<QString, QByteArray>& trustedKeys,
    const DataSourceRegistryResult& sourceRegistry,
    const std::filesystem::path& dataDirectory,
    const PackageInstallOptions& options = {},
    PackageInstallCancelled isCancelled = {},
    PackageInstallProgressHandler progress = {});

// Listing may reconcile stale managed paths and should run from a worker thread.
[[nodiscard]] PackageStoreReport installedPackages(const std::filesystem::path& dataDirectory);
// Reconciles only managed package paths while holding the package-store lock.
// Orphan data is deleted only after minimumOrphanAge; interrupted removals of
// still-registered packages are restored immediately when their final path is absent.
[[nodiscard]] PackageStoreRecoveryReport recoverPackageStore(
    const std::filesystem::path& dataDirectory,
    std::chrono::seconds minimumOrphanAge = std::chrono::hours(24));
[[nodiscard]] PackageStoreReport activatePackageVersion(
    const std::filesystem::path& dataDirectory, const QString& id, const QString& version);
[[nodiscard]] PackageStoreReport removePackageVersion(
    const std::filesystem::path& dataDirectory, const QString& id, const QString& version);

} // namespace zelyrachess::packages
