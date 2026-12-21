#pragma once

#include "core/chess/position.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include <QDateTime>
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
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// 1.5.0 & 1.5.2: Shared versioned content model for Course, Chapter, Lesson, and Exercise.
struct LearningExercise {
    QString id;
    QString title;
    QString objective;
    QString fen;
    QStringList acceptedMovesUci;
    QStringList acceptedTextAnswers; // For coordinate, notation, and rule exercises (1.5.2)
    QString exerciseKind = QStringLiteral("move"); // "move", "coordinate", "notation", "rule"
    QString topic = QStringLiteral("general");     // For 1.5.3 weakness tracking
    int difficulty = 1;                            // 1..5 for 1.5.3 adaptive difficulty
    bool requireCheckmate = false;                 // Core rule assertion for checkmate lessons
    bool requireStalemate = false;                 // Core rule assertion for stalemate lessons
    QString explanation;
    QString source;
    QString license;
    QString language;    // e.g. "de" or "en"
    QString dataVersion; // e.g. "1.0.0"

    [[nodiscard]] bool validateAgainstCore(QString* errorOut = nullptr) const {
        if (id.trimmed().isEmpty() || title.trimmed().isEmpty() || fen.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Exercise is missing required id, title, or FEN.");
            return false;
        }
        if (source.trimmed().isEmpty() || license.trimmed().isEmpty() || dataVersion.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Exercise must declare explicit source, license, and dataVersion.");
            return false;
        }
        if (difficulty < 1 || difficulty > 5) {
            if (errorOut) *errorOut = QStringLiteral("Exercise difficulty must be between 1 and 5.");
            return false;
        }
        const auto pos = chess::Position::fromFen(fen.toStdString());
        if (!pos) {
            if (errorOut) *errorOut = QStringLiteral("Exercise FEN is invalid.");
            return false;
        }
        if (exerciseKind == QStringLiteral("move")) {
            if (acceptedMovesUci.isEmpty()) {
                if (errorOut) *errorOut = QStringLiteral("Move exercise must list at least one legal accepted UCI move.");
                return false;
            }
        } else {
            if (acceptedMovesUci.isEmpty() && acceptedTextAnswers.isEmpty()) {
                if (errorOut) *errorOut = QStringLiteral("Exercise must list at least one accepted move or text answer.");
                return false;
            }
        }
        for (const auto& uci : acceptedMovesUci) {
            const auto parsed = notation::parseUci(*pos, uci.trimmed().toStdString());
            if (!parsed) {
                if (errorOut) *errorOut = QStringLiteral("Exercise contains an unparseable or illegal move: %1").arg(uci);
                return false;
            }
            const auto nextPos = pos->played(*parsed);
            if (!nextPos) {
                if (errorOut) *errorOut = QStringLiteral("Exercise contains an illegal move: %1").arg(uci);
                return false;
            }
            if (requireCheckmate) {
                if (!nextPos->legalMoves().empty() || !nextPos->inCheck(nextPos->sideToMove())) {
                    if (errorOut) *errorOut = QStringLiteral("Move %1 does not deliver checkmate.").arg(uci);
                    return false;
                }
            }
            if (requireStalemate) {
                if (!nextPos->legalMoves().empty() || nextPos->inCheck(nextPos->sideToMove())) {
                    if (errorOut) *errorOut = QStringLiteral("Move %1 does not produce stalemate.").arg(uci);
                    return false;
                }
            }
        }
        return true;
    }

