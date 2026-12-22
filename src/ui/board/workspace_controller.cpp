#include "ui/board/workspace_controller.h"

#include "ui/widgets/dialog_window.h"

#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QFile>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace zelyrachess::ui {
namespace {
constexpr qsizetype maxProfiles = 24;
constexpr qsizetype maxDockState = 65536;
constexpr auto profilesKey = "ui/sessionProfiles_v1";
constexpr auto shortcutsKey = "ui/keyboardShortcuts_v1";

QString actionName(const QAction& action) {
    auto label = action.text();
    return label.remove('&');
}

QScreen* namedScreen(const QString& name) {
    if (name.isEmpty()) return nullptr;
    for (auto* screen : QGuiApplication::screens())
        if (screen->name() == name) return screen;
    return nullptr;
}

QString screenName(const QWidget& window) {
    return window.screen() ? window.screen()->name() : QString{};
}

void moveToDisplay(QWidget& window, QScreen& screen) {
    if (window.screen() == &screen) return;
    const auto previous = window.screen() ? window.screen()->availableGeometry() : QRect{};
    const auto available = screen.availableGeometry();
    const auto oldGeometry = window.normalGeometry().isValid() ? window.normalGeometry() : window.geometry();
    const auto desired = fitWindowToScreen(
        QRect(available.topLeft() + oldGeometry.topLeft() - previous.topLeft(), oldGeometry.size()), available);
    const auto state = window.windowState();
    window.setScreen(&screen);
    if (!QGuiApplication::platformName().startsWith(QStringLiteral("wayland"))) {
        window.setWindowState(Qt::WindowNoState);
        window.setGeometry(desired);
        window.setWindowState(state);
    }
}

void ensureReachable(QWidget& window) {
    if (window.isMinimized() || window.isMaximized() || window.isFullScreen() ||
        QGuiApplication::platformName().startsWith(QStringLiteral("wayland"))) return;
    const auto frame = window.frameGeometry();
    const QRect titleArea(frame.topLeft(), QSize(frame.width(), std::min(frame.height(), 32)));
    const auto screens = QGuiApplication::screens();
    if (std::ranges::any_of(screens, [&](const QScreen* display) {
        const auto visible = display->availableGeometry().intersected(titleArea);
        return visible.width() >= std::min(titleArea.width(), 100) &&
               visible.height() >= std::min(titleArea.height(), 20);
    })) return;
    const auto* display = window.screen() ? window.screen() : QGuiApplication::primaryScreen();
    if (display) {
        const auto fitted = fitWindowToScreen(frame, display->availableGeometry());
        const auto framePadding = frame.size() - window.size();
        window.resize((fitted.size() - framePadding).expandedTo(QSize(1, 1)));
        window.move(fitted.topLeft());
    }
}

bool safeSequence(const QKeySequence& sequence) {
    if (sequence.isEmpty()) return false;
    for (qsizetype i = 0; i < sequence.count(); ++i) {
        const auto combination = sequence[i];
        const auto key = combination.key();
        if (key == Qt::Key_unknown || key == 0) return false;
        const auto shortcutModifier = Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier;
        if (!(combination.keyboardModifiers() & shortcutModifier) && (key < Qt::Key_F1 || key > Qt::Key_F35))
            return false;
    }
    return true;
}
} // namespace

QByteArray studioDockState() {
    QFile file(QStringLiteral(":/zelyrachess/config/default-docks-v2.bin"));
    if (!file.open(QIODevice::ReadOnly) || file.size() > maxDockState) return {};
    return file.readAll();
}

QRect fitWindowToScreen(const QRect& window, const QRect& available) {
    if (!available.isValid() || !window.isValid()) return window;
    const auto size = window.size().boundedTo(available.size());
    return {QPoint(std::clamp(window.x(), available.left(), available.right() - size.width() + 1),
                   std::clamp(window.y(), available.top(), available.bottom() - size.height() + 1)), size};
}

