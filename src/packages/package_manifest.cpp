#include "packages/package_manifest.h"

#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSet>

#include <openssl/evp.h>

#include <cmath>
#include <limits>
#include <memory>

namespace zelyrachess::packages {
namespace {

using JsonKeys = QSet<QString>;

QString failText(const QString& path, const QString& detail) {
    return path + QStringLiteral(": ") + detail;
}

bool keysAre(const QJsonObject& object, const JsonKeys& required,
             const JsonKeys& optional, QString* error, const QString& path) {
    for (const auto& key : required) {
        if (!object.contains(key)) {
            *error = failText(path, QStringLiteral("missing required field '%1'").arg(key));
            return false;
        }
    }
    for (auto it = object.begin(); it != object.end(); ++it) {
        if (!required.contains(it.key()) && !optional.contains(it.key())) {
            *error = failText(path, QStringLiteral("unknown field '%1'").arg(it.key()));
            return false;
        }
    }
    return true;
}

bool readString(const QJsonObject& object, const QString& key, QString& value,
                qsizetype maximumLength, QString* error, const QString& path,
                bool allowEmpty = false) {
    const auto json = object.value(key);
    if (!json.isString()) {
        *error = failText(path + QLatin1Char('.') + key, QStringLiteral("must be a string"));
        return false;
    }
    value = json.toString();
    if ((!allowEmpty && value.trimmed().isEmpty()) || value.size() > maximumLength) {
        *error = failText(path + QLatin1Char('.') + key, QStringLiteral("is empty or exceeds its length limit"));
        return false;
    }
    return true;
}

bool readUnsigned(const QJsonObject& object, const QString& key, quint64& value,
                  QString* error, const QString& path) {
    const auto json = object.value(key);
    if (!json.isDouble()) {
        *error = failText(path + QLatin1Char('.') + key, QStringLiteral("must be an unsigned integer"));
        return false;
    }
    const double number = json.toDouble();
    constexpr double maxExactJsonInteger = 9007199254740991.0;
    if (!std::isfinite(number) || number < 0 || std::floor(number) != number || number > maxExactJsonInteger) {
        *error = failText(path + QLatin1Char('.') + key,
                          QStringLiteral("must be a non-negative, exactly representable integer"));
        return false;
    }
    value = static_cast<quint64>(number);
    return true;
}

bool validId(const QString& value) {
    static const QRegularExpression expression(QStringLiteral("^[a-z0-9][a-z0-9-]{1,63}$"));
    return expression.match(value).hasMatch();
}

bool validRelativePath(const QString& value) {
    if (value.isEmpty() || value.startsWith(QLatin1Char('/')) || value.contains(QLatin1Char('\\')))
        return false;
    static const QRegularExpression safe(QStringLiteral("^[A-Za-z0-9._/-]+$"));
    if (!safe.match(value).hasMatch()) return false;
    const auto parts = value.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    for (const auto& part : parts) {
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral("..")) return false;
    }
    return value.startsWith(QStringLiteral("data/")) || value.startsWith(QStringLiteral("licenses/"));
}

bool validHttpsUrl(const QUrl& url) {
    return url.isValid() && url.scheme() == QStringLiteral("https") && !url.host().isEmpty() &&
           url.userInfo().isEmpty();
}

bool urlMatchesRegisteredPrefix(const QUrl& candidate, const QUrl& registered) {
    if (!validHttpsUrl(candidate) || !validHttpsUrl(registered) ||
        candidate.host().compare(registered.host(), Qt::CaseInsensitive) != 0 ||
        candidate.port(443) != registered.port(443)) return false;
    const QString prefix = registered.path();
    const QString path = candidate.path();
    if (!path.startsWith(prefix, Qt::CaseSensitive)) return false;
    if (prefix.endsWith(QLatin1Char('/')) || path.size() == prefix.size()) return true;
    const QChar boundary = path.at(prefix.size());
    return boundary == QLatin1Char('/') || boundary == QLatin1Char('?') || boundary == QLatin1Char('#');
}

QByteArray quoteJsonString(const QString& value) {
    QByteArray result("\"");
    static constexpr char hex[] = "0123456789abcdef";
    for (qsizetype i = 0; i < value.size(); ++i) {
        const QChar ch = value.at(i);
        const ushort code = ch.unicode();
        if (ch == QLatin1Char('"')) result += "\\\"";
        else if (ch == QLatin1Char('\\')) result += "\\\\";
        else if (code <= 0x1f) {
            result += "\\u00";
            result += hex[(code >> 4) & 0x0f];
            result += hex[code & 0x0f];
        } else {
            QString scalar(ch);
            if (ch.isHighSurrogate() && i + 1 < value.size() && value.at(i + 1).isLowSurrogate())
                scalar += value.at(++i);
            result += scalar.toUtf8();
        }
    }
    result += '"';
    return result;
}

bool canonicalJson(const QJsonValue& value, QByteArray& output) {
    if (value.isNull()) {
        output += "null";
    } else if (value.isBool()) {
        output += value.toBool() ? "true" : "false";
    } else if (value.isString()) {
        output += quoteJsonString(value.toString());
    } else if (value.isDouble()) {
        const double number = value.toDouble();
        constexpr double maxExactJsonInteger = 9007199254740991.0;
        if (!std::isfinite(number) || std::floor(number) != number || std::abs(number) > maxExactJsonInteger)
            return false;
        output += QByteArray::number(static_cast<qint64>(number));
    } else if (value.isArray()) {
        output += '[';
        const auto array = value.toArray();
        for (qsizetype i = 0; i < array.size(); ++i) {
            if (i != 0) output += ',';
            if (!canonicalJson(array.at(i), output)) return false;
        }
        output += ']';
    } else if (value.isObject()) {
        output += '{';
        const auto object = value.toObject();
        const auto keys = object.keys(); // QJsonObject returns keys in code-unit lexical order.
        for (qsizetype i = 0; i < keys.size(); ++i) {
            if (i != 0) output += ',';
            output += quoteJsonString(keys.at(i));
            output += ':';
            if (!canonicalJson(object.value(keys.at(i)), output)) return false;
        }
        output += '}';
    } else {
        return false;
    }
    return true;
}

} // namespace

