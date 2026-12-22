#pragma once

#include "core/chess/position.h"

#include <QCryptographicHash>
#include <QDate>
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
#include <QUuid>
#include <algorithm>
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// Phase 3.1: Local Coach, School & Club Academy Store (offline-first, GDPR-ready single-student erasure).

enum class AcademyRole { Coach, Student };

struct LearningPlanItem {
    QString id;
    QString topic;
    QString goalDescription;
    int weeklyTargetExercises = 10;
    int completedExercises = 0;
    bool completed = false;

    [[nodiscard]] QJsonObject toJson() const {
        return {
            {QStringLiteral("id"), id},
            {QStringLiteral("topic"), topic},
            {QStringLiteral("goalDescription"), goalDescription},
            {QStringLiteral("weeklyTargetExercises"), weeklyTargetExercises},
            {QStringLiteral("completedExercises"), completedExercises},
            {QStringLiteral("completed"), completed},
        };
    }

    static LearningPlanItem fromJson(const QJsonObject& obj) {
        LearningPlanItem item;
        item.id = obj.value(QStringLiteral("id")).toString();
        item.topic = obj.value(QStringLiteral("topic")).toString();
        item.goalDescription = obj.value(QStringLiteral("goalDescription")).toString();
        item.weeklyTargetExercises = std::clamp(obj.value(QStringLiteral("weeklyTargetExercises")).toInt(10), 1, 500);
        item.completedExercises = std::max(0, obj.value(QStringLiteral("completedExercises")).toInt(0));
        item.completed = obj.value(QStringLiteral("completed")).toBool(false);
        return item;
    }
};

struct AcademyGroup {
    QString id;
    QString name;
    QString coachName;
    QString description;
    QString createdUtc;

    [[nodiscard]] QJsonObject toJson() const {
        return {
            {QStringLiteral("id"), id},
            {QStringLiteral("name"), name},
            {QStringLiteral("coachName"), coachName},
            {QStringLiteral("description"), description},
            {QStringLiteral("createdUtc"), createdUtc},
        };
    }

    static AcademyGroup fromJson(const QJsonObject& obj) {
        AcademyGroup g;
        g.id = obj.value(QStringLiteral("id")).toString();
        g.name = obj.value(QStringLiteral("name")).toString();
        g.coachName = obj.value(QStringLiteral("coachName")).toString();
        g.description = obj.value(QStringLiteral("description")).toString();
        g.createdUtc = obj.value(QStringLiteral("createdUtc")).toString();
        return g;
    }
};

struct AcademyStudent {
    QString id;
    QString displayName;
    QString groupId;
    int ratingEstimate = 1000;
    QString notes;
    QString createdUtc;
    std::vector<LearningPlanItem> learningPlan;

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray planArr;
        for (const auto& p : learningPlan) planArr.append(p.toJson());
        return {
            {QStringLiteral("id"), id},
            {QStringLiteral("displayName"), displayName},
            {QStringLiteral("groupId"), groupId},
            {QStringLiteral("ratingEstimate"), ratingEstimate},
            {QStringLiteral("notes"), notes},
            {QStringLiteral("createdUtc"), createdUtc},
            {QStringLiteral("learningPlan"), planArr},
        };
    }

    static AcademyStudent fromJson(const QJsonObject& obj) {
        AcademyStudent s;
        s.id = obj.value(QStringLiteral("id")).toString();
        s.displayName = obj.value(QStringLiteral("displayName")).toString();
        s.groupId = obj.value(QStringLiteral("groupId")).toString();
        s.ratingEstimate = std::clamp(obj.value(QStringLiteral("ratingEstimate")).toInt(1000), 100, 3500);
        s.notes = obj.value(QStringLiteral("notes")).toString();
        s.createdUtc = obj.value(QStringLiteral("createdUtc")).toString();
        for (const auto& v : obj.value(QStringLiteral("learningPlan")).toArray()) {
            if (v.isObject()) s.learningPlan.push_back(LearningPlanItem::fromJson(v.toObject()));
        }
        return s;
    }
};

struct WorksheetExercise {
    QString title;
    QString fen;
    QString prompt;
    QString solutionSan;
    QString hint;

