#pragma once

#include "database/database.h"

#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

namespace zelyrachess::ui {

enum class DatabaseFileOperation { Create, Copy, Backup, Restore };

// Each operation writes a verified new file. An existing destination is never replaced.
[[nodiscard]] inline QString writeNewDatabaseFile(DatabaseFileOperation operation, const QString& source,
                                                  const QString& destination) {
    const QFileInfo target(destination);
    if (destination.isEmpty() || target.exists() || target.isSymLink())
        return QStringLiteral("The destination must be a new database file.");
    QTemporaryDir staging(target.absolutePath() + QStringLiteral("/.zelyra-database-XXXXXX"));
    if (!staging.isValid()) return QStringLiteral("Could not create a temporary database directory.");

    QFile staged(staging.filePath(QStringLiteral("database.sqlite")));
    const auto stagedPath = std::filesystem::path(QFile::encodeName(staged.fileName()).constData());
    const auto sourcePath = std::filesystem::path(QFile::encodeName(source).constData());
    database::Database db;
    std::optional<database::DatabaseError> error;
    switch (operation) {
    case DatabaseFileOperation::Create:
        error = db.open(stagedPath);
        if (!error) error = db.verifyIntegrity();
        break;
    case DatabaseFileOperation::Copy:
    case DatabaseFileOperation::Backup:
        error = db.openReadOnly(sourcePath);
        if (!error) error = db.backupTo(stagedPath);
        break;
    case DatabaseFileOperation::Restore:
        error = database::Database::restoreFrom(sourcePath, stagedPath);
        break;
    }
    db.close();
    if (error) return QString::fromStdString(error->message);
    if (!staged.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner))
        return QStringLiteral("Could not set private permissions on the new database.");

    // The staging directory resides on the destination filesystem. Linking the
    // complete SQLite snapshot fails atomically if another writer created the target.
    std::error_code fileError;
    std::filesystem::create_hard_link(stagedPath,
        std::filesystem::path(QFile::encodeName(target.absoluteFilePath()).constData()), fileError);
    return fileError ? QStringLiteral("Could not place the new database: %1")
                           .arg(QString::fromStdString(fileError.message())) : QString{};
}

} // namespace zelyrachess::ui
