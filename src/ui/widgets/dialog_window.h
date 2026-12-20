#pragma once

#include <QAction>
#include <QDialog>

namespace zelyrachess::ui {

// Gives substantial application dialogs native window-manager controls while
// preserving their normal dialog modality and parent relationship.
inline void enableDialogMaximizing(QDialog& dialog) {
    auto flags = dialog.windowFlags() & ~Qt::WindowType_Mask;
    flags &= ~Qt::WindowContextHelpButtonHint;
    dialog.setWindowFlags(flags | Qt::Window | Qt::WindowTitleHint | Qt::WindowSystemMenuHint |
                          Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
    dialog.setSizeGripEnabled(true);
    auto* maximize = new QAction(&dialog);
    maximize->setShortcut(QKeySequence(QKeyCombination(Qt::ControlModifier | Qt::ShiftModifier, Qt::Key_M)));
    maximize->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    dialog.addAction(maximize);
    QObject::connect(maximize, &QAction::triggered, &dialog, [&dialog] {
        if (dialog.isMaximized() || dialog.isFullScreen()) dialog.showNormal();
        else dialog.showMaximized();
    });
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
