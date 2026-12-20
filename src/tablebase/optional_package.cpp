#include "tablebase/optional_package.h"

#include <QCryptographicHash>
#include <QByteArrayView>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QTimer>
#include <QRegularExpression>

#include <zip.h>

#include <algorithm>
#include <memory>
#include <set>

namespace zelyrachess::tablebase::package {
namespace {

constexpr quint64 kMaximumArchiveBytes = 2ULL * 1024 * 1024 * 1024;
constexpr quint64 kMaximumUncompressedBytes = 2ULL * 1024 * 1024 * 1024;
constexpr int kMaximumRedirects = 5;

bool validHash(const QByteArray& value) {
    if (value.size() != 64) return false;
    return std::all_of(value.cbegin(), value.cend(), [](char character) {
        return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
    });
}

bool safeHttps(const QUrl& url) {
    return url.isValid() && url.scheme() == QStringLiteral("https") && !url.host().isEmpty() &&
        url.userInfo().isEmpty() && !url.hasFragment();
}

bool safeFileName(const QString& name) {
    return !name.isEmpty() && QFileInfo(name).fileName() == name && !name.contains(QLatin1Char('/')) &&
        !name.contains(QLatin1Char('\\')) && (name.endsWith(QStringLiteral(".rtbw")) || name.endsWith(QStringLiteral(".rtbz")));
}

QByteArray hashFile(const QString& path, QString* error = nullptr,
                    Cancelled cancelled = {}, ProgressHandler progress = {}, Phase phase = Phase::Verifying) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = QObject::tr("Could not read package file: %1").arg(file.errorString());
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    const auto total = static_cast<quint64>(file.size());
    quint64 completed = 0;
    while (!file.atEnd()) {
        if (cancelled && cancelled()) {
            if (error) *error = QObject::tr("Package operation canceled.");
            return {};
        }
        const auto block = file.read(1024 * 1024);
        if (block.isEmpty() && file.error() != QFileDevice::NoError) {
            if (error) *error = QObject::tr("Could not read package file: %1").arg(file.errorString());
            return {};
        }
        hash.addData(block);
        completed += static_cast<quint64>(block.size());
        if (progress) progress({phase, completed, total});
    }
    return hash.result().toHex();
}

Result downloadArchive(const Descriptor& descriptor, const QString& cacheDirectory, const QString& archivePath,
                       Cancelled cancelled, ProgressHandler progress) {
    Result result;
    if (!safeHttps(descriptor.archiveUrl) || descriptor.archiveBytes == 0 ||
        descriptor.archiveBytes >= kMaximumArchiveBytes || !validHash(descriptor.archiveSha256)) {
        result.error = QObject::tr("The Syzygy package download metadata is invalid.");
        return result;
    }
    if (!QDir().mkpath(cacheDirectory)) {
        result.error = QObject::tr("Could not create the optional tablebase download cache.");
        return result;
    }
    QFile part(archivePath);
    const QFileInfo partInfo(archivePath);
    if (partInfo.isSymLink() || (partInfo.exists() && !partInfo.isFile())) {
        result.error = QObject::tr("The package download cache path is not a regular file.");
        return result;
    }
    if (!part.open(QIODevice::ReadWrite)) {
        result.error = QObject::tr("Could not open the resumable package download: %1").arg(part.errorString());
        return result;
    }
    quint64 received = static_cast<quint64>(part.size());
    if (received > descriptor.archiveBytes) {
        part.resize(0); received = 0;
    }
    if (received == descriptor.archiveBytes) {
        part.close();
        QString error;
        const auto hash = hashFile(archivePath, &error, cancelled, progress, Phase::Verifying);
        if (!error.isEmpty()) { result.error = error; return result; }
        if (hash == descriptor.archiveSha256) { result.installedPath = archivePath; return result; }
        if (!part.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            result.error = QObject::tr("Could not restart an invalid cached download.");
            return result;
        }
        received = 0;
    }
    if (!part.seek(static_cast<qint64>(received))) {
        result.error = QObject::tr("Could not seek to the end of the resumable package download.");
        return result;
    }

    QNetworkAccessManager manager;
    QUrl url = descriptor.archiveUrl;
    for (int redirect = 0; redirect <= kMaximumRedirects; ++redirect) {
        if (cancelled && cancelled()) {
            part.flush(); part.close(); result.error = QObject::tr("Package download canceled; it can be resumed later."); return result;
        }
        QNetworkRequest request(url);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        request.setTransferTimeout(120000);
        const auto appVersion = QCoreApplication::applicationVersion();
        request.setHeader(QNetworkRequest::UserAgentHeader,
                          QStringLiteral("ZelyraChess/%1").arg(appVersion.isEmpty() ? QStringLiteral("development") : appVersion));
        if (received > 0) request.setRawHeader("Range", QByteArray("bytes=") + QByteArray::number(received) + "-");
        auto* reply = manager.get(request);
        QEventLoop loop;
        QTimer cancelPoll;
        cancelPoll.setInterval(100);
        bool responseReady = false;
        bool invalidResponse = false;
        QString responseError;
        const auto processMetadata = [&] {
            if (responseReady) return;
            const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status >= 300 && status < 400) { responseReady = true; return; }
            if (received > 0 && status == 200) {
                if (!part.resize(0) || !part.seek(0)) {
                    invalidResponse = true; responseError = QObject::tr("Could not restart the resumed download."); return;
                }
                received = 0;
            } else if (received > 0 && status == 206) {
                const auto header = reply->rawHeader("Content-Range");
                if (!header.startsWith(QByteArray("bytes ") + QByteArray::number(received) + "-") ||
                    !header.endsWith(QByteArray("/") + QByteArray::number(descriptor.archiveBytes))) {
                    invalidResponse = true; responseError = QObject::tr("The server returned an invalid resume range."); return;
                }
            } else if (status != 200 && !(status == 206 && received == 0)) {
                invalidResponse = true;
                responseError = QObject::tr("The package server returned HTTP %1.").arg(status);
                return;
            }
            responseReady = true;
        };
        QObject::connect(reply, &QNetworkReply::metaDataChanged, &loop, processMetadata);
        QObject::connect(reply, &QNetworkReply::readyRead, &loop, [&] {
            processMetadata();
            const auto bytes = reply->readAll();
            if (!responseReady || invalidResponse || bytes.isEmpty()) return;
            if (static_cast<quint64>(bytes.size()) > descriptor.archiveBytes - received || part.write(bytes) != bytes.size()) {
                invalidResponse = true; responseError = QObject::tr("The package download exceeded its declared size or could not be written."); reply->abort(); return;
            }
            received += static_cast<quint64>(bytes.size());
            if (progress) progress({Phase::Downloading, received, descriptor.archiveBytes});
        });
        QObject::connect(&cancelPoll, &QTimer::timeout, &loop, [&] {
            if (cancelled && cancelled() && reply->isRunning()) reply->abort();
        });
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        cancelPoll.start();
        if (reply->isRunning()) loop.exec();
        cancelPoll.stop();
        processMetadata();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const auto trailing = reply->readAll();
        if (!trailing.isEmpty() && responseReady && !invalidResponse && status < 300) {
            if (static_cast<quint64>(trailing.size()) > descriptor.archiveBytes - received || part.write(trailing) != trailing.size()) {
                invalidResponse = true; responseError = QObject::tr("The package download exceeded its declared size or could not be written.");
            } else {
                received += static_cast<quint64>(trailing.size());
                if (progress) progress({Phase::Downloading, received, descriptor.archiveBytes});
            }
        }
        const auto networkError = reply->error() == QNetworkReply::NoError ? QString() : reply->errorString();
        reply->deleteLater();
        if (cancelled && cancelled()) {
            part.flush(); part.close(); result.error = QObject::tr("Package download canceled; it can be resumed later."); return result;
        }
        if (invalidResponse) { part.close(); result.error = responseError; return result; }
        if (redirectTarget.isValid()) {
            if (redirect == kMaximumRedirects) { part.close(); result.error = QObject::tr("The package download redirected too many times."); return result; }
            const auto target = url.resolved(redirectTarget.toUrl());
            if (!safeHttps(target)) { part.close(); result.error = QObject::tr("The package download redirect did not use HTTPS."); return result; }
            url = target;
            continue;
        }
        if (status < 200 || status >= 300 || !networkError.isEmpty()) {
            part.flush(); part.close(); result.error = QObject::tr("Package download failed: %1").arg(networkError); return result;
        }
        if (received != descriptor.archiveBytes) {
            part.flush(); part.close(); result.error = QObject::tr("The package download is incomplete and can be resumed."); return result;
        }
        break;
    }
    if (!part.flush()) { part.close(); result.error = QObject::tr("Could not flush the downloaded package."); return result; }
    part.close();
    QString hashError;
    const auto actualHash = hashFile(archivePath, &hashError, cancelled, progress, Phase::Verifying);
    if (!hashError.isEmpty()) { result.error = hashError; return result; }
    if (actualHash != descriptor.archiveSha256) {
        result.error = QObject::tr("The downloaded package SHA-256 does not match the published package manifest.");
        return result;
    }
    result.installedPath = archivePath;
    return result;
}

} // namespace

