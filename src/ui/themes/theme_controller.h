#pragma once
#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <algorithm>

// Settings are injected so the controller can be tested without touching a user's profile.
class ThemeController {
public:
    enum class Theme { System, Light, Dark };

    static QColor defaultLightAccent() { return QColor(QStringLiteral("#287a50")); }
    static QColor defaultDarkAccent() { return QColor(QStringLiteral("#79c99a")); }

    explicit ThemeController(QApplication& app, QSettings& settings)
        : app_(app), settings_(settings), systemPalette_(app.palette()) {
        const auto savedLight = QColor(settings_.value(QStringLiteral("appearance/gui_accent_light_v1")).toString());
        const auto savedDark = QColor(settings_.value(QStringLiteral("appearance/gui_accent_dark_v1")).toString());
        lightAccent_ = savedLight.isValid() ? savedLight : defaultLightAccent();
        darkAccent_ = savedDark.isValid() ? savedDark : defaultDarkAccent();
        const auto saved = settings_.value("appearance/theme", "system").toString();
        apply(saved == "dark" ? Theme::Dark : saved == "light" ? Theme::Light : Theme::System);
    }

    [[nodiscard]] Theme theme() const { return theme_; }
    [[nodiscard]] QColor lightAccent() const { return lightAccent_; }
    [[nodiscard]] QColor darkAccent() const { return darkAccent_; }

    void setAccentColors(const QColor& lightAccent, const QColor& darkAccent) {
        lightAccent_ = lightAccent.isValid() ? lightAccent : defaultLightAccent();
        darkAccent_ = darkAccent.isValid() ? darkAccent : defaultDarkAccent();
        settings_.setValue(QStringLiteral("appearance/gui_accent_light_v1"), lightAccent_.name());
        settings_.setValue(QStringLiteral("appearance/gui_accent_dark_v1"), darkAccent_.name());
        apply(theme_);
    }

    void resetAccentColors() {
        lightAccent_ = defaultLightAccent();
        darkAccent_ = defaultDarkAccent();
        settings_.remove(QStringLiteral("appearance/gui_accent_light_v1"));
        settings_.remove(QStringLiteral("appearance/gui_accent_dark_v1"));
        apply(theme_);
    }

    void apply(Theme theme) {
        theme_ = theme;
        const bool dark = theme == Theme::Dark || (theme == Theme::System &&
            systemPalette_.color(QPalette::Window).lightness() < 128);
        const QColor activeAccent = dark ? darkAccent_ : lightAccent_;
        app_.setProperty("zelyraActiveAccent", activeAccent);
        const QPalette selected = theme == Theme::System ? systemPalette_ : palette(dark, activeAccent);
        app_.setPalette(selected);
        // Existing widgets may have captured the platform palette when they were
        // constructed. Update those as well as the application default so runtime
        // theme changes repaint the already-open window and all dock panels.
        app_.setPalette(selected, "QWidget");
        for (auto* widget : QApplication::allWidgets()) {
            widget->setPalette(selected);
            widget->update();
        }
        app_.setFont(QFont(QStringLiteral("Noto Sans"), 10));
        app_.setStyleSheet(styleSheet(dark, activeAccent));
        settings_.setValue("appearance/theme", theme == Theme::Dark ? "dark" : theme == Theme::Light ? "light" : "system");
    }

private:
    static QColor blend(const QColor& base, const QColor& tint, double factor) {
        const double f = std::clamp(factor, 0.0, 1.0);
        return QColor::fromRgbF(
            base.redF() * (1.0 - f) + tint.redF() * f,
            base.greenF() * (1.0 - f) + tint.greenF() * f,
            base.blueF() * (1.0 - f) + tint.blueF() * f);
    }

