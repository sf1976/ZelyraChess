#pragma once

#include "learning/academy_store.h"
#include "learning/exam_and_diploma.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPageSize>
#include <QPdfWriter>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <QTextDocument>
#include <QUuid>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// Phase 3.2: Visual Exam Editor, Weighted Question Pools, Reproducible Revisions,
// Manual Re-grading, Printable PDF/HTML Exam Papers, and Logged Application Exam Mode.

struct WeightedQuestionPool {
    QString id;
    QString name;
    QString topic;
    double poolWeight = 1.0;
    int drawCount = 1;
    std::vector<ExamQuestion> questions;

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray qArr;
        for (const auto& q : questions) {
            qArr.append(QJsonObject{
                {QStringLiteral("id"), q.id},
                {QStringLiteral("type"), questionTypeToString(q.type)},
                {QStringLiteral("prompt"), q.prompt},
                {QStringLiteral("fen"), q.fen},
                {QStringLiteral("acceptedTextAnswers"), QJsonArray::fromStringList(q.acceptedTextAnswers)},
                {QStringLiteral("acceptedSingleMovesUci"), QJsonArray::fromStringList(q.acceptedSingleMovesUci)},
                {QStringLiteral("expectedMoveSequenceUci"), QJsonArray::fromStringList(q.expectedMoveSequenceUci)},
                {QStringLiteral("weight"), q.weight},
                {QStringLiteral("allowPartialCredit"), q.allowPartialCredit},
                {QStringLiteral("topic"), q.topic},
                {QStringLiteral("explanation"), q.explanation},
                {QStringLiteral("source"), q.source},
                {QStringLiteral("license"), q.license},
            });
        }
        return {
            {QStringLiteral("id"), id},
            {QStringLiteral("name"), name},
            {QStringLiteral("topic"), topic},
            {QStringLiteral("poolWeight"), poolWeight},
            {QStringLiteral("drawCount"), drawCount},
            {QStringLiteral("questions"), qArr},
        };
    }

    static WeightedQuestionPool fromJson(const QJsonObject& obj) {
        WeightedQuestionPool p;
        p.id = obj.value(QStringLiteral("id")).toString();
        p.name = obj.value(QStringLiteral("name")).toString();
        p.topic = obj.value(QStringLiteral("topic")).toString();
        p.poolWeight = std::max(0.1, obj.value(QStringLiteral("poolWeight")).toDouble(1.0));
        p.drawCount = std::clamp(obj.value(QStringLiteral("drawCount")).toInt(1), 0, 200);
        auto readList = [](const QJsonValue& v) {
            QStringList out;
            for (const auto& el : v.toArray()) out.push_back(el.toString());
            return out;
        };
        for (const auto& v : obj.value(QStringLiteral("questions")).toArray()) {
            const auto qo = v.toObject();
            ExamQuestion q;
            q.id = qo.value(QStringLiteral("id")).toString();
            q.type = questionTypeFromString(qo.value(QStringLiteral("type")).toString());
            q.prompt = qo.value(QStringLiteral("prompt")).toString();
            q.fen = qo.value(QStringLiteral("fen")).toString();
            q.acceptedTextAnswers = readList(qo.value(QStringLiteral("acceptedTextAnswers")));
            q.acceptedSingleMovesUci = readList(qo.value(QStringLiteral("acceptedSingleMovesUci")));
            q.expectedMoveSequenceUci = readList(qo.value(QStringLiteral("expectedMoveSequenceUci")));
            q.weight = std::max(0.1, qo.value(QStringLiteral("weight")).toDouble(1.0));
            q.allowPartialCredit = qo.value(QStringLiteral("allowPartialCredit")).toBool(true);
            q.topic = qo.value(QStringLiteral("topic")).toString(QStringLiteral("general"));
            q.explanation = qo.value(QStringLiteral("explanation")).toString();
            q.source = qo.value(QStringLiteral("source")).toString(QStringLiteral("Local Coach Exam"));
            q.license = qo.value(QStringLiteral("license")).toString(QStringLiteral("CC-BY-SA-4.0"));
            p.questions.push_back(std::move(q));
        }
        return p;
    }
};

struct DrawnExamQuestion {
    QString poolId;
    QString poolName;
    double effectiveMaxPoints = 1.0;
    ExamQuestion question;
};

