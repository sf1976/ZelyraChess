#pragma once

#include "core/chess/position.h"
#include "core/notation/san.h"
#include "core/notation/uci.h"
#include "learning/learning_model.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <QTextDocument>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// 1.5.8: Versioned exam foundation with Rule, Text, Position, SingleMove, and MoveSequence
// question types, time limit, weights, partial credit, pass threshold, retakes, and
// deterministic reproducible selection via explicit seed.

enum class QuestionType {
    Rule,
    Text,
    Position,
    SingleMove,
    MoveSequence
};

inline QString questionTypeToString(QuestionType t) {
    switch (t) {
        case QuestionType::Rule: return QStringLiteral("rule");
        case QuestionType::Text: return QStringLiteral("text");
        case QuestionType::Position: return QStringLiteral("position");
        case QuestionType::SingleMove: return QStringLiteral("single_move");
        case QuestionType::MoveSequence: return QStringLiteral("move_sequence");
    }
    return QStringLiteral("rule");
}

inline QuestionType questionTypeFromString(const QString& s) {
    if (s == QStringLiteral("text")) return QuestionType::Text;
    if (s == QStringLiteral("position")) return QuestionType::Position;
    if (s == QStringLiteral("single_move")) return QuestionType::SingleMove;
    if (s == QStringLiteral("move_sequence")) return QuestionType::MoveSequence;
    return QuestionType::Rule;
}

struct QuestionEvaluation {
    QString questionId;
    double earnedPoints = 0.0;
    double maxPoints = 1.0;
    bool fullyCorrect = false;
    bool partialCredit = false;
    QString feedback;
};

struct ExamQuestion {
    static constexpr int kSchemaVersion = 1;

    QString id;
    QuestionType type = QuestionType::Rule;
    QString prompt;
    QString fen; // Required for Position, SingleMove, MoveSequence
    QStringList acceptedTextAnswers;
    QStringList acceptedSingleMovesUci;
    QStringList expectedMoveSequenceUci; // Ordered ply sequence for MoveSequence
    double weight = 1.0;
    bool allowPartialCredit = true;
    QString topic = QStringLiteral("general");
    QString explanation;
    QString source = QStringLiteral("ZelyraChess Built-in Curriculum");
    QString license = QStringLiteral("CC-BY-SA-4.0");

