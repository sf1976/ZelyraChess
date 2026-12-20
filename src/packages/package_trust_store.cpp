#include "official_publisher_config.h"
#include "packages/package_trust_store.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>

namespace zelyrachess::packages {
namespace {

constexpr auto kFormat = "zelyrachess-package-trust-store";
constexpr qsizetype kMaximumFileBytes = 1024 * 1024;
constexpr qsizetype kMaximumKeys = 512;

bool validKeyId(const QString& keyId) {
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9-]{1,63}$"));
    return pattern.match(keyId).hasMatch();
}

TrustedPackageKeys readStore(const QString& path) {
    TrustedPackageKeys result;
    QFile file(path);
    if (!file.exists()) return result;
    if (!file.open(QIODevice::ReadOnly)) {
        result.error = QStringLiteral("could not read trusted package keys: ") + file.errorString();
        return result;
    }
    if (file.size() > kMaximumFileBytes) {
        result.error = QStringLiteral("trusted package key file exceeds the 1 MiB limit");
        return result;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.error = QStringLiteral("trusted package key file is malformed");
        return result;
    }
    const auto root = document.object();
    if (root.value(QStringLiteral("format")).toString() != QString::fromLatin1(kFormat) ||
        root.value(QStringLiteral("formatVersion")).toInt(-1) != 1 ||
        !root.value(QStringLiteral("keys")).isArray() ||
        root.value(QStringLiteral("keys")).toArray().size() > kMaximumKeys) {
        result.error = QStringLiteral("trusted package key file has an unsupported format");
        return result;
    }
    for (const auto& value : root.value(QStringLiteral("keys")).toArray()) {
        if (!value.isObject()) {
            result.error = QStringLiteral("trusted package key file has an invalid entry");
            return result;
        }
        const auto object = value.toObject();
        const auto keyId = object.value(QStringLiteral("keyId")).toString();
        const auto encoded = object.value(QStringLiteral("publicKey")).toString().toLatin1();
        const auto fingerprint = object.value(QStringLiteral("fingerprint")).toString();
        const auto publicKey = QByteArray::fromBase64(encoded, QByteArray::AbortOnBase64DecodingErrors);
        if (!validKeyId(keyId) || publicKey.size() != 32 || publicKey.toBase64() != encoded ||
            fingerprint != packageKeyFingerprint(publicKey) || result.keys.contains(keyId)) {
            result.error = QStringLiteral("trusted package key entry is invalid or duplicated: ") + keyId;
            return result;
        }
        result.keys.insert(keyId, publicKey);
    }
    return result;
}

bool writeStore(const QString& path, const QHash<QString, QByteArray>& keys, QString& error) {
    if (keys.size() > kMaximumKeys) {
        error = QStringLiteral("trusted package key limit of 512 entries reached");
        return false;
    }
    QStringList ids = keys.keys();
    std::sort(ids.begin(), ids.end());
    QJsonArray entries;
    for (const auto& keyId : ids) {
        const auto key = keys.value(keyId);
        if (!validKeyId(keyId) || key.size() != 32) {
            error = QStringLiteral("refusing to persist an invalid Ed25519 key");
            return false;
        }
        entries.append(QJsonObject{
            {QStringLiteral("keyId"), keyId},
            {QStringLiteral("publicKey"), QString::fromLatin1(key.toBase64())},
            {QStringLiteral("fingerprint"), packageKeyFingerprint(key)}
        });
    }
    const QFileInfo target(path);
    if (!QDir().mkpath(target.absolutePath())) {
        error = QStringLiteral("could not create trusted package key directory");
        return false;
    }
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        error = QStringLiteral("could not write trusted package keys: ") + file.errorString();
        return false;
    }
    const auto bytes = QJsonDocument(QJsonObject{
        {QStringLiteral("format"), QString::fromLatin1(kFormat)},
        {QStringLiteral("formatVersion"), 1},
        {QStringLiteral("keys"), entries}
    }).toJson(QJsonDocument::Indented);
    constexpr auto ownerOnly = QFileDevice::ReadOwner | QFileDevice::WriteOwner;
    if (file.write(bytes) != bytes.size() || !file.setPermissions(ownerOnly) || !file.commit()) {
        error = QStringLiteral("could not atomically commit trusted package keys: ") + file.errorString();
        return false;
    }
    return true;
}

TrustedPackageKeys modifyStore(const QString& path, const QString& keyId,
                               const QByteArray* keyToAdd, const QString& expectedFingerprint) {
    TrustedPackageKeys result;
    if (!validKeyId(keyId)) {
        result.error = QStringLiteral("package key ID is invalid");
        return result;
    }
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        result.error = QStringLiteral("could not create trusted package key directory");
        return result;
    }
    QLockFile lock(path + QStringLiteral(".lock"));
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(5000)) {
        result.error = QStringLiteral("trusted package key store is locked by another process");
        return result;
    }
    result = readStore(path);
    if (!result) return result;
    if (keyToAdd) {
        if (keyToAdd->size() != 32) {
            result.error = QStringLiteral("Ed25519 public keys must contain exactly 32 bytes");
            return result;
        }
        const auto fingerprint = packageKeyFingerprint(*keyToAdd);
        if (expectedFingerprint.trimmed() != fingerprint) {
            result.error = QStringLiteral("publisher fingerprint does not match the key; key was not trusted");
            return result;
        }
        if (result.keys.contains(keyId) && result.keys.value(keyId) != *keyToAdd) {
            result.error = QStringLiteral("this key ID is already assigned to a different public key");
            return result;
        }
        result.keys.insert(keyId, *keyToAdd);
    } else {
        if (!result.keys.remove(keyId)) {
            result.error = QStringLiteral("trusted package key was not found");
            return result;
        }
    }
    if (!writeStore(path, result.keys, result.error)) return result;
    return result;
}

} // namespace

QHash<QString, QByteArray> officialPackageKeys() {
    return {{QStringLiteral(ZELYRACHESS_OFFICIAL_PACKAGE_KEY_ID),
             QByteArray::fromBase64(QByteArrayLiteral(ZELYRACHESS_OFFICIAL_PACKAGE_PUBLIC_KEY))}};
}

QString packageKeyFingerprint(const QByteArray& rawEd25519PublicKey) {
    if (rawEd25519PublicKey.size() != 32) return {};
    return QStringLiteral("SHA256:") + QString::fromLatin1(
        QCryptographicHash::hash(rawEd25519PublicKey, QCryptographicHash::Sha256).toHex().toUpper());
}

TrustedPackageKeys loadTrustedPackageKeys(const QString& registryPath) {
    return readStore(registryPath);
}

TrustedPackageKeys trustPackageKey(const QString& registryPath, const QString& keyId,
                                   const QByteArray& rawEd25519PublicKey,
                                   const QString& expectedFingerprint) {
    return modifyStore(registryPath, keyId, &rawEd25519PublicKey, expectedFingerprint);
}

TrustedPackageKeys revokePackageKey(const QString& registryPath, const QString& keyId) {
    return modifyStore(registryPath, keyId, nullptr, {});
}

} // namespace zelyrachess::packages