ManifestParseResult parsePackageManifest(const QByteArray& json, const ManifestLimits& limits) {
    ManifestParseResult result;
    if (json.isEmpty() || static_cast<quint64>(json.size()) > limits.maximumManifestBytes) {
        result.error = QStringLiteral("manifest is empty or exceeds the configured byte limit");
        return result;
    }

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.error = QStringLiteral("invalid JSON manifest: %1").arg(parseError.errorString());
        return result;
    }
    const auto root = document.object();
    QString error;
    const JsonKeys requiredRoot{
        QStringLiteral("format"), QStringLiteral("formatVersion"), QStringLiteral("id"),
        QStringLiteral("version"), QStringLiteral("title"), QStringLiteral("description"),
        QStringLiteral("publisher"), QStringLiteral("contentType"), QStringLiteral("source"),
        QStringLiteral("license"), QStringLiteral("files"), QStringLiteral("compressedSize"),
        QStringLiteral("uncompressedSize"), QStringLiteral("signature")};
    const JsonKeys optionalRoot{QStringLiteral("recordCount"), QStringLiteral("gameCount")};
    if (!keysAre(root, requiredRoot, optionalRoot, &error, QStringLiteral("manifest"))) {
        result.error = error;
        return result;
    }

    PackageManifest manifest;
    QString format;
    quint64 formatVersion = 0;
    if (!readString(root, QStringLiteral("format"), format, 64, &error, QStringLiteral("manifest")) ||
        !readUnsigned(root, QStringLiteral("formatVersion"), formatVersion, &error, QStringLiteral("manifest"))) {
        result.error = error;
        return result;
    }
    if (format != QStringLiteral("zelyrachess-package") || formatVersion != 1) {
        result.error = QStringLiteral("unsupported package format or format version");
        return result;
    }

    const auto boundedString = [&](const QString& name, QString& target, qsizetype max, bool empty = false) {
        return readString(root, name, target, max, &error, QStringLiteral("manifest"), empty);
    };
    if (!boundedString(QStringLiteral("id"), manifest.id, 64) || !validId(manifest.id) ||
        !boundedString(QStringLiteral("version"), manifest.version, 64) ||
        !boundedString(QStringLiteral("title"), manifest.title, 160) ||
        !boundedString(QStringLiteral("description"), manifest.description, 4096, true) ||
        !boundedString(QStringLiteral("publisher"), manifest.publisher, 160) ||
        !boundedString(QStringLiteral("contentType"), manifest.contentType, 32)) {
        result.error = error.isEmpty() ? QStringLiteral("manifest.id has an invalid package ID") : error;
        return result;
    }
    static const QRegularExpression semver(QStringLiteral("^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)(-[0-9A-Za-z.-]+)?(\\+[0-9A-Za-z.-]+)?$"));
    if (!semver.match(manifest.version).hasMatch()) {
        result.error = QStringLiteral("manifest.version must be semantic versioning 2.0.0");
        return result;
    }
    static const QSet<QString> contentTypes{
        QStringLiteral("pgn-games"), QStringLiteral("puzzles"),
        QStringLiteral("opening-data"), QStringLiteral("tablebase")};
    if (!contentTypes.contains(manifest.contentType)) {
        result.error = QStringLiteral("manifest.contentType is not supported by format v1");
        return result;
    }

    const auto source = root.value(QStringLiteral("source"));
    const JsonKeys sourceKeys{QStringLiteral("id"), QStringLiteral("url"), QStringLiteral("version"),
                              QStringLiteral("retrievedAt"), QStringLiteral("filter")};
    if (!source.isObject() || !keysAre(source.toObject(), sourceKeys, {}, &error, QStringLiteral("manifest.source"))) {
        result.error = error.isEmpty() ? QStringLiteral("manifest.source must be an object") : error;
        return result;
    }
    const auto sourceObject = source.toObject();
    QString sourceUrl;
    if (!readString(sourceObject, QStringLiteral("id"), manifest.sourceId, 64, &error, QStringLiteral("manifest.source")) ||
        !validId(manifest.sourceId) ||
        !readString(sourceObject, QStringLiteral("url"), sourceUrl, 2048, &error, QStringLiteral("manifest.source")) ||
        !readString(sourceObject, QStringLiteral("version"), manifest.sourceVersion, 128, &error, QStringLiteral("manifest.source")) ||
        !readString(sourceObject, QStringLiteral("retrievedAt"), manifest.retrievedAt, 10, &error, QStringLiteral("manifest.source")) ||
        !readString(sourceObject, QStringLiteral("filter"), manifest.sourceFilter, 2048, &error, QStringLiteral("manifest.source"), true)) {
        result.error = error.isEmpty() ? QStringLiteral("manifest.source.id is invalid") : error;
        return result;
    }
    manifest.sourceUrl = QUrl(sourceUrl, QUrl::StrictMode);
    static const QRegularExpression datePattern(QStringLiteral("^\\d{4}-\\d{2}-\\d{2}$"));
    if (!validHttpsUrl(manifest.sourceUrl) ||
        !datePattern.match(manifest.retrievedAt).hasMatch() ||
        !QDate::fromString(manifest.retrievedAt, Qt::ISODate).isValid()) {
        result.error = QStringLiteral("manifest.source requires an HTTPS URL and a valid ISO date");
        return result;
    }

    const auto license = root.value(QStringLiteral("license"));
    const JsonKeys licenseKeys{QStringLiteral("spdx"), QStringLiteral("file")};
    if (!license.isObject() || !keysAre(license.toObject(), licenseKeys, {}, &error, QStringLiteral("manifest.license"))) {
        result.error = error.isEmpty() ? QStringLiteral("manifest.license must be an object") : error;
        return result;
    }
    const auto licenseObject = license.toObject();
    if (!readString(licenseObject, QStringLiteral("spdx"), manifest.licenseSpdx, 96, &error, QStringLiteral("manifest.license")) ||
        !readString(licenseObject, QStringLiteral("file"), manifest.licenseFile, 256, &error, QStringLiteral("manifest.license")) ||
        !validRelativePath(manifest.licenseFile) || !manifest.licenseFile.startsWith(QStringLiteral("licenses/"))) {
        result.error = error.isEmpty() ? QStringLiteral("manifest.license.file must be a safe licenses/ path") : error;
        return result;
    }
    static const QRegularExpression spdx(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9.+-]{0,95}$"));
    if (!spdx.match(manifest.licenseSpdx).hasMatch()) {
        result.error = QStringLiteral("manifest.license.spdx is malformed");
        return result;
    }

    const auto files = root.value(QStringLiteral("files"));
    if (!files.isArray() || files.toArray().isEmpty() ||
        static_cast<quint64>(files.toArray().size()) > limits.maximumFiles) {
        result.error = QStringLiteral("manifest.files must be a non-empty array within the file-count limit");
        return result;
    }
    QSet<QString> seenPaths;
    QSet<QString> ancestorPaths;
    QSet<QString> foldedSeenPaths;
    QSet<QString> foldedAncestorPaths;
    quint64 totalSize = 0;
    for (qsizetype index = 0; index < files.toArray().size(); ++index) {
        const QString path = QStringLiteral("manifest.files[%1]").arg(index);
        const auto item = files.toArray().at(index);
        const JsonKeys fileKeys{QStringLiteral("path"), QStringLiteral("mediaType"),
                                QStringLiteral("size"), QStringLiteral("sha256")};
        if (!item.isObject() || !keysAre(item.toObject(), fileKeys, {}, &error, path)) {
            result.error = error.isEmpty() ? failText(path, QStringLiteral("must be an object")) : error;
            return result;
        }
        const auto fileObject = item.toObject();
        PackageFile file;
        QString mediaType;
        QString sha;
        if (!readString(fileObject, QStringLiteral("path"), file.path, 512, &error, path) ||
            !validRelativePath(file.path) ||
            seenPaths.contains(file.path) ||
            !readString(fileObject, QStringLiteral("mediaType"), mediaType, 127, &error, path) ||
            !readUnsigned(fileObject, QStringLiteral("size"), file.size, &error, path) ||
            !readString(fileObject, QStringLiteral("sha256"), sha, 64, &error, path)) {
            result.error = error.isEmpty() ? failText(path, QStringLiteral("contains a duplicate or unsafe file path")) : error;
            return result;
        }
        static const QRegularExpression hash(QStringLiteral("^[0-9a-f]{64}$"));
        if (!hash.match(sha).hasMatch()) {
            result.error = failText(path + QStringLiteral(".sha256"), QStringLiteral("must be 64 lowercase hexadecimal characters"));
            return result;
        }
        static const QRegularExpression mediaTypePattern(QStringLiteral("^[a-z0-9][a-z0-9.+-]*/[a-z0-9][a-z0-9.+-]*$"));
        if (!mediaTypePattern.match(mediaType).hasMatch()) {
            result.error = failText(path + QStringLiteral(".mediaType"), QStringLiteral("must be a lowercase MIME type"));
            return result;
        }
        const QString foldedPath = file.path.toCaseFolded();
        const auto pathParts = foldedPath.split(QLatin1Char('/'));
        QString parentPath;
        bool pathConflict = ancestorPaths.contains(file.path) || foldedAncestorPaths.contains(foldedPath) ||
                            foldedSeenPaths.contains(foldedPath);
        for (qsizetype partIndex = 0; partIndex + 1 < pathParts.size(); ++partIndex) {
            if (!parentPath.isEmpty()) parentPath += QLatin1Char('/');
            parentPath += pathParts.at(partIndex);
            if (seenPaths.contains(parentPath) || foldedSeenPaths.contains(parentPath)) pathConflict = true;
        }
        if (pathConflict) {
            result.error = failText(path + QStringLiteral(".path"),
                                    QStringLiteral("conflicts with a parent or child payload path"));
            return result;
        }
        parentPath.clear();
        for (qsizetype partIndex = 0; partIndex + 1 < pathParts.size(); ++partIndex) {
            if (!parentPath.isEmpty()) parentPath += QLatin1Char('/');
            parentPath += pathParts.at(partIndex);
            ancestorPaths.insert(parentPath);
            foldedAncestorPaths.insert(parentPath);
        }
        if (file.size > std::numeric_limits<quint64>::max() - totalSize) {
            result.error = QStringLiteral("manifest file sizes overflow");
            return result;
        }
        totalSize += file.size;
        seenPaths.insert(file.path);
        foldedSeenPaths.insert(foldedPath);
        file.mediaType = std::move(mediaType);
        file.sha256Hex = sha.toLatin1();
        manifest.files.push_back(std::move(file));
    }
    if (!seenPaths.contains(manifest.licenseFile)) {
        result.error = QStringLiteral("manifest.license.file is not included in manifest.files");
        return result;
    }

    if (!readUnsigned(root, QStringLiteral("compressedSize"), manifest.compressedSize, &error, QStringLiteral("manifest")) ||
        !readUnsigned(root, QStringLiteral("uncompressedSize"), manifest.uncompressedSize, &error, QStringLiteral("manifest"))) {
        result.error = error;
        return result;
    }
    if (manifest.compressedSize > limits.maximumPayloadBytes || manifest.uncompressedSize > limits.maximumPayloadBytes ||
        totalSize != manifest.uncompressedSize) {
        result.error = QStringLiteral("manifest sizes exceed limits or do not match the listed payload files");
        return result;
    }
    if (root.contains(QStringLiteral("recordCount"))) {
        quint64 count = 0;
        if (!readUnsigned(root, QStringLiteral("recordCount"), count, &error, QStringLiteral("manifest"))) {
            result.error = error;
            return result;
        }
        manifest.recordCount = count;
    }
    if (root.contains(QStringLiteral("gameCount"))) {
        quint64 count = 0;
        if (!readUnsigned(root, QStringLiteral("gameCount"), count, &error, QStringLiteral("manifest"))) {
            result.error = error;
            return result;
        }
        manifest.gameCount = count;
    }

    const auto signature = root.value(QStringLiteral("signature"));
    const JsonKeys signatureKeys{QStringLiteral("algorithm"), QStringLiteral("keyId"), QStringLiteral("value")};
    if (!signature.isObject() || !keysAre(signature.toObject(), signatureKeys, {}, &error, QStringLiteral("manifest.signature"))) {
        result.error = error.isEmpty() ? QStringLiteral("manifest.signature must be an object") : error;
        return result;
    }
    const auto signatureObject = signature.toObject();
    QString algorithm;
    QString encodedSignature;
    if (!readString(signatureObject, QStringLiteral("algorithm"), algorithm, 16, &error, QStringLiteral("manifest.signature")) ||
        !readString(signatureObject, QStringLiteral("keyId"), manifest.keyId, 64, &error, QStringLiteral("manifest.signature")) ||
        !readString(signatureObject, QStringLiteral("value"), encodedSignature, 128, &error, QStringLiteral("manifest.signature"))) {
        result.error = error;
        return result;
    }
    if (algorithm != QStringLiteral("Ed25519") || !validId(manifest.keyId)) {
        result.error = QStringLiteral("manifest.signature must use Ed25519 and a valid key ID");
        return result;
    }
    manifest.signature = QByteArray::fromBase64(encodedSignature.toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
    if (manifest.signature.size() != 64 || manifest.signature.toBase64() != encodedSignature.toLatin1()) {
        result.error = QStringLiteral("manifest.signature.value must be canonical base64 for a 64-byte Ed25519 signature");
        return result;
    }

    QJsonObject unsignedRoot = root;
    unsignedRoot.remove(QStringLiteral("signature"));
    if (!canonicalJson(unsignedRoot, manifest.signingPayload)) {
        result.error = QStringLiteral("manifest contains a value outside the canonical integer JSON subset");
        return result;
    }

    result.manifest = std::move(manifest);
    return result;
}

