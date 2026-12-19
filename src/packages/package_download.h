#pragma once

#include "packages/package_catalog.h"

#include <functional>
#include <optional>

namespace zelyrachess::packages {

struct CatalogFetchResult final {
    std::optional<PackageCatalog> catalog;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return catalog.has_value(); }
};

struct PackageDownloadProgress final {
    quint64 received = 0;
    quint64 total = 0;
};

struct PackageDownloadResult final {
    QString savedPath;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return error.isEmpty() && !savedPath.isEmpty(); }
};

using DownloadCancelled = std::function<bool()>;
using DownloadProgressHandler = std::function<void(const PackageDownloadProgress&)>;

// Synchronous helpers; call them in a worker thread. TLS peer verification is
// left at Qt's secure default. Redirects are limited to HTTPS and bounded.
[[nodiscard]] CatalogFetchResult fetchPackageCatalog(
    const QUrl& url, const CatalogLimits& limits = {}, DownloadCancelled cancelled = {});
[[nodiscard]] PackageDownloadResult downloadCatalogPackage(
    const CatalogPackage& package, const QString& destination,
    DownloadCancelled cancelled = {}, DownloadProgressHandler progress = {});

} // namespace zelyrachess::packages
