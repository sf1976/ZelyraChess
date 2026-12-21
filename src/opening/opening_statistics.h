#pragma once

#include "core/chess/position.h"
#include "core/notation/pgn.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::opening {

struct LocalGameSummary {
    QString sourceLabel; // database or file name
    QString white;
    QString black;
    QString result;      // "1-0", "0-1", "1/2-1/2", "*"
    QString date;        // "YYYY.MM.DD" or "YYYY"
    int whiteElo = 0;
    int blackElo = 0;
    QString timeControl; // e.g. "600+0", "300+3"
    QString pgn;
};

// 1.4.10: Opening tree filter (database, date range, Elo, time control)
struct OpeningTreeFilter {
    QString sourceFilter;
    QString dateFrom;
    QString dateTo;
    int minElo = 0;
    int maxElo = 0;
    QString timeControlFilter;
};

struct OpeningTreeMoveStats {
    QString moveUci;
    QString moveSan;
    std::size_t games = 0;
    std::size_t whiteWins = 0;
    std::size_t draws = 0;
    std::size_t blackWins = 0;
    double averageElo = 0.0;
};

struct OpeningTreeReport {
    QString positionFen;
    QString sourceAttribution;
    std::size_t totalSampleSize = 0;
    std::size_t matchedGames = 0;
    std::vector<OpeningTreeMoveStats> moves;
    QString separationNotice = QStringLiteral("Database statistics only — strictly separated from engine evaluations.");
};

namespace detail {
inline QString normalizeDate(QString d) {
    d.replace(QLatin1Char('.'), QLatin1Char('-'));
    return d.trimmed();
}

inline bool matchesFilter(const LocalGameSummary& g, const OpeningTreeFilter& f) {
    if (!f.sourceFilter.trimmed().isEmpty()
        && !g.sourceLabel.contains(f.sourceFilter.trimmed(), Qt::CaseInsensitive)) {
        return false;
    }
    const auto normDate = normalizeDate(g.date);
    if (!f.dateFrom.trimmed().isEmpty() && !normDate.isEmpty() && normDate < normalizeDate(f.dateFrom)) {
        return false;
    }
    if (!f.dateTo.trimmed().isEmpty() && !normDate.isEmpty() && normDate > normalizeDate(f.dateTo)) {
        return false;
    }
    const int avgElo = (g.whiteElo > 0 && g.blackElo > 0)
        ? (g.whiteElo + g.blackElo) / 2
        : std::max(g.whiteElo, g.blackElo);
    if (f.minElo > 0 && (avgElo == 0 || avgElo < f.minElo)) return false;
    if (f.maxElo > 0 && avgElo > f.maxElo) return false;
    if (!f.timeControlFilter.trimmed().isEmpty()
        && !g.timeControl.contains(f.timeControlFilter.trimmed(), Qt::CaseInsensitive)) {
        return false;
    }
    return true;
}

inline QString positionKeyWithoutClocks(const chess::Position& pos) {
    const auto fen = QString::fromStdString(pos.toFen());
    const auto parts = fen.split(QLatin1Char(' '));
    return parts.size() >= 4 ? parts.mid(0, 4).join(QLatin1Char(' ')) : fen;
}

inline QString fenKeyWithoutClocks(const QString& fen) {
    const auto parts = fen.trimmed().split(QLatin1Char(' '));
    return parts.size() >= 4 ? parts.mid(0, 4).join(QLatin1Char(' ')) : fen.trimmed();
}
} // namespace detail

