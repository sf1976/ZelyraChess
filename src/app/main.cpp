#include "runtime_paths.h"
#include "ui/board/game_window.h"
#include "ui/i18n/language_controller.h"
#include "ui/themes/appearance_dialog.h"
#include <QActionGroup>
#include <QSettings>
#include <iostream>
#include <memory>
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

#ifdef ZELYRACHESS_GAME_AUDIO
    std::unique_ptr<zelyrachess::ui::GameSounds> sounds;
    const auto applySounds = [&] {
        const auto options = zelyrachess::ui::readGameSoundSettings(settings);
        if (!options.enabled) {
            window.setGameSoundHandler({});
            sounds.reset();
            return;
        }
        if (!sounds) {
            sounds = std::make_unique<zelyrachess::ui::GameSounds>();
            window.setGameSoundHandler([&sounds](auto sound) { sounds->play(sound); });
        }
        sounds->setVolume(options.volume);
    };
    applySounds();
#else
    const auto applySounds = [] {};
#endif
    auto* file = window.fileMenu();
    auto* appearance = new QAction(QObject::tr("Settings…"), &window);
    file->insertAction(window.exitAction(), appearance);
    QObject::connect(appearance, &QAction::triggered, &window, [&] {
        zelyrachess::ui::AppearanceDialog::SoundPreview previewSound;
#ifdef ZELYRACHESS_GAME_AUDIO
        std::unique_ptr<zelyrachess::ui::GameSounds> preview;
        previewSound = [&preview](auto sound, int volume) {
            if (!preview) preview = std::make_unique<zelyrachess::ui::GameSounds>();
            preview->setVolume(volume);
            preview->play(sound);
        };
#endif
        zelyrachess::ui::AppearanceDialog dialog(settings, theme, &window, std::move(previewSound));
        if (dialog.exec() == QDialog::Accepted) {
            window.reloadBoardAppearance();
            applySounds();
        }
    });
    appearance->setObjectName(QStringLiteral("actionAppearanceSettings"));

    auto* languageMenu = new QMenu(QObject::tr("Language"), file);
    file->insertMenu(window.exitAction(), languageMenu);
    file->insertSeparator(window.exitAction());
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
        appearance->setText(QObject::tr("Settings…"));
        languageMenu->setTitle(QObject::tr("Language"));
        langSystem->setText(QObject::tr("System"));
    });

    window.board()->refresh();
    if (!window.restoredGeometry()) window.resize(1440, 900);
    window.show();
    window.checkRecovery();
    return app.exec();
}
