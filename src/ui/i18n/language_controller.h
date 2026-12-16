#pragma once
#include "ui/i18n/translation_paths.h"
#include <QCoreApplication>
#include <QLocale>
#include <QSettings>
#include <QString>
#include <QTranslator>
#include <functional>

namespace zelyrachess::ui {
// Settings and executable directory are injected so tests never touch a user profile.
class LanguageController {
public:
    enum class Language { System, English, German };

    explicit LanguageController(QCoreApplication& app, QSettings& settings, QString executableDirectory)
        : app_(app), settings_(settings), executableDirectory_(std::move(executableDirectory)) {
        const auto saved = settings_.value("appearance/language_v1", "system").toString();
        apply(saved == "de" ? Language::German : saved == "en" ? Language::English : Language::System);
    }

    ~LanguageController() {
        if (installed_) app_.removeTranslator(&translator_);
    }

    [[nodiscard]] Language language() const { return language_; }
    [[nodiscard]] bool germanActive() const { return installed_; }
    void setChangedHandler(std::function<void()> handler) { onChanged_ = std::move(handler); }

    bool apply(Language language) {
        language_ = language;
        if (installed_) {
            app_.removeTranslator(&translator_);
            installed_ = false;
        }
        const bool wantGerman = language == Language::German ||
            (language == Language::System && QLocale::system().language() == QLocale::German);
        bool ok = true;
        if (wantGerman) {
            if (loadGermanTranslation(translator_, executableDirectory_)) {
                app_.installTranslator(&translator_);
                installed_ = true;
            } else {
                ok = false;
            }
        }
        settings_.setValue("appearance/language_v1",
            language == Language::German ? "de" : language == Language::English ? "en" : "system");
        if (onChanged_) onChanged_();
        return ok;
    }

private:
    QCoreApplication& app_;
    QSettings& settings_;
    QString executableDirectory_;
    QTranslator translator_;
    Language language_ = Language::System;
    bool installed_ = false;
    std::function<void()> onChanged_;
};
}
