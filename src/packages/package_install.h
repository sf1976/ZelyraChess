#pragma once

#include "database/pgn_import.h"
#include "packages/package_archive.h"
#include "packages/package_catalog.h"

#include <filesystem>
#include <functional>
#include <optional>
#include <vector>

namespace zelyrachess::packages {

struct PackageInstallProgress final {
    enum class Stage { Verifying, Extracting, Importing, Finalizing };
    Stage stage = Stage::Verifying;
    quint64 completed = 0;
    quint64 total = 0;
    std::size_t currentFile = 0;
    std::size_t totalFiles = 0;
};

using PackageInstallCancelled = std::function<bool()>;
using PackageInstallProgressHandler = std::function<void(const PackageInstallProgress&)>;

struct PackageInstallOptions final {
    PackageArchiveLimits archiveLimits;
    database::PgnImportOptions pgnImport;
    std::optional<CatalogPackage> catalogEntry;
};

struct PackageInstallReport final {
    std::optional<PackageManifest> manifest;
    std::filesystem::path stagingDirectory;
    std::filesystem::path databasePath;
    std::vector<database::PgnImportReport> imports;
    std::size_t gamesImported = 0;
    std::size_t gamesSeen = 0;
    std::size_t duplicates = 0;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept {
        return manifest.has_value() && !stagingDirectory.empty() && !databasePath.empty() && error.isEmpty();
    }
};

// Revalidates, stages and imports an uncompressed standard-PGN package into a
// new ZelyraChess SQLite database. Failure or cancellation removes all staging
// artifacts. Success transfers staging cleanup responsibility to the caller.
// This function is synchronous; call it from a worker thread in GUI code.
[[nodiscard]] PackageInstallReport installPgnPackageToStaging(
    const std::filesystem::path& archivePath,
    const QHash<QString, QByteArray>& trustedKeys,
    const DataSourceRegistryResult& registry,
    const std::filesystem::path& stagingParent,
    const PackageInstallOptions& options = {},
    PackageInstallCancelled isCancelled = {},
    PackageInstallProgressHandler progress = {});

} // namespace zelyrachess::packages
