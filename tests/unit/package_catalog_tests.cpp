#include "packages/package_catalog.h"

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
