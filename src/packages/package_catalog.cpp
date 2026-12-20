#include "packages/package_catalog.h"
#include "packages/package_trust_store.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <cmath>
#include <initializer_list>
#include <utility>

namespace zelyrachess::packages {
namespace {

bool boundedText(const QJsonValue& value, qsizetype maximum, QString& output) {
    if (!value.isString()) return false;
    output = value.toString();
    return !output.trimmed().isEmpty() && output.size() <= maximum;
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

bool positiveInteger(const QJsonValue& value, quint64 maximum, quint64& output) {
    if (!value.isDouble()) return false;
    const double number = value.toDouble();
    if (!(number >= 1.0) || number > static_cast<double>(maximum) || number != std::floor(number)) return false;
    output = static_cast<quint64>(number);
    return true;
}

bool containsOnlyKeys(const QJsonObject& object, std::initializer_list<const char*> names) {
    QSet<QString> allowed;
    for (const auto* name : names) allowed.insert(QString::fromLatin1(name));
    for (const auto& key : object.keys()) if (!allowed.contains(key)) return false;
    return true;
}

QByteArray decodeSignature(const QByteArray& encoded) {
    if (encoded.size() != 88) return {};
    const auto decoded = QByteArray::fromBase64Encoding(encoded, QByteArray::AbortOnBase64DecodingErrors);
    if (!decoded || decoded.decoded.size() != 64 || decoded.decoded.toBase64() != encoded) return {};
    return decoded.decoded;
}

} // namespace

QUrl officialPackageCatalogUrl() {
    return QUrl(QStringLiteral("https://zelyra.eu/downloads/zelyrachess-library/packages/catalog.json"));
}

bool matchesCatalogManifest(const CatalogPackage& package, const PackageManifest& manifest) {
    return manifest.id == package.id && manifest.version == package.version && manifest.publisher == package.publisher &&
        manifest.keyId == package.keyId && manifest.licenseSpdx == package.licenseSpdx &&
        manifest.gameCount == package.gameCount && (package.sourceUrl.isEmpty() || manifest.sourceUrl == package.sourceUrl) &&
        (package.manifestSignature.isEmpty() || manifest.signature == package.manifestSignature) &&
        (package.contentType.isEmpty() || manifest.contentType == package.contentType) &&
        (package.uncompressedSize == 0 || manifest.uncompressedSize == package.uncompressedSize);
}

CatalogParseResult parseOfficialPackageCatalog(const QByteArray& json, const QByteArray& signature,
                                               const CatalogLimits& limits) {
    if (json.size() > limits.maximumDocumentBytes)
        return {std::nullopt, QStringLiteral("package catalog exceeds the document size limit")};
    const auto decoded = decodeSignature(signature.trimmed());
    const auto payload = QByteArrayLiteral("ZelyraChess package catalog v1\n") + json;
    const auto keys = officialPackageKeys();
    bool verified = false;
    for (const auto& key : keys) {
        if (verifyEd25519Signature(key, payload, decoded)) {
            verified = true;
            break;
        }
    }
    if (!verified) return {std::nullopt, QStringLiteral("invalid ZelyraChess catalog signature")};
    auto parsed = parsePackageCatalog(json, limits);
    if (!parsed) return parsed;
    const auto unexpected = [] {
        return CatalogParseResult{std::nullopt, QStringLiteral("unexpected ZelyraChess catalog metadata")};
    };
    if (parsed.catalog->catalogId != QStringLiteral("zelyrachess-official")) return unexpected();
    for (const auto& package : parsed.catalog->packages) {
        const auto expectedUrl = officialPackageCatalogUrl().resolved(
            QUrl(package.id + QLatin1Char('-') + package.version + QStringLiteral(".zcp")));
        if (package.publisher != QStringLiteral("ZelyraChess") || !keys.contains(package.keyId) ||
            package.archiveUrl != expectedUrl || package.sourceUrl.isEmpty() || package.manifestSignature.isEmpty() ||
            package.minimumApplicationVersion.isEmpty() || package.contentType != QStringLiteral("pgn-games") ||
            package.uncompressedSize == 0) return unexpected();
    }
    return parsed;
}

CatalogParseResult parsePackageCatalog(const QByteArray& json, const CatalogLimits& limits) {
    CatalogParseResult result;
    if (json.size() > limits.maximumDocumentBytes) {
        result.error = QStringLiteral("package catalog exceeds the document size limit");
        return result;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.error = QStringLiteral("package catalog is not valid JSON");
        return result;
    }
    const auto object = document.object();
    if (!containsOnlyKeys(object, {"format", "schemaVersion", "catalogId", "name", "packages"}) ||
        object.value(QStringLiteral("format")).toString() != QStringLiteral("zelyrachess-package-catalog") ||
        object.value(QStringLiteral("schemaVersion")).toInt(-1) != 1 ||
        !object.value(QStringLiteral("packages")).isArray()) {
        result.error = QStringLiteral("package catalog has an unsupported format or schema version");
        return result;
    }
    PackageCatalog catalog;
    if (!boundedText(object.value(QStringLiteral("catalogId")), 64, catalog.catalogId) ||
        !boundedText(object.value(QStringLiteral("name")), 160, catalog.name)) {
        result.error = QStringLiteral("package catalog identity is missing or too long");
        return result;
    }
    static const QRegularExpression catalogIdPattern(QStringLiteral("^[a-z0-9][a-z0-9.-]{1,63}$"));
    if (!catalogIdPattern.match(catalog.catalogId).hasMatch()) {
        result.error = QStringLiteral("package catalog ID is invalid");
        return result;
    }
    const auto entries = object.value(QStringLiteral("packages")).toArray();
    if (entries.size() > limits.maximumPackages) {
        result.error = QStringLiteral("package catalog contains too many entries");
        return result;
    }
    QSet<QString> versions;
    for (const auto& value : entries) {
        if (!value.isObject()) {
            result.error = QStringLiteral("package catalog contains a non-object entry");
            return result;
        }
        const auto entry = value.toObject();
        if (!containsOnlyKeys(entry, {"id", "version", "title", "description", "publisher", "keyId",
                                      "archiveUrl", "archiveSha256", "archiveSize", "licenseSpdx", "gameCount",
                                      "sourceUrl", "manifestSignature", "minimumApplicationVersion",
                                      "contentType", "uncompressedSize"})) {
            result.error = QStringLiteral("package catalog entry contains unknown fields");
            return result;
        }
        CatalogPackage package;
        QString url;
        QString sha;
        if (!boundedText(entry.value(QStringLiteral("id")), 64, package.id) || !validPackageId(package.id) ||
            !boundedText(entry.value(QStringLiteral("version")), 128, package.version) || !validVersion(package.version) ||
            !boundedText(entry.value(QStringLiteral("title")), 160, package.title) ||
            !boundedText(entry.value(QStringLiteral("description")), 2000, package.description) ||
            !boundedText(entry.value(QStringLiteral("publisher")), 160, package.publisher) ||
            !boundedText(entry.value(QStringLiteral("keyId")), 128, package.keyId) ||
            !boundedText(entry.value(QStringLiteral("archiveUrl")), 2048, url) ||
            !boundedText(entry.value(QStringLiteral("archiveSha256")), 64, sha) ||
            !boundedText(entry.value(QStringLiteral("licenseSpdx")), 128, package.licenseSpdx) ||
            !positiveInteger(entry.value(QStringLiteral("archiveSize")), limits.maximumArchiveBytes, package.archiveSize) ||
            !positiveInteger(entry.value(QStringLiteral("gameCount")), 9007199254740991ULL, package.gameCount)) {
            result.error = QStringLiteral("package catalog contains invalid or incomplete metadata");
            return result;
        }
        package.archiveUrl = QUrl(url, QUrl::StrictMode);
        if (!package.archiveUrl.isValid() || package.archiveUrl.scheme() != QStringLiteral("https") ||
            package.archiveUrl.host().isEmpty() || !package.archiveUrl.userInfo().isEmpty() ||
            package.archiveUrl.hasFragment()) {
            result.error = QStringLiteral("package archive URL must be an HTTPS URL without user info or fragment");
            return result;
        }
        static const QRegularExpression shaPattern(QStringLiteral("^[a-fA-F0-9]{64}$"));
        if (!shaPattern.match(sha).hasMatch()) {
            result.error = QStringLiteral("package archive SHA-256 must contain exactly 64 hexadecimal characters");
            return result;
        }
        package.archiveSha256 = sha.toLatin1().toLower();
        if (entry.contains(QStringLiteral("sourceUrl"))) {
            QString source;
            if (boundedText(entry.value(QStringLiteral("sourceUrl")), 2048, source))
                package.sourceUrl = QUrl(source, QUrl::StrictMode);
            if (!package.sourceUrl.isValid() || package.sourceUrl.scheme() != QStringLiteral("https") ||
                package.sourceUrl.host().isEmpty() || !package.sourceUrl.userInfo().isEmpty()) {
                result.error = QStringLiteral("catalog package source must be an HTTPS URL without user info");
                return result;
            }
        }
        if (entry.contains(QStringLiteral("manifestSignature"))) {
            QString signature;
            if (boundedText(entry.value(QStringLiteral("manifestSignature")), 88, signature))
                package.manifestSignature = decodeSignature(signature.toLatin1());
            if (package.manifestSignature.size() != 64) {
                result.error = QStringLiteral("catalog manifest signature must contain 64 bytes encoded in base64");
                return result;
            }
        }
        if ((entry.contains(QStringLiteral("contentType")) &&
             !boundedText(entry.value(QStringLiteral("contentType")), 64, package.contentType)) ||
            (entry.contains(QStringLiteral("uncompressedSize")) &&
             !positiveInteger(entry.value(QStringLiteral("uncompressedSize")), 50ULL * 1024 * 1024 * 1024,
                              package.uncompressedSize))) {
            result.error = QStringLiteral("catalog package content metadata is invalid");
            return result;
        }
        if (entry.contains(QStringLiteral("minimumApplicationVersion"))) {
            static const QRegularExpression appVersion(QStringLiteral(R"(\A(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\z)"));
            if (!boundedText(entry.value(QStringLiteral("minimumApplicationVersion")), 29, package.minimumApplicationVersion) ||
                !appVersion.match(package.minimumApplicationVersion).hasMatch()) {
                result.error = QStringLiteral("catalog minimum application version must be numeric");
                return result;
            }
        }
        const auto key = package.id + QLatin1Char('@') + package.version;
        if (versions.contains(key)) {
            result.error = QStringLiteral("package catalog contains a duplicate package version");
            return result;
        }
        versions.insert(key);
        catalog.packages.push_back(std::move(package));
    }
    result.catalog = std::move(catalog);
    return result;
}

} // namespace zelyrachess::packages
