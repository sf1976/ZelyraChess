#pragma once
#include "core/game/session.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QSaveFile>
#include <QStandardPaths>
#include <QString>
#include <optional>
#include <memory>
#include <string>

namespace zelyrachess::ui {
// Shared by queued tasks so the lock outlives any in-flight file operation.
class RecoveryLease {
public:
    explicit RecoveryLease(const QString& path) : path_(path), lock_(path + QStringLiteral(".lock")) {
        lock_.setStaleLockTime(0);
    }
    bool acquire() {
        if (lock_.isLocked()) return true;
        if (!QDir().mkpath(QFileInfo(path_).absolutePath())) return false;
        return lock_.tryLock(0);
    }
private:
    QString path_;
    QLockFile lock_;
};

class SessionStore {
public:
    enum class LoadStatus { NotFound, Loaded, Corrupted, ReadError };
    struct LoadResult {
        LoadStatus status = LoadStatus::NotFound;
        std::optional<zelyrachess::game::Game> game;
    };

    explicit SessionStore(QString filePath = {}) : filePath_(std::move(filePath)) {}

    [[nodiscard]] static QString defaultRecoveryPath() {
        const auto base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (base.isEmpty()) return {};
        return QDir(base).filePath("recovery_v1.zelyra");
    }

    [[nodiscard]] const QString& filePath() const { return filePath_; }
    [[nodiscard]] bool enabled() const { return !filePath_.isEmpty(); }
    [[nodiscard]] bool exists() const { return enabled() && QFileInfo::exists(filePath_); }

    bool save(const zelyrachess::game::Game& game) const {
        return save(zelyrachess::game::makeSessionSnapshot(game));
    }

    bool save(const zelyrachess::game::SessionSnapshot& snapshot) const {
        if (!enabled()) return false;
        const auto serialized = zelyrachess::game::serializeSession(snapshot);
        if (!serialized) return false;
        const QFileInfo info(filePath_);
        if (!QDir().mkpath(info.absolutePath())) return false;
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
        const auto bytesWritten = file.write(serialized->data(), static_cast<qint64>(serialized->size()));
        if (bytesWritten != static_cast<qint64>(serialized->size())) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    [[nodiscard]] LoadResult load() const {
        if (!exists()) return {LoadStatus::NotFound, std::nullopt};
        QFile file(filePath_);
        if (!file.open(QIODevice::ReadOnly)) return {LoadStatus::ReadError, std::nullopt};
        if (file.size() > static_cast<qint64>(zelyrachess::game::kMaxSessionBytes))
            return {LoadStatus::Corrupted, std::nullopt};
        const QByteArray bytes = file.read(static_cast<qint64>(zelyrachess::game::kMaxSessionBytes) + 1);
        if (file.error() != QFileDevice::NoError) return {LoadStatus::ReadError, std::nullopt};
        if (bytes.size() > static_cast<qsizetype>(zelyrachess::game::kMaxSessionBytes))
            return {LoadStatus::Corrupted, std::nullopt};
        auto game = zelyrachess::game::deserializeSession(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
        if (!game) return {LoadStatus::Corrupted, std::nullopt};
        return {LoadStatus::Loaded, std::move(game)};
    }

    bool clear() const {
        if (!exists()) return true;
        return QFile::remove(filePath_);
    }

private:
    QString filePath_;
};
}