DescriptorResult parseDescriptor(const QByteArray& descriptorJson, const QByteArray& sourceManifestJson) {
    DescriptorResult result;
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(descriptorJson, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.error = QObject::tr("The optional tablebase package descriptor is not valid JSON."); return result;
    }
    const auto object = document.object();
    if (object.value(QStringLiteral("format")).toString() != QStringLiteral("zelyrachess-tablebase-package-v1") ||
        object.value(QStringLiteral("id")).toString() != QStringLiteral("syzygy-standard-five-piece")) {
        result.error = QObject::tr("The optional tablebase package descriptor has an unsupported identity."); return result;
    }
    Descriptor descriptor;
    descriptor.id = object.value(QStringLiteral("id")).toString();
    descriptor.version = object.value(QStringLiteral("version")).toString();
    descriptor.title = object.value(QStringLiteral("title")).toString();
    descriptor.archiveUrl = QUrl(object.value(QStringLiteral("archiveUrl")).toString(), QUrl::StrictMode);
    descriptor.archiveBytes = static_cast<quint64>(object.value(QStringLiteral("archiveBytes")).toInteger());
    descriptor.archiveSha256 = object.value(QStringLiteral("archiveSha256")).toString().toLatin1().toLower();
    descriptor.uncompressedBytes = static_cast<quint64>(object.value(QStringLiteral("uncompressedBytes")).toInteger());
    if (descriptor.version.isEmpty() || descriptor.title.isEmpty() || !safeHttps(descriptor.archiveUrl) ||
        descriptor.archiveUrl.host() != QStringLiteral("github.com") ||
        !descriptor.archiveUrl.path().startsWith(QStringLiteral("/sf1976/ZelyraChess/releases/download/v%1/").arg(descriptor.version)) ||
        !QRegularExpression(QStringLiteral("^[0-9]+\\.[0-9]+\\.[0-9]+$")).match(descriptor.version).hasMatch() ||
        descriptor.archiveBytes == 0 || descriptor.archiveBytes >= kMaximumArchiveBytes ||
        !validHash(descriptor.archiveSha256) || descriptor.uncompressedBytes == 0 ||
        descriptor.uncompressedBytes > kMaximumUncompressedBytes) {
        result.error = QObject::tr("The optional tablebase package descriptor contains invalid download limits."); return result;
    }
    const auto manifestDocument = QJsonDocument::fromJson(sourceManifestJson, &parseError);
    if (parseError.error != QJsonParseError::NoError || !manifestDocument.isObject()) {
        result.error = QObject::tr("The optional tablebase source manifest is not valid JSON."); return result;
    }
    const auto manifest = manifestDocument.object();
    const auto expectedManifestHash = object.value(QStringLiteral("sourceManifestSha256")).toString().toLatin1().toLower();
    const auto actualManifestHash = QCryptographicHash::hash(sourceManifestJson, QCryptographicHash::Sha256).toHex();
    if (!validHash(expectedManifestHash) || expectedManifestHash != actualManifestHash) {
        result.error = QObject::tr("The optional tablebase source manifest failed its pinned SHA-256 check."); return result;
    }
    if (manifest.value(QStringLiteral("format")).toString() != QStringLiteral("zelyrachess-syzygy-5piece-source-v1") ||
        !manifest.value(QStringLiteral("files")).isArray()) {
        result.error = QObject::tr("The optional tablebase source manifest has an unsupported format."); return result;
    }
    quint64 total = 0;
    std::set<QString> names;
    for (const auto& value : manifest.value(QStringLiteral("files")).toArray()) {
        if (!value.isObject()) { result.error = QObject::tr("The tablebase source manifest contains an invalid entry."); return result; }
        const auto entry = value.toObject();
        File file{entry.value(QStringLiteral("path")).toString(),
                  static_cast<quint64>(entry.value(QStringLiteral("bytes")).toInteger()),
                  entry.value(QStringLiteral("sha256")).toString().toLatin1().toLower()};
        if (!safeFileName(file.path) || file.bytes == 0 || !validHash(file.sha256) || names.contains(file.path)) {
            result.error = QObject::tr("The tablebase source manifest contains an unsafe or duplicate file entry."); return result;
        }
        names.insert(file.path);
        if (total > kMaximumUncompressedBytes - file.bytes) { result.error = QObject::tr("The tablebase source manifest exceeds the extraction limit."); return result; }
        total += file.bytes;
        descriptor.files.push_back(std::move(file));
    }
    std::sort(descriptor.files.begin(), descriptor.files.end(), [](const File& first, const File& second) { return first.path < second.path; });
    if (descriptor.files.empty() || descriptor.files.size() != static_cast<std::size_t>(object.value(QStringLiteral("fileCount")).toInteger()) ||
        total != descriptor.uncompressedBytes) {
        result.error = QObject::tr("The tablebase package descriptor and source manifest do not agree."); return result;
    }
    result.descriptor = std::move(descriptor);
    return result;
}

