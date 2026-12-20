#pragma once

#include "core/game/game.h"
#include "tablebase/syzygy.h"

#include <QDialog>

class QLabel;
class QTableWidget;

namespace zelyrachess::ui {

class EndgameDialog final : public QDialog {
    Q_OBJECT

public:
    explicit EndgameDialog(QWidget* parent = nullptr);
    void showPosition(const chess::Position& position, const game::Status& state,
                      const tablebase::Probe* probe = nullptr);

private:
    QLabel *summary_, *rules_;
    QTableWidget* moves_;
};

} // namespace zelyrachess::ui