    [[nodiscard]] bool validateAgainstCore(QString* errorOut = nullptr) const {
        if (id.trimmed().isEmpty() || prompt.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Exam question requires id and prompt.");
            return false;
        }
        if (weight <= 0.0) {
            if (errorOut) *errorOut = QStringLiteral("Exam question weight must be positive.");
            return false;
        }
        if (source.trimmed().isEmpty() || license.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Exam question requires explicit source and license.");
            return false;
        }

        const bool needsFen = (type == QuestionType::Position || type == QuestionType::SingleMove || type == QuestionType::MoveSequence);
        std::optional<chess::Position> pos;
        if (!fen.trimmed().isEmpty() || needsFen) {
            pos = chess::Position::fromFen(fen.toStdString());
            if (!pos) {
                if (errorOut) *errorOut = QStringLiteral("Invalid FEN in exam question %1.").arg(id);
                return false;
            }
        }

        if (type == QuestionType::SingleMove) {
            if (acceptedSingleMovesUci.isEmpty()) {
                if (errorOut) *errorOut = QStringLiteral("SingleMove question %1 requires acceptedSingleMovesUci.").arg(id);
                return false;
            }
            for (const auto& uci : acceptedSingleMovesUci) {
                const auto parsed = notation::parseUci(*pos, uci.trimmed().toStdString());
                if (!parsed || !pos->played(*parsed)) {
                    if (errorOut) *errorOut = QStringLiteral("Illegal move %1 in question %2.").arg(uci, id);
                    return false;
                }
            }
        } else if (type == QuestionType::MoveSequence) {
            if (expectedMoveSequenceUci.size() < 2) {
                if (errorOut) *errorOut = QStringLiteral("MoveSequence question %1 requires at least 2 plies.").arg(id);
                return false;
            }
            auto cur = *pos;
            for (const auto& uci : expectedMoveSequenceUci) {
                const auto parsed = notation::parseUci(cur, uci.trimmed().toStdString());
                if (!parsed) {
                    if (errorOut) *errorOut = QStringLiteral("Unparseable sequence move %1 in question %2.").arg(uci, id);
                    return false;
                }
                const auto next = cur.played(*parsed);
                if (!next) {
                    if (errorOut) *errorOut = QStringLiteral("Illegal sequence move %1 in question %2.").arg(uci, id);
                    return false;
                }
                cur = *next;
            }
        } else {
            if (acceptedTextAnswers.isEmpty()) {
                if (errorOut) *errorOut = QStringLiteral("Question %1 requires acceptedTextAnswers.").arg(id);
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] QuestionEvaluation evaluateAnswer(const QString& rawAnswer) const {
        QuestionEvaluation ev;
        ev.questionId = id;
        ev.maxPoints = weight;
        const auto cleaned = rawAnswer.trimmed();
        if (cleaned.isEmpty()) {
            ev.feedback = QStringLiteral("No answer provided.");
            return ev;
        }

        auto norm = [](QString s) {
            s = s.trimmed().toLower();
            s.replace(QStringLiteral("0-0-0"), QStringLiteral("o-o-o"));
            s.replace(QStringLiteral("0-0"), QStringLiteral("o-o"));
            s.remove(QLatin1Char('+'));
            s.remove(QLatin1Char('#'));
            s.remove(QLatin1Char('!'));
            s.remove(QLatin1Char('?'));
            return s;
        };

        if (type == QuestionType::Rule || type == QuestionType::Text || type == QuestionType::Position) {
            const auto normIn = norm(cleaned);
            for (const auto& acc : acceptedTextAnswers) {
                if (norm(acc) == normIn) {
                    ev.earnedPoints = weight;
                    ev.fullyCorrect = true;
                    ev.feedback = explanation;
                    return ev;
                }
            }
            // Partial credit for Text/Position if user answer contains a key accepted phrase
            if (allowPartialCredit && type == QuestionType::Text) {
                for (const auto& acc : acceptedTextAnswers) {
                    const auto na = norm(acc);
                    if (na.size() >= 4 && (normIn.contains(na) || na.contains(normIn))) {
                        ev.earnedPoints = weight * 0.5;
                        ev.partialCredit = true;
                        ev.feedback = explanation;
                        return ev;
                    }
                }
            }
            ev.feedback = explanation;
            return ev;
        }

        if (type == QuestionType::SingleMove) {
            const auto pos = chess::Position::fromFen(fen.toStdString());
            const auto normIn = norm(cleaned);
            for (const auto& uci : acceptedSingleMovesUci) {
                if (norm(uci) == normIn) {
                    ev.earnedPoints = weight;
                    ev.fullyCorrect = true;
                    ev.feedback = explanation;
                    return ev;
                }
                if (pos) {
                    if (const auto m = notation::parseUci(*pos, uci.trimmed().toStdString())) {
                        if (const auto sanOpt = notation::formatSan(*pos, *m)) {
                            if (norm(QString::fromStdString(*sanOpt)) == normIn) {
                                ev.earnedPoints = weight;
                                ev.fullyCorrect = true;
                                ev.feedback = explanation;
                                return ev;
                            }
                        }
                    }
                }
            }
            ev.feedback = explanation;
            return ev;
        }

        // MoveSequence: space/comma-separated UCI or SAN moves, supports proportional partial credit
        auto tokens = cleaned.split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
        const auto startPos = chess::Position::fromFen(fen.toStdString());
        if (!startPos || expectedMoveSequenceUci.isEmpty()) return ev;

        int matchedPrefix = 0;
        auto cur = *startPos;
        const int limit = std::min(static_cast<int>(tokens.size()), static_cast<int>(expectedMoveSequenceUci.size()));
        for (int i = 0; i < limit; ++i) {
            const auto expectedUci = expectedMoveSequenceUci[i].trimmed();
            const auto expectedMove = notation::parseUci(cur, expectedUci.toStdString());
            if (!expectedMove) break;

            bool stepMatch = (norm(tokens[i]) == norm(expectedUci));
            if (!stepMatch) {
                if (const auto sanOpt = notation::formatSan(cur, *expectedMove)) {
                    stepMatch = (norm(tokens[i]) == norm(QString::fromStdString(*sanOpt)));
                }
            }
            if (!stepMatch) break;
            ++matchedPrefix;
            if (const auto next = cur.played(*expectedMove)) cur = *next;
            else break;
        }

        if (matchedPrefix == expectedMoveSequenceUci.size()) {
            ev.earnedPoints = weight;
            ev.fullyCorrect = true;
        } else if (allowPartialCredit && matchedPrefix > 0) {
            ev.earnedPoints = weight * (static_cast<double>(matchedPrefix) / static_cast<double>(expectedMoveSequenceUci.size()));
            ev.partialCredit = true;
        }
        ev.feedback = explanation;
        return ev;
    }

    [[nodiscard]] QJsonObject toJson() const {
        auto toArr = [](const QStringList& l) {
            QJsonArray a;
            for (const auto& s : l) a.append(s);
            return a;
        };
        return QJsonObject{
            {QStringLiteral("schemaVersion"), kSchemaVersion},
            {QStringLiteral("id"), id},
            {QStringLiteral("type"), questionTypeToString(type)},
            {QStringLiteral("prompt"), prompt},
            {QStringLiteral("fen"), fen},
            {QStringLiteral("acceptedTextAnswers"), toArr(acceptedTextAnswers)},
            {QStringLiteral("acceptedSingleMovesUci"), toArr(acceptedSingleMovesUci)},
            {QStringLiteral("expectedMoveSequenceUci"), toArr(expectedMoveSequenceUci)},
            {QStringLiteral("weight"), weight},
            {QStringLiteral("allowPartialCredit"), allowPartialCredit},
            {QStringLiteral("topic"), topic},
            {QStringLiteral("explanation"), explanation},
            {QStringLiteral("source"), source},
            {QStringLiteral("license"), license},
        };
    }
};

struct ExamBlueprint {
    static constexpr int kSchemaVersion = 1;

    QString id;
    QString title;
    QString description;
    QString version = QStringLiteral("1.0.0");
    int timeLimitSeconds = 600;       // 0 = untimed
    double passThresholdPercent = 70.0;
    bool allowRetake = true;
    std::size_t questionCount = 5;
    std::vector<ExamQuestion> questionPool;

    // Platform-independent deterministic SplitMix64 Fisher-Yates selection for reproducible exams
    [[nodiscard]] std::vector<ExamQuestion> selectQuestions(std::uint64_t seed) const {
        std::vector<std::size_t> indices(questionPool.size());
        for (std::size_t i = 0; i < indices.size(); ++i) indices[i] = i;

        std::uint64_t state = seed ^ 0x9E3779B97F4A7C15ULL;
        auto nextU64 = [&]() -> std::uint64_t {
            state += 0x9E3779B97F4A7C15ULL;
            std::uint64_t z = state;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
            return z ^ (z >> 31);
        };

        for (std::size_t i = indices.size(); i > 1; --i) {
            const std::size_t j = static_cast<std::size_t>(nextU64() % i);
            std::swap(indices[i - 1], indices[j]);
        }

        const std::size_t count = std::min(questionCount, indices.size());
        std::vector<ExamQuestion> selected;
        selected.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            selected.push_back(questionPool[indices[i]]);
        }
        return selected;
    }

    [[nodiscard]] bool validateAgainstCore(QString* errorOut = nullptr) const {
        if (id.trimmed().isEmpty() || title.trimmed().isEmpty() || questionPool.empty()) {
            if (errorOut) *errorOut = QStringLiteral("Exam blueprint requires id, title, and non-empty questionPool.");
            return false;
        }
        if (passThresholdPercent <= 0.0 || passThresholdPercent > 100.0) {
            if (errorOut) *errorOut = QStringLiteral("passThresholdPercent must be in (0, 100].");
            return false;
        }
        for (const auto& q : questionPool) {
            if (!q.validateAgainstCore(errorOut)) return false;
        }
        return true;
    }
};

struct ExamAttemptResult {
    QString examId;
    QString learnerId;
    QString learnerName;
    std::uint64_t seed = 1;
    int attemptNumber = 1;
    int elapsedSeconds = 0;
    bool timedOut = false;
    double earnedPoints = 0.0;
    double maxPoints = 0.0;
    double scorePercent = 0.0;
    double passThresholdPercent = 70.0;
    bool passed = false;
    QString finishedUtc;
    std::vector<QuestionEvaluation> questionResults;