struct CustomExamBlueprint {
    QString id;
    QString title;
    QString author;
    int revision = 1;
    QString revisionHash;
    std::uint64_t defaultSeed = 20260101ULL;
    int timeLimitMinutes = 30;
    double passThresholdPercent = 70.0;
    QString createdUtc;
    std::vector<WeightedQuestionPool> pools;

    [[nodiscard]] QString computeRevisionHash() const {
        QJsonArray poolArr;
        for (const auto& p : pools) poolArr.append(p.toJson());
        const QJsonObject canonical{
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("revision"), revision},
            {QStringLiteral("timeLimitMinutes"), timeLimitMinutes},
            {QStringLiteral("passThresholdPercent"), passThresholdPercent},
            {QStringLiteral("pools"), poolArr},
        };
        const QByteArray bytes = QJsonDocument(canonical).toJson(QJsonDocument::Compact);
        return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
    }

    void freezeNewRevision() {
        ++revision;
        revisionHash = computeRevisionHash();
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray poolArr;
        for (const auto& p : pools) poolArr.append(p.toJson());
        return {
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("author"), author},
            {QStringLiteral("revision"), revision},
            {QStringLiteral("revisionHash"), revisionHash.isEmpty() ? computeRevisionHash() : revisionHash},
            {QStringLiteral("defaultSeed"), QString::number(static_cast<qulonglong>(defaultSeed))},
            {QStringLiteral("timeLimitMinutes"), timeLimitMinutes},
            {QStringLiteral("passThresholdPercent"), passThresholdPercent},
            {QStringLiteral("createdUtc"), createdUtc},
            {QStringLiteral("pools"), poolArr},
        };
    }

    static CustomExamBlueprint fromJson(const QJsonObject& obj) {
        CustomExamBlueprint bp;
        bp.id = obj.value(QStringLiteral("id")).toString();
        bp.title = obj.value(QStringLiteral("title")).toString();
        bp.author = obj.value(QStringLiteral("author")).toString();
        bp.revision = std::max(1, obj.value(QStringLiteral("revision")).toInt(1));
        bp.revisionHash = obj.value(QStringLiteral("revisionHash")).toString();
        bp.defaultSeed = obj.value(QStringLiteral("defaultSeed")).toString(QStringLiteral("20260101")).toULongLong();
        bp.timeLimitMinutes = std::clamp(obj.value(QStringLiteral("timeLimitMinutes")).toInt(30), 1, 360);
        bp.passThresholdPercent = std::clamp(obj.value(QStringLiteral("passThresholdPercent")).toDouble(70.0), 1.0, 100.0);
        bp.createdUtc = obj.value(QStringLiteral("createdUtc")).toString();
        for (const auto& v : obj.value(QStringLiteral("pools")).toArray()) {
            if (v.isObject()) bp.pools.push_back(WeightedQuestionPool::fromJson(v.toObject()));
        }
        if (bp.revisionHash.isEmpty()) bp.revisionHash = bp.computeRevisionHash();
        return bp;
    }
};

struct ExamAnswerRecord {
    QString questionId;
    QString promptSnapshot;
    QString submittedAnswer;
    double autoPoints = 0.0;
    double maxPoints = 1.0;
    std::optional<double> manualOverridePoints;
    QString manualGradeNote;

    [[nodiscard]] double finalPoints() const {
        return manualOverridePoints.has_value() ? *manualOverridePoints : autoPoints;
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonObject obj{
            {QStringLiteral("questionId"), questionId},
            {QStringLiteral("promptSnapshot"), promptSnapshot},
            {QStringLiteral("submittedAnswer"), submittedAnswer},
            {QStringLiteral("autoPoints"), autoPoints},
            {QStringLiteral("maxPoints"), maxPoints},
            {QStringLiteral("manualGradeNote"), manualGradeNote},
        };
        if (manualOverridePoints.has_value()) {
            obj.insert(QStringLiteral("manualOverridePoints"), *manualOverridePoints);
        }
        return obj;
    }

    static ExamAnswerRecord fromJson(const QJsonObject& obj) {
        ExamAnswerRecord r;
        r.questionId = obj.value(QStringLiteral("questionId")).toString();
        r.promptSnapshot = obj.value(QStringLiteral("promptSnapshot")).toString();
        r.submittedAnswer = obj.value(QStringLiteral("submittedAnswer")).toString();
        r.autoPoints = obj.value(QStringLiteral("autoPoints")).toDouble(0.0);
        r.maxPoints = std::max(0.1, obj.value(QStringLiteral("maxPoints")).toDouble(1.0));
        if (obj.contains(QStringLiteral("manualOverridePoints"))) {
            r.manualOverridePoints = obj.value(QStringLiteral("manualOverridePoints")).toDouble();
        }
        r.manualGradeNote = obj.value(QStringLiteral("manualGradeNote")).toString();
        return r;
    }
};