// 1.4.10: Opening tree statistics separated by database, period, Elo, and time control.
inline OpeningTreeReport buildOpeningTreeStats(const std::vector<LocalGameSummary>& games,
                                               const QString& targetFen,
                                               const OpeningTreeFilter& filter = {}) {
    OpeningTreeReport report;
    report.positionFen = targetFen;
    const QString targetKey = detail::fenKeyWithoutClocks(targetFen);

    struct Accum {
        QString san;
        std::size_t games = 0;
        std::size_t whiteWins = 0;
        std::size_t draws = 0;
        std::size_t blackWins = 0;
        double eloSum = 0.0;
        std::size_t eloCount = 0;
    };
    std::map<QString, Accum> byMove;
    QStringList sources;

    for (const auto& g : games) {
        if (!detail::matchesFilter(g, filter)) continue;
        ++report.matchedGames;
        if (!g.sourceLabel.isEmpty() && !sources.contains(g.sourceLabel)) {
            sources.push_back(g.sourceLabel);
        }
        const auto parsed = notation::parsePgn(g.pgn.toStdString());
        if (!parsed.game) continue;
        const auto& pgnGame = *parsed.game;
        auto pos = pgnGame.initialPosition;
        for (const auto& node : pgnGame.mainline.plies) {
            if (detail::positionKeyWithoutClocks(pos) == targetKey) {
                const auto uci = notation::formatUci(pos, node.move);
                if (uci) {
                    const auto qUci = QString::fromStdString(*uci);
                    auto& acc = byMove[qUci];
                    if (acc.san.isEmpty()) acc.san = QString::fromStdString(notation::formatSan(pos, node.move).value_or(*uci));
                    ++acc.games;
                    if (g.result == QStringLiteral("1-0")) ++acc.whiteWins;
                    else if (g.result == QStringLiteral("1/2-1/2")) ++acc.draws;
                    else if (g.result == QStringLiteral("0-1")) ++acc.blackWins;
                    if (g.whiteElo > 0 && g.blackElo > 0) {
                        acc.eloSum += static_cast<double>(g.whiteElo + g.blackElo) / 2.0;
                        ++acc.eloCount;
                    }
                    ++report.totalSampleSize;
                }
                break;
            }
            const auto next = pos.played(node.move);
            if (!next) break;
            pos = *next;
        }
    }

    report.sourceAttribution = sources.isEmpty() ? QStringLiteral("Local selection") : sources.join(QStringLiteral(", "));
    for (const auto& [uci, acc] : byMove) {
        OpeningTreeMoveStats st;
        st.moveUci = uci;
        st.moveSan = acc.san.isEmpty() ? uci : acc.san;
        st.games = acc.games;
        st.whiteWins = acc.whiteWins;
        st.draws = acc.draws;
        st.blackWins = acc.blackWins;
        st.averageElo = acc.eloCount > 0 ? (acc.eloSum / static_cast<double>(acc.eloCount)) : 0.0;
        report.moves.push_back(std::move(st));
    }
    std::sort(report.moves.begin(), report.moves.end(),
        [](const auto& a, const auto& b) { return a.games > b.games; });
    return report;
}

// 1.4.6: Build repertoire statistics from own games (frequency, results, sample size, source separated).
struct OwnRepertoireEntry {
    std::size_t ply = 0;
    QString moveUci;
    QString moveSan;
    std::size_t frequency = 0;
    std::size_t wins = 0;
    std::size_t draws = 0;
    std::size_t losses = 0;
    QString sourceLabel;
};

struct OwnRepertoireReport {
    QString playerName;
    char side = 'w';
    std::size_t sampleSize = 0;
    QString sourceAttribution;
    std::vector<OwnRepertoireEntry> entries;
};

inline OwnRepertoireReport buildRepertoireFromOwnGames(const std::vector<LocalGameSummary>& ownGames,
                                                       const QString& playerName,
                                                       char side,
                                                       std::size_t maxPly = 16) {
    OwnRepertoireReport report;
    report.playerName = playerName;
    report.side = (side == 'b') ? 'b' : 'w';
    std::map<std::pair<std::size_t, QString>, OwnRepertoireEntry> table;
    QStringList sources;

    for (const auto& g : ownGames) {
        const bool matchWhite = (report.side == 'w') && (playerName.isEmpty() || g.white.compare(playerName, Qt::CaseInsensitive) == 0);
        const bool matchBlack = (report.side == 'b') && (playerName.isEmpty() || g.black.compare(playerName, Qt::CaseInsensitive) == 0);
        if (!matchWhite && !matchBlack) continue;
        ++report.sampleSize;
        if (!g.sourceLabel.isEmpty() && !sources.contains(g.sourceLabel)) sources.push_back(g.sourceLabel);

        const auto parsed = notation::parsePgn(g.pgn.toStdString());
        if (!parsed.game) continue;
        const auto& pgnGame = *parsed.game;
        auto pos = pgnGame.initialPosition;
        std::size_t ply = 0;
        for (const auto& node : pgnGame.mainline.plies) {
            ++ply;
            if (ply > maxPly) break;
            if (pos.sideToMove() == report.side) {
                const auto uci = notation::formatUci(pos, node.move);
                if (uci) {
                    const auto qUci = QString::fromStdString(*uci);
                    auto& e = table[std::pair<std::size_t, QString>{ply, qUci}];
                    e.ply = ply;
                    e.moveUci = qUci;
                    if (e.moveSan.isEmpty()) e.moveSan = QString::fromStdString(notation::formatSan(pos, node.move).value_or(*uci));
                    ++e.frequency;
                    if ((report.side == 'w' && g.result == QStringLiteral("1-0"))
                        || (report.side == 'b' && g.result == QStringLiteral("0-1"))) ++e.wins;
                    else if (g.result == QStringLiteral("1/2-1/2")) ++e.draws;
                    else if ((report.side == 'w' && g.result == QStringLiteral("0-1"))
                        || (report.side == 'b' && g.result == QStringLiteral("1-0"))) ++e.losses;
                    e.sourceLabel = g.sourceLabel;
                }
            }
            const auto next = pos.played(node.move);
            if (!next) break;
            pos = *next;
        }
    }

    report.sourceAttribution = sources.isEmpty() ? QStringLiteral("Own local games") : sources.join(QStringLiteral(", "));
    for (auto& [key, entry] : table) report.entries.push_back(std::move(entry));
    std::sort(report.entries.begin(), report.entries.end(), [](const auto& a, const auto& b) {
        if (a.ply != b.ply) return a.ply < b.ply;
        return a.frequency > b.frequency;
    });
    return report;
}

