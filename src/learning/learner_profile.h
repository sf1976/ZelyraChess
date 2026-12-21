#pragma once

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// 1.5.3: Multi-learner local profiles with placement, optional daily/weekly goals,
// topic-based weakness tracking, and transparent, explainable difficulty adjustments.

struct LearningGoals {
    bool dailyEnabled = false;
    int dailyTarget = 5;
    bool weeklyEnabled = false;
    int weeklyTarget = 25;

    [[nodiscard]] QJsonObject toJson() const {
        return QJsonObject{
            {QStringLiteral("dailyEnabled"), dailyEnabled},
            {QStringLiteral("dailyTarget"), dailyTarget},
            {QStringLiteral("weeklyEnabled"), weeklyEnabled},
            {QStringLiteral("weeklyTarget"), weeklyTarget},
        };
    }

    static LearningGoals fromJson(const QJsonObject& obj) {
        LearningGoals g;
        g.dailyEnabled = obj.value(QStringLiteral("dailyEnabled")).toBool(false);
        g.dailyTarget = std::clamp(obj.value(QStringLiteral("dailyTarget")).toInt(5), 1, 500);
        g.weeklyEnabled = obj.value(QStringLiteral("weeklyEnabled")).toBool(false);
        g.weeklyTarget = std::clamp(obj.value(QStringLiteral("weeklyTarget")).toInt(25), 1, 3500);
        return g;
    }
};

struct TopicStats {
    QString topic;
    std::size_t attempts = 0;
    std::size_t solved = 0;
    std::size_t failed = 0;
    QString lastAttemptUtc;

    [[nodiscard]] double accuracy() const {
        return attempts == 0 ? 0.0 : static_cast<double>(solved) / static_cast<double>(attempts);
    }

    [[nodiscard]] QJsonObject toJson() const {
        return QJsonObject{
            {QStringLiteral("topic"), topic},
            {QStringLiteral("attempts"), static_cast<int>(attempts)},
            {QStringLiteral("solved"), static_cast<int>(solved)},
            {QStringLiteral("failed"), static_cast<int>(failed)},
            {QStringLiteral("lastAttemptUtc"), lastAttemptUtc},
        };
    }

    static TopicStats fromJson(const QJsonObject& obj) {
        TopicStats t;
        t.topic = obj.value(QStringLiteral("topic")).toString();
        t.attempts = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("attempts")).toInt(0)));
        t.solved = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("solved")).toInt(0)));
        t.failed = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("failed")).toInt(0)));
        t.lastAttemptUtc = obj.value(QStringLiteral("lastAttemptUtc")).toString();
        return t;
    }
};

struct DifficultyAdjustment {
    QString timestampUtc;
    int fromDifficulty = 1;
    int toDifficulty = 1;
    QString reason;

    [[nodiscard]] QJsonObject toJson() const {
        return QJsonObject{
            {QStringLiteral("timestampUtc"), timestampUtc},
            {QStringLiteral("fromDifficulty"), fromDifficulty},
            {QStringLiteral("toDifficulty"), toDifficulty},
            {QStringLiteral("reason"), reason},
        };
    }

    static DifficultyAdjustment fromJson(const QJsonObject& obj) {
        DifficultyAdjustment a;
        a.timestampUtc = obj.value(QStringLiteral("timestampUtc")).toString();
        a.fromDifficulty = std::clamp(obj.value(QStringLiteral("fromDifficulty")).toInt(1), 1, 5);
        a.toDifficulty = std::clamp(obj.value(QStringLiteral("toDifficulty")).toInt(1), 1, 5);
        a.reason = obj.value(QStringLiteral("reason")).toString();
        return a;
    }
};

struct LearnerProfile {
    QString id;
    QString displayName;
    QString createdUtc;
    bool placementCompleted = false;
    int placementScore = 0;       // 0..100
    int targetDifficulty = 1;     // 1..5
    QString placementSummary;     // Transparent explanation of initial placement
    LearningGoals goals;
    int consecutiveCorrect = 0;
    int consecutiveWrong = 0;
    std::map<QString, TopicStats> topicStats;
    std::map<QString, int> dailySolved; // "YYYY-MM-DD" -> solved count
    std::vector<DifficultyAdjustment> adjustmentHistory;

