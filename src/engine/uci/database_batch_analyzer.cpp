#include "engine/uci/database_batch_analyzer.h"

#include "core/chess/position.h"
#include "engine/uci/uci_info.h"

#include <QDateTime>
#include <QFuture>
#include <QUuid>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <map>
#include <utility>

namespace zelyrachess::engine {
struct DatabaseBatchAnalyzer::ActiveResult {
    AnalysisQueueJob job;
    std::map<quint64, std::map<int, UciInfo>> latest;
};

namespace {
QString scoreBoundName(ScoreBound bound) {
    switch (bound) {
    case ScoreBound::Exact: return QStringLiteral("exact");
    case ScoreBound::LowerBound: return QStringLiteral("lower");
    case ScoreBound::UpperBound: return QStringLiteral("upper");
    }
    return QStringLiteral("exact");
}

QJsonArray stringArray(const std::vector<std::string>& values) {
    QJsonArray array;
    for (const auto& value : values) array.append(QString::fromStdString(value));
    return array;
}

QString canonicalDatabasePath(const QString& path) {
    const QFileInfo info(path);
    const auto canonical = info.canonicalFilePath();
    return canonical.isEmpty() ? info.absoluteFilePath() : canonical;
}
}

DatabaseBatchAnalyzer::DatabaseBatchAnalyzer(AnalysisManager& manager, QObject* parent)
    : QObject(parent), manager_(manager) {
    connect(&planWatcher_, &QFutureWatcher<DatabaseAnalysisPlan>::finished,
            this, &DatabaseBatchAnalyzer::planningFinished);
    connect(&writeWatcher_, &QFutureWatcher<zelyrachess::database::EngineAnalysisWriteReport>::finished,
            this, &DatabaseBatchAnalyzer::persistenceFinished);
    connect(&queueWatcher_, &QFutureWatcher<std::shared_ptr<AnalysisQueue>>::finished,
            this, &DatabaseBatchAnalyzer::queueLoadFinished);
    connect(&manager_, &AnalysisManager::analysisInfo, this,
            [this](quint64 engineId, quint64 requestId, const QString& line) {
        if (!busy_ || !active_ || requestId != requestId_ ||
            !std::binary_search(pendingEngineIds_.begin(), pendingEngineIds_.end(), engineId)) return;
        const auto info = parseUciInfo(line.toStdString());
        if (info && info->scoreType && info->depth && *info->depth > 0 && info->multiPv <= multiPv_)
            active_->latest[engineId][info->multiPv] = *info;
    });
    connect(&manager_, &AnalysisManager::analysisFinished, this,
            [this](quint64 engineId, quint64 requestId) {
        if (busy_ && active_ && requestId_ == 0) earlyFinishedEngineIds_.push_back(engineId);
        else engineFinished(engineId, requestId);
    });
    connect(&manager_, &AnalysisManager::engineStateChanged, this, [this](quint64 engineId, UciProcess::State state) {
        if (state != UciProcess::State::Failed) return;
        if (!busy_ || requestId_ == 0) return;
        const auto found = std::lower_bound(pendingEngineIds_.begin(), pendingEngineIds_.end(), engineId);
        if (found != pendingEngineIds_.end() && *found == engineId) {
            pendingEngineIds_.erase(found);
            std::erase(activeEngineIds_, engineId);
            if (pendingEngineIds_.empty()) beginPersistence();
        }
    });
    connect(&manager_, &AnalysisManager::engineRemoved, this, [this](quint64 engineId) {
        if (!busy_ || requestId_ == 0) return;
        const auto found = std::lower_bound(pendingEngineIds_.begin(), pendingEngineIds_.end(), engineId);
        if (found != pendingEngineIds_.end() && *found == engineId) {
            pendingEngineIds_.erase(found);
            std::erase(activeEngineIds_, engineId);
            if (pendingEngineIds_.empty()) beginPersistence();
        }
    });
}

DatabaseBatchAnalyzer::~DatabaseBatchAnalyzer() {
    if (planningCancellation_) planningCancellation_->store(true, std::memory_order_relaxed);
    QObject::disconnect(&manager_, nullptr, this, nullptr);
    if (requestId_ != 0) manager_.stop();
    QObject::disconnect(&planWatcher_, nullptr, this, nullptr);
    QObject::disconnect(&writeWatcher_, nullptr, this, nullptr);
    QObject::disconnect(&queueWatcher_, nullptr, this, nullptr);
    if (planWatcher_.isRunning()) planWatcher_.waitForFinished();
    if (writeWatcher_.isRunning()) writeWatcher_.waitForFinished();
    if (queueWatcher_.isRunning()) queueWatcher_.waitForFinished();
}

void DatabaseBatchAnalyzer::setResourceBudget(AnalysisJobConfig::JobPriority priority,
                                              int maxThreads, int maxHashMiB,
                                              QString provenanceJobId,
                                              QString provenanceEngineVersion) {
    configuredJobConfig_.priority = priority;
    configuredJobConfig_.maxThreads = std::clamp(maxThreads, 1, 256);
    configuredJobConfig_.maxHashMiB = std::clamp(maxHashMiB, 16, 65536);
    configuredJobConfig_.provenanceJobId = std::move(provenanceJobId);
    configuredJobConfig_.provenanceEngineVersion = std::move(provenanceEngineVersion);
}

bool DatabaseBatchAnalyzer::start(QString databasePath, QString queuePath,
                                  zelyrachess::database::GameSearchOptions filter,
                                  int depth, int multiPv) {
    if (busy() || manager_.hasActiveRequest() || databasePath.isEmpty() || queuePath.isEmpty() || depth < 1 || depth > 256 || multiPv < 1 || multiPv > 8)
        return false;
    activeEngineIds_ = manager_.engineIds();
    if (activeEngineIds_.empty() || std::any_of(activeEngineIds_.begin(), activeEngineIds_.end(), [this](quint64 id) {
            return !manager_.engineReadyForAnalysis(id);
        })) return false;
    std::sort(activeEngineIds_.begin(), activeEngineIds_.end());
    databasePath_ = canonicalDatabasePath(databasePath);
    queue_ = std::make_shared<AnalysisQueue>(std::move(queuePath));
    queue_->setSourceDatabasePath(databasePath_);
    AnalysisJobConfig cfg = configuredJobConfig_;
    cfg.depth = depth;
    cfg.multiPv = multiPv;
    if (cfg.provenanceJobId.isEmpty()) cfg.provenanceJobId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    cfg.provenanceCreatedAtUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    queue_->setJobConfig(std::move(cfg));
    depth_ = depth;
    multiPv_ = multiPv;
    requestedPositions_ = 0;
    busy_ = true;
    pauseRequested_ = false;
    cancelRequested_ = false;
    requestId_ = 0;
    planningCancellation_ = std::make_shared<std::atomic_bool>(false);
    const auto cancellation = planningCancellation_;
    const auto path = databasePath_.toStdString();
    planWatcher_.setFuture(QtConcurrent::run([path, filter = std::move(filter), cancellation] {
        DatabaseAnalysisPlanOptions options;
        options.shouldCancel = [cancellation] { return cancellation->load(std::memory_order_relaxed); };
        return buildDatabaseAnalysisPlan(path, filter, options);
    }));
    return true;
}

bool DatabaseBatchAnalyzer::loadSavedQueue(QString queuePath) {
    if (busy() || queuePath.isEmpty()) return false;
    queueLoading_ = true;
    const auto path = std::move(queuePath);
    queueWatcher_.setFuture(QtConcurrent::run([path] {
        auto recovered = std::make_shared<AnalysisQueue>(path);
        if (!recovered->load() || recovered->state() != AnalysisQueue::State::Paused || recovered->jobs().empty()) return std::shared_ptr<AnalysisQueue>{};
        return recovered;
    }));
    return true;
}

bool DatabaseBatchAnalyzer::pause() {
    if (!busy_ || cancelRequested_) return false;
    pauseRequested_ = true;
    if (writeWatcher_.isRunning()) return true;
    if (requestId_ != 0) manager_.stop();
    else if (queue_ && queue_->state() == AnalysisQueue::State::Running) {
        if (!queue_->pause()) return false;
        busy_ = false;
        emit finished(true, tr("Batch analysis paused."));
    }
    return true;
}

bool DatabaseBatchAnalyzer::resume() {
    if (busy_ || manager_.hasActiveRequest() || !queue_ || !queue_->resume()) return false;
    activeEngineIds_ = manager_.engineIds();
    if (activeEngineIds_.empty() || std::any_of(activeEngineIds_.begin(), activeEngineIds_.end(), [this](quint64 id) {
            return !manager_.engineReadyForAnalysis(id);
        })) {
        (void)queue_->pause();
        return false;
    }
    std::sort(activeEngineIds_.begin(), activeEngineIds_.end());
    pauseRequested_ = false;
    cancelRequested_ = false;
    busy_ = true;
    analyzeCurrent();
    return busy_;
}

bool DatabaseBatchAnalyzer::resumeSaved(QString databasePath, QString queuePath, int depth, int multiPv) {
    if (busy() || manager_.hasActiveRequest() || databasePath.isEmpty() || queuePath.isEmpty() || depth < 1 || depth > 256 || multiPv < 1 || multiPv > 8)
        return false;
    activeEngineIds_ = manager_.engineIds();
    if (activeEngineIds_.empty() || std::any_of(activeEngineIds_.begin(), activeEngineIds_.end(), [this](quint64 id) {
            return !manager_.engineReadyForAnalysis(id);
        })) return false;
    std::sort(activeEngineIds_.begin(), activeEngineIds_.end());
    databasePath_ = std::move(databasePath);
    depth_ = depth;
    multiPv_ = multiPv;
    pauseRequested_ = false;
    cancelRequested_ = false;
    if (queue_ && queue_->filePath() == queuePath && queue_->state() == AnalysisQueue::State::Paused && !queue_->jobs().empty())
        return queue_->sourceDatabasePath() == canonicalDatabasePath(databasePath_) && resume();
    queueLoading_ = true;
    resumeAfterQueueLoad_ = true;
    expectedDatabasePath_ = canonicalDatabasePath(databasePath_);
    queueWatcher_.setFuture(QtConcurrent::run([queuePath] {
        auto recovered = std::make_shared<AnalysisQueue>(queuePath);
        if (!recovered->load() || recovered->state() != AnalysisQueue::State::Paused || recovered->jobs().empty()) return std::shared_ptr<AnalysisQueue>{};
        return recovered;
    }));
    return true;
}

void DatabaseBatchAnalyzer::queueLoadFinished() {
    queueLoading_ = false;
    auto recovered = queueWatcher_.result();
    const bool available = static_cast<bool>(recovered);
    if (recovered) {
        requestedPositions_ = recovered->jobs().size();
        queue_ = std::move(recovered);
    }
    emit savedQueueLoaded(available);
    if (resumeAfterQueueLoad_) {
        resumeAfterQueueLoad_ = false;
        if (!available || !queue_ || queue_->sourceDatabasePath() != expectedDatabasePath_ || !resume())
            emit finished(false, tr("The saved analysis queue could not be resumed for this database."));
        expectedDatabasePath_.clear();
    }
}

bool DatabaseBatchAnalyzer::cancel() {
    if (!queue_ || (!busy_ && queue_->state() != AnalysisQueue::State::Paused)) return false;
    cancelRequested_ = true;
    pauseRequested_ = false;
    if (planningCancellation_) {
        planningCancellation_->store(true, std::memory_order_relaxed);
        return true;
    }
    if (writeWatcher_.isRunning()) return true;
    if (requestId_ != 0) manager_.stop();
    else {
        const bool persisted = queue_->cancel();
        busy_ = false;
        emit finished(false, persisted ? tr("Batch analysis cancelled.") : tr("Could not save cancellation state."));
    }
    return true;
}

void DatabaseBatchAnalyzer::planningFinished() {
    const auto plan = planWatcher_.result();
    planningCancellation_.reset();
    if (cancelRequested_ || plan.cancelled) {
        if (queue_) (void)queue_->cancel();
        busy_ = false;
        emit finished(false, tr("Batch analysis cancelled before engine work began."));
        return;
    }
    if (!plan.error.empty()) {
        busy_ = false;
        emit finished(false, QString::fromStdString(plan.error));
        return;
    }
    requestedPositions_ = plan.jobs.size();
    rejectedGames_ = plan.gamesRejected;
    if (!queue_->replace(plan.jobs)) {
        busy_ = false;
        emit finished(false, tr("Could not persist the database analysis queue."));
        return;
    }
    if (pauseRequested_) {
        if (!queue_->pause()) {
            busy_ = false;
            emit finished(false, tr("Could not pause the persisted analysis queue."));
        } else {
            busy_ = false;
            emit finished(true, tr("Batch analysis paused before engine work began."));
        }
        return;
    }
    analyzeCurrent();
}

void DatabaseBatchAnalyzer::analyzeCurrent() {
    if (!busy_ || !queue_) return;
    const auto* job = queue_->current();
    if (!job) {
        busy_ = false;
        emit progressChanged(queue_->cursor(), requestedPositions_);
        const auto message = rejectedGames_ == 0
            ? tr("Database batch analysis completed.")
            : tr("Database batch analysis completed; %1 invalid games were skipped.").arg(static_cast<qulonglong>(rejectedGames_));
        emit finished(queue_->state() == AnalysisQueue::State::Completed, message);
        return;
    }
    if (activeEngineIds_.empty()) { stopWithError(tr("No analysis engines are available.")); return; }
    active_ = std::make_unique<ActiveResult>();
    active_->job = *job;
    records_.clear();
    earlyFinishedEngineIds_.clear();
    pendingEngineIds_ = activeEngineIds_;
    for (const auto id : pendingEngineIds_) active_->latest[id] = {};
    AnalysisRequest request;
    request.fen = job->rootFen;
    request.moves = job->moves;
    request.chess960 = job->chess960;
    request.depth = depth_;
    request.multiPv = multiPv_;
    request.infinite = false;
    if (!manager_.analyze(std::move(request))) { stopWithError(tr("The analysis manager rejected a database position.")); return; }
    requestId_ = manager_.currentRequestId();
    const auto alreadyFinished = std::exchange(earlyFinishedEngineIds_, {});
    for (const auto engineId : alreadyFinished) engineFinished(engineId, requestId_);
}

void DatabaseBatchAnalyzer::engineFinished(quint64 engineId, quint64 requestId) {
    if (!busy_ || !active_ || requestId == 0 || requestId != requestId_) return;
    auto engine = std::lower_bound(pendingEngineIds_.begin(), pendingEngineIds_.end(), engineId);
    if (engine == pendingEngineIds_.end() || *engine != engineId) return;
    const auto position = zelyrachess::chess::Position::fromFen(active_->job.fen.toStdString(), active_->job.chess960);
    if (!position) { stopWithError(tr("A queued database position is invalid.")); return; }
    const auto fingerprint = manager_.engineFingerprint(engineId).toStdString();
    const auto provenance = manager_.completedRequestProvenance(engineId, requestId);
    for (const auto& [rank, info] : active_->latest[engineId]) {
        if (!info.scoreType || !info.depth || *info.depth <= 0 || info.pvUci.empty() || fingerprint.size() != 64) continue;
        const auto score = toWhitePerspective(*info.scoreType, info.scoreValue, info.bound, position->sideToMove());
        zelyrachess::database::EngineAnalysisRecord record;
        record.gameId = active_->job.sourceGameId;
        record.ply = static_cast<std::uint32_t>(active_->job.ply);
        record.positionFen = active_->job.fen.toStdString();
        record.chess960 = active_->job.chess960;
        record.engineFingerprint = fingerprint;
        record.depth = static_cast<std::uint16_t>(std::min(*info.depth, 256));
        record.multiPv = static_cast<std::uint8_t>(rank);
        record.scoreType = *info.scoreType == ScoreType::Centipawns
            ? zelyrachess::database::StoredScoreType::Centipawns : zelyrachess::database::StoredScoreType::Mate;
        record.scoreWhite = score.value;
        record.principalVariationJson = QJsonDocument(stringArray(info.pvUci)).toJson(QJsonDocument::Compact).toStdString();
        QJsonObject detail{{QStringLiteral("depth"), *info.depth}, {QStringLiteral("multipv"), rank},
                           {QStringLiteral("bound"), scoreBoundName(score.bound)},
                           {QStringLiteral("engine"), manager_.engineName(engineId)}};
        if (info.selDepth) detail.insert(QStringLiteral("seldepth"), *info.selDepth);
        if (info.nodes) detail.insert(QStringLiteral("nodes"), QString::number(*info.nodes));
        if (info.nps) detail.insert(QStringLiteral("nps"), QString::number(*info.nps));
        if (info.timeMs) detail.insert(QStringLiteral("timeMs"), QString::number(*info.timeMs));
        if (info.wdl) {
            const auto wdl = toWhitePerspective(*info.wdl, position->sideToMove());
            detail.insert(QStringLiteral("wdl"), QJsonArray{wdl.winPerMille, wdl.drawPerMille, wdl.lossPerMille});
        }
        record.infoJson = QJsonDocument(QJsonArray{detail}).toJson(QJsonDocument::Compact).toStdString();
        QJsonObject provenanceJson = provenance;
        provenanceJson.insert(QStringLiteral("engineName"), manager_.engineName(engineId));
        provenanceJson.insert(QStringLiteral("requestId"), QString::number(requestId));
        provenanceJson.insert(QStringLiteral("scorePerspective"), QStringLiteral("white"));
        record.provenanceJson = QJsonDocument(provenanceJson).toJson(QJsonDocument::Compact).toStdString();
        records_.push_back(std::move(record));
    }
    pendingEngineIds_.erase(engine);
    if (pendingEngineIds_.empty()) beginPersistence();
}

void DatabaseBatchAnalyzer::beginPersistence() {
    requestId_ = 0;
    active_.reset();
    if (cancelRequested_) {
        records_.clear();
        (void)queue_->cancel();
        busy_ = false;
        emit finished(false, tr("Batch analysis cancelled."));
        return;
    }
    if (records_.empty()) { stopWithError(tr("The engines returned no persistable analysis for this position.")); return; }
    auto records = std::move(records_);
    const auto path = databasePath_.toStdString();
    writeWatcher_.setFuture(QtConcurrent::run([path, records = std::move(records)]() mutable {
        zelyrachess::database::Database database;
        if (const auto error = database.open(path))
            return zelyrachess::database::EngineAnalysisWriteReport{0, error->message};
        return database.storeEngineAnalysis(records);
    }));
}

void DatabaseBatchAnalyzer::persistenceFinished() {
    const auto report = writeWatcher_.result();
    if (!report.error.empty()) { stopWithError(QString::fromStdString(report.error)); return; }
    if (!queue_->completeCurrent()) { stopWithError(tr("Could not persist analysis queue progress.")); return; }
    emit progressChanged(queue_->cursor(), requestedPositions_);
    if (cancelRequested_) {
        (void)queue_->cancel();
        busy_ = false;
        emit finished(false, tr("Batch analysis cancelled after saving the current position."));
    } else if (pauseRequested_) {
        if (!queue_->pause()) stopWithError(tr("Could not pause the persisted analysis queue."));
        else { busy_ = false; emit finished(true, tr("Batch analysis paused.")); }
    } else {
        analyzeCurrent();
    }
}

void DatabaseBatchAnalyzer::stopWithError(const QString& message) {
    if (requestId_ != 0) manager_.stop();
    requestId_ = 0;
    active_.reset();
    records_.clear();
    busy_ = false;
    if (queue_ && queue_->state() == AnalysisQueue::State::Running) (void)queue_->pause();
    emit finished(false, message);
}

} // namespace zelyrachess::engine