    static QPalette palette(bool dark, const QColor& accent) {
        QPalette p;
        const QColor win = dark ? blend(QColor("#202426"), accent, 0.08) : blend(QColor("#f5f5f3"), accent, 0.03);
        p.setColor(QPalette::Window, win);
        p.setColor(QPalette::WindowText, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        p.setColor(QPalette::Base, dark ? QColor("#171c1b") : QColor("#ffffff"));
        p.setColor(QPalette::AlternateBase, dark ? blend(QColor("#2c3234"), accent, 0.12) : blend(QColor("#eef0ee"), accent, 0.07));
        p.setColor(QPalette::Text, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        p.setColor(QPalette::Button, dark ? blend(QColor("#303638"), accent, 0.12) : blend(QColor("#e4e7e5"), accent, 0.07));
        p.setColor(QPalette::ButtonText, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        p.setColor(QPalette::Highlight, accent);
        p.setColor(QPalette::HighlightedText, accent.lightness() > 145 ? QColor("#142019") : QColor("#ffffff"));
        p.setColor(QPalette::ToolTipBase, dark ? QColor("#344039") : QColor("#ffffec"));
        p.setColor(QPalette::ToolTipText, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        const bool isDefaultAccent = dark ? (accent == defaultDarkAccent()) : (accent == defaultLightAccent());
        const QColor disabledText = isDefaultAccent
            ? (dark ? QColor("#9bc9a6") : QColor("#315d40"))
            : (dark ? blend(QColor("#8c9692"), accent, 0.25) : blend(QColor("#5d6662"), accent, 0.25));
        p.setColor(QPalette::Disabled, QPalette::Text, disabledText);
        p.setColor(QPalette::Disabled, QPalette::WindowText, disabledText);
        p.setColor(QPalette::Disabled, QPalette::ButtonText, disabledText);
        p.setColor(QPalette::Disabled, QPalette::ToolTipText, disabledText);
        return p;
    }

    static QString styleSheet(bool dark, const QColor& accentColor) {
        const QColor winC = dark ? blend(QColor("#171b1c"), accentColor, 0.07) : blend(QColor("#f3f4f2"), accentColor, 0.04);
        const QColor surfC = dark ? blend(QColor("#1f2426"), accentColor, 0.08) : QColor("#ffffff");
        const QColor raisedC = dark ? blend(QColor("#262d30"), accentColor, 0.11) : blend(QColor("#eaeceb"), accentColor, 0.08);
        const QColor borderC = dark ? blend(QColor("#384044"), accentColor, 0.14) : blend(QColor("#d4d8d6"), accentColor, 0.14);
        const QColor selC = dark ? blend(QColor("#252d30"), accentColor, 0.28) : blend(QColor("#ffffff"), accentColor, 0.18);
        const QColor hoverC = dark ? accentColor.lighter(114) : accentColor.darker(114);
        const QColor disabledC = dark ? blend(QColor("#8e9894"), accentColor, 0.28) : blend(QColor("#59635f"), accentColor, 0.28);

        const QString window = winC.name();
        const QString surface = surfC.name();
        const QString raised = raisedC.name();
        const QString text = dark ? QStringLiteral("#f1f5f1") : QStringLiteral("#1c2822");
        const QString secondary = dark ? QStringLiteral("#bac7bf") : QStringLiteral("#53645a");
        const QString disabled = disabledC.name();
        const QString border = borderC.name();
        const QString accent = accentColor.name();
        const QString accentHover = hoverC.name();
        const QString accentText = accentColor.lightness() > 145 ? QStringLiteral("#142019") : QStringLiteral("#ffffff");
        const QString selection = selC.name();
        const QString menu = surfC.name();
        const QString error = dark ? QStringLiteral("#ff9992") : QStringLiteral("#a52a2a");
        QString css = QStringLiteral(R"QSS(
            QWidget { color: %1; font-family: "Noto Sans", sans-serif; font-size: 10pt; }
            QMainWindow, QDialog { background: %2; }
            QMenuBar { background: %3; color: %1; border-bottom: 1px solid %4; padding: 3px 8px; spacing: 3px; }
            QMenuBar::item { background: transparent; padding: 8px 12px; margin: 1px 2px; border-radius: 6px; font-weight: 600; }
            QMenuBar::item:selected, QMenuBar::item:pressed { background: %5; color: %1; }
            QMenuBar::item:disabled { color: %6; }
            QMenu { background: %7; color: %1; border: 1px solid %4; border-radius: 9px; padding: 7px; }
            QMenu::item { background: transparent; min-height: 22px; padding: 7px 34px 7px 12px; border-radius: 5px; }
            QMenu::item:selected { background: %8; color: %1; }
            QMenu::item:disabled { color: %6; background: transparent; }
            QMenu::separator { height: 1px; background: %4; margin: 5px 8px; }
            QMenu::indicator { width: 15px; height: 15px; }
            QToolBar { background: %3; border: none; border-bottom: 1px solid %4; spacing: 5px; padding: 7px 9px; }
            QToolBar::separator { background: %4; width: 1px; margin: 5px 7px; }
            QToolBar#gameToolbar { spacing: 3px; padding: 5px 9px; }
            QToolBar#gameToolbar QToolButton { padding: 5px 7px; min-width: 24px; min-height: 24px; }
            QToolBar#gameToolbar QToolButton#toolbarNewGameButton { padding: 5px 12px 5px 8px; font-weight: 700; }
            QToolBar#gameToolbar QToolButton::menu-indicator { subcontrol-position: right bottom; }
            QToolButton { background: transparent; color: %1; border: 1px solid transparent; border-radius: 7px; padding: 7px 9px; font-weight: 600; }
            QToolButton:hover { background: %5; border-color: %4; }
            QToolButton:pressed, QToolButton:checked { background: %8; border-color: %4; }
            QToolButton:disabled { color: %6; background: transparent; }
            QDockWidget { color: %1; font-weight: 600; }
            QDockWidget::title { background: %9; padding: 9px 12px; border: 1px solid %4; border-bottom: 0; border-top-left-radius: 8px; border-top-right-radius: 8px; }
            QDockWidget::close-button, QDockWidget::float-button { border: none; background: transparent; padding: 3px; }
            QTabWidget::pane { background: %2; border: 1px solid %4; border-radius: 8px; top: -1px; }
            QTabBar::tab { background: %9; color: %10; border: 1px solid %4; padding: 8px 16px; margin-right: 3px; border-top-left-radius: 7px; border-top-right-radius: 7px; }
            QTabBar::tab:selected { background: %2; color: %1; border-bottom-color: %2; font-weight: 700; }
            QTabBar::tab:hover { background: %5; color: %1; }
            QPushButton { background: %11; color: %1; border: 1px solid %4; border-radius: 7px; padding: 7px 12px; min-height: 18px; font-weight: 600; }
            QPushButton:hover { background: %5; border-color: %12; }
            QPushButton:pressed { background: %8; }
            QPushButton:disabled { background: %11; color: %6; border-color: %4; }
            QPushButton#analyzeEngineButton, QPushButton#analyzeWithEnginesButton { background: %13; color: %14; border-color: %13; font-weight: 700; }
            QPushButton#analyzeEngineButton:hover, QPushButton#analyzeWithEnginesButton:hover { background: %15; border-color: %15; }
            QPushButton#analyzeEngineButton:disabled, QPushButton#analyzeWithEnginesButton:disabled { background: %11; color: %6; border-color: %4; }
            QLabel#gameSetupEyebrow { color: %13; font-size: 9pt; font-weight: 800; letter-spacing: 1.4px; }
            QLabel#positionEditorTitle { color: %1; font-size: 20pt; font-weight: 800; padding: 2px 0 5px; }
            QDialog#positionEditorDialog QToolButton { padding: 3px; border-radius: 7px; }
            QDialog#positionEditorDialog QToolButton[selected="true"], QDialog#positionEditorDialog QPushButton[selected="true"] { background: %8; border: 2px solid %13; }
            QLabel#positionValidation[valid="true"] { color: %13; font-weight: 700; }
            QLabel#positionValidation[valid="false"] { color: %16; font-weight: 700; }

            QLabel#newGameTitle { color: %1; font-size: 22pt; font-weight: 800; padding: 1px 0; }
            QLabel#newGameSubtitle { color: %10; font-size: 10.5pt; }
            QTabWidget#analysisWorkspace::pane { background: %2; border: 0; }
            QTabWidget#analysisWorkspace QTabBar::tab { padding: 7px 9px; min-height: 23px; min-width: 0; margin-right: 1px; font-size: 9pt; }
            QFrame#engineSummaryCard { background: %3; border: 1px solid %4; border-radius: 12px; }
            QLabel#engineStatus { color: %10; font-size: 9pt; font-weight: 650; }
            QLabel#engineScore { color: %13; font-size: 21pt; font-weight: 850; padding: 2px 0; }
            QLabel#engineMetrics { color: %10; font-size: 8.5pt; }
            QLabel#enginePrincipalVariation { background: %11; color: %1; border: 1px solid %4; border-radius: 8px; padding: 6px 8px; font-size: 10.5pt; }
            QLabel#tablebaseStatus { color: %10; font-size: 8.5pt; }
            QLabel#analysisEnginesHint { color: %10; padding: 2px 3px; }
            QLabel#dualViewWhiteLabel, QLabel#dualViewBlackLabel { color: %10; background: %11; border: 1px solid %4; border-radius: 8px; padding: 7px 10px; font-size: 10pt; font-weight: 750; }
            QLabel#dualViewWhiteLabel[activeTurn="true"], QLabel#dualViewBlackLabel[activeTurn="true"] { color: %14; background: %13; border-color: %13; }
            QLabel#dualViewWhiteTurnStatus, QLabel#dualViewTurnStatus { color: %10; padding: 5px; font-weight: 650; }
            QToolButton#positionAnalysisSectionHeader, QToolButton#gameAnalysisSectionHeader { background: transparent; color: %13; border: 0; border-radius: 7px; padding: 6px 8px; text-align: left; font-size: 10pt; font-weight: 800; }
            QToolButton#positionAnalysisSectionHeader:hover, QToolButton#gameAnalysisSectionHeader:hover { background: %5; }
            QToolButton#positionAnalysisSectionHeader:focus, QToolButton#gameAnalysisSectionHeader:focus { border: 2px solid %13; }
            QToolButton#moveListOrderButton, QToolButton#moveListStyleButton { background: %11; color: %1; border: 1px solid %4; border-radius: 6px; padding: 3px 8px; font-size: 9pt; font-weight: 650; }
            QToolButton#moveListOrderButton:hover, QToolButton#moveListStyleButton:hover { background: %5; border-color: %13; }
            QGroupBox#engineActionGroup, QGroupBox#analysisEngineGroup, QGroupBox#gameAnalysisGroup { margin-top: 2px; padding: 8px; }
            QFrame#newGameModeCard { background: %3; border: 1px solid %4; border-radius: 12px; }
            QFrame#newGameModeCard[selected="true"] { background: %8; border: 2px solid %13; }
            QFrame#newGameModeCard QToolButton#gameModeChoice { text-align: left; font-size: 10.5pt; font-weight: 750; padding: 8px; }
            QLabel#gameModeDescription { color: %10; font-size: 9pt; }
            QFrame#whiteEngineCard, QFrame#blackEngineCard { background: %11; border: 1px solid %4; border-radius: 9px; }
            QLabel#engineMatchSide { color: %13; font-size: 12pt; font-weight: 800; }
            QLabel#engineMatchDetail { color: %10; font-size: 9pt; }
            QGroupBox { background: %3; border: 1px solid %4; border-radius: 10px; margin-top: 12px; padding: 14px 10px 10px 10px; font-weight: 700; }
            QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: %10; }
            QGroupBox#engineActionGroup, QGroupBox#analysisEngineGroup, QGroupBox#gameAnalysisGroup { background: %3; border: 1px solid %4; border-radius: 10px; margin-top: 15px; padding: 16px 9px 9px; }
            QGroupBox#engineActionGroup::title, QGroupBox#analysisEngineGroup::title, QGroupBox#gameAnalysisGroup::title { color: %13; font-size: 9pt; font-weight: 800; }
            QGroupBox#engineActionGroup QToolButton, QGroupBox#analysisEngineGroup QToolButton, QGroupBox#gameAnalysisGroup QToolButton { background: %11; color: %1; border: 1px solid %4; border-radius: 8px; padding: 8px 10px; text-align: left; font-weight: 650; }
            QGroupBox#engineActionGroup QToolButton:hover, QGroupBox#analysisEngineGroup QToolButton:hover, QGroupBox#gameAnalysisGroup QToolButton:hover { background: %5; border-color: %13; }
            QGroupBox#engineActionGroup QToolButton:focus, QGroupBox#analysisEngineGroup QToolButton:focus, QGroupBox#gameAnalysisGroup QToolButton:focus { border: 2px solid %13; }
            QGroupBox#engineActionGroup QToolButton[selected="true"], QGroupBox#analysisEngineGroup QToolButton[selected="true"], QGroupBox#gameAnalysisGroup QToolButton[selected="true"], QPushButton[selected="true"] { background: %8; border: 2px solid %13; }
            QGroupBox#engineActionGroup QToolButton#analyzeEngineButton, QGroupBox#gameAnalysisGroup QToolButton#analyzeWithEnginesButton { background: %13; color: %14; border-color: %13; font-weight: 750; }
            QGroupBox#engineActionGroup QToolButton#analyzeEngineButton:hover, QGroupBox#gameAnalysisGroup QToolButton#analyzeWithEnginesButton:hover { background: %15; border-color: %15; }
            QToolButton:disabled { background: %11; color: %6; border-color: %4; }
            QSlider::groove:horizontal { height: 7px; background: %4; border-radius: 3px; }
            QSlider::sub-page:horizontal { background: %13; border-radius: 3px; }
            QSlider::handle:horizontal { background: %13; border: 2px solid %3; width: 18px; height: 18px; margin: -7px 0; border-radius: 10px; }
            QLabel#difficultyValue { color: %13; font-size: 11pt; font-weight: 800; }
            QPushButton#startGameButton { background: %13; color: %14; border: 1px solid %13; border-radius: 8px; padding: 9px 22px; font-size: 10.5pt; font-weight: 800; }
            QPushButton#startGameButton:hover { background: %15; border-color: %15; }
            QPushButton#startGameButton:disabled { background: %11; color: %6; border-color: %4; }
            QLabel#gameSetupStatus, QLabel#engineInstallStatus { color: %10; padding: 5px 2px; }
            QListWidget#installedEngineList { background: %3; border: 1px solid %4; border-radius: 8px; padding: 5px; }
            QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox { background: %3; color: %1; border: 1px solid %4; border-radius: 6px; padding: 5px 8px; selection-background-color: %13; }
            QSpinBox, QDoubleSpinBox { min-height: 22px; padding: 4px 26px 4px 8px; }
            QDialog#newGameDialog QComboBox, QDialog#newGameDialog QLineEdit, QDialog#newGameDialog QSpinBox { font-size: 11pt; padding: 2px 9px; }
            QDialog#newGameDialog QSpinBox { padding-right: 26px; }
            QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border: 1px solid %13; }
            QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { subcontrol-origin: border; width: 24px; height: 14px; border-left: 1px solid %4; background: %11; }
            QAbstractSpinBox::up-button { subcontrol-position: top right; top: 1px; right: 1px; border-top-right-radius: 5px; }
            QAbstractSpinBox::down-button { subcontrol-position: bottom right; bottom: 1px; right: 1px; border-bottom-right-radius: 5px; }
            QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: %5; }
            QAbstractSpinBox::up-button:pressed, QAbstractSpinBox::down-button:pressed { background: %8; }
            QAbstractSpinBox::up-arrow { image: url(:/zelyrachess/icons/spin-up-ARROWTHEME.svg); width: 11px; height: 11px; }
            QAbstractSpinBox::down-arrow { image: url(:/zelyrachess/icons/spin-down-ARROWTHEME.svg); width: 11px; height: 11px; }
            QComboBox QAbstractItemView { background: %7; color: %1; selection-background-color: %8; border: 1px solid %4; outline: 0; }
            QDialog#newGameDialog QComboBox QAbstractItemView { font-size: 11pt; }
            QDialog#newGameDialog QComboBox QAbstractItemView::item { min-height: 28px; padding: 5px 10px; }
            QTreeWidget, QTableWidget, QTableView, QPlainTextEdit, QTextEdit { background: %3; alternate-background-color: %11; color: %1; border: 1px solid %4; border-radius: 6px; selection-background-color: %8; selection-color: %1; }
            QTreeWidget#moveHistory { border-radius: 10px; padding: 6px; alternate-background-color: %11; outline: 0; }
            QTreeWidget#moveHistory::item { min-height: 28px; padding: 5px 10px; border-bottom: 1px solid %4; border-radius: 5px; }
            QTreeWidget#moveHistory::item:hover { background: %5; color: %1; }
            QTreeWidget#moveHistory::item:selected { background: %8; color: %1; border-left: 3px solid %13; font-weight: 700; }
            QTreeWidget#moveHistory::branch { background: transparent; }
            QHeaderView::section { background: %9; color: %10; border: none; border-bottom: 1px solid %4; padding: 7px 9px; font-weight: 700; }
            QTreeWidget::item, QTableView::item { padding: 5px 4px; }
            QTreeWidget::item:selected, QTableView::item:selected { background: %8; color: %1; }
            QFrame#positionInsightCard, QFrame#engineSummaryCard, QFrame#positionQuickActionsCard { background: %3; border: 1px solid %4; border-radius: 10px; }
            QLabel#positionOpeningBadge { background: %8; color: %13; border: 1px solid %13; border-radius: 7px; padding: 3px 8px; font-weight: 700; font-size: 9.5pt; }
            QLabel#positionQuickActionsTitle { color: %13; font-size: 9pt; font-weight: 800; }
            QFrame#positionQuickActionsCard QToolButton { background: %11; color: %1; border: 1px solid %4; border-radius: 8px; padding: 8px 10px; font-weight: 650; }
            QFrame#positionQuickActionsCard QToolButton:hover { background: %5; border-color: %13; }
            QLabel#engineStatus { color: %10; background: transparent; border: none; padding: 0 2px; font-weight: 600; font-size: 9pt; }
            QWidget#engineControls QToolButton, QWidget#analysisControls QToolButton { background: %11; color: %1; border: 1px solid %4; border-radius: 8px; min-width: 38px; min-height: 38px; padding: 2px; }
            QWidget#engineControls QToolButton:hover, QWidget#analysisControls QToolButton:hover { background: %5; border-color: %13; }
            QWidget#engineControls QToolButton:disabled, QWidget#analysisControls QToolButton:disabled { color: %6; background: %11; border-color: %4; }
            QLabel#engineScore { color: %1; background: %11; border-left: 4px solid %13; border-radius: 8px; padding: 5px 10px; font-size: 13pt; font-weight: 700; }
            QLabel#enginePrincipalVariation { color: %1; background: %3; border: 1px solid %4; border-radius: 6px; padding: 6px 8px; font-size: 10.5pt; }
            QStatusBar { background: %3; color: %10; border-top: 1px solid %4; }
            QStatusBar::item { border: none; }
            QToolTip { color: %1; background: %7; border: 1px solid %4; padding: 6px 8px; }
            QScrollBar:vertical { background: transparent; width: 11px; margin: 2px; }
            QScrollBar::handle:vertical { background: %4; min-height: 26px; border-radius: 5px; }
            QScrollBar::handle:vertical:hover { background: %10; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
            QScrollBar:horizontal { background: transparent; height: 11px; margin: 2px; }
            QScrollBar::handle:horizontal { background: %4; min-width: 26px; border-radius: 5px; }
            QScrollBar::handle:horizontal:hover { background: %10; }
            QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
            QSplitter::handle { background: %4; }
            QSplitter::handle:hover { background: %13; }
            QCheckBox { spacing: 8px; }
            QCheckBox:disabled { color: %6; }
        )QSS");
        const QStringList colors{text, window, surface, border, raised, disabled, menu, selection,
                                 raised, secondary, raised, accent, accent, accentText, accentHover, error};
        for (qsizetype i = colors.size(); i > 0; --i)
            css.replace(QStringLiteral("%") + QString::number(i), colors.at(i - 1));
        css.replace(QStringLiteral("ARROWTHEME"), dark ? QStringLiteral("dark") : QStringLiteral("light"));
        return css;
    }

    QApplication& app_;
    QSettings& settings_;
    QPalette systemPalette_;
    Theme theme_ = Theme::System;
    QColor lightAccent_ = defaultLightAccent();
    QColor darkAccent_ = defaultDarkAccent();
};
