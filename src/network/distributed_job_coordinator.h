#pragma once

#include "core/chess/position.h"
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
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::network {

struct DistributedJobInput {
    QString jobId;
    QString fen;
    bool chess960 = false;
    int depth = 16;
    int multiPv = 1;
    int priority = 1; // 0 = Low, 1 = Normal, 2 = High
};

struct DistributedJobLease {
    QString leaseId;
    QString jobId;
    QString workerId;
    std::int64_t grantedAtMs = 0;
    std::int64_t expiresAtMs = 0;
};

struct DistributedJobResult {
    QString jobId;
    QString workerId;
    QString engineName;
    int depth = 0;
    int scoreCp = 0;
    bool isMate = false;
    int mateIn = 0;
    QString bestMoveUci;
    QStringList pvUci;
    std::int64_t confirmedAtMs = 0;
};

enum class DistributedJobState { Pending, Leased, Confirmed, Failed };

struct DistributedJobRecord {
    DistributedJobInput input;
    DistributedJobState state = DistributedJobState::Pending;
    std::optional<DistributedJobLease> activeLease;
    std::optional<DistributedJobResult> confirmedResult;
    int attemptCount = 0;
};

// Coordinates distributed analysis jobs with strict input bounds, monotonic leases,
// chess-core legality validation of remote results, and atomic recovery after network outages.
class DistributedJobCoordinator final {
public:
    static constexpr qsizetype kMaxFenLength = 256;
    static constexpr int kMaxDepth = 128;
    static constexpr int kMaxMultiPv = 8;
    static constexpr qsizetype kMaxPvLength = 128;
    static constexpr int kMaxAttempts = 5;

    explicit DistributedJobCoordinator(QString statePath = {}) : statePath_(std::move(statePath)) {}

    [[nodiscard]] static bool validateInput(const DistributedJobInput& in) {
        if (in.jobId.trimmed().isEmpty() || in.jobId.size() > 128) return false;
        if (in.fen.isEmpty() || in.fen.size() > kMaxFenLength) return false;
        if (in.depth < 1 || in.depth > kMaxDepth) return false;
        if (in.multiPv < 1 || in.multiPv > kMaxMultiPv) return false;
        return chess::Position::fromValidatedFen(in.fen.toStdString(), in.chess960).has_value();
    }

    // Validates that bestMoveUci and every move in pvUci are strictly legal from the job's FEN!
    [[nodiscard]] static bool validateResult(const DistributedJobInput& input, const DistributedJobResult& result) {
        if (result.jobId != input.jobId || result.workerId.trimmed().isEmpty()) return false;
        if (result.depth < 1 || result.depth > kMaxDepth) return false;
        if (result.pvUci.size() > kMaxPvLength) return false;
        auto pos = chess::Position::fromValidatedFen(input.fen.toStdString(), input.chess960);
        if (!pos) return false;

        if (!result.bestMoveUci.isEmpty()) {
            const auto bestMv = notation::parseUci(*pos, result.bestMoveUci.toStdString());
            if (!bestMv || !pos->played(*bestMv)) return false;
        }
        auto walkPos = *pos;
        for (const auto& uci : result.pvUci) {
            if (uci.size() < 4 || uci.size() > 5) return false;
            const auto mv = notation::parseUci(walkPos, uci.toStdString());
            if (!mv) return false;
            const auto next = walkPos.played(*mv);
            if (!next) return false;
            walkPos = *next;
        }
        if (!result.bestMoveUci.isEmpty() && !result.pvUci.isEmpty() && result.pvUci.front() != result.bestMoveUci) {
            return false;
        }
        return true;
    }

    bool enqueue(DistributedJobInput input) {
        if (!validateInput(input) || jobs_.contains(input.jobId)) return false;
        DistributedJobRecord rec;
        rec.input = std::move(input);
        rec.state = DistributedJobState::Pending;
        jobs_[rec.input.jobId] = std::move(rec);
        return persistIfConfigured();
    }

    // Reclaims leases expired due to worker disconnect/network outage; confirmed results remain untouched.
    std::size_t reclaimExpiredLeases(std::int64_t nowMs) {
        std::size_t reclaimed = 0;
        for (auto& [id, rec] : jobs_) {
            if (rec.state == DistributedJobState::Leased && rec.activeLease && rec.activeLease->expiresAtMs <= nowMs) {
                rec.activeLease.reset();
                rec.state = (rec.attemptCount >= kMaxAttempts)
                    ? DistributedJobState::Failed
                    : DistributedJobState::Pending;
                ++reclaimed;
            }
        }
        if (reclaimed > 0) (void)persistIfConfigured();
        return reclaimed;
    }

    [[nodiscard]] std::optional<DistributedJobLease> grantNextLease(
        const QString& workerId, std::int64_t nowMs, std::int64_t leaseDurationMs = 30'000) {
        if (workerId.trimmed().isEmpty() || leaseDurationMs < 1'000) return std::nullopt;
        reclaimExpiredLeases(nowMs);

        DistributedJobRecord* chosen = nullptr;
        for (auto& [id, rec] : jobs_) {
            if (rec.state != DistributedJobState::Pending) continue;
            if (!chosen || rec.input.priority > chosen->input.priority) {
                chosen = &rec;
            }
        }
        if (!chosen) return std::nullopt;

        const QString leaseId = QStringLiteral("lease-%1").arg(++nextLeaseSeq_);
        DistributedJobLease lease{leaseId, chosen->input.jobId, workerId.trimmed(), nowMs, nowMs + leaseDurationMs};
        chosen->state = DistributedJobState::Leased;
        chosen->activeLease = lease;
        ++chosen->attemptCount;
        (void)persistIfConfigured();
        return lease;
    }

    bool renewLease(const QString& leaseId, const QString& workerId, std::int64_t nowMs, std::int64_t extendMs = 30'000) {
        for (auto& [id, rec] : jobs_) {
            if (rec.state == DistributedJobState::Leased && rec.activeLease &&
                rec.activeLease->leaseId == leaseId && rec.activeLease->workerId == workerId &&
                rec.activeLease->expiresAtMs > nowMs) {
                rec.activeLease->expiresAtMs = nowMs + extendMs;
                return persistIfConfigured();
            }
        }
        return false;
    }

    bool submitResult(const QString& leaseId, DistributedJobResult result, std::int64_t nowMs) {
        const auto it = jobs_.find(result.jobId);
        if (it == jobs_.end()) return false;
        auto& rec = it->second;
        if (rec.state != DistributedJobState::Leased || !rec.activeLease) return false;
        if (rec.activeLease->leaseId != leaseId || rec.activeLease->workerId != result.workerId) return false;
        if (rec.activeLease->expiresAtMs <= nowMs) return false;
        if (!validateResult(rec.input, result)) return false;

        result.confirmedAtMs = nowMs;
        rec.confirmedResult = std::move(result);
        rec.activeLease.reset();
        rec.state = DistributedJobState::Confirmed;
        return persistIfConfigured();
    }

    [[nodiscard]] std::optional<DistributedJobRecord> job(const QString& jobId) const {
        if (const auto it = jobs_.find(jobId); it != jobs_.end()) return it->second;
        return std::nullopt;
    }

    [[nodiscard]] std::size_t confirmedCount() const {
        std::size_t n = 0;
        for (const auto& [id, rec] : jobs_) if (rec.state == DistributedJobState::Confirmed) ++n;
        return n;
    }

    [[nodiscard]] std::size_t pendingCount() const {
        std::size_t n = 0;
        for (const auto& [id, rec] : jobs_) if (rec.state == DistributedJobState::Pending) ++n;
        return n;
    }

    bool load() {
        if (statePath_.isEmpty()) return false;
        QFile file(statePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 16 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("zelyra-distributed-jobs/v1")) return false;
        nextLeaseSeq_ = static_cast<std::uint64_t>(std::max<qint64>(0, root.value(QStringLiteral("nextLeaseSeq")).toInteger(0)));
        std::map<QString, DistributedJobRecord> loaded;
        for (const auto& v : root.value(QStringLiteral("jobs")).toArray()) {
            if (!v.isObject()) return false;
            const auto o = v.toObject();
            DistributedJobRecord rec;
            rec.input.jobId = o.value(QStringLiteral("jobId")).toString();
            rec.input.fen = o.value(QStringLiteral("fen")).toString();
            rec.input.chess960 = o.value(QStringLiteral("chess960")).toBool(false);
            rec.input.depth = o.value(QStringLiteral("depth")).toInt(16);
            rec.input.multiPv = o.value(QStringLiteral("multiPv")).toInt(1);
            rec.input.priority = o.value(QStringLiteral("priority")).toInt(1);
            if (!validateInput(rec.input)) return false;
            rec.attemptCount = o.value(QStringLiteral("attemptCount")).toInt(0);
            const QString st = o.value(QStringLiteral("state")).toString();
            if (st == QStringLiteral("confirmed") && o.value(QStringLiteral("result")).isObject()) {
                const auto r = o.value(QStringLiteral("result")).toObject();
                DistributedJobResult res;
                res.jobId = rec.input.jobId;
                res.workerId = r.value(QStringLiteral("workerId")).toString();
                res.engineName = r.value(QStringLiteral("engineName")).toString();
                res.depth = r.value(QStringLiteral("depth")).toInt();
                res.scoreCp = r.value(QStringLiteral("scoreCp")).toInt();
                res.isMate = r.value(QStringLiteral("isMate")).toBool(false);
                res.mateIn = r.value(QStringLiteral("mateIn")).toInt(0);
                res.bestMoveUci = r.value(QStringLiteral("bestMoveUci")).toString();
                for (const auto& m : r.value(QStringLiteral("pvUci")).toArray()) res.pvUci.push_back(m.toString());
                res.confirmedAtMs = r.value(QStringLiteral("confirmedAtMs")).toInteger(0);
                if (!validateResult(rec.input, res)) return false;
                rec.confirmedResult = std::move(res);
                rec.state = DistributedJobState::Confirmed;
            } else if (st == QStringLiteral("failed")) {
                rec.state = DistributedJobState::Failed;
            } else {
                // On reload after restart/network outage, unconfirmed leases recover safely as Pending!
                rec.state = DistributedJobState::Pending;
            }
            loaded[rec.input.jobId] = std::move(rec);
        }
        jobs_ = std::move(loaded);
        return true;
    }

private:
    bool persistIfConfigured() const {
        if (statePath_.isEmpty()) return true;
        if (!QDir().mkpath(QFileInfo(statePath_).absolutePath())) return false;
        QJsonArray arr;
        for (const auto& [id, rec] : jobs_) {
            QString st = QStringLiteral("pending");
            if (rec.state == DistributedJobState::Leased) st = QStringLiteral("leased");
            else if (rec.state == DistributedJobState::Confirmed) st = QStringLiteral("confirmed");
            else if (rec.state == DistributedJobState::Failed) st = QStringLiteral("failed");
            QJsonObject o{
                {QStringLiteral("jobId"), rec.input.jobId},
                {QStringLiteral("fen"), rec.input.fen},
                {QStringLiteral("chess960"), rec.input.chess960},
                {QStringLiteral("depth"), rec.input.depth},
                {QStringLiteral("multiPv"), rec.input.multiPv},
                {QStringLiteral("priority"), rec.input.priority},
                {QStringLiteral("attemptCount"), rec.attemptCount},
                {QStringLiteral("state"), st},
            };
            if (rec.confirmedResult) {
                QJsonArray pvArr;
                for (const auto& m : rec.confirmedResult->pvUci) pvArr.append(m);
                o.insert(QStringLiteral("result"), QJsonObject{
                    {QStringLiteral("workerId"), rec.confirmedResult->workerId},
                    {QStringLiteral("engineName"), rec.confirmedResult->engineName},
                    {QStringLiteral("depth"), rec.confirmedResult->depth},
                    {QStringLiteral("scoreCp"), rec.confirmedResult->scoreCp},
                    {QStringLiteral("isMate"), rec.confirmedResult->isMate},
                    {QStringLiteral("mateIn"), rec.confirmedResult->mateIn},
                    {QStringLiteral("bestMoveUci"), rec.confirmedResult->bestMoveUci},
                    {QStringLiteral("pvUci"), pvArr},
                    {QStringLiteral("confirmedAtMs"), static_cast<qint64>(rec.confirmedResult->confirmedAtMs)},
                });
            }
            arr.append(o);
        }
        const QJsonObject root{
            {QStringLiteral("schema"), QStringLiteral("zelyra-distributed-jobs/v1")},
            {QStringLiteral("nextLeaseSeq"), static_cast<qint64>(nextLeaseSeq_)},
            {QStringLiteral("jobs"), arr},
        };
        const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
        QSaveFile file(statePath_);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
    }

    QString statePath_;
    std::map<QString, DistributedJobRecord> jobs_;
    std::uint64_t nextLeaseSeq_ = 0;
};

} // namespace zelyrachess::network
