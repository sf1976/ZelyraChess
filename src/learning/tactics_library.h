#pragma once

#include "core/chess/position.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include "learning/learning_model.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

namespace zelyrachess::learning {

// 1.5.4: Selective or full Lichess tactics import into an optional indexed local library
// with core-verified FEN & move sequences, themes, game phase, rating, and explicit attribution.

struct TacticPuzzleRecord {
    QString id;
    QString fen;            // Raw Lichess FEN (before setup move)
    QString puzzleFen;      // Core-computed FEN after setup move (side to solve)
    QStringList movesUci;   // Full move sequence: [0]=setup move, [1]=first winning reply, ...
    int rating = 1500;
    int ratingDeviation = 75;
    QStringList themes;
    QString gamePhase;      // "opening", "middlegame", "endgame"
    QString source;
    QString license;
    QString gameUrl;

    [[nodiscard]] bool validateAndPopulate(QString* errorOut = nullptr) {
        if (id.trimmed().isEmpty() || fen.trimmed().isEmpty() || movesUci.size() < 2) {
            if (errorOut) *errorOut = QStringLiteral("Puzzle requires id, FEN, and at least 2 UCI moves (setup + reply).");
            return false;
        }
        if (source.trimmed().isEmpty() || license.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Puzzle must carry explicit source and license.");
            return false;
        }
        auto pos = chess::Position::fromFen(fen.toStdString());
        if (!pos) {
            if (errorOut) *errorOut = QStringLiteral("Invalid puzzle FEN.");
            return false;
        }
        for (int i = 0; i < movesUci.size(); ++i) {
            const auto parsed = notation::parseUci(*pos, movesUci[i].trimmed().toStdString());
            if (!parsed) {
                if (errorOut) *errorOut = QStringLiteral("Illegal move in puzzle %1: %2").arg(id, movesUci[i]);
                return false;
            }
            const auto next = pos->played(*parsed);
            if (!next) {
                if (errorOut) *errorOut = QStringLiteral("Move failed legality check in puzzle %1: %2").arg(id, movesUci[i]);
                return false;
            }
            pos = *next;
            if (i == 0) {
                puzzleFen = QString::fromStdString(pos->toFen());
            }
        }
        if (gamePhase.trimmed().isEmpty()) {
            gamePhase = inferGamePhase(themes, puzzleFen);
        }
        return true;
    }

    static QString inferGamePhase(const QStringList& themes, const QString& fenStr) {
        for (const auto& t : themes) {
            const auto lower = t.toLower();
            if (lower == QStringLiteral("opening")) return QStringLiteral("opening");
            if (lower == QStringLiteral("middlegame")) return QStringLiteral("middlegame");
            if (lower == QStringLiteral("endgame")) return QStringLiteral("endgame");
        }
        // Fallback: count non-pawn, non-king pieces in board section of FEN
        const auto boardPart = fenStr.section(QLatin1Char(' '), 0, 0);
        int majorMinor = 0;
        for (const QChar c : boardPart) {
            const auto u = c.toUpper();
            if (u == QLatin1Char('Q') || u == QLatin1Char('R') || u == QLatin1Char('B') || u == QLatin1Char('N')) {
                ++majorMinor;
            }
        }
        if (majorMinor <= 6) return QStringLiteral("endgame");
        if (majorMinor >= 12) return QStringLiteral("opening");
        return QStringLiteral("middlegame");
    }

