#pragma once

#include "database/position_search.h"

#include <QCoreApplication>
#include <QDialog>
#include <QFutureWatcher>
#include <memory>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace zelyrachess::ui {

class PositionSearchDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(PositionSearchDialog)
public:
    PositionSearchDialog(const QString& path, const chess::Position& current, QWidget* parent);
    ~PositionSearchDialog() override;
    [[nodiscard]] std::optional<chess::Position> selectedPosition() const;

private:
    void start();
    void runPage();
    void showResults();
    void updateActions();
    void exportSelected();

    QString path_;
    database::PgnPatternOptions options_;
    std::vector<database::PgnPatternMatch> results_;
    std::size_t totalMatches_ = 0;
    QComboBox* mode_;
    QComboBox* endgameType_;
    QComboBox* motifType_;
    QSpinBox* minSimilarity_;
    QComboBox* side_;
    QLineEdit* fen_;
    QLineEdit* moves_;
    QCheckBox* chess960_;
    QCheckBox* variants_;
    QTableWidget* table_;
    QLabel* status_;
    QPushButton* search_;
    QPushButton* stopButton_;
    QPushButton* previous_;
    QPushButton* next_;
    QPushButton* open_;
    QPushButton* export_;
    std::shared_ptr<std::atomic_bool> stop_;
    QFutureWatcher<database::PgnPatternReport> watcher_;
};

} // namespace zelyrachess::ui
