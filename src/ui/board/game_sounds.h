#pragma once

#include <QSettings>
#include <algorithm>
#include <string_view>

namespace zelyrachess::ui {

enum class GameSound { Move, Capture, Check, Checkmate };

struct GameSoundSettings {
    bool enabled = false;
    int volume = 35;
};

inline GameSoundSettings readGameSoundSettings(const QSettings& settings) {
    GameSoundSettings options;
    options.enabled = settings.value(QStringLiteral("game/sounds_v1"), options.enabled).toBool();
    bool valid = false;
    const int volume = settings.value(QStringLiteral("game/sound_volume_v1"), options.volume).toInt(&valid);
    if (valid) options.volume = std::clamp(volume, 0, 100);
    return options;
}

inline void writeGameSoundSettings(QSettings& settings, GameSoundSettings options) {
    settings.setValue(QStringLiteral("game/sounds_v1"), options.enabled);
    settings.setValue(QStringLiteral("game/sound_volume_v1"), std::clamp(options.volume, 0, 100));
}

inline GameSound gameSoundForMove(std::string_view san) {
    if (san.ends_with('#')) return GameSound::Checkmate;
    if (san.ends_with('+')) return GameSound::Check;
    if (san.contains('x')) return GameSound::Capture;
    return GameSound::Move;
}

} // namespace zelyrachess::ui

#ifdef ZELYRACHESS_GAME_AUDIO
#include <QSoundEffect>
#include <array>
#include <optional>

namespace zelyrachess::ui {

class GameSounds final {
public:
    GameSounds() {
        const std::array sources{QStringLiteral("move.wav"), QStringLiteral("capture.wav"),
                                 QStringLiteral("check.wav"), QStringLiteral("checkmate.wav")};
        for (std::size_t index = 0; index < effects_.size(); ++index) {
            auto& effect = effects_[index];
            QObject::connect(&effect, &QSoundEffect::statusChanged, &effect, [this, index] {
                if (!pending_ || static_cast<std::size_t>(*pending_) != index) return;
                if (effects_[index].status() == QSoundEffect::Ready) play(*pending_);
                else if (effects_[index].status() == QSoundEffect::Error) pending_.reset();
            });
            effect.setSource(QUrl(QStringLiteral("qrc:/zelyrachess/sounds/") + sources[index]));
        }
    }

    void setVolume(int volume) {
        const float level = static_cast<float>(std::clamp(volume, 0, 100)) / 100.0f;
        for (auto& effect : effects_) effect.setVolume(level);
    }

    void play(GameSound sound) {
        pending_.reset();
        if (playing_) playing_->stop();
        auto& next = effects_[static_cast<std::size_t>(sound)];
        if (next.status() == QSoundEffect::Loading) {
            pending_ = sound;
            return;
        }
        if (!next.isLoaded()) return;
        playing_ = &next;
        playing_->play();
    }

private:
    std::optional<GameSound> pending_;
    QSoundEffect* playing_ = nullptr;
    std::array<QSoundEffect, 4> effects_;
};

} // namespace zelyrachess::ui
#endif