// 1.4.7: Opponent report strictly from explicitly selected local games.
struct ExplicitOpponentReport {
    QString opponentName;
    std::size_t explicitGamesProvided = 0;
    OwnRepertoireReport asWhite;
    OwnRepertoireReport asBlack;
    QString scopeNotice = QStringLiteral("Generated exclusively from explicitly selected local games.");
};

inline ExplicitOpponentReport buildExplicitOpponentReport(const std::vector<LocalGameSummary>& explicitlySelectedGames,
                                                          const QString& opponentName,
                                                          std::size_t maxPly = 16) {
    ExplicitOpponentReport report;
    report.opponentName = opponentName;
    report.explicitGamesProvided = explicitlySelectedGames.size();
    report.asWhite = buildRepertoireFromOwnGames(explicitlySelectedGames, opponentName, 'w', maxPly);
    report.asBlack = buildRepertoireFromOwnGames(explicitlySelectedGames, opponentName, 'b', maxPly);
    return report;
}

// 1.4.3: Opening book learning & configurable book depth (kept distinct from static Polyglot weights).
struct BookLearningStat {
    QString positionKey;
    QString moveUci;
    std::size_t wins = 0;
    std::size_t draws = 0;
    std::size_t losses = 0;

    [[nodiscard]] std::size_t total() const { return wins + draws + losses; }
    [[nodiscard]] double observedScore() const {
        return total() == 0 ? 0.5 : (static_cast<double>(wins) + 0.5 * static_cast<double>(draws)) / static_cast<double>(total());
    }
};

class OpeningBookLearner final {
public:
    static constexpr int kFormatVersion = 1;

    explicit OpeningBookLearner(QString filePath, std::size_t maxBookPly = 16)
        : filePath_(std::move(filePath)), maxBookPly_(std::clamp<std::size_t>(maxBookPly, 1, 60)) {}

    void setMaxBookPly(std::size_t maxPly) { maxBookPly_ = std::clamp<std::size_t>(maxPly, 1, 60); }
    [[nodiscard]] std::size_t maxBookPly() const { return maxBookPly_; }
    [[nodiscard]] bool withinBookDepth(std::size_t ply) const { return ply > 0 && ply <= maxBookPly_; }

    bool load() {
        stats_.clear();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;
        maxBookPly_ = std::clamp<std::size_t>(static_cast<std::size_t>(root.value(QStringLiteral("maxBookPly")).toInt(16)), 1, 60);
        for (const auto& item : root.value(QStringLiteral("entries")).toArray()) {
            const auto obj = item.toObject();
            BookLearningStat st;
            st.positionKey = obj.value(QStringLiteral("positionKey")).toString();
            st.moveUci = obj.value(QStringLiteral("moveUci")).toString();
            st.wins = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("wins")).toInt(0)));
            st.draws = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("draws")).toInt(0)));
            st.losses = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("losses")).toInt(0)));
            if (!st.positionKey.isEmpty() && !st.moveUci.isEmpty()) {
                stats_[{st.positionKey, st.moveUci}] = st;
            }
        }
        return true;
    }

    bool recordObservedOutcome(std::size_t ply, const QString& positionFen, const QString& moveUci, int outcomeScore) {
        if (!withinBookDepth(ply) || positionFen.trimmed().isEmpty() || moveUci.trimmed().isEmpty()) return false;
        const auto key = detail::fenKeyWithoutClocks(positionFen);
        auto& st = stats_[{key, moveUci.trimmed().toLower()}];
        st.positionKey = key;
        st.moveUci = moveUci.trimmed().toLower();
        if (outcomeScore > 0) ++st.wins;
        else if (outcomeScore == 0) ++st.draws;
        else ++st.losses;
        return persist();
    }

    [[nodiscard]] std::optional<BookLearningStat> lookup(const QString& positionFen, const QString& moveUci) const {
        const auto key = detail::fenKeyWithoutClocks(positionFen);
        const auto it = stats_.find({key, moveUci.trimmed().toLower()});
        return it == stats_.end() ? std::nullopt : std::optional<BookLearningStat>(it->second);
    }

    [[nodiscard]] std::size_t entryCount() const { return stats_.size(); }

private:
    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray arr;
        for (const auto& [k, st] : stats_) {
            arr.append(QJsonObject{
                {QStringLiteral("positionKey"), st.positionKey},
                {QStringLiteral("moveUci"), st.moveUci},
                {QStringLiteral("wins"), static_cast<int>(st.wins)},
                {QStringLiteral("draws"), static_cast<int>(st.draws)},
                {QStringLiteral("losses"), static_cast<int>(st.losses)},
            });
        }
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("maxBookPly"), static_cast<int>(maxBookPly_)},
            {QStringLiteral("separatedFromStaticBookWeights"), true},
            {QStringLiteral("entries"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    std::size_t maxBookPly_ = 16;
    std::map<std::pair<QString, QString>, BookLearningStat> stats_;
};

} // namespace zelyrachess::opening
