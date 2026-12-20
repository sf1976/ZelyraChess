#include "tablebase/optional_package.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <zip.h>

#include <iostream>

namespace {

int failures = 0;
void expect(bool condition, const char* message) {
    if (condition) std::cout << "PASS: " << message << '\n';
    else { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}

QByteArray hashFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData(&file);
    return hash.result().toHex();
}

bool writeZip(const QString& path, const QString& name, const QByteArray& data) {
    int error = 0;
    auto* archive = zip_open(QFile::encodeName(path).constData(), ZIP_CREATE | ZIP_TRUNCATE, &error);
    if (!archive) return false;
    auto* source = zip_source_buffer(archive, data.constData(), static_cast<zip_uint64_t>(data.size()), 0);
    if (!source || zip_file_add(archive, name.toUtf8().constData(), source, ZIP_FL_ENC_UTF_8) < 0) {
        if (source) zip_source_free(source);
        zip_discard(archive);
        return false;
    }
    return zip_close(archive) == 0;
}

zelyrachess::tablebase::package::Descriptor descriptorFor(const QString& archivePath,
                                                           const QString& name,
                                                           const QByteArray& data) {
    zelyrachess::tablebase::package::Descriptor descriptor;
    descriptor.id = QStringLiteral("syzygy-standard-five-piece");
    descriptor.version = QStringLiteral("test1");
    descriptor.title = QStringLiteral("Fixture");
    descriptor.archiveUrl = QUrl(QStringLiteral("https://example.org/package.zip"));
    descriptor.archiveBytes = static_cast<quint64>(QFileInfo(archivePath).size());
    descriptor.archiveSha256 = hashFile(archivePath);
    descriptor.uncompressedBytes = static_cast<quint64>(data.size());
    descriptor.files.push_back({name, static_cast<quint64>(data.size()), QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex()});
    return descriptor;
}

} // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    using namespace zelyrachess::tablebase::package;
    const QString sourceRoot = QStringLiteral(ZELYRACHESS_SOURCE_DIR);
    QFile descriptorFile(sourceRoot + QStringLiteral("/resources/tablebases/syzygy-5/package-descriptor.json"));
    QFile manifestFile(sourceRoot + QStringLiteral("/resources/tablebases/syzygy-5/source-manifest.json"));
    expect(descriptorFile.open(QIODevice::ReadOnly) && manifestFile.open(QIODevice::ReadOnly),
           "pinned optional package manifests are readable");
    if (descriptorFile.isOpen() && manifestFile.isOpen()) {
        const auto descriptorBytes = descriptorFile.readAll();
        const auto manifestBytes = manifestFile.readAll();
        const auto parsed = parseDescriptor(descriptorBytes, manifestBytes);
        expect(static_cast<bool>(parsed), "pinned package descriptor and 220-file manifest agree");
        if (parsed) {
            expect(parsed.descriptor->files.size() == 220, "all five-piece WDL and DTZ files are pinned");
            expect(parsed.descriptor->archiveBytes < 2ULL * 1024 * 1024 * 1024,
                   "published archive remains below the installer size limit");
            auto formerLocation = descriptorBytes;
            formerLocation.replace(parsed.descriptor->archiveUrl.toEncoded(),
                "https://github.com/sf1976/ZelyraChess/releases/download/v1.2.1/zelyrachess-syzygy-5piece.zip");
            expect(!parseDescriptor(formerLocation, manifestBytes), "obsolete GitHub asset URL is rejected");
            if (qEnvironmentVariableIntValue("ZELYRACHESS_TEST_LIVE_SYZYGY") == 1) {
                QTemporaryDir live;
                const auto cache = live.filePath(QStringLiteral("cache"));
                const auto root = live.filePath(QStringLiteral("installed"));
                expect(live.isValid() && QDir().mkpath(cache), "live test can stage a resumable download");
                const auto prefixFile = qEnvironmentVariable("ZELYRACHESS_TEST_SYZYGY_PREFIX");
                if (!prefixFile.isEmpty()) {
                    QFile prefix(prefixFile);
                    QFile part(QDir(cache).filePath(QStringLiteral("syzygy-5-%1.zip.part").arg(parsed.descriptor->version)));
                    const bool staged = prefix.open(QIODevice::ReadOnly) && part.open(QIODevice::WriteOnly) &&
                        part.write(prefix.read(4096)) == 4096;
                    expect(staged, "first 4096 bytes seed a partial download");
                }
                const auto downloaded = downloadAndInstall(*parsed.descriptor, cache, root);
                if (!downloaded) std::cerr << downloaded.error.toStdString() << '\n';
                expect(downloaded && isInstalled(root), "official archive downloads and installs all verified files");
            }
        }
        auto modifiedManifest = manifestBytes;
        modifiedManifest.append(' ');
        expect(!parseDescriptor(descriptorBytes, modifiedManifest), "modified source manifest fails its pinned SHA-256");
    }

    static constexpr char fixtureBytes[] = "tiny deterministic tablebase fixture\0with binary data";
    const QByteArray data(fixtureBytes, static_cast<int>(sizeof(fixtureBytes) - 1));
    const QString filename = QStringLiteral("KQvK.rtbw");
    QTemporaryDir temporary;
    expect(temporary.isValid(), "temporary package test directory is available");
    if (!temporary.isValid()) return 1;
    const auto archivePath = temporary.filePath(QStringLiteral("fixture.zip"));
    expect(writeZip(archivePath, filename, data), "test tablebase archive is created");
    auto descriptor = descriptorFor(archivePath, filename, data);
    const auto root = temporary.filePath(QStringLiteral("installed"));
    const auto installed = verifyAndInstallArchive(descriptor, archivePath, root);
    expect(static_cast<bool>(installed), "pinned archive is extracted and atomically installed");
    expect(QFile(installed.installedPath + QLatin1Char('/') + filename).exists(), "verified tablebase file exists in package");
    expect(hashFile(installed.installedPath + QLatin1Char('/') + filename) == descriptor.files.front().sha256,
           "installed tablebase file keeps its pinned SHA-256");
    expect(isInstalled(root), "installed package is discoverable for the GUI");

    QFile tamper(archivePath);
    if (tamper.open(QIODevice::WriteOnly | QIODevice::Truncate)) { tamper.write("tampered"); tamper.close(); }
    const auto rejected = verifyAndInstallArchive(descriptor, archivePath, root);
    expect(!rejected, "archive tampering is rejected before activation");
    expect(QFile(installed.installedPath + QLatin1Char('/') + filename).exists(),
           "failed package update leaves the prior installed package intact");

    const auto damagedArchivePath = temporary.filePath(QStringLiteral("damaged-entry.zip"));
    auto alteredData = data;
    alteredData[0] = static_cast<char>(alteredData.at(0) ^ 1);
    expect(writeZip(damagedArchivePath, filename, alteredData), "test archive with a mismatched pinned entry is created");
    auto damagedDescriptor = descriptorFor(damagedArchivePath, filename, data);
    damagedDescriptor.files.front().sha256 = QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
    const auto damaged = verifyAndInstallArchive(damagedDescriptor, damagedArchivePath, root);
    expect(!damaged, "file-level SHA-256 mismatch is rejected after a valid archive hash");
    expect(QFile(installed.installedPath + QLatin1Char('/') + filename).exists(),
           "file-level verification failure preserves the previously active package");

    const auto removed = removeInstalledPackage(root);
    expect(removed && !isInstalled(root), "managed optional package can be removed cleanly");
    auto unsafeManifest = QByteArray("{\"format\":\"zelyrachess-syzygy-5piece-source-v1\",\"files\":[{\"path\":\"../escape.rtbw\",\"bytes\":1,\"sha256\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"}]}");
    const auto unsafeDescriptor = QByteArray("{\"format\":\"zelyrachess-tablebase-package-v1\",\"id\":\"syzygy-standard-five-piece\",\"version\":\"x\",\"title\":\"x\",\"archiveUrl\":\"https://example.org/x.zip\",\"archiveBytes\":100,\"archiveSha256\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\",\"fileCount\":1,\"uncompressedBytes\":1}");
    expect(!parseDescriptor(unsafeDescriptor, unsafeManifest), "path traversal in a package manifest is rejected");
    return failures == 0 ? 0 : 1;
}