    [[nodiscard]] bool checkAnswerUci(const QString& input) const {
        const auto cleaned = input.trimmed();
        if (cleaned.isEmpty()) return false;
        const auto lower = cleaned.toLower();

        // 1. Direct UCI match
        for (const auto& accepted : acceptedMovesUci) {
            if (accepted.trimmed().toLower() == lower) return true;
        }

        // 2. Direct normalized text match (for coordinate, notation, and rule exercises)
        auto normalizeText = [](QString s) {
            s = s.trimmed().toLower();
            s.replace(QStringLiteral("0-0-0"), QStringLiteral("o-o-o"));
            s.replace(QStringLiteral("0-0"), QStringLiteral("o-o"));
            s.remove(QLatin1Char('+'));
            s.remove(QLatin1Char('#'));
            s.remove(QLatin1Char('!'));
            s.remove(QLatin1Char('?'));
            return s;
        };
        const auto normInput = normalizeText(cleaned);
        for (const auto& accepted : acceptedTextAnswers) {
            if (normalizeText(accepted) == normInput) return true;
        }

        // 3. SAN match against accepted UCI moves using the chess core
        if (!acceptedMovesUci.isEmpty()) {
            if (const auto pos = chess::Position::fromFen(fen.toStdString())) {
                for (const auto& uci : acceptedMovesUci) {
                    if (const auto move = notation::parseUci(*pos, uci.trimmed().toStdString())) {
                        if (const auto sanOpt = notation::formatSan(*pos, *move)) {
                            const auto san = QString::fromStdString(*sanOpt);
                            if (normalizeText(san) == normInput) return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray moves;
        for (const auto& m : acceptedMovesUci) moves.append(m);
        QJsonArray texts;
        for (const auto& t : acceptedTextAnswers) texts.append(t);
        return QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("objective"), objective},
            {QStringLiteral("fen"), fen},
            {QStringLiteral("acceptedMovesUci"), moves},
            {QStringLiteral("acceptedTextAnswers"), texts},
            {QStringLiteral("exerciseKind"), exerciseKind},
            {QStringLiteral("topic"), topic},
            {QStringLiteral("difficulty"), difficulty},
            {QStringLiteral("requireCheckmate"), requireCheckmate},
            {QStringLiteral("requireStalemate"), requireStalemate},
            {QStringLiteral("explanation"), explanation},
            {QStringLiteral("source"), source},
            {QStringLiteral("license"), license},
            {QStringLiteral("language"), language},
            {QStringLiteral("dataVersion"), dataVersion},
        };
    }

    static bool fromJson(const QJsonObject& obj, LearningExercise& out, QString* errorOut = nullptr) {
        LearningExercise ex;
        ex.id = obj.value(QStringLiteral("id")).toString();
        ex.title = obj.value(QStringLiteral("title")).toString();
        ex.objective = obj.value(QStringLiteral("objective")).toString();
        ex.fen = obj.value(QStringLiteral("fen")).toString();
        for (const auto& item : obj.value(QStringLiteral("acceptedMovesUci")).toArray()) {
            if (item.isString()) ex.acceptedMovesUci.push_back(item.toString());
        }
        for (const auto& item : obj.value(QStringLiteral("acceptedTextAnswers")).toArray()) {
            if (item.isString()) ex.acceptedTextAnswers.push_back(item.toString());
        }
        ex.exerciseKind = obj.value(QStringLiteral("exerciseKind")).toString(QStringLiteral("move"));
        ex.topic = obj.value(QStringLiteral("topic")).toString(QStringLiteral("general"));
        ex.difficulty = obj.value(QStringLiteral("difficulty")).toInt(1);
        ex.requireCheckmate = obj.value(QStringLiteral("requireCheckmate")).toBool(false);
        ex.requireStalemate = obj.value(QStringLiteral("requireStalemate")).toBool(false);
        ex.explanation = obj.value(QStringLiteral("explanation")).toString();
        ex.source = obj.value(QStringLiteral("source")).toString();
        ex.license = obj.value(QStringLiteral("license")).toString();
        ex.language = obj.value(QStringLiteral("language")).toString();
        ex.dataVersion = obj.value(QStringLiteral("dataVersion")).toString();
        if (!ex.validateAgainstCore(errorOut)) return false;
        out = std::move(ex);
        return true;
    }
};

struct LearningLesson {
    QString id;
    QString title;
    QString objective;
    QString summary;
    std::vector<LearningExercise> exercises;

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray arr;
        for (const auto& ex : exercises) arr.append(ex.toJson());
        return QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("objective"), objective},
            {QStringLiteral("summary"), summary},
            {QStringLiteral("exercises"), arr},
        };
    }

    static bool fromJson(const QJsonObject& obj, LearningLesson& out, QString* errorOut = nullptr) {
        LearningLesson lesson;
        lesson.id = obj.value(QStringLiteral("id")).toString();
        lesson.title = obj.value(QStringLiteral("title")).toString();
        lesson.objective = obj.value(QStringLiteral("objective")).toString();
        lesson.summary = obj.value(QStringLiteral("summary")).toString();
        if (lesson.id.trimmed().isEmpty() || lesson.title.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Lesson requires id and title.");
            return false;
        }
        for (const auto& item : obj.value(QStringLiteral("exercises")).toArray()) {
            LearningExercise ex;
            if (!item.isObject() || !LearningExercise::fromJson(item.toObject(), ex, errorOut)) return false;
            lesson.exercises.push_back(std::move(ex));
        }
        out = std::move(lesson);
        return true;
    }
};

