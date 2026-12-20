#include "packages/library_catalog.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <cmath>

namespace zelyrachess::packages {
namespace {

constexpr qsizetype documentLimit = 1024 * 1024;
constexpr quint64 datasetLimit = 256ULL * 1024 * 1024 * 1024;
const QRegularExpression idPattern(QStringLiteral(R"(\A[a-z0-9][a-z0-9-]{1,63}\z)"));
const QRegularExpression namePattern(QStringLiteral(R"(\A[A-Za-z0-9][A-Za-z0-9._-]{0,119}\z)"));
const QRegularExpression tablePattern(QStringLiteral(R"(\AK[QRBNP]{0,5}vK[QRBNP]{0,5}\.rtb[wz]\z)"));
const QRegularExpression hashPattern(QStringLiteral(R"(\A[0-9a-f]{64}\z)"));

bool matches(const QRegularExpression& pattern, const QString& value) {
    return pattern.match(value).hasMatch();
}

std::optional<LibraryKind> parseKind(const QString& kind) {
    if (kind == QStringLiteral("book")) return LibraryKind::Book;
    if (kind == QStringLiteral("tablebase")) return LibraryKind::Tablebase;
    if (kind == QStringLiteral("pgn")) return LibraryKind::Pgn;
    if (kind == QStringLiteral("epd")) return LibraryKind::Epd;
    return std::nullopt;
}

bool isHttps(const QUrl& url) {
    return url.isValid() && url.scheme() == QStringLiteral("https") && !url.host().isEmpty() && url.userInfo().isEmpty();
}

bool textWithin(const QString& value, qsizetype limit) {
    return !value.trimmed().isEmpty() && value.size() <= limit &&
        std::ranges::none_of(value, [](QChar c) { return c.category() == QChar::Other_Control; });
}

bool validAsset(LibraryKind kind, const LibraryAsset& file) {
    if (!matches(namePattern, file.name) || !matches(hashPattern, QString::fromLatin1(file.sha256)) ||
        file.size == 0 || file.size > datasetLimit) return false;
    switch (kind) {
    case LibraryKind::Book:
        return file.name.endsWith(QStringLiteral(".bin")) && file.size <= 64 * 1024 * 1024 && file.size % 16 == 0;
    case LibraryKind::Tablebase:
        return matches(tablePattern, file.name);
    case LibraryKind::Pgn:
        return file.name.endsWith(QStringLiteral(".pgn"));
    case LibraryKind::Epd:
        return file.name.endsWith(QStringLiteral(".epd")) && file.size <= 1024 * 1024;
    }
    return false;
}

bool validDataset(const LibraryDataset& dataset) {
    if (!matches(idPattern, dataset.id) || !textWithin(dataset.title, 160) ||
        !textWithin(dataset.description, 1000) || !isHttps(dataset.source) || !isHttps(dataset.licenseUrl)) return false;
    const bool tablebase = dataset.kind == LibraryKind::Tablebase;
    if (tablebase ? dataset.license != QStringLiteral("LicenseRef-Syzygy-Generated-Tablebase-Public-Domain")
                  : dataset.license != QStringLiteral("CC0-1.0") &&
                    !(dataset.kind == LibraryKind::Pgn && dataset.license == QStringLiteral("CC-BY-SA-4.0"))) return false;
    if (dataset.files.empty() || (tablebase ? dataset.files.size() > 2000 : dataset.files.size() != 1)) return false;
    QSet<QString> names;
    quint64 bytes = 0;
    for (const auto& file : dataset.files) {
        if (!validAsset(dataset.kind, file) || names.contains(file.name.toCaseFolded()) || file.size > datasetLimit - bytes)
            return false;
        names.insert(file.name.toCaseFolded());
        bytes += file.size;
    }
    if (tablebase) {
        for (const auto& name : names) {
            if (name.endsWith(QStringLiteral(".rtbz")) && !names.contains(name.chopped(1) + QLatin1Char('w'))) return false;
        }
    }
    return bytes == dataset.size;
}

QDir installedDirectory(const QDir& root, const LibraryDataset& dataset) {
    return QDir(root.filePath(libraryCategory(dataset.kind) + QLatin1Char('/') + dataset.id));
}

QString datasetPath(const QDir& directory, const LibraryDataset& dataset) {
    return dataset.kind == LibraryKind::Tablebase ? directory.absolutePath() : directory.filePath(dataset.files.front().name);
}

bool matchesLibraryFile(const QString& path, const LibraryAsset& asset, const DownloadCancelled& cancelled) {
    const QFileInfo info(path);
    if (!info.isFile() || info.isSymLink() || static_cast<quint64>(info.size()) != asset.size) return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    auto remaining = asset.size;
    while (remaining > 0) {
        if (cancelled && cancelled()) return false;
        const auto part = file.read(static_cast<qint64>(std::min<quint64>(remaining, 256 * 1024)));
        if (part.isEmpty()) return false;
        hash.addData(part);
        remaining -= static_cast<quint64>(part.size());
    }
    return file.atEnd() && hash.result().toHex() == asset.sha256;
}

} // namespace

QUrl officialLibraryUrl() { return QUrl(QStringLiteral("https://zelyra.eu/downloads/zelyrachess-library/")); }

QString libraryCategory(LibraryKind kind) {
    switch (kind) {
    case LibraryKind::Book: return QStringLiteral("openings");
    case LibraryKind::Tablebase: return QStringLiteral("tablebases");
    case LibraryKind::Pgn: return QStringLiteral("games");
    case LibraryKind::Epd: return QStringLiteral("positions");
    }
    return {};
}

std::expected<std::vector<LibraryDataset>, QString> parseLibraryCatalog(const QByteArray& json) {
    const auto invalid = [] { return std::unexpected(QStringLiteral("The official library catalog is invalid.")); };
    if (json.size() > documentLimit) return invalid();
    const auto document = QJsonDocument::fromJson(json).object();
    if (document.value("format").toString() != QStringLiteral("zelyrachess-library") ||
        document.value("schemaVersion").toDouble() != 1 || !document.value("datasets").isArray()) return invalid();
    const auto entries = document.value("datasets").toArray();
    if (entries.isEmpty() || entries.size() > 128) return invalid();
    QSet<QString> ids;
    std::vector<LibraryDataset> datasets;
    for (const auto& entry : entries) {
        const auto object = entry.toObject();
        const auto kind = parseKind(object.value("kind").toString());
        if (!kind || !object.value("files").isArray()) return invalid();
        LibraryDataset dataset{object.value("id").toString(), object.value("title").toString(),
            object.value("description").toString(), object.value("license").toString(),
            QUrl(object.value("source").toString(), QUrl::StrictMode),
            QUrl(object.value("licenseUrl").toString(), QUrl::StrictMode), *kind, {}};
        for (const auto& value : object.value("files").toArray()) {
            const auto file = value.toObject();
            const auto size = file.value("size").toDouble();
            if (size <= 0 || size > datasetLimit || size != std::floor(size) ||
                static_cast<quint64>(size) > datasetLimit - dataset.size) return invalid();
            dataset.files.push_back({file.value("name").toString(), static_cast<quint64>(size), file.value("sha256").toString().toLatin1()});
            dataset.size += static_cast<quint64>(size);
        }
        if (!validDataset(dataset) || ids.contains(dataset.id)) return invalid();
        ids.insert(dataset.id);
        datasets.push_back(std::move(dataset));
    }
    return datasets;
}

std::expected<std::vector<LibraryDataset>, QString> fetchLibraryCatalog(DownloadCancelled cancelled) {
    const auto response = fetchHttpsDocument(officialLibraryUrl().resolved(QUrl(QStringLiteral("catalog.json"))),
                                              documentLimit, std::move(cancelled), false);
    if (!response.error.isEmpty()) return std::unexpected(response.error);
    return parseLibraryCatalog(response.body);
}

QString installedLibraryPath(const QDir& root, const LibraryDataset& dataset, DownloadCancelled cancelled) {
    if (!validDataset(dataset)) return {};
    const auto directory = installedDirectory(root, dataset);
    if (!directory.exists() || QFileInfo(directory.absolutePath()).isSymLink()) return {};
    for (const auto& asset : dataset.files) {
        if (!matchesLibraryFile(directory.filePath(asset.name), asset, cancelled)) return {};
    }
    return datasetPath(directory, dataset);
}

std::expected<QString, QString> installLibraryDataset(const QDir& root, const LibraryDataset& dataset,
                                                      DownloadCancelled cancelled, DownloadProgressHandler progress) {
    if (!validDataset(dataset)) return std::unexpected(QStringLiteral("The library dataset metadata is invalid."));
    const auto directory = installedDirectory(root, dataset);
    const QDir parent(root.filePath(libraryCategory(dataset.kind)));
    if (!parent.mkpath(".")) return std::unexpected(QStringLiteral("Could not create the local library folder."));
    QLockFile lock(parent.filePath(QStringLiteral(".%1.lock").arg(dataset.id)));
    lock.setStaleLockTime(0);
    if (!lock.tryLock(0)) return std::unexpected(QStringLiteral("This library dataset is already being installed."));
    if (const auto installed = installedLibraryPath(root, dataset, cancelled); !installed.isEmpty()) return installed;
    if (cancelled && cancelled()) return std::unexpected(QStringLiteral("Library download canceled."));
    const QFileInfo destination(directory.absolutePath());
    if (destination.exists() || destination.isSymLink())
        return std::unexpected(QStringLiteral("The destination already contains a different dataset."));
    const QDir staging(parent.filePath(QStringLiteral(".%1.download").arg(dataset.id)));
    if (QFileInfo(staging.absolutePath()).isSymLink() || !staging.mkpath("."))
        return std::unexpected(QStringLiteral("Could not create the library download folder."));
    quint64 complete = 0;
    constexpr quint64 chunkBytes = 32ULL * 1024 * 1024;
    for (const auto& file : dataset.files) {
        const auto path = staging.filePath(file.name);
        if (matchesLibraryFile(path, file, cancelled)) {
            complete += file.size;
            if (progress) progress({complete, dataset.size});
            continue;
        }
        CatalogPackage payload;
        payload.archiveUrl = officialLibraryUrl().resolved(QUrl(dataset.id + QLatin1Char('/') + file.name));
        payload.archiveSha256 = file.sha256;
        payload.archiveSize = file.size;
        const auto downloaded = downloadCatalogPackage(payload, path, cancelled,
            [&](const PackageDownloadProgress& chunk) {
                if (progress) progress({complete + chunk.received, dataset.size});
            }, {.allowRedirects = false, .resume = true,
                .rangeChunkBytes = file.size > chunkBytes ? chunkBytes : 0});
        if (!downloaded) return std::unexpected(downloaded.error);
        complete += file.size;
    }
    if (cancelled && cancelled()) return std::unexpected(QStringLiteral("Library download canceled."));
    if (!QDir().rename(staging.absolutePath(), directory.absolutePath()))
        return std::unexpected(QStringLiteral("Could not activate the downloaded library dataset."));
    return datasetPath(directory, dataset);
}

} // namespace zelyrachess::packages
