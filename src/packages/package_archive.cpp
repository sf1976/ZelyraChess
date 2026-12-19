#include "packages/package_archive.h"

#include <QCryptographicHash>
#include <QByteArrayView>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QTemporaryDir>
#include <QUrl>

#include <zip.h>

#include <sys/stat.h>

#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <memory>
#include <unordered_map>

namespace zelyrachess::packages {
namespace {

struct ArchiveEntry final {
    QString path;
    bool directory = false;
    quint64 size = 0;
    zip_uint64_t index = 0;
};

bool safeArchivePath(const QString& path) {
    if (path.isEmpty() || path.startsWith(QLatin1Char('/')) || path.contains(QLatin1Char('\\')) ||
        path.contains(QLatin1Char(':'))) return false;
    for (const QChar ch : path) {
        if (ch.unicode() > 0x7f) return false;
    }
    const auto parts = path.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    for (qsizetype i = 0; i < parts.size(); ++i) {
        const auto& part = parts.at(i);
        if (part.isEmpty() && i == parts.size() - 1) continue; // final slash is a ZIP directory marker
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral("..")) return false;
    }
    return true;
}

bool pathIsExpectedDirectory(const QString& directory,
                             const std::unordered_map<std::string, const PackageFile*>& files) {
    const std::string prefix = directory.toStdString();
    for (const auto& [path, file] : files) {
        (void)file;
        if (path.starts_with(prefix)) return true;
    }
    return false;
}

QString archiveError(zip_t* archive, const QString& prefix) {
    const char* detail = archive ? zip_strerror(archive) : nullptr;
    return prefix + (detail && *detail ? QStringLiteral(": ") + QString::fromUtf8(detail) : QString{});
}

bool entryIsRegularOrDirectory(zip_t* archive, zip_uint64_t index, const QString& name, bool directory,
                               QString& error) {
    zip_uint8_t operatingSystem = ZIP_OPSYS_DEFAULT;
    zip_uint32_t externalAttributes = 0;
    if (zip_file_get_external_attributes(archive, index, ZIP_FL_UNCHANGED,
                                         &operatingSystem, &externalAttributes) != 0) {
        error = archiveError(archive, QStringLiteral("could not read ZIP entry attributes"));
        return false;
    }
    if (operatingSystem == ZIP_OPSYS_UNIX || operatingSystem == ZIP_OPSYS_OS_X) {
        const auto mode = static_cast<mode_t>((externalAttributes >> 16) & 0xffffU);
        const auto type = mode & S_IFMT;
        if (type == S_IFLNK) {
            error = QStringLiteral("ZIP symbolic links are not allowed: ") + name;
            return false;
        }
        if (type != 0 && type != (directory ? S_IFDIR : S_IFREG)) {
            error = QStringLiteral("ZIP entry is not a regular file or directory: ") + name;
            return false;
        }
    } else if (operatingSystem == ZIP_OPSYS_DOS || operatingSystem == ZIP_OPSYS_WINDOWS_NTFS) {
        // DOS attributes have no symlink type. Refuse reparse points where the
        // host stores the DOS file attributes in the low word.
        if ((externalAttributes & 0x400U) != 0) {
            error = QStringLiteral("ZIP reparse-point entries are not allowed: ") + name;
            return false;
        }
        const bool attributesSayDirectory = (externalAttributes & 0x10U) != 0;
        if (attributesSayDirectory != directory && externalAttributes != 0) {
            error = QStringLiteral("ZIP entry type conflicts with its name: ") + name;
            return false;
        }
    } else {
        error = QStringLiteral("ZIP entries from an unsupported operating system are rejected: ") + name;
        return false;
    }
    return true;
}

bool readEntry(zip_t* archive, zip_uint64_t index, quint64 declaredSize, quint64 maximumSize,
               const std::function<bool(const char*, qsizetype)>& consume, QString& error) {
    zip_file_t* rawFile = zip_fopen_index(archive, index, ZIP_FL_UNCHANGED | ZIP_FL_ENC_STRICT);
    if (!rawFile) {
        error = archiveError(archive, QStringLiteral("could not open ZIP entry"));
        return false;
    }
    std::unique_ptr<zip_file_t, int(*)(zip_file_t*)> file(rawFile, zip_fclose);
    std::array<char, 64 * 1024> buffer{};
    quint64 total = 0;
    while (true) {
        const zip_int64_t amount = zip_fread(file.get(), buffer.data(), buffer.size());
        if (amount < 0) {
            error = archiveError(archive, QStringLiteral("ZIP entry read or CRC verification failed"));
            return false;
        }
        if (amount == 0) break;
        const auto count = static_cast<quint64>(amount);
        if (count > maximumSize - std::min(maximumSize, total) || count > std::numeric_limits<quint64>::max() - total) {
            error = QStringLiteral("ZIP entry exceeds its configured expanded-size limit");
            return false;
        }
        total += count;
        if (!consume(buffer.data(), static_cast<qsizetype>(amount))) {
            error = QStringLiteral("ZIP entry consumer rejected data");
            return false;
        }
    }
    const int closeResult = zip_fclose(file.release());
    if (closeResult != 0) {
        error = archiveError(archive, QStringLiteral("ZIP entry close or CRC verification failed"));
        return false;
    }
    if (total != declaredSize) {
        error = QStringLiteral("ZIP entry expanded size differs from its declared size");
        return false;
    }
    return true;
}

} // namespace