    [[nodiscard]] QJsonObject toJson() const {
        return QJsonObject{
            {QStringLiteral("examId"), examId},
            {QStringLiteral("learnerId"), learnerId},
            {QStringLiteral("learnerName"), learnerName},
            {QStringLiteral("seed"), QString::number(static_cast<qulonglong>(seed))},
            {QStringLiteral("attemptNumber"), attemptNumber},
            {QStringLiteral("elapsedSeconds"), elapsedSeconds},
            {QStringLiteral("timedOut"), timedOut},
            {QStringLiteral("earnedPoints"), earnedPoints},
            {QStringLiteral("maxPoints"), maxPoints},
            {QStringLiteral("scorePercent"), scorePercent},
            {QStringLiteral("passThresholdPercent"), passThresholdPercent},
            {QStringLiteral("passed"), passed},
            {QStringLiteral("finishedUtc"), finishedUtc},
        };
    }

    static ExamAttemptResult fromJson(const QJsonObject& obj) {
        ExamAttemptResult r;
        r.examId = obj.value(QStringLiteral("examId")).toString();
        r.learnerId = obj.value(QStringLiteral("learnerId")).toString();
        r.learnerName = obj.value(QStringLiteral("learnerName")).toString();
        r.seed = obj.value(QStringLiteral("seed")).toString().toULongLong();
        r.attemptNumber = obj.value(QStringLiteral("attemptNumber")).toInt(1);
        r.elapsedSeconds = obj.value(QStringLiteral("elapsedSeconds")).toInt(0);
        r.timedOut = obj.value(QStringLiteral("timedOut")).toBool(false);
        r.earnedPoints = obj.value(QStringLiteral("earnedPoints")).toDouble(0.0);
        r.maxPoints = obj.value(QStringLiteral("maxPoints")).toDouble(0.0);
        r.scorePercent = obj.value(QStringLiteral("scorePercent")).toDouble(0.0);
        r.passThresholdPercent = obj.value(QStringLiteral("passThresholdPercent")).toDouble(70.0);
        r.passed = obj.value(QStringLiteral("passed")).toBool(false);
        r.finishedUtc = obj.value(QStringLiteral("finishedUtc")).toString();
        return r;
    }
};

inline ExamAttemptResult gradeExamAttempt(
    const ExamBlueprint& blueprint,
    std::uint64_t seed,
    const std::map<QString, QString>& answersByQuestionId,
    int elapsedSeconds,
    const QString& learnerId,
    const QString& learnerName,
    int attemptNumber = 1) {
    ExamAttemptResult res;
    res.examId = blueprint.id;
    res.learnerId = learnerId;
    res.learnerName = learnerName;
    res.seed = seed;
    res.attemptNumber = attemptNumber;
    res.elapsedSeconds = std::max(0, elapsedSeconds);
    res.timedOut = (blueprint.timeLimitSeconds > 0 && res.elapsedSeconds > blueprint.timeLimitSeconds);
    res.passThresholdPercent = blueprint.passThresholdPercent;
    res.finishedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);

    const auto selected = blueprint.selectQuestions(seed);
    for (const auto& q : selected) {
        const auto it = answersByQuestionId.find(q.id);
        const QString ans = it == answersByQuestionId.end() ? QString() : it->second;
        auto ev = q.evaluateAnswer(ans);
        res.earnedPoints += ev.earnedPoints;
        res.maxPoints += ev.maxPoints;
        res.questionResults.push_back(std::move(ev));
    }

    res.scorePercent = res.maxPoints > 0.0 ? (res.earnedPoints / res.maxPoints) * 100.0 : 0.0;
    res.passed = !res.timedOut && (res.scorePercent + 1e-9 >= blueprint.passThresholdPercent);
    return res;
}

class ExamHistoryStore final {
public:
    static constexpr int kFormatVersion = 1;

    explicit ExamHistoryStore(QString filePath) : filePath_(std::move(filePath)) {}

    bool load() {
        attempts_.clear();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;
        for (const auto& item : root.value(QStringLiteral("attempts")).toArray()) {
            if (item.isObject()) attempts_.push_back(ExamAttemptResult::fromJson(item.toObject()));
        }
        return true;
    }

    bool recordAttempt(const ExamAttemptResult& attempt) {
        attempts_.push_back(attempt);
        return persist();
    }

    [[nodiscard]] int attemptCount(const QString& learnerId, const QString& examId) const {
        int count = 0;
        for (const auto& a : attempts_) {
            if (a.learnerId == learnerId && a.examId == examId) ++count;
        }
        return count;
    }