    [[nodiscard]] int solvedToday(const QDate& todayUtc = QDate::currentDate()) const {
        const auto it = dailySolved.find(todayUtc.toString(Qt::ISODate));
        return it == dailySolved.end() ? 0 : it->second;
    }

    [[nodiscard]] int solvedLast7Days(const QDate& todayUtc = QDate::currentDate()) const {
        int total = 0;
        for (int i = 0; i < 7; ++i) {
            const auto key = todayUtc.addDays(-i).toString(Qt::ISODate);
            if (const auto it = dailySolved.find(key); it != dailySolved.end()) {
                total += it->second;
            }
        }
        return total;
    }

    [[nodiscard]] std::vector<TopicStats> weakestTopics(std::size_t minAttempts = 1) const {
        std::vector<TopicStats> list;
        for (const auto& [k, st] : topicStats) {
            if (st.attempts >= minAttempts) list.push_back(st);
        }
        std::sort(list.begin(), list.end(), [](const TopicStats& a, const TopicStats& b) {
            if (a.accuracy() != b.accuracy()) return a.accuracy() < b.accuracy();
            if (a.failed != b.failed) return a.failed > b.failed;
            return a.topic < b.topic;
        });
        return list;
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray topicsArr;
        for (const auto& [k, st] : topicStats) topicsArr.append(st.toJson());
        QJsonObject dailyObj;
        for (const auto& [dateStr, count] : dailySolved) dailyObj.insert(dateStr, count);
        QJsonArray adjArr;
        for (const auto& adj : adjustmentHistory) adjArr.append(adj.toJson());

        return QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("displayName"), displayName},
            {QStringLiteral("createdUtc"), createdUtc},
            {QStringLiteral("placementCompleted"), placementCompleted},
            {QStringLiteral("placementScore"), placementScore},
            {QStringLiteral("targetDifficulty"), targetDifficulty},
            {QStringLiteral("placementSummary"), placementSummary},
            {QStringLiteral("goals"), goals.toJson()},
            {QStringLiteral("consecutiveCorrect"), consecutiveCorrect},
            {QStringLiteral("consecutiveWrong"), consecutiveWrong},
            {QStringLiteral("topicStats"), topicsArr},
            {QStringLiteral("dailySolved"), dailyObj},
            {QStringLiteral("adjustmentHistory"), adjArr},
        };
    }

    static LearnerProfile fromJson(const QJsonObject& obj) {
        LearnerProfile p;
        p.id = obj.value(QStringLiteral("id")).toString();
        p.displayName = obj.value(QStringLiteral("displayName")).toString();
        p.createdUtc = obj.value(QStringLiteral("createdUtc")).toString();
        p.placementCompleted = obj.value(QStringLiteral("placementCompleted")).toBool(false);
        p.placementScore = std::clamp(obj.value(QStringLiteral("placementScore")).toInt(0), 0, 100);
        p.targetDifficulty = std::clamp(obj.value(QStringLiteral("targetDifficulty")).toInt(1), 1, 5);
        p.placementSummary = obj.value(QStringLiteral("placementSummary")).toString();
        p.goals = LearningGoals::fromJson(obj.value(QStringLiteral("goals")).toObject());
        p.consecutiveCorrect = std::max(0, obj.value(QStringLiteral("consecutiveCorrect")).toInt(0));
        p.consecutiveWrong = std::max(0, obj.value(QStringLiteral("consecutiveWrong")).toInt(0));
        for (const auto& item : obj.value(QStringLiteral("topicStats")).toArray()) {
            auto st = TopicStats::fromJson(item.toObject());
            if (!st.topic.isEmpty()) p.topicStats[st.topic] = std::move(st);
        }
        const auto dailyObj = obj.value(QStringLiteral("dailySolved")).toObject();
        for (auto it = dailyObj.begin(); it != dailyObj.end(); ++it) {
            p.dailySolved[it.key()] = std::max(0, it.value().toInt(0));
        }
        for (const auto& item : obj.value(QStringLiteral("adjustmentHistory")).toArray()) {
            p.adjustmentHistory.push_back(DifficultyAdjustment::fromJson(item.toObject()));
        }
        return p;
    }
};

class LearnerProfileStore final {
public:
    static constexpr int kFormatVersion = 1;
    static constexpr std::size_t kMaxAdjustmentHistory = 30;

    explicit LearnerProfileStore(QString filePath) : filePath_(std::move(filePath)) {
        ensureDefaultProfile();
    }