struct ExamSessionEvent {
    QString timestampUtc;
    QString eventKind; // "Started", "AnswerUpdated", "FocusLost", "FocusRegained", "Submitted", "ManualRegrade"
    QString detail;

    [[nodiscard]] QJsonObject toJson() const {
        return {
            {QStringLiteral("timestampUtc"), timestampUtc},
            {QStringLiteral("eventKind"), eventKind},
            {QStringLiteral("detail"), detail},
        };
    }

    static ExamSessionEvent fromJson(const QJsonObject& obj) {
        return {
            obj.value(QStringLiteral("timestampUtc")).toString(),
            obj.value(QStringLiteral("eventKind")).toString(),
            obj.value(QStringLiteral("detail")).toString(),
        };
    }
};

struct ExamAttemptRecord {
    QString attemptId;
    QString blueprintId;
    QString blueprintTitle;
    int blueprintRevision = 1;
    QString revisionHash;
    std::uint64_t seed = 0;
    QString candidateName;
    QString startedUtc;
    QString submittedUtc;
    int focusLossCount = 0;
    double passThresholdPercent = 70.0;
    double earnedPoints = 0.0;
    double maxPoints = 0.0;
    bool passed = false;
    QString offlineBoundaryNotice;
    std::vector<ExamAnswerRecord> answers;
    std::vector<ExamSessionEvent> auditLog;

    void recomputeTotals() {
        earnedPoints = 0.0;
        maxPoints = 0.0;
        for (const auto& a : answers) {
            earnedPoints += std::clamp(a.finalPoints(), 0.0, a.maxPoints);
            maxPoints += a.maxPoints;
        }
        const double pct = (maxPoints > 0.0) ? (100.0 * earnedPoints / maxPoints) : 0.0;
        passed = pct + 1e-6 >= passThresholdPercent;
    }

    [[nodiscard]] double scorePercent() const {
        return (maxPoints > 0.0) ? (100.0 * earnedPoints / maxPoints) : 0.0;
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray ansArr, logArr;
        for (const auto& a : answers) ansArr.append(a.toJson());
        for (const auto& ev : auditLog) logArr.append(ev.toJson());
        return {
            {QStringLiteral("attemptId"), attemptId},
            {QStringLiteral("blueprintId"), blueprintId},
            {QStringLiteral("blueprintTitle"), blueprintTitle},
            {QStringLiteral("blueprintRevision"), blueprintRevision},
            {QStringLiteral("revisionHash"), revisionHash},
            {QStringLiteral("seed"), QString::number(static_cast<qulonglong>(seed))},
            {QStringLiteral("candidateName"), candidateName},
            {QStringLiteral("startedUtc"), startedUtc},
            {QStringLiteral("submittedUtc"), submittedUtc},
            {QStringLiteral("focusLossCount"), focusLossCount},
            {QStringLiteral("passThresholdPercent"), passThresholdPercent},
            {QStringLiteral("earnedPoints"), earnedPoints},
            {QStringLiteral("maxPoints"), maxPoints},
            {QStringLiteral("passed"), passed},
            {QStringLiteral("offlineBoundaryNotice"), offlineBoundaryNotice},
            {QStringLiteral("answers"), ansArr},
            {QStringLiteral("auditLog"), logArr},
        };
    }

