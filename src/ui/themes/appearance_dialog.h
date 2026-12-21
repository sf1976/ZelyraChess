#pragma once

#include "ui/board/board.h"
#include "ui/board/game_sounds.h"
#include "ui/themes/theme_controller.h"
#include "ui/widgets/dialog_window.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <functional>

namespace zelyrachess::ui {

class AppearanceDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(AppearanceDialog)

public:
    using SoundPreview = std::function<void(GameSound, int)>;
    using SoundProfilePreview = std::function<void(GameSound, const GameSoundSettings&)>;
    using MusicPreview = std::function<void(bool play, const GameSoundSettings&)>;

    AppearanceDialog(QSettings& settings, ThemeController& theme, QWidget* parent = nullptr,
                     SoundPreview previewSound = {},
                     SoundProfilePreview previewProfileSound = {},
                     MusicPreview previewMusic = {})
        : QDialog(parent), settings_(settings), theme_(theme), previewMusic_(std::move(previewMusic)) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("appearanceSettings"));
        setWindowTitle(tr("Settings"));
        resize(860, 620);
        for (const auto profile : boardProfiles)
            profiles_[static_cast<unsigned>(profile)] = readBoardAppearance(&settings_, profile);

        auto* layout = new QVBoxLayout(this);
        auto* tabs = new QTabWidget(this);
        layout->addWidget(tabs, 1);

        // --- Tab 1: Appearance & Board ---
        auto* boardTab = new QWidget(tabs);
        auto* boardTabLayout = new QVBoxLayout(boardTab);
        auto* general = new QFormLayout;
        themeChoice_ = new QComboBox(boardTab);
        themeChoice_->setObjectName(QStringLiteral("applicationThemeChoice"));
        themeChoice_->addItems({tr("System"), tr("Light"), tr("Dark")});
        themeChoice_->setCurrentIndex(static_cast<int>(theme_.theme()));
        general->addRow(tr("Application theme"), themeChoice_);

        guiLightAccent_ = theme_.lightAccent();
        guiDarkAccent_ = theme_.darkAccent();
        auto* guiColorRow = new QHBoxLayout;
        guiLightAccentBtn_ = new QPushButton(boardTab);
        guiLightAccentBtn_->setObjectName(QStringLiteral("guiLightAccentColor"));
        guiDarkAccentBtn_ = new QPushButton(boardTab);
        guiDarkAccentBtn_->setObjectName(QStringLiteral("guiDarkAccentColor"));
        auto* resetGuiColorsBtn = new QPushButton(tr("Restore GUI defaults"), boardTab);
        resetGuiColorsBtn->setObjectName(QStringLiteral("resetGuiAccentColors"));
        guiColorRow->addWidget(new QLabel(tr("Light:"), boardTab));
        guiColorRow->addWidget(guiLightAccentBtn_);
        guiColorRow->addWidget(new QLabel(tr("Dark:"), boardTab));
        guiColorRow->addWidget(guiDarkAccentBtn_);
        guiColorRow->addWidget(resetGuiColorsBtn);
        guiColorRow->addStretch();
        general->addRow(tr("GUI accent color"), guiColorRow);

        connect(guiLightAccentBtn_, &QPushButton::clicked, this, [this] {
            const QColor chosen = QColorDialog::getColor(guiLightAccent_, this, tr("GUI accent color (Light mode)"));
            if (chosen.isValid()) {
                guiLightAccent_ = chosen;
                showColor(*guiLightAccentBtn_, guiLightAccent_);
            }
        });
        connect(guiDarkAccentBtn_, &QPushButton::clicked, this, [this] {
            const QColor chosen = QColorDialog::getColor(guiDarkAccent_, this, tr("GUI accent color (Dark mode)"));
            if (chosen.isValid()) {
                guiDarkAccent_ = chosen;
                showColor(*guiDarkAccentBtn_, guiDarkAccent_);
            }
        });
        connect(resetGuiColorsBtn, &QPushButton::clicked, this, [this] {
            guiLightAccent_ = ThemeController::defaultLightAccent();
            guiDarkAccent_ = ThemeController::defaultDarkAccent();
            showColor(*guiLightAccentBtn_, guiLightAccent_);
            showColor(*guiDarkAccentBtn_, guiDarkAccent_);
        });
        showColor(*guiLightAccentBtn_, guiLightAccent_);
        showColor(*guiDarkAccentBtn_, guiDarkAccent_);

        boardTabLayout->addLayout(general);

        auto* content = new QHBoxLayout;
        auto* fields = new QFormLayout;
        profileChoice_ = new QComboBox(boardTab);
        profileChoice_->setObjectName(QStringLiteral("boardProfileChoice"));
        profileChoice_->addItems({tr("Main game"), tr("Dual view"), tr("Training studio"),
                                  tr("Opening advisor"), tr("Position editor")});
        fields->addRow(tr("Board"), profileChoice_);

        pieces_ = new QComboBox(boardTab);
        pieces_->setObjectName(QStringLiteral("boardPieceSetChoice"));
        pieces_->addItem(QStringLiteral("ZelyraChess"), static_cast<int>(PieceSet::ZelyraChess));
        pieces_->addItem(QStringLiteral("Cburnett"), static_cast<int>(PieceSet::Burnett));
        pieces_->addItem(QStringLiteral("Merida"), static_cast<int>(PieceSet::Merida));
        fields->addRow(tr("Piece set"), pieces_);

        light_ = new QPushButton(boardTab);
        dark_ = new QPushButton(boardTab);
        light_->setObjectName(QStringLiteral("lightSquareColor"));
        dark_->setObjectName(QStringLiteral("darkSquareColor"));
        light_->setAccessibleName(tr("Light squares"));
        dark_->setAccessibleName(tr("Dark squares"));
        fields->addRow(tr("Light squares"), light_);
        fields->addRow(tr("Dark squares"), dark_);
        auto* reset = new QPushButton(tr("Restore board defaults"), boardTab);
        reset->setObjectName(QStringLiteral("resetBoardAppearance"));
        fields->addRow(reset);
        content->addLayout(fields);

        preview_ = new Board(boardTab);
        preview_->setObjectName(QStringLiteral("appearanceBoardPreview"));
        preview_->setHumanInputAllowed(false);
        preview_->setFocusPolicy(Qt::NoFocus);
        content->addWidget(preview_, 1);
        boardTabLayout->addLayout(content, 1);
        tabs->addTab(boardTab, tr("Board & Theme"));

        // --- Tab 2: Sounds & Royalty-Free Background Music ---
        if (previewSound || previewProfileSound) {
            const auto options = readGameSoundSettings(settings_);
            auto* audioTab = new QWidget(tabs);
            auto* audioLayout = new QVBoxLayout(audioTab);

            auto* audio = new QGroupBox(tr("Game sounds"), audioTab);
            auto* soundForm = new QFormLayout(audio);

            sounds_ = new QCheckBox(tr("Enable game sounds"), audio);
            sounds_->setObjectName(QStringLiteral("gameSoundsChoice"));
            sounds_->setChecked(options.enabled);
            soundForm->addRow(sounds_);

            volume_ = new QSpinBox(audio);
            volume_->setObjectName(QStringLiteral("gameSoundVolume"));
            volume_->setRange(0, 100);
            volume_->setSuffix(tr(" %"));
            volume_->setValue(options.volume);
            soundForm->addRow(tr("Volume"), volume_);

            soundProfile_ = new QComboBox(audio);
            soundProfile_->setObjectName(QStringLiteral("gameSoundProfileChoice"));
            soundProfile_->addItem(tr("Classic Wood (Default)"), static_cast<int>(SoundProfile::ClassicWood));
            soundProfile_->addItem(tr("Tournament Crisp"), static_cast<int>(SoundProfile::TournamentCrisp));
            soundProfile_->addItem(tr("Soft E-Piano"), static_cast<int>(SoundProfile::SoftPiano));
            soundProfile_->addItem(tr("Custom WAV folder…"), static_cast<int>(SoundProfile::CustomFolder));
            soundProfile_->setCurrentIndex(soundProfile_->findData(static_cast<int>(options.profile)));
            soundForm->addRow(tr("Sound profile"), soundProfile_);

            auto* customDirRow = new QHBoxLayout;
            customSoundDir_ = new QLineEdit(options.customSoundDir, audio);
            customSoundDir_->setPlaceholderText(tr("Optional folder containing move.wav, capture.wav, castle.wav…"));
            auto* browseDirBtn = new QPushButton(tr("Browse…"), audio);
            customDirRow->addWidget(customSoundDir_, 1);
            customDirRow->addWidget(browseDirBtn);
            soundForm->addRow(tr("Custom folder"), customDirRow);
            connect(browseDirBtn, &QPushButton::clicked, this, [this] {
                const QString dir = QFileDialog::getExistingDirectory(this, tr("Select sound folder"), customSoundDir_->text());
                if (!dir.isEmpty()) {
                    customSoundDir_->setText(dir);
                    soundProfile_->setCurrentIndex(soundProfile_->findData(static_cast<int>(SoundProfile::CustomFolder)));
                }
            });

            // Individual event checkboxes
            auto* eventsGrid = new QGridLayout;
            auto makeEv = [&](const QString& label, bool checked, int row, int col) {
                auto* cb = new QCheckBox(label, audio);
                cb->setChecked(checked);
                eventsGrid->addWidget(cb, row, col);
                return cb;
            };
            evMove_ = makeEv(tr("Move"), options.playMove, 0, 0);
            evCapture_ = makeEv(tr("Capture"), options.playCapture, 0, 1);
            evCastle_ = makeEv(tr("Castling"), options.playCastle, 0, 2);
            evPromotion_ = makeEv(tr("Promotion"), options.playPromotion, 0, 3);
            evCheck_ = makeEv(tr("Check"), options.playCheck, 1, 0);
            evCheckmate_ = makeEv(tr("Checkmate"), options.playCheckmate, 1, 1);
            evDraw_ = makeEv(tr("Draw / Stalemate"), options.playDraw, 1, 2);
            evLowTime_ = makeEv(tr("Low time (< 30 s)"), options.playLowTime, 1, 3);
            evIllegal_ = makeEv(tr("Illegal / mistake"), options.playIllegal, 2, 0);
            evGameStart_ = makeEv(tr("Game start"), options.playGameStart, 2, 1);
            soundForm->addRow(tr("Active events"), eventsGrid);

            auto* previewRow = new QHBoxLayout;
            auto* sound = new QComboBox(audio);
            sound->setObjectName(QStringLiteral("gameSoundPreviewChoice"));
            sound->addItem(tr("Move"), static_cast<int>(GameSound::Move));
            sound->addItem(tr("Capture"), static_cast<int>(GameSound::Capture));
            sound->addItem(tr("Castling"), static_cast<int>(GameSound::Castle));
            sound->addItem(tr("Promotion"), static_cast<int>(GameSound::Promotion));
            sound->addItem(tr("Check"), static_cast<int>(GameSound::Check));
            sound->addItem(tr("Checkmate"), static_cast<int>(GameSound::Checkmate));
            sound->addItem(tr("Draw / Stalemate"), static_cast<int>(GameSound::Draw));
            sound->addItem(tr("Low time (< 30 s)"), static_cast<int>(GameSound::LowTime));
            sound->addItem(tr("Illegal / mistake"), static_cast<int>(GameSound::Illegal));
            sound->addItem(tr("Game start"), static_cast<int>(GameSound::GameStart));
            auto* play = new QPushButton(tr("Play preview"), audio);
            play->setObjectName(QStringLiteral("gameSoundPreviewButton"));
            previewRow->addWidget(sound);
            previewRow->addWidget(play);
            previewRow->addStretch();
            auto* previewLabel = new QLabel(tr("Sound"), audio);
            previewLabel->setBuddy(sound);
            soundForm->addRow(previewLabel, previewRow);
            connect(play, &QPushButton::clicked, this, [this, sound, previewSound = std::move(previewSound),
                                                          previewProfileSound = std::move(previewProfileSound)] {
                const auto s = static_cast<GameSound>(sound->currentData().toInt());
                if (previewProfileSound) {
                    previewProfileSound(s, collectSoundSettings());
                } else if (previewSound) {
                    previewSound(s, volume_->value());
                }
            });
            audioLayout->addWidget(audio);

            // Royalty-free (GEMA-free) optional background music
            auto* musicBox = new QGroupBox(tr("Background music (optional, royalty-free / GEMA-free)"), audioTab);
            auto* musicForm = new QFormLayout(musicBox);

            musicEnabled_ = new QCheckBox(tr("Enable calm background music"), musicBox);
            musicEnabled_->setObjectName(QStringLiteral("backgroundMusicChoice"));
            musicEnabled_->setChecked(options.musicEnabled);
            musicForm->addRow(musicEnabled_);

            musicVolume_ = new QSpinBox(musicBox);
            musicVolume_->setObjectName(QStringLiteral("backgroundMusicVolume"));
            musicVolume_->setRange(0, 100);
            musicVolume_->setSuffix(tr(" %"));
            musicVolume_->setValue(options.musicVolume);
            musicForm->addRow(tr("Music volume"), musicVolume_);

            musicTrack_ = new QComboBox(musicBox);
            musicTrack_->setObjectName(QStringLiteral("backgroundMusicTrackChoice"));
            musicTrack_->addItem(tr("Calm Chess Piano (GEMA-free, built-in)"), static_cast<int>(MusicTrack::AmbientPiano));
            musicTrack_->addItem(tr("Warm Focus Library Pad (GEMA-free, built-in)"), static_cast<int>(MusicTrack::FocusLibrary));
            musicTrack_->addItem(tr("Custom local audio file…"), static_cast<int>(MusicTrack::CustomFile));
            musicTrack_->setCurrentIndex(musicTrack_->findData(static_cast<int>(options.musicTrack)));
            musicForm->addRow(tr("Atmosphere"), musicTrack_);

            auto* musicFileRow = new QHBoxLayout;
            customMusicFile_ = new QLineEdit(options.customMusicFile, musicBox);
            customMusicFile_->setPlaceholderText(tr("Optional .wav / .ogg / .mp3 file"));
            auto* browseMusicBtn = new QPushButton(tr("Choose file…"), musicBox);
            musicFileRow->addWidget(customMusicFile_, 1);
            musicFileRow->addWidget(browseMusicBtn);
            musicForm->addRow(tr("Custom file"), musicFileRow);
            connect(browseMusicBtn, &QPushButton::clicked, this, [this] {
                const QString file = QFileDialog::getOpenFileName(
                    this, tr("Select background music file"), customMusicFile_->text(),
                    tr("Audio files (*.wav *.ogg *.mp3 *.flac);;All files (*)"));
                if (!file.isEmpty()) {
                    customMusicFile_->setText(file);
                    musicTrack_->setCurrentIndex(musicTrack_->findData(static_cast<int>(MusicTrack::CustomFile)));
                }
            });

            if (previewMusic_) {
                auto* musicPreviewRow = new QHBoxLayout;
                auto* playMusicBtn = new QPushButton(tr("Preview music"), musicBox);
                auto* stopMusicBtn = new QPushButton(tr("Stop preview"), musicBox);
                musicPreviewRow->addWidget(playMusicBtn);
                musicPreviewRow->addWidget(stopMusicBtn);
                musicPreviewRow->addStretch();
                musicForm->addRow(QString(), musicPreviewRow);
                connect(playMusicBtn, &QPushButton::clicked, this, [this] {
                    auto cfg = collectSoundSettings();
                    cfg.musicEnabled = true;
                    previewMusic_(true, cfg);
                });
                connect(stopMusicBtn, &QPushButton::clicked, this, [this] {
                    previewMusic_(false, collectSoundSettings());
                });
            }

            audioLayout->addWidget(musicBox);
            audioLayout->addStretch();
            tabs->addTab(audioTab, tr("Sounds & Music"));
        }

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::rejected, this, [this] {
            if (previewMusic_) previewMusic_(false, readGameSoundSettings(settings_));
            reject();
        });
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            for (const auto profile : boardProfiles) {
                const auto& appearance = profiles_[static_cast<unsigned>(profile)];
                if (appearance != readBoardAppearance(&settings_, profile))
                    writeBoardAppearance(settings_, profile, appearance);
            }
            const auto selectedTheme = static_cast<ThemeController::Theme>(themeChoice_->currentIndex());
            if (guiLightAccent_ != theme_.lightAccent() || guiDarkAccent_ != theme_.darkAccent()) {
                if (guiLightAccent_ == ThemeController::defaultLightAccent() &&
                    guiDarkAccent_ == ThemeController::defaultDarkAccent()) {
                    theme_.resetAccentColors();
                } else {
                    theme_.setAccentColors(guiLightAccent_, guiDarkAccent_);
                }
            }
            if (selectedTheme != theme_.theme()) theme_.apply(selectedTheme);
            if (sounds_) writeGameSoundSettings(settings_, collectSoundSettings());
            accept();
        });
        connect(profileChoice_, &QComboBox::currentIndexChanged, this, [this] { updatePreview(); });
        connect(pieces_, &QComboBox::currentIndexChanged, this, [this] {
            current().pieces = static_cast<PieceSet>(pieces_->currentData().toInt());
            updatePreview();
        });
        connect(light_, &QPushButton::clicked, this, [this] {
            chooseColor(current().light, current().lightSquare(), tr("Light squares"));
        });
        connect(dark_, &QPushButton::clicked, this, [this] {
            chooseColor(current().dark, current().darkSquare(), tr("Dark squares"));
        });
        connect(reset, &QPushButton::clicked, this, [this] {
            current() = {};
            updatePreview();
        });
        updatePreview();
    }