struct LearningChapter {
    QString id;
    QString title;
    std::vector<LearningLesson> lessons;

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray arr;
        for (const auto& l : lessons) arr.append(l.toJson());
        return QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("lessons"), arr},
        };
    }

    static bool fromJson(const QJsonObject& obj, LearningChapter& out, QString* errorOut = nullptr) {
        LearningChapter ch;
        ch.id = obj.value(QStringLiteral("id")).toString();
        ch.title = obj.value(QStringLiteral("title")).toString();
        if (ch.id.trimmed().isEmpty() || ch.title.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Chapter requires id and title.");
            return false;
        }
        for (const auto& item : obj.value(QStringLiteral("lessons")).toArray()) {
            LearningLesson l;
            if (!item.isObject() || !LearningLesson::fromJson(item.toObject(), l, errorOut)) return false;
            ch.lessons.push_back(std::move(l));
        }
        out = std::move(ch);
        return true;
    }
};

struct LearningCourse {
    static constexpr int kSchemaVersion = 1;

    QString id;
    QString title;
    QString description;
    QString language;
    QString version;
    QString source;
    QString license;
    std::vector<LearningChapter> chapters;

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray arr;
        for (const auto& ch : chapters) arr.append(ch.toJson());
        return QJsonObject{
            {QStringLiteral("schemaVersion"), kSchemaVersion},
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("description"), description},
            {QStringLiteral("language"), language},
            {QStringLiteral("version"), version},
            {QStringLiteral("source"), source},
            {QStringLiteral("license"), license},
            {QStringLiteral("chapters"), arr},
        };
    }

    static bool fromJson(const QJsonObject& obj, LearningCourse& out, QString* errorOut = nullptr) {
        if (obj.value(QStringLiteral("schemaVersion")).toInt(-1) != kSchemaVersion) {
            if (errorOut) *errorOut = QStringLiteral("Unsupported course schemaVersion.");
            return false;
        }
        LearningCourse c;
        c.id = obj.value(QStringLiteral("id")).toString();
        c.title = obj.value(QStringLiteral("title")).toString();
        c.description = obj.value(QStringLiteral("description")).toString();
        c.language = obj.value(QStringLiteral("language")).toString();
        c.version = obj.value(QStringLiteral("version")).toString();
        c.source = obj.value(QStringLiteral("source")).toString();
        c.license = obj.value(QStringLiteral("license")).toString();
        if (c.id.trimmed().isEmpty() || c.title.trimmed().isEmpty() || c.source.trimmed().isEmpty() || c.license.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Course requires id, title, source, and license.");
            return false;
        }
        for (const auto& item : obj.value(QStringLiteral("chapters")).toArray()) {
            LearningChapter ch;
            if (!item.isObject() || !LearningChapter::fromJson(item.toObject(), ch, errorOut)) return false;
            c.chapters.push_back(std::move(ch));
        }
        out = std::move(c);
        return true;
    }
};

struct LessonProgress {
    QString courseId;
    QString lessonId;
    QStringList solvedExerciseIds;
    std::size_t totalExercises = 0;
    std::size_t attempts = 0;
    QString lastReviewedUtc;
    QString nextReviewUtc;

    [[nodiscard]] bool completed() const {
        return totalExercises > 0 && static_cast<std::size_t>(solvedExerciseIds.size()) >= totalExercises;
    }
};

struct RecommendedLesson {
    QString courseId;
    QString chapterId;
    QString lessonId;
    bool isDueReview = false;
};

class LearningProgressStore final {
public:
    static constexpr int kFormatVersion = 1;

    explicit LearningProgressStore(QString filePath) : filePath_(std::move(filePath)) {}

    void setFilePath(QString filePath) {
        filePath_ = std::move(filePath);
        progress_.clear();
    }

    [[nodiscard]] const QString& filePath() const { return filePath_; }

    [[nodiscard]] std::size_t completedLessonCount() const {
        std::size_t count = 0;
        for (const auto& [_, lp] : progress_) {
            if (lp.completed()) ++count;
        }
        return count;
    }