WorkspaceController::WorkspaceController(QMainWindow& window, QMenu& viewMenu, QDockWidget& analysisDock,
        QDockWidget& moveDock, QTabWidget& analysisTabs, QAction& darkBoard,
        QAction& statusBarVisibility, QAction& dualView, QSettings* settings)
    : QObject(&window), window_(window), analysisDock_(analysisDock), moveDock_(moveDock),
      tabs_(analysisTabs), darkBoard_(darkBoard), statusBarVisibility_(statusBarVisibility),
      dualView_(dualView), settings_(settings) {
    viewMenu.addSeparator();
    menu_ = viewMenu.addMenu(QString{});
    menu_->setObjectName("workspaceMenu");
    studio_ = menu_->addAction(QString{}, this, [this] { applyLayout(0); });
    studio_->setObjectName("actionWorkspaceStudio");
    focus_ = menu_->addAction(QString{}, this, [this] { applyLayout(1); });
    focus_->setObjectName("actionWorkspaceFocus");
    analysis_ = menu_->addAction(QString{}, this, [this] { applyLayout(2); });
    analysis_->setObjectName("actionWorkspaceAnalysis");
    databaseWorkspace_ = menu_->addAction(QString{}, this, [this] { applyLayout(3); });
    databaseWorkspace_->setObjectName("actionWorkspaceDatabase");
    menu_->addSeparator();
    profilesMenu_ = menu_->addMenu(QString{});
    profilesMenu_->setObjectName("sessionProfilesMenu");
    connect(profilesMenu_, &QMenu::aboutToShow, this, &WorkspaceController::rebuildProfiles);
    save_ = menu_->addAction(QString{}, this, &WorkspaceController::saveProfile);
    save_->setObjectName("actionSaveSessionProfile");
    save_->setEnabled(settings_);
    remove_ = menu_->addAction(QString{}, this, &WorkspaceController::removeProfile);
    remove_->setObjectName("actionDeleteSessionProfile");
    connect(menu_, &QMenu::aboutToShow, this, [this] { remove_->setEnabled(!profiles().isEmpty()); });
    menu_->addSeparator();
    windowDisplays_ = menu_->addMenu(QString{});
    analysisDisplays_ = menu_->addMenu(QString{});
    connect(windowDisplays_, &QMenu::aboutToShow, this, [this] { rebuildDisplays(*windowDisplays_, window_); });
    connect(analysisDisplays_, &QMenu::aboutToShow, this, [this] { rebuildDisplays(*analysisDisplays_, analysisDock_); });
    keys_ = viewMenu.addAction(QString{}, this, &WorkspaceController::editShortcuts);
    keys_->setObjectName("actionKeyboardShortcuts");
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this] {
        QTimer::singleShot(0, this, &WorkspaceController::keepWindowsReachable);
    });

    retranslate();
    collectShortcuts();
    if (settings_) {
        const auto saved = settings_->value(shortcutsKey).toMap();
        if (shortcutError(saved).isEmpty()) setShortcuts(saved);
    }
}

void WorkspaceController::retranslate() {
    menu_->setTitle(QObject::tr("Workspaces"));
    studio_->setText(QObject::tr("Studio layout"));
    focus_->setText(QObject::tr("Board focus"));
    analysis_->setText(QObject::tr("Game analysis layout"));
    databaseWorkspace_->setText(QObject::tr("Database & statistics workspace"));
    profilesMenu_->setTitle(QObject::tr("Session profiles"));
    save_->setText(QObject::tr("Save session profile…"));
    remove_->setText(QObject::tr("Delete session profile…"));
    windowDisplays_->setTitle(QObject::tr("Move main window to display"));
    analysisDisplays_->setTitle(QObject::tr("Show analysis on display"));
    keys_->setText(QObject::tr("Keyboard shortcuts…"));
}

void WorkspaceController::applyLayout(int preset) {
    if (dualView_.isChecked()) dualView_.setChecked(false);
    if (preset == 1) {
        for (auto* dock : window_.findChildren<QDockWidget*>(QString{}, Qt::FindDirectChildrenOnly)) dock->hide();
    } else {
        const auto state = studioDockState();
        if (state.isEmpty() || !window_.restoreState(state, 2)) {
            report(QObject::tr("The studio layout could not be restored."));
            return;
        }
        if (preset == 2) {
            analysisDock_.show();
            moveDock_.show();
            tabs_.setCurrentIndex(1);
        } else if (preset == 3) {
            analysisDock_.show();
            moveDock_.show();
            // Select Opening/Statistics/Database tab when present (index 3 = Opening, fallback to 1 = Game)
            tabs_.setCurrentIndex(tabs_.count() > 3 ? 3 : (tabs_.count() > 1 ? 1 : 0));
            report(QObject::tr("Database & statistics workspace activated."));
        } else tabs_.setCurrentIndex(0);
    }
    keepWindowsReachable();
}

