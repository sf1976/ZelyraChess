#include "packages/package_store.h"

#include "database/database.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <set>
#include <vector>

namespace zelyrachess::packages {
namespace {

constexpr auto kRegistryName = "installed-packages-v1.json";
constexpr auto kRegistryFormat = "zelyrachess-installed-packages";
constexpr qsizetype kMaximumRegisteredPackages = 4096;

QString pathString(const std::filesystem::path& path) {
    return QString::fromStdString(path.string());
}

bool validPackageId(const QString& id) {
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9-]{1,63}$"));
    return pattern.match(id).hasMatch();
}

bool validVersion(const QString& version) {
    static const QRegularExpression pattern(QStringLiteral(
        "^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)(-[0-9A-Za-z.-]+)?(\\+[0-9A-Za-z.-]+)?$"));
    return pattern.match(version).hasMatch();
}

std::filesystem::path packageDirectory(const std::filesystem::path& root,
                                       const QString& id, const QString& version) {
    return root / "packages" / id.toStdString() / version.toStdString();
}

bool isSymlink(const std::filesystem::path& path) {
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path, error);
    return !error && std::filesystem::is_symlink(status);
}

bool safeManagedDirectory(const std::filesystem::path& root,
                          const QString& id, const QString& version,
                          std::filesystem::path& directory, QString& error) {
    if (!validPackageId(id) || !validVersion(version)) {
        error = QStringLiteral("invalid package ID or semantic version");
        return false;
    }
    const auto packages = root / "packages";
    const auto package = packages / id.toStdString();
    directory = packageDirectory(root, id, version);
    if (isSymlink(packages) || isSymlink(package) || isSymlink(directory)) {
        error = QStringLiteral("package storage contains a symbolic link; refusing to follow it");
        return false;
    }
    return true;
}

QString registryPath(const std::filesystem::path& root) {
    return pathString(root / kRegistryName);
}

struct RegistryData final {
    std::vector<InstalledPackage> packages;
    QString error;
};

RegistryData readRegistry(const std::filesystem::path& root) {
    RegistryData result;
    QFile file(registryPath(root));
    if (!file.exists()) return result;
    if (!file.open(QIODevice::ReadOnly)) {
        result.error = QStringLiteral("could not read local package registry: ") + file.errorString();
        return result;
    }
    if (file.size() > 4 * 1024 * 1024) {
        result.error = QStringLiteral("local package registry exceeds the 4 MiB limit");
        return result;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.error = QStringLiteral("local package registry is malformed");
        return result;
    }
    const auto rootObject = document.object();
    if (rootObject.value(QStringLiteral("format")).toString() != QString::fromLatin1(kRegistryFormat) ||
        rootObject.value(QStringLiteral("formatVersion")).toInt(-1) != 1 ||
        !rootObject.value(QStringLiteral("packages")).isArray() ||
        rootObject.value(QStringLiteral("packages")).toArray().size() > kMaximumRegisteredPackages) {
        result.error = QStringLiteral("local package registry has an unsupported format");
        return result;
    }
    QHash<QString, int> activeCount;
    QSet<QString> versions;
    for (const auto& value : rootObject.value(QStringLiteral("packages")).toArray()) {
        if (!value.isObject()) {
            result.error = QStringLiteral("local package registry contains a malformed entry");
            return result;
        }
        const auto object = value.toObject();
        InstalledPackage package;
        package.id = object.value(QStringLiteral("id")).toString();
        package.version = object.value(QStringLiteral("version")).toString();
        package.title = object.value(QStringLiteral("title")).toString();
        package.description = object.value(QStringLiteral("description")).toString();
        package.publisher = object.value(QStringLiteral("publisher")).toString();
        package.sourceId = object.value(QStringLiteral("sourceId")).toString();
        package.sourceVersion = object.value(QStringLiteral("sourceVersion")).toString();
        package.licenseSpdx = object.value(QStringLiteral("licenseSpdx")).toString();
        package.licenseFile = object.value(QStringLiteral("licenseFile")).toString();
        package.installedAt = object.value(QStringLiteral("installedAt")).toString();
        const double sourceCount = object.value(QStringLiteral("sourceGameCount")).toDouble(-1.0);
        const double storedCount = object.value(QStringLiteral("storedGameCount")).toDouble(-1.0);
        package.active = object.value(QStringLiteral("active")).toBool(false);
        if (!validPackageId(package.id) || !validVersion(package.version) || package.title.isEmpty() ||
            package.sourceId.isEmpty() || package.licenseSpdx.isEmpty() || package.installedAt.isEmpty() ||
            sourceCount < 1 || storedCount < 1 || sourceCount != std::floor(sourceCount) ||
            storedCount != std::floor(storedCount) || storedCount > sourceCount) {
            result.error = QStringLiteral("local package registry contains invalid metadata for %1@%2 (games %3/%4)")
                .arg(package.id, package.version)
                .arg(sourceCount, 0, 'g', 12).arg(storedCount, 0, 'g', 12);
            return result;
        }
        package.sourceGameCount = static_cast<quint64>(sourceCount);
        package.storedGameCount = static_cast<quint64>(storedCount);
        const QString key = package.id + QLatin1Char('@') + package.version;
        if (versions.contains(key)) {
            result.error = QStringLiteral("local package registry contains duplicate package versions");
            return result;
        }
        versions.insert(key);
        if (package.active && ++activeCount[package.id] > 1) {
            result.error = QStringLiteral("local package registry has multiple active versions for one package");
            return result;
        }
        QString pathError;
        if (!safeManagedDirectory(root, package.id, package.version, package.databasePath, pathError)) {
            result.error = pathError;
            return result;
        }
        package.databasePath /= "games.sqlite3";
        result.packages.push_back(std::move(package));
    }
    return result;
}

