#include "packages/package_manifest.h"
#include "packages/package_archive.h"
#include "packages/package_install.h"
#include "packages/package_store.h"
#include "packages/package_trust_store.h"

#include <QCryptographicHash>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <openssl/evp.h>
#include <zip.h>

#include <iostream>
#include <memory>
#include <string_view>
#include <sys/stat.h>

using namespace zelyrachess::packages;

namespace {
int failures = 0;
void check(const char* label, bool pass, const QString& detail = {}) {
    std::cout << (pass ? "PASS: " : "FAIL: ") << label;
    if (!pass && !detail.isEmpty()) std::cout << " — " << detail.toStdString();
    std::cout << '\n';
    if (!pass) ++failures;
}

QJsonObject fixture() {
    return {
        {QStringLiteral("format"), QStringLiteral("zelyrachess-package")},
        {QStringLiteral("formatVersion"), 1},
        {QStringLiteral("id"), QStringLiteral("test-games")},
        {QStringLiteral("version"), QStringLiteral("1.2.3")},
        {QStringLiteral("title"), QStringLiteral("Test games")},
        {QStringLiteral("description"), QStringLiteral("A tiny fixture")},
        {QStringLiteral("publisher"), QStringLiteral("ZelyraChess tests")},
        {QStringLiteral("contentType"), QStringLiteral("pgn-games")},
        {QStringLiteral("source"), QJsonObject{
            {QStringLiteral("id"), QStringLiteral("lichess-games")},
            {QStringLiteral("url"), QStringLiteral("https://database.lichess.org/" )},
            {QStringLiteral("version"), QStringLiteral("2026-12")},
            {QStringLiteral("retrievedAt"), QStringLiteral("2026-12-17")},
            {QStringLiteral("filter"), QStringLiteral("rated standard games")}}},
        {QStringLiteral("license"), QJsonObject{
            {QStringLiteral("spdx"), QStringLiteral("CC0-1.0")},
            {QStringLiteral("file"), QStringLiteral("licenses/CC0-1.0.txt")}}},
        {QStringLiteral("files"), QJsonArray{
            QJsonObject{{QStringLiteral("path"), QStringLiteral("data/games.pgn")},
                        {QStringLiteral("mediaType"), QStringLiteral("application/x-chess-pgn")},
                        {QStringLiteral("size"), 11},
                        {QStringLiteral("sha256"), QString(64, QLatin1Char('a'))}},
            QJsonObject{{QStringLiteral("path"), QStringLiteral("licenses/CC0-1.0.txt")},
                        {QStringLiteral("mediaType"), QStringLiteral("text/plain")},
                        {QStringLiteral("size"), 5},
                        {QStringLiteral("sha256"), QString(64, QLatin1Char('b'))}}}},
        {QStringLiteral("compressedSize"), 12},
        {QStringLiteral("uncompressedSize"), 16},
        {QStringLiteral("recordCount"), 1},
        {QStringLiteral("gameCount"), 1},
        {QStringLiteral("signature"), QJsonObject{
            {QStringLiteral("algorithm"), QStringLiteral("Ed25519")},
            {QStringLiteral("keyId"), QStringLiteral("test-key")},
            {QStringLiteral("value"), QString(88, QLatin1Char('A'))}}}
    };
}

QByteArray signingPayload(QJsonObject object) {
    object.remove(QStringLiteral("signature"));
    // The test fixture uses ASCII keys, integral values, and fixed JSON output;
    // production canonicalization is exercised by parsePackageManifest().
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

bool sign(EVP_PKEY* key, const QByteArray& payload, QByteArray& signature) {
    using ContextPtr = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    ContextPtr context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    size_t size = 0;
    if (!context || EVP_DigestSignInit(context.get(), nullptr, nullptr, nullptr, key) != 1 ||
        EVP_DigestSign(context.get(), nullptr, &size,
                       reinterpret_cast<const unsigned char*>(payload.constData()),
                       static_cast<size_t>(payload.size())) != 1) return false;
    signature.resize(static_cast<qsizetype>(size));
    return EVP_DigestSign(context.get(), reinterpret_cast<unsigned char*>(signature.data()), &size,
                           reinterpret_cast<const unsigned char*>(payload.constData()),
                           static_cast<size_t>(payload.size())) == 1;
}

bool addZipFile(zip_t* archive, const char* path, const QByteArray& content, bool symlink = false) {
    zip_source_t* source = zip_source_buffer(archive, content.constData(), static_cast<zip_uint64_t>(content.size()), 0);
    if (!source) return false;
    const zip_int64_t index = zip_file_add(archive, path, source, ZIP_FL_ENC_UTF_8);
    if (index < 0) {
        zip_source_free(source);
        return false;
    }
    const zip_int32_t method = std::string_view(path) == "manifest.json" ? ZIP_CM_DEFLATE : ZIP_CM_STORE;
    if (zip_set_file_compression(archive, static_cast<zip_uint64_t>(index), method, 6) != 0) return false;
    if (symlink && zip_file_set_external_attributes(archive, static_cast<zip_uint64_t>(index), 0,
            ZIP_OPSYS_UNIX, static_cast<zip_uint32_t>((S_IFLNK | 0777) << 16)) != 0) return false;
    return true;
}

bool writeZip(const std::filesystem::path& path, const QByteArray& manifest,
              const QByteArray& data, const QByteArray& license, bool symlink = false,
              const QByteArray& extraPath = {}) {
    int error = 0;
    zip_t* archive = zip_open(path.c_str(), ZIP_CREATE | ZIP_TRUNCATE, &error);
    if (!archive) return false;
    bool ok = addZipFile(archive, "manifest.json", manifest) &&
              addZipFile(archive, "data/games.pgn", data) &&
              addZipFile(archive, "licenses/CC0-1.0.txt", license, symlink);
    const QByteArray extraContent("extra");
    if (ok && !extraPath.isEmpty()) ok = addZipFile(archive, extraPath.constData(), extraContent);
    if (!ok) {
        zip_discard(archive);
        return false;
    }
    if (zip_close(archive) == 0) return true;
    zip_discard(archive);
    return false;
}

QByteArray signedArchiveManifest(EVP_PKEY* key, const QByteArray& data, const QByteArray& license,
                                 quint64 gameCount = 1,
                                 const QString& contentType = QStringLiteral("pgn-games"),
                                 const QString& version = QStringLiteral("1.2.3")) {
    auto root = fixture();
    root[QStringLiteral("contentType")] = contentType;
    root[QStringLiteral("gameCount")] = static_cast<qint64>(gameCount);
    root[QStringLiteral("version")] = version;
    auto files = root.value(QStringLiteral("files")).toArray();
    auto dataFile = files.at(0).toObject();
    dataFile[QStringLiteral("mediaType")] = QStringLiteral("application/x-chess-pgn");
    dataFile[QStringLiteral("size")] = data.size();
    dataFile[QStringLiteral("sha256")] = QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
    files[0] = dataFile;
    auto licenseFile = files.at(1).toObject();
    licenseFile[QStringLiteral("mediaType")] = QStringLiteral("text/plain");
    licenseFile[QStringLiteral("size")] = license.size();
    licenseFile[QStringLiteral("sha256")] = QString::fromLatin1(QCryptographicHash::hash(license, QCryptographicHash::Sha256).toHex());
    files[1] = licenseFile;
    root[QStringLiteral("files")] = files;
    const auto total = data.size() + license.size();
    root[QStringLiteral("compressedSize")] = total;
    root[QStringLiteral("uncompressedSize")] = total;
    QByteArray signature;
    if (!sign(key, signingPayload(root), signature)) return {};
    root[QStringLiteral("signature")] = QJsonObject{
        {QStringLiteral("algorithm"), QStringLiteral("Ed25519")},
        {QStringLiteral("keyId"), QStringLiteral("test-key")},
        {QStringLiteral("value"), QString::fromLatin1(signature.toBase64())}};
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}
}

int main() {
    using PkeyContextPtr = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>;
    PkeyContextPtr keyContext(EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, nullptr), EVP_PKEY_CTX_free);
    EVP_PKEY* rawKey = nullptr;
    const bool keyGenerated = keyContext && EVP_PKEY_keygen_init(keyContext.get()) == 1 &&
                              EVP_PKEY_keygen(keyContext.get(), &rawKey) == 1;
    using PkeyPtr = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
    PkeyPtr key(rawKey, EVP_PKEY_free);
    check("test Ed25519 key is generated", keyGenerated);
    if (!keyGenerated) return 1;

