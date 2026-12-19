#pragma once

#include "packages/package_manifest.h"

#include <filesystem>
#include <functional>
#include <optional>

namespace zelyrachess::packages {

struct PackageArchiveLimits final {
    ManifestLimits manifest;
    quint64 maximumArchiveBytes = 20ULL * 1024 * 1024 * 1024;
    quint64 maximumUncompressedBytes = 50ULL * 1024 * 1024 * 1024;
    quint64 maximumEntries = 4098;
};

struct PackageArchiveReport final {
    std::optional<PackageManifest> manifest;
    quint64 filesVerified = 0;
    quint64 bytesVerified = 0;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return manifest.has_value() && error.isEmpty(); }
};

struct PackageExtractionReport final {
    std::optional<PackageManifest> manifest;
    std::filesystem::path stagingDirectory;
    quint64 filesExtracted = 0;
    quint64 bytesExtracted = 0;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept {
        return manifest.has_value() && !stagingDirectory.empty() && error.isEmpty();
    }
};

using PackageExtractionCancelled = std::function<bool()>;
using PackageExtractionProgress = std::function<void(quint64 completedBytes, quint64 totalBytes)>;

// Verifies a .zcp ZIP archive without extracting it. Payload data is read in
// bounded chunks; archive paths, entry types, signatures, source licensing,
// sizes, hashes, duplicate names, and CRC/decompression errors are checked.
[[nodiscard]] PackageArchiveReport verifyPackageArchive(
    const std::filesystem::path& archivePath,
    const QHash<QString, QByteArray>& trustedKeys,
    const DataSourceRegistryResult& registry,
    const PackageArchiveLimits& limits = {});

// Revalidates a local .zcp package, then streams only manifest-listed regular
// files to a private, newly-created directory below stagingParent. The caller
// owns the returned directory and must remove it after import or on abandonment.
// Cancellation and progress callbacks run on the calling thread; callers should
// dispatch this operation away from the GUI thread.
[[nodiscard]] PackageExtractionReport extractVerifiedPackageArchive(
    const std::filesystem::path& archivePath,
    const QHash<QString, QByteArray>& trustedKeys,
    const DataSourceRegistryResult& registry,
    const std::filesystem::path& stagingParent,
    const PackageArchiveLimits& limits = {},
    PackageExtractionCancelled isCancelled = {},
    PackageExtractionProgress progress = {});

} // namespace zelyrachess::packages