bool managedChildren(const std::filesystem::path& parent,
                     std::vector<std::filesystem::path>& children, QString& error) {
    std::error_code fsError;
    if (!std::filesystem::exists(parent, fsError)) {
        if (fsError) error = QString::fromStdString(fsError.message());
        return error.isEmpty();
    }
    if (isSymlink(parent) || !std::filesystem::is_directory(parent, fsError) || fsError) {
        error = QStringLiteral("managed recovery path is not a safe directory");
        return false;
    }
    std::filesystem::directory_iterator iterator(parent, fsError), end;
    if (fsError) {
        error = QStringLiteral("could not scan package recovery directory: ") + QString::fromStdString(fsError.message());
        return false;
    }
    for (; iterator != end; iterator.increment(fsError)) {
        if (fsError) {
            error = QStringLiteral("could not scan package recovery directory: ") + QString::fromStdString(fsError.message());
            return false;
        }
        const auto status = iterator->symlink_status(fsError);
        if (fsError) {
            error = QStringLiteral("could not inspect package recovery entry: ") + QString::fromStdString(fsError.message());
            return false;
        }
        if (!std::filesystem::is_symlink(status) && std::filesystem::is_directory(status))
            children.push_back(iterator->path());
    }
    return true;
}

bool oldEnough(const std::filesystem::path& path, std::chrono::seconds minimumAge,
               bool& old, QString& error) {
    std::error_code fsError;
    const auto modified = std::filesystem::last_write_time(path, fsError);
    if (fsError) {
        error = QStringLiteral("could not inspect recovery entry age: ") + QString::fromStdString(fsError.message());
        return false;
    }
    const auto now = std::filesystem::file_time_type::clock::now();
    old = now >= modified && now - modified >= minimumAge;
    return true;
}

bool completePromotedDirectory(const std::filesystem::path& directory) {
    if (isSymlink(directory / "manifest.json") || isSymlink(directory / "games.sqlite3")) return false;
    std::error_code error;
    const bool manifest = std::filesystem::is_regular_file(directory / "manifest.json", error);
    if (error || !manifest) return false;
    const bool database = std::filesystem::is_regular_file(directory / "games.sqlite3", error);
    return !error && database;
}