    bool load() {
        progress_.clear();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;
        for (const auto& item : root.value(QStringLiteral("lessons")).toArray()) {
            const auto obj = item.toObject();
            LessonProgress lp;
            lp.courseId = obj.value(QStringLiteral("courseId")).toString();
            lp.lessonId = obj.value(QStringLiteral("lessonId")).toString();
            for (const auto& s : obj.value(QStringLiteral("solvedExerciseIds")).toArray()) {
                if (s.isString()) lp.solvedExerciseIds.push_back(s.toString());
            }
            lp.totalExercises = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("totalExercises")).toInt(0)));
            lp.attempts = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("attempts")).toInt(0)));
            lp.lastReviewedUtc = obj.value(QStringLiteral("lastReviewedUtc")).toString();
            lp.nextReviewUtc = obj.value(QStringLiteral("nextReviewUtc")).toString();
            if (!lp.courseId.isEmpty() && !lp.lessonId.isEmpty()) {
                progress_[std::pair<QString, QString>{lp.courseId, lp.lessonId}] = std::move(lp);
            }
        }
        return true;
    }

    bool recordAttempt(const QString& courseId, const QString& lessonId, const QString& exerciseId,
                       std::size_t totalExercises, bool solved) {
        if (courseId.isEmpty() || lessonId.isEmpty() || exerciseId.isEmpty()) return false;
        auto& lp = progress_[std::pair<QString, QString>{courseId, lessonId}];
        lp.courseId = courseId;
        lp.lessonId = lessonId;
        lp.totalExercises = totalExercises;
        ++lp.attempts;
        const auto now = QDateTime::currentDateTimeUtc();
        lp.lastReviewedUtc = now.toString(Qt::ISODateWithMs);
        if (solved && !lp.solvedExerciseIds.contains(exerciseId)) {
            lp.solvedExerciseIds.push_back(exerciseId);
        }
        const int intervalDays = lp.completed() ? 3 : 1;
        lp.nextReviewUtc = now.addDays(intervalDays).toString(Qt::ISODateWithMs);
        return persist();
    }

    [[nodiscard]] std::optional<LessonProgress> lookup(const QString& courseId, const QString& lessonId) const {
        const auto it = progress_.find(std::pair<QString, QString>{courseId, lessonId});
        return it == progress_.end() ? std::nullopt : std::optional<LessonProgress>(it->second);
    }

    [[nodiscard]] std::optional<RecommendedLesson> nextRecommendedLesson(
        const std::vector<LearningCourse>& courses,
        const QDateTime& nowUtc = QDateTime::currentDateTimeUtc()) const {
        // Priority 1: due reviews
        for (const auto& course : courses) {
            for (const auto& chapter : course.chapters) {
                for (const auto& lesson : chapter.lessons) {
                    const auto lp = lookup(course.id, lesson.id);
                    if (lp && lp->completed() && !lp->nextReviewUtc.isEmpty()) {
                        const auto due = QDateTime::fromString(lp->nextReviewUtc, Qt::ISODateWithMs);
                        if (due.isValid() && due <= nowUtc) {
                            return RecommendedLesson{course.id, chapter.id, lesson.id, true};
                        }
                    }
                }
            }
        }
        // Priority 2: first incomplete lesson
        for (const auto& course : courses) {
            for (const auto& chapter : course.chapters) {
                for (const auto& lesson : chapter.lessons) {
                    const auto lp = lookup(course.id, lesson.id);
                    if (!lp || !lp->completed()) {
                        return RecommendedLesson{course.id, chapter.id, lesson.id, false};
                    }
                }
            }
        }
        return std::nullopt;
    }

private:
    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray arr;
        for (const auto& [key, lp] : progress_) {
            QJsonArray solved;
            for (const auto& id : lp.solvedExerciseIds) solved.append(id);
            arr.append(QJsonObject{
                {QStringLiteral("courseId"), lp.courseId},
                {QStringLiteral("lessonId"), lp.lessonId},
                {QStringLiteral("solvedExerciseIds"), solved},
                {QStringLiteral("totalExercises"), static_cast<int>(lp.totalExercises)},
                {QStringLiteral("attempts"), static_cast<int>(lp.attempts)},
                {QStringLiteral("lastReviewedUtc"), lp.lastReviewedUtc},
                {QStringLiteral("nextReviewUtc"), lp.nextReviewUtc},
            });
        }
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("lessons"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    std::map<std::pair<QString, QString>, LessonProgress> progress_;
};

