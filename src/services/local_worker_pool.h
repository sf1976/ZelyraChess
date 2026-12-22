#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace zelyrachess::services {

enum class WorkerPriority : int {
    Low = 0,
    Normal = 1,
    High = 2,
};

struct WorkerResourceBudget {
    std::size_t maxCpuThreads = 2;
    std::size_t maxMemoryMiB = 512;
};

struct WorkerTaskSpec {
    QString taskId;
    WorkerPriority priority = WorkerPriority::Normal;
    std::size_t cpuThreads = 1;
    std::size_t memoryMiB = 64;
    std::size_t totalSteps = 1;
    std::size_t confirmedSteps = 0; // Resume offset for checkpointed tasks
    std::function<bool(std::size_t stepIndex, const std::atomic_bool& cancelled)> executeStep;
};

struct WorkerTelemetrySnapshot {
    std::size_t activeWorkers = 0;
    std::size_t activeCpuThreads = 0;
    std::size_t activeMemoryMiB = 0;
    std::size_t peakCpuThreads = 0;
    std::size_t peakMemoryMiB = 0;
    std::size_t completedTasks = 0;
    std::size_t cancelledTasks = 0;
    std::size_t failedTasks = 0;
    std::uint64_t totalElapsedMs = 0;
};

struct WorkerTaskCheckpoint {
    QString taskId;
    WorkerPriority priority = WorkerPriority::Normal;
    std::size_t cpuThreads = 1;
    std::size_t memoryMiB = 64;
    std::size_t totalSteps = 0;
    std::size_t confirmedSteps = 0;
    QString state; // "pending", "running", "completed", "cancelled", "failed"
};

class LocalWorkerPool final {
public:
    explicit LocalWorkerPool(WorkerResourceBudget budget = {}, QString checkpointPath = {})
        : budget_(sanitizeBudget(budget))
        , checkpointPath_(std::move(checkpointPath)) {}

    ~LocalWorkerPool() {
        cancelAll();
        waitForIdle();
    }

    LocalWorkerPool(const LocalWorkerPool&) = delete;
    LocalWorkerPool& operator=(const LocalWorkerPool&) = delete;

    [[nodiscard]] WorkerResourceBudget budget() const {
        std::scoped_lock lock(mutex_);
        return budget_;
    }

    void setBudget(WorkerResourceBudget budget) {
        std::scoped_lock lock(mutex_);
        budget_ = sanitizeBudget(budget);
        cv_.notify_all();
    }

    // Submits a task. Rejects tasks whose individual CPU or memory request exceeds pool limits.
    bool submit(WorkerTaskSpec spec) {
        if (spec.taskId.trimmed().isEmpty() || !spec.executeStep || spec.totalSteps == 0) return false;
        spec.cpuThreads = std::max<std::size_t>(1, spec.cpuThreads);
        spec.memoryMiB = std::max<std::size_t>(1, spec.memoryMiB);
        std::scoped_lock lock(mutex_);
        if (spec.cpuThreads > budget_.maxCpuThreads || spec.memoryMiB > budget_.maxMemoryMiB) {
            return false;
        }
        auto cancelFlag = std::make_shared<std::atomic_bool>(false);
        const auto seq = ++nextSequence_;
        checkpoints_[spec.taskId] = WorkerTaskCheckpoint{
            spec.taskId, spec.priority, spec.cpuThreads, spec.memoryMiB,
            spec.totalSteps, std::min(spec.confirmedSteps, spec.totalSteps),
            QStringLiteral("pending")};
        queue_.push_back(QueuedTask{std::move(spec), std::move(cancelFlag), seq});
        persistCheckpointsLocked();
        dispatchLocked();
        return true;
    }

    bool cancelTask(const QString& taskId) {
        std::scoped_lock lock(mutex_);
        bool found = false;
        for (auto it = queue_.begin(); it != queue_.end(); ++it) {
            if (it->spec.taskId == taskId) {
                it->cancelled->store(true, std::memory_order_relaxed);
                checkpoints_[taskId].state = QStringLiteral("cancelled");
                ++telemetry_.cancelledTasks;
                queue_.erase(it);
                found = true;
                break;
            }
        }
        if (const auto it = activeCancelFlags_.find(taskId); it != activeCancelFlags_.end()) {
            it->second->store(true, std::memory_order_relaxed);
            found = true;
        }
        if (found) persistCheckpointsLocked();
        return found;
    }