PackageArchiveReport verifyPackageArchive(const std::filesystem::path& archivePath,
                                         const QHash<QString, QByteArray>& trustedKeys,
                                         const DataSourceRegistryResult& registry,
                                         const PackageArchiveLimits& limits) {
    PackageArchiveReport report;
    std::error_code fileError;
    const auto archiveSize = std::filesystem::file_size(archivePath, fileError);
    if (fileError || archiveSize == 0 || archiveSize > limits.maximumArchiveBytes) {
        report.error = QStringLiteral("archive is missing, empty, unreadable, or exceeds its byte limit");
        return report;
    }

    int openError = 0;
    std::unique_ptr<zip_t, decltype(&zip_discard)> archive(
        zip_open(archivePath.c_str(), ZIP_RDONLY | ZIP_CHECKCONS, &openError), zip_discard);
    if (!archive) {
        report.error = QStringLiteral("could not open a structurally valid ZIP package");
        return report;
    }
    const zip_int64_t entryCount = zip_get_num_entries(archive.get(), ZIP_FL_UNCHANGED);
    if (entryCount <= 0 || static_cast<quint64>(entryCount) > limits.maximumEntries) {
        report.error = QStringLiteral("ZIP entry count is empty or exceeds its configured limit");
        return report;
    }

    QSet<QString> names;
    QSet<QString> foldedNames;
    std::vector<ArchiveEntry> entries;
    entries.reserve(static_cast<std::size_t>(entryCount));
    QByteArray manifestBytes;
    quint64 declaredPayloadBytes = 0;
    quint64 declaredCompressedPayloadBytes = 0;
    bool foundManifest = false;
    for (zip_uint64_t index = 0; index < static_cast<zip_uint64_t>(entryCount); ++index) {
        zip_stat_t stat{};
        if (zip_stat_index(archive.get(), index, ZIP_FL_UNCHANGED, &stat) != 0 ||
            (stat.valid & (ZIP_STAT_NAME | ZIP_STAT_SIZE | ZIP_STAT_COMP_SIZE | ZIP_STAT_COMP_METHOD |
                           ZIP_STAT_ENCRYPTION_METHOD)) !=
                (ZIP_STAT_NAME | ZIP_STAT_SIZE | ZIP_STAT_COMP_SIZE | ZIP_STAT_COMP_METHOD | ZIP_STAT_ENCRYPTION_METHOD)) {
            report.error = archiveError(archive.get(), QStringLiteral("ZIP entry metadata is incomplete"));
            return report;
        }
        const char* rawName = zip_get_name(archive.get(), index, ZIP_FL_UNCHANGED | ZIP_FL_ENC_RAW);
        if (!rawName) {
            report.error = archiveError(archive.get(), QStringLiteral("ZIP entry has no valid name"));
            return report;
        }
        const QByteArray nameBytes(rawName);
        const QString name = QString::fromLatin1(nameBytes);
        const bool directory = name.endsWith(QLatin1Char('/'));
        if (nameBytes.isEmpty() || nameBytes.size() > 512 ||
            std::any_of(nameBytes.cbegin(), nameBytes.cend(), [](unsigned char ch) { return ch > 0x7f; }) ||
            !safeArchivePath(name) || names.contains(name) || foldedNames.contains(name.toCaseFolded())) {
            report.error = QStringLiteral("ZIP contains a duplicate, non-ASCII, or unsafe entry path");
            return report;
        }
        names.insert(name);
        foldedNames.insert(name.toCaseFolded());
        if (!entryIsRegularOrDirectory(archive.get(), index, name, directory, report.error)) return report;
        if (stat.encryption_method != ZIP_EM_NONE) {
            report.error = QStringLiteral("encrypted ZIP entries are not supported");
            return report;
        }
        if (stat.comp_method != ZIP_CM_STORE && stat.comp_method != ZIP_CM_DEFLATE) {
            report.error = QStringLiteral("only ZIP Store and Deflate compression are permitted");
            return report;
        }
        if (directory) {
            if (stat.size != 0 || stat.comp_size != 0) {
                report.error = QStringLiteral("ZIP directory entry contains data");
                return report;
            }
            entries.push_back({name, true, 0, index});
            continue;
        }
        if (stat.size > limits.maximumUncompressedBytes ||
            stat.size > std::numeric_limits<quint64>::max() - declaredPayloadBytes) {
            report.error = QStringLiteral("ZIP payload exceeds its configured expanded-size limit");
            return report;
        }
        if (name == QStringLiteral("manifest.json")) {
            if (foundManifest || stat.size > limits.manifest.maximumManifestBytes) {
                report.error = QStringLiteral("ZIP manifest is duplicated or exceeds the manifest byte limit");
                return report;
            }
            foundManifest = true;
            const bool read = readEntry(archive.get(), index, stat.size, limits.manifest.maximumManifestBytes,
                [&](const char* data, qsizetype size) {
                    manifestBytes.append(data, size);
                    return static_cast<quint64>(manifestBytes.size()) <= limits.manifest.maximumManifestBytes;
                }, report.error);
            if (!read) return report;
        } else {
            declaredPayloadBytes += stat.size;
            if (stat.comp_size > std::numeric_limits<quint64>::max() - declaredCompressedPayloadBytes) {
                report.error = QStringLiteral("ZIP compressed payload size overflows");
                return report;
            }
            declaredCompressedPayloadBytes += stat.comp_size;
        }
        entries.push_back({name, false, stat.size, index});
    }
    if (!foundManifest) {
        report.error = QStringLiteral("ZIP package has no manifest.json");
        return report;
    }

    auto parsed = parsePackageManifest(manifestBytes, limits.manifest);
    if (!parsed) {
        report.error = QStringLiteral("invalid package manifest: ") + parsed.error;
        return report;
    }
    QString trustError;
    if (!verifyPackageManifestSignature(*parsed.manifest, trustedKeys, &trustError)) {
        report.error = trustError;
        return report;
    }
    const auto sourceLicense = validateManifestSourceLicense(*parsed.manifest, registry);
    if (!sourceLicense) {
        report.error = sourceLicense.error;
        return report;
    }
    if (declaredPayloadBytes != parsed.manifest->uncompressedSize ||
        declaredPayloadBytes > limits.maximumUncompressedBytes ||
        declaredCompressedPayloadBytes != parsed.manifest->compressedSize ||
        declaredCompressedPayloadBytes > limits.maximumArchiveBytes) {
        report.error = QStringLiteral("ZIP payload total does not match the manifest or exceeds its limit");
        return report;
    }

    std::unordered_map<std::string, const PackageFile*> expected;
    for (const auto& file : parsed.manifest->files) expected.emplace(file.path.toStdString(), &file);
    QSet<QString> seenFiles;
    for (const auto& entry : entries) {
        if (entry.path == QStringLiteral("manifest.json")) continue;
        if (entry.directory) {
            const auto directoryPath = entry.path.toStdString();
            if (!pathIsExpectedDirectory(entry.path, expected)) {
                report.error = QStringLiteral("ZIP contains an unlisted directory: ") + entry.path;
                return report;
            }
            (void)directoryPath;
            continue;
        }
        const auto found = expected.find(entry.path.toStdString());
        if (found == expected.end() || seenFiles.contains(entry.path)) {
            report.error = QStringLiteral("ZIP contains an unlisted or duplicate payload file: ") + entry.path;
            return report;
        }
        if (entry.size != found->second->size) {
            report.error = QStringLiteral("ZIP payload size disagrees with manifest: ") + entry.path;
            return report;
        }
        seenFiles.insert(entry.path);
    }
    if (static_cast<std::size_t>(seenFiles.size()) != expected.size()) {
        report.error = QStringLiteral("ZIP package is missing a manifest-listed payload file");
        return report;
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const auto& entry : entries) {
        if (entry.directory || entry.path == QStringLiteral("manifest.json")) continue;
        hash.reset();
        if (!readEntry(archive.get(), entry.index, entry.size, limits.maximumUncompressedBytes,
            [&](const char* data, qsizetype size) {
                hash.addData(QByteArrayView(data, size));
                return true;
            }, report.error)) return report;
        const auto expectedFile = expected.at(entry.path.toStdString());
        if (hash.result().toHex() != expectedFile->sha256Hex) {
            report.error = QStringLiteral("SHA-256 mismatch for package payload: ") + entry.path;
            return report;
        }
        ++report.filesVerified;
        report.bytesVerified += entry.size;
    }

    report.manifest = std::move(parsed.manifest);
    return report;
}

