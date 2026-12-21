#pragma once
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QStringList>
#include <QMap>
#include <functional>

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
    ~UciProcess() override;
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] bool isSearching() const { return searching_; }
    [[nodiscard]] bool isStopRequested() const { return stopRequested_; }
    [[nodiscard]] bool isPondering() const { return pondering_; }
    [[nodiscard]] quint64 searchGeneration() const { return searchGeneration_; }
    [[nodiscard]] QString engineName() const { return engineName_; }
    [[nodiscard]] QString engineAuthor() const { return engineAuthor_; }
    [[nodiscard]] QString errorString() const { return error_; }
    [[nodiscard]] QString recentLog() const { return log_; }
    [[nodiscard]] const QMap<QString,UciOption>& options() const { return options_; }
    // Set only while stopped. Called in the child immediately before exec on Unix.
    void setChildProcessModifier(const std::function<void()>& modifier);
    bool start(const QString& program, const QStringList& arguments = {}, int timeoutMs = 5000);
    bool isReady(int timeoutMs = 5000);
    bool sendPosition(const QString& fen, const QStringList& moves = {});
    bool goDepth(int depth, const QStringList& searchMoves = {});
    bool goPonderDepth(int depth);
    bool goInfinite(const QStringList& searchMoves = {});
    bool goMoveTime(int ms, const QStringList& searchMoves = {});
    bool goClock(int whiteTimeMs, int blackTimeMs, int whiteIncrementMs = 0, int blackIncrementMs = 0,
                 int movesToGo = 0, int depthLimit = 0);
    bool goPonderClock(int whiteTimeMs, int blackTimeMs, int whiteIncrementMs = 0, int blackIncrementMs = 0, int movesToGo = 0);
    bool ponderHit();
    bool stopSearch(int stopTimeoutMs = 2000);
    bool setOption(const QString& name, const QString& value);
    void shutdown(int graceMs = 1000);
signals:
    void stateChanged(zelyrachess::engine::UciProcess::State state);
    void engineIdentityReceived(const QString& name, const QString& author);
    void bestMoveReceived(const QString& move, const QString& ponder);
    void searchFinished(quint64 generation, const QString& move, const QString& ponder);
    void infoReceived(const QString& line);
    void analysisInfo(quint64 generation, const QString& line);
    void protocolError(const QString& message);
    void logReceived(const QString& line, bool standardError);
    void optionDiscovered(const QString& name);
private:
    bool writeLine(const QString& line);
    bool startSearch(const QString& command, bool pondering = false);
    void consumeStandardOutput();
    void consumeStandardError();
    void handleLine(QString line, bool standardError);
    void setState(State state);
    void fail(const QString& message);
    QProcess process_;
    QTimer timeout_;
    QTimer stopTimeout_;
    State state_ = State::Stopped;
    QString pendingOutput_;
    QString log_;
    QString error_;
    QString engineName_;
    QString engineAuthor_;
    QMap<QString,UciOption> options_;
    int timeoutMs_ = 5000;
    quint64 searchGeneration_ = 0;
    bool searching_ = false;
    bool pondering_ = false;
    bool stopRequested_ = false;
};
}
Q_DECLARE_METATYPE(zelyrachess::engine::UciProcess::State)