void WorkspaceController::rebuildDisplays(QMenu& menu, QWidget& target) {
    menu.clear();
    const auto screens = QGuiApplication::screens();
    for (qsizetype i = 0; i < screens.size(); ++i) {
        const QPointer<QScreen> screen(screens.at(i));
        const auto geometry = screen->geometry();
        const auto name = screen->name().isEmpty() ? QObject::tr("Display %1").arg(i + 1) : screen->name();
        auto* action = menu.addAction(QStringLiteral("%1 · %2 × %3").arg(name).arg(geometry.width()).arg(geometry.height()));
        action->setCheckable(true);
        action->setChecked(target.screen() == screen && (&target != &analysisDock_ || analysisDock_.isFloating()));
        connect(action, &QAction::triggered, this, [this, &target, screen] {
            if (!screen) return;
            if (&target == &analysisDock_) {
                if (dualView_.isChecked()) dualView_.setChecked(false);
                analysisDock_.setFloating(true);
                analysisDock_.show();
            }
            moveToDisplay(target, *screen);
        });
    }
}

void WorkspaceController::keepWindowsReachable() {
    ensureReachable(window_);
    for (auto* dock : window_.findChildren<QDockWidget*>(QString{}, Qt::FindDirectChildrenOnly))
        if (dock->isFloating()) ensureReachable(*dock);
}

QVariantMap WorkspaceController::profiles() const {
    return settings_ ? settings_->value(profilesKey).toMap() : QVariantMap{};
}

QVariantMap WorkspaceController::captureProfile() const {
    return {{"geometry", window_.saveGeometry()}, {"docks", window_.saveState(2)},
        {"screen", screenName(window_)}, {"analysisScreen", screenName(analysisDock_)},
        {"tab", tabs_.currentWidget() ? tabs_.currentWidget()->objectName() : QString{}},
        {"statusBar", statusBarVisibility_.isChecked()}, {"darkBoard", darkBoard_.isChecked()},
        {"shortcuts", overrides_}};
}

bool WorkspaceController::restoreProfile(const QVariantMap& profile) {
    const auto geometry = profile.value("geometry").toByteArray();
    const auto docks = profile.value("docks").toByteArray();
    const auto shortcuts = profile.value("shortcuts").toMap();
    if (geometry.isEmpty() || geometry.size() > 4096 || docks.isEmpty() || docks.size() > maxDockState ||
        !shortcutError(shortcuts).isEmpty()) return false;

    const bool dualView = dualView_.isChecked();
    if (dualView) dualView_.setChecked(false);
    const auto priorGeometry = window_.saveGeometry();
    const auto priorDocks = window_.saveState(2);
    if (!window_.restoreGeometry(geometry) || !window_.restoreState(docks, 2)) {
        (void)window_.restoreGeometry(priorGeometry);
        (void)window_.restoreState(priorDocks, 2);
        if (dualView) dualView_.setChecked(true);
        return false;
    }
    const auto tab = profile.value("tab").toString();
    for (int i = 0; i < tabs_.count(); ++i) {
        if (tabs_.widget(i)->objectName() == tab) {
            tabs_.setCurrentIndex(i);
            break;
        }
    }
    darkBoard_.setChecked(profile.value("darkBoard").toBool());
    statusBarVisibility_.setChecked(profile.value("statusBar", true).toBool());
    setShortcuts(shortcuts);
    if (auto* screen = namedScreen(profile.value("screen").toString())) moveToDisplay(window_, *screen);
    if (analysisDock_.isFloating())
        if (auto* screen = namedScreen(profile.value("analysisScreen").toString())) moveToDisplay(analysisDock_, *screen);
    keepWindowsReachable();
    return true;
}