    QByteArray publicKey(32, '\0');
    size_t publicKeySize = static_cast<size_t>(publicKey.size());
    const bool publicKeyRead = EVP_PKEY_get_raw_public_key(key.get(),
        reinterpret_cast<unsigned char*>(publicKey.data()), &publicKeySize) == 1 && publicKeySize == 32;
    check("raw Ed25519 trust key is exported", publicKeyRead);
    QTemporaryDir keyStoreDirectory;
    const QString keyStorePath = keyStoreDirectory.filePath(QStringLiteral("trusted-package-keys.json"));
    const auto keyFingerprint = packageKeyFingerprint(publicKey);
    const auto wrongFingerprint = trustPackageKey(keyStorePath, QStringLiteral("test-key"), publicKey,
        QStringLiteral("SHA256:") + QString(64, QLatin1Char('0')));
    check("incorrect independently supplied fingerprint refuses to trust a key",
          !wrongFingerprint && loadTrustedPackageKeys(keyStorePath).keys.isEmpty());
    const auto trustedStore = trustPackageKey(keyStorePath, QStringLiteral("test-key"), publicKey, keyFingerprint);
    const auto reloadedTrustedStore = loadTrustedPackageKeys(keyStorePath);
    check("Ed25519 public key is atomically stored and reloads with the same fingerprint",
          trustedStore && reloadedTrustedStore && reloadedTrustedStore.keys.value(QStringLiteral("test-key")) == publicKey &&
          QFileInfo(keyStorePath).permissions().testFlag(QFileDevice::ReadOwner) &&
          !QFileInfo(keyStorePath).permissions().testFlag(QFileDevice::ReadGroup));
    const auto keyRevoked = revokePackageKey(keyStorePath, QStringLiteral("test-key"));
    check("revoking a publisher key removes it from the trust store",
          keyRevoked && loadTrustedPackageKeys(keyStorePath).keys.isEmpty());

