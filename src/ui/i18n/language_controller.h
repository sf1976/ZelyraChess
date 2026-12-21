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
    enum class Language { System, English, German, French, Spanish };

    explicit LanguageController(QCoreApplication& app, QSettings& settings, QString executableDirectory)
        : app_(app), settings_(settings), executableDirectory_(std::move(executableDirectory)),
          previousLocale_(QLocale()) {
        const auto saved = settings_.value("appearance/language_v1", "system").toString();
        apply(saved == "de" ? Language::German
            : saved == "fr" ? Language::French
            : saved == "es" ? Language::Spanish
            : saved == "en" ? Language::English
            : Language::System);
    }

    ~LanguageController() {
        if (installed_) app_.removeTranslator(&translator_);
        QLocale::setDefault(previousLocale_);
    }

    [[nodiscard]] Language language() const { return language_; }
    [[nodiscard]] bool germanActive() const { return installed_ && activeCode_ == QStringLiteral("de"); }
    [[nodiscard]] QString activeLanguageCode() const { return activeCode_; }
    void setChangedHandler(std::function<void()> handler) { onChanged_ = std::move(handler); }

    bool apply(Language language) {
        language_ = language;
        if (installed_) {
            app_.removeTranslator(&translator_);
            installed_ = false;
        }
        activeCode_ = QStringLiteral("en");

        QString wantedCode;
        QLocale presentationLocale(QLocale::English, QLocale::UnitedStates);
        if (language == Language::System) {
            presentationLocale = QLocale::system();
            switch (presentationLocale.language()) {
            case QLocale::German: wantedCode = QStringLiteral("de"); break;
            case QLocale::French: wantedCode = QStringLiteral("fr"); break;
            case QLocale::Spanish: wantedCode = QStringLiteral("es"); break;
            default: break;
            }
        } else if (language == Language::German) {
            wantedCode = QStringLiteral("de");
            presentationLocale = QLocale(QLocale::German, QLocale::Germany);
        } else if (language == Language::French) {
            wantedCode = QStringLiteral("fr");
            presentationLocale = QLocale(QLocale::French, QLocale::France);
        } else if (language == Language::Spanish) {
            wantedCode = QStringLiteral("es");
            presentationLocale = QLocale(QLocale::Spanish, QLocale::Spain);
        }

        bool ok = true;
        if (!wantedCode.isEmpty()) {
            if (loadTranslation(translator_, executableDirectory_, wantedCode)) {
                app_.installTranslator(&translator_);
                installed_ = true;
                activeCode_ = wantedCode;
            } else {
                ok = false;
            }
        }
        // Keep number and date formatting in step with the selected interface language.
        QLocale::setDefault(ok ? presentationLocale : QLocale(QLocale::English, QLocale::UnitedStates));
        const QString persisted = language == Language::German ? QStringLiteral("de")
            : language == Language::French ? QStringLiteral("fr")
            : language == Language::Spanish ? QStringLiteral("es")
            : language == Language::English ? QStringLiteral("en")
            : QStringLiteral("system");
        settings_.setValue("appearance/language_v1", persisted);
        if (onChanged_) onChanged_();
        return ok;
    }

private:
    QCoreApplication& app_;
    QSettings& settings_;
    QString executableDirectory_;
    QLocale previousLocale_;
    QTranslator translator_;
    Language language_ = Language::System;
    QString activeCode_ = QStringLiteral("en");
    bool installed_ = false;
    std::function<void()> onChanged_;
};
}