    [[nodiscard]] QJsonObject toJson() const {
        return {
            {QStringLiteral("title"), title},
            {QStringLiteral("fen"), fen},
            {QStringLiteral("prompt"), prompt},
            {QStringLiteral("solutionSan"), solutionSan},
            {QStringLiteral("hint"), hint},
        };
    }

    static WorksheetExercise fromJson(const QJsonObject& obj) {
        WorksheetExercise ex;
        ex.title = obj.value(QStringLiteral("title")).toString();
        ex.fen = obj.value(QStringLiteral("fen")).toString();
        ex.prompt = obj.value(QStringLiteral("prompt")).toString();
        ex.solutionSan = obj.value(QStringLiteral("solutionSan")).toString();
        ex.hint = obj.value(QStringLiteral("hint")).toString();
        return ex;
    }
};

enum class HomeworkStatus { Pending, InProgress, Completed };

struct HomeworkSubmission {
    QString studentId;
    HomeworkStatus status = HomeworkStatus::Pending;
    int scorePercent = 0;
    QString studentAnswer;
    QString coachFeedback;
    QString updatedUtc;

    [[nodiscard]] QJsonObject toJson() const {
        QString st = QStringLiteral("pending");
        if (status == HomeworkStatus::InProgress) st = QStringLiteral("in_progress");
        else if (status == HomeworkStatus::Completed) st = QStringLiteral("completed");
        return {
            {QStringLiteral("studentId"), studentId},
            {QStringLiteral("status"), st},
            {QStringLiteral("scorePercent"), scorePercent},
            {QStringLiteral("studentAnswer"), studentAnswer},
            {QStringLiteral("coachFeedback"), coachFeedback},
            {QStringLiteral("updatedUtc"), updatedUtc},
        };
    }

    static HomeworkSubmission fromJson(const QJsonObject& obj) {
        HomeworkSubmission sub;
        sub.studentId = obj.value(QStringLiteral("studentId")).toString();
        const QString st = obj.value(QStringLiteral("status")).toString();
        if (st == QStringLiteral("in_progress")) sub.status = HomeworkStatus::InProgress;
        else if (st == QStringLiteral("completed")) sub.status = HomeworkStatus::Completed;
        else sub.status = HomeworkStatus::Pending;
        sub.scorePercent = std::clamp(obj.value(QStringLiteral("scorePercent")).toInt(0), 0, 100);
        sub.studentAnswer = obj.value(QStringLiteral("studentAnswer")).toString();
        sub.coachFeedback = obj.value(QStringLiteral("coachFeedback")).toString();
        sub.updatedUtc = obj.value(QStringLiteral("updatedUtc")).toString();
        return sub;
    }
};

struct HomeworkAssignment {
    QString id;
    QString title;
    QString groupId;      // assigned to entire group when non-empty
    QString studentId;    // or assigned to a single student when non-empty
    QString topic;
    QString dueDateIso;   // YYYY-MM-DD
    QString instructions;
    QString createdUtc;
    std::vector<WorksheetExercise> exercises;
    std::map<QString, HomeworkSubmission> submissions; // keyed by studentId

