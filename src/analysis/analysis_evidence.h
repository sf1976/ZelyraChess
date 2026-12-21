#pragma once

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
#include <cstdint>
#include <vector>

namespace zelyrachess::analysis {

struct AnalysisEvidenceRecord {
    QString positionFen;
    std::size_t ply = 0;
    std::size_t nodeId = 0;
    QString moveUci;
    QString moveSan;

    QString engineName;
    QString engineAuthor;
    QString engineBinary;
    QString engineSha256;
    QString engineFingerprint;
    QString networkFile;
    QString networkSha256;
    QJsonObject effectiveOptions;

    QString budgetKind; // "depth" or "movetime_ms"
    int budgetValue = 0;
    int multiPv = 1;
    QString sideFilter; // "both", "white", "black"

    QString scoreType; // "cp" or "mate"
    int scoreWhite = 0;
    int depth = 0;
    QStringList pvUci;
    QString autoComment; // stored strictly separate from original PGN and user comments
    QString recordedUtc;

    [[nodiscard]] bool isValid() const {
        return !positionFen.trimmed().isEmpty()
            && !engineName.trimmed().isEmpty()
            && (budgetKind == QStringLiteral("depth") || budgetKind == QStringLiteral("movetime_ms"))
            && budgetValue > 0
            && multiPv >= 1 && multiPv <= 8
            && (scoreType == QStringLiteral("cp") || scoreType == QStringLiteral("mate"));
    }

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray pv;
        for (const auto& token : pvUci) pv.append(token);
        return QJsonObject{
            {QStringLiteral("positionFen"), positionFen},
            {QStringLiteral("ply"), QString::number(static_cast<qulonglong>(ply))},
            {QStringLiteral("nodeId"), QString::number(static_cast<qulonglong>(nodeId))},
            {QStringLiteral("moveUci"), moveUci},
            {QStringLiteral("moveSan"), moveSan},
            {QStringLiteral("engineName"), engineName},
            {QStringLiteral("engineAuthor"), engineAuthor},
            {QStringLiteral("engineBinary"), engineBinary},
            {QStringLiteral("engineSha256"), engineSha256},
            {QStringLiteral("engineFingerprint"), engineFingerprint},
            {QStringLiteral("networkFile"), networkFile},
            {QStringLiteral("networkSha256"), networkSha256},
            {QStringLiteral("effectiveOptions"), effectiveOptions},
            {QStringLiteral("budgetKind"), budgetKind},
            {QStringLiteral("budgetValue"), budgetValue},
            {QStringLiteral("multiPv"), multiPv},
            {QStringLiteral("sideFilter"), sideFilter.isEmpty() ? QStringLiteral("both") : sideFilter},
            {QStringLiteral("scoreType"), scoreType},
            {QStringLiteral("scoreWhite"), scoreWhite},
            {QStringLiteral("depth"), depth},
            {QStringLiteral("pvUci"), pv},
            {QStringLiteral("autoComment"), autoComment},
            {QStringLiteral("recordedUtc"), recordedUtc.isEmpty()
                ? QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)
                : recordedUtc},
        };
    }

    static bool fromJson(const QJsonObject& obj, AnalysisEvidenceRecord& out) {
        bool plyOk = false;
        bool nodeOk = false;
        AnalysisEvidenceRecord rec;
        rec.positionFen = obj.value(QStringLiteral("positionFen")).toString();
        rec.ply = static_cast<std::size_t>(obj.value(QStringLiteral("ply")).toString().toULongLong(&plyOk));
        rec.nodeId = static_cast<std::size_t>(obj.value(QStringLiteral("nodeId")).toString().toULongLong(&nodeOk));
        if (!plyOk || !nodeOk) return false;
        rec.moveUci = obj.value(QStringLiteral("moveUci")).toString();
        rec.moveSan = obj.value(QStringLiteral("moveSan")).toString();
        rec.engineName = obj.value(QStringLiteral("engineName")).toString();
        rec.engineAuthor = obj.value(QStringLiteral("engineAuthor")).toString();
        rec.engineBinary = obj.value(QStringLiteral("engineBinary")).toString();
        rec.engineSha256 = obj.value(QStringLiteral("engineSha256")).toString();
        rec.engineFingerprint = obj.value(QStringLiteral("engineFingerprint")).toString();
        rec.networkFile = obj.value(QStringLiteral("networkFile")).toString();
        rec.networkSha256 = obj.value(QStringLiteral("networkSha256")).toString();
        rec.effectiveOptions = obj.value(QStringLiteral("effectiveOptions")).toObject();
        rec.budgetKind = obj.value(QStringLiteral("budgetKind")).toString();
        rec.budgetValue = obj.value(QStringLiteral("budgetValue")).toInt();
        rec.multiPv = obj.value(QStringLiteral("multiPv")).toInt(1);
        rec.sideFilter = obj.value(QStringLiteral("sideFilter")).toString(QStringLiteral("both"));
        rec.scoreType = obj.value(QStringLiteral("scoreType")).toString();
        rec.scoreWhite = obj.value(QStringLiteral("scoreWhite")).toInt();
        rec.depth = obj.value(QStringLiteral("depth")).toInt();
        for (const auto& item : obj.value(QStringLiteral("pvUci")).toArray()) {
            if (item.isString()) rec.pvUci.push_back(item.toString());
        }
        rec.autoComment = obj.value(QStringLiteral("autoComment")).toString();
        rec.recordedUtc = obj.value(QStringLiteral("recordedUtc")).toString();
        if (!rec.isValid()) return false;
        out = std::move(rec);
        return true;
    }
};

