#pragma once

#include "core/game/game.h"
#include "core/notation/pgn.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// 1.5.7: Interactive historical teaching games & study texts with chapters,
// variations, commentary, bookmarks, and separate private learner notes.

struct HistoricalLessonChapter {
    QString title;
    int plyIndex = 0;       // 0-based ply index along the main line
    QString commentary;
    QString variationSan;   // Optional instructive side variation in SAN
};

struct HistoricalGameLesson {
    QString id;
    QString title;
    QString players;
    QString event;
    int year = 0;
    QString pgn;
    QString source;
    QString license;
    QString summary;
    std::vector<HistoricalLessonChapter> chapters;

    [[nodiscard]] bool parseToGame(game::Game& outGame, QString* errorOut = nullptr) const {
        if (source.trimmed().isEmpty() || license.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Historical lesson must declare explicit source and license.");
            return false;
        }
        const auto parsed = notation::parsePgn(pgn.toStdString());
        if (!parsed.game) {
            if (errorOut) *errorOut = QStringLiteral("Failed to parse historical lesson PGN.");
            return false;
        }
        const auto startPos = chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        if (!startPos) return false;
        game::Game g(*startPos);
        std::string whiteTag, blackTag;
        for (const auto& tag : parsed.game->tags) {
            if (tag.name == "White") whiteTag = tag.value;
            else if (tag.name == "Black") blackTag = tag.value;
        }
        if (!whiteTag.empty() || !blackTag.empty()) {
            (void)g.setPlayerNames(whiteTag.empty() ? "?" : whiteTag, blackTag.empty() ? "?" : blackTag);
        }
        for (const auto& ply : parsed.game->mainline.plies) {
            if (!g.play(ply.move)) {
                if (errorOut) *errorOut = QStringLiteral("Historical lesson PGN contains an illegal move.");
                return false;
            }
        }
        outGame = std::move(g);
        return true;
    }
};

struct HistoricalLessonNote {
    QString lessonId;
    int plyIndex = 0;
    bool bookmarked = false;
    QString privateNote;
    QString updatedUtc;
};

// Stores user bookmarks and private notes strictly separate from source lesson material.
class HistoricalLessonNoteStore final {
public:
    static constexpr int kFormatVersion = 1;

    explicit HistoricalLessonNoteStore(QString filePath) : filePath_(std::move(filePath)) {}

    bool load() {
        notes_.clear();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;
        for (const auto& item : root.value(QStringLiteral("notes")).toArray()) {
            const auto obj = item.toObject();
            HistoricalLessonNote n;
            n.lessonId = obj.value(QStringLiteral("lessonId")).toString();
            n.plyIndex = std::max(0, obj.value(QStringLiteral("plyIndex")).toInt(0));
            n.bookmarked = obj.value(QStringLiteral("bookmarked")).toBool(false);
            n.privateNote = obj.value(QStringLiteral("privateNote")).toString();
            n.updatedUtc = obj.value(QStringLiteral("updatedUtc")).toString();
            if (!n.lessonId.isEmpty()) {
                notes_[std::pair<QString, int>{n.lessonId, n.plyIndex}] = std::move(n);
            }
        }
        return true;
    }

    bool saveNote(const QString& lessonId, int plyIndex, bool bookmarked, const QString& privateNote) {
        if (lessonId.trimmed().isEmpty() || plyIndex < 0) return false;
        const auto key = std::pair<QString, int>{lessonId, plyIndex};
        if (!bookmarked && privateNote.trimmed().isEmpty()) {
            notes_.erase(key);
        } else {
            HistoricalLessonNote n;
            n.lessonId = lessonId;
            n.plyIndex = plyIndex;
            n.bookmarked = bookmarked;
            n.privateNote = privateNote;
            n.updatedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
            notes_[key] = std::move(n);
        }
        return persist();
    }

    [[nodiscard]] std::optional<HistoricalLessonNote> lookup(const QString& lessonId, int plyIndex) const {
        const auto it = notes_.find(std::pair<QString, int>{lessonId, plyIndex});
        return it == notes_.end() ? std::nullopt : std::optional<HistoricalLessonNote>(it->second);
    }

