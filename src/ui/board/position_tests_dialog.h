#pragma once

#include "core/chess/position.h"

#include <QDialog>
#include <functional>

class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace zelyrachess::ui {

class PositionTestsDialog final : public QDialog {
public:
    using OpenPosition = std::function<QString(const chess::Position&)>;
    PositionTestsDialog(chess::Position current, OpenPosition openPosition, QWidget* parent);
    void reject() override;

private:
    [[nodiscard]] bool confirmDiscard();
    void openEpd();
    void exportFile(bool csv);
    void openSelectedPosition();
    void addCurrentPosition();
    void setBusy(bool busy);
    template<class Work, class Complete> void run(Work work, Complete complete);

    chess::Position current_;
    OpenPosition openPosition_;
    QPlainTextEdit* editor_{};
    QLabel* status_{};
    QPushButton* add_{};
    QPushButton* load_{};
    QPushButton* save_{};
    QPushButton* csv_{};
    QPushButton* show_{};
};

} // namespace zelyrachess::ui
