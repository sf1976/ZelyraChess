#include "packages/package_download.h"

#include <QCryptographicHash>
#include <QEventLoop>
#include <QFileInfo>
#include <QLockFile>
#include <QStorageInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QTimer>

#include <algorithm>
#include <filesystem>
#include <limits>
#include <utility>

namespace zelyrachess::packages {
namespace {

constexpr int kMaximumRedirects = 5;

bool safeHttpsUrl(const QUrl& url) {
    return url.isValid() && url.scheme() == QStringLiteral("https") && !url.host().isEmpty() &&
        url.userInfo().isEmpty() && !url.hasFragment();
}

QNetworkRequest requestFor(const QUrl& url) {
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(30000);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ZelyraChess/0.6.5"));
    return request;
}

} // namespace

HttpsDocumentResult fetchHttpsDocument(const QUrl& initialUrl, qsizetype maximumBytes,
                                       DownloadCancelled cancelled, bool allowRedirects) {
    HttpsDocumentResult result;
    if (!safeHttpsUrl(initialUrl)) {
        result.error = QStringLiteral("catalog URL must use HTTPS and may not include credentials or a fragment");
        return result;
    }
    QNetworkAccessManager manager;
    QUrl url = initialUrl;
    QByteArray body;
    for (int redirect = 0; redirect <= kMaximumRedirects; ++redirect) {
        if (cancelled && cancelled()) { result.error = QStringLiteral("catalog request canceled"); return result; }
        auto* reply = manager.get(requestFor(url));
        reply->setReadBufferSize(256 * 1024);
        QEventLoop loop;
        QTimer cancelPoll;
        cancelPoll.setInterval(50);
        QObject::connect(&cancelPoll, &QTimer::timeout, &loop, [&] {
            if (cancelled && cancelled() && reply->isRunning()) reply->abort();
        });
        QObject::connect(reply, &QNetworkReply::readyRead, &loop, [&] {
            const auto part = reply->readAll();
            if (body.size() + part.size() > maximumBytes) reply->abort();
            else body.append(part);
        });
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        cancelPoll.start();
        if (reply->isRunning()) loop.exec();
        cancelPoll.stop();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const auto networkError = reply->error() == QNetworkReply::NoError ? QString() : reply->errorString();
        const auto responseBody = reply->isOpen() ? reply->readAll() : QByteArray{};
        if (!responseBody.isEmpty()) {
            if (body.size() + responseBody.size() > maximumBytes) {
                reply->deleteLater(); result.error = QStringLiteral("package catalog exceeds the document size limit"); return result;
            }
            body.append(responseBody);
        }
        reply->deleteLater();
        if (cancelled && cancelled()) { result.error = QStringLiteral("catalog request canceled"); return result; }
        if (redirectTarget.isValid()) {
            if (!allowRedirects) { result.error = QStringLiteral("redirects are disabled for this catalog"); return result; }
            if (redirect == kMaximumRedirects) { result.error = QStringLiteral("too many catalog redirects"); return result; }
            const auto target = url.resolved(redirectTarget.toUrl());
            if (!safeHttpsUrl(target)) { result.error = QStringLiteral("catalog redirect must remain on HTTPS"); return result; }
            url = target; body.clear(); continue;
        }
        if (status < 200 || status >= 300 || !networkError.isEmpty()) {
            result.error = QStringLiteral("catalog request failed: ") + networkError; return result;
        }
        result.body = std::move(body);
        return result;
    }
    result.error = QStringLiteral("catalog request failed");
    return result;
}

CatalogFetchResult fetchPackageCatalog(const QUrl& initialUrl, const CatalogLimits& limits,
                                       DownloadCancelled cancelled, bool allowRedirects) {
    const bool official = initialUrl == officialPackageCatalogUrl();
    auto document = fetchHttpsDocument(initialUrl, limits.maximumDocumentBytes, cancelled, allowRedirects && !official);
    if (!document.error.isEmpty()) return {std::nullopt, document.error};
    if (!official) {
        auto parsed = parsePackageCatalog(document.body, limits);
        return {std::move(parsed.catalog), std::move(parsed.error)};
    }
    const auto signature = fetchHttpsDocument(initialUrl.resolved(QUrl(QStringLiteral("catalog.sig"))),
                                              128, std::move(cancelled), false);
    if (!signature.error.isEmpty()) return {std::nullopt, signature.error};
    auto verified = parseOfficialPackageCatalog(document.body, signature.body, limits);
    return {std::move(verified.catalog), std::move(verified.error)};
}

PackageDownloadResult downloadCatalogPackage(const CatalogPackage& package, const QString& destination,
                                             DownloadCancelled cancelled, DownloadProgressHandler progress,
                                             PackageDownloadOptions options) {
    const auto fail = [](const QString& error) -> PackageDownloadResult { return {{}, error}; };
    const auto expectedHash = package.archiveSha256.toLower();
    if (!safeHttpsUrl(package.archiveUrl) || package.archiveSize == 0 ||
        package.archiveSize > static_cast<quint64>(std::numeric_limits<qint64>::max()) ||
        expectedHash.size() != 64 || QByteArray::fromHex(expectedHash).toHex() != expectedHash)
        return fail(QStringLiteral("catalog package download metadata is invalid"));

    const QFileInfo target(destination);
    if (cancelled && cancelled()) return fail(QStringLiteral("package download canceled"));
    QLockFile lock(target.absoluteFilePath() + QStringLiteral(".lock"));
    QSaveFile atomic(target.absoluteFilePath());
    QFile partial(target.absoluteFilePath() + QLatin1Char('.') + QString::fromLatin1(expectedHash) + QStringLiteral(".part"));
    QFileDevice& file = options.resume ? static_cast<QFileDevice&>(partial) : static_cast<QFileDevice&>(atomic);
    if (options.resume) {
        lock.setStaleLockTime(0);
        if (!lock.tryLock(0)) return fail(QStringLiteral("this package is already being downloaded"));
        if (QFileInfo(partial).isSymLink() || !partial.open(QIODevice::ReadWrite,
                QFileDevice::ReadOwner | QFileDevice::WriteOwner))
            return fail(QStringLiteral("could not open the partial package download: ") + partial.errorString());
        if (static_cast<quint64>(partial.size()) > package.archiveSize && !partial.resize(0))
            return fail(QStringLiteral("could not reset the partial package download"));
    } else {
        atomic.setDirectWriteFallback(false);
        if (!atomic.open(QIODevice::WriteOnly))
            return fail(QStringLiteral("could not create temporary package download: ") + atomic.errorString());
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    quint64 received = 0;
    while (options.resume && !partial.atEnd()) {
        if (cancelled && cancelled()) return fail(QStringLiteral("package download canceled"));
        const auto bytes = partial.read(256 * 1024);
        if (bytes.isEmpty()) return fail(QStringLiteral("could not read the partial package download"));
        hash.addData(bytes);
        received += static_cast<quint64>(bytes.size());
    }
    const auto hasSpaceFor = [&target](quint64 bytes) {
        const QStorageInfo storage(target.absolutePath());
        return storage.isReady() && storage.bytesAvailable() >= 0 &&
            static_cast<quint64>(storage.bytesAvailable()) >= bytes;
    };
    if (!hasSpaceFor(package.archiveSize - received))
        return fail(QStringLiteral("there is not enough free space for this package"));
    if (progress) progress({received, package.archiveSize});

    QNetworkAccessManager manager;
    QUrl url = package.archiveUrl;
    int redirects = 0;
    int retries = 0;
    while (received < package.archiveSize) {
        if (cancelled && cancelled()) return fail(QStringLiteral("package download canceled"));
        auto request = requestFor(url);
        request.setRawHeader("Accept-Encoding", "identity");
        const auto offset = received;
        const auto rangeEnd = options.rangeChunkBytes == 0 ? package.archiveSize - 1
            : offset + std::min(options.rangeChunkBytes, package.archiveSize - offset) - 1;
        if (offset > 0 || options.rangeChunkBytes > 0) {
            auto range = "bytes=" + QByteArray::number(offset) + '-';
            if (options.rangeChunkBytes > 0) range += QByteArray::number(rangeEnd);
            request.setRawHeader("Range", range);
        }
        auto* reply = manager.get(request);
        reply->setReadBufferSize(256 * 1024);
        QEventLoop loop;
        QTimer cancelPoll;
        cancelPoll.setInterval(50);
        QObject::connect(&cancelPoll, &QTimer::timeout, &loop, [&] {
            if (cancelled && cancelled() && reply->isRunning()) reply->abort();
        });

        QString transferError;
        bool checkedRange = false;
        quint64 responseEnd = rangeEnd;
        const auto consume = [&] {
            const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (!reply->isOpen() || !transferError.isEmpty()) return;
            const auto bytes = reply->readAll();
            if (status != 200 && status != 206) return;
            if (!checkedRange) {
                checkedRange = true;
                if (status == 206) {
                    const auto range = "bytes " + QByteArray::number(offset) + '-' +
                        QByteArray::number(rangeEnd) + '/' + QByteArray::number(package.archiveSize);
                    if ((offset == 0 && options.rangeChunkBytes == 0) || reply->rawHeader("Content-Range") != range)
                        transferError = QStringLiteral("package server sent an unexpected Content-Range");
                } else if (options.rangeChunkBytes > 0) {
                    transferError = QStringLiteral("package server ignored the requested byte range");
                } else if (offset > 0) {
                    responseEnd = package.archiveSize - 1;
                    if (!partial.resize(0) || !partial.seek(0))
                        transferError = QStringLiteral("could not restart the package download");
                    else if (!hasSpaceFor(package.archiveSize))
                        transferError = QStringLiteral("there is not enough free space to restart this package");
                    received = 0;
                    hash.reset();
                }
            }
            if (transferError.isEmpty() && static_cast<quint64>(bytes.size()) > responseEnd + 1 - received)
                transferError = QStringLiteral("download exceeded the catalog-declared size");
            if (transferError.isEmpty() && !bytes.isEmpty()) {
                if (file.write(bytes) != bytes.size()) {
                    transferError = QStringLiteral("could not write package download: ") + file.errorString();
                } else {
                    hash.addData(bytes);
                    received += static_cast<quint64>(bytes.size());
                    if (progress) progress({received, package.archiveSize});
                }
            }
            if (!transferError.isEmpty() && reply->isRunning()) reply->abort();
        };
        QObject::connect(reply, &QNetworkReply::readyRead, &loop, consume);
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        cancelPoll.start();
        if (reply->isRunning()) loop.exec();
        cancelPoll.stop();
        consume();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const auto networkError = reply->error() == QNetworkReply::NoError ? QString() : reply->errorString();
        reply->deleteLater();
        if (!transferError.isEmpty()) return fail(transferError);
        if (cancelled && cancelled()) return fail(QStringLiteral("package download canceled"));
        if (redirectTarget.isValid()) {
            if (!options.allowRedirects) return fail(QStringLiteral("redirects are disabled for this download"));
            if (redirects++ == kMaximumRedirects) return fail(QStringLiteral("too many package redirects"));
            const auto targetUrl = url.resolved(redirectTarget.toUrl());
            if (!safeHttpsUrl(targetUrl)) return fail(QStringLiteral("package redirect must remain on HTTPS"));
            url = targetUrl;
            continue;
        }
        const bool ok = (status == 200 || status == 206) && networkError.isEmpty() && received == responseEnd + 1;
        if (ok) {
            retries = 0;
            continue;
        }
        const bool retryable = status == 0 || status == 206 || (status >= 500 && status < 600);
        if (options.rangeChunkBytes > 0 && retryable && retries < 2) {
            QEventLoop delay;
            QTimer::singleShot(500 * ++retries, &delay, &QEventLoop::quit);
            delay.exec();
            continue;
        }
        if (status == 200 || status == 206) {
            if (networkError.isEmpty()) return fail(QStringLiteral("download size does not match the catalog"));
        }
        const auto statusText = status > 0 ? QStringLiteral("HTTP %1: ").arg(status) : QString{};
        return fail(QStringLiteral("package download failed: ") + statusText + networkError);
    }
    if (cancelled && cancelled()) return fail(QStringLiteral("package download canceled"));
    if (received != package.archiveSize) return fail(QStringLiteral("download size does not match the catalog"));
    if (hash.result().toHex() != expectedHash) {
        if (options.resume) partial.remove();
        return fail(QStringLiteral("download SHA-256 does not match the catalog"));
    }
    if (options.resume) {
        if (!partial.flush()) return fail(QStringLiteral("could not flush the package download"));
        partial.close();
        std::error_code error;
        std::filesystem::rename(QFile::encodeName(partial.fileName()).constData(),
                                QFile::encodeName(target.absoluteFilePath()).constData(), error);
        if (error) return fail(QStringLiteral("could not commit package download: ") + QString::fromStdString(error.message()));
    } else if (!atomic.commit()) {
        return fail(QStringLiteral("could not commit package download: ") + atomic.errorString());
    }
    return {target.absoluteFilePath(), {}};
}

} // namespace zelyrachess::packages