    [[nodiscard]] std::vector<HistoricalLessonNote> bookmarksFor(const QString& lessonId) const {
        std::vector<HistoricalLessonNote> out;
        for (const auto& [k, n] : notes_) {
            if (k.first == lessonId && n.bookmarked) out.push_back(n);
        }
        return out;
    }

private:
    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray arr;
        for (const auto& [k, n] : notes_) {
            arr.append(QJsonObject{
                {QStringLiteral("lessonId"), n.lessonId},
                {QStringLiteral("plyIndex"), n.plyIndex},
                {QStringLiteral("bookmarked"), n.bookmarked},
                {QStringLiteral("privateNote"), n.privateNote},
                {QStringLiteral("updatedUtc"), n.updatedUtc},
            });
        }
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("notes"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    std::map<std::pair<QString, int>, HistoricalLessonNote> notes_;
};

inline std::vector<HistoricalGameLesson> builtInHistoricalLessons(bool german) {
    std::vector<HistoricalGameLesson> lessons;

    // 1. The Opera Game (Morphy vs. Duke Karl & Count Isouard, Paris 1858)
    {
        HistoricalGameLesson opera;
        opera.id = QStringLiteral("hist-opera-1858");
        opera.title = german ? QStringLiteral("Die Opernpartie (1858): Entwicklung & Figurenspiel")
                             : QStringLiteral("The Opera Game (1858): Development & Piece Activity");
        opera.players = QStringLiteral("Paul Morphy – Herzog Karl & Graf Isouard");
        opera.event = QStringLiteral("Paris (Théâtre Italien)");
        opera.year = 1858;
        opera.source = QStringLiteral("Historical Chess Record (Paris 1858)");
        opera.license = QStringLiteral("Public Domain (historical game moves) / CC-BY-SA-4.0 (commentary)");
        opera.pgn = QStringLiteral(
            "[Event \"Paris Opera\"]\n"
            "[White \"Paul Morphy\"]\n"
            "[Black \"Duke Karl / Count Isouard\"]\n"
            "[Date \"1858.??.??\"]\n"
            "[Result \"1-0\"]\n\n"
            "1. e4 e5 2. Nf3 d6 3. d4 Bg4 4. dxe5 Bxf3 5. Qxf3 dxe5 6. Bc4 Nf6 "
            "7. Qb3 Qe7 8. Nc3 c6 9. Bg5 b5 10. Nxb5 cxb5 11. Bxb5+ Nbd7 "
            "12. O-O-O Rd8 13. Rxd7 Rxd7 14. Rd1 Qe6 15. Bxd7+ Nxd7 "
            "16. Qb8+ Nxb8 17. Rd8# 1-0");
        opera.summary = german
            ? QStringLiteral("Das wohl berühmteste Lehrbeispiel für schnellen Entwicklungsvorsprung, Fesselungen und harmonisches Zusammenspiel aller Figuren.")
            : QStringLiteral("The classic teaching masterpiece illustrating rapid development, pins, and full piece harmony.");
        opera.chapters = {
            {
                german ? QStringLiteral("1. Entwicklungsvorsprung (Zug 7: Db3)") : QStringLiteral("1. Lead in development (Move 7: Qb3)"),
                13,
                german ? QStringLiteral("Morphy greift gleichzeitig f7 und b7 an und zwingt die schwarze Dame in eine passive Verteidigungsrolle.")
                       : QStringLiteral("Morphy simultaneously targets f7 and b7, forcing Black's queen into a passive defensive role."),
                QStringLiteral("7...Qd7 8. Qxb7 Qc6 9. Bb5")
            },
            {
                german ? QStringLiteral("2. Das Figurenopfer 10. Sxb5!") : QStringLiteral("2. The knight sacrifice 10. Nxb5!"),
                19,
                german ? QStringLiteral("Statt den Läufer zurückzuziehen, opfert Weiß den Springer, reißt die d-Linie auf und hält den schwarzen König im Zentrum fest.")
                       : QStringLiteral("Instead of retreating the bishop, White sacrifices the knight to rip open the d-file and trap Black's king in the center."),
                QStringLiteral("10. Bb3?! allows Black to consolidate")
            },
            {
                german ? QStringLiteral("3. Die tödliche Fesselung 13. Txd7!") : QStringLiteral("3. The decisive pin 13. Rxd7!"),
                25,
                german ? QStringLiteral("Durch 12. 0-0-0 und 13. Txd7 bringt Weiß den letzten Turm ins Spiel – der Turm auf d7 bleibt vollständig gefesselt.")
                       : QStringLiteral("With 12. O-O-O and 13. Rxd7, White brings the last rook into the attack while keeping d7 paralyzed."),
                QStringLiteral("14. Rd1 Qe6 15. Bxd7+ Nxd7")
            },
            {
                german ? QStringLiteral("4. Damenopfer 16. Db8+! & Matt Td8#") : QStringLiteral("4. Queen sacrifice 16. Qb8+! & Rd8#"),
                31,
                german ? QStringLiteral("Das elegante Damenopfer lenkt den Springer d7 ab und ermöglicht das Grundreihenmatt mit Turm und Läufer.")
                       : QStringLiteral("The elegant queen sacrifice deflects the d7 knight and delivers checkmate with rook and bishop."),
                QStringLiteral("16. Qb8+ Nxb8 17. Rd8#")
            },
        };
        lessons.push_back(std::move(opera));
    }

    // 2. Légal's Mate (Sire de Légal vs. Saint Brie, Paris 1750)
    {
        HistoricalGameLesson legal;
        legal.id = QStringLiteral("hist-legal-1750");
        legal.title = german ? QStringLiteral("Das Seekadettenmatt (Légal 1750)")
                             : QStringLiteral("Légal's Mate (Paris 1750)");
        legal.players = QStringLiteral("Sire de Légal – Saint Brie");
        legal.event = QStringLiteral("Paris (Café de la Régence)");
        legal.year = 1750;
        legal.source = QStringLiteral("Historical Chess Record (Paris 1750)");
        legal.license = QStringLiteral("Public Domain (historical game moves) / CC-BY-SA-4.0 (commentary)");
        legal.pgn = QStringLiteral(
            "[Event \"Paris\"]\n"
            "[White \"Sire de Legal\"]\n"
            "[Black \"Saint Brie\"]\n"
            "[Date \"1750.??.??\"]\n"
            "[Result \"1-0\"]\n\n"
            "1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. Nc3 g6 5. Nxe5 Bxd1 6. Bxf7+ Ke7 7. Nd5# 1-0");
        legal.summary = german
            ? QStringLiteral("Ein zeitloses taktisches Motiv: Die relative Fesselung des Springers f3 wird mit einem überraschenden Damenopfer widerlegt.")
            : QStringLiteral("A timeless tactical motif refuting the relative pin on the f3 knight with a surprise queen sacrifice.");
        legal.chapters = {
            {
                german ? QStringLiteral("1. Die relative Fesselung (3...Lg4)") : QStringLiteral("1. The relative pin (3...Bg4)"),
                6,
                german ? QStringLiteral("Schwarz fesselt den Springer f3 gegen die Dame, vernachlässigt aber die eigene Entwicklung und das schwache Feld f7.")
                       : QStringLiteral("Black pins the f3 knight against the queen while neglecting development and the vulnerable f7 square."),
                QStringLiteral("4...Nc6! prevents the tactic")
            },
            {
                german ? QStringLiteral("2. Das Damenopfer 5. Sxe5!") : QStringLiteral("2. The queen sacrifice 5. Nxe5!"),
                9,
                german ? QStringLiteral("Nimmt Schwarz die Dame (5...Lxd1), folgt das erzwungene zweizügige Matt mit drei Leichtfiguren.")
                       : QStringLiteral("If Black accepts the queen (5...Bxd1), White forces checkmate in two with three minor pieces."),
                QStringLiteral("5...dxe5 6. Qxg4 leaves White a clean pawn up")
            },
            {
                german ? QStringLiteral("3. Das Finale 6. Lxf7+ Ke7 7. Sd5#") : QStringLiteral("3. The finale 6. Bxf7+ Ke7 7. Nd5#"),
                13,
                german ? QStringLiteral("Drei perfekt koordinierte Leichtfiguren (Lf7, Se5, Sd5) setzen den König mitten auf dem Brett matt.")
                       : QStringLiteral("Three perfectly coordinated minor pieces (Bf7, Ne5, Nd5) checkmate the king in the center."),
                QStringLiteral("6. Bxf7+ Ke7 7. Nd5#")
            },
        };
        lessons.push_back(std::move(legal));
    }

    return lessons;
}

// Persistent local library of downloaded/imported historical & master teaching games.
class HistoricalLessonLibrary final {
public:
    static constexpr int kFormatVersion = 1;

