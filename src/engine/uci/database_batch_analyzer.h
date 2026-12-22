#pragma once

#include "database/game_search.h"
#include "database/engine_analysis.h"
#include "engine/uci/analysis_manager.h"
#include "engine/uci/analysis_queue.h"
#include "engine/uci/database_analysis_plan.h"

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <atomic>
#include <memory>
#include <vector>

namespace zelyrachess::engine {

class DatabaseBatchAnalyzer final : public QObject {
    Q_OBJECT
public:
    explicit DatabaseBatchAnalyzer(AnalysisManager& manager, QObject* parent = nullptr);
    ~DatabaseBatchAnalyzer() override;

    bool start(QString databasePath, QString queuePath,
               zelyrachess::database::GameSearchOptions filter,
               int depth, int multiPv = 1);
    void setResourceBudget(AnalysisJobConfig::JobPriority priority, int maxThreads, int maxHashMiB,
                           QString provenanceJobId = {}, QString provenanceEngineVersion = {});
    [[nodiscard]] AnalysisJobConfig activeJobConfig() const { return queue_ ? queue_->jobConfig() : configuredJobConfig_; }
    bool loadSavedQueue(QString queuePath);
    bool resumeSaved(QString databasePath, QString queuePath, int depth, int multiPv = 1);
    bool pause();
    bool resume();
    bool cancel();
    [[nodiscard]] bool busy() const { return busy_ || queueLoading_; }
    [[nodiscard]] AnalysisQueue::State state() const { return queue_ ? queue_->state() : AnalysisQueue::State::Empty; }
    [[nodiscard]] std::size_t cursor() const { return queue_ ? queue_->cursor() : 0; }
    [[nodiscard]] std::size_t jobCount() const { return queue_ ? queue_->jobs().size() : 0; }

signals:
    void progressChanged(std::size_t completed, std::size_t total);
    void finished(bool success, const QString& message);
    void savedQueueLoaded(bool available);

private:
    struct ActiveResult;
    void planningFinished();
    void analyzeCurrent();
    void engineFinished(quint64 engineId, quint64 requestId);
    void beginPersistence();
    void persistenceFinished();
    void stopWithError(const QString& message);
    void queueLoadFinished();

    AnalysisManager& manager_;
    std::shared_ptr<AnalysisQueue> queue_;
    QFutureWatcher<DatabaseAnalysisPlan> planWatcher_;
    QFutureWatcher<zelyrachess::database::EngineAnalysisWriteReport> writeWatcher_;
    QFutureWatcher<std::shared_ptr<AnalysisQueue>> queueWatcher_;
    QString databasePath_;
    QString expectedDatabasePath_;
    std::shared_ptr<std::atomic_bool> planningCancellation_;
    std::unique_ptr<ActiveResult> active_;
    std::vector<zelyrachess::database::EngineAnalysisRecord> records_;
    std::vector<quint64> activeEngineIds_;
    std::vector<quint64> pendingEngineIds_;
    std::vector<quint64> earlyFinishedEngineIds_;
    std::size_t requestedPositions_ = 0;
    std::size_t rejectedGames_ = 0;
    int depth_ = 16;
    int multiPv_ = 1;
    AnalysisJobConfig configuredJobConfig_;
    quint64 requestId_ = 0;
    bool busy_ = false;
    bool queueLoading_ = false;
    bool resumeAfterQueueLoad_ = false;
    bool pauseRequested_ = false;
    bool cancelRequested_ = false;
};

} // namespace zelyrachess::engine
