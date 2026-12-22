#pragma once

#include "core/chess/position.h"
#include "core/notation/pgn.h"
#include "core/notation/san.h"
#include "database/database.h"
#include "database/pgn_import.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QString>
#include <QStringList>
#include <QTemporaryFile>
#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::online {

struct BroadcastBoardSnapshot {
    int boardNumber = 0;
    QString sourceFile;
    QString event;
    QString round;
    QString white;
    QString black;
    QString result;
    std::size_t plyCount = 0;
    QString lastMoveSan;
    chess::Position currentPosition = *chess::Position::fromFen(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    std::string rawPgn;
};

struct BroadcastStandingRow {
    QString player;
    double points = 0.0;
    int gamesPlayed = 0;
    int wins = 0;
    int draws = 0;
    int losses = 0;
};

struct BroadcastLoadReport {
    std::vector<BroadcastBoardSnapshot> boards;
    std::size_t skippedGames = 0;
    QString error;
};

// Splits a multi-game PGN text into individual PGN game chunks safely (bounded to 8 MiB / 200 games).
[[nodiscard]] inline std::vector<std::string> splitMultiGamePgn(std::string_view content, std::size_t maxGames = 200) {
    std::vector<std::string> chunks;
    std::string current;
    bool seenMovetext = false;
    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t end = content.find('\n', pos);
        const std::size_t lineEnd = (end == std::string_view::npos) ? content.size() : end + 1;
        const std::string_view line = content.substr(pos, lineEnd - pos);
        pos = lineEnd;

        std::size_t firstNonWs = 0;
        while (firstNonWs < line.size() && (line[firstNonWs] == ' ' || line[firstNonWs] == '\t' || line[firstNonWs] == '\r')) {
            ++firstNonWs;
        }
        const bool isTag = firstNonWs < line.size() && line[firstNonWs] == '[';
        const bool isBlank = firstNonWs >= line.size() || line[firstNonWs] == '\n' || line[firstNonWs] == '\r';

        if (isTag && seenMovetext && !current.empty()) {
            chunks.push_back(std::move(current));
            current.clear();
            seenMovetext = false;
            if (chunks.size() >= maxGames) break;
        }
        if (!isBlank && !isTag) seenMovetext = true;
        if (!current.empty() || !isBlank) current.append(line);
    }
    if (!current.empty() && chunks.size() < maxGames) {
        chunks.push_back(std::move(current));
    }
    return chunks;
}

[[nodiscard]] inline std::optional<BroadcastBoardSnapshot> parseBroadcastGame(
    std::string_view pgnChunk, int boardNumber, const QString& sourceFile) {
    const auto parsed = notation::parsePgn(pgnChunk);
    if (!parsed || !parsed.game) return std::nullopt;
    const auto& g = *parsed.game;
    auto tagVal = [&](std::string_view name) -> QString {
        for (const auto& t : g.tags) {
            if (t.name == name) return QString::fromStdString(t.value);
        }
        return {};
    };

    BroadcastBoardSnapshot snap;
    snap.boardNumber = boardNumber;
    snap.sourceFile = sourceFile;
    snap.event = tagVal("Event");
    snap.round = tagVal("Round");
    snap.white = tagVal("White");
    snap.black = tagVal("Black");
    snap.result = tagVal("Result");
    if (snap.result.isEmpty()) snap.result = QStringLiteral("*");
    snap.rawPgn = std::string(pgnChunk);

    chess::Position pos = g.initialPosition;
    for (const auto& ply : g.mainline.plies) {
        if (const auto san = notation::formatSan(pos, ply.move)) {
            snap.lastMoveSan = QString::fromStdString(*san);
        }
        const auto next = pos.played(ply.move);
        if (!next) break;
        pos = *next;
        ++snap.plyCount;
    }
    snap.currentPosition = pos;
    return snap;
}