    static ExamAttemptRecord fromJson(const QJsonObject& obj) {
        ExamAttemptRecord rec;
        rec.attemptId = obj.value(QStringLiteral("attemptId")).toString();
        rec.blueprintId = obj.value(QStringLiteral("blueprintId")).toString();
        rec.blueprintTitle = obj.value(QStringLiteral("blueprintTitle")).toString();
        rec.blueprintRevision = obj.value(QStringLiteral("blueprintRevision")).toInt(1);
        rec.revisionHash = obj.value(QStringLiteral("revisionHash")).toString();
        rec.seed = obj.value(QStringLiteral("seed")).toString().toULongLong();
        rec.candidateName = obj.value(QStringLiteral("candidateName")).toString();
        rec.startedUtc = obj.value(QStringLiteral("startedUtc")).toString();
        rec.submittedUtc = obj.value(QStringLiteral("submittedUtc")).toString();
        rec.focusLossCount = obj.value(QStringLiteral("focusLossCount")).toInt(0);
        rec.passThresholdPercent = obj.value(QStringLiteral("passThresholdPercent")).toDouble(70.0);
        rec.offlineBoundaryNotice = obj.value(QStringLiteral("offlineBoundaryNotice")).toString();
        for (const auto& v : obj.value(QStringLiteral("answers")).toArray()) {
            if (v.isObject()) rec.answers.push_back(ExamAnswerRecord::fromJson(v.toObject()));
        }
        for (const auto& v : obj.value(QStringLiteral("auditLog")).toArray()) {
            if (v.isObject()) rec.auditLog.push_back(ExamSessionEvent::fromJson(v.toObject()));
        }
        rec.recomputeTotals();
        return rec;
    }
};

class ExamEditorStore final {
public:
    static constexpr const char* kSchemaVersion = "zelyra-exam-studio/v1";
    static constexpr const char* kOfflineBoundaryNotice =
        "Local offline exam mode logs timing, answers, and window focus changes inside ZelyraChess. "
        "It cannot technically prevent external aids (other devices, printed books, or external engines) "
        "and is not a federation-accredited proctoring system.";

    explicit ExamEditorStore(QString storagePath) : storagePath_(std::move(storagePath)) {}

    [[nodiscard]] const QString& storagePath() const { return storagePath_; }
    [[nodiscard]] const std::vector<CustomExamBlueprint>& blueprints() const { return blueprints_; }
    [[nodiscard]] std::vector<CustomExamBlueprint>& blueprints() { return blueprints_; }
    [[nodiscard]] const std::vector<ExamAttemptRecord>& attempts() const { return attempts_; }
    [[nodiscard]] std::vector<ExamAttemptRecord>& attempts() { return attempts_; }

