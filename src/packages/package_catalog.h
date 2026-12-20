#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

#include "packages/package_manifest.h"

#include <optional>
#include <vector>

namespace zelyrachess::packages {

struct CatalogPackage final {
    QString id;
    QString version;
    QString title;
    QString description;
    QString publisher;
    QString keyId;
    QUrl archiveUrl;
    QByteArray archiveSha256;
    quint64 archiveSize = 0;
    QString licenseSpdx;
    quint64 gameCount = 0;
    QUrl sourceUrl;
    QByteArray manifestSignature;
    QString minimumApplicationVersion;
    QString contentType;
    quint64 uncompressedSize = 0;
};

struct PackageCatalog final {
    QString catalogId;
    QString name;
    std::vector<CatalogPackage> packages;
};

struct CatalogParseResult final {
    std::optional<PackageCatalog> catalog;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return catalog.has_value(); }
};

struct CatalogLimits final {
    qsizetype maximumDocumentBytes = 2 * 1024 * 1024;
    qsizetype maximumPackages = 2000;
    quint64 maximumArchiveBytes = 20ULL * 1024 * 1024 * 1024;
};

// Catalogs are untrusted discovery metadata. Every URL is HTTPS and every
// downloaded archive must still pass package signature, source/license, hash,
// ZIP, and PGN validation before it can enter the local package store.
[[nodiscard]] QUrl officialPackageCatalogUrl();
[[nodiscard]] bool matchesCatalogManifest(const CatalogPackage& package, const PackageManifest& manifest);
[[nodiscard]] CatalogParseResult parseOfficialPackageCatalog(
    const QByteArray& json, const QByteArray& signature, const CatalogLimits& limits = {});
[[nodiscard]] CatalogParseResult parsePackageCatalog(
    const QByteArray& json, const CatalogLimits& limits = {});

} // namespace zelyrachess::packages
