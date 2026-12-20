#pragma once

#include "tournament/lab_session.h"

#include <atomic>
#include <functional>
#include <optional>

namespace zelyrachess::tournament {

struct LabProgress {
    unsigned scheduled = 0;
    unsigned completed = 0;
    unsigned active = 0;
    QString current;
    bool finished = false;
    std::vector<Standing> standings;
};

using LabProgressSink = std::function<void(const LabProgress&)>;

// A background-thread entry point. Empty settings resume a saved tournament.
// The file and the per-user resource reservation remain locked during execution.
[[nodiscard]] std::expected<LabSession, QString> runLab(const QString& path,
    std::optional<LabSettings> newSettings, const std::atomic_bool& stop,
    const LabProgressSink& progress = {});

} // namespace zelyrachess::tournament