    void cancelAll() {
        std::scoped_lock lock(mutex_);
        for (auto& queued : queue_) {
            queued.cancelled->store(true, std::memory_order_relaxed);
            checkpoints_[queued.spec.taskId].state = QStringLiteral("cancelled");
            ++telemetry_.cancelledTasks;
        }
        queue_.clear();
        for (auto& [id, flag] : activeCancelFlags_) {
            flag->store(true, std::memory_order_relaxed);
        }
        persistCheckpointsLocked();
    }

    void waitForIdle() {
        std::vector<std::thread> finished;
        {
            std::unique_lock lock(mutex_);
            cv_.wait(lock, [this] { return queue_.empty() && telemetry_.activeWorkers == 0; });
            finished.swap(threads_);
        }
        for (auto& t : finished) {
            if (t.joinable()) t.join();
        }
    }

    [[nodiscard]] WorkerTelemetrySnapshot telemetry() const {
        std::scoped_lock lock(mutex_);
        return telemetry_;
    }

    [[nodiscard]] std::optional<WorkerTaskCheckpoint> checkpointFor(const QString& taskId) const {
        std::scoped_lock lock(mutex_);
        if (const auto it = checkpoints_.find(taskId); it != checkpoints_.end()) return it->second;
        return std::nullopt;
    }

    [[nodiscard]] std::vector<QString> executionOrder() const {
        std::scoped_lock lock(mutex_);
        return executionOrder_;
    }

    // Loads previously persisted checkpoints so confirmed work can resume cleanly after restart.
    bool loadCheckpoints() {
        if (checkpointPath_.isEmpty()) return false;
        QFile file(checkpointPath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("zelyra-worker-checkpoint/v1")) {
            return false;
        }
        std::scoped_lock lock(mutex_);
        checkpoints_.clear();
        for (const auto& entry : root.value(QStringLiteral("tasks")).toArray()) {
            if (!entry.isObject()) continue;
            const auto obj = entry.toObject();
            WorkerTaskCheckpoint cp;
            cp.taskId = obj.value(QStringLiteral("taskId")).toString();
            if (cp.taskId.isEmpty()) continue;
            cp.priority = static_cast<WorkerPriority>(std::clamp(obj.value(QStringLiteral("priority")).toInt(1), 0, 2));
            cp.cpuThreads = static_cast<std::size_t>(std::max(1, obj.value(QStringLiteral("cpuThreads")).toInt(1)));
            cp.memoryMiB = static_cast<std::size_t>(std::max(1, obj.value(QStringLiteral("memoryMiB")).toInt(64)));
            cp.totalSteps = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("totalSteps")).toInt(0)));
            cp.confirmedSteps = std::min(cp.totalSteps,
                static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("confirmedSteps")).toInt(0))));
            cp.state = obj.value(QStringLiteral("state")).toString(QStringLiteral("pending"));
            checkpoints_[cp.taskId] = std::move(cp);
        }
        return true;
    }

