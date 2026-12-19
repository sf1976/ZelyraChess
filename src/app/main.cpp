#include "runtime_paths.h"
#include "ui/board/game_window.h"
#include "ui/i18n/language_controller.h"
#include "ui/themes/theme_controller.h"
#include <QActionGroup>
#include <QSettings>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc == 2 && (std::string_view(argv[1]) == "--version" || std::string_view(argv[1]) == "-v")) {
        std::cout << "ZelyraChess " << ZELYRACHESS_VERSION << '\n';
        return 0;
    }
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("ZelyraChess");
    QCoreApplication::setApplicationVersion(QStringLiteral(ZELYRACHESS_VERSION));
    QSettings settings("ZelyraChess", "ZelyraChess");
    ThemeController theme(app, settings);
    zelyrachess::ui::LanguageController language(app, settings, QCoreApplication::applicationDirPath());

    GameWindow window(&settings, zelyrachess::ui::SessionStore::defaultRecoveryPath());
    window.setWindowTitle(QObject::tr("ZelyraChess"));

    auto* view = window.viewMenu();
    auto* themeMenu = view->addMenu(QObject::tr("Application theme"));
    auto* themes = new QActionGroup(&window); themes->setExclusive(true);
    auto addTheme = [&](const QString& name, ThemeController::Theme choice) {
        auto* action = themeMenu->addAction(name);
        action->setCheckable(true);
        themes->addAction(action);
        action->setChecked(theme.theme() == choice);
        QObject::connect(action, &QAction::triggered, &window, [&theme, choice] { theme.apply(choice); });
        return action;
    };
    auto* themeSystem = addTheme(QObject::tr("System"), ThemeController::Theme::System);
    auto* themeLight = addTheme(QObject::tr("Light"), ThemeController::Theme::Light);
    auto* themeDark = addTheme(QObject::tr("Dark"), ThemeController::Theme::Dark);

    auto* languageMenu = view->addMenu(QObject::tr("Language"));
    auto* languages = new QActionGroup(&window); languages->setExclusive(true);
    auto addLanguage = [&](const QString& name, zelyrachess::ui::LanguageController::Language choice) {
        auto* action = languageMenu->addAction(name);
        action->setCheckable(true);
        languages->addAction(action);
        action->setChecked(language.language() == choice);
        QObject::connect(action, &QAction::triggered, &window, [&language, choice] { language.apply(choice); });
        return action;
    };
    auto* langSystem = addLanguage(QObject::tr("System"), zelyrachess::ui::LanguageController::Language::System);
    addLanguage(QStringLiteral("English"), zelyrachess::ui::LanguageController::Language::English);
    addLanguage(QStringLiteral("Deutsch"), zelyrachess::ui::LanguageController::Language::German);

    language.setChangedHandler([&] {
        window.retranslateUi();
        themeMenu->setTitle(QObject::tr("Application theme"));
        themeSystem->setText(QObject::tr("System"));
        themeLight->setText(QObject::tr("Light"));
        themeDark->setText(QObject::tr("Dark"));
        languageMenu->setTitle(QObject::tr("Language"));
        langSystem->setText(QObject::tr("System"));
    });

    window.board()->refresh();
    if (!window.restoredGeometry()) window.resize(1440, 900);
    window.show();
    window.checkRecovery();
    return app.exec();
}