PackageStoreRecoveryReport recoverLocked(const std::filesystem::path& root,
                                         const RegistryData& registry,
                                         std::chrono::seconds minimumOrphanAge) {
    PackageStoreRecoveryReport report;
    if (!registry.error.isEmpty()) { report.error = registry.error; return report; }
    if (minimumOrphanAge < std::chrono::seconds::zero()) {
        report.error = QStringLiteral("package recovery age must not be negative");
        return report;
    }
    std::set<std::pair<QString, QString>> registered;
    for (const auto& package : registry.packages) registered.emplace(package.id, package.version);

    std::vector<std::filesystem::path> trashIds;
    if (!managedChildren(root / ".trash", trashIds, report.error)) return report;
    for (const auto& idDirectory : trashIds) {
        const auto id = QString::fromStdString(idDirectory.filename().string());
        if (!validPackageId(id)) continue;
        std::vector<std::filesystem::path> versionDirectories;
        if (!managedChildren(idDirectory, versionDirectories, report.error)) return report;
        for (const auto& versionDirectory : versionDirectories) {
            const auto version = QString::fromStdString(versionDirectory.filename().string());
            if (!validVersion(version)) continue;
            std::vector<std::filesystem::path> backups;
            if (!managedChildren(versionDirectory, backups, report.error)) return report;
            const bool isRegistered = registered.contains({id, version});
            const auto destination = packageDirectory(root, id, version);
            std::error_code fsError;
            const bool destinationExists = std::filesystem::exists(destination, fsError);
            if (fsError) {
                report.error = QStringLiteral("could not inspect package rollback destination: ") + QString::fromStdString(fsError.message());
                return report;
            }
            if (isRegistered && !destinationExists) {
                const auto candidate = std::find_if(backups.begin(), backups.end(), completePromotedDirectory);
                if (candidate == backups.end()) {
                    report.error = QStringLiteral("an installed package is missing and no complete interrupted-removal backup can restore it: %1@%2").arg(id, version);
                    return report;
                }
                std::filesystem::path safeDestination;
                if (!safeManagedDirectory(root, id, version, safeDestination, report.error) ||
                    !QDir().mkpath(pathString(safeDestination.parent_path()))) {
                    if (report.error.isEmpty()) report.error = QStringLiteral("could not prepare package rollback destination");
                    return report;
                }
                std::filesystem::rename(*candidate, safeDestination, fsError);
                if (fsError) {
                    report.error = QStringLiteral("could not restore interrupted package removal: ") + QString::fromStdString(fsError.message());
                    return report;
                }
                ++report.interruptedRemovalsRestored;
                continue;
            }
            for (const auto& backup : backups) {
                bool old = false;
                if (!oldEnough(backup, minimumOrphanAge, old, report.error)) return report;
                if (!old) continue;
                std::filesystem::remove_all(backup, fsError);
                if (fsError) {
                    report.error = QStringLiteral("could not clean a completed package removal: ") + QString::fromStdString(fsError.message());
                    return report;
                }
                ++report.committedRemovalsCleaned;
            }
            std::filesystem::remove(versionDirectory, fsError);
            fsError.clear();
            std::filesystem::remove(idDirectory, fsError);
            fsError.clear();
        }
    }

    std::vector<std::filesystem::path> staging;
    if (!managedChildren(root / ".staging", staging, report.error)) return report;
    for (const auto& directory : staging) {
        if (!directory.filename().string().starts_with(".zelyra-package-")) continue;
        bool old = false;
        if (!oldEnough(directory, minimumOrphanAge, old, report.error)) return report;
        if (!old) continue;
        std::error_code fsError;
        std::filesystem::remove_all(directory, fsError);
        if (fsError) {
            report.error = QStringLiteral("could not remove stale package staging: ") + QString::fromStdString(fsError.message());
            return report;
        }
        ++report.staleStagingRemoved;
    }

    std::vector<std::filesystem::path> packageIds;
    if (!managedChildren(root / "packages", packageIds, report.error)) return report;
    for (const auto& idDirectory : packageIds) {
        const auto id = QString::fromStdString(idDirectory.filename().string());
        if (!validPackageId(id)) continue;
        std::vector<std::filesystem::path> versions;
        if (!managedChildren(idDirectory, versions, report.error)) return report;
        for (const auto& versionDirectory : versions) {
            const auto version = QString::fromStdString(versionDirectory.filename().string());
            if (!validVersion(version) || registered.contains({id, version}) ||
                !completePromotedDirectory(versionDirectory)) continue;
            bool old = false;
            if (!oldEnough(versionDirectory, minimumOrphanAge, old, report.error)) return report;
            if (!old) continue;
            std::error_code fsError;
            std::filesystem::remove_all(versionDirectory, fsError);
            if (fsError) {
                report.error = QStringLiteral("could not remove an unregistered package promotion: ") + QString::fromStdString(fsError.message());
                return report;
            }
            ++report.orphanedPromotionsRemoved;
        }
    }
    return report;
}