    auto root = fixture();
    QByteArray signature;
    check("fixture manifest can be signed", sign(key.get(), signingPayload(root), signature));
    root[QStringLiteral("signature")] = QJsonObject{
        {QStringLiteral("algorithm"), QStringLiteral("Ed25519")},
        {QStringLiteral("keyId"), QStringLiteral("test-key")},
        {QStringLiteral("value"), QString::fromLatin1(signature.toBase64())}};
    const auto json = QJsonDocument(root).toJson(QJsonDocument::Compact);
    auto parsed = parsePackageManifest(json);
    check("valid v1 manifest parses", static_cast<bool>(parsed), parsed.error);
    check("manifest exposes source, licence, counts and payload entries",
          parsed && parsed.manifest->id == QStringLiteral("test-games") &&
          parsed.manifest->licenseSpdx == QStringLiteral("CC0-1.0") &&
          parsed.manifest->files.size() == 2 && parsed.manifest->gameCount == 1,
          parsed.error);
    if (parsed) {
        check("trusted Ed25519 key verifies canonical manifest",
              verifyPackageManifestSignature(*parsed.manifest, {{QStringLiteral("test-key"), publicKey}}));
        check("untrusted key ID is rejected",
              !verifyPackageManifestSignature(*parsed.manifest, {{QStringLiteral("other-key"), publicKey}}));
        auto modified = *parsed.manifest;
        modified.title += QStringLiteral(" altered");
        // The signed bytes are immutable parser output, so a changed manifest is reparsed below.
        root[QStringLiteral("title")] = modified.title;
        const auto tampered = parsePackageManifest(QJsonDocument(root).toJson(QJsonDocument::Compact));
        check("content changed without resigning fails signature verification",
              tampered && !verifyPackageManifestSignature(*tampered.manifest,
                  {{QStringLiteral("test-key"), publicKey}}));
    }

    QFile registryFile(QStringLiteral(ZELYRACHESS_SOURCE_DIR) + QStringLiteral("/config/data-sources.json"));
    const bool registryFileOpened = registryFile.open(QIODevice::ReadOnly);
    const auto registry = registryFileOpened ? parseDataSourceRegistry(registryFile.readAll()) : DataSourceRegistryResult{};
    check("checked-in data-source registry parses", registryFileOpened && static_cast<bool>(registry), registry.error);
    if (parsed && registry) {
        check("CC0 manifest matches its reviewed source",
              static_cast<bool>(validateManifestSourceLicense(*parsed.manifest, registry)));
        auto wrongLicense = *parsed.manifest;
        wrongLicense.licenseSpdx = QStringLiteral("GPL-3.0-or-later");
        check("source-license mismatch is rejected", !validateManifestSourceLicense(wrongLicense, registry));
        auto wrongUrl = *parsed.manifest;
        wrongUrl.sourceUrl = QUrl(QStringLiteral("https://database.lichess.org.evil.example/games.pgn"));
        check("lookalike source domain is rejected", !validateManifestSourceLicense(wrongUrl, registry));
        auto conditionalSource = *parsed.manifest;
        conditionalSource.sourceId = QStringLiteral("lichess-broadcasts");
        conditionalSource.licenseSpdx = QStringLiteral("CC-BY-SA-4.0");
        check("conditional source cannot be distributed without manifest obligations",
              !validateManifestSourceLicense(conditionalSource, registry));
        auto unknownSource = *parsed.manifest;
        unknownSource.sourceId = QStringLiteral("unreviewed-dataset");
        check("unregistered source is rejected", !validateManifestSourceLicense(unknownSource, registry));
    }