    [[nodiscard]] std::optional<ExamAttemptResult> bestPassedAttempt(const QString& learnerId, const QString& examId) const {
        std::optional<ExamAttemptResult> best;
        for (const auto& a : attempts_) {
            if (a.learnerId == learnerId && a.examId == examId && a.passed) {
                if (!best || a.scorePercent > best->scorePercent) best = a;
            }
        }
        return best;
    }

private:
    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray arr;
        for (const auto& a : attempts_) arr.append(a.toJson());
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("attempts"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    std::vector<ExamAttemptResult> attempts_;
};

// 1.5.9: Configurable local ZelyraChess diploma tiers & printable learning certificates
// explicitly labeled as ZelyraChess-internal learning records (no FIDE/federation claim).

struct DiplomaTier {
    QString id;
    QString title;
    QString goalsSummary;
    QString preparationNotes;
    QString requiredCourseId;
    QStringList requiredLessonIds;
    QString disclaimer;
    ExamBlueprint exam;
};

struct DiplomaEligibility {
    int completedRequiredLessons = 0;
    int totalRequiredLessons = 0;
    QStringList missingLessonIds;
    bool allRequiredLessonsCompleted = false;
    bool examPassed = false;
    double bestExamScorePercent = 0.0;
    bool eligibleForCertificate = false;
};

inline DiplomaEligibility evaluateDiplomaEligibility(
    const DiplomaTier& tier,
    const QString& learnerId,
    const LearningProgressStore& progressStore,
    const ExamHistoryStore& examHistory) {
    DiplomaEligibility e;
    e.totalRequiredLessons = static_cast<int>(tier.requiredLessonIds.size());
    for (const auto& lid : tier.requiredLessonIds) {
        const auto lp = progressStore.lookup(tier.requiredCourseId, lid);
        if (lp && lp->completed()) {
            ++e.completedRequiredLessons;
        } else {
            e.missingLessonIds.push_back(lid);
        }
    }
    e.allRequiredLessonsCompleted = e.missingLessonIds.isEmpty();
    if (const auto best = examHistory.bestPassedAttempt(learnerId, tier.exam.id)) {
        e.examPassed = true;
        e.bestExamScorePercent = best->scorePercent;
    }
    e.eligibleForCertificate = e.allRequiredLessonsCompleted && e.examPassed;
    return e;
}

inline QString buildPrintableCertificateHtml(
    const DiplomaTier& tier,
    const QString& learnerName,
    const ExamAttemptResult& passedAttempt,
    bool german) {
    const QString title = german ? QStringLiteral("ZelyraChess Lernnachweis")
                                 : QStringLiteral("ZelyraChess Learning Certificate");
    const QString subtitle = german ? QStringLiteral("Lokaler, programm-eigener Leistungsnachweis")
                                    : QStringLiteral("Local Self-Study Achievement Record");
    const QString awardedTo = german ? QStringLiteral("Ausgestellt für") : QStringLiteral("Awarded to");
    const QString achievedLbl = german ? QStringLiteral("Ergebnis") : QStringLiteral("Result");
    const QString dateLbl = german ? QStringLiteral("Datum (UTC)") : QStringLiteral("Date (UTC)");
    const QString seedLbl = german ? QStringLiteral("Prüfungs-Seed") : QStringLiteral("Exam seed");

    return QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><style>"
        "body{font-family:sans-serif;color:#1e293b;margin:36px;}"
        ".frame{border:4px double #0f766e;padding:32px;border-radius:10px;}"
        "h1{color:#0f766e;margin:0 0 6px 0;font-size:26px;}"
        "h2{margin:16px 0 8px 0;font-size:20px;color:#0f172a;}"
        ".sub{color:#475569;font-size:13px;margin-bottom:20px;}"
        ".name{font-size:24px;font-weight:700;margin:10px 0;color:#0f172a;}"
        ".meta{margin:16px 0;padding:12px;background:#f8fafc;border:1px solid #cbd5e1;border-radius:6px;font-size:13px;}"
        ".disclaimer{margin-top:24px;padding:10px 12px;background:#fef3c7;border:1px solid #f59e0b;border-radius:6px;font-size:12px;color:#78350f;}"
        "</style></head><body><div class=\"frame\">"
        "<h1>%1</h1>"
        "<div class=\"sub\">%2</div>"
        "<div>%3:</div>"
        "<div class=\"name\">%4</div>"
        "<h2>%5</h2>"
        "<p>%6</p>"
        "<div class=\"meta\">"
        "<b>%7:</b> %8% (%9 / %10) &nbsp;·&nbsp; <b>%11:</b> %12 &nbsp;·&nbsp; <b>%13:</b> %14"
        "</div>"
        "<div class=\"disclaimer\"><b>Hinweis:</b> %15</div>"
        "</div></body></html>")
        .arg(title.toHtmlEscaped(),
             subtitle.toHtmlEscaped(),
             awardedTo.toHtmlEscaped(),
             learnerName.toHtmlEscaped(),
             tier.title.toHtmlEscaped(),
             tier.goalsSummary.toHtmlEscaped(),
             achievedLbl.toHtmlEscaped(),
             QString::number(passedAttempt.scorePercent, 'f', 1),
             QString::number(passedAttempt.earnedPoints, 'f', 1),
             QString::number(passedAttempt.maxPoints, 'f', 1),
             dateLbl.toHtmlEscaped(),
             passedAttempt.finishedUtc.left(10).toHtmlEscaped(),
             seedLbl.toHtmlEscaped(),
             QString::number(static_cast<qulonglong>(passedAttempt.seed)),
             tier.disclaimer.toHtmlEscaped());
}

