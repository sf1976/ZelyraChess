#include "packages/package_install.h"

#include "database/database.h"

#include <QDir>

#include <limits>
#include <utility>

namespace zelyrachess::packages {

PackageInstallReport installPgnPackageToStaging(
    const std::filesystem::path& archivePath,
    const QHash<QString, QByteArray>& trustedKeys,
    const DataSourceRegistryResult& registry,
    const std::filesystem::path& stagingParent,
    const PackageInstallOptions& options,
    PackageInstallCancelled isCancelled,
    PackageInstallProgressHandler progress) {
    PackageInstallReport result;

    auto notify = [&](PackageInstallProgress event) {
        if (!progress) return true;
        try {
            progress(event);
            return true;
        } catch (...) {
            result.error = QStringLiteral("package progress callback failed");
            return false;
        }
    };
    auto cancelled = [&]() {
        if (!isCancelled) return false;
        try {
            return isCancelled();
        } catch (...) {
            result.error = QStringLiteral("package cancellation callback failed");
            return true;
        }
    };

    if (!notify({PackageInstallProgress::Stage::Verifying, 0, 0, 0, 0})) return result;
    if (cancelled()) {
        if (result.error.isEmpty()) result.error = QStringLiteral("package installation cancelled");
        return result;
    }

    auto extraction = extractVerifiedPackageArchive(archivePath, trustedKeys, registry, stagingParent,
        options.archiveLimits,
        [&] { return cancelled(); },
        [&](quint64 completed, quint64 total) {
            if (!notify({PackageInstallProgress::Stage::Extracting, completed, total, 0, 0}))
                throw std::runtime_error("progress callback failed");
        });
    if (!extraction) {
        result.error = extraction.error;
        return result;
    }
    result.manifest = extraction.manifest;
    const auto stagingDirectory = extraction.stagingDirectory;
    auto removeStaging = [&]() {
        QDir directory(QString::fromStdString(stagingDirectory.string()));
        if (!directory.exists()) return true;
        return directory.removeRecursively();
    };
    auto failAndCleanup = [&](QString error) {
        result.error = std::move(error);
        if (!removeStaging()) result.error += QStringLiteral("; temporary package staging could not be completely removed");
        return result;
    };

    if (cancelled()) return failAndCleanup(result.error.isEmpty()
        ? QStringLiteral("package installation cancelled") : result.error);
    if (options.catalogEntry && !matchesCatalogManifest(*options.catalogEntry, *extraction.manifest))
        return failAndCleanup(QStringLiteral("the verified package does not match the catalog entry"));
    if (extraction.manifest->contentType != QStringLiteral("pgn-games"))
        return failAndCleanup(QStringLiteral("only standard PGN game packages can be installed in this release"));

    std::vector<PackageFile> pgnFiles;
    for (const auto& file : extraction.manifest->files) {
        if (file.mediaType == QStringLiteral("application/x-chess-pgn")) pgnFiles.push_back(file);
    }
    if (pgnFiles.empty())
        return failAndCleanup(QStringLiteral("PGN package contains no application/x-chess-pgn payload"));

    const auto databasePath = stagingDirectory / "games.sqlite3";
    database::Database database;
    if (const auto error = database.open(databasePath))
        return failAndCleanup(QStringLiteral("could not create package database: ") + QString::fromStdString(error->message));

    auto pgnOptions = options.pgnImport;
    const auto callerCancellation = pgnOptions.shouldCancel;
    for (std::size_t fileIndex = 0; fileIndex < pgnFiles.size(); ++fileIndex) {
        if (cancelled()) {
            database.close();
            return failAndCleanup(result.error.isEmpty()
                ? QStringLiteral("package installation cancelled") : result.error);
        }
        const auto inputPath = stagingDirectory / pgnFiles[fileIndex].path.toStdString();
        pgnOptions.shouldCancel = [&](std::size_t gamesSeen) {
            if (!notify({PackageInstallProgress::Stage::Importing, gamesSeen,
                         extraction.manifest->gameCount.value_or(0), fileIndex + 1, pgnFiles.size()})) return true;
            if (callerCancellation && callerCancellation(gamesSeen)) return true;
            return cancelled();
        };
        auto import = database.importPgnFile(inputPath, pgnOptions);
        const bool importCancelled = import.cancelled;
        const auto importError = import.fatalError
            ? QString::fromStdString(import.fatalError->message) : QString{};
        result.gamesSeen += import.gamesSeen;
        result.gamesImported += import.gamesImported;
        result.duplicates += import.duplicates;
        const std::size_t rejected = import.gamesRejected;
        result.imports.push_back(std::move(import));
        if (!result.error.isEmpty() || importCancelled) {
            database.close();
            return failAndCleanup(result.error.isEmpty()
                ? QStringLiteral("package installation cancelled during PGN import") : result.error);
        }
        if (!importError.isEmpty()) {
            database.close();
            return failAndCleanup(QStringLiteral("PGN import failed: ") + importError);
        }
        if (rejected != 0) {
            database.close();
            return failAndCleanup(QStringLiteral("PGN package contains %1 invalid or incomplete game(s)").arg(rejected));
        }
    }

    if (result.gamesSeen == 0 || result.gamesImported + result.duplicates != result.gamesSeen) {
        database.close();
        return failAndCleanup(QStringLiteral("PGN package did not produce a complete set of valid games"));
    }
    if (extraction.manifest->gameCount && result.gamesSeen != *extraction.manifest->gameCount) {
        database.close();
        return failAndCleanup(QStringLiteral("imported PGN game count disagrees with the signed manifest"));
    }
    if (cancelled() || !notify({PackageInstallProgress::Stage::Finalizing,
                                static_cast<quint64>(result.gamesSeen),
                                extraction.manifest->gameCount.value_or(static_cast<quint64>(result.gamesSeen)),
                                pgnFiles.size(), pgnFiles.size()})) {
        database.close();
        return failAndCleanup(result.error.isEmpty()
            ? QStringLiteral("package installation cancelled before finalization") : result.error);
    }
    if (const auto error = database.verifyIntegrity()) {
        database.close();
        return failAndCleanup(QStringLiteral("installed package database failed integrity check: ") + QString::fromStdString(error->message));
    }
    database.close();

    result.stagingDirectory = stagingDirectory;
    result.databasePath = databasePath;
    return result;
}

} // namespace zelyrachess::packages