    QTemporaryDir temporary;
    const QByteArray archiveData("[Event \"Package fixture\"]\n[Result \"1-0\"]\n\n1. e4 e5 1-0\n");
    const QByteArray archiveLicense("CC0\n");
    const QByteArray archiveManifest = signedArchiveManifest(key.get(), archiveData, archiveLicense);
    const QHash<QString, QByteArray> keys{{QStringLiteral("test-key"), publicKey}};
    const auto validArchive = std::filesystem::path(temporary.filePath(QStringLiteral("valid.zcp")).toStdString());
    const bool archiveWritten = temporary.isValid() && writeZip(validArchive, archiveManifest, archiveData, archiveLicense);
    check("signed package archive fixture is written", archiveWritten);
    if (archiveWritten && registry) {
        const auto verified = verifyPackageArchive(validArchive, keys, registry);
        check("valid offline package archive passes signature, source, size, hash and CRC checks",
              static_cast<bool>(verified) && verified.filesVerified == 2 &&
              verified.bytesVerified == static_cast<quint64>(archiveData.size() + archiveLicense.size()), verified.error);

        const auto installRoot = std::filesystem::path(temporary.filePath(QStringLiteral("install-root")).toStdString());
        const bool installRootCreated = QDir().mkpath(QString::fromStdString(installRoot.string()));
        check("package installation staging parent is created for tests", installRootCreated);
        PackageInstallProgress lastProgress;
        const auto installed = installPgnPackageToStaging(validArchive, keys, registry, installRoot, {}, {},
            [&](const PackageInstallProgress& event) { lastProgress = event; });
        check("valid signed PGN package imports into an integrity-checked staging database",
              static_cast<bool>(installed) && installed.gamesSeen == 1 && installed.gamesImported == 1 &&
              installed.databasePath.filename() == "games.sqlite3" &&
              lastProgress.stage == PackageInstallProgress::Stage::Finalizing,
              installed.error);
        if (installed) {
            zelyrachess::database::Database stagedDatabase;
            const auto openError = stagedDatabase.open(installed.databasePath);
            std::int64_t stagedGameCount = -1;
            const auto countError = openError ? openError : stagedDatabase.scalarInt64("SELECT count(*) FROM games", stagedGameCount);
            check("staged package database contains the manifest game", !countError && stagedGameCount == 1);
            stagedDatabase.close();
            check("successful package staging can be removed by its owner",
                  QDir(QString::fromStdString(installed.stagingDirectory.string())).removeRecursively());
        }

        const auto installStagingDirectories = [&] {
            return QDir(QString::fromStdString(installRoot.string())).entryList(
                {QStringLiteral(".zelyra-package-*")}, QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot).size();
        };
        const auto invalidDataArchive = std::filesystem::path(temporary.filePath(QStringLiteral("invalid-game.zcp")).toStdString());
        const QByteArray invalidPgn("[Event \"Invalid\"]\n[Result \"1-0\"]\n\n1. e5 1-0\n");
        check("invalid PGN package fixture is signed and written",
              writeZip(invalidDataArchive, signedArchiveManifest(key.get(), invalidPgn, archiveLicense), invalidPgn, archiveLicense));
        const int beforeInvalid = installStagingDirectories();
        const auto invalidInstall = installPgnPackageToStaging(invalidDataArchive, keys, registry, installRoot);
        check("illegal PGN moves reject the package and remove its staging directory",
              !invalidInstall && invalidInstall.stagingDirectory.empty() && installStagingDirectories() == beforeInvalid,
              invalidInstall.error);

        const auto countMismatchArchive = std::filesystem::path(temporary.filePath(QStringLiteral("count-mismatch.zcp")).toStdString());
        check("manifest count mismatch package fixture is written",
              writeZip(countMismatchArchive, signedArchiveManifest(key.get(), archiveData, archiveLicense, 2), archiveData, archiveLicense));
        const auto mismatchInstall = installPgnPackageToStaging(countMismatchArchive, keys, registry, installRoot);
        check("signed game-count mismatch rejects package installation", !mismatchInstall &&
              mismatchInstall.error.contains(QStringLiteral("game count")), mismatchInstall.error);

        zelyrachess::database::PgnImportOptions cancelPgn;
        cancelPgn.shouldCancel = [](std::size_t) { return true; };
        PackageInstallOptions cancelOptions;
        cancelOptions.pgnImport = cancelPgn;
        const int beforeCancel = installStagingDirectories();
        const auto cancelledInstall = installPgnPackageToStaging(validArchive, keys, registry, installRoot, cancelOptions);
        check("cancelled PGN import rolls back and removes private staging",
              !cancelledInstall && cancelledInstall.stagingDirectory.empty() && installStagingDirectories() == beforeCancel,
              cancelledInstall.error);

        const auto nonPgnArchive = std::filesystem::path(temporary.filePath(QStringLiteral("non-pgn.zcp")).toStdString());
        check("non-PGN signed package fixture is written",
              writeZip(nonPgnArchive, signedArchiveManifest(key.get(), archiveData, archiveLicense, 1,
                      QStringLiteral("opening-book")), archiveData, archiveLicense));
        const int beforeNonPgn = installStagingDirectories();
        const auto nonPgnInstall = installPgnPackageToStaging(nonPgnArchive, keys, registry, installRoot);
        check("unsupported package content is rejected before database creation",
              !nonPgnInstall && installStagingDirectories() == beforeNonPgn, nonPgnInstall.error);

        const auto storeRoot = std::filesystem::path(temporary.filePath(QStringLiteral("package-store")).toStdString());
        const auto stored = installPgnPackage(validArchive, keys, registry, storeRoot);
        check("package install atomically registers the verified database",
              stored && stored.packages.size() == 1 && stored.packages.front().active &&
              stored.packages.front().databasePath.filename() == "games.sqlite3" &&
              std::filesystem::exists(stored.packages.front().databasePath), stored.error);
        const auto duplicateStoreInstall = installPgnPackage(validArchive, keys, registry, storeRoot);
        check("duplicate package version is rejected without replacing the registry",
              !duplicateStoreInstall && installedPackages(storeRoot).packages.size() == 1,
              duplicateStoreInstall.error);

        const auto versionTwo = std::filesystem::path(temporary.filePath(QStringLiteral("version-two.zcp")).toStdString());
        const auto versionTwoManifest = signedArchiveManifest(key.get(), archiveData, archiveLicense,
            1, QStringLiteral("pgn-games"), QStringLiteral("1.2.4"));
        check("update package fixture is signed and written",
              writeZip(versionTwo, versionTwoManifest, archiveData, archiveLicense));
        const auto updated = installPgnPackage(versionTwo, keys, registry, storeRoot);
        check("package update retains the previous version and activates the new one",
              updated && updated.packages.size() == 2 && updated.packages.back().active &&
              !updated.packages.front().active && updated.packages.front().sourceGameCount == 1 &&
              updated.packages.front().storedGameCount == 1, updated.error);
        const auto rollback = activatePackageVersion(storeRoot, QStringLiteral("test-games"), QStringLiteral("1.2.3"));
        check("previous package version can be reactivated after update",
              rollback && rollback.packages.size() == 2 && rollback.packages.front().active &&
              !rollback.packages.back().active, rollback.error);

        const auto interruptedTrash = storeRoot / ".trash/test-games/1.2.3/1730000000000";
        QDir().mkpath(QString::fromStdString(interruptedTrash.parent_path().string()));
        std::error_code recoveryFsError;
        std::filesystem::rename(storeRoot / "packages/test-games/1.2.3", interruptedTrash, recoveryFsError);
        const auto interruptedRemovalRecovery = recoverPackageStore(storeRoot, std::chrono::seconds::zero());
        check("recovery restores a package moved to trash before registry commit",
              !recoveryFsError && interruptedRemovalRecovery &&
              interruptedRemovalRecovery.interruptedRemovalsRestored == 1 &&
              std::filesystem::exists(storeRoot / "packages/test-games/1.2.3/games.sqlite3"),
              interruptedRemovalRecovery.error);

        const auto staleStaging = storeRoot / ".staging/.zelyra-package-abandoned";
        QDir().mkpath(QString::fromStdString(staleStaging.string()));
        QFile(QString::fromStdString((staleStaging / "partial.pgn").string())).open(QIODevice::WriteOnly);
        std::filesystem::last_write_time(staleStaging,
            std::filesystem::file_time_type::clock::now() - std::chrono::hours(2), recoveryFsError);
        const auto orphanPromotion = storeRoot / "packages/test-games/9.9.9";
        QDir().mkpath(QString::fromStdString(orphanPromotion.string()));
        QFile promotedManifest(QString::fromStdString((orphanPromotion / "manifest.json").string()));
        promotedManifest.open(QIODevice::WriteOnly); promotedManifest.write("{}\n"); promotedManifest.close();
        QFile promotedDatabase(QString::fromStdString((orphanPromotion / "games.sqlite3").string()));
        promotedDatabase.open(QIODevice::WriteOnly); promotedDatabase.write("orphan"); promotedDatabase.close();
        std::filesystem::last_write_time(orphanPromotion,
            std::filesystem::file_time_type::clock::now() - std::chrono::hours(2), recoveryFsError);
        const auto orphanRecovery = recoverPackageStore(storeRoot, std::chrono::hours(1));
        check("recovery removes aged private staging and unregistered complete promotions only",
              orphanRecovery && orphanRecovery.staleStagingRemoved == 1 &&
              orphanRecovery.orphanedPromotionsRemoved == 1 &&
              !std::filesystem::exists(staleStaging) && !std::filesystem::exists(orphanPromotion),
              orphanRecovery.error);
        const auto recentStaging = storeRoot / ".staging/.zelyra-package-recent";
        QDir().mkpath(QString::fromStdString(recentStaging.string()));
        const auto recentRecovery = recoverPackageStore(storeRoot);
        check("recovery keeps recent staging directories within its 24-hour grace period",
              recentRecovery && recentRecovery.staleStagingRemoved == 0 && std::filesystem::exists(recentStaging),
              recentRecovery.error);
        std::filesystem::remove_all(recentStaging, recoveryFsError);

        const auto removeOld = removePackageVersion(storeRoot, QStringLiteral("test-games"), QStringLiteral("1.2.4"));
        check("inactive package version can be safely unregistered and removed",
              removeOld && removeOld.packages.size() == 1 &&
              !std::filesystem::exists(storeRoot / "packages/test-games/1.2.4"),
              removeOld.error + (removeOld.warning.isEmpty() ? QString{} : QStringLiteral("; ") + removeOld.warning));
        const auto committedTrash = storeRoot / ".trash/test-games/1.2.4/1730000000001";
        QDir().mkpath(QString::fromStdString(committedTrash.string()));
        QFile leftoverManifest(QString::fromStdString((committedTrash / "manifest.json").string()));
        leftoverManifest.open(QIODevice::WriteOnly); leftoverManifest.write("{}\n"); leftoverManifest.close();
        QFile leftoverDatabase(QString::fromStdString((committedTrash / "games.sqlite3").string()));
        leftoverDatabase.open(QIODevice::WriteOnly); leftoverDatabase.write("old"); leftoverDatabase.close();
        std::filesystem::last_write_time(committedTrash,
            std::filesystem::file_time_type::clock::now() - std::chrono::hours(2), recoveryFsError);
        const auto committedRemovalRecovery = recoverPackageStore(storeRoot, std::chrono::hours(1));
        check("recovery cleans trash left after the package removal registry commit",
              committedRemovalRecovery && committedRemovalRecovery.committedRemovalsCleaned == 1 &&
              !std::filesystem::exists(committedTrash), committedRemovalRecovery.error);
        const auto removeActive = removePackageVersion(storeRoot, QStringLiteral("test-games"), QStringLiteral("1.2.3"));
        check("active package version can be unregistered and removed",
              removeActive && removeActive.packages.empty() &&
              !std::filesystem::exists(storeRoot / "packages/test-games/1.2.3"), removeActive.error);

        const auto corruptStore = std::filesystem::path(temporary.filePath(QStringLiteral("corrupt-package-store")).toStdString());
        QDir().mkpath(QString::fromStdString(corruptStore.string()));
        QFile corruptRegistry(QString::fromStdString((corruptStore / "installed-packages-v1.json").string()));
        const bool corruptRegistryWritten = corruptRegistry.open(QIODevice::WriteOnly) && corruptRegistry.write("{broken") == 7;
        corruptRegistry.close();
        const auto preservedStaging = corruptStore / ".staging/.zelyra-package-preserve-on-registry-error";
        QDir().mkpath(QString::fromStdString(preservedStaging.string()));
        const auto corruptListing = installedPackages(corruptStore);
        check("malformed package registry is reported instead of silently reset",
              corruptRegistryWritten && !corruptListing && !corruptListing.error.isEmpty());
        const auto corruptRecovery = recoverPackageStore(corruptStore, std::chrono::seconds::zero());
        check("recovery refuses destructive cleanup when package registry is malformed",
              !corruptRecovery && std::filesystem::exists(preservedStaging));

        quint64 reportedProgress = 0;
        const quint64 expectedPayloadBytes = static_cast<quint64>(archiveData.size() + archiveLicense.size());
        const auto extracted = extractVerifiedPackageArchive(validArchive, keys, registry,
            std::filesystem::path(temporary.path().toStdString()), {}, {},
            [&](quint64 completed, quint64 total) { reportedProgress = completed; check("extraction progress has manifest total", total == expectedPayloadBytes); });
        check("valid signed package extracts into private staging",
              static_cast<bool>(extracted) && extracted.filesExtracted == 2 && extracted.bytesExtracted == expectedPayloadBytes,
              extracted.error);
        if (extracted) {
            QFile extractedData(QString::fromStdString((extracted.stagingDirectory / "data/games.pgn").string()));
            QFile extractedLicense(QString::fromStdString((extracted.stagingDirectory / "licenses/CC0-1.0.txt").string()));
            QFile extractedManifest(QString::fromStdString((extracted.stagingDirectory / "manifest.json").string()));
            const auto directoryPermissions = QFileInfo(QString::fromStdString(extracted.stagingDirectory.string())).permissions();
            check("staged payload, licence and signed manifest preserve exact bytes",
                  extractedData.open(QIODevice::ReadOnly) && extractedData.readAll() == archiveData &&
                  extractedLicense.open(QIODevice::ReadOnly) && extractedLicense.readAll() == archiveLicense &&
                  extractedManifest.open(QIODevice::ReadOnly) && extractedManifest.readAll() == archiveManifest);
            check("staging directory is private to the current user",
                  !(directoryPermissions & (QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup |
                                            QFileDevice::ReadOther | QFileDevice::WriteOther | QFileDevice::ExeOther)));
            check("extraction reports completed payload bytes", reportedProgress == expectedPayloadBytes);
            check("successful extraction staging can be removed", QDir(QString::fromStdString(extracted.stagingDirectory.string())).removeRecursively());
        }

        const auto stagingDirectories = [&] {
            return QDir(temporary.path()).entryList({QStringLiteral(".zelyra-package-*")},
                QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot).size();
        };
        const int stagingBeforeCancel = stagingDirectories();
        reportedProgress = 0;
        const auto cancelledExtraction = extractVerifiedPackageArchive(validArchive, keys, registry,
            std::filesystem::path(temporary.path().toStdString()), {},
            [&] { return reportedProgress >= static_cast<quint64>(archiveData.size()); },
            [&](quint64 completed, quint64) { reportedProgress = completed; });
        check("cancelled extraction is rejected and removes partial staging",
              !cancelledExtraction && cancelledExtraction.stagingDirectory.empty() &&
              stagingDirectories() == stagingBeforeCancel);

        const auto corruptPayload = std::filesystem::path(temporary.filePath(QStringLiteral("bad-payload.zcp")).toStdString());
        check("tampered payload archive is written",
              writeZip(corruptPayload, archiveManifest, QByteArray("tampered"), archiveLicense));
        check("payload SHA-256 mismatch is rejected",
              !verifyPackageArchive(corruptPayload, keys, registry));
        check("payload SHA-256 mismatch prevents extraction",
              !extractVerifiedPackageArchive(corruptPayload, keys, registry,
                  std::filesystem::path(temporary.path().toStdString())));

        const auto traversal = std::filesystem::path(temporary.filePath(QStringLiteral("traversal.zcp")).toStdString());
        check("archive with traversal entry is rejected",
              writeZip(traversal, archiveManifest, archiveData, archiveLicense, false, QByteArray("../escape")) &&
              !verifyPackageArchive(traversal, keys, registry));

        const auto symlink = std::filesystem::path(temporary.filePath(QStringLiteral("symlink.zcp")).toStdString());
        check("symbolic link archive entry is rejected",
              writeZip(symlink, archiveManifest, archiveData, archiveLicense, true) &&
              !verifyPackageArchive(symlink, keys, registry));

        const auto unlisted = std::filesystem::path(temporary.filePath(QStringLiteral("unlisted.zcp")).toStdString());
        check("unlisted archive payload is rejected",
              writeZip(unlisted, archiveManifest, archiveData, archiveLicense, false, QByteArray("data/extra.pgn")) &&
              !verifyPackageArchive(unlisted, keys, registry));

        PackageArchiveLimits smallLimit;
        smallLimit.maximumUncompressedBytes = 4;
        check("archive expanded-size limit is enforced",
              !verifyPackageArchive(validArchive, keys, registry, smallLimit));
        smallLimit = {};
        smallLimit.maximumArchiveBytes = 8;
        check("archive compressed-file limit is enforced",
              !verifyPackageArchive(validArchive, keys, registry, smallLimit));

        auto changedManifestObject = QJsonDocument::fromJson(archiveManifest).object();
        changedManifestObject[QStringLiteral("title")] = QStringLiteral("Tampered title");
        const auto tamperedManifest = std::filesystem::path(temporary.filePath(QStringLiteral("bad-signature.zcp")).toStdString());
        check("manifest signature tampering is rejected",
              writeZip(tamperedManifest, QJsonDocument(changedManifestObject).toJson(QJsonDocument::Compact),
                       archiveData, archiveLicense) && !verifyPackageArchive(tamperedManifest, keys, registry));
    }

