#pragma once

#include <QKeySequence>
#include <QMap>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QVariantMap>

class QAction;
class QDockWidget;
class QMainWindow;
class QMenu;
class QScreen;
class QSettings;
class QTabWidget;
class QWidget;

namespace zelyrachess::ui {

[[nodiscard]] QByteArray studioDockState();
[[nodiscard]] QRect fitWindowToScreen(const QRect& window, const QRect& available);

class WorkspaceController final : public QObject {
public:
    WorkspaceController(QMainWindow& window, QMenu& viewMenu, QDockWidget& analysisDock,
        QDockWidget& moveDock, QTabWidget& analysisTabs, QAction& darkBoard,
        QAction& statusBarVisibility, QAction& dualView, QSettings* settings);
    void retranslate();

private:
    struct Shortcut {
        QPointer<QAction> action;
        QList<QKeySequence> defaults;
    };

    [[nodiscard]] QVariantMap profiles() const;
    [[nodiscard]] QVariantMap captureProfile() const;
    [[nodiscard]] bool restoreProfile(const QVariantMap& profile);
    [[nodiscard]] QString shortcutError(const QVariantMap& values) const;
    void setShortcuts(const QVariantMap& values);
    void collectShortcuts();
    void editShortcuts();
    void saveProfile();
    void removeProfile();
    void rebuildProfiles();
    void rebuildDisplays(QMenu& menu, QWidget& target);
    void applyLayout(int preset);
    void keepWindowsReachable();
    void report(const QString& message) const;

    QMainWindow& window_;
    QDockWidget& analysisDock_;
    QDockWidget& moveDock_;
    QTabWidget& tabs_;
    QAction& darkBoard_;
    QAction& statusBarVisibility_;
    QAction& dualView_;
    QSettings* settings_;
    QMap<QString, Shortcut> shortcuts_;
    QVariantMap overrides_;

    QMenu *menu_{}, *profilesMenu_{}, *windowDisplays_{}, *analysisDisplays_{};
    QAction *studio_{}, *focus_{}, *analysis_{}, *databaseWorkspace_{}, *save_{}, *remove_{}, *keys_{};
};

} // namespace zelyrachess::ui