    bool load() {
        profiles_.clear();
        activeProfileId_.clear();
        QFile file(filePath_);
        if (!file.exists()) {
            ensureDefaultProfile();
            return true;
        }
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) {
            ensureDefaultProfile();
            return false;
        }
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) {
            ensureDefaultProfile();
            return false;
        }
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) {
            ensureDefaultProfile();
            return false;
        }
        activeProfileId_ = root.value(QStringLiteral("activeProfileId")).toString();
        for (const auto& item : root.value(QStringLiteral("profiles")).toArray()) {
            auto p = LearnerProfile::fromJson(item.toObject());
            if (!p.id.isEmpty() && !p.displayName.isEmpty()) {
                profiles_.push_back(std::move(p));
            }
        }
        ensureDefaultProfile();
        return true;
    }

    [[nodiscard]] const std::vector<LearnerProfile>& profiles() const { return profiles_; }

    [[nodiscard]] const LearnerProfile& activeProfile() const {
        for (const auto& p : profiles_) {
            if (p.id == activeProfileId_) return p;
        }
        return profiles_.front();
    }

    [[nodiscard]] QString progressFilePathFor(const QString& profileId, const QString& baseDir) const {
        if (profileId.isEmpty() || profileId == QStringLiteral("default")) {
            return baseDir + QStringLiteral("/learning-progress-v1.json");
        }
        return baseDir + QStringLiteral("/learning-progress-%1.json").arg(profileId);
    }

    std::optional<QString> createProfile(const QString& displayName, int initialDifficulty = 1) {
        const auto trimmed = displayName.trimmed();
        if (trimmed.isEmpty()) return std::nullopt;
        QString slug = trimmed.toLower();
        slug.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
        slug = slug.trimmed();
        while (slug.startsWith(QLatin1Char('-'))) slug.remove(0, 1);
        while (slug.endsWith(QLatin1Char('-'))) slug.chop(1);
        if (slug.isEmpty()) slug = QStringLiteral("learner");
        QString uniqueId = slug;
        int suffix = 2;
        auto exists = [&](const QString& candidate) {
            return std::any_of(profiles_.begin(), profiles_.end(),
                               [&](const LearnerProfile& p) { return p.id == candidate; });
        };
        while (exists(uniqueId)) {
            uniqueId = QStringLiteral("%1-%2").arg(slug).arg(suffix++);
        }
        LearnerProfile p;
        p.id = uniqueId;
        p.displayName = trimmed;
        p.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        p.targetDifficulty = std::clamp(initialDifficulty, 1, 5);
        profiles_.push_back(std::move(p));
        activeProfileId_ = uniqueId;
        if (!persist()) return std::nullopt;
        return uniqueId;
    }

    bool setActiveProfile(const QString& profileId) {
        const bool found = std::any_of(profiles_.begin(), profiles_.end(),
                                       [&](const LearnerProfile& p) { return p.id == profileId; });
        if (!found) return false;
        activeProfileId_ = profileId;
        return persist();
    }

    bool deleteProfile(const QString& profileId) {
        if (profiles_.size() <= 1) return false;
        const auto it = std::find_if(profiles_.begin(), profiles_.end(),
                                     [&](const LearnerProfile& p) { return p.id == profileId; });
        if (it == profiles_.end()) return false;
        profiles_.erase(it);
        if (activeProfileId_ == profileId) activeProfileId_ = profiles_.front().id;
        return persist();
    }

    bool updateGoals(const QString& profileId, const LearningGoals& goals) {
        auto* p = findMutable(profileId);
        if (!p) return false;
        p->goals = goals;
        return persist();
    }

    // Transparent placement evaluation: maps placement score (0..100) to difficulty 1..5
    bool applyPlacement(const QString& profileId, int scorePercent, const QString& summary = {}) {
        auto* p = findMutable(profileId);
        if (!p) return false;
        const int clamped = std::clamp(scorePercent, 0, 100);
        const int oldDiff = p->targetDifficulty;
        int newDiff = 1;
        if (clamped >= 85) newDiff = 5;
        else if (clamped >= 65) newDiff = 4;
        else if (clamped >= 45) newDiff = 3;
        else if (clamped >= 25) newDiff = 2;
        else newDiff = 1;

        p->placementCompleted = true;
        p->placementScore = clamped;
        p->targetDifficulty = newDiff;
        p->consecutiveCorrect = 0;
        p->consecutiveWrong = 0;
        p->placementSummary = summary.isEmpty()
            ? QStringLiteral("Placement %1% -> difficulty level %2").arg(clamped).arg(newDiff)
            : summary;
        if (newDiff != oldDiff) {
            appendAdjustment(*p, oldDiff, newDiff, p->placementSummary, QDateTime::currentDateTimeUtc());
        }
        return persist();
    }

    // Records an exercise attempt, updates topic weakness stats, daily/weekly goal counter,
    // and applies transparent deterministic difficulty adaptation.
    std::optional<DifficultyAdjustment> recordExerciseOutcome(
        const QString& profileId,
        const QString& topic,
        int exerciseDifficulty,
        bool solved,
        const QDateTime& nowUtc = QDateTime::currentDateTimeUtc()) {
        auto* p = findMutable(profileId);
        if (!p) return std::nullopt;

        const QString cleanTopic = topic.trimmed().isEmpty() ? QStringLiteral("general") : topic.trimmed();
        auto& st = p->topicStats[cleanTopic];
        st.topic = cleanTopic;
        ++st.attempts;
        if (solved) ++st.solved;
        else ++st.failed;
        st.lastAttemptUtc = nowUtc.toString(Qt::ISODateWithMs);

        if (solved) {
            const auto dateKey = nowUtc.date().toString(Qt::ISODate);
            p->dailySolved[dateKey] = p->dailySolved[dateKey] + 1;
        }

        std::optional<DifficultyAdjustment> adj;
        if (solved) {
            ++p->consecutiveCorrect;
            p->consecutiveWrong = 0;
            if (p->consecutiveCorrect >= 3 && exerciseDifficulty >= p->targetDifficulty && p->targetDifficulty < 5) {
                const int from = p->targetDifficulty;
                const int to = from + 1;
                p->targetDifficulty = to;
                p->consecutiveCorrect = 0;
                const QString reason = QStringLiteral("3 correct answers in a row at level >= %1 -> raised to level %2")
                                           .arg(from).arg(to);
                adj = appendAdjustment(*p, from, to, reason, nowUtc);
            }
        } else {
            ++p->consecutiveWrong;
            p->consecutiveCorrect = 0;
            if (p->consecutiveWrong >= 2 && p->targetDifficulty > 1) {
                const int from = p->targetDifficulty;
                const int to = from - 1;
                p->targetDifficulty = to;
                p->consecutiveWrong = 0;
                const QString reason = QStringLiteral("2 incorrect answers in a row at level %1 -> lowered to level %2")
                                           .arg(from).arg(to);
                adj = appendAdjustment(*p, from, to, reason, nowUtc);
            }
        }

        (void)persist();
        return adj;
    }

