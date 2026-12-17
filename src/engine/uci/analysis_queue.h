#pragma once

#include "engine/uci/analysis_manager.h"
#include <QString>
#include <vector>

namespace zelyrachess::engine {

struct AnalysisQueueJob {
    std::size_t nodeId = 0;
    std::size_t ply = 0;
    QString rootFen;
    QString fen;
    QStringList moves;
    bool chess960 = false;
};

class AnalysisQueue final {
public:
    enum class State { Empty, Running, Paused, Completed, Cancelled };

    explicit AnalysisQueue(QString filePath);
    bool replace(std::vector<AnalysisQueueJob> jobs);
    bool load();
    bool pause();
    bool resume();
    bool completeCurrent();
    bool cancel();
    [[nodiscard]] const AnalysisQueueJob* current() const;
    [[nodiscard]] const std::vector<AnalysisQueueJob>& jobs() const { return jobs_; }
    [[nodiscard]] std::size_t cursor() const { return cursor_; }
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] const QString& filePath() const { return filePath_; }

private:
    bool persist() const;
    QString filePath_;
    std::vector<AnalysisQueueJob> jobs_;
    std::size_t cursor_ = 0;
    State state_ = State::Empty;
};

} // namespace zelyrachess::engine
