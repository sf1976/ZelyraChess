#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <optional>
#include <vector>

namespace zelyrachess::packages {

struct PackageFile final {
    QString path;
    QString mediaType;
    quint64 size = 0;
    QByteArray sha256Hex;
};

struct PackageManifest final {
    QString id;
    QString version;
    QString title;
    QString description;
    QString publisher;
    QString contentType;
    QString sourceId;
    QUrl sourceUrl;
    QString sourceVersion;
    QString retrievedAt;
    QString sourceFilter;
    QString licenseSpdx;
    QString licenseFile;
    quint64 compressedSize = 0;
    quint64 uncompressedSize = 0;
    std::optional<quint64> recordCount;
    std::optional<quint64> gameCount;
    QString keyId;
    QByteArray signature;
    QByteArray signingPayload;
    std::vector<PackageFile> files;
};

struct ManifestParseResult final {
    std::optional<PackageManifest> manifest;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return manifest.has_value(); }
};

struct ManifestLimits final {
    quint64 maximumManifestBytes = 1024 * 1024;
    quint64 maximumFiles = 4096;
    quint64 maximumPayloadBytes = 1ULL << 40; // 1 TiB hard parser limit; policy may choose less.
};

enum class RedistributionStatus { Approved, Conditional, Blocked };

struct RegisteredDataSource final {
    QString id;
    QString name;
    QUrl officialUrl;
    QUrl licenseUrl;
    QString licenseSpdx;
    QString checkedAt;
    RedistributionStatus redistribution = RedistributionStatus::Blocked;
    QStringList conditions;
};

struct DataSourceRegistryResult final {
    std::vector<RegisteredDataSource> sources;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return error.isEmpty() && !sources.empty(); }
};

struct SourceLicenseCheck final {
    bool approved = false;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return approved; }
};

// Parses the strict manifest-v1 subset and returns the canonical UTF-8 bytes that
// Ed25519 signs. The signature is detached conceptually from the signed payload:
// canonical JSON is generated after removing the top-level "signature" member.
[[nodiscard]] ManifestParseResult parsePackageManifest(
    const QByteArray& json, const ManifestLimits& limits = {});

// Parses the checked-in, versioned data-source registry. A syntactically valid
// SPDX expression alone never grants redistribution approval.
[[nodiscard]] DataSourceRegistryResult parseDataSourceRegistry(const QByteArray& json);

// Confirms that manifest source URL and data-license ID match an approved entry.
// Conditional sources are rejected until manifest attribution metadata exists.
[[nodiscard]] SourceLicenseCheck validateManifestSourceLicense(
    const PackageManifest& manifest, const DataSourceRegistryResult& registry);

// Trust keys are raw 32-byte Ed25519 public keys, indexed by the manifest key ID.
// A manifest is untrusted until this function succeeds against a locally approved key.
[[nodiscard]] bool verifyEd25519Signature(const QByteArray& publicKey, const QByteArray& payload,
                                          const QByteArray& signature);
[[nodiscard]] bool verifyPackageManifestSignature(
    const PackageManifest& manifest,
    const QHash<QString, QByteArray>& trustedKeys,
    QString* error = nullptr);

} // namespace zelyrachess::packages