    [[nodiscard]] LearningExercise toLearningExercise(bool german) const {
        LearningExercise ex;
        ex.id = QStringLiteral("tactic-%1").arg(id);
        ex.title = german ? QStringLiteral("Taktikaufgabe %1 (Rating %2)").arg(id).arg(rating)
                          : QStringLiteral("Tactics puzzle %1 (Rating %2)").arg(id).arg(rating);
        ex.objective = german ? QStringLiteral("Finde den besten Zug (%1 · Themen: %2)")
                                    .arg(gamePhase, themes.join(QStringLiteral(", ")))
                              : QStringLiteral("Find the best move (%1 · Themes: %2)")
                                    .arg(gamePhase, themes.join(QStringLiteral(", ")));
        ex.fen = puzzleFen;
        if (movesUci.size() >= 2) {
            ex.acceptedMovesUci = {movesUci[1]};
        }
        ex.exerciseKind = QStringLiteral("move");
        ex.topic = themes.isEmpty() ? QStringLiteral("tactics") : themes.front();
        if (rating < 1100) ex.difficulty = 1;
        else if (rating < 1400) ex.difficulty = 2;
        else if (rating < 1700) ex.difficulty = 3;
        else if (rating < 2000) ex.difficulty = 4;
        else ex.difficulty = 5;
        ex.explanation = german
            ? QStringLiteral("Lösung: %1 (Vollständige Variante: %2)").arg(movesUci.value(1), movesUci.mid(1).join(QLatin1Char(' ')))
            : QStringLiteral("Solution: %1 (Full line: %2)").arg(movesUci.value(1), movesUci.mid(1).join(QLatin1Char(' ')));
        ex.source = source;
        ex.license = license;
        ex.language = german ? QStringLiteral("de") : QStringLiteral("en");
        ex.dataVersion = QStringLiteral("1.0.0");
        return ex;
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray movesArr;
        for (const auto& m : movesUci) movesArr.append(m);
        QJsonArray themesArr;
        for (const auto& t : themes) themesArr.append(t);
        return QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("fen"), fen},
            {QStringLiteral("puzzleFen"), puzzleFen},
            {QStringLiteral("movesUci"), movesArr},
            {QStringLiteral("rating"), rating},
            {QStringLiteral("ratingDeviation"), ratingDeviation},
            {QStringLiteral("themes"), themesArr},
            {QStringLiteral("gamePhase"), gamePhase},
            {QStringLiteral("source"), source},
            {QStringLiteral("license"), license},
            {QStringLiteral("gameUrl"), gameUrl},
        };
    }

    static bool fromJson(const QJsonObject& obj, TacticPuzzleRecord& out) {
        TacticPuzzleRecord r;
        r.id = obj.value(QStringLiteral("id")).toString();
        r.fen = obj.value(QStringLiteral("fen")).toString();
        r.puzzleFen = obj.value(QStringLiteral("puzzleFen")).toString();
        for (const auto& m : obj.value(QStringLiteral("movesUci")).toArray()) {
            if (m.isString()) r.movesUci.push_back(m.toString());
        }
        r.rating = obj.value(QStringLiteral("rating")).toInt(1500);
        r.ratingDeviation = obj.value(QStringLiteral("ratingDeviation")).toInt(75);
        for (const auto& t : obj.value(QStringLiteral("themes")).toArray()) {
            if (t.isString()) r.themes.push_back(t.toString());
        }
        r.gamePhase = obj.value(QStringLiteral("gamePhase")).toString();
        r.source = obj.value(QStringLiteral("source")).toString();
        r.license = obj.value(QStringLiteral("license")).toString();
        r.gameUrl = obj.value(QStringLiteral("gameUrl")).toString();
        if (!r.validateAndPopulate()) return false;
        out = std::move(r);
        return true;
    }
};

struct TacticImportFilter {
    int minRating = 0;
    int maxRating = 4000;
    QStringList requiredThemes; // Empty = accept any theme
    QString gamePhase;          // Empty = accept any phase
    std::size_t maxCount = 0;   // 0 = unlimited
};

struct TacticImportSummary {
    std::size_t imported = 0;
    std::size_t skippedByFilter = 0;
    std::size_t rejectedInvalid = 0;
};

class IndexedTacticsLibrary final {
public:
    static constexpr int kFormatVersion = 1;

    explicit IndexedTacticsLibrary(QString filePath) : filePath_(std::move(filePath)) {}

    bool load() {
        puzzles_.clear();
        rebuildIndexes();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 64 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;
        for (const auto& item : root.value(QStringLiteral("puzzles")).toArray()) {
            TacticPuzzleRecord rec;
            if (item.isObject() && TacticPuzzleRecord::fromJson(item.toObject(), rec)) {
                puzzles_.push_back(std::move(rec));
            }
        }
        rebuildIndexes();
        return true;
    }