bool writeRegistry(const std::filesystem::path& root,
                   const std::vector<InstalledPackage>& packages, QString& error) {
    if (packages.size() > static_cast<std::size_t>(kMaximumRegisteredPackages)) {
        error = QStringLiteral("local package registry would exceed the 4096-version limit");
        return false;
    }
    QJsonArray entries;
    for (const auto& package : packages) {
        entries.append(QJsonObject{
            {QStringLiteral("id"), package.id},
            {QStringLiteral("version"), package.version},
            {QStringLiteral("title"), package.title},
            {QStringLiteral("description"), package.description},
            {QStringLiteral("publisher"), package.publisher},
            {QStringLiteral("sourceId"), package.sourceId},
            {QStringLiteral("sourceVersion"), package.sourceVersion},
            {QStringLiteral("licenseSpdx"), package.licenseSpdx},
            {QStringLiteral("licenseFile"), package.licenseFile},
            {QStringLiteral("installedAt"), package.installedAt},
            {QStringLiteral("sourceGameCount"), static_cast<qint64>(package.sourceGameCount)},
            {QStringLiteral("storedGameCount"), static_cast<qint64>(package.storedGameCount)},
            {QStringLiteral("active"), package.active}
        });
    }
    QSaveFile file(registryPath(root));
    if (!file.open(QIODevice::WriteOnly)) {
        error = QStringLiteral("could not write local package registry: ") + file.errorString();
        return false;
    }
    const auto bytes = QJsonDocument(QJsonObject{
        {QStringLiteral("format"), QString::fromLatin1(kRegistryFormat)},
        {QStringLiteral("formatVersion"), 1},
        {QStringLiteral("packages"), entries}
    }).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        error = QStringLiteral("could not commit local package registry: ") + file.errorString();
        return false;
    }
    return true;
}

bool prepareRoot(const std::filesystem::path& input, std::filesystem::path& root, QString& error) {
    std::error_code fsError;
    if (!std::filesystem::create_directories(input, fsError) && fsError) {
        error = QStringLiteral("could not create package data directory: ") + QString::fromStdString(fsError.message());
        return false;
    }
    root = std::filesystem::weakly_canonical(input, fsError);
    if (fsError || !std::filesystem::is_directory(root)) {
        error = QStringLiteral("package data directory is not accessible");
        return false;
    }
    return true;
}

bool acquireLock(QLockFile& lock, QString& error) {
    lock.setStaleLockTime(30000);
    if (lock.tryLock(5000)) return true;
    error = QStringLiteral("package registry is busy or locked by another ZelyraChess process");
    return false;
}

} // namespace

