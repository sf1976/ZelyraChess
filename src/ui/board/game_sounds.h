#pragma once

namespace zelyrachess::ui {

enum class GameSound { Move, Check, Checkmate };

} // namespace zelyrachess::ui

#ifdef ZELYRACHESS_GAME_AUDIO
#include <QSoundEffect>
#include <array>

namespace zelyrachess::ui {

class GameSounds final {
public:
    GameSounds() {
        effects_[0].setSource(QUrl(QStringLiteral("qrc:/zelyrachess/sounds/move.wav")));
        effects_[1].setSource(QUrl(QStringLiteral("qrc:/zelyrachess/sounds/check.wav")));
        effects_[2].setSource(QUrl(QStringLiteral("qrc:/zelyrachess/sounds/checkmate.wav")));
        for (auto& effect : effects_) effect.setVolume(0.35f);
    }

    void play(GameSound sound) {
        auto& next = effects_[static_cast<std::size_t>(sound)];
        if (!next.isLoaded()) return;
        if (playing_) playing_->stop();
        playing_ = &next;
        playing_->play();
    }

private:
    std::array<QSoundEffect, 3> effects_;
    QSoundEffect* playing_ = nullptr;
};

} // namespace zelyrachess::ui
#endif