DataSourceRegistryResult parseDataSourceRegistry(const QByteArray& json) {
    DataSourceRegistryResult result;
    if (json.isEmpty() || json.size() > 512 * 1024) {
        result.error = QStringLiteral("data-source registry is empty or exceeds 512 KiB");
        return result;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.error = QStringLiteral("invalid data-source registry JSON: %1").arg(parseError.errorString());
        return result;
    }
    const auto root = document.object();
    QString error;
    const JsonKeys rootKeys{QStringLiteral("schemaVersion"), QStringLiteral("sources")};
    if (!keysAre(root, rootKeys, {}, &error, QStringLiteral("registry"))) {
        result.error = error;
        return result;
    }
    quint64 version = 0;
    if (!readUnsigned(root, QStringLiteral("schemaVersion"), version, &error, QStringLiteral("registry")) || version != 1) {
        result.error = error.isEmpty() ? QStringLiteral("unsupported registry schema version") : error;
        return result;
    }
    const auto sources = root.value(QStringLiteral("sources"));
    if (!sources.isArray() || sources.toArray().isEmpty() || sources.toArray().size() > 1000) {
        result.error = QStringLiteral("registry.sources must be a non-empty array with at most 1000 entries");
        return result;
    }
    QSet<QString> ids;
    for (qsizetype i = 0; i < sources.toArray().size(); ++i) {
        const QString path = QStringLiteral("registry.sources[%1]").arg(i);
        const auto item = sources.toArray().at(i);
        const JsonKeys required{QStringLiteral("id"), QStringLiteral("name"), QStringLiteral("officialUrl"),
            QStringLiteral("licenseUrl"), QStringLiteral("licenseSpdx"), QStringLiteral("checkedAt"),
            QStringLiteral("redistribution"), QStringLiteral("conditions")};
        if (!item.isObject() || !keysAre(item.toObject(), required, {}, &error, path)) {
            result.error = error.isEmpty() ? failText(path, QStringLiteral("must be an object")) : error;
            return result;
        }
        const auto object = item.toObject();
        RegisteredDataSource source;
        QString officialUrl;
        QString licenseUrl;
        QString status;
        if (!readString(object, QStringLiteral("id"), source.id, 64, &error, path) || !validId(source.id) ||
            !readString(object, QStringLiteral("name"), source.name, 160, &error, path) ||
            !readString(object, QStringLiteral("officialUrl"), officialUrl, 2048, &error, path) ||
            !readString(object, QStringLiteral("licenseUrl"), licenseUrl, 2048, &error, path) ||
            !readString(object, QStringLiteral("licenseSpdx"), source.licenseSpdx, 96, &error, path) ||
            !readString(object, QStringLiteral("checkedAt"), source.checkedAt, 10, &error, path) ||
            !readString(object, QStringLiteral("redistribution"), status, 16, &error, path)) {
            result.error = error.isEmpty() ? failText(path + QStringLiteral(".id"), QStringLiteral("is invalid")) : error;
            return result;
        }
        source.officialUrl = QUrl(officialUrl, QUrl::StrictMode);
        source.licenseUrl = QUrl(licenseUrl, QUrl::StrictMode);
        static const QRegularExpression datePattern(QStringLiteral("^\\d{4}-\\d{2}-\\d{2}$"));
        static const QRegularExpression spdxPattern(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9.+-]{0,95}$"));
        if (!validHttpsUrl(source.officialUrl) || !validHttpsUrl(source.licenseUrl) ||
            !QDate::fromString(source.checkedAt, Qt::ISODate).isValid() ||
            !datePattern.match(source.checkedAt).hasMatch() || !spdxPattern.match(source.licenseSpdx).hasMatch()) {
            result.error = failText(path, QStringLiteral("has an invalid HTTPS URL, date, or SPDX identifier"));
            return result;
        }
        if (status == QStringLiteral("approved")) source.redistribution = RedistributionStatus::Approved;
        else if (status == QStringLiteral("conditional")) source.redistribution = RedistributionStatus::Conditional;
        else if (status == QStringLiteral("blocked")) source.redistribution = RedistributionStatus::Blocked;
        else {
            result.error = failText(path + QStringLiteral(".redistribution"), QStringLiteral("must be approved, conditional, or blocked"));
            return result;
        }
        const auto conditions = object.value(QStringLiteral("conditions"));
        if (!conditions.isArray() || conditions.toArray().size() > 32) {
            result.error = failText(path + QStringLiteral(".conditions"), QStringLiteral("must be an array of at most 32 strings"));
            return result;
        }
        for (const auto& condition : conditions.toArray()) {
            if (!condition.isString() || condition.toString().trimmed().isEmpty() || condition.toString().size() > 512) {
                result.error = failText(path + QStringLiteral(".conditions"), QStringLiteral("contains an invalid condition"));
                return result;
            }
            source.conditions.push_back(condition.toString());
        }
        if (source.redistribution == RedistributionStatus::Conditional && source.conditions.isEmpty()) {
            result.error = failText(path, QStringLiteral("conditional redistribution requires documented conditions"));
            return result;
        }
        if (source.redistribution != RedistributionStatus::Conditional && !source.conditions.isEmpty()) {
            result.error = failText(path, QStringLiteral("conditions are allowed only for conditional redistribution"));
            return result;
        }
        if (ids.contains(source.id)) {
            result.error = failText(path + QStringLiteral(".id"), QStringLiteral("is duplicated"));
            return result;
        }
        ids.insert(source.id);
        result.sources.push_back(std::move(source));
    }
    return result;
}