[[nodiscard]] inline BroadcastLoadReport loadMultiBoardBroadcast(const QString& fileOrDirPath) {
    BroadcastLoadReport report;
    const QFileInfo fi(fileOrDirPath);
    if (!fi.exists()) {
        report.error = QStringLiteral("Broadcast path does not exist: ") + fileOrDirPath;
        return report;
    }

    constexpr qint64 kMaxBroadcastBytes = 8 * 1024 * 1024;
    QStringList pgnFiles;
    if (fi.isDir()) {
        QDir dir(fi.absoluteFilePath());
        for (const auto& name : dir.entryList({QStringLiteral("*.pgn")}, QDir::Files | QDir::Readable, QDir::Name)) {
            pgnFiles.push_back(dir.absoluteFilePath(name));
        }
    } else {
        pgnFiles.push_back(fi.absoluteFilePath());
    }

    int boardNum = 1;
    for (const auto& path : pgnFiles) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly) || f.size() > kMaxBroadcastBytes) {
            ++report.skippedGames;
            continue;
        }
        const QByteArray bytes = f.readAll();
        const auto chunks = splitMultiGamePgn({bytes.constData(), static_cast<std::size_t>(bytes.size())});
        for (const auto& chunk : chunks) {
            if (auto snap = parseBroadcastGame(chunk, boardNum, QFileInfo(path).fileName())) {
                report.boards.push_back(std::move(*snap));
                ++boardNum;
            } else {
                ++report.skippedGames;
            }
        }
    }
    return report;
}

[[nodiscard]] inline std::vector<BroadcastStandingRow> computeBroadcastStandings(
    const std::vector<BroadcastBoardSnapshot>& boards) {
    std::map<QString, BroadcastStandingRow> table;
    auto ensurePlayer = [&](const QString& name) -> BroadcastStandingRow* {
        const QString clean = name.trimmed();
        if (clean.isEmpty() || clean == QStringLiteral("?")) return nullptr;
        auto& row = table[clean];
        row.player = clean;
        return &row;
    };

    for (const auto& b : boards) {
        auto* w = ensurePlayer(b.white);
        auto* bl = ensurePlayer(b.black);
        if (b.result == QStringLiteral("1-0")) {
            if (w) { w->points += 1.0; ++w->gamesPlayed; ++w->wins; }
            if (bl) { ++bl->gamesPlayed; ++bl->losses; }
        } else if (b.result == QStringLiteral("0-1")) {
            if (w) { ++w->gamesPlayed; ++w->losses; }
            if (bl) { bl->points += 1.0; ++bl->gamesPlayed; ++bl->wins; }
        } else if (b.result == QStringLiteral("1/2-1/2")) {
            if (w) { w->points += 0.5; ++w->gamesPlayed; ++w->draws; }
            if (bl) { bl->points += 0.5; ++bl->gamesPlayed; ++bl->draws; }
        }
    }

    std::vector<BroadcastStandingRow> rows;
    rows.reserve(table.size());
    for (auto& [k, v] : table) rows.push_back(std::move(v));
    std::sort(rows.begin(), rows.end(), [](const BroadcastStandingRow& a, const BroadcastStandingRow& b) {
        if (a.points != b.points) return a.points > b.points;
        if (a.wins != b.wins) return a.wins > b.wins;
        if (a.gamesPlayed != b.gamesPlayed) return a.gamesPlayed < b.gamesPlayed;
        return a.player.compare(b.player, Qt::CaseInsensitive) < 0;
    });
    return rows;
}

[[nodiscard]] inline database::PgnImportReport archiveBroadcastToDatabase(
    const QString& databasePath, const std::vector<BroadcastBoardSnapshot>& boards) {
    database::PgnImportReport rep;
    if (databasePath.trimmed().isEmpty() || boards.empty()) return rep;

    QTemporaryFile tmp(QDir::temp().filePath(QStringLiteral("zelyra-broadcast-XXXXXX.pgn")));
    if (!tmp.open()) {
        rep.fatalError = database::DatabaseError{database::ErrorCode::InvalidPath, 0, "Could not create temporary broadcast PGN file."};
        return rep;
    }
    for (const auto& b : boards) {
        tmp.write(b.rawPgn.data(), static_cast<qint64>(b.rawPgn.size()));
        tmp.write("\n\n", 2);
    }
    tmp.flush();
    const QByteArray tmpEnc = QFile::encodeName(tmp.fileName());
    const QByteArray dbEnc = QFile::encodeName(databasePath);

    database::Database db;
    if (const auto err = db.open(std::filesystem::path(dbEnc.constData()))) {
        rep.fatalError = err;
        return rep;
    }
    database::PgnImportOptions opts;
    return db.importPgnFile(std::filesystem::path(tmpEnc.constData()), opts);
}

} // namespace zelyrachess::online