inline bool exportCertificatePdf(const QString& pdfPath, const QString& html) {
    if (pdfPath.trimmed().isEmpty()) return false;
    const auto dir = QFileInfo(pdfPath).absolutePath();
    if (!QDir().mkpath(dir)) return false;
    QPdfWriter writer(pdfPath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setResolution(150);
    QTextDocument doc;
    doc.setHtml(html);
    doc.print(&writer);
    return QFileInfo::exists(pdfPath) && QFileInfo(pdfPath).size() > 0;
}

// Built-in configurable ZelyraChess diploma tiers (all exam questions verified against chess core)
inline std::vector<DiplomaTier> builtInDiplomaTiers(bool german) {
    const QString disclaimer = german
        ? QStringLiteral("ZelyraChess-eigener lokaler Lernnachweis – kein offizielles FIDE-, DSB- oder Verbandsdiplom.")
        : QStringLiteral("ZelyraChess-internal local learning certificate — not an official FIDE or chess federation title.");

    std::vector<DiplomaTier> tiers;

    // Tier 1: ZelyraChess Grundlagen-Diplom
    {
        DiplomaTier t;
        t.id = QStringLiteral("zelyra-diploma-tier-1");
        t.title = german ? QStringLiteral("ZelyraChess Lernstufe I – Grundlagen-Nachweis")
                         : QStringLiteral("ZelyraChess Level I – Fundamentals Certificate");
        t.goalsSummary = german
            ? QStringLiteral("Sichere Beherrschung von Brettkoordinaten, Sonderzügen, Grundreihenmatt, Patt-Erkennung und Notation.")
            : QStringLiteral("Confident mastery of board coordinates, special moves, back-rank mate, stalemate recognition, and notation.");
        t.preparationNotes = german
            ? QStringLiteral("Empfohlene Vorbereitung: Grundlagenkurs (Kapitel 1–5) im Tab „Kurse & Training“ abschließen.")
            : QStringLiteral("Recommended preparation: complete the Fundamentals course (Chapters 1–5) in the Courses & Training tab.");
        t.requiredCourseId = QStringLiteral("zelyra-foundations-v1");
        t.requiredLessonIds = {QStringLiteral("lesson-backrank"), QStringLiteral("lesson-promotion")};
        t.disclaimer = disclaimer;

        ExamBlueprint bp;
        bp.id = QStringLiteral("exam-tier-1-v1");
        bp.title = german ? QStringLiteral("Prüfung Lernstufe I (Grundlagen)")
                          : QStringLiteral("Level I Exam (Fundamentals)");
        bp.description = german ? QStringLiteral("Gemischte Prüfung aus Regel-, Text-, Stellungs-, Einzelzug- und Zugfolgefragen.")
                                : QStringLiteral("Mixed exam covering rule, text, position, single-move, and move-sequence questions.");
        bp.timeLimitSeconds = 600;
        bp.passThresholdPercent = 70.0;
        bp.allowRetake = true;
        bp.questionCount = 5;

        // 1. Rule question
        {
            ExamQuestion q;
            q.id = QStringLiteral("q1-rule-50move");
            q.type = QuestionType::Rule;
            q.prompt = german ? QStringLiteral("[Regel] Nach wie vielen vollen Zügen ohne Bauernzug/Schlag darf Remis beansprucht werden?")
                              : QStringLiteral("[Rule] After how many full moves without a pawn move or capture may a draw be claimed?");
            q.acceptedTextAnswers = {QStringLiteral("50"), QStringLiteral("50 züge"), QStringLiteral("50 moves")};
            q.weight = 1.0;
            q.topic = QStringLiteral("draw");
            q.explanation = german ? QStringLiteral("50-Züge-Regel (100 Halbzüge).") : QStringLiteral("50-move rule (100 plies).");
            bp.questionPool.push_back(std::move(q));
        }
        // 2. Text question
        {
            ExamQuestion q;
            q.id = QStringLiteral("q1-text-castling");
            q.type = QuestionType::Text;
            q.prompt = german ? QStringLiteral("[Text] Wie heißt der Sonderzug, bei dem König und Turm gleichzeitig ziehen?")
                              : QStringLiteral("[Text] What is the special move where king and rook move together?");
            q.acceptedTextAnswers = {QStringLiteral("rochade"), QStringLiteral("castling")};
            q.weight = 1.0;
            q.topic = QStringLiteral("special-moves");
            q.explanation = german ? QStringLiteral("Die Rochade (kurz 0-0 oder lang 0-0-0).") : QStringLiteral("Castling (kingside O-O or queenside O-O-O).");
            bp.questionPool.push_back(std::move(q));
        }
        // 3. Position question
        {
            ExamQuestion q;
            q.id = QStringLiteral("q1-pos-queen-start");
            q.type = QuestionType::Position;
            q.prompt = german ? QStringLiteral("[Stellung] Auf welchem Feld steht die weiße Dame in der Grundstellung?")
                              : QStringLiteral("[Position] On which square does the White queen stand in the starting position?");
            q.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
            q.acceptedTextAnswers = {QStringLiteral("d1")};
            q.weight = 1.0;
            q.topic = QStringLiteral("coordinates");
            q.explanation = german ? QStringLiteral("Die weiße Dame startet auf d1.") : QStringLiteral("The White queen starts on d1.");
            bp.questionPool.push_back(std::move(q));
        }
        // 4. SingleMove question
        {
            ExamQuestion q;
            q.id = QStringLiteral("q1-move-backrank");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Einzelzug] Setze Schwarz auf der Grundreihe matt (UCI oder SAN).")
                              : QStringLiteral("[Single Move] Deliver back-rank checkmate (UCI or SAN).");
            q.fen = QStringLiteral("6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1");
            q.acceptedSingleMovesUci = {QStringLiteral("d1d8")};
            q.weight = 2.0;
            q.topic = QStringLiteral("checkmate");
            q.explanation = german ? QStringLiteral("Td8# (d1d8) setzt sofort Matt.") : QStringLiteral("Rd8# (d1d8) delivers immediate checkmate.");
            bp.questionPool.push_back(std::move(q));
        }
        // 5. MoveSequence question (supports partial credit!)
        {
            ExamQuestion q;
            q.id = QStringLiteral("q1-seq-opera-finish");
            q.type = QuestionType::MoveSequence;
            q.prompt = german ? QStringLiteral("[Zugfolge] Gib die 3 Halbzüge des Opernpartie-Finales ein (z. B. b3b8 d7b8 d1d8).")
                              : QStringLiteral("[Move Sequence] Enter the 3 plies of the Opera Game finale (e.g. b3b8 d7b8 d1d8).");
            q.fen = QStringLiteral("4kb1r/p2n1ppp/4q3/4p1B1/4P3/1Q6/PPP2PPP/2KR4 w k - 1 16");
            q.expectedMoveSequenceUci = {QStringLiteral("b3b8"), QStringLiteral("d7b8"), QStringLiteral("d1d8")};
            q.weight = 3.0;
            q.allowPartialCredit = true;
            q.topic = QStringLiteral("calculation");
            q.explanation = german ? QStringLiteral("16. Db8+! Sxb8 17. Td8# (b3b8 d7b8 d1d8).") : QStringLiteral("16. Qb8+! Nxb8 17. Rd8# (b3b8 d7b8 d1d8).");
            bp.questionPool.push_back(std::move(q));
        }

        t.exam = std::move(bp);
        tiers.push_back(std::move(t));
    }

    // Tier 2: ZelyraChess Taktik- & Endspiel-Nachweis
    {
        DiplomaTier t;
        t.id = QStringLiteral("zelyra-diploma-tier-2");
        t.title = german ? QStringLiteral("ZelyraChess Lernstufe II – Taktik- & Endspiel-Nachweis")
                         : QStringLiteral("ZelyraChess Level II – Tactics & Endgame Certificate");
        t.goalsSummary = german
            ? QStringLiteral("Anwendung von Springergabeln, Arabischem Matt, direkter Opposition, Zugzwang und Syzygy-Endspielen.")
            : QStringLiteral("Applying knight forks, Arabian mate, direct opposition, zugzwang, and Syzygy endgames.");
        t.preparationNotes = german
            ? QStringLiteral("Empfohlene Vorbereitung: Trainingsmodule (1.5.5) sowie Strategie- & Endspielkurs (1.5.6).")
            : QStringLiteral("Recommended preparation: Training Modules (1.5.5) and Strategy & Endgame course (1.5.6).");
        t.requiredCourseId = QStringLiteral("zelyra-strategy-endgame-v1");
        t.requiredLessonIds = {QStringLiteral("lesson-se-opposition"), QStringLiteral("lesson-se-zugzwang")};
        t.disclaimer = disclaimer;

        ExamBlueprint bp;
        bp.id = QStringLiteral("exam-tier-2-v1");
        bp.title = german ? QStringLiteral("Prüfung Lernstufe II (Taktik & Endspiel)")
                          : QStringLiteral("Level II Exam (Tactics & Endgame)");
        bp.description = german ? QStringLiteral("Vertiefungsprüfung für Taktik, Opposition, Zugzwang und Endspieltechnik.")
                                : QStringLiteral("Intermediate exam covering tactics, opposition, zugzwang, and endgame technique.");
        bp.timeLimitSeconds = 900;
        bp.passThresholdPercent = 75.0;
        bp.allowRetake = true;
        bp.questionCount = 3;

        {
            ExamQuestion q;
            q.id = QStringLiteral("q2-move-fork");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Einzelzug] Gewinne den Turm per Königsgabel (UCI oder SAN).")
                              : QStringLiteral("[Single Move] Win the rook with a royal fork (UCI or SAN).");
            q.fen = QStringLiteral("r3k3/8/8/4N3/8/8/8/4K3 w - - 0 1");
            q.acceptedSingleMovesUci = {QStringLiteral("e5c6")};
            q.weight = 2.0;
            q.topic = QStringLiteral("tactics");
            q.explanation = german ? QStringLiteral("Sc6+ (e5c6) gabelt König und Turm.") : QStringLiteral("Nc6+ (e5c6) forks king and rook.");
            bp.questionPool.push_back(std::move(q));
        }
        {
            ExamQuestion q;
            q.id = QStringLiteral("q2-move-opposition");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Einzelzug] Nimm die direkte Opposition vor dem Bauern ein.")
                              : QStringLiteral("[Single Move] Take direct opposition in front of the pawn.");
            q.fen = QStringLiteral("4k3/8/3K4/4P3/8/8/8/8 w - - 0 1");
            q.acceptedSingleMovesUci = {QStringLiteral("d6e6")};
            q.weight = 2.0;
            q.topic = QStringLiteral("endgame-opposition");
            q.explanation = german ? QStringLiteral("Ke6! (d6e6) sichert die direkte Opposition.") : QStringLiteral("Ke6! (d6e6) secures direct opposition.");
            bp.questionPool.push_back(std::move(q));
        }
        {
            ExamQuestion q;
            q.id = QStringLiteral("q2-move-krk");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Einzelzug] Setze im KRvK-Tablebase-Endspiel sofort matt.")
                              : QStringLiteral("[Single Move] Deliver immediate checkmate in the KRvK tablebase endgame.");
            q.fen = QStringLiteral("5k2/8/5K2/8/8/8/8/7R w - - 0 1");
            q.acceptedSingleMovesUci = {QStringLiteral("h1h8")};
            q.weight = 2.0;
            q.topic = QStringLiteral("endgame-tablebase");
            q.explanation = german ? QStringLiteral("Th8# (h1h8) setzt sofort Matt.") : QStringLiteral("Rh8# (h1h8) delivers immediate mate.");
            bp.questionPool.push_back(std::move(q));
        }

        t.exam = std::move(bp);
        tiers.push_back(std::move(t));
    }

    // Tier 3: ZelyraChess Eröffnungs- & Kombinations-Nachweis
    {
        DiplomaTier t;
        t.id = QStringLiteral("zelyra-diploma-tier-3");
        t.title = german ? QStringLiteral("ZelyraChess Lernstufe III – Eröffnungs- & Kombinations-Nachweis")
                         : QStringLiteral("ZelyraChess Level III – Opening & Combinations Certificate");
        t.goalsSummary = german
            ? QStringLiteral("Sichere Beherrschung klassischer Eröffnungsstrukturen, Fesselungen, Abzugsangriffe und taktischer Kombinationen.")
            : QStringLiteral("Mastery of classical opening structures, pins, discovered attacks, and tactical combinations.");
        t.preparationNotes = german
            ? QStringLiteral("Empfohlene Vorbereitung: Taktikbibliothek (1400–1750) und Prüfungspaket von zelyra.eu.")
            : QStringLiteral("Recommended preparation: Tactics Library (1400–1750) and exam question pack from zelyra.eu.");
        t.requiredCourseId = QStringLiteral("zelyra-strategy-endgame-v1");
        t.requiredLessonIds = {QStringLiteral("lesson-se-opposition")};
        t.disclaimer = disclaimer;
        ExamBlueprint bp;
        bp.id = QStringLiteral("exam-tier-3-v1");
        bp.title = german ? QStringLiteral("Prüfung Lernstufe III (Eröffnung & Kombination)")
                          : QStringLiteral("Level III Exam (Openings & Combinations)");
        bp.description = german ? QStringLiteral("Prüfung zu Eröffnungstheorie, Fesselungen und taktischen Kombinationen.")
                                : QStringLiteral("Exam on opening theory, pins, and tactical combinations.");
        bp.timeLimitSeconds = 1200;
        bp.passThresholdPercent = 75.0;
        bp.allowRetake = true;
        bp.questionCount = 5;
        {
            ExamQuestion q;
            q.id = QStringLiteral("q3-eco-sicilian");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Eröffnung] Welcher schwarze Antwortzug auf 1. e4 eröffnet die Sizilianische Verteidigung?")
                              : QStringLiteral("[Opening] Which Black reply to 1. e4 opens the Sicilian Defense?");
            q.fen = QStringLiteral("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");
            q.acceptedSingleMovesUci = {QStringLiteral("c7c5")};
            q.weight = 1.5;
            q.topic = QStringLiteral("opening");
            q.explanation = german ? QStringLiteral("1...c5 (c7c5) leitet die Sizilianische Verteidigung ein.") : QStringLiteral("1...c5 (c7c5) initiates the Sicilian Defense.");
            bp.questionPool.push_back(std::move(q));
        }
        t.exam = std::move(bp);
        tiers.push_back(std::move(t));
    }

    // Tier 4: ZelyraChess Turnierspieler-Nachweis
    {
        DiplomaTier t;
        t.id = QStringLiteral("zelyra-diploma-tier-4");
        t.title = german ? QStringLiteral("ZelyraChess Lernstufe IV – Turnierspieler-Nachweis")
                         : QStringLiteral("ZelyraChess Level IV – Tournament Player Certificate");
        t.goalsSummary = german
            ? QStringLiteral("Präzise Variantenberechnung, Turnier-Taktik (1750–1950) und typische Mittelspielpläne.")
            : QStringLiteral("Accurate calculation, tournament tactics (1750–1950), and typical middlegame plans.");
        t.preparationNotes = german
            ? QStringLiteral("Empfohlene Vorbereitung: Taktikbibliothek (1750–1950) & Meister-Lehrpartien.")
            : QStringLiteral("Recommended preparation: Tactics Library (1750–1950) & master teaching games.");
        t.requiredCourseId = QStringLiteral("zelyra-strategy-endgame-v1");
        t.requiredLessonIds = {QStringLiteral("lesson-se-zugzwang")};
        t.disclaimer = disclaimer;
        ExamBlueprint bp;
        bp.id = QStringLiteral("exam-tier-4-v1");
        bp.title = german ? QStringLiteral("Prüfung Lernstufe IV (Turnierspieler)")
                          : QStringLiteral("Level IV Exam (Tournament Player)");
        bp.description = german ? QStringLiteral("Anspruchsvolle Turniertaktik und theoretische Eröffnungskenntnisse.")
                                : QStringLiteral("Challenging tournament tactics and theoretical opening knowledge.");
        bp.timeLimitSeconds = 1500;
        bp.passThresholdPercent = 75.0;
        bp.allowRetake = true;
        bp.questionCount = 5;
        {
            ExamQuestion q;
            q.id = QStringLiteral("q4-eco-ruy");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Eröffnung] Welcher Läuferzug nach 1. e4 e5 2. Sf3 Sc6 leitet die Spanische Partie (Ruy Lopez) ein?")
                              : QStringLiteral("[Opening] Which bishop move after 1. e4 e5 2. Nf3 Nc6 starts the Ruy Lopez?");
            q.fen = QStringLiteral("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3");
            q.acceptedSingleMovesUci = {QStringLiteral("f1b5")};
            q.weight = 1.5;
            q.topic = QStringLiteral("opening");
            q.explanation = german ? QStringLiteral("3. Lb5 (f1b5) eröffnet die Spanische Partie.") : QStringLiteral("3. Bb5 (f1b5) opens the Ruy Lopez.");
            bp.questionPool.push_back(std::move(q));
        }
        t.exam = std::move(bp);
        tiers.push_back(std::move(t));
    }

    // Tier 5: ZelyraChess Meisterklassen-Analyse
    {
        DiplomaTier t;
        t.id = QStringLiteral("zelyra-diploma-tier-5");
        t.title = german ? QStringLiteral("ZelyraChess Lernstufe V – Meisterklassen-Analyse")
                         : QStringLiteral("ZelyraChess Level V – Masterclass Analysis Certificate");
        t.goalsSummary = german
            ? QStringLiteral("Tiefe taktische Berechnung (1950–2150), Opfermotive und tiefe ECO-Variantenkenntnis.")
            : QStringLiteral("Deep tactical calculation (1950–2150), sacrificial motifs, and deep ECO variation mastery.");
        t.preparationNotes = german
            ? QStringLiteral("Empfohlene Vorbereitung: Taktik- & Prüfungspaket von zelyra.eu installieren.")
            : QStringLiteral("Recommended preparation: install the tactics & exam pack from zelyra.eu.");
        t.requiredCourseId = QStringLiteral("zelyra-strategy-endgame-v1");
        t.requiredLessonIds = {QStringLiteral("lesson-se-opposition")};
        t.disclaimer = disclaimer;
        ExamBlueprint bp;
        bp.id = QStringLiteral("exam-tier-5-v1");
        bp.title = german ? QStringLiteral("Prüfung Lernstufe V (Meisterklasse)")
                          : QStringLiteral("Level V Exam (Masterclass)");
        bp.description = german ? QStringLiteral("Meisterliche Taktikstellungen und fortgeschrittene Eröffnungstheorie.")
                                : QStringLiteral("Master-level tactical positions and advanced opening theory.");
        bp.timeLimitSeconds = 1800;
        bp.passThresholdPercent = 80.0;
        bp.allowRetake = true;
        bp.questionCount = 5;
        {
            ExamQuestion q;
            q.id = QStringLiteral("q5-eco-qg");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Eröffnung] Welcher Zug nach 1. d4 d5 bildet das Damengambit?")
                              : QStringLiteral("[Opening] Which move after 1. d4 d5 forms the Queen's Gambit?");
            q.fen = QStringLiteral("rnbqkbnr/ppp1pppp/8/3p4/3P4/8/PPP1PPPP/RNBQKBNR w KQkq - 0 2");
            q.acceptedSingleMovesUci = {QStringLiteral("c2c4")};
            q.weight = 1.5;
            q.topic = QStringLiteral("opening");
            q.explanation = german ? QStringLiteral("2. c4 (c2c4) ist das Damengambit.") : QStringLiteral("2. c4 (c2c4) is the Queen's Gambit.");
            bp.questionPool.push_back(std::move(q));
        }
        t.exam = std::move(bp);
        tiers.push_back(std::move(t));
    }

    // Tier 6: ZelyraChess Großmeister-Theorie & Berechnung
    {
        DiplomaTier t;
        t.id = QStringLiteral("zelyra-diploma-tier-6");
        t.title = german ? QStringLiteral("ZelyraChess Lernstufe VI – Großmeister-Theorie")
                         : QStringLiteral("ZelyraChess Level VI – Grandmaster Theory Certificate");
        t.goalsSummary = german
            ? QStringLiteral("Höchste ZelyraChess-Prüfungsstufe: Meister-Kombinationen (2150+) und tiefe Eröffnungstheorie.")
            : QStringLiteral("Highest ZelyraChess exam tier: master combinations (2150+) and deep opening theory.");
        t.preparationNotes = german
            ? QStringLiteral("Empfohlene Vorbereitung: Vollständige Lernpakete von zelyra.eu installieren.")
            : QStringLiteral("Recommended preparation: install the full learning packs from zelyra.eu.");
        t.requiredCourseId = QStringLiteral("zelyra-strategy-endgame-v1");
        t.requiredLessonIds = {QStringLiteral("lesson-se-zugzwang")};
        t.disclaimer = disclaimer;
        ExamBlueprint bp;
        bp.id = QStringLiteral("exam-tier-6-v1");
        bp.title = german ? QStringLiteral("Prüfung Lernstufe VI (Großmeister-Theorie)")
                          : QStringLiteral("Level VI Exam (Grandmaster Theory)");
        bp.description = german ? QStringLiteral("Höchste Schwierigkeitsstufe mit 2150+-Meisterstellungen und Theoriefragen.")
                                : QStringLiteral("Top difficulty exam with 2150+ master positions and deep theory questions.");
        bp.timeLimitSeconds = 1800;
        bp.passThresholdPercent = 80.0;
        bp.allowRetake = true;
        bp.questionCount = 5;
        {
            ExamQuestion q;
            q.id = QStringLiteral("q6-eco-king-indian");
            q.type = QuestionType::SingleMove;
            q.prompt = german ? QStringLiteral("[Eröffnung] Welcher Zug nach 1. d4 Sf6 2. c4 bereitet das Königsindische Fianchetto vor?")
                              : QStringLiteral("[Opening] Which move after 1. d4 Nf6 2. c4 prepares the King's Indian fianchetto?");
            q.fen = QStringLiteral("rnbqkb1r/pppppppp/5n2/8/2PP4/8/PP2PPPP/RNBQKBNR b KQkq - 0 2");
            q.acceptedSingleMovesUci = {QStringLiteral("g7g6")};
            q.weight = 1.5;
            q.topic = QStringLiteral("opening");
            q.explanation = german ? QStringLiteral("2...g6 (g7g6) leitet die Königsindische / Grünfeld-Struktur ein.") : QStringLiteral("2...g6 (g7g6) initiates the King's Indian / Grünfeld structure.");
            bp.questionPool.push_back(std::move(q));
        }
        t.exam = std::move(bp);
        tiers.push_back(std::move(t));
    }

    return tiers;
}

