#include "packages/package_download.h"
#include "packages/library_catalog.h"
#include "packages/package_store.h"
#include "packages/package_trust_store.h"

#include <QCryptographicHash>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QProcess>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslKey>
#include <QSslSocket>
#include <QStorageInfo>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

using namespace zelyrachess::packages;

namespace {

QByteArray readFile(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

class PackageTestServer final : public QTcpServer {
public:
    QSslCertificate certificate;
    QSslKey privateKey;
    const QByteArray archive = QByteArray(65536, 'a') + QByteArray(65536, 'b');
    bool interrupt = false;
    bool ignoreRange = false;
    bool wrongRange = false;
    bool failNextRange = false;
    int transientFailures = 0;
    quint64 lastOffset = 0;

    QUrl url(const QString& path) const {
        return QUrl(QStringLiteral("https://127.0.0.1:%1/%2").arg(serverPort()).arg(path));
    }

    CatalogPackage entry() const {
        CatalogPackage package;
        package.archiveSize = static_cast<quint64>(archive.size());
        package.archiveSha256 = QCryptographicHash::hash(archive, QCryptographicHash::Sha256).toHex();
        package.archiveUrl = url(QStringLiteral("games.zcp"));
        return package;
    }

protected:
    void incomingConnection(qintptr descriptor) override {
        auto* socket = new QSslSocket(this);
        if (!socket->setSocketDescriptor(descriptor)) {
            socket->deleteLater();
            return;
        }
        socket->setLocalCertificate(certificate);
        socket->setPrivateKey(privateKey);
        connect(socket, &QSslSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QSslSocket::readyRead, this, [this, socket, request = QByteArray{}]() mutable {
            request += socket->readAll();
            if (!request.endsWith("\r\n\r\n")) return;
            if (request.startsWith("GET /catalog.json ")) {
                const auto package = entry();
                const QJsonObject item{{"id", "test-games"}, {"version", "1.0.0"}, {"title", "Test games"},
                    {"description", "Transfer fixture"}, {"publisher", "Tests"}, {"keyId", "test"},
                    {"archiveUrl", package.archiveUrl.toString()},
                    {"archiveSha256", QString::fromLatin1(package.archiveSha256)},
                    {"archiveSize", static_cast<qint64>(package.archiveSize)}, {"licenseSpdx", "CC0-1.0"}, {"gameCount", 1}};
                const auto body = QJsonDocument(QJsonObject{{"format", "zelyrachess-package-catalog"},
                    {"schemaVersion", 1}, {"catalogId", "test-catalog"}, {"name", "Tests"},
                    {"packages", QJsonArray{item}}}).toJson(QJsonDocument::Compact);
                respond(*socket, body.size(), body);
                return;
            }
            lastOffset = 0;
            qsizetype lastByte = archive.size() - 1;
            bool ranged = false;
            for (const auto& line : request.split('\n')) {
                if (!line.toLower().startsWith("range: bytes=")) continue;
                const auto dash = line.indexOf('-', 13);
                lastOffset = line.mid(13, dash - 13).toULongLong();
                const auto end = line.mid(dash + 1).trimmed();
                if (!end.isEmpty()) lastByte = end.toLongLong();
                ranged = true;
            }
            if (ranged && failNextRange) {
                failNextRange = false;
                ++transientFailures;
                socket->write("HTTP/1.1 500 Internal Server Error\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                socket->disconnectFromHost();
                return;
            }
            if (!ranged || ignoreRange) {
                respond(*socket, archive.size(), interrupt ? archive.first(archive.size() / 2) : archive, {}, interrupt);
                return;
            }
            const auto body = archive.sliced(static_cast<qsizetype>(lastOffset), lastByte + 1 - static_cast<qsizetype>(lastOffset));
            const auto from = wrongRange ? lastOffset - 1 : lastOffset;
            const auto range = "bytes " + QByteArray::number(from) + '-' +
                QByteArray::number(lastByte) + '/' + QByteArray::number(archive.size());
            respond(*socket, body.size(), body, range);
        });
        socket->startServerEncryption();
    }

private:
    static void respond(QSslSocket& socket, qsizetype length, const QByteArray& body,
                        const QByteArray& range = {}, bool keepOpen = false) {
        QByteArray headers = range.isEmpty() ? "HTTP/1.1 200 OK\r\n"
            : "HTTP/1.1 206 Partial Content\r\nContent-Range: " + range + "\r\n";
        headers += "Content-Length: " + QByteArray::number(length) + "\r\nConnection: close\r\n\r\n";
        socket.write(headers + body);
        if (!keepOpen) socket.disconnectFromHost();
    }
};

class LocalTlsDefaults final {
public:
    explicit LocalTlsDefaults(const QSslCertificate& certificate) {
        auto config = oldConfig_;
        config.addCaCertificate(certificate);
        QSslConfiguration::setDefaultConfiguration(config);
        QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    }
    ~LocalTlsDefaults() {
        QSslConfiguration::setDefaultConfiguration(oldConfig_);
        QNetworkProxy::setApplicationProxy(oldProxy_);
    }
private:
    QSslConfiguration oldConfig_ = QSslConfiguration::defaultConfiguration();
    QNetworkProxy oldProxy_ = QNetworkProxy::applicationProxy();
};

} // namespace

class PackageDownloadTests final : public QObject {
    Q_OBJECT
private slots:
    void validatesLibraryCatalogAndKeepsLargeFileSizes() {
        const QByteArray document =
            "{\"format\":\"zelyrachess-library\",\"schemaVersion\":1,"
            "\"datasets\":[{\"id\":\"public-games\",\"title\":\"Public games\","
            "\"description\":\"Original PGN.\",\"license\":\"CC0-1.0\","
            "\"licenseUrl\":\"https://creativecommons.org/publicdomain/zero/1.0/\","
            "\"source\":\"https://database.lichess.org/\",\"kind\":\"pgn\","
            "\"files\":[{\"name\":\"games.pgn\",\"size\":4562529547,"
            "\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\"}]}]}";
        const auto catalog = parseLibraryCatalog(document);
        QVERIFY(catalog.has_value());
        QCOMPARE(catalog->size(), 1u);
        QCOMPARE(catalog->front().size, 4562529547ULL);
        QCOMPARE(libraryCategory(catalog->front().kind), QStringLiteral("games"));

        auto wrongKind = document;
        wrongKind.replace("\"kind\":\"pgn\"", "\"kind\":\"book\"");
        QVERIFY(!parseLibraryCatalog(wrongKind));
        auto wrongSize = document;
        wrongSize.replace("4562529547", "0");
        QVERIFY(!parseLibraryCatalog(wrongSize));
        auto invalidLicense = document;
        invalidLicense.replace("CC0-1.0", "unknown");
        QVERIFY(!parseLibraryCatalog(invalidLicense));
    }

    void catalogFetchRejectsInsecureUrlBeforeNetwork() {
        const auto result = fetchPackageCatalog(QUrl(QStringLiteral("http://example.org/catalog.json")));
        QVERIFY(!result);
        QVERIFY(result.error.contains(QStringLiteral("HTTPS")));
    }
    void downloadedLibraryDatasetIsRecheckedBeforeReuse() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QDir root(directory.path());
        const QByteArray original("1. e4 *\n");
        const auto hash = QCryptographicHash::hash(original, QCryptographicHash::Sha256).toHex();
        const LibraryDataset dataset{QStringLiteral("test-pgn"), QStringLiteral("Test games"),
            QStringLiteral("Single game fixture"), QStringLiteral("CC0-1.0"),
            QUrl(QStringLiteral("https://database.lichess.org/")), QUrl(QStringLiteral("https://database.lichess.org/")),
            LibraryKind::Pgn, {{QStringLiteral("test.pgn"), static_cast<quint64>(original.size()), hash}},
            static_cast<quint64>(original.size())};
        QVERIFY(root.mkpath(QStringLiteral("games/test-pgn")));
        QFile local(root.filePath(QStringLiteral("games/test-pgn/test.pgn")));
        QVERIFY(local.open(QIODevice::WriteOnly));
        QCOMPARE(local.write(original), original.size());
        local.close();
        QCOMPARE(installedLibraryPath(root, dataset), local.fileName());
        QVERIFY(local.open(QIODevice::WriteOnly));
        QCOMPARE(local.write("1. d4 *\n"), original.size());
        local.close();
        QVERIFY(installedLibraryPath(root, dataset).isEmpty());
        const auto installed = installLibraryDataset(root, dataset);
        QVERIFY(!installed.has_value());
        QCOMPARE(readFile(local.fileName()), QByteArray("1. d4 *\n"));
    }
    void downloadRejectsInvalidMetadataWithoutCreatingFile() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        CatalogPackage package;
        package.archiveUrl = QUrl(QStringLiteral("https://user@example.org/file.zcp"));
        package.archiveSize = 10;
        package.archiveSha256 = QByteArray(64, '0');
        const auto destination = directory.filePath(QStringLiteral("download.zcp"));
        const auto result = downloadCatalogPackage(package, destination);
        QVERIFY(!result);
        QVERIFY(result.error.contains(QStringLiteral("metadata")));
        QVERIFY(!QFileInfo::exists(destination));
    }
    void downloadRejectsHttpPackageUrl() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        CatalogPackage package;
        package.archiveUrl = QUrl(QStringLiteral("http://example.org/file.zcp"));
        package.archiveSize = 10;
        package.archiveSha256 = QByteArray(64, '0');
        const auto result = downloadCatalogPackage(package, directory.filePath(QStringLiteral("download.zcp")));
        QVERIFY(!result);
        QVERIFY(result.error.contains(QStringLiteral("metadata")));
    }

    void rejectsInsufficientSpaceBeforeNetwork() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto capacity = QStorageInfo(directory.path()).bytesTotal();
        QVERIFY(capacity > 0);
        CatalogPackage package;
        package.archiveSize = static_cast<quint64>(capacity) + 1;
        package.archiveUrl = QUrl(QStringLiteral("https://127.0.0.1:1/games.zcp"));
        package.archiveSha256 = QByteArray(64, '0');
        const auto destination = directory.filePath(QStringLiteral("download.zcp"));
        const auto result = downloadCatalogPackage(package, destination, {}, {}, {.resume = true});
        QVERIFY(!result);
        QVERIFY2(result.error.contains(QStringLiteral("free space")), qPrintable(result.error));
        QVERIFY(!QFileInfo::exists(destination));
    }

    void downloadsAndResumesOverVerifiedLocalHttps() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QProcess openssl;
        openssl.setWorkingDirectory(directory.path());
        openssl.start(QStringLiteral("openssl"),
            {"req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "1", "-subj", "/CN=127.0.0.1",
             "-addext", "subjectAltName=IP:127.0.0.1", "-keyout", "server.key", "-out", "server.pem"});
        QVERIFY(openssl.waitForFinished(5000));
        QCOMPARE(openssl.exitCode(), 0);
        PackageTestServer server;
        server.certificate = QSslCertificate(readFile(directory.filePath(QStringLiteral("server.pem"))));
        server.privateKey = QSslKey(readFile(directory.filePath(QStringLiteral("server.key"))),
                                    QSsl::Rsa, QSsl::Pem, QSsl::PrivateKey);
        QVERIFY(!server.certificate.isNull());
        QVERIFY(!server.privateKey.isNull());
        QVERIFY(server.listen(QHostAddress::LocalHost));
        const LocalTlsDefaults tls(server.certificate);
        const auto catalog = fetchPackageCatalog(server.url(QStringLiteral("catalog.json")));
        QVERIFY2(catalog, qPrintable(catalog.error));
        const auto package = catalog.catalog->packages.front();
        const auto target = directory.filePath(QStringLiteral("games.zcp"));
        const PackageDownloadOptions options{.resume = true};
        const auto stopHalfway = [&] {
            bool cancelled = false;
            server.interrupt = true;
            const auto result = downloadCatalogPackage(package, target, [&] { return cancelled; },
                [&](const auto& progress) { cancelled = progress.received >= package.archiveSize / 2; }, options);
            server.interrupt = false;
            return result;
        };
        const auto interrupted = stopHalfway();
        QVERIFY(!interrupted);
        QVERIFY2(interrupted.error.contains(QStringLiteral("canceled")), qPrintable(interrupted.error));
        QVERIFY(!QFileInfo::exists(target));

        server.wrongRange = true;
        const auto wrongRange = downloadCatalogPackage(package, target, {}, {}, options);
        QVERIFY(!wrongRange);
        QVERIFY(wrongRange.error.contains(QStringLiteral("Content-Range")));
        QVERIFY(!QFileInfo::exists(target));
        server.wrongRange = false;

        const auto resumed = downloadCatalogPackage(package, target, {}, {}, options);
        QVERIFY2(resumed, qPrintable(resumed.error));
        QCOMPARE(server.lastOffset, package.archiveSize / 2);
        QCOMPARE(readFile(target), server.archive);
        QVERIFY(QFile::remove(target));

        QVERIFY(!stopHalfway());
        server.ignoreRange = true;
        const auto restarted = downloadCatalogPackage(package, target, {}, {}, options);
        QVERIFY2(restarted, qPrintable(restarted.error));
        QCOMPARE(server.lastOffset, package.archiveSize / 2);
        QCOMPARE(readFile(target), server.archive);
        QVERIFY(QFile::remove(target));

        server.ignoreRange = false;
        constexpr quint64 chunkBytes = 32 * 1024;
        const PackageDownloadOptions bounded{.resume = true, .rangeChunkBytes = chunkBytes};
        bool cancelledRange = false;
        const auto firstChunk = downloadCatalogPackage(package, target, [&] { return cancelledRange; },
            [&](const auto& progress) { cancelledRange = progress.received >= chunkBytes; }, bounded);
        QVERIFY(!firstChunk);
        QVERIFY(!QFileInfo::exists(target));
        server.failNextRange = true;
        quint64 startingOffset = 0;
        const auto chunked = downloadCatalogPackage(package, target, {}, [&](const auto& progress) {
            if (startingOffset == 0) startingOffset = progress.received;
        }, bounded);
        QVERIFY2(chunked, qPrintable(chunked.error));
        QCOMPARE(startingOffset, chunkBytes);
        QCOMPARE(server.transientFailures, 1);
        QCOMPARE(server.lastOffset, package.archiveSize - chunkBytes);
        QCOMPARE(readFile(target), server.archive);
        QVERIFY(QFile::remove(target));

        auto wrongHash = package;
        wrongHash.archiveSha256 = QByteArray(64, '0');
        const auto corrupt = downloadCatalogPackage(wrongHash, target, {}, {}, options);
        QVERIFY(!corrupt);
        QVERIFY(corrupt.error.contains(QStringLiteral("SHA-256")));
        QVERIFY(!QFileInfo::exists(target));
        QVERIFY(QDir(directory.path()).entryList({QStringLiteral("*.part")}, QDir::Files).isEmpty());
    }

    void installsOfficialCatalogPackageOffline() {
        const auto stage = qEnvironmentVariable("ZELYRACHESS_PACKAGE_STAGE");
        const bool live = qEnvironmentVariableIsSet("ZELYRACHESS_TEST_LIVE_PACKAGE");
        if (stage.isEmpty() && !live) QSKIP("Set a local package stage or enable the separate live check.");
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto sourcesFile = QStringLiteral(ZELYRACHESS_SOURCE_DIR "/config/data-sources.json");
        const auto sources = parseDataSourceRegistry(readFile(sourcesFile));
        QVERIFY2(sources, qPrintable(sources.error));

        PackageCatalog catalog;
        if (live) {
            const auto result = fetchPackageCatalog(officialPackageCatalogUrl());
            QVERIFY2(result, qPrintable(result.error));
            catalog = *result.catalog;
        } else {
            const QDir staged(stage);
            const auto result = parseOfficialPackageCatalog(readFile(staged.filePath(QStringLiteral("catalog.json"))),
                readFile(staged.filePath(QStringLiteral("catalog.sig"))));
            QVERIFY2(result, qPrintable(result.error));
            catalog = *result.catalog;
        }
        QVERIFY(!catalog.packages.empty());
        for (const auto& package : catalog.packages) {
            const auto name = package.archiveUrl.fileName();
            const auto path = live ? directory.filePath(name) : QDir(stage).filePath(name);
            if (live) {
                const auto downloaded = downloadCatalogPackage(package, path, {}, {}, {.allowRedirects = false, .resume = true});
                QVERIFY2(downloaded, qPrintable(downloaded.error));
            } else {
                const auto bytes = readFile(path);
                QCOMPARE(static_cast<quint64>(bytes.size()), package.archiveSize);
                QCOMPARE(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex(), package.archiveSha256);
            }
            const auto archive = std::filesystem::path(path.toStdString());
            const auto root = std::filesystem::path(directory.path().toStdString());
            PackageInstallOptions options;
            options.catalogEntry = package;
            const auto catalogInstall = installPgnPackage(archive, officialPackageKeys(), sources, root / "catalog", options);
            QVERIFY2(catalogInstall, qPrintable(catalogInstall.error));
            const auto offlineInstall = installPgnPackage(archive, officialPackageKeys(), sources, root / "offline");
            QVERIFY2(offlineInstall, qPrintable(offlineInstall.error));
            for (const auto* report : {&catalogInstall, &offlineInstall}) {
                QCOMPARE(report->packages.size(), std::size_t(1));
                const auto& installed = report->packages.front();
                QCOMPARE(installed.sourceGameCount, package.gameCount);
                QCOMPARE(installed.storedGameCount, package.gameCount);
                QVERIFY(installed.active);
                QVERIFY(std::filesystem::is_regular_file(installed.databasePath));
            }
        }
    }
    void verifiesPublicLibraryAssets() {
        if (!qEnvironmentVariableIsSet("ZELYRACHESS_TEST_LIVE_PACKAGE"))
            QSKIP("Run the live catalog check separately.");
        const auto catalog = fetchLibraryCatalog();
        QVERIFY2(catalog.has_value(), catalog ? "" : qPrintable(catalog.error()));
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QDir root(directory.path());
        std::size_t smallAssets = 0;
        for (const auto& dataset : *catalog) {
            if (dataset.kind != LibraryKind::Book && dataset.kind != LibraryKind::Epd) continue;
            ++smallAssets;
            const auto cancelled = installLibraryDataset(root, dataset, [] { return true; });
            QVERIFY(!cancelled);
            QVERIFY(installedLibraryPath(root, dataset).isEmpty());
            const auto installed = installLibraryDataset(root, dataset);
            QVERIFY2(installed.has_value(), installed ? "" : qPrintable(installed.error()));
            QCOMPARE(installedLibraryPath(root, dataset), *installed);
            QCOMPARE(static_cast<quint64>(QFileInfo(*installed).size()), dataset.size);
        }
        QVERIFY(smallAssets >= 2);
    }
};

QTEST_GUILESS_MAIN(PackageDownloadTests)
#include "package_download_tests.moc"