    [[nodiscard]] bool isOverdue(const QDate& today = QDate::currentDate()) const {
        const QDate due = QDate::fromString(dueDateIso, Qt::ISODate);
        return due.isValid() && today > due;
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray exArr;
        for (const auto& ex : exercises) exArr.append(ex.toJson());
        QJsonArray subArr;
        for (const auto& [sid, sub] : submissions) subArr.append(sub.toJson());
        return {
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("groupId"), groupId},
            {QStringLiteral("studentId"), studentId},
            {QStringLiteral("topic"), topic},
            {QStringLiteral("dueDateIso"), dueDateIso},
            {QStringLiteral("instructions"), instructions},
            {QStringLiteral("createdUtc"), createdUtc},
            {QStringLiteral("exercises"), exArr},
            {QStringLiteral("submissions"), subArr},
        };
    }

    static HomeworkAssignment fromJson(const QJsonObject& obj) {
        HomeworkAssignment hw;
        hw.id = obj.value(QStringLiteral("id")).toString();
        hw.title = obj.value(QStringLiteral("title")).toString();
        hw.groupId = obj.value(QStringLiteral("groupId")).toString();
        hw.studentId = obj.value(QStringLiteral("studentId")).toString();
        hw.topic = obj.value(QStringLiteral("topic")).toString();
        hw.dueDateIso = obj.value(QStringLiteral("dueDateIso")).toString();
        hw.instructions = obj.value(QStringLiteral("instructions")).toString();
        hw.createdUtc = obj.value(QStringLiteral("createdUtc")).toString();
        for (const auto& v : obj.value(QStringLiteral("exercises")).toArray()) {
            if (v.isObject()) hw.exercises.push_back(WorksheetExercise::fromJson(v.toObject()));
        }
        for (const auto& v : obj.value(QStringLiteral("submissions")).toArray()) {
            if (v.isObject()) {
                auto sub = HomeworkSubmission::fromJson(v.toObject());
                if (!sub.studentId.isEmpty()) hw.submissions[sub.studentId] = std::move(sub);
            }
        }
        return hw;
    }
};

struct AcademyState {
    static constexpr const char* kSchemaVersion = "zelyra-academy/v1";

    QString coachPinSalt;
    QString coachPinSha256;
    std::vector<AcademyGroup> groups;
    std::vector<AcademyStudent> students;
    std::vector<HomeworkAssignment> assignments;

    [[nodiscard]] bool hasCoachPin() const { return !coachPinSha256.isEmpty(); }

    void setCoachPin(const QString& pin) {
        if (pin.isEmpty()) {
            coachPinSalt.clear();
            coachPinSha256.clear();
            return;
        }
        coachPinSalt = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QByteArray payload = (coachPinSalt + QLatin1Char(':') + pin).toUtf8();
        coachPinSha256 = QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
    }