    // Selective or full import from Lichess puzzle CSV format:
    // PuzzleId,FEN,Moves,Rating,RatingDeviation,Popularity,NbPlays,Themes,GameUrl[,OpeningTags]
    TacticImportSummary importLichessCsvText(
        const QString& csvText,
        const TacticImportFilter& filter = {},
        const QString& source = QStringLiteral("Lichess Open Puzzle Database"),
        const QString& license = QStringLiteral("CC0-1.0")) {
        TacticImportSummary summary;
        QString copy = csvText;
        QTextStream stream(&copy);
        bool firstLine = true;
        while (!stream.atEnd()) {
            const auto line = stream.readLine().trimmed();
            if (line.isEmpty()) continue;
            if (firstLine && line.startsWith(QStringLiteral("PuzzleId"), Qt::CaseInsensitive)) {
                firstLine = false;
                continue;
            }
            firstLine = false;
            if (filter.maxCount > 0 && summary.imported >= filter.maxCount) break;

            const auto cols = line.split(QLatin1Char(','));
            if (cols.size() < 8) {
                ++summary.rejectedInvalid;
                continue;
            }
            TacticPuzzleRecord rec;
            rec.id = cols[0].trimmed();
            rec.fen = cols[1].trimmed();
            rec.movesUci = cols[2].trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
            bool okRating = false;
            rec.rating = cols[3].trimmed().toInt(&okRating);
            if (!okRating) rec.rating = 1500;
            rec.ratingDeviation = cols[4].trimmed().toInt();
            rec.themes = cols[7].trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
            rec.gameUrl = cols.size() > 8 ? cols[8].trimmed() : QString();
            rec.source = source;
            rec.license = license;

            // Validate against chess core first
            if (!rec.validateAndPopulate()) {
                ++summary.rejectedInvalid;
                continue;
            }

            // Apply selective filters
            if (rec.rating < filter.minRating || rec.rating > filter.maxRating) {
                ++summary.skippedByFilter;
                continue;
            }
            if (!filter.gamePhase.isEmpty() && rec.gamePhase != filter.gamePhase) {
                ++summary.skippedByFilter;
                continue;
            }
            if (!filter.requiredThemes.isEmpty()) {
                bool hasTheme = false;
                for (const auto& req : filter.requiredThemes) {
                    if (rec.themes.contains(req, Qt::CaseInsensitive)) {
                        hasTheme = true;
                        break;
                    }
                }
                if (!hasTheme) {
                    ++summary.skippedByFilter;
                    continue;
                }
            }

            // Deduplicate by puzzle ID
            if (idToIndex_.find(rec.id.toStdString()) == idToIndex_.end()) {
                puzzles_.push_back(std::move(rec));
                ++summary.imported;
            }
        }
        rebuildIndexes();
        (void)persist();
        return summary;
    }

