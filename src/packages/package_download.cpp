#include "packages/package_download.h"

#include <QCryptographicHash>
#include <QEventLoop>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QTimer>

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

CatalogFetchResult fetchPackageCatalog(const QUrl& initialUrl, const CatalogLimits& limits,
                                       DownloadCancelled cancelled) {
    CatalogFetchResult result;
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
        QEventLoop loop;
        QTimer cancelPoll;
        cancelPoll.setInterval(50);
        QObject::connect(&cancelPoll, &QTimer::timeout, &loop, [&] {
            if (cancelled && cancelled() && reply->isRunning()) reply->abort();
        });
        QObject::connect(reply, &QNetworkReply::readyRead, &loop, [&] {
            const auto part = reply->readAll();
            if (body.size() + part.size() > limits.maximumDocumentBytes) reply->abort();
            else body.append(part);
        });
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        cancelPoll.start();
        if (reply->isRunning()) loop.exec();
        cancelPoll.stop();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const auto networkError = reply->error() == QNetworkReply::NoError ? QString() : reply->errorString();
        const auto responseBody = reply->readAll();
        if (!responseBody.isEmpty()) {
            if (body.size() + responseBody.size() > limits.maximumDocumentBytes) {
                reply->deleteLater(); result.error = QStringLiteral("package catalog exceeds the document size limit"); return result;
            }
            body.append(responseBody);
        }
        reply->deleteLater();
        if (cancelled && cancelled()) { result.error = QStringLiteral("catalog request canceled"); return result; }
        if (redirectTarget.isValid()) {
            if (redirect == kMaximumRedirects) { result.error = QStringLiteral("too many catalog redirects"); return result; }
            const auto target = url.resolved(redirectTarget.toUrl());
            if (!safeHttpsUrl(target)) { result.error = QStringLiteral("catalog redirect must remain on HTTPS"); return result; }
            url = target; body.clear(); continue;
        }
        if (status < 200 || status >= 300 || !networkError.isEmpty()) {
            result.error = QStringLiteral("catalog request failed: ") + networkError; return result;
        }
        const auto parsed = parsePackageCatalog(body, limits);
        if (!parsed) { result.error = parsed.error; return result; }
        result.catalog = *parsed.catalog;
        return result;
    }
    result.error = QStringLiteral("catalog request failed");
    return result;
}

PackageDownloadResult downloadCatalogPackage(const CatalogPackage& package, const QString& destination,
                                              DownloadCancelled cancelled,
                                              DownloadProgressHandler progress) {
    PackageDownloadResult result;
    if (!safeHttpsUrl(package.archiveUrl) || package.archiveSize == 0 || package.archiveSha256.size() != 64) {
        result.error = QStringLiteral("catalog package download metadata is invalid");
        return result;
    }
    QSaveFile file(destination);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        result.error = QStringLiteral("could not create temporary package download: ") + file.errorString();
        return result;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    QNetworkAccessManager manager;
    QUrl url = package.archiveUrl;
    quint64 received = 0;
    for (int redirect = 0; redirect <= kMaximumRedirects; ++redirect) {
        if (cancelled && cancelled()) { file.cancelWriting(); result.error = QStringLiteral("package download canceled"); return result; }
        auto* reply = manager.get(requestFor(url));
        QEventLoop loop;
        QTimer cancelPoll;
        cancelPoll.setInterval(50);
        QObject::connect(&cancelPoll, &QTimer::timeout, &loop, [&] {
            if (cancelled && cancelled() && reply->isRunning()) reply->abort();
        });
        bool writeFailed = false;
        QString writeError;
        QObject::connect(reply, &QNetworkReply::readyRead, &loop, [&] {
            const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto bytes = reply->readAll();
            if (status >= 300 && status < 400) return;
            if (bytes.size() > 0 && (static_cast<quint64>(bytes.size()) > package.archiveSize - received)) {
                writeFailed = true; writeError = QStringLiteral("download exceeded the catalog-declared size"); reply->abort(); return;
            }
            if (!bytes.isEmpty()) {
                if (file.write(bytes) != bytes.size()) {
                    writeFailed = true; writeError = QStringLiteral("could not write package download: ") + file.errorString(); reply->abort(); return;
                }
                hash.addData(bytes);
                received += static_cast<quint64>(bytes.size());
                if (progress) progress({received, package.archiveSize});
            }
        });
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        cancelPoll.start();
        if (reply->isRunning()) loop.exec();
        cancelPoll.stop();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const auto networkError = reply->error() == QNetworkReply::NoError ? QString() : reply->errorString();
        const auto trailing = reply->readAll();
        if (!trailing.isEmpty() && !(status >= 300 && status < 400) && !writeFailed) {
            if (static_cast<quint64>(trailing.size()) > package.archiveSize - received || file.write(trailing) != trailing.size()) {
                writeFailed = true; writeError = QStringLiteral("package download exceeded its declared size or could not be written");
            } else {
                hash.addData(trailing); received += static_cast<quint64>(trailing.size());
                if (progress) progress({received, package.archiveSize});
            }
        }
        reply->deleteLater();
        if (cancelled && cancelled()) { file.cancelWriting(); result.error = QStringLiteral("package download canceled"); return result; }
        if (writeFailed) { file.cancelWriting(); result.error = writeError; return result; }
        if (redirectTarget.isValid()) {
            if (redirect == kMaximumRedirects) { file.cancelWriting(); result.error = QStringLiteral("too many package redirects"); return result; }
            const auto target = url.resolved(redirectTarget.toUrl());
            if (!safeHttpsUrl(target)) { file.cancelWriting(); result.error = QStringLiteral("package redirect must remain on HTTPS"); return result; }
            url = target; continue;
        }
        if (status < 200 || status >= 300 || !networkError.isEmpty()) {
            file.cancelWriting(); result.error = QStringLiteral("package download failed: ") + networkError; return result;
        }
        if (received != package.archiveSize || hash.result().toHex() != package.archiveSha256.toLower()) {
            file.cancelWriting(); result.error = QStringLiteral("download size or SHA-256 does not match the catalog"); return result;
        }
        if (!file.commit()) { result.error = QStringLiteral("could not commit package download: ") + file.errorString(); return result; }
        result.savedPath = QFileInfo(destination).absoluteFilePath();
        return result;
    }
    file.cancelWriting();
    result.error = QStringLiteral("package download failed");
    return result;
}

} // namespace zelyrachess::packages
