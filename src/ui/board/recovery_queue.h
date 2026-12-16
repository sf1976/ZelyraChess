#pragma once
#include "ui/board/session_store.h"
#include <QFutureWatcher>
#include <QObject>
#include <QtConcurrentRun>
#include <functional>
#include <optional>
#include <utility>

namespace zelyrachess::ui {
// GUI-thread coordinator; work executes one at a time in Qt's thread pool.
// A newer waiting operation supersedes an older waiting operation, never the active one.
class RecoveryQueue : public QObject {
public:
    struct Result { bool ok = false; std::optional<SessionStore::LoadResult> load; };
    using Work = std::function<Result()>;
    using Completion = std::function<void(Result)>;
    explicit RecoveryQueue(QObject* parent = nullptr) : QObject(parent) {
        QObject::connect(&watcher_, &QFutureWatcher<Result>::finished, this, [this] { complete(); });
    }
    [[nodiscard]] bool busy() const { return active_.has_value() || pending_.has_value() || dispatching_; }
    [[nodiscard]] bool hasPending() const { return pending_.has_value(); }
    void submit(Work work, Completion completion) {
        Request request{std::move(work),std::move(completion)};
        if (active_ || dispatching_) pending_ = std::move(request);
        else start(std::move(request));
    }
private:
    struct Request { Work work; Completion completion; };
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
        if (pending_) { auto next = std::move(*pending_); pending_.reset(); start(std::move(next)); }
    }
    QFutureWatcher<Result> watcher_;
    std::optional<Request> active_;
    std::optional<Request> pending_;
    bool dispatching_ = false;
};
}