// Persistent local store for downloaded exam question banks (thousands of core-verified questions).
class ExamQuestionBankStore final {
public:
    static constexpr int kFormatVersion = 1;

    explicit ExamQuestionBankStore(QString filePath) : filePath_(std::move(filePath)) {}

    bool load() {
        byTier_.clear();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 32 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        parseQuestionsArray(doc.object().value(QStringLiteral("questions")).toArray(), byTier_);
        return true;
    }

    std::size_t importFromJsonBytes(const QByteArray& bytes) {
        const auto doc = QJsonDocument::fromJson(bytes);
        if (!doc.isObject()) return 0;
        std::map<QString, std::vector<ExamQuestion>> incoming;
        parseQuestionsArray(doc.object().value(QStringLiteral("questions")).toArray(), incoming);
        std::size_t added = 0;
        for (auto& [tierId, qs] : incoming) {
            auto& dst = byTier_[tierId];
            std::map<QString, std::size_t> seen;
            for (std::size_t i = 0; i < dst.size(); ++i) seen[dst[i].id] = i;
            for (auto& q : qs) {
                if (const auto it = seen.find(q.id); it != seen.end()) {
                    dst[it->second] = std::move(q);
                } else {
                    seen[q.id] = dst.size();
                    dst.push_back(std::move(q));
                    ++added;
                }
            }
        }
        (void)persist();
        return added;
    }

