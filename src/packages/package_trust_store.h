#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>

namespace zelyrachess::packages {

struct TrustedPackageKeys final {
    QHash<QString, QByteArray> keys;
    QString error;
    [[nodiscard]] explicit operator bool() const noexcept { return error.isEmpty(); }
};

[[nodiscard]] QHash<QString, QByteArray> officialPackageKeys();
[[nodiscard]] QString packageKeyFingerprint(const QByteArray& rawEd25519PublicKey);
[[nodiscard]] TrustedPackageKeys loadTrustedPackageKeys(const QString& registryPath);

// expectedFingerprint must have been obtained independently from the publisher
// and must exactly match SHA256:<uppercase hexadecimal digest>.
[[nodiscard]] TrustedPackageKeys trustPackageKey(
    const QString& registryPath, const QString& keyId,
    const QByteArray& rawEd25519PublicKey, const QString& expectedFingerprint);
[[nodiscard]] TrustedPackageKeys revokePackageKey(
    const QString& registryPath, const QString& keyId);

} // namespace zelyrachess::packages
