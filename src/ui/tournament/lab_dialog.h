#pragma once

#include "engine/uci/engine_registry.h"
#include "tournament/lab_runner.h"

#include <QDialog>
#include <QFutureWatcher>
#include <QTimer>

#include <functional>
#include <memory>
#include <mutex>

class QCheckBox;
class QByteArray;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QProgressBar;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTableWidget;

namespace zelyrachess::ui {

class LabDialog final : public QDialog {
    Q_OBJECT
public:
    using ReplayHandler = std::function<bool(const QByteArray&, QString*)>;
    explicit LabDialog(QVector<engine::EngineProfile> profiles, QWidget* parent = nullptr,
                       ReplayHandler replay = {});
    ~LabDialog() override;

protected:
    void closeEvent(QCloseEvent* event) override;
    void reject() override;

private:
    struct JobState {
        std::atomic_bool stop{false};
        std::mutex mutex;
        tournament::LabProgress progress;
    };
    struct JobResult {
        std::shared_ptr<const tournament::LabSession> session;
        QString path;
        QString message;
        bool error = false;
    };

    QWidget* setupPage();
    QWidget* resultsPage();
    QWidget* statisticsPage();
    void addEngine(const engine::EngineProfile& profile);
    void moveSelectedEngine(int delta);
    void scheduleAutomaticPreview();
    void invalidatePreview();
    void plan();
    void open();
    void run();
    void writeReport(bool csv);
    void execute(std::function<JobResult()> task, const QString& status);
    void completed();
    void refreshProgress();
    void refreshResults();
    void replaySelectedGame();
    void updateReplayAction();
    void showStandings(const std::vector<tournament::Standing>& rows);
    void refreshComparisons();
    void setBusy(bool busy);

    QVector<engine::EngineProfile> profiles_;
    ReplayHandler replay_;
    std::shared_ptr<const tournament::LabSession> session_;
    std::shared_ptr<JobState> job_;
    QString path_;
    unsigned shownResults_ = 0;

    QFutureWatcher<JobResult> watcher_;
    QTimer progressTimer_;
    QTabWidget* tabs_ = nullptr;
    QLabel* status_ = nullptr;
    QProgressBar* activity_ = nullptr;
    QPushButton* openButton_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* pauseButton_ = nullptr;
    QPushButton* pgnButton_ = nullptr;
    QPushButton* csvButton_ = nullptr;
    QPushButton* replayButton_ = nullptr;
    QTableWidget* engines_ = nullptr;
    QComboBox* installed_ = nullptr;
    QLineEdit* title_ = nullptr;
    QLineEdit* openingFile_ = nullptr;
    QSpinBox* openingPlies_ = nullptr;
    QComboBox* format_ = nullptr;
    QComboBox* failure_ = nullptr;
    QCheckBox* returnGames_ = nullptr;
    QSpinBox* cycles_ = nullptr;
    QSpinBox* swissRounds_ = nullptr;
    QSpinBox* anchor_ = nullptr;
    QSpinBox* parallel_ = nullptr;
    QSpinBox* cpu_ = nullptr;
    QSpinBox* memory_ = nullptr;
    QSpinBox* memoryEngine_ = nullptr;
    QSpinBox* depth_ = nullptr;
    QSpinBox* initialSeconds_ = nullptr;
    QSpinBox* incrementSeconds_ = nullptr;
    QSpinBox* timeout_ = nullptr;
    QSpinBox* maxPlies_ = nullptr;
    QSpinBox* drawWindow_ = nullptr;
    QSpinBox* drawCp_ = nullptr;
    QSpinBox* winWindow_ = nullptr;
    QSpinBox* winCp_ = nullptr;
    QLabel* overview_ = nullptr;
    QTableWidget* standings_ = nullptr;
    QTableWidget* fixtures_ = nullptr;
    QSpinBox* page_ = nullptr;
    QComboBox* first_ = nullptr;
    QComboBox* second_ = nullptr;
    QSpinBox* elo0_ = nullptr;
    QSpinBox* elo1_ = nullptr;
    QDoubleSpinBox* draws_ = nullptr;
    QDoubleSpinBox* alpha_ = nullptr;
    QDoubleSpinBox* beta_ = nullptr;
    QLabel* statistics_ = nullptr;
};

} // namespace zelyrachess::ui