    void mergeIntoTiers(std::vector<DiplomaTier>& tiers) const {
        for (auto& tier : tiers) {
            const auto it = byTier_.find(tier.id);
            if (it == byTier_.end() || it->second.empty()) continue;
            tier.exam.questionPool.reserve(tier.exam.questionPool.size() + it->second.size());
            for (const auto& q : it->second) {
                tier.exam.questionPool.push_back(q);
            }
            if (tier.exam.questionPool.size() >= 10) {
                tier.exam.questionCount = 10;
            }
        }
    }

    [[nodiscard]] std::size_t totalQuestionCount() const {
        std::size_t n = 0;
        for (const auto& [k, v] : byTier_) n += v.size();
        return n;
    }

private:
    static void parseQuestionsArray(const QJsonArray& arr, std::map<QString, std::vector<ExamQuestion>>& out) {
        for (const auto& item : arr) {
            if (!item.isObject()) continue;
            const auto o = item.toObject();
            const QString tierId = o.value(QStringLiteral("tierId")).toString(QStringLiteral("zelyra-diploma-tier-1"));
            ExamQuestion q;
            q.id = o.value(QStringLiteral("id")).toString();
            q.type = questionTypeFromString(o.value(QStringLiteral("type")).toString(QStringLiteral("single_move")));
            q.prompt = o.value(QStringLiteral("prompt")).toString();
            q.fen = o.value(QStringLiteral("fen")).toString();
            for (const auto& v : o.value(QStringLiteral("acceptedTextAnswers")).toArray()) {
                if (v.isString()) q.acceptedTextAnswers.push_back(v.toString());
            }
            for (const auto& v : o.value(QStringLiteral("acceptedSingleMovesUci")).toArray()) {
                if (v.isString()) q.acceptedSingleMovesUci.push_back(v.toString());
            }
            for (const auto& v : o.value(QStringLiteral("expectedMoveSequenceUci")).toArray()) {
                if (v.isString()) q.expectedMoveSequenceUci.push_back(v.toString());
            }
            q.weight = o.value(QStringLiteral("weight")).toDouble(1.0);
            q.allowPartialCredit = o.value(QStringLiteral("allowPartialCredit")).toBool(true);
            q.topic = o.value(QStringLiteral("topic")).toString(QStringLiteral("general"));
            q.explanation = o.value(QStringLiteral("explanation")).toString();
            q.source = o.value(QStringLiteral("source")).toString(QStringLiteral("zelyra.eu"));
            q.license = o.value(QStringLiteral("license")).toString(QStringLiteral("CC0-1.0"));
            if (!q.id.isEmpty() && !q.prompt.isEmpty()) {
                out[tierId].push_back(std::move(q));
            }
        }
    }

