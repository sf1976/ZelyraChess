#include "packages/package_download.h"

#include <QTemporaryDir>
#include <QFileInfo>
#include <QtTest>

using namespace zelyrachess::packages;

class PackageDownloadTests final : public QObject {
    Q_OBJECT
private slots:
    void catalogFetchRejectsInsecureUrlBeforeNetwork() {
        const auto result = fetchPackageCatalog(QUrl(QStringLiteral("http://example.org/catalog.json")));
        QVERIFY(!result);
        QVERIFY(result.error.contains(QStringLiteral("HTTPS")));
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
};

QTEST_GUILESS_MAIN(PackageDownloadTests)
#include "package_download_tests.moc"