    explicit HistoricalLessonLibrary(QString filePath) : filePath_(std::move(filePath)) {}

    bool load() {
        imported_.clear();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 64 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        parseLessonsArray(doc.object().value(QStringLiteral("lessons")).toArray(), imported_);
        return true;
    }

    std::size_t importFromJsonBytes(const QByteArray& bytes) {
        const auto doc = QJsonDocument::fromJson(bytes);
        if (!doc.isObject()) return 0;
        std::vector<HistoricalGameLesson> incoming;
        parseLessonsArray(doc.object().value(QStringLiteral("lessons")).toArray(), incoming);
        std::map<QString, std::size_t> byId;
        for (std::size_t i = 0; i < imported_.size(); ++i) byId[imported_[i].id] = i;
        std::size_t added = 0;
        for (auto& lesson : incoming) {
            if (lesson.id.isEmpty() || lesson.pgn.isEmpty()) continue;
            if (const auto it = byId.find(lesson.id); it != byId.end()) {
                imported_[it->second] = std::move(lesson);
            } else {
                byId[lesson.id] = imported_.size();
                imported_.push_back(std::move(lesson));
                ++added;
            }
        }
        (void)persist();
        return added;
    }

    [[nodiscard]] std::vector<HistoricalGameLesson> allLessons(bool german) const {
        auto out = builtInHistoricalLessons(german);
        out.reserve(out.size() + imported_.size());
        for (const auto& l : imported_) out.push_back(l);
        return out;
    }