private:
    GameSoundSettings collectSoundSettings() const {
        GameSoundSettings cfg = readGameSoundSettings(settings_);
        if (sounds_) cfg.enabled = sounds_->isChecked();
        if (volume_) cfg.volume = volume_->value();
        if (soundProfile_) cfg.profile = static_cast<SoundProfile>(soundProfile_->currentData().toInt());
        if (customSoundDir_) cfg.customSoundDir = customSoundDir_->text().trimmed();
        if (evMove_) cfg.playMove = evMove_->isChecked();
        if (evCapture_) cfg.playCapture = evCapture_->isChecked();
        if (evCastle_) cfg.playCastle = evCastle_->isChecked();
        if (evPromotion_) cfg.playPromotion = evPromotion_->isChecked();
        if (evCheck_) cfg.playCheck = evCheck_->isChecked();
        if (evCheckmate_) cfg.playCheckmate = evCheckmate_->isChecked();
        if (evDraw_) cfg.playDraw = evDraw_->isChecked();
        if (evLowTime_) cfg.playLowTime = evLowTime_->isChecked();
        if (evIllegal_) cfg.playIllegal = evIllegal_->isChecked();
        if (evGameStart_) cfg.playGameStart = evGameStart_->isChecked();
        if (musicEnabled_) cfg.musicEnabled = musicEnabled_->isChecked();
        if (musicVolume_) cfg.musicVolume = musicVolume_->value();
        if (musicTrack_) cfg.musicTrack = static_cast<MusicTrack>(musicTrack_->currentData().toInt());
        if (customMusicFile_) cfg.customMusicFile = customMusicFile_->text().trimmed();
        return cfg;
    }

    BoardAppearance& current() { return profiles_[static_cast<unsigned>(profileChoice_->currentIndex())]; }

    void chooseColor(QColor& color, const QColor& initial, const QString& title) {
        const QColor chosen = QColorDialog::getColor(initial, this, title);
        if (!chosen.isValid()) return;
        color = chosen;
        updatePreview();
    }

    static void showColor(QPushButton& button, const QColor& color) {
        button.setText(color.name().toUpper());
        const QColor ink = color.lightness() > 137 ? Qt::black : Qt::white;
        button.setStyleSheet(QStringLiteral("QPushButton { background: %1; color: %2; }")
                             .arg(color.name(), ink.name()));
    }

    void updatePreview() {
        const auto& appearance = current();
        const QSignalBlocker blocker(pieces_);
        pieces_->setCurrentIndex(pieces_->findData(static_cast<int>(appearance.pieces)));
        showColor(*light_, appearance.lightSquare());
        showColor(*dark_, appearance.darkSquare());
        preview_->setBoardAppearance(appearance);
    }

    QSettings& settings_;
    ThemeController& theme_;
    MusicPreview previewMusic_;
    std::array<BoardAppearance, boardProfiles.size()> profiles_;
    QComboBox *themeChoice_{}, *profileChoice_{}, *pieces_{};
    QCheckBox *sounds_{}, *musicEnabled_{};
    QCheckBox *evMove_{}, *evCapture_{}, *evCastle_{}, *evPromotion_{}, *evCheck_{},
              *evCheckmate_{}, *evDraw_{}, *evLowTime_{}, *evIllegal_{}, *evGameStart_{};
    QComboBox *soundProfile_{}, *musicTrack_{};
    QLineEdit *customSoundDir_{}, *customMusicFile_{};
    QSpinBox *volume_{}, *musicVolume_{};
    QPushButton *light_{}, *dark_{};
    QPushButton *guiLightAccentBtn_{}, *guiDarkAccentBtn_{};
    QColor guiLightAccent_, guiDarkAccent_;
    Board* preview_{};
};

} // namespace zelyrachess::ui