    bool persist() const {
        if (filePath_.isEmpty()) return false;
        if (!QDir().mkpath(QFileInfo(filePath_).absolutePath())) return false;
        QJsonArray arr;
        for (const auto& [tierId, qs] : byTier_) {
            for (const auto& q : qs) {
                QJsonArray ta, sm, ms;
                for (const auto& s : q.acceptedTextAnswers) ta.append(s);
                for (const auto& s : q.acceptedSingleMovesUci) sm.append(s);
                for (const auto& s : q.expectedMoveSequenceUci) ms.append(s);
                arr.append(QJsonObject{
                    {QStringLiteral("tierId"), tierId},
                    {QStringLiteral("id"), q.id},
                    {QStringLiteral("type"), questionTypeToString(q.type)},
                    {QStringLiteral("prompt"), q.prompt},
                    {QStringLiteral("fen"), q.fen},
                    {QStringLiteral("acceptedTextAnswers"), ta},
                    {QStringLiteral("acceptedSingleMovesUci"), sm},
                    {QStringLiteral("expectedMoveSequenceUci"), ms},
                    {QStringLiteral("weight"), q.weight},
                    {QStringLiteral("allowPartialCredit"), q.allowPartialCredit},
                    {QStringLiteral("topic"), q.topic},
                    {QStringLiteral("explanation"), q.explanation},
                    {QStringLiteral("source"), q.source},
                    {QStringLiteral("license"), q.license},
                });
            }
        }
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("questions"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile f(filePath_);
        if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) {
            f.cancelWriting();
            return false;
        }
        return f.commit();
    }

    QString filePath_;
    std::map<QString, std::vector<ExamQuestion>> byTier_;
};

} // namespace zelyrachess::learning
