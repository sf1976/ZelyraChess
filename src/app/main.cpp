#include "runtime_paths.h"
#include "ui/board/game_window.h"
#include "ui/i18n/language_controller.h"
#include "ui/themes/appearance_dialog.h"
#include <QActionGroup>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QSettings>
#include <iostream>
#include <memory>
#include <string_view>

namespace {
QIcon buildApplicationIcon() {
    QIcon icon;
    for (const int size : {16, 24, 32, 48, 64, 128, 256, 512}) {
        const auto path = QStringLiteral(":/zelyrachess/icons/hicolor/%1x%1/apps/zelyrachess.png").arg(size);
        if (QFileInfo::exists(path)) {
            icon.addFile(path, QSize(size, size));
        }
    }
    if (icon.isNull()) {
        icon = QIcon(QStringLiteral(":/zelyrachess/icons/zelyrachess.svg"));
    }
    return icon;
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && (std::string_view(argv[1]) == "--version" || std::string_view(argv[1]) == "-v")) {
        std::cout << "ZelyraChess " << ZELYRACHESS_VERSION << '\n';
        return 0;
    }
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("ZelyraChess");
    QCoreApplication::setApplicationVersion(QStringLiteral(ZELYRACHESS_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("zelyrachess"));
    const QIcon appIcon = buildApplicationIcon();
    app.setWindowIcon(appIcon);
    QSettings settings("ZelyraChess", "ZelyraChess");
    ThemeController theme(app, settings);
    zelyrachess::ui::LanguageController language(app, settings, QCoreApplication::applicationDirPath());

    GameWindow window(&settings, zelyrachess::ui::SessionStore::defaultRecoveryPath());
    window.setWindowTitle(QObject::tr("ZelyraChess"));
    window.setWindowIcon(appIcon);

#ifdef ZELYRACHESS_GAME_AUDIO
    std::unique_ptr<zelyrachess::ui::GameSounds> sounds;
    std::unique_ptr<zelyrachess::ui::AmbientMusicPlayer> ambientMusic;
    const auto applySounds = [&] {
        const auto options = zelyrachess::ui::readGameSoundSettings(settings);
        if (!options.enabled) {
            window.setGameSoundHandler({});
            sounds.reset();
        } else {
            if (!sounds) {
                sounds = std::make_unique<zelyrachess::ui::GameSounds>();
                window.setGameSoundHandler([&sounds](auto sound) { sounds->play(sound); });
            }
            sounds->applySettings(options);
        }
        if (options.musicEnabled) {
            if (!ambientMusic) ambientMusic = std::make_unique<zelyrachess::ui::AmbientMusicPlayer>();
            ambientMusic->applySettings(options);
        } else if (ambientMusic) {
            ambientMusic->stop();
        }
    };
    applySounds();
#else
    const auto applySounds = [] {};
#endif
    auto* viewMenu = window.viewMenu();
    auto* appThemeMenu = new QMenu(QObject::tr("Design (Light / Dark)"), viewMenu);
    appThemeMenu->setObjectName(QStringLiteral("menuApplicationTheme"));
    auto* appThemes = new QActionGroup(&window);
    appThemes->setExclusive(true);
    auto addAppTheme = [&](const QString& label, const QString& objName, ThemeController::Theme choice) {
        auto* action = appThemeMenu->addAction(label);
        action->setObjectName(objName);
        action->setCheckable(true);
        appThemes->addAction(action);
        action->setChecked(theme.theme() == choice);
        QObject::connect(action, &QAction::triggered, &window, [&theme, choice] { theme.apply(choice); });
        return action;
    };
    auto* themeSystemAct = addAppTheme(QObject::tr("System"), QStringLiteral("actionThemeSystem"), ThemeController::Theme::System);
    auto* themeLightAct = addAppTheme(QObject::tr("Light"), QStringLiteral("actionThemeLight"), ThemeController::Theme::Light);
    auto* themeDarkAct = addAppTheme(QObject::tr("Dark"), QStringLiteral("actionThemeDark"), ThemeController::Theme::Dark);
    const auto syncThemeMenu = [&] {
        themeSystemAct->setChecked(theme.theme() == ThemeController::Theme::System);
        themeLightAct->setChecked(theme.theme() == ThemeController::Theme::Light);
        themeDarkAct->setChecked(theme.theme() == ThemeController::Theme::Dark);
    };
    if (viewMenu) {
        const auto existingActions = viewMenu->actions();
        QAction* insertBefore = existingActions.isEmpty() ? nullptr : existingActions.first();
        viewMenu->insertMenu(insertBefore, appThemeMenu);
        viewMenu->insertSeparator(insertBefore);
    }

    auto* file = window.fileMenu();
    auto* appearance = new QAction(QObject::tr("Settings…"), &window);
    file->insertAction(window.exitAction(), appearance);
    QObject::connect(appearance, &QAction::triggered, &window, [&] {
        zelyrachess::ui::AppearanceDialog::SoundPreview previewSound;
        zelyrachess::ui::AppearanceDialog::SoundProfilePreview previewProfileSound;
        zelyrachess::ui::AppearanceDialog::MusicPreview previewMusic;
#ifdef ZELYRACHESS_GAME_AUDIO
        std::unique_ptr<zelyrachess::ui::GameSounds> preview;
        previewSound = [&preview](auto sound, int volume) {
            if (!preview) preview = std::make_unique<zelyrachess::ui::GameSounds>();
            preview->setVolume(volume);
            preview->play(sound, true);
        };
        previewProfileSound = [&preview](auto sound, const zelyrachess::ui::GameSoundSettings& cfg) {
            if (!preview) preview = std::make_unique<zelyrachess::ui::GameSounds>();
            preview->applySettings(cfg);
            preview->play(sound, true);
        };
        previewMusic = [&ambientMusic](bool play, const zelyrachess::ui::GameSoundSettings& cfg) {
            if (!ambientMusic) ambientMusic = std::make_unique<zelyrachess::ui::AmbientMusicPlayer>();
            if (play) ambientMusic->startTrack(cfg.musicTrack, cfg.customMusicFile, cfg.musicVolume);
            else ambientMusic->stop();
        };
#endif
        zelyrachess::ui::AppearanceDialog dialog(settings, theme, &window,
            std::move(previewSound), std::move(previewProfileSound), std::move(previewMusic));
        if (dialog.exec() == QDialog::Accepted) {
            window.reloadBoardAppearance();
            syncThemeMenu();
            applySounds();
        } else {
            syncThemeMenu();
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
    addLanguage(QStringLiteral("Français"), zelyrachess::ui::LanguageController::Language::French);
    addLanguage(QStringLiteral("Español"), zelyrachess::ui::LanguageController::Language::Spanish);

    language.setChangedHandler([&] {
        window.retranslateUi();
        appearance->setText(QObject::tr("Settings…"));
        languageMenu->setTitle(QObject::tr("Language"));
        langSystem->setText(QObject::tr("System"));
        appThemeMenu->setTitle(QObject::tr("Design (Light / Dark)"));
        themeSystemAct->setText(QObject::tr("System"));
        themeLightAct->setText(QObject::tr("Light"));
        themeDarkAct->setText(QObject::tr("Dark"));
    });

    window.board()->refresh();
    if (!window.restoredGeometry()) window.resize(1440, 900);
    window.show();
    window.checkRecovery();
    const auto args = QCoreApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        const auto& arg = args.at(i);
        if (arg.startsWith(QLatin1Char('-'))) continue;
        if (arg.endsWith(QStringLiteral(".pgn"), Qt::CaseInsensitive) && QFileInfo::exists(arg)) {
            window.openPgnFileFromPath(arg);
            break;
        }
    }
    return app.exec();
}