private:
    LearnerProfile* findMutable(const QString& profileId) {
        for (auto& p : profiles_) {
            if (p.id == profileId) return &p;
        }
        return nullptr;
    }

    void ensureDefaultProfile() {
        if (profiles_.empty()) {
            LearnerProfile def;
            def.id = QStringLiteral("default");
            def.displayName = QStringLiteral("Standard");
            def.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
            def.targetDifficulty = 1;
            profiles_.push_back(std::move(def));
        }
        const bool activeExists = std::any_of(profiles_.begin(), profiles_.end(),
                                              [&](const LearnerProfile& p) { return p.id == activeProfileId_; });
        if (!activeExists) activeProfileId_ = profiles_.front().id;
    }

    DifficultyAdjustment appendAdjustment(LearnerProfile& p, int from, int to,
                                          const QString& reason, const QDateTime& nowUtc) {
        DifficultyAdjustment adj;
        adj.timestampUtc = nowUtc.toString(Qt::ISODateWithMs);
        adj.fromDifficulty = from;
        adj.toDifficulty = to;
        adj.reason = reason;
        p.adjustmentHistory.push_back(adj);
        if (p.adjustmentHistory.size() > kMaxAdjustmentHistory) {
            p.adjustmentHistory.erase(p.adjustmentHistory.begin());
        }
        return adj;
    }

    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray arr;
        for (const auto& p : profiles_) arr.append(p.toJson());
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("activeProfileId"), activeProfileId_},
            {QStringLiteral("profiles"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    QString activeProfileId_;
    std::vector<LearnerProfile> profiles_;
};

} // namespace zelyrachess::learning