Result verifyAndInstallArchive(const Descriptor& descriptor, const QString& archivePath,
                               const QString& installRoot, Cancelled cancelled, ProgressHandler progress) {
    Result result;
    if (installRoot.isEmpty()) { result.error = QObject::tr("The local tablebase installation path is empty."); return result; }
    if (cancelled && cancelled()) { result.error = QObject::tr("Package operation canceled."); return result; }
    const QFileInfo archiveInfo(archivePath);
    if (!archiveInfo.isFile() || archiveInfo.isSymLink() || static_cast<quint64>(archiveInfo.size()) != descriptor.archiveBytes) {
        result.error = QObject::tr("The downloaded tablebase package is missing or has an invalid size."); return result;
    }
    QString hashError;
    const auto archiveHash = hashFile(archivePath, &hashError, cancelled, progress, Phase::Verifying);
    if (!hashError.isEmpty()) { result.error = hashError; return result; }
    if (archiveHash != descriptor.archiveSha256) { result.error = QObject::tr("The downloaded tablebase package failed SHA-256 verification."); return result; }
    if (!QDir().mkpath(installRoot)) { result.error = QObject::tr("Could not create the local tablebase directory."); return result; }
    QTemporaryDir staging(QDir(installRoot).filePath(QStringLiteral(".syzygy-5-install-XXXXXX")));
    if (!staging.isValid()) { result.error = QObject::tr("Could not create a temporary tablebase installation directory."); return result; }
    staging.setAutoRemove(false);
    struct ZipCloser { void operator()(zip_t* zip) const { if (zip) zip_close(zip); } };
    int zipError = 0;
    std::unique_ptr<zip_t, ZipCloser> archive(zip_open(QFile::encodeName(archivePath).constData(), ZIP_RDONLY, &zipError));
    if (!archive) { QDir(staging.path()).removeRecursively(); result.error = QObject::tr("The downloaded tablebase archive is not a valid ZIP file."); return result; }
    const auto entryCount = zip_get_num_entries(archive.get(), 0);
    if (entryCount < 0 || static_cast<std::size_t>(entryCount) != descriptor.files.size()) {
        QDir(staging.path()).removeRecursively(); result.error = QObject::tr("The tablebase archive contains an unexpected number of files."); return result;
    }
    quint64 completed = 0;
    std::set<QString> extractedNames;
    for (zip_int64_t index = 0; index < entryCount; ++index) {
        if (cancelled && cancelled()) { QDir(staging.path()).removeRecursively(); result.error = QObject::tr("Package operation canceled."); return result; }
        zip_stat_t stat{};
        if (zip_stat_index(archive.get(), static_cast<zip_uint64_t>(index), ZIP_FL_ENC_GUESS, &stat) != 0 ||
            !stat.name || !safeFileName(QString::fromUtf8(stat.name))) {
            QDir(staging.path()).removeRecursively(); result.error = QObject::tr("The tablebase archive contains an unsafe path."); return result;
        }
        const auto name = QString::fromUtf8(stat.name);
        if (extractedNames.contains(name)) {
            QDir(staging.path()).removeRecursively(); result.error = QObject::tr("The tablebase archive contains a duplicate filename."); return result;
        }
        const auto expected = std::lower_bound(descriptor.files.begin(), descriptor.files.end(), name,
            [](const File& file, const QString& key) { return file.path < key; });
        if (expected == descriptor.files.end() || expected->path != name || stat.size != expected->bytes) {
            QDir(staging.path()).removeRecursively(); result.error = QObject::tr("The tablebase archive entry does not match its signed file manifest."); return result;
        }
        std::unique_ptr<zip_file_t, decltype(&zip_fclose)> input(zip_fopen_index(archive.get(), static_cast<zip_uint64_t>(index), ZIP_FL_UNCHANGED), &zip_fclose);
        if (!input) { QDir(staging.path()).removeRecursively(); result.error = QObject::tr("Could not read a tablebase archive entry."); return result; }
        QSaveFile output(QDir(staging.path()).filePath(name));
        output.setDirectWriteFallback(false);
        if (!output.open(QIODevice::WriteOnly)) { QDir(staging.path()).removeRecursively(); result.error = QObject::tr("Could not extract a tablebase file: %1").arg(output.errorString()); return result; }
        QCryptographicHash hash(QCryptographicHash::Sha256);
        quint64 written = 0;
        char buffer[1024 * 1024];
        while (true) {
            if (cancelled && cancelled()) { output.cancelWriting(); QDir(staging.path()).removeRecursively(); result.error = QObject::tr("Package operation canceled."); return result; }
            const auto count = zip_fread(input.get(), buffer, sizeof(buffer));
            if (count < 0) { output.cancelWriting(); QDir(staging.path()).removeRecursively(); result.error = QObject::tr("A tablebase archive entry is damaged."); return result; }
            if (count == 0) break;
            if (written + static_cast<quint64>(count) > expected->bytes || output.write(buffer, count) != count) {
                output.cancelWriting(); QDir(staging.path()).removeRecursively(); result.error = QObject::tr("A tablebase archive entry exceeds its declared size."); return result;
            }
            hash.addData(QByteArrayView(buffer, static_cast<qsizetype>(count)));
            written += static_cast<quint64>(count);
            if (progress) progress({Phase::Installing, completed + written, descriptor.uncompressedBytes});
        }
        if (written != expected->bytes || hash.result().toHex() != expected->sha256 || !output.commit()) {
            QDir(staging.path()).removeRecursively(); result.error = QObject::tr("A tablebase file failed its size or SHA-256 verification."); return result;
        }
        extractedNames.insert(name);
        completed += written;
    }
    if (extractedNames.size() != descriptor.files.size()) {
        QDir(staging.path()).removeRecursively(); result.error = QObject::tr("The tablebase archive is missing a pinned file."); return result;
    }
    if (cancelled && cancelled()) { QDir(staging.path()).removeRecursively(); result.error = QObject::tr("Package operation canceled."); return result; }
    const auto destination = QDir(installRoot).filePath(QStringLiteral("syzygy-5-v%1").arg(descriptor.version));
    const auto backup = destination + QStringLiteral(".previous");
    if (QFileInfo::exists(backup)) QDir(backup).removeRecursively();
    const bool hadExisting = QFileInfo::exists(destination);
    if (hadExisting && !QDir().rename(destination, backup)) {
        QDir(staging.path()).removeRecursively(); result.error = QObject::tr("Could not move the previous tablebase package aside."); return result;
    }
    if (!QDir().rename(staging.path(), destination)) {
        if (hadExisting) QDir().rename(backup, destination);
        QDir(staging.path()).removeRecursively(); result.error = QObject::tr("Could not activate the verified tablebase package."); return result;
    }
    staging.setAutoRemove(false);
    if (hadExisting) QDir(backup).removeRecursively();
    result.installedPath = destination;
    return result;
}