PackageStoreReport installPgnPackage(
    const std::filesystem::path& archivePath,
    const QHash<QString, QByteArray>& trustedKeys,
    const DataSourceRegistryResult& sourceRegistry,
    const std::filesystem::path& dataDirectory,
    const PackageInstallOptions& options,
    PackageInstallCancelled isCancelled,
    PackageInstallProgressHandler progress) {
    PackageStoreReport report;
    std::filesystem::path root;
    if (!prepareRoot(dataDirectory, root, report.error)) return report;
    QLockFile lock(registryPath(root) + QStringLiteral(".lock"));
    if (!acquireLock(lock, report.error)) return report;
    const auto existing = readRegistry(root);
    if (!existing.error.isEmpty()) { report.error = existing.error; return report; }
    const auto recovery = recoverLocked(root, existing, std::chrono::hours(24));
    if (!recovery) { report.error = recovery.error; return report; }
    if (isSymlink(root / ".staging") || !QDir().mkpath(pathString(root / ".staging"))) {
        report.error = QStringLiteral("could not create package staging directory");
        return report;
    }
    auto staged = installPgnPackageToStaging(archivePath, trustedKeys, sourceRegistry,
        root / ".staging", options, std::move(isCancelled), std::move(progress));
    if (!staged) { report.error = staged.error; return report; }
    const auto& manifest = *staged.manifest;
    std::filesystem::path destination;
    if (!safeManagedDirectory(root, manifest.id, manifest.version, destination, report.error)) {
        QDir(pathString(staged.stagingDirectory)).removeRecursively();
        return report;
    }
    const auto duplicate = std::find_if(existing.packages.begin(), existing.packages.end(), [&](const auto& package) {
        return package.id == manifest.id && package.version == manifest.version;
    });
    std::error_code fsError;
    if (duplicate != existing.packages.end() || std::filesystem::exists(destination, fsError) || fsError) {
        report.error = duplicate != existing.packages.end()
            ? QStringLiteral("this package version is already registered")
            : QStringLiteral("package destination already exists or could not be inspected");
        QDir(pathString(staged.stagingDirectory)).removeRecursively();
        return report;
    }
    if (!QDir().mkpath(pathString(destination.parent_path()))) {
        report.error = QStringLiteral("could not create the package version directory");
        QDir(pathString(staged.stagingDirectory)).removeRecursively();
        return report;
    }
    std::filesystem::rename(staged.stagingDirectory, destination, fsError);
    if (fsError) {
        report.error = QStringLiteral("could not promote the verified package database: ") + QString::fromStdString(fsError.message());
        QDir(pathString(staged.stagingDirectory)).removeRecursively();
        return report;
    }

    auto packages = existing.packages;
    for (auto& package : packages) if (package.id == manifest.id) package.active = false;
    InstalledPackage installed;
    installed.id = manifest.id;
    installed.version = manifest.version;
    installed.title = manifest.title;
    installed.description = manifest.description;
    installed.publisher = manifest.publisher;
    installed.sourceId = manifest.sourceId;
    installed.sourceVersion = manifest.sourceVersion;
    installed.licenseSpdx = manifest.licenseSpdx;
    installed.licenseFile = manifest.licenseFile;
    installed.installedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    installed.sourceGameCount = static_cast<quint64>(staged.gamesSeen);
    installed.storedGameCount = static_cast<quint64>(staged.gamesImported);
    installed.active = true;
    installed.databasePath = destination / "games.sqlite3";
    packages.push_back(installed);
    if (!writeRegistry(root, packages, report.error)) {
        std::error_code rollbackError;
        std::filesystem::remove_all(destination, rollbackError);
        if (rollbackError) report.error += QStringLiteral("; promoted package cleanup failed: ") + QString::fromStdString(rollbackError.message());
        return report;
    }
    report.packages = std::move(packages);
    return report;
}

PackageStoreReport installedPackages(const std::filesystem::path& dataDirectory) {
    PackageStoreReport report;
    std::filesystem::path root;
    if (!prepareRoot(dataDirectory, root, report.error)) return report;
    QLockFile lock(registryPath(root) + QStringLiteral(".lock"));
    if (!acquireLock(lock, report.error)) return report;
    auto registry = readRegistry(root);
    if (!registry.error.isEmpty()) { report.error = registry.error; return report; }
    const auto recovery = recoverLocked(root, registry, std::chrono::hours(24));
    if (!recovery) { report.error = recovery.error; return report; }
    registry = readRegistry(root);
    report.packages = std::move(registry.packages);
    report.error = std::move(registry.error);
    return report;
}

PackageStoreRecoveryReport recoverPackageStore(const std::filesystem::path& dataDirectory,
                                               std::chrono::seconds minimumOrphanAge) {
    PackageStoreRecoveryReport report;
    std::filesystem::path root;
    if (!prepareRoot(dataDirectory, root, report.error)) return report;
    QLockFile lock(registryPath(root) + QStringLiteral(".lock"));
    if (!acquireLock(lock, report.error)) return report;
    const auto registry = readRegistry(root);
    if (!registry.error.isEmpty()) { report.error = registry.error; return report; }
    return recoverLocked(root, registry, minimumOrphanAge);
}