    [[nodiscard]] bool verifyCoachPin(const QString& pin) const {
        if (!hasCoachPin()) return true;
        const QByteArray payload = (coachPinSalt + QLatin1Char(':') + pin).toUtf8();
        const QString h = QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
        return h == coachPinSha256;
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray gArr, sArr, aArr;
        for (const auto& g : groups) gArr.append(g.toJson());
        for (const auto& s : students) sArr.append(s.toJson());
        for (const auto& a : assignments) aArr.append(a.toJson());
        return {
            {QStringLiteral("schema"), QString::fromLatin1(kSchemaVersion)},
            {QStringLiteral("updatedUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
            {QStringLiteral("coachPinSalt"), coachPinSalt},
            {QStringLiteral("coachPinSha256"), coachPinSha256},
            {QStringLiteral("groups"), gArr},
            {QStringLiteral("students"), sArr},
            {QStringLiteral("assignments"), aArr},
        };
    }

    static std::optional<AcademyState> fromJson(const QJsonObject& obj) {
        if (obj.value(QStringLiteral("schema")).toString() != QString::fromLatin1(kSchemaVersion)) {
            return std::nullopt;
        }
        AcademyState st;
        st.coachPinSalt = obj.value(QStringLiteral("coachPinSalt")).toString();
        st.coachPinSha256 = obj.value(QStringLiteral("coachPinSha256")).toString();
        for (const auto& v : obj.value(QStringLiteral("groups")).toArray()) {
            if (v.isObject()) st.groups.push_back(AcademyGroup::fromJson(v.toObject()));
        }
        for (const auto& v : obj.value(QStringLiteral("students")).toArray()) {
            if (v.isObject()) st.students.push_back(AcademyStudent::fromJson(v.toObject()));
        }
        for (const auto& v : obj.value(QStringLiteral("assignments")).toArray()) {
            if (v.isObject()) st.assignments.push_back(HomeworkAssignment::fromJson(v.toObject()));
        }
        return st;
    }
};

class AcademyStore final {
public:
    explicit AcademyStore(QString storagePath) : storagePath_(std::move(storagePath)) {}

    [[nodiscard]] const QString& storagePath() const { return storagePath_; }
    [[nodiscard]] const AcademyState& state() const { return state_; }
    [[nodiscard]] AcademyState& state() { return state_; }

    bool load() {
        QFile f(storagePath_);
        if (!f.exists()) {
            state_ = AcademyState{};
            return true;
        }
        if (!f.open(QIODevice::ReadOnly)) return false;
        const auto doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject()) return false;
        auto parsed = AcademyState::fromJson(doc.object());
        if (!parsed) return false;
        state_ = std::move(*parsed);
        return true;
    }

    bool save() const {
        if (storagePath_.trimmed().isEmpty()) return false;
        QDir().mkpath(QFileInfo(storagePath_).absolutePath());
        const QByteArray bytes = QJsonDocument(state_.toJson()).toJson(QJsonDocument::Indented);
        QSaveFile f(storagePath_);
        return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
    }

    QString createGroup(const QString& name, const QString& coachName, const QString& description) {
        AcademyGroup g;
        g.id = QStringLiteral("grp_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);
        g.name = name.trimmed();
        g.coachName = coachName.trimmed();
        g.description = description.trimmed();
        g.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        state_.groups.push_back(g);
        (void)save();
        return g.id;
    }

    QString addStudent(const QString& displayName, const QString& groupId, int ratingEstimate = 1000, const QString& notes = {}) {
        AcademyStudent s;
        s.id = QStringLiteral("stu_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);
        s.displayName = displayName.trimmed();
        s.groupId = groupId;
        s.ratingEstimate = std::clamp(ratingEstimate, 100, 3500);
        s.notes = notes.trimmed();
        s.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        state_.students.push_back(s);
        (void)save();
        return s.id;
    }

    bool addLearningPlanItem(const QString& studentId, const QString& topic, const QString& goal, int weeklyTarget) {
        for (auto& s : state_.students) {
            if (s.id == studentId) {
                LearningPlanItem item;
                item.id = QStringLiteral("pln_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(10);
                item.topic = topic.trimmed();
                item.goalDescription = goal.trimmed();
                item.weeklyTargetExercises = std::clamp(weeklyTarget, 1, 500);
                s.learningPlan.push_back(std::move(item));
                return save();
            }
        }
        return false;
    }

    QString createAssignment(HomeworkAssignment assignment) {
        if (assignment.id.isEmpty()) {
            assignment.id = QStringLiteral("hw_") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);
        }
        if (assignment.createdUtc.isEmpty()) {
            assignment.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        }
        state_.assignments.push_back(assignment);
        (void)save();
        return assignment.id;
    }

    bool recordSubmission(const QString& assignmentId, const HomeworkSubmission& sub) {
        for (auto& hw : state_.assignments) {
            if (hw.id == assignmentId) {
                HomeworkSubmission copy = sub;
                copy.updatedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
                hw.submissions[copy.studentId] = std::move(copy);
                return save();
            }
        }
        return false;
    }

    // Privacy / GDPR-compliant complete single-student data erasure:
    // Removes student record, learning plan, personal homework assignments, and all submissions/feedback.
    bool eraseStudentCompletely(const QString& studentId) {
        if (studentId.trimmed().isEmpty()) return false;
        const auto oldStudentCount = state_.students.size();
        state_.students.erase(
            std::remove_if(state_.students.begin(), state_.students.end(),
                [&](const AcademyStudent& s) { return s.id == studentId; }),
            state_.students.end());
        if (state_.students.size() == oldStudentCount) return false;

        // Remove individual assignments exclusively targeting this student
        state_.assignments.erase(
            std::remove_if(state_.assignments.begin(), state_.assignments.end(),
                [&](const HomeworkAssignment& hw) { return hw.studentId == studentId && hw.groupId.isEmpty(); }),
            state_.assignments.end());

        // Erase submissions & feedback for this student from all remaining group assignments
        for (auto& hw : state_.assignments) {
            hw.submissions.erase(studentId);
            if (hw.studentId == studentId) hw.studentId.clear();
        }
        return save();
    }

    // Full integrity-checked backup & restore
    bool exportFullBackup(const QString& backupPath) const {
        if (backupPath.trimmed().isEmpty()) return false;
        const QJsonObject payload = state_.toJson();
        const QByteArray canonical = QJsonDocument(payload).toJson(QJsonDocument::Compact);
        const QString sha = QString::fromLatin1(
            QCryptographicHash::hash(canonical, QCryptographicHash::Sha256).toHex());
        const QJsonObject envelope{
            {QStringLiteral("backupFormat"), QStringLiteral("zelyra-academy-backup/v1")},
            {QStringLiteral("exportedAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
            {QStringLiteral("sha256"), sha},
            {QStringLiteral("payload"), payload},
        };
        const QByteArray out = QJsonDocument(envelope).toJson(QJsonDocument::Indented);
        QSaveFile f(backupPath);
        return f.open(QIODevice::WriteOnly) && f.write(out) == out.size() && f.commit();
    }

    bool importFullBackup(const QString& backupPath, QString* errorOut = nullptr) {
        QFile f(backupPath);
        if (!f.open(QIODevice::ReadOnly)) {
            if (errorOut) *errorOut = QStringLiteral("Could not open backup file.");
            return false;
        }
        const auto doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject()) {
            if (errorOut) *errorOut = QStringLiteral("Invalid JSON backup file.");
            return false;
        }
        const QJsonObject env = doc.object();
        if (env.value(QStringLiteral("backupFormat")).toString() != QStringLiteral("zelyra-academy-backup/v1")) {
            if (errorOut) *errorOut = QStringLiteral("Unsupported backup format version.");
            return false;
        }
        const QJsonObject payload = env.value(QStringLiteral("payload")).toObject();
        const QByteArray canonical = QJsonDocument(payload).toJson(QJsonDocument::Compact);
        const QString computedSha = QString::fromLatin1(
            QCryptographicHash::hash(canonical, QCryptographicHash::Sha256).toHex());
        if (computedSha != env.value(QStringLiteral("sha256")).toString()) {
            if (errorOut) *errorOut = QStringLiteral("Backup SHA-256 integrity check failed.");
            return false;
        }
        auto parsed = AcademyState::fromJson(payload);
        if (!parsed) {
            if (errorOut) *errorOut = QStringLiteral("Backup payload schema is invalid.");
            return false;
        }
        state_ = std::move(*parsed);
        return save();
    }

    // Renders a clean inline SVG chessboard from a core-validated FEN for printable worksheets.
    [[nodiscard]] static QString renderBoardSvgFromFen(const QString& fen, int sizePx = 192) {
        const auto pos = chess::Position::fromFen(fen.toStdString());
        if (!pos) return {};
        const int cell = sizePx / 8;
        QString svg;
        svg += QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%1\" height=\"%1\" viewBox=\"0 0 %1 %1\" style=\"border:1px solid #334155;\">")
                   .arg(cell * 8);
        auto unicodePiece = [](char p) -> QString {
            switch (p) {
                case 'K': return QStringLiteral("&#9812;");
                case 'Q': return QStringLiteral("&#9813;");
                case 'R': return QStringLiteral("&#9814;");
                case 'B': return QStringLiteral("&#9815;");
                case 'N': return QStringLiteral("&#9816;");
                case 'P': return QStringLiteral("&#9817;");
                case 'k': return QStringLiteral("&#9818;");
                case 'q': return QStringLiteral("&#9819;");
                case 'r': return QStringLiteral("&#9820;");
                case 'b': return QStringLiteral("&#9821;");
                case 'n': return QStringLiteral("&#9822;");
                case 'p': return QStringLiteral("&#9823;");
                default: return {};
            }
        };
        for (int rank = 7; rank >= 0; --rank) {
            for (int file = 0; file < 8; ++file) {
                const int x = file * cell;
                const int y = (7 - rank) * cell;
                const bool light = ((file + rank) % 2) == 1;
                svg += QStringLiteral("<rect x=\"%1\" y=\"%2\" width=\"%3\" height=\"%3\" fill=\"%4\"/>")
                           .arg(x).arg(y).arg(cell)
                           .arg(light ? QStringLiteral("#f1f5f9") : QStringLiteral("#94a3b8"));
                const char piece = pos->at(file, rank);
                if (piece != '\0' && piece != '.') {
                    svg += QStringLiteral("<text x=\"%1\" y=\"%2\" font-size=\"%3\" text-anchor=\"middle\" dominant-baseline=\"central\" fill=\"#0f172a\">%4</text>")
                               .arg(x + cell / 2).arg(y + cell / 2 + 1).arg(static_cast<int>(cell * 0.78))
                               .arg(unicodePiece(piece));
                }
            }
        }
        svg += QStringLiteral("</svg>");
        return svg;
    }

    [[nodiscard]] static QString renderWorksheetHtml(
        const HomeworkAssignment& assignment,
        const QString& groupOrStudentLabel,
        bool includeSolutions) {
        QString html;
        html += QStringLiteral(
            "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
            "<title>%1</title>"
            "<style>"
            "body{font-family:sans-serif;color:#0f172a;margin:24px;line-height:1.45;}"
            "h1{margin:0 0 6px 0;font-size:20px;}"
            ".meta{color:#475569;font-size:12px;margin-bottom:16px;}"
            ".ex{border:1px solid #cbd5e1;border-radius:8px;padding:12px;margin-bottom:14px;page-break-inside:avoid;}"
            ".row{display:flex;gap:16px;align-items:flex-start;}"
            ".lines{border-bottom:1px dashed #94a3b8;height:22px;margin-top:8px;}"
            ".sol{margin-top:8px;padding:6px 8px;background:#ecfdf5;border-left:3px solid #059669;font-size:12px;}"
            "footer{margin-top:20px;font-size:11px;color:#64748b;border-top:1px solid #e2e8f0;padding-top:8px;}"
            "</style></head><body>\n")
            .arg(assignment.title.toHtmlEscaped());
        html += QStringLiteral("<h1>%1%2</h1>\n")
                    .arg(assignment.title.toHtmlEscaped(),
                         includeSolutions ? QStringLiteral(" (Lösungsblatt / Coach Key)") : QString{});
        html += QStringLiteral("<div class=\"meta\">Zielgruppe: %1 &bull; Thema: %2 &bull; Frist: %3 &bull; Name: ___________________________</div>\n")
                    .arg(groupOrStudentLabel.toHtmlEscaped(),
                         assignment.topic.toHtmlEscaped(),
                         assignment.dueDateIso.toHtmlEscaped());
        if (!assignment.instructions.trimmed().isEmpty()) {
            html += QStringLiteral("<p>%1</p>\n").arg(assignment.instructions.toHtmlEscaped());
        }
        int num = 1;
        for (const auto& ex : assignment.exercises) {
            html += QStringLiteral("<div class=\"ex\"><div class=\"row\"><div>%1</div><div style=\"flex:1;\">")
                        .arg(renderBoardSvgFromFen(ex.fen, 176));
            html += QStringLiteral("<strong>Aufgabe %1: %2</strong><p>%3</p>")
                        .arg(num++)
                        .arg(ex.title.toHtmlEscaped(), ex.prompt.toHtmlEscaped());
            if (!ex.hint.trimmed().isEmpty()) {
                html += QStringLiteral("<p style=\"font-size:12px;color:#475569;\"><em>Hinweis:</em> %1</p>")
                            .arg(ex.hint.toHtmlEscaped());
            }
            html += QStringLiteral("<p style=\"font-size:11px;color:#64748b;\">FEN: <code>%1</code></p>")
                        .arg(ex.fen.toHtmlEscaped());
            if (includeSolutions) {
                html += QStringLiteral("<div class=\"sol\"><strong>Lösung:</strong> %1</div>")
                            .arg(ex.solutionSan.toHtmlEscaped());
            } else {
                html += QStringLiteral("<div class=\"lines\"></div><div class=\"lines\"></div>");
            }
            html += QStringLiteral("</div></div></div>\n");
        }
        html += QStringLiteral("<footer>Erstellt mit ZelyraChess Akademie-Modus (Offline) &bull; Schema %1</footer></body></html>\n")
                    .arg(QString::fromLatin1(AcademyState::kSchemaVersion));
        return html;
    }

private:
    QString storagePath_;
    AcademyState state_;
};

} // namespace zelyrachess::learning
