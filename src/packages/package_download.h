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

struct HttpsDocumentResult final {
    QByteArray body;
    QString error;
};

[[nodiscard]] HttpsDocumentResult fetchHttpsDocument(
    const QUrl& url, qsizetype maximumBytes, DownloadCancelled cancelled = {}, bool allowRedirects = true);

// Synchronous helpers; call them in a worker thread. TLS peer verification is
// left at Qt's secure default. Redirects are limited to HTTPS and bounded.
struct PackageDownloadOptions final {
    bool allowRedirects = true;
    bool resume = false;
    quint64 rangeChunkBytes = 0;
};

[[nodiscard]] CatalogFetchResult fetchPackageCatalog(
    const QUrl& url, const CatalogLimits& limits = {}, DownloadCancelled cancelled = {}, bool allowRedirects = true);
[[nodiscard]] PackageDownloadResult downloadCatalogPackage(
    const CatalogPackage& package, const QString& destination,
    DownloadCancelled cancelled = {}, DownloadProgressHandler progress = {}, PackageDownloadOptions options = {});

} // namespace zelyrachess::packages
