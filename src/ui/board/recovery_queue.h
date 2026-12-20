#pragma once
#include "ui/board/session_store.h"
#include <QFutureWatcher>
#include <QObject>
#include <QtConcurrentRun>
#include <deque>
#include <functional>
#include <optional>
#include <utility>

namespace zelyrachess::ui {
// GUI-thread coordinator; work executes one at a time in Qt's thread pool.
// Only pending autosaves for the same file replace one another. Reads and
// explicit clears stay in order with respect to autosaves.
class RecoveryQueue : public QObject {
public:
    struct Result { bool ok = false; std::optional<SessionStore::LoadResult> load; };
    using Work = std::function<Result()>;
    using Completion = std::function<void(Result)>;
    explicit RecoveryQueue(QObject* parent = nullptr) : QObject(parent) {
        QObject::connect(&watcher_, &QFutureWatcher<Result>::finished, this, [this] { complete(); });
    }
    [[nodiscard]] bool busy() const { return active_.has_value() || hasPending() || dispatching_; }
    [[nodiscard]] bool hasPending() const { return !pending_.empty(); }
    void submit(Work work, Completion completion, QString autosavePath = {}) {
        Request request{std::move(work), std::move(completion), std::move(autosavePath)};
        if (!active_ && !dispatching_) {
            start(std::move(request));
            return;
        }
        if (!request.autosavePath.isEmpty()) {
            for (auto it = pending_.rbegin(); it != pending_.rend() && !it->autosavePath.isEmpty(); ++it) {
                if (it->autosavePath == request.autosavePath) {
                    *it = std::move(request);
                    return;
                }
            }
        }
        pending_.push_back(std::move(request));
    }
private:
    struct Request { Work work; Completion completion; QString autosavePath; };
    void start(Request request) {
        active_ = std::move(request);
        auto work = active_->work;
        watcher_.setFuture(QtConcurrent::run([work = std::move(work)]() mutable {
            try { return work(); } catch (...) { return Result{}; }
        }));
    }
    void complete() {
        Result result;
        try { result = watcher_.result(); } catch (...) { result = {}; }
        auto completion = std::move(active_->completion);
        active_.reset();
        dispatching_ = true;
        completion(std::move(result));
        dispatching_ = false;
        if (hasPending()) {
            auto next = std::move(pending_.front());
            pending_.pop_front();
            start(std::move(next));
        }
    }
    QFutureWatcher<Result> watcher_;
    std::optional<Request> active_;
    std::deque<Request> pending_;
    bool dispatching_ = false;
};
}