    auto malformed = root;
    malformed[QStringLiteral("version")] = QStringLiteral("1.2");
    check("invalid semantic version is rejected", !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    malformed[QStringLiteral("id")] = QStringLiteral("../games");
    check("path-like package ID is rejected", !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    malformed[QStringLiteral("source")] = malformed.value(QStringLiteral("source")).toObject();
    auto source = malformed.value(QStringLiteral("source")).toObject();
    source[QStringLiteral("url")] = QStringLiteral("file:///etc/passwd");
    malformed[QStringLiteral("source")] = source;
    check("non-HTTPS source is rejected", !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    auto files = malformed.value(QStringLiteral("files")).toArray();
    auto first = files.at(0).toObject();
    first[QStringLiteral("path")] = QStringLiteral("data/../../outside.pgn");
    files[0] = first;
    malformed[QStringLiteral("files")] = files;
    check("archive traversal path is rejected", !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    files = malformed.value(QStringLiteral("files")).toArray();
    first = files.at(0).toObject();
    first[QStringLiteral("sha256")] = QStringLiteral("A") + QString(63, QLatin1Char('a'));
    files[0] = first;
    malformed[QStringLiteral("files")] = files;
    check("noncanonical payload hash is rejected", !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    malformed[QStringLiteral("uncompressedSize")] = 17;
    check("inconsistent uncompressed size is rejected", !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    malformed[QStringLiteral("unexpected")]=true;
    check("unknown top-level field is rejected", !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    files = malformed.value(QStringLiteral("files")).toArray();
    files.append(QJsonObject{{QStringLiteral("path"), QStringLiteral("data/games.pgn/child.pgn")},
                             {QStringLiteral("mediaType"), QStringLiteral("application/x-chess-pgn")},
                             {QStringLiteral("size"), 1},
                             {QStringLiteral("sha256"), QString(64, QLatin1Char('c'))}});
    malformed[QStringLiteral("files")] = files;
    malformed[QStringLiteral("uncompressedSize")] = malformed.value(QStringLiteral("uncompressedSize")).toInt() + 1;
    check("payload file and child path conflict is rejected",
          !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    malformed = root;
    files = malformed.value(QStringLiteral("files")).toArray();
    auto collision = files.at(0).toObject();
    collision[QStringLiteral("path")] = QStringLiteral("data/GAMES.pgn");
    files.append(collision);
    malformed[QStringLiteral("files")] = files;
    malformed[QStringLiteral("uncompressedSize")] = malformed.value(QStringLiteral("uncompressedSize")).toInt() + 11;
    check("case-insensitive payload path collision is rejected",
          !parsePackageManifest(QJsonDocument(malformed).toJson()).manifest);
    check("manifest size limit is enforced", !parsePackageManifest(json, ManifestLimits{16, 10, 1024}).manifest);
    check("untrusted data-file links in license path are rejected", [&] {
        auto bad = root;
        auto license = bad.value(QStringLiteral("license")).toObject();
        license[QStringLiteral("file")] = QStringLiteral("licenses/../unsafe.txt");
        bad[QStringLiteral("license")] = license;
        return !parsePackageManifest(QJsonDocument(bad).toJson()).manifest;
    }());

    return failures == 0 ? 0 : 1;
}