class AnalysisEvidenceStore final {
public:
    static constexpr int kFormatVersion = 1;
    static constexpr std::size_t kMaxRecords = 25000;

    explicit AnalysisEvidenceStore(QString filePath) : filePath_(std::move(filePath)) {}

    bool load() {
        records_.clear();
        if (filePath_.isEmpty()) return false;
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 32 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;
        const auto items = root.value(QStringLiteral("records")).toArray();
        if (static_cast<std::size_t>(items.size()) > kMaxRecords) return false;
        std::vector<AnalysisEvidenceRecord> loaded;
        loaded.reserve(static_cast<std::size_t>(items.size()));
        for (const auto& entry : items) {
            if (!entry.isObject()) return false;
            AnalysisEvidenceRecord rec;
            if (!AnalysisEvidenceRecord::fromJson(entry.toObject(), rec)) return false;
            loaded.push_back(std::move(rec));
        }
        records_ = std::move(loaded);
        return true;
    }

    bool upsert(AnalysisEvidenceRecord record) {
        if (!record.isValid()) return false;
        if (record.recordedUtc.isEmpty()) {
            record.recordedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        }
        auto it = std::find_if(records_.begin(), records_.end(), [&](const auto& existing) {
            return existing.positionFen == record.positionFen
                && existing.engineFingerprint == record.engineFingerprint
                && existing.engineName == record.engineName
                && existing.budgetKind == record.budgetKind
                && existing.budgetValue == record.budgetValue
                && existing.multiPv == record.multiPv;
        });
        if (it != records_.end()) {
            *it = std::move(record);
        } else {
            if (records_.size() >= kMaxRecords) {
                records_.erase(records_.begin());
            }
            records_.push_back(std::move(record));
        }
        return persist();
    }

    [[nodiscard]] std::vector<AnalysisEvidenceRecord> findForPosition(const QString& fen) const {
        std::vector<AnalysisEvidenceRecord> result;
        for (const auto& rec : records_) {
            if (rec.positionFen == fen) result.push_back(rec);
        }
        return result;
    }

    [[nodiscard]] const std::vector<AnalysisEvidenceRecord>& records() const { return records_; }
    [[nodiscard]] const QString& filePath() const { return filePath_; }

private:
    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray arr;
        for (const auto& rec : records_) arr.append(rec.toJson());
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("separatedFromOriginalPgn"), true},
            {QStringLiteral("records"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly)) return false;
        if (file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    std::vector<AnalysisEvidenceRecord> records_;
};

} // namespace zelyrachess::analysis