Result downloadAndInstall(const Descriptor& descriptor, const QString& cacheDirectory,
                          const QString& installRoot, Cancelled cancelled, ProgressHandler progress) {
    const auto archivePath = QDir(cacheDirectory).filePath(QStringLiteral("syzygy-5-%1.zip.part").arg(descriptor.version));
    auto downloaded = downloadArchive(descriptor, cacheDirectory, archivePath, cancelled, progress);
    if (!downloaded) return downloaded;
    return verifyAndInstallArchive(descriptor, downloaded.installedPath, installRoot, cancelled, progress);
}

bool removeInstalledPackage(const QString& installRoot, QString* error) {
    const QDir root(installRoot);
    const auto entries = root.entryList({QStringLiteral("syzygy-5-v*")}, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const auto& entry : entries) {
        const QFileInfo info(root.filePath(entry));
        if (info.isSymLink() || !QDir(info.absoluteFilePath()).removeRecursively()) {
            if (error) *error = QObject::tr("Could not remove the optional Syzygy package directory.");
            return false;
        }
    }
    return true;
}

bool isInstalled(const QString& installRoot) {
    const QDir root(installRoot);
    const auto entries = root.entryList({QStringLiteral("syzygy-5-v*")}, QDir::Dirs | QDir::NoDotAndDotDot);
    return !entries.isEmpty();
}

} // namespace zelyrachess::tablebase::package