void WorkspaceController::saveProfile() {
    if (!settings_) return;
    bool accepted = false;
    const auto name = QInputDialog::getText(&window_, QObject::tr("Save session profile"),
        QObject::tr("Session profile name:"), QLineEdit::Normal, {}, &accepted).trimmed();
    if (!accepted) return;
    if (name.isEmpty() || name.size() > 80) {
        report(QObject::tr("Use a profile name between 1 and 80 characters."));
        return;
    }
    auto values = profiles();
    if (values.contains(name)) {
        if (QMessageBox::question(&window_, QObject::tr("Replace session profile?"),
                QObject::tr("Replace the session profile “%1”?").arg(name),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    } else if (values.size() >= maxProfiles) {
        report(QObject::tr("The workspace already contains %1 session profiles.").arg(maxProfiles));
        return;
    }
    values.insert(name, captureProfile());
    settings_->setValue(profilesKey, values);
    settings_->sync();
    report(settings_->status() == QSettings::NoError ? QObject::tr("Session profile saved.")
                                                     : QObject::tr("Session settings could not be saved."));
}

void WorkspaceController::removeProfile() {
    if (!settings_) return;
    auto values = profiles();
    if (values.isEmpty()) return;
    bool accepted = false;
    const auto name = QInputDialog::getItem(&window_, QObject::tr("Delete session profile"),
        QObject::tr("Session profile:"), values.keys(), 0, false, &accepted);
    if (!accepted || values.remove(name) == 0) return;
    settings_->setValue(profilesKey, values);
    settings_->sync();
    report(settings_->status() == QSettings::NoError ? QObject::tr("Session profile deleted.")
                                                     : QObject::tr("Session settings could not be saved."));
}

void WorkspaceController::rebuildProfiles() {
    profilesMenu_->clear();
    const auto values = profiles();
    if (values.isEmpty()) {
        profilesMenu_->addAction(QObject::tr("No saved session profiles"))->setEnabled(false);
        return;
    }
    for (auto it = values.begin(); it != values.end(); ++it) {
        auto name = it.key();
        name.replace('&', QStringLiteral("&&"));
        auto* action = profilesMenu_->addAction(name);
        connect(action, &QAction::triggered, this, [this, profile = it.value().toMap()] {
            report(restoreProfile(profile) ? QObject::tr("Session profile loaded.")
                                           : QObject::tr("The session profile could not be loaded."));
        });
    }
}

void WorkspaceController::collectShortcuts() {
    QList<QAction*> pending = window_.menuBar()->actions();
    for (qsizetype i = 0; i < pending.size(); ++i) {
        auto* action = pending.at(i);
        if (action->menu()) pending.append(action->menu()->actions());
        else if (!action->isSeparator() && action->objectName().startsWith(QStringLiteral("action")))
            shortcuts_.insert(action->objectName(), {action, action->shortcuts()});
    }
}

QString WorkspaceController::shortcutError(const QVariantMap& values) const {
    struct Binding { const QAction* action; QKeySequence sequence; bool custom; };
    QList<Binding> bindings;
    for (auto it = shortcuts_.begin(); it != shortcuts_.end(); ++it) {
        if (!it->action) continue;
        const auto value = values.constFind(it.key());
        if (value == values.cend()) {
            for (const auto& sequence : it->defaults) bindings.push_back({it->action.data(), sequence, false});
            continue;
        }
        const auto saved = value->toString();
        if (saved.isEmpty()) continue;
        const auto sequence = QKeySequence::fromString(saved, QKeySequence::PortableText);
        if (!safeSequence(sequence))
            return QObject::tr("Use a function key or combine the key with Ctrl, Alt or Meta.");
        bindings.push_back({it->action.data(), sequence, true});
    }
    for (qsizetype i = 0; i < bindings.size(); ++i) {
        const auto& a = bindings.at(i);
        if (a.sequence.isEmpty()) continue;
        for (qsizetype j = i + 1; j < bindings.size(); ++j) {
            const auto& b = bindings.at(j);
            if ((!a.custom && !b.custom) || a.action == b.action || b.sequence.isEmpty()) continue;
            if (a.sequence.matches(b.sequence) != QKeySequence::NoMatch ||
                b.sequence.matches(a.sequence) != QKeySequence::NoMatch)
                return QObject::tr("Shortcut conflict between “%1” and “%2”.").arg(actionName(*a.action), actionName(*b.action));
        }
    }
    return {};
}

void WorkspaceController::setShortcuts(const QVariantMap& values) {
    overrides_ = values;
    for (auto it = shortcuts_.begin(); it != shortcuts_.end(); ++it) {
        if (!it->action) continue;
        const auto saved = overrides_.constFind(it.key());
        if (saved == overrides_.cend()) it->action->setShortcuts(it->defaults);
        else if (saved->toString().isEmpty()) it->action->setShortcuts({});
        else it->action->setShortcut(QKeySequence::fromString(saved->toString(), QKeySequence::PortableText));
    }
    if (settings_) settings_->setValue(shortcutsKey, overrides_);
}

void WorkspaceController::editShortcuts() {
    QDialog dialog(&window_);
    enableDialogMaximizing(dialog);
    dialog.setObjectName("shortcutEditor");
    dialog.setWindowTitle(QObject::tr("Keyboard shortcuts"));
    dialog.resize(640, 520);
    auto* layout = new QVBoxLayout(&dialog);
    auto* actions = new QListWidget(&dialog);
    actions->setObjectName("shortcutActions");
    actions->setAccessibleName(QObject::tr("Commands"));
    layout->addWidget(actions, 1);
    for (auto it = shortcuts_.begin(); it != shortcuts_.end(); ++it) {
        if (!it->action) continue;
        auto* item = new QListWidgetItem(actionName(*it->action), actions);
        item->setData(Qt::UserRole, it.key());
    }
    actions->sortItems(Qt::AscendingOrder);

    auto* row = new QHBoxLayout;
    auto* editor = new QKeySequenceEdit(&dialog);
    editor->setObjectName("shortcutSequence");
    editor->setAccessibleName(QObject::tr("Shortcut"));
    auto* clear = new QPushButton(QObject::tr("Clear shortcut"), &dialog);
    clear->setObjectName("shortcutClear");
    auto* reset = new QPushButton(QObject::tr("Restore default"), &dialog);
    reset->setObjectName("shortcutDefault");
    row->addWidget(editor, 1);
    row->addWidget(clear);
    row->addWidget(reset);
    layout->addLayout(row);
    auto* status = new QLabel(&dialog);
    status->setObjectName("shortcutStatus");
    status->setWordWrap(true);
    layout->addWidget(status);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setObjectName("shortcutApply");
    layout->addWidget(buttons);

    auto staged = overrides_;
    const auto repaint = [&](bool updateEditor) {
        const QSignalBlocker blocked(editor);
        for (int i = 0; i < actions->count(); ++i) {
            auto* item = actions->item(i);
            const QString id = item->data(Qt::UserRole).toString();
            const auto& binding = shortcuts_[id];
            if (!binding.action) {
                item->setText(QObject::tr("Command unavailable"));
                item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
                continue;
            }
            const auto sequence = staged.contains(id)
                ? QKeySequence::fromString(staged.value(id).toString(), QKeySequence::PortableText)
                : binding.defaults.value(0);
            const auto label = actionName(*binding.action);
            item->setText(sequence.isEmpty() ? label : label + QStringLiteral("    ") + sequence.toString());
            if (updateEditor && item == actions->currentItem()) editor->setKeySequence(sequence);
        }
        status->setText(shortcutError(staged));
    };
    const auto change = [&](const QKeySequence& sequence, bool updateEditor) {
        if (auto* item = actions->currentItem())
            staged.insert(item->data(Qt::UserRole).toString(), sequence.toString(QKeySequence::PortableText));
        repaint(updateEditor);
    };
    connect(actions, &QListWidget::currentRowChanged, &dialog, [&] { repaint(true); });
    connect(editor, &QKeySequenceEdit::keySequenceChanged, &dialog, [&](const QKeySequence& sequence) {
        change(sequence, false);
    });
    connect(clear, &QPushButton::clicked, &dialog, [&] { change({}, true); });
    connect(reset, &QPushButton::clicked, &dialog, [&] {
        if (auto* item = actions->currentItem()) staged.remove(item->data(Qt::UserRole).toString());
        repaint(true);
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        const auto error = shortcutError(staged);
        if (error.isEmpty()) dialog.accept();
        else status->setText(error);
    });
    actions->setCurrentRow(0);
    if (dialog.exec() == QDialog::Accepted) setShortcuts(staged);
}

void WorkspaceController::report(const QString& message) const {
    window_.statusBar()->showMessage(message, 6000);
}

} // namespace zelyrachess::ui
