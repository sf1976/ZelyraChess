#pragma once

#include "packages/package_download.h"

#include <QDir>

#include <expected>
#include <vector>

namespace zelyrachess::packages {

enum class LibraryKind { Book, Tablebase, Pgn, Epd };

struct LibraryAsset final {
    QString name;
    quint64 size;
    QByteArray sha256;
};

struct LibraryDataset final {
    QString id;
    QString title;
    QString description;
    QString license;
    QUrl source;
    QUrl licenseUrl;
    LibraryKind kind;
    std::vector<LibraryAsset> files;
    quint64 size = 0;
};

[[nodiscard]] QUrl officialLibraryUrl();
[[nodiscard]] QString libraryCategory(LibraryKind kind);
[[nodiscard]] std::expected<std::vector<LibraryDataset>, QString> parseLibraryCatalog(const QByteArray& json);
[[nodiscard]] std::expected<std::vector<LibraryDataset>, QString> fetchLibraryCatalog(DownloadCancelled cancelled = {});
// Rechecks local files with the catalog digests. Call from a worker thread.
[[nodiscard]] QString installedLibraryPath(const QDir& root, const LibraryDataset& dataset,
                                          DownloadCancelled cancelled = {});
[[nodiscard]] std::expected<QString, QString> installLibraryDataset(const QDir& root, const LibraryDataset& dataset,
    DownloadCancelled cancelled = {}, DownloadProgressHandler progress = {});

} // namespace zelyrachess::packages