SourceLicenseCheck validateManifestSourceLicense(const PackageManifest& manifest,
                                                  const DataSourceRegistryResult& registry) {
    if (!registry) return {false, registry.error};
    for (const auto& source : registry.sources) {
        if (source.id != manifest.sourceId) continue;
        if (!urlMatchesRegisteredPrefix(manifest.sourceUrl, source.officialUrl))
            return {false, QStringLiteral("manifest source URL is outside the registered official source")};
        if (source.licenseSpdx != manifest.licenseSpdx)
            return {false, QStringLiteral("manifest data license does not match the reviewed source license")};
        if (source.redistribution == RedistributionStatus::Blocked)
            return {false, QStringLiteral("data source is blocked from redistribution")};
        if (source.redistribution == RedistributionStatus::Conditional)
            return {false, QStringLiteral("data source has redistribution conditions not represented in manifest v1")};
        return {true, {}};
    }
    return {false, QStringLiteral("data source ID is not in the reviewed registry")};
}

bool verifyEd25519Signature(const QByteArray& key, const QByteArray& payload, const QByteArray& signature) {
    if (key.size() != 32 || signature.size() != 64 || payload.isEmpty()) return false;
    using PkeyPtr = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
    using ContextPtr = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    PkeyPtr publicKey(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr,
        reinterpret_cast<const unsigned char*>(key.constData()), static_cast<size_t>(key.size())), EVP_PKEY_free);
    ContextPtr context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    return publicKey && context && EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, publicKey.get()) == 1 &&
        EVP_DigestVerify(context.get(), reinterpret_cast<const unsigned char*>(signature.constData()),
                         static_cast<size_t>(signature.size()),
                         reinterpret_cast<const unsigned char*>(payload.constData()),
                         static_cast<size_t>(payload.size())) == 1;
}

bool verifyPackageManifestSignature(const PackageManifest& manifest,
                                    const QHash<QString, QByteArray>& trustedKeys,
                                    QString* error) {
    const auto key = trustedKeys.constFind(manifest.keyId);
    if (key == trustedKeys.cend()) {
        if (error) *error = QStringLiteral("manifest signing key is not trusted");
        return false;
    }
    if (key->size() != 32 || manifest.signature.size() != 64 || manifest.signingPayload.isEmpty()) {
        if (error) *error = QStringLiteral("invalid Ed25519 key, signature, or signing payload size");
        return false;
    }

    if (!verifyEd25519Signature(*key, manifest.signingPayload, manifest.signature)) {
        if (error) *error = QStringLiteral("manifest Ed25519 signature is invalid");
        return false;
    }
    if (error) error->clear();
    return true;
}

} // namespace zelyrachess::packages