// Built-in offline starter course (every exercise validated against the chess core).
inline std::vector<LearningCourse> builtInStarterCourses(bool german) {
    LearningCourse course;
    course.id = QStringLiteral("zelyra-foundations-v1");
    course.title = german ? QStringLiteral("Grundlagen: Schachkern & Mattbilder")
                          : QStringLiteral("Foundations: Chess Core & Mating Patterns");
    course.description = german
        ? QStringLiteral("Vollständig offline nutzbarer Einstiegskurs mit kerngeprüften Aufgaben.")
        : QStringLiteral("Fully offline starter course with core-verified exercises.");
    course.language = german ? QStringLiteral("de") : QStringLiteral("en");
    course.version = QStringLiteral("1.0.0");
    course.source = QStringLiteral("ZelyraChess Built-in Curriculum");
    course.license = QStringLiteral("CC-BY-SA-4.0");

    LearningChapter ch1;
    ch1.id = QStringLiteral("ch-mate-patterns");
    ch1.title = german ? QStringLiteral("Kapitel 1: Grundlegende Mattbilder")
                       : QStringLiteral("Chapter 1: Essential Mating Patterns");

    LearningLesson l1;
    l1.id = QStringLiteral("lesson-backrank");
    l1.title = german ? QStringLiteral("Grundreihenmatt erkennen")
                      : QStringLiteral("Spotting back-rank checkmate");
    l1.objective = german ? QStringLiteral("Finde das einzügige Grundreihenmatt mit dem Turm.")
                          : QStringLiteral("Find the one-move back-rank checkmate with the rook.");
    l1.summary = german ? QStringLiteral("Wenn der gegnerische König hinter eigenen Bauern gefangen ist, entscheidet der Turm auf der 8. Reihe.")
                        : QStringLiteral("When the opponent's king is trapped behind its own pawns, a rook on the 8th rank delivers mate.");

    LearningExercise ex1;
    ex1.id = QStringLiteral("ex-backrank-1");
    ex1.title = german ? QStringLiteral("Turmmatt auf der Grundreihe") : QStringLiteral("Back-rank rook mate");
    ex1.objective = l1.objective;
    ex1.fen = QStringLiteral("6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1");
    ex1.acceptedMovesUci = {QStringLiteral("d1d8")};
    ex1.topic = QStringLiteral("checkmate");
    ex1.difficulty = 1;
    ex1.requireCheckmate = true;
    ex1.explanation = german ? QStringLiteral("Td8# setzt sofort Matt, da die eigenen Bauern f7, g7 und h7 dem König die Fluchtfelder nehmen.")
                             : QStringLiteral("Rd8# delivers immediate checkmate because the pawns on f7, g7, and h7 block the king's escape.");
    ex1.source = course.source;
    ex1.license = course.license;
    ex1.language = course.language;
    ex1.dataVersion = course.version;
    l1.exercises.push_back(std::move(ex1));

    LearningLesson l2;
    l2.id = QStringLiteral("lesson-promotion");
    l2.title = german ? QStringLiteral("Bauernumwandlung mit Matt")
                      : QStringLiteral("Pawn promotion with checkmate");
    l2.objective = german ? QStringLiteral("Wandle den Bauern korrekt um und setze Matt.")
                          : QStringLiteral("Promote the pawn accurately to deliver checkmate.");
    l2.summary = german ? QStringLiteral("Sonderzüge wie die Bauernumwandlung werden direkt gegen die Regeln des Schachkerns geprüft.")
                        : QStringLiteral("Special moves such as pawn promotion are verified directly against the chess core.");

    LearningExercise ex2;
    ex2.id = QStringLiteral("ex-promo-1");
    ex2.title = german ? QStringLiteral("Umwandlung auf e8") : QStringLiteral("Promotion on e8");
    ex2.objective = l2.objective;
    ex2.fen = QStringLiteral("6k1/4Pppp/8/8/8/8/5PPP/6K1 w - - 0 1");
    ex2.acceptedMovesUci = {QStringLiteral("e7e8q"), QStringLiteral("e7e8r")};
    ex2.topic = QStringLiteral("special-moves");
    ex2.difficulty = 2;
    ex2.requireCheckmate = true;
    ex2.explanation = german ? QStringLiteral("Sowohl e8=D# als auch e8=T# setzen auf der Grundreihe sofort Matt.")
                             : QStringLiteral("Both e8=Q# and e8=R# deliver immediate back-rank checkmate.");
    ex2.source = course.source;
    ex2.license = course.license;
    ex2.language = course.language;
    ex2.dataVersion = course.version;
    l2.exercises.push_back(std::move(ex2));

    ch1.lessons.push_back(std::move(l1));
    ch1.lessons.push_back(std::move(l2));
    course.chapters.push_back(std::move(ch1));
    return {std::move(course)};
}

} // namespace zelyrachess::learning