PackageExtractionReport extractVerifiedPackageArchive(
    const std::filesystem::path& archivePath,
    const QHash<QString, QByteArray>& trustedKeys,
    const DataSourceRegistryResult& registry,
    const std::filesystem::path& stagingParent,
    const PackageArchiveLimits& limits,
    PackageExtractionCancelled isCancelled,
    PackageExtractionProgress progress) {
    PackageExtractionReport result;
    const auto verified = verifyPackageArchive(archivePath, trustedKeys, registry, limits);
    if (!verified) {
        result.error = verified.error;
        return result;
    }

    std::error_code filesystemError;
    const auto parentPath = QFileInfo(QString::fromStdString(stagingParent.string())).canonicalFilePath();
    if (parentPath.isEmpty() || !QFileInfo(parentPath).isDir()) {
        result.error = QStringLiteral("staging parent must be an existing directory");
        return result;
    }
    const auto space = std::filesystem::space(parentPath.toStdString(), filesystemError);
    if (filesystemError || space.available < verified.manifest->uncompressedSize) {
        result.error = QStringLiteral("staging filesystem has insufficient or unavailable free space");
        return result;
    }

    QTemporaryDir staging(QDir(parentPath).filePath(QStringLiteral(".zelyra-package-XXXXXX")));
    if (!staging.isValid() || !QFile::setPermissions(staging.path(),
            QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner)) {
        result.error = QStringLiteral("could not create a private package staging directory");
        return result;
    }

    int openError = 0;
    std::unique_ptr<zip_t, decltype(&zip_discard)> archive(
        zip_open(archivePath.c_str(), ZIP_RDONLY | ZIP_CHECKCONS, &openError), zip_discard);
    if (!archive) {
        result.error = QStringLiteral("package archive changed or became unreadable before extraction");
        return result;
    }
    const zip_int64_t entryCount = zip_get_num_entries(archive.get(), ZIP_FL_UNCHANGED);
    if (entryCount <= 0 || static_cast<quint64>(entryCount) > limits.maximumEntries) {
        result.error = QStringLiteral("ZIP entry count is empty or exceeds its configured limit");
        return result;
    }

    const zip_int64_t manifestIndex = zip_name_locate(archive.get(), "manifest.json", ZIP_FL_UNCHANGED | ZIP_FL_ENC_RAW);
    if (manifestIndex < 0) {
        result.error = QStringLiteral("reopened package has no manifest.json");
        return result;
    }
    zip_stat_t manifestStat{};
    if (zip_stat_index(archive.get(), static_cast<zip_uint64_t>(manifestIndex), ZIP_FL_UNCHANGED, &manifestStat) != 0 ||
        (manifestStat.valid & ZIP_STAT_SIZE) == 0 || manifestStat.size > limits.manifest.maximumManifestBytes) {
        result.error = QStringLiteral("reopened package manifest metadata is invalid");
        return result;
    }
    QByteArray manifestBytes;
    if (!readEntry(archive.get(), static_cast<zip_uint64_t>(manifestIndex), manifestStat.size,
                   limits.manifest.maximumManifestBytes,
                   [&](const char* data, qsizetype size) {
                       manifestBytes.append(data, size);
                       return static_cast<quint64>(manifestBytes.size()) <= limits.manifest.maximumManifestBytes;
                   }, result.error)) return result;
    const auto reopenedManifest = parsePackageManifest(manifestBytes, limits.manifest);
    QString signatureError;
    if (!reopenedManifest || reopenedManifest.manifest->signingPayload != verified.manifest->signingPayload ||
        reopenedManifest.manifest->signature != verified.manifest->signature ||
        !verifyPackageManifestSignature(*reopenedManifest.manifest, trustedKeys, &signatureError)) {
        result.error = reopenedManifest ? (signatureError.isEmpty()
            ? QStringLiteral("package manifest changed between verification and extraction") : signatureError)
            : QStringLiteral("reopened package manifest is invalid: ") + reopenedManifest.error;
        return result;
    }

    auto cancelled = [&]() {
        if (!isCancelled) return false;
        try {
            return isCancelled();
        } catch (...) {
            result.error = QStringLiteral("package cancellation callback failed");
            return true;
        }
    };
    auto reportProgress = [&](quint64 completed) {
        if (!progress) return true;
        try {
            progress(completed, verified.manifest->uncompressedSize);
            return true;
        } catch (...) {
            result.error = QStringLiteral("package progress callback failed");
            return false;
        }
    };

    std::array<char, 64 * 1024> buffer{};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const auto& payload : verified.manifest->files) {
        if (cancelled()) {
            if (result.error.isEmpty()) result.error = QStringLiteral("package extraction cancelled");
            return result;
        }
        const QByteArray pathBytes = payload.path.toLatin1();
        const zip_int64_t index = zip_name_locate(archive.get(), pathBytes.constData(), ZIP_FL_UNCHANGED | ZIP_FL_ENC_RAW);
        zip_stat_t stat{};
        if (index < 0 || zip_stat_index(archive.get(), static_cast<zip_uint64_t>(index), ZIP_FL_UNCHANGED, &stat) != 0 ||
            (stat.valid & (ZIP_STAT_NAME | ZIP_STAT_SIZE | ZIP_STAT_ENCRYPTION_METHOD | ZIP_STAT_COMP_METHOD)) !=
                (ZIP_STAT_NAME | ZIP_STAT_SIZE | ZIP_STAT_ENCRYPTION_METHOD | ZIP_STAT_COMP_METHOD) ||
            stat.size != payload.size || stat.encryption_method != ZIP_EM_NONE ||
            (stat.comp_method != ZIP_CM_STORE && stat.comp_method != ZIP_CM_DEFLATE)) {
            result.error = QStringLiteral("package payload changed or has invalid metadata: ") + payload.path;
            return result;
        }
        QString attributesError;
        if (!entryIsRegularOrDirectory(archive.get(), static_cast<zip_uint64_t>(index), payload.path, false, attributesError)) {
            result.error = attributesError;
            return result;
        }

        const QString outputPath = QDir(staging.path()).filePath(payload.path);
        if (!QDir().mkpath(QFileInfo(outputPath).absolutePath())) {
            result.error = QStringLiteral("could not create a payload directory in staging");
            return result;
        }
        QSaveFile output(outputPath);
        output.setDirectWriteFallback(false);
        if (!output.open(QIODevice::WriteOnly)) {
            result.error = QStringLiteral("could not create staged payload file: ") + payload.path;
            return result;
        }
        zip_file_t* rawFile = zip_fopen_index(archive.get(), static_cast<zip_uint64_t>(index), ZIP_FL_UNCHANGED | ZIP_FL_ENC_STRICT);
        if (!rawFile) {
            result.error = archiveError(archive.get(), QStringLiteral("could not open payload for extraction"));
            return result;
        }
        std::unique_ptr<zip_file_t, int(*)(zip_file_t*)> input(rawFile, zip_fclose);
        hash.reset();
        quint64 fileBytes = 0;
        while (true) {
            if (cancelled()) {
                if (result.error.isEmpty()) result.error = QStringLiteral("package extraction cancelled");
                output.cancelWriting();
                return result;
            }
            const zip_int64_t amount = zip_fread(input.get(), buffer.data(), buffer.size());
            if (amount < 0) {
                result.error = archiveError(archive.get(), QStringLiteral("payload read or CRC verification failed"));
                output.cancelWriting();
                return result;
            }
            if (amount == 0) break;
            const auto count = static_cast<quint64>(amount);
            if (count > payload.size - std::min(payload.size, fileBytes) ||
                count > limits.maximumUncompressedBytes - std::min(limits.maximumUncompressedBytes, result.bytesExtracted)) {
                result.error = QStringLiteral("payload exceeded its verified extraction size limit");
                output.cancelWriting();
                return result;
            }
            hash.addData(QByteArrayView(buffer.data(), static_cast<qsizetype>(amount)));
            qint64 written = 0;
            while (written < amount) {
                const qint64 part = output.write(buffer.data() + written, amount - written);
                if (part <= 0) {
                    result.error = QStringLiteral("could not write staged payload: ") + payload.path;
                    output.cancelWriting();
                    return result;
                }
                written += part;
            }
            fileBytes += count;
            result.bytesExtracted += count;
            if (!reportProgress(result.bytesExtracted)) {
                output.cancelWriting();
                return result;
            }
        }
        if (zip_fclose(input.release()) != 0) {
            result.error = archiveError(archive.get(), QStringLiteral("payload CRC verification failed"));
            output.cancelWriting();
            return result;
        }
        if (fileBytes != payload.size || hash.result().toHex() != payload.sha256Hex) {
            result.error = QStringLiteral("payload size or SHA-256 changed during extraction: ") + payload.path;
            output.cancelWriting();
            return result;
        }
        if (!output.commit()) {
            result.error = QStringLiteral("could not atomically finalize staged payload: ") + payload.path;
            return result;
        }
        ++result.filesExtracted;
    }

    QSaveFile stagedManifest(QDir(staging.path()).filePath(QStringLiteral("manifest.json")));
    stagedManifest.setDirectWriteFallback(false);
    if (!stagedManifest.open(QIODevice::WriteOnly) || stagedManifest.write(manifestBytes) != manifestBytes.size() ||
        !stagedManifest.commit()) {
        result.error = QStringLiteral("could not atomically write the verified manifest to staging");
        return result;
    }
    if (!reportProgress(result.bytesExtracted)) return result;
    if (result.bytesExtracted != verified.manifest->uncompressedSize || cancelled()) {
        if (result.error.isEmpty()) result.error = QStringLiteral("package extraction was cancelled or incomplete");
        return result;
    }

    staging.setAutoRemove(false);
    result.stagingDirectory = std::filesystem::path(staging.path().toStdString());
    result.manifest = verified.manifest;
    return result;
}

} // namespace zelyrachess::packages
