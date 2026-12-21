#pragma once

#include "engine/uci/analysis_manager.h"
#include <QString>
#include <cstdint>
#include <utility>
#include <vector>

namespace zelyrachess::engine {

struct AnalysisJobConfig {
    enum class SideFilter { Both, White, Black };
    enum class BudgetMode { Depth, TimeMs };

    QString profileName;
    SideFilter side = SideFilter::Both;
    BudgetMode budgetMode = BudgetMode::Depth;
    int depth = 16;
    int moveTimeMs = 1500;
    int multiPv = 1;
    std::size_t startPly = 0;
    std::size_t endPly = 0; // 0 = full game
    bool backward = false;
    bool includeThreatAnalysis = false;
    bool shootout = false;
    QStringList excludedMoves;
    QString engineName;
};

struct AnalysisQueueJob {
    std::size_t nodeId = 0;
    std::size_t ply = 0;
    QString rootFen;
    QString fen;
    QStringList moves;
    bool chess960 = false;
    std::int64_t sourceGameId = 0;
};

class AnalysisQueue final {
public:
    enum class State { Empty, Running, Paused, Completed, Cancelled };

    explicit AnalysisQueue(QString filePath);
    bool replace(std::vector<AnalysisQueueJob> jobs);
    void setSourceDatabasePath(QString path) { sourceDatabasePath_ = std::move(path); }
    void setJobConfig(AnalysisJobConfig config) { jobConfig_ = std::move(config); }
    bool load();
    bool pause();
    bool resume();
    bool completeCurrent();
    bool cancel();
    [[nodiscard]] const AnalysisQueueJob* current() const;
    [[nodiscard]] const std::vector<AnalysisQueueJob>& jobs() const { return jobs_; }
    [[nodiscard]] const AnalysisJobConfig& jobConfig() const { return jobConfig_; }
    [[nodiscard]] std::size_t cursor() const { return cursor_; }
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] const QString& filePath() const { return filePath_; }
    [[nodiscard]] const QString& sourceDatabasePath() const { return sourceDatabasePath_; }

private:
    bool persist() const;
    QString filePath_;
    QString sourceDatabasePath_;
    AnalysisJobConfig jobConfig_;
    std::vector<AnalysisQueueJob> jobs_;
    std::size_t cursor_ = 0;
    State state_ = State::Empty;
};

} // namespace zelyrachess::engine
