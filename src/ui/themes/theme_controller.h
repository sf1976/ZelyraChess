#pragma once
#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QString>

// Settings are injected so the controller can be tested without touching a user's profile.
class ThemeController {
public:
    enum class Theme { System, Light, Dark };
    explicit ThemeController(QApplication& app, QSettings& settings)
        : app_(app), settings_(settings), systemPalette_(app.palette()) {
        const auto saved=settings_.value("appearance/theme", "system").toString();
        apply(saved=="dark" ? Theme::Dark : saved=="light" ? Theme::Light : Theme::System);
    }
    [[nodiscard]] Theme theme() const { return theme_; }
    void apply(Theme theme) {
        theme_=theme;
        if (theme==Theme::System) app_.setPalette(systemPalette_);
        else app_.setPalette(palette(theme==Theme::Dark));
        settings_.setValue("appearance/theme",theme==Theme::Dark ? "dark" : theme==Theme::Light ? "light" : "system");
    }
private:
    static QPalette palette(bool dark) {
        QPalette p;
        p.setColor(QPalette::Window, dark ? QColor("#232a28") : QColor("#f5f5f2"));
        p.setColor(QPalette::WindowText, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        p.setColor(QPalette::Base, dark ? QColor("#171d1a") : QColor("#ffffff"));
        p.setColor(QPalette::AlternateBase, dark ? QColor("#303a35") : QColor("#e9eee9"));
        p.setColor(QPalette::Text, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        p.setColor(QPalette::Button, dark ? QColor("#344039") : QColor("#e2e8e2"));
        p.setColor(QPalette::ButtonText, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        p.setColor(QPalette::Highlight, dark ? QColor("#548e70") : QColor("#326c50"));
        p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
        p.setColor(QPalette::ToolTipBase, dark ? QColor("#344039") : QColor("#ffffec"));
        p.setColor(QPalette::ToolTipText, dark ? QColor("#f1f3ef") : QColor("#1c2520"));
        p.setColor(QPalette::Disabled, QPalette::Text, dark ? QColor("#929d95") : QColor("#68736c"));
        p.setColor(QPalette::Disabled, QPalette::WindowText, dark ? QColor("#929d95") : QColor("#68736c"));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, dark ? QColor("#929d95") : QColor("#68736c"));
        return p;
    }
    QApplication& app_;
    QSettings& settings_;
    QPalette systemPalette_;
    Theme theme_=Theme::System;
};
