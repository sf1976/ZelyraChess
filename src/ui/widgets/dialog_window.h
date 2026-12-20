#pragma once

#include <QDialog>

namespace zelyrachess::ui {

// Gives substantial application dialogs native window-manager controls while
// preserving their normal dialog modality and parent relationship.
inline void enableDialogMaximizing(QDialog& dialog) {
    dialog.setWindowFlag(Qt::WindowMaximizeButtonHint, true);
    dialog.setSizeGripEnabled(true);
}

inline void showAndRaiseDialog(QDialog& dialog) {
    auto state = dialog.windowState();
    if (state.testFlag(Qt::WindowMinimized)) {
        state &= ~Qt::WindowMinimized;
        dialog.setWindowState(state);
    }
    if (!dialog.isVisible()) dialog.show();
    dialog.raise();
    dialog.activateWindow();
}

} // namespace zelyrachess::ui
