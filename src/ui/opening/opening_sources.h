#pragma once

#include "opening/book_workspace.h"

#include <QByteArray>
#include <QNetworkRequest>
#include <QString>
#include <QUrl>

#include <atomic>
#include <expected>

namespace zelyrachess::ui {

struct BookImport {
    opening::BookEntries entries;
    std::size_t games = 0;
    std::size_t rejected = 0;
};

struct LocalOpeningStats {
    std::vector<opening::ObservedMove> moves;
    std::size_t games = 0;
    bool limited = false;
};

struct OnlineOpeningStats {
    std::vector<opening::ObservedMove> moves;
    std::uint64_t games = 0;
};

inline constexpr std::size_t bookByteLimit = 64 * 1024 * 1024;
inline constexpr qsizetype openingResponseLimit = 64 * 1024;
inline constexpr unsigned openingImportPlies = 40;

[[nodiscard]] std::expected<BookImport, QString> importBookPgn(const QString& path, const std::atomic_bool& stop);
[[nodiscard]] std::expected<LocalOpeningStats, QString> readLocalOpeningStats(
    const QString& database, const chess::Position& position, const std::atomic_bool& stop);
[[nodiscard]] QUrl onlineOpeningUrl(const chess::Position& position);
[[nodiscard]] bool validOnlineOpeningToken(const QByteArray& token);
[[nodiscard]] std::optional<QNetworkRequest> onlineOpeningRequest(const chess::Position& position, const QByteArray& token);
[[nodiscard]] std::expected<OnlineOpeningStats, QString> readOnlineOpeningStats(
    const QByteArray& response, const chess::Position& position);

} // namespace zelyrachess::ui
