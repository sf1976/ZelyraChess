#pragma once

#include "training/coach_engine.h"
#include "training/training_store.h"
#include "ui/themes/board_appearance.h"

#include <QDialog>
#include <QElapsedTimer>

#include <functional>
#include <memory>

class Board;
class QCheckBox;
class QComboBox;
class QLabel;
class QLayout;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTabWidget;

namespace zelyrachess::ui {

class TrainingDialog final : public QDialog {
    Q_OBJECT

public:
    struct PlayedMove {
        chess::Position before;
        chess::Move move;
        unsigned ply;
    };

    TrainingDialog(QVector<engine::EngineProfile> engines, std::optional<PlayedMove> currentMove,
                   bool dark, QWidget* parent = nullptr, QString profilePath = {});
    ~TrainingDialog() override;
    void importEpd(const QString& path);
    void setBoardAppearance(const BoardAppearance& appearance);
    void setCurrentMove(std::optional<PlayedMove> move);

public slots:
    void reject() override;

private:
    struct Practice {
        engine::EngineProfile engine;
        char side;
        std::optional<int> elo;
        bool adaptive;
        bool warnings;
        bool suggestions;
        std::optional<PlayedMove> played;
        unsigned durationMs = 0;
    };

    QLayout* enginePicker(QWidget* parent);
    QWidget* exerciseTab();
    QWidget* practiceTab();
    QWidget* profileTab();
    void refresh();
    void refreshEnabled();
    void showStatus(const QString& text);
    void setPosition(const chess::Position& position, char side);
    void startExercise();
    void boardChanged();
    void finishExercise(bool correct);
    void hint();
    void importPgn(bool review);
    void reviewCurrent();
    void addExercises(std::vector<training::Exercise> added);
    void startPractice();
    void engineTurn();
    void completeTurn(const training::PracticeAnswer& result);
    void persist(const QString& status);
    void record(training::Attempt attempt, const QString& status);
    [[nodiscard]] std::optional<engine::EngineProfile> selectedEngine() const;
    [[nodiscard]] unsigned elapsedMs() const;
    template<class Work, class Receive>
    void run(const QString& status, Work work, Receive receive, bool saving = false);

    QString profilePath_;
    QString pendingEpd_;
    bool loadingProfile_ = true;
    QVector<engine::EngineProfile> engines_;
    std::optional<PlayedMove> currentMove_;
    std::optional<training::Profile> profile_;
    std::vector<training::Exercise> exercises_;
    std::optional<training::Exercise> exercise_;
    std::optional<Practice> practice_;
    std::optional<chess::Position> humanPosition_;
    std::shared_ptr<std::atomic_bool> stop_;
    QElapsedTimer clock_;
    bool changingBoard_ = false, flipped_ = false, busy_ = false, saving_ = false, unsaved_ = false;
    bool missed_ = false, usedHint_ = false;
    unsigned mateLeft_ = 0;

    Board* board_{};
    QTabWidget* tabs_{};
    QLabel *status_{}, *progress_{}, *profileMetrics_{}, *exerciseDetails_{};
    QPushButton *startExercise_{}, *hint_{}, *skip_{}, *importOpenings_{}, *reviewCurrent_{}, *reviewFile_{};
    QPushButton *startPractice_{}, *retryEngine_{}, *retrySave_{}, *saveSettings_{}, *cancelJob_{}, *practiceHint_{};
    QListWidget *plans_{}, *history_{};
    QComboBox *topics_{}, *importSide_{}, *engine_{}, *side_{}, *setup_{}, *level_{};
    QCheckBox *adapt_{}, *warnings_{}, *suggestions_{};
    QLineEdit *fen_{}, *name_{};
    QSpinBox *elo_{}, *goal_{}, *seconds_{}, *pgnPly_{};
};

} // namespace zelyrachess::ui
