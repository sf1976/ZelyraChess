#include "packages/package_catalog.h"
#include "packages/package_trust_store.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

using namespace zelyrachess::packages;

class PackageCatalogTests final : public QObject {
    Q_OBJECT
private:
    static QJsonObject entry() {
        return {{QStringLiteral("id"), QStringLiteral("chess-starter")},
                {QStringLiteral("version"), QStringLiteral("1.2.3")},
                {QStringLiteral("title"), QStringLiteral("Starter games")},
                {QStringLiteral("description"), QStringLiteral("A small open collection")},
                {QStringLiteral("publisher"), QStringLiteral("Example publisher")},
                {QStringLiteral("keyId"), QStringLiteral("publisher-2026")},
                {QStringLiteral("archiveUrl"), QStringLiteral("https://example.org/starter-1.2.3.zcp")},
                {QStringLiteral("archiveSha256"), QString(64, QLatin1Char('a'))},
                {QStringLiteral("archiveSize"), 1024},
                {QStringLiteral("licenseSpdx"), QStringLiteral("CC0-1.0")},
                {QStringLiteral("gameCount"), 100000}};
    }
    static QByteArray document(const QJsonArray& packages = QJsonArray{entry()}) {
        return QJsonDocument(QJsonObject{
            {QStringLiteral("format"), QStringLiteral("zelyrachess-package-catalog")},
            {QStringLiteral("schemaVersion"), 1},
            {QStringLiteral("catalogId"), QStringLiteral("example.org" )},
            {QStringLiteral("name"), QStringLiteral("Example catalog")},
            {QStringLiteral("packages"), packages}}).toJson(QJsonDocument::Compact);
    }
private slots:
    void authenticatesOfficialCatalogWithBuiltInKey() {
        QFile documentFile(QStringLiteral(ZELYRACHESS_PACKAGE_FIXTURES "/official-catalog.json"));
        QFile signatureFile(QStringLiteral(ZELYRACHESS_PACKAGE_FIXTURES "/official-catalog.sig"));
        QVERIFY(documentFile.open(QIODevice::ReadOnly));
        QVERIFY(signatureFile.open(QIODevice::ReadOnly));
        const auto data = documentFile.readAll();
        const auto signature = signatureFile.readAll();
        const auto result = parseOfficialPackageCatalog(data, signature);
        QVERIFY2(result, qPrintable(result.error));
        QCOMPARE(result.catalog->packages.size(), std::size_t(1));
        const auto& item = result.catalog->packages.front();
        QCOMPARE(item.gameCount, quint64(1000));
        QCOMPARE(item.contentType, QStringLiteral("pgn-games"));
        QCOMPARE(item.licenseSpdx, QStringLiteral("CC0-1.0"));
        QCOMPARE(item.manifestSignature.size(), 64);
        QVERIFY(item.uncompressedSize > 0);
        QFile publisherKey(QFINDTESTDATA("../../config/zelyrachess-official-publisher.zkey"));
        QVERIFY(publisherKey.open(QIODevice::ReadOnly));
        const auto key = QJsonDocument::fromJson(publisherKey.readAll()).object();
        QCOMPARE(officialPackageKeys().value(key.value(QStringLiteral("keyId")).toString()),
                 QByteArray::fromBase64(key.value(QStringLiteral("publicKey")).toString().toLatin1()));
        QVERIFY(!parseOfficialPackageCatalog(data, {}));
        QVERIFY(!parseOfficialPackageCatalog(data + '\n', signature));
        auto wrongSignature = signature;
        wrongSignature[0] = wrongSignature.at(0) == 'A' ? 'B' : 'A';
        QVERIFY(!parseOfficialPackageCatalog(data, wrongSignature));
    }

    void parsesValidCatalog() {
        const auto result = parsePackageCatalog(document());
        QVERIFY2(result, qPrintable(result.error));
        QCOMPARE(result.catalog->catalogId, QStringLiteral("example.org"));
        QCOMPARE(result.catalog->packages.size(), std::size_t(1));
        QCOMPARE(result.catalog->packages[0].archiveSha256, QByteArray(64, 'a'));
        QCOMPARE(result.catalog->packages[0].gameCount, quint64(100000));
    }
    void rejectsNonHttpsAndCredentials() {
        auto item = entry();
        item.insert(QStringLiteral("archiveUrl"), QStringLiteral("http://example.org/file.zcp"));
        QVERIFY(!parsePackageCatalog(document({item})));
        item.insert(QStringLiteral("archiveUrl"), QStringLiteral("https://user@example.org/file.zcp"));
        QVERIFY(!parsePackageCatalog(document({item})));
    }
    void rejectsDuplicateVersionsAndBadHashes() {
        QVERIFY(!parsePackageCatalog(document({entry(), entry()})));
        auto item = entry();
        item.insert(QStringLiteral("archiveSha256"), QStringLiteral("not-a-hash"));
        QVERIFY(!parsePackageCatalog(document({item})));
    }
    void enforcesDocumentAndArchiveLimits() {
        CatalogLimits limits;
        limits.maximumDocumentBytes = 32;
        QVERIFY(!parsePackageCatalog(document(), limits));
        limits = {};
        limits.maximumArchiveBytes = 100;
        QVERIFY(!parsePackageCatalog(document(), limits));
    }
    void rejectsUnsupportedFormatAndInvalidSemver() {
        auto root = QJsonDocument::fromJson(document()).object();
        root.insert(QStringLiteral("schemaVersion"), 2);
        QVERIFY(!parsePackageCatalog(QJsonDocument(root).toJson()));
        auto item = entry();
        item.insert(QStringLiteral("version"), QStringLiteral("latest"));
        QVERIFY(!parsePackageCatalog(document({item})));
    }
    void rejectsUnknownFields() {
        auto item = entry();
        item.insert(QStringLiteral("shellCommand"), QStringLiteral("must never be accepted"));
        QVERIFY(!parsePackageCatalog(document({item})));
        auto root = QJsonDocument::fromJson(document()).object();
        root.insert(QStringLiteral("redirect"), QStringLiteral("https://example.org/other.json"));
        QVERIFY(!parsePackageCatalog(QJsonDocument(root).toJson()));
    }
};

QTEST_GUILESS_MAIN(PackageCatalogTests)
#include "package_catalog_tests.moc"