    bool load() {
        QFile f(storagePath_);
        if (!f.exists()) {
            blueprints_.clear();
            attempts_.clear();
            seedDefaultBlueprintIfEmpty();
            return true;
        }
        if (!f.open(QIODevice::ReadOnly)) return false;
        const auto doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("schema")).toString() != QString::fromLatin1(kSchemaVersion)) return false;
        blueprints_.clear();
        attempts_.clear();
        for (const auto& v : root.value(QStringLiteral("blueprints")).toArray()) {
            if (v.isObject()) blueprints_.push_back(CustomExamBlueprint::fromJson(v.toObject()));
        }
        for (const auto& v : root.value(QStringLiteral("attempts")).toArray()) {
            if (v.isObject()) attempts_.push_back(ExamAttemptRecord::fromJson(v.toObject()));
        }
        return true;
    }

    bool save() const {
        if (storagePath_.trimmed().isEmpty()) return false;
        QDir().mkpath(QFileInfo(storagePath_).absolutePath());
        QJsonArray bpArr, attArr;
        for (const auto& bp : blueprints_) bpArr.append(bp.toJson());
        for (const auto& att : attempts_) attArr.append(att.toJson());
        const QJsonObject root{
            {QStringLiteral("schema"), QString::fromLatin1(kSchemaVersion)},
            {QStringLiteral("updatedUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
            {QStringLiteral("blueprints"), bpArr},
            {QStringLiteral("attempts"), attArr},
        };
        const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
        QSaveFile f(storagePath_);
        return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
    }

    // Platform-independent SplitMix64 deterministic draw across weighted pools
    [[nodiscard]] static std::vector<DrawnExamQuestion> drawDeterministicPaper(
        const CustomExamBlueprint& blueprint, std::uint64_t seed) {
        auto nextU64 = [&seed]() -> std::uint64_t {
            std::uint64_t z = (seed += 0x9e3779b97f4a7c15ULL);
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            return z ^ (z >> 31);
        };
        // Mix blueprint revision into seed so each revision is explicitly tied to its draw
        seed ^= static_cast<std::uint64_t>(blueprint.revision) * 0x9e3779b97f4a7c15ULL;

        std::vector<DrawnExamQuestion> paper;
        for (const auto& pool : blueprint.pools) {
            if (pool.questions.empty() || pool.drawCount <= 0) continue;
            std::vector<std::size_t> indices(pool.questions.size());
            for (std::size_t i = 0; i < indices.size(); ++i) indices[i] = i;
            // Deterministic Fisher-Yates shuffle
            for (std::size_t i = indices.size(); i > 1; --i) {
                const std::size_t j = static_cast<std::size_t>(nextU64() % i);
                std::swap(indices[i - 1], indices[j]);
            }
            const std::size_t take = std::min<std::size_t>(indices.size(), static_cast<std::size_t>(pool.drawCount));
            for (std::size_t k = 0; k < take; ++k) {
                const auto& q = pool.questions[indices[k]];
                paper.push_back({pool.id, pool.name, q.weight * pool.poolWeight, q});
            }
        }
        return paper;
    }

    // Automatic evaluation of one drawn question (supports Rule, Text, Position, SingleMove, MoveSequence)
    [[nodiscard]] static double evaluateAutoAnswer(const DrawnExamQuestion& drawn, const QString& rawAnswer) {
        const QString ans = rawAnswer.trimmed();
        if (ans.isEmpty()) return 0.0;
        const auto& q = drawn.question;
        if (q.type == QuestionType::Rule || q.type == QuestionType::Text || q.type == QuestionType::Position) {
            for (const auto& acc : q.acceptedTextAnswers) {
                if (ans.compare(acc.trimmed(), Qt::CaseInsensitive) == 0) return drawn.effectiveMaxPoints;
            }
            return 0.0;
        }
        if (q.type == QuestionType::SingleMove) {
            const auto pos = chess::Position::fromFen(q.fen.toStdString());
            if (!pos) return 0.0;
            QString normalizedUci = ans.toLower();
            if (const auto sanMove = notation::parseSan(*pos, ans.toStdString())) {
                if (const auto u = notation::formatUci(*pos, *sanMove)) {
                    normalizedUci = QString::fromStdString(*u);
                }
            }
            for (const auto& acc : q.acceptedSingleMovesUci) {
                if (normalizedUci == acc.trimmed().toLower()) return drawn.effectiveMaxPoints;
            }
            return 0.0;
        }
        if (q.type == QuestionType::MoveSequence) {
            const QStringList tokens = ans.split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
            if (tokens.isEmpty() || q.expectedMoveSequenceUci.isEmpty()) return 0.0;
            int matched = 0;
            auto posOpt = chess::Position::fromFen(q.fen.toStdString());
            if (!posOpt) return 0.0;
            chess::Position cur = *posOpt;
            const int n = std::min(tokens.size(), q.expectedMoveSequenceUci.size());
            for (int i = 0; i < n; ++i) {
                QString tokUci = tokens[i].toLower();
                std::optional<chess::Move> mv = notation::parseSan(cur, tokens[i].toStdString());
                if (!mv) mv = notation::parseUci(cur, tokUci.toStdString());
                if (!mv) break;
                if (const auto u = notation::formatUci(cur, *mv)) tokUci = QString::fromStdString(*u);
                if (tokUci != q.expectedMoveSequenceUci[i].trimmed().toLower()) break;
                ++matched;
                const auto next = cur.played(*mv);
                if (!next) break;
                cur = *next;
            }
            if (matched == q.expectedMoveSequenceUci.size()) return drawn.effectiveMaxPoints;
            if (q.allowPartialCredit && matched > 0) {
                return drawn.effectiveMaxPoints * (static_cast<double>(matched) / static_cast<double>(q.expectedMoveSequenceUci.size()));
            }
            return 0.0;
        }
        return 0.0;
    }

    bool applyManualGradeOverride(
        const QString& attemptId,
        const QString& questionId,
        double newPoints,
        const QString& coachComment) {
        for (auto& att : attempts_) {
            if (att.attemptId != attemptId) continue;
            for (auto& ans : att.answers) {
                if (ans.questionId != questionId) continue;
                ans.manualOverridePoints = std::clamp(newPoints, 0.0, ans.maxPoints);
                ans.manualGradeNote = coachComment.trimmed();
                att.recomputeTotals();
                att.auditLog.push_back({
                    QDateTime::currentDateTimeUtc().toString(Qt::ISODate),
                    QStringLiteral("ManualRegrade"),
                    QStringLiteral("Question %1 -> %2/%3 (%4)")
                        .arg(questionId)
                        .arg(*ans.manualOverridePoints, 0, 'f', 2)
                        .arg(ans.maxPoints, 0, 'f', 2)
                        .arg(ans.manualGradeNote),
                });
                return save();
            }
        }
        return false;
    }

    [[nodiscard]] static QString renderExamPaperHtml(
        const CustomExamBlueprint& blueprint,
        const std::vector<DrawnExamQuestion>& drawn,
        std::uint64_t seed,
        bool includeSolutions) {
        double totalPts = 0.0;
        for (const auto& d : drawn) totalPts += d.effectiveMaxPoints;

        QString html;
        html += QStringLiteral(
            "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>%1</title>"
            "<style>"
            "body{font-family:sans-serif;color:#0f172a;margin:24px;line-height:1.45;}"
            "h1{margin:0 0 6px 0;font-size:20px;}"
            ".meta{color:#475569;font-size:12px;margin-bottom:14px;}"
            ".notice{font-size:11px;color:#475569;background:#f1f5f9;border-left:3px solid #287a50;padding:6px 10px;margin-bottom:14px;}"
            ".q{border:1px solid #cbd5e1;border-radius:8px;padding:12px;margin-bottom:12px;page-break-inside:avoid;}"
            ".row{display:flex;gap:14px;align-items:flex-start;}"
            ".pts{font-size:12px;font-weight:700;color:#287a50;}"
            ".line{border-bottom:1px dashed #94a3b8;height:22px;margin-top:8px;}"
            ".sol{margin-top:8px;padding:6px 8px;background:#ecfdf5;border-left:3px solid #059669;font-size:12px;}"
            "footer{margin-top:18px;font-size:11px;color:#64748b;border-top:1px solid #e2e8f0;padding-top:8px;}"
            "</style></head><body>\n")
            .arg(blueprint.title.toHtmlEscaped());
        html += QStringLiteral("<h1>%1%2</h1>\n")
                    .arg(blueprint.title.toHtmlEscaped(),
                         includeSolutions ? QStringLiteral(" — Lösungs- & Bewertungsschlüssel") : QString{});
        html += QStringLiteral(
            "<div class=\"meta\">Revision: v%1 (%2) &bull; Seed: %3 &bull; Zeitlimit: %4 Min. &bull; "
            "Gesamtpunkte: %5 &bull; Bestehensgrenze: %6% &bull; Prüfling: _______________________</div>\n")
            .arg(blueprint.revision)
            .arg(blueprint.revisionHash.left(12).toHtmlEscaped())
            .arg(static_cast<qulonglong>(seed))
            .arg(blueprint.timeLimitMinutes)
            .arg(totalPts, 0, 'f', 1)
            .arg(blueprint.passThresholdPercent, 0, 'f', 0);
        html += QStringLiteral("<div class=\"notice\">%1</div>\n")
                    .arg(QString::fromLatin1(kOfflineBoundaryNotice).toHtmlEscaped());

        int idx = 1;
        for (const auto& d : drawn) {
            const auto& q = d.question;
            html += QStringLiteral("<div class=\"q\"><div class=\"row\">");
            if (!q.fen.trimmed().isEmpty()) {
                html += QStringLiteral("<div>%1</div>").arg(AcademyStore::renderBoardSvgFromFen(q.fen, 168));
            }
            html += QStringLiteral("<div style=\"flex:1;\"><strong>Frage %1</strong> "
                                   "<span class=\"pts\">[%2 Pkt. &bull; Pool: %3]</span><p>%4</p>")
                        .arg(idx++)
                        .arg(d.effectiveMaxPoints, 0, 'f', 1)
                        .arg(d.poolName.toHtmlEscaped(), q.prompt.toHtmlEscaped());
            if (includeSolutions) {
                QString keyText;
                if (!q.acceptedTextAnswers.isEmpty()) keyText = q.acceptedTextAnswers.join(QStringLiteral(" / "));
                else if (!q.acceptedSingleMovesUci.isEmpty()) keyText = q.acceptedSingleMovesUci.join(QStringLiteral(" / "));
                else if (!q.expectedMoveSequenceUci.isEmpty()) keyText = q.expectedMoveSequenceUci.join(QStringLiteral(" → "));
                html += QStringLiteral("<div class=\"sol\"><strong>Erwartete Lösung:</strong> %1<br>%2</div>")
                            .arg(keyText.toHtmlEscaped(), q.explanation.toHtmlEscaped());
            } else {
                html += QStringLiteral("<div class=\"line\"></div><div class=\"line\"></div>");
            }
            html += QStringLiteral("</div></div></div>\n");
        }
        html += QStringLiteral("<footer>ZelyraChess Prüfungsstudio (Offline-Lernnachweis, keine Verbands-/FIDE-Prüfung) &bull; Schema %1</footer></body></html>\n")
                    .arg(QString::fromLatin1(kSchemaVersion));
        return html;
    }

    static bool exportExamPaperPdf(
        const QString& pdfPath,
        const CustomExamBlueprint& blueprint,
        const std::vector<DrawnExamQuestion>& drawn,
        std::uint64_t seed,
        bool includeSolutions) {
        if (pdfPath.trimmed().isEmpty()) return false;
        QPdfWriter writer(pdfPath);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setResolution(96);
        writer.setTitle(blueprint.title);
        writer.setCreator(QStringLiteral("ZelyraChess Exam Studio"));
        QTextDocument doc;
        doc.setHtml(renderExamPaperHtml(blueprint, drawn, seed, includeSolutions));
        doc.setPageSize(QSizeF(writer.width(), writer.height()));
        doc.print(&writer);
        return QFileInfo::exists(pdfPath) && QFileInfo(pdfPath).size() > 0;
    }

private:
    void seedDefaultBlueprintIfEmpty() {
        if (!blueprints_.empty()) return;
        CustomExamBlueprint bp;
        bp.id = QStringLiteral("bp_club_basics_v1");
        bp.title = QStringLiteral("Vereins- & Schulprüfung: Regeln & Taktik (Stufe 1)");
        bp.author = QStringLiteral("ZelyraChess");
        bp.revision = 1;
        bp.defaultSeed = 20261222ULL;
        bp.timeLimitMinutes = 20;
        bp.passThresholdPercent = 70.0;
        bp.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

        WeightedQuestionPool rulesPool;
        rulesPool.id = QStringLiteral("pool_rules");
        rulesPool.name = QStringLiteral("Schachregeln");
        rulesPool.topic = QStringLiteral("rules");
        rulesPool.poolWeight = 1.0;
        rulesPool.drawCount = 1;
        {
            ExamQuestion q;
            q.id = QStringLiteral("q_rule_stalemate");
            q.type = QuestionType::Rule;
            q.prompt = QStringLiteral("Wie lautet das Ergebnis, wenn der Spieler am Zug keinen legalen Zug hat und sein König nicht im Schach steht?");
            q.acceptedTextAnswers = {QStringLiteral("Patt"), QStringLiteral("Remis"), QStringLiteral("Stalemate"), QStringLiteral("Draw")};
            q.weight = 1.0;
            q.explanation = QStringLiteral("Kein legaler Zug ohne Schachgebot ist ein Patt (Remis).");
            rulesPool.questions.push_back(std::move(q));
        }

        WeightedQuestionPool tacticsPool;
        tacticsPool.id = QStringLiteral("pool_tactics");
        tacticsPool.name = QStringLiteral("Matt & Taktik");
        tacticsPool.topic = QStringLiteral("tactics");
        tacticsPool.poolWeight = 2.0;
        tacticsPool.drawCount = 1;
        {
            ExamQuestion q;
            q.id = QStringLiteral("q_tac_backrank");
            q.type = QuestionType::SingleMove;
            q.prompt = QStringLiteral("Weiß am Zug setzt in einem Zug schachmatt (Antwort als SAN oder UCI, z. B. Da7# oder a1a8).");
            q.fen = QStringLiteral("6k1/5ppp/8/8/8/8/5PPP/4R1K1 w - - 0 1");
            q.acceptedSingleMovesUci = {QStringLiteral("e1e8")};
            q.weight = 1.0;
            q.explanation = QStringLiteral("1. Te8# ist ein klassisches Grundreihenmatt.");
            tacticsPool.questions.push_back(std::move(q));
        }

        bp.pools.push_back(std::move(rulesPool));
        bp.pools.push_back(std::move(tacticsPool));
        bp.revisionHash = bp.computeRevisionHash();
        blueprints_.push_back(std::move(bp));
        (void)save();
    }

    QString storagePath_;
    std::vector<CustomExamBlueprint> blueprints_;
    std::vector<ExamAttemptRecord> attempts_;
};

} // namespace zelyrachess::learning