private:
    struct QueuedTask {
        WorkerTaskSpec spec;
        std::shared_ptr<std::atomic_bool> cancelled;
        std::uint64_t sequence = 0;
    };

    static WorkerResourceBudget sanitizeBudget(WorkerResourceBudget b) {
        b.maxCpuThreads = std::max<std::size_t>(1, b.maxCpuThreads);
        b.maxMemoryMiB = std::max<std::size_t>(16, b.maxMemoryMiB);
        return b;
    }

    void dispatchLocked() {
        while (!queue_.empty()) {
            // Find highest-priority queued task that fits remaining CPU and memory budgets
            std::optional<std::size_t> bestIdx;
            for (std::size_t i = 0; i < queue_.size(); ++i) {
                const auto& cand = queue_[i];
                if (telemetry_.activeCpuThreads + cand.spec.cpuThreads > budget_.maxCpuThreads) continue;
                if (telemetry_.activeMemoryMiB + cand.spec.memoryMiB > budget_.maxMemoryMiB) continue;
                if (!bestIdx) {
                    bestIdx = i;
                } else {
                    const auto& best = queue_[*bestIdx];
                    if (static_cast<int>(cand.spec.priority) > static_cast<int>(best.spec.priority) ||
                        (cand.spec.priority == best.spec.priority && cand.sequence < best.sequence)) {
                        bestIdx = i;
                    }
                }
            }
            if (!bestIdx) break;

            QueuedTask task = std::move(queue_[*bestIdx]);
            queue_.erase(queue_.begin() + static_cast<std::ptrdiff_t>(*bestIdx));

            telemetry_.activeWorkers += 1;
            telemetry_.activeCpuThreads += task.spec.cpuThreads;
            telemetry_.activeMemoryMiB += task.spec.memoryMiB;
            telemetry_.peakCpuThreads = std::max(telemetry_.peakCpuThreads, telemetry_.activeCpuThreads);
            telemetry_.peakMemoryMiB = std::max(telemetry_.peakMemoryMiB, telemetry_.activeMemoryMiB);
            activeCancelFlags_[task.spec.taskId] = task.cancelled;
            checkpoints_[task.spec.taskId].state = QStringLiteral("running");
            executionOrder_.push_back(task.spec.taskId);
            persistCheckpointsLocked();

            threads_.emplace_back([this, task = std::move(task)]() mutable {
                const auto startClock = std::chrono::steady_clock::now();
                std::size_t confirmed = std::min(task.spec.confirmedSteps, task.spec.totalSteps);
                bool failed = false;
                bool wasCancelled = false;

                for (std::size_t step = confirmed; step < task.spec.totalSteps; ++step) {
                    if (task.cancelled->load(std::memory_order_relaxed)) {
                        wasCancelled = true;
                        break;
                    }
                    const bool ok = task.spec.executeStep(step, *task.cancelled);
                    if (task.cancelled->load(std::memory_order_relaxed)) {
                        wasCancelled = true;
                        break;
                    }
                    if (!ok) {
                        failed = true;
                        break;
                    }
                    confirmed = step + 1;
                    std::scoped_lock lock(mutex_);
                    checkpoints_[task.spec.taskId].confirmedSteps = confirmed;
                    persistCheckpointsLocked();
                }

                const auto elapsedMs = static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - startClock).count());

                std::scoped_lock lock(mutex_);
                telemetry_.activeWorkers -= 1;
                telemetry_.activeCpuThreads -= task.spec.cpuThreads;
                telemetry_.activeMemoryMiB -= task.spec.memoryMiB;
                telemetry_.totalElapsedMs += elapsedMs;
                activeCancelFlags_.erase(task.spec.taskId);

                auto& cp = checkpoints_[task.spec.taskId];
                cp.confirmedSteps = confirmed;
                if (wasCancelled) {
                    cp.state = QStringLiteral("cancelled");
                    ++telemetry_.cancelledTasks;
                } else if (failed) {
                    cp.state = QStringLiteral("failed");
                    ++telemetry_.failedTasks;
                } else {
                    cp.state = QStringLiteral("completed");
                    ++telemetry_.completedTasks;
                }
                persistCheckpointsLocked();
                dispatchLocked();
                cv_.notify_all();
            });
        }
    }

    void persistCheckpointsLocked() const {
        if (checkpointPath_.isEmpty()) return;
        const auto dir = QFileInfo(checkpointPath_).absolutePath();
        if (!QDir().mkpath(dir)) return;
        QJsonArray arr;
        for (const auto& [id, cp] : checkpoints_) {
            arr.append(QJsonObject{
                {QStringLiteral("taskId"), cp.taskId},
                {QStringLiteral("priority"), static_cast<int>(cp.priority)},
                {QStringLiteral("cpuThreads"), static_cast<int>(cp.cpuThreads)},
                {QStringLiteral("memoryMiB"), static_cast<int>(cp.memoryMiB)},
                {QStringLiteral("totalSteps"), static_cast<int>(cp.totalSteps)},
                {QStringLiteral("confirmedSteps"), static_cast<int>(cp.confirmedSteps)},
                {QStringLiteral("state"), cp.state},
            });
        }
        const QJsonObject root{
            {QStringLiteral("schema"), QStringLiteral("zelyra-worker-checkpoint/v1")},
            {QStringLiteral("maxCpuThreads"), static_cast<int>(budget_.maxCpuThreads)},
            {QStringLiteral("maxMemoryMiB"), static_cast<int>(budget_.maxMemoryMiB)},
            {QStringLiteral("tasks"), arr},
        };
        const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
        QSaveFile file(checkpointPath_);
        if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size()) {
            (void)file.commit();
        }
    }

    mutable std::mutex mutex_;
    std::condition_variable cv_;
    WorkerResourceBudget budget_;
    QString checkpointPath_;
    std::vector<QueuedTask> queue_;
    std::map<QString, std::shared_ptr<std::atomic_bool>> activeCancelFlags_;
    std::map<QString, WorkerTaskCheckpoint> checkpoints_;
    std::vector<QString> executionOrder_;
    std::vector<std::thread> threads_;
    WorkerTelemetrySnapshot telemetry_;
    std::uint64_t nextSequence_ = 0;
};

} // namespace zelyrachess::services