PackageStoreReport activatePackageVersion(const std::filesystem::path& dataDirectory,
                                          const QString& id, const QString& version) {
    PackageStoreReport report;
    std::filesystem::path root;
    if (!prepareRoot(dataDirectory, root, report.error)) return report;
    QLockFile lock(registryPath(root) + QStringLiteral(".lock"));
    if (!acquireLock(lock, report.error)) return report;
    auto registry = readRegistry(root);
    if (!registry.error.isEmpty()) { report.error = registry.error; return report; }
    auto target = std::find_if(registry.packages.begin(), registry.packages.end(), [&](const auto& package) {
        return package.id == id && package.version == version;
    });
    if (target == registry.packages.end()) {
        report.error = QStringLiteral("requested package version is not installed");
        return report;
    }
    database::Database database;
    if (const auto error = database.open(target->databasePath)) {
        report.error = QStringLiteral("package database cannot be opened: ") + QString::fromStdString(error->message);
        return report;
    }
    if (const auto error = database.verifyIntegrity()) {
        report.error = QStringLiteral("package database failed integrity check: ") + QString::fromStdString(error->message);
        database.close();
        return report;
    }
    database.close();
    for (auto& package : registry.packages) if (package.id == id) package.active = package.version == version;
    if (!writeRegistry(root, registry.packages, report.error)) return report;
    report.packages = std::move(registry.packages);
    return report;
}

PackageStoreReport removePackageVersion(const std::filesystem::path& dataDirectory,
                                       const QString& id, const QString& version) {
    PackageStoreReport report;
    std::filesystem::path root;
    if (!prepareRoot(dataDirectory, root, report.error)) return report;
    QLockFile lock(registryPath(root) + QStringLiteral(".lock"));
    if (!acquireLock(lock, report.error)) return report;
    auto registry = readRegistry(root);
    if (!registry.error.isEmpty()) { report.error = registry.error; return report; }
    auto target = std::find_if(registry.packages.begin(), registry.packages.end(), [&](const auto& package) {
        return package.id == id && package.version == version;
    });
    if (target == registry.packages.end()) {
        report.error = QStringLiteral("requested package version is not installed");
        return report;
    }
    std::filesystem::path directory;
    if (!safeManagedDirectory(root, id, version, directory, report.error)) return report;
    const auto trashRoot = root / ".trash";
    const auto trashId = trashRoot / id.toStdString();
    const auto trashVersion = trashId / version.toStdString();
    if (isSymlink(trashRoot) || isSymlink(trashId) || isSymlink(trashVersion) ||
        !QDir().mkpath(pathString(trashVersion))) {
        report.error = QStringLiteral("could not prepare package removal transaction");
        return report;
    }
    const auto trash = trashVersion / std::to_string(QDateTime::currentMSecsSinceEpoch());
    std::error_code fsError;
    const bool packageExists = std::filesystem::exists(directory, fsError);
    if (fsError || (packageExists && isSymlink(directory))) {
        report.error = QStringLiteral("package directory is unavailable or unsafe");
        return report;
    }
    if (packageExists) {
        std::filesystem::rename(directory, trash, fsError);
        if (fsError) {
            report.error = QStringLiteral("could not stage package removal: ") + QString::fromStdString(fsError.message());
            return report;
        }
    }
    auto packages = registry.packages;
    packages.erase(std::remove_if(packages.begin(), packages.end(), [&](const auto& package) {
        return package.id == id && package.version == version;
    }), packages.end());
    if (!writeRegistry(root, packages, report.error)) {
        if (packageExists) {
            std::error_code restoreError;
            std::filesystem::rename(trash, directory, restoreError);
            if (restoreError) report.error += QStringLiteral("; package directory rollback failed: ") + QString::fromStdString(restoreError.message());
        }
        return report;
    }
    if (packageExists) {
        std::filesystem::remove_all(trash, fsError);
        if (fsError) report.warning = QStringLiteral("package was unregistered but its old files could not be fully removed: ") + QString::fromStdString(fsError.message());
        if (!fsError) {
            std::filesystem::remove(trashVersion, fsError);
            fsError.clear();
            std::filesystem::remove(trashId, fsError);
        }
    }
    report.packages = std::move(packages);
    return report;
}

} // namespace zelyrachess::packages