    [[nodiscard]] std::size_t importedCount() const { return imported_.size(); }

private:
    static void parseLessonsArray(const QJsonArray& arr, std::vector<HistoricalGameLesson>& out) {
        for (const auto& item : arr) {
            if (!item.isObject()) continue;
            const auto o = item.toObject();
            HistoricalGameLesson l;
            l.id = o.value(QStringLiteral("id")).toString();
            l.title = o.value(QStringLiteral("title")).toString();
            l.players = o.value(QStringLiteral("players")).toString();
            l.event = o.value(QStringLiteral("event")).toString();
            l.year = o.value(QStringLiteral("year")).toInt(2026);
            l.pgn = o.value(QStringLiteral("pgn")).toString();
            l.source = o.value(QStringLiteral("source")).toString(QStringLiteral("zelyra.eu"));
            l.license = o.value(QStringLiteral("license")).toString(QStringLiteral("CC0-1.0"));
            l.summary = o.value(QStringLiteral("summary")).toString();
            for (const auto& chVal : o.value(QStringLiteral("chapters")).toArray()) {
                const auto co = chVal.toObject();
                l.chapters.push_back({
                    co.value(QStringLiteral("title")).toString(),
                    std::max(0, co.value(QStringLiteral("plyIndex")).toInt(0)),
                    co.value(QStringLiteral("commentary")).toString(),
                    co.value(QStringLiteral("variationSan")).toString()
                });
            }
            if (!l.id.isEmpty() && !l.pgn.isEmpty()) out.push_back(std::move(l));
        }
    }

    bool persist() const {
        if (filePath_.isEmpty()) return false;
        if (!QDir().mkpath(QFileInfo(filePath_).absolutePath())) return false;
        QJsonArray arr;
        for (const auto& l : imported_) {
            QJsonArray chs;
            for (const auto& c : l.chapters) {
                chs.append(QJsonObject{
                    {QStringLiteral("title"), c.title},
                    {QStringLiteral("plyIndex"), c.plyIndex},
                    {QStringLiteral("commentary"), c.commentary},
                    {QStringLiteral("variationSan"), c.variationSan},
                });
            }
            arr.append(QJsonObject{
                {QStringLiteral("id"), l.id},
                {QStringLiteral("title"), l.title},
                {QStringLiteral("players"), l.players},
                {QStringLiteral("event"), l.event},
                {QStringLiteral("year"), l.year},
                {QStringLiteral("pgn"), l.pgn},
                {QStringLiteral("source"), l.source},
                {QStringLiteral("license"), l.license},
                {QStringLiteral("summary"), l.summary},
                {QStringLiteral("chapters"), chs},
            });
        }
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("lessons"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile f(filePath_);
        if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) {
            f.cancelWriting();
            return false;
        }
        return f.commit();
    }

    QString filePath_;
    std::vector<HistoricalGameLesson> imported_;
};

} // namespace zelyrachess::learning
