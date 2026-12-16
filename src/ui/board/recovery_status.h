#pragma once
#include <QLabel>
#include <QTimer>

namespace zelyrachess::ui {
// Reports progress without interpreting a slow operation as a failure.
class RecoveryStatus : public QLabel {
public:
    explicit RecoveryStatus(QWidget* parent = nullptr, int slowAfterMs = 5000) : QLabel(parent) {
        setObjectName("recoveryStatus");
        timer_.setSingleShot(true);
        timer_.setInterval(slowAfterMs);
        QObject::connect(&timer_, &QTimer::timeout, this, [this] {
            if (state_ == State::Working) { slow_ = true; refresh(); }
        });
        hide();
    }
    void showActivity() {
        if (state_ != State::Working) {
            state_ = State::Working;
            slow_ = false;
            timer_.start();
        }
        refresh();
        show();
    }
    void showWarning() {
        timer_.stop();
        state_ = State::Warning;
        refresh();
        show();
    }
    void clearStatus() {
        timer_.stop();
        state_ = State::Idle;
        slow_ = false;
        hide();
    }
    void retranslate() { refresh(); }
private:
    enum class State { Idle, Working, Warning };
    void refresh() {
        QString label;
        if (state_ == State::Warning) label = QObject::tr("Recovery unavailable");
        else if (state_ == State::Working) label = slow_
            ? QObject::tr("Recovery is taking longer than expected…")
            : QObject::tr("Updating recovery…");
        setText(label);
        setAccessibleName(label);
    }
    QTimer timer_;
    State state_ = State::Idle;
    bool slow_ = false;
};
}
