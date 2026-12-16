#pragma once
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QStringList>
#include <QMap>

namespace zelyrachess::engine {
struct UciOption {
    enum class Type { Check, Spin, Combo, Button, String };
    QString name;
    Type type = Type::String;
    QString defaultValue;
    QString minimum;
    QString maximum;
    QStringList choices;
};

class UciProcess final : public QObject {
    Q_OBJECT
public:
    enum class State { Stopped, Starting, AwaitingUciOk, AwaitingReadyOk, Ready, Stopping, Failed };
    Q_ENUM(State)
    explicit UciProcess(QObject* parent = nullptr);
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] QString errorString() const { return error_; }
    [[nodiscard]] QString recentLog() const { return log_; }
    [[nodiscard]] const QMap<QString,UciOption>& options() const { return options_; }
    bool start(const QString& program, const QStringList& arguments = {}, int timeoutMs = 5000);
    bool isReady(int timeoutMs = 5000);
    bool sendPosition(const QString& fen, const QStringList& moves = {});
    bool goDepth(int depth);
    bool stopSearch();
    bool setOption(const QString& name, const QString& value);
    void shutdown(int graceMs = 1000);
signals:
    void stateChanged(zelyrachess::engine::UciProcess::State state);
    void bestMoveReceived(const QString& move, const QString& ponder);
    void infoReceived(const QString& line);
    void protocolError(const QString& message);
    void logReceived(const QString& line, bool standardError);
    void optionDiscovered(const QString& name);
private:
    bool writeLine(const QString& line);
    void consumeStandardOutput();
    void consumeStandardError();
    void handleLine(QString line, bool standardError);
    void setState(State state);
    void fail(const QString& message);
    QProcess process_;
    QTimer timeout_;
    State state_ = State::Stopped;
    QString pendingOutput_;
    QString log_;
    QString error_;
    QMap<QString,UciOption> options_;
    int timeoutMs_ = 5000;
    bool searching_ = false;
};
}
Q_DECLARE_METATYPE(zelyrachess::engine::UciProcess::State)