    TacticImportSummary importLichessCsvFile(
        const QString& csvPath,
        const TacticImportFilter& filter = {},
        const QString& source = QStringLiteral("Lichess Open Puzzle Database"),
        const QString& license = QStringLiteral("CC0-1.0")) {
        QFile file(csvPath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
        return importLichessCsvText(QString::fromUtf8(file.readAll()), filter, source, license);
    }

    // Import EPD tactics packs (e.g. Lichess 500 Tactics CC0 EPD from zelyra.eu):
    // <4-field FEN> bm <SAN>; id "<PuzzleId>";
    TacticImportSummary importEpdText(
        const QString& epdText,
        const QString& source = QStringLiteral("Lichess Open Puzzle Database (EPD)"),
        const QString& license = QStringLiteral("CC0-1.0")) {
        TacticImportSummary summary;
        QString copy = epdText;
        QTextStream stream(&copy);
        int seq = 1;
        while (!stream.atEnd()) {
            const auto line = stream.readLine().trimmed();
            if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;
            const auto parts = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (parts.size() < 6) {
                ++summary.rejectedInvalid;
                continue;
            }
            const QString fenStr = parts.mid(0, 4).join(QLatin1Char(' ')) + QStringLiteral(" 0 1");
            const auto pos = chess::Position::fromFen(fenStr.toStdString());
            if (!pos) {
                ++summary.rejectedInvalid;
                continue;
            }
            const int bmIdx = line.indexOf(QStringLiteral(" bm "));
            if (bmIdx < 0) {
                ++summary.rejectedInvalid;
                continue;
            }
            QString bmRest = line.mid(bmIdx + 4);
            const int semi = bmRest.indexOf(QLatin1Char(';'));
            if (semi >= 0) bmRest = bmRest.left(semi);
            const QString sanMove = bmRest.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts).value(0);
            const auto parsedMove = notation::parseSan(*pos, sanMove.toStdString());
            if (!parsedMove || !pos->played(*parsedMove)) {
                ++summary.rejectedInvalid;
                continue;
            }
            const auto uciOpt = notation::formatUci(*pos, *parsedMove);
            if (!uciOpt) {
                ++summary.rejectedInvalid;
                continue;
            }
            QString puzzleId = QStringLiteral("epd-%1").arg(seq++);
            const int idIdx = line.indexOf(QStringLiteral("id \""));
            if (idIdx >= 0) {
                const int endQ = line.indexOf(QLatin1Char('"'), idIdx + 4);
                if (endQ > idIdx + 4) puzzleId = line.mid(idIdx + 4, endQ - (idIdx + 4)).trimmed();
            }
            if (idToIndex_.find(puzzleId.toStdString()) != idToIndex_.end()) continue;

            TacticPuzzleRecord rec;
            rec.id = puzzleId;
            rec.fen = QString::fromStdString(pos->toFen());
            rec.puzzleFen = rec.fen;
            rec.movesUci = {QStringLiteral("0000"), QString::fromStdString(*uciOpt)};
            rec.rating = 1500;
            rec.themes = {QStringLiteral("tactics")};
            rec.gamePhase = TacticPuzzleRecord::inferGamePhase(rec.themes, rec.puzzleFen);
            rec.source = source;
            rec.license = license;
            puzzles_.push_back(std::move(rec));
            ++summary.imported;
        }
        rebuildIndexes();
        (void)persist();
        return summary;
    }

    [[nodiscard]] std::size_t size() const { return puzzles_.size(); }

    [[nodiscard]] QStringList availableThemes() const {
        QStringList out;
        for (const auto& [theme, indices] : themeIndex_) {
            out.push_back(QString::fromStdString(theme));
        }
        std::sort(out.begin(), out.end());
        return out;
    }

    [[nodiscard]] std::vector<TacticPuzzleRecord> query(
        const QString& theme = {},
        const QString& gamePhase = {},
        int minRating = 0,
        int maxRating = 4000,
        std::size_t limit = 50) const {
        std::vector<TacticPuzzleRecord> result;
        auto consider = [&](const TacticPuzzleRecord& rec) {
            if (rec.rating < minRating || rec.rating > maxRating) return;
            if (!gamePhase.isEmpty() && rec.gamePhase != gamePhase) return;
            result.push_back(rec);
        };
        if (!theme.trimmed().isEmpty()) {
            const auto it = themeIndex_.find(theme.trimmed().toLower().toStdString());
            if (it != themeIndex_.end()) {
                for (const std::size_t idx : it->second) {
                    consider(puzzles_[idx]);
                    if (limit > 0 && result.size() >= limit) break;
                }
            }
        } else {
            for (const auto& rec : puzzles_) {
                consider(rec);
                if (limit > 0 && result.size() >= limit) break;
            }
        }
        return result;
    }

private:
    void rebuildIndexes() {
        idToIndex_.clear();
        themeIndex_.clear();
        for (std::size_t i = 0; i < puzzles_.size(); ++i) {
            idToIndex_[puzzles_[i].id.toStdString()] = i;
            for (const auto& t : puzzles_[i].themes) {
                themeIndex_[t.trimmed().toLower().toStdString()].push_back(i);
            }
        }
    }

    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray arr;
        for (const auto& p : puzzles_) arr.append(p.toJson());
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("puzzles"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    std::vector<TacticPuzzleRecord> puzzles_;
    std::unordered_map<std::string, std::size_t> idToIndex_;
    std::unordered_map<std::string, std::vector<std::size_t>> themeIndex_;
};

} // namespace zelyrachess::learning
