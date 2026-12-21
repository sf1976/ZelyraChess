#pragma once

#include <QSettings>
#include <QString>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <vector>

namespace zelyrachess::ui {

enum class GameSound {
    Move = 0,
    Capture,
    Check,
    Checkmate,
    Castle,
    Promotion,
    Draw,
    LowTime,
    Illegal,
    GameStart,
    Count
};

enum class SoundProfile {
    ClassicWood = 0,
    TournamentCrisp = 1,
    SoftPiano = 2,
    CustomFolder = 3
};

enum class MusicTrack {
    AmbientPiano = 0,
    FocusLibrary = 1,
    CustomFile = 2
};

struct GameSoundSettings {
    bool enabled = false;
    int volume = 35;
    SoundProfile profile = SoundProfile::ClassicWood;
    QString customSoundDir;

    bool playMove = true;
    bool playCapture = true;
    bool playCastle = true;
    bool playPromotion = true;
    bool playCheck = true;
    bool playCheckmate = true;
    bool playDraw = true;
    bool playLowTime = true;
    bool playIllegal = true;
    bool playGameStart = true;

    bool musicEnabled = false;
    int musicVolume = 25;
    MusicTrack musicTrack = MusicTrack::AmbientPiano;
    QString customMusicFile;

    [[nodiscard]] bool isEventEnabled(GameSound sound) const {
        switch (sound) {
        case GameSound::Move: return playMove;
        case GameSound::Capture: return playCapture;
        case GameSound::Castle: return playCastle;
        case GameSound::Promotion: return playPromotion;
        case GameSound::Check: return playCheck;
        case GameSound::Checkmate: return playCheckmate;
        case GameSound::Draw: return playDraw;
        case GameSound::LowTime: return playLowTime;
        case GameSound::Illegal: return playIllegal;
        case GameSound::GameStart: return playGameStart;
        case GameSound::Count: return false;
        }
        return true;
    }
};

inline GameSoundSettings readGameSoundSettings(const QSettings& settings) {
    GameSoundSettings o;
    o.enabled = settings.value(QStringLiteral("game/sounds_v1"), o.enabled).toBool();
    bool valid = false;
    const int volume = settings.value(QStringLiteral("game/sound_volume_v1"), o.volume).toInt(&valid);
    if (valid) o.volume = std::clamp(volume, 0, 100);

    const int prof = settings.value(QStringLiteral("game/sound_profile_v2"), 0).toInt();
    o.profile = (prof >= 0 && prof <= 3) ? static_cast<SoundProfile>(prof) : SoundProfile::ClassicWood;
    o.customSoundDir = settings.value(QStringLiteral("game/sound_custom_dir_v2")).toString();

    o.playMove = settings.value(QStringLiteral("game/sound_ev_move_v2"), true).toBool();
    o.playCapture = settings.value(QStringLiteral("game/sound_ev_capture_v2"), true).toBool();
    o.playCastle = settings.value(QStringLiteral("game/sound_ev_castle_v2"), true).toBool();
    o.playPromotion = settings.value(QStringLiteral("game/sound_ev_promotion_v2"), true).toBool();
    o.playCheck = settings.value(QStringLiteral("game/sound_ev_check_v2"), true).toBool();
    o.playCheckmate = settings.value(QStringLiteral("game/sound_ev_checkmate_v2"), true).toBool();
    o.playDraw = settings.value(QStringLiteral("game/sound_ev_draw_v2"), true).toBool();
    o.playLowTime = settings.value(QStringLiteral("game/sound_ev_lowtime_v2"), true).toBool();
    o.playIllegal = settings.value(QStringLiteral("game/sound_ev_illegal_v2"), true).toBool();
    o.playGameStart = settings.value(QStringLiteral("game/sound_ev_gamestart_v2"), true).toBool();

    o.musicEnabled = settings.value(QStringLiteral("game/music_enabled_v2"), false).toBool();
    o.musicVolume = std::clamp(settings.value(QStringLiteral("game/music_volume_v2"), 25).toInt(), 0, 100);
    const int trk = settings.value(QStringLiteral("game/music_track_v2"), 0).toInt();
    o.musicTrack = (trk >= 0 && trk <= 2) ? static_cast<MusicTrack>(trk) : MusicTrack::AmbientPiano;
    o.customMusicFile = settings.value(QStringLiteral("game/music_custom_file_v2")).toString();
    return o;
}

inline void writeGameSoundSettings(QSettings& settings, const GameSoundSettings& o) {
    settings.setValue(QStringLiteral("game/sounds_v1"), o.enabled);
    settings.setValue(QStringLiteral("game/sound_volume_v1"), std::clamp(o.volume, 0, 100));
    settings.setValue(QStringLiteral("game/sound_profile_v2"), static_cast<int>(o.profile));
    settings.setValue(QStringLiteral("game/sound_custom_dir_v2"), o.customSoundDir);

    settings.setValue(QStringLiteral("game/sound_ev_move_v2"), o.playMove);
    settings.setValue(QStringLiteral("game/sound_ev_capture_v2"), o.playCapture);
    settings.setValue(QStringLiteral("game/sound_ev_castle_v2"), o.playCastle);
    settings.setValue(QStringLiteral("game/sound_ev_promotion_v2"), o.playPromotion);
    settings.setValue(QStringLiteral("game/sound_ev_check_v2"), o.playCheck);
    settings.setValue(QStringLiteral("game/sound_ev_checkmate_v2"), o.playCheckmate);
    settings.setValue(QStringLiteral("game/sound_ev_draw_v2"), o.playDraw);
    settings.setValue(QStringLiteral("game/sound_ev_lowtime_v2"), o.playLowTime);
    settings.setValue(QStringLiteral("game/sound_ev_illegal_v2"), o.playIllegal);
    settings.setValue(QStringLiteral("game/sound_ev_gamestart_v2"), o.playGameStart);

    settings.setValue(QStringLiteral("game/music_enabled_v2"), o.musicEnabled);
    settings.setValue(QStringLiteral("game/music_volume_v2"), std::clamp(o.musicVolume, 0, 100));
    settings.setValue(QStringLiteral("game/music_track_v2"), static_cast<int>(o.musicTrack));
    settings.setValue(QStringLiteral("game/music_custom_file_v2"), o.customMusicFile);
}

inline GameSound gameSoundForMove(std::string_view san) {
    if (san.ends_with('#')) return GameSound::Checkmate;
    if (san.ends_with('+')) return GameSound::Check;
    if (san.contains('=')) return GameSound::Promotion;
    if (san.starts_with("O-O") || san.starts_with("0-0")) return GameSound::Castle;
    if (san.contains('x')) return GameSound::Capture;
    return GameSound::Move;
}

// High-quality 44.1 kHz 16-bit stereo PCM WAV synthesizer for realistic wood/tournament/piano chess sounds
// and royalty-free (GEMA-free, 100% original procedural) ambient chess background music.
namespace sound_synth {

inline constexpr int kSampleRate = 44100;
inline constexpr double kTwoPi = 6.28318530717958647692;

inline QByteArray encodeStereoWav(const std::vector<float>& left, const std::vector<float>& right) {
    const std::size_t frames = std::min(left.size(), right.size());
    const std::uint32_t dataBytes = static_cast<std::uint32_t>(frames * 4);
    const std::uint32_t riffSize = 36 + dataBytes;

    QByteArray wav;
    wav.reserve(static_cast<qsizetype>(44 + dataBytes));
    auto appendU16 = [&](std::uint16_t v) {
        wav.append(static_cast<char>(v & 0xff));
        wav.append(static_cast<char>((v >> 8) & 0xff));
    };
    auto appendU32 = [&](std::uint32_t v) {
        wav.append(static_cast<char>(v & 0xff));
        wav.append(static_cast<char>((v >> 8) & 0xff));
        wav.append(static_cast<char>((v >> 16) & 0xff));
        wav.append(static_cast<char>((v >> 24) & 0xff));
    };

    wav.append("RIFF", 4);
    appendU32(riffSize);
    wav.append("WAVE", 4);
    wav.append("fmt ", 4);
    appendU32(16);          // PCM chunk size
    appendU16(1);           // PCM format
    appendU16(2);           // Stereo
    appendU32(kSampleRate);
    appendU32(kSampleRate * 4);
    appendU16(4);           // Block align
    appendU16(16);          // Bits per sample
    wav.append("data", 4);
    appendU32(dataBytes);

    for (std::size_t i = 0; i < frames; ++i) {
        const auto toI16 = [](float x) -> std::int16_t {
            const float c = std::clamp(x, -0.98f, 0.98f);
            return static_cast<std::int16_t>(c * 32767.0f);
        };
        appendU16(static_cast<std::uint16_t>(toI16(left[i])));
        appendU16(static_cast<std::uint16_t>(toI16(right[i])));
    }
    return wav;
}

inline void addWoodKnock(std::vector<float>& L, std::vector<float>& R,
                         double startSec, double bodyHz, double tapHz, double gain, double decaySec, double pan = 0.0) {
    const std::size_t start = static_cast<std::size_t>(std::max(0.0, startSec) * kSampleRate);
    const std::size_t len = static_cast<std::size_t>(decaySec * 5.0 * kSampleRate);
    std::uint32_t rng = 0x9e3779b9u ^ static_cast<std::uint32_t>(bodyHz * 17.0);
    const float gL = static_cast<float>(gain * std::sqrt(0.5 * (1.0 - pan)));
    const float gR = static_cast<float>(gain * std::sqrt(0.5 * (1.0 + pan)));
    double lp = 0.0;
    for (std::size_t i = 0; i < len && start + i < L.size(); ++i) {
        const double t = static_cast<double>(i) / kSampleRate;
        const double envBody = std::exp(-t / decaySec) * (1.0 - std::exp(-t / 0.0012));
        const double envTap = std::exp(-t / (decaySec * 0.24));
        rng = rng * 1664525u + 1013904223u;
        const double white = (static_cast<double>(rng) / 2147483648.0) - 1.0;
        lp = lp * 0.72 + white * 0.28; // warm filtered wood transient
        const double body = 0.58 * std::sin(kTwoPi * bodyHz * t)
                          + 0.26 * std::sin(kTwoPi * (bodyHz * 2.13) * t)
                          + 0.16 * std::sin(kTwoPi * tapHz * t);
        const double sample = body * envBody + lp * 0.42 * envTap;
        L[start + i] += static_cast<float>(sample) * gL;
        R[start + i] += static_cast<float>(sample) * gR;
    }
}

inline void addWarmTone(std::vector<float>& L, std::vector<float>& R,
                        double startSec, double freqHz, double gain, double decaySec, double pan = 0.0) {
    const std::size_t start = static_cast<std::size_t>(std::max(0.0, startSec) * kSampleRate);
    const std::size_t len = static_cast<std::size_t>(decaySec * 5.2 * kSampleRate);
    const float gL = static_cast<float>(gain * std::sqrt(0.5 * (1.0 - pan)));
    const float gR = static_cast<float>(gain * std::sqrt(0.5 * (1.0 + pan)));
    for (std::size_t i = 0; i < len && start + i < L.size(); ++i) {
        const double t = static_cast<double>(i) / kSampleRate;
        const double env = std::exp(-t / decaySec) * (1.0 - std::exp(-t / 0.004));
        const double s = 0.65 * std::sin(kTwoPi * freqHz * t)
                       + 0.22 * std::sin(kTwoPi * freqHz * 2.0 * t) * std::exp(-t / (decaySec * 0.55))
                       + 0.09 * std::sin(kTwoPi * freqHz * 3.0 * t) * std::exp(-t / (decaySec * 0.3));
        L[start + i] += static_cast<float>(s * env) * gL;
        R[start + i] += static_cast<float>(s * env) * gR;
    }
}

inline QByteArray synthesizeEventWav(GameSound sound, SoundProfile profile) {
    const double durSec = (sound == GameSound::Checkmate || sound == GameSound::Promotion || sound == GameSound::GameStart)
        ? 0.95 : (sound == GameSound::Castle || sound == GameSound::Draw) ? 0.55 : 0.36;
    const std::size_t frames = static_cast<std::size_t>(durSec * kSampleRate);
    std::vector<float> L(frames, 0.0f), R(frames, 0.0f);

    const bool crisp = (profile == SoundProfile::TournamentCrisp);
    const bool piano = (profile == SoundProfile::SoftPiano);

    switch (sound) {
    case GameSound::Move:
        if (piano) addWarmTone(L, R, 0.0, 392.0, 0.48, 0.09, -0.05);
        else addWoodKnock(L, R, 0.0, crisp ? 210.0 : 165.0, crisp ? 1450.0 : 920.0, 0.78, crisp ? 0.028 : 0.042, -0.04);
        break;
    case GameSound::Capture:
        if (piano) {
            addWarmTone(L, R, 0.0, 330.0, 0.55, 0.11, -0.1);
            addWarmTone(L, R, 0.015, 220.0, 0.45, 0.12, 0.1);
        } else {
            addWoodKnock(L, R, 0.0, crisp ? 145.0 : 120.0, crisp ? 1850.0 : 1280.0, 0.92, crisp ? 0.036 : 0.055, 0.06);
            addWoodKnock(L, R, 0.018, 290.0, 2100.0, 0.42, 0.022, -0.08);
        }
        break;
    case GameSound::Castle:
        if (piano) {
            addWarmTone(L, R, 0.0, 392.0, 0.45, 0.10, -0.15);
            addWarmTone(L, R, 0.105, 523.25, 0.48, 0.13, 0.15);
        } else {
            addWoodKnock(L, R, 0.0, crisp ? 195.0 : 155.0, crisp ? 1350.0 : 880.0, 0.75, 0.036, -0.18);
            addWoodKnock(L, R, 0.115, crisp ? 235.0 : 185.0, crisp ? 1520.0 : 1020.0, 0.80, 0.040, 0.18);
        }
        break;
    case GameSound::Promotion:
        addWarmTone(L, R, 0.0, 523.25, 0.42, 0.18, -0.15);
        addWarmTone(L, R, 0.08, 659.25, 0.44, 0.20, 0.0);
        addWarmTone(L, R, 0.16, 783.99, 0.48, 0.28, 0.15);
        break;
    case GameSound::Check:
        addWoodKnock(L, R, 0.0, 175.0, 1100.0, 0.55, 0.035, 0.0);
        addWarmTone(L, R, 0.01, 740.0, 0.46, 0.16, 0.08);
        addWarmTone(L, R, 0.075, 880.0, 0.36, 0.15, -0.08);
        break;
    case GameSound::Checkmate:
        addWarmTone(L, R, 0.0, 261.63, 0.44, 0.38, -0.2);
        addWarmTone(L, R, 0.05, 329.63, 0.42, 0.38, 0.0);
        addWarmTone(L, R, 0.10, 392.00, 0.44, 0.42, 0.2);
        addWarmTone(L, R, 0.16, 523.25, 0.50, 0.48, 0.0);
        break;
    case GameSound::Draw:
        addWarmTone(L, R, 0.0, 440.0, 0.38, 0.18, -0.1);
        addWarmTone(L, R, 0.12, 440.0, 0.34, 0.22, 0.1);
        break;
    case GameSound::LowTime:
        addWarmTone(L, R, 0.0, 880.0, 0.35, 0.045, 0.0);
        addWarmTone(L, R, 0.09, 659.25, 0.32, 0.055, 0.0);
        break;
    case GameSound::Illegal:
        addWarmTone(L, R, 0.0, 175.0, 0.42, 0.08, 0.0);
        addWarmTone(L, R, 0.06, 140.0, 0.40, 0.09, 0.0);
        break;
    case GameSound::GameStart:
        addWarmTone(L, R, 0.0, 392.00, 0.36, 0.16, -0.15);
        addWarmTone(L, R, 0.10, 523.25, 0.42, 0.24, 0.15);
        break;
    case GameSound::Count:
        break;
    }
    return encodeStereoWav(L, R);
}

// Synthesize a seamless 16-second royalty-free (GEMA-free) stereo ambient chess music loop.
inline QByteArray synthesizeMusicLoopWav(MusicTrack track) {
    constexpr double kLoopSec = 16.0;
    const std::size_t frames = static_cast<std::size_t>(kLoopSec * kSampleRate);
    std::vector<float> L(frames, 0.0f), R(frames, 0.0f);

    if (track == MusicTrack::FocusLibrary) {
        // Warm, calm ambient chord pad (Cmaj7 -> Am7 -> Fmaj7 -> G6) with gentle stereo shimmer
        struct Chord { double f1, f2, f3, f4; };
        const std::array<Chord, 4> chords{{
            {130.81, 196.00, 246.94, 329.63}, // Cmaj7
            {110.00, 164.81, 220.00, 261.63}, // Am7
            {174.61, 220.00, 261.63, 329.63}, // Fmaj7
            {196.00, 246.94, 293.66, 329.63}, // G6
        }};
        for (std::size_t i = 0; i < frames; ++i) {
            const double t = static_cast<double>(i) / kSampleRate;
            const int bar = static_cast<int>(t / 4.0) % 4;
            const double localT = std::fmod(t, 4.0);
            const double barEnv = std::sin(3.141592653589793 * localT / 4.0);
            const double smooth = 0.35 + 0.65 * barEnv * barEnv;
            const auto& c = chords[static_cast<std::size_t>(bar)];
            const double sL = 0.24 * std::sin(kTwoPi * c.f1 * t)
                            + 0.18 * std::sin(kTwoPi * (c.f2 * 1.0015) * t)
                            + 0.14 * std::sin(kTwoPi * c.f3 * t)
                            + 0.10 * std::sin(kTwoPi * (c.f4 * 0.9985) * t);
            const double sR = 0.24 * std::sin(kTwoPi * c.f1 * t)
                            + 0.18 * std::sin(kTwoPi * (c.f2 * 0.9985) * t)
                            + 0.14 * std::sin(kTwoPi * (c.f3 * 1.0012) * t)
                            + 0.10 * std::sin(kTwoPi * c.f4 * t);
            L[i] = static_cast<float>(sL * smooth * 0.45);
            R[i] = static_cast<float>(sR * smooth * 0.45);
        }
    } else {
        // AmbientPiano: gentle arpeggiated chess piano over 4 warm bars
        const std::array<std::array<double, 4>, 4> arp{{
            {261.63, 329.63, 392.00, 493.88}, // Cmaj7
            {220.00, 261.63, 329.63, 392.00}, // Am7
            {174.61, 220.00, 261.63, 329.63}, // Fmaj7
            {196.00, 246.94, 293.66, 392.00}, // G
        }};
        const std::array<double, 4> bass{130.81, 110.00, 87.31, 98.00};
        for (int bar = 0; bar < 4; ++bar) {
            const double barStart = bar * 4.0;
            addWarmTone(L, R, barStart, bass[static_cast<std::size_t>(bar)], 0.22, 1.4, -0.15);
            for (int step = 0; step < 8; ++step) {
                const double noteStart = barStart + step * 0.5;
                const double freq = arp[static_cast<std::size_t>(bar)][static_cast<std::size_t>(step % 4)]
                    * (step >= 4 ? 1.0 : 1.0);
                const double pan = (step % 2 == 0) ? -0.22 : 0.22;
                addWarmTone(L, R, noteStart, freq, step == 0 ? 0.24 : 0.17, 0.72, pan);
            }
        }
    }

    // Gentle crossfade at loop boundaries (120 ms) to guarantee click-free infinite looping
    const std::size_t fade = static_cast<std::size_t>(0.12 * kSampleRate);
    for (std::size_t i = 0; i < fade && i < frames; ++i) {
        const float w = static_cast<float>(i) / static_cast<float>(fade);
        L[i] *= w;
        R[i] *= w;
        L[frames - 1 - i] *= w;
        R[frames - 1 - i] *= w;
    }
    return encodeStereoWav(L, R);
}

} // namespace sound_synth
} // namespace zelyrachess::ui

#ifdef ZELYRACHESS_GAME_AUDIO
#include <QAudioOutput>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMediaPlayer>
#include <QSoundEffect>
#include <QTemporaryDir>
#include <QUrl>
#include <optional>

namespace zelyrachess::ui {

class GameSounds final {
public:
    GameSounds() {
        applySettings(settings_);
    }

    void applySettings(const GameSoundSettings& settings) {
        const bool needReload = !loadedOnce_ ||
            settings.profile != settings_.profile ||
            settings.customSoundDir != settings_.customSoundDir;
        settings_ = settings;
        setVolume(settings.volume);
        if (needReload) {
            reloadEffects();
            loadedOnce_ = true;
        }
    }

    void setVolume(int volume) {
        settings_.volume = std::clamp(volume, 0, 100);
        const float level = static_cast<float>(settings_.volume) / 100.0f;
        for (auto& effect : effects_) effect.setVolume(level);
    }

    void play(GameSound sound, bool ignoreEventToggle = false) {
        if (sound == GameSound::Count) return;
        if (!ignoreEventToggle && !settings_.isEventEnabled(sound)) return;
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
    static QString customFileName(GameSound s) {
        switch (s) {
        case GameSound::Move: return QStringLiteral("move.wav");
        case GameSound::Capture: return QStringLiteral("capture.wav");
        case GameSound::Check: return QStringLiteral("check.wav");
        case GameSound::Checkmate: return QStringLiteral("checkmate.wav");
        case GameSound::Castle: return QStringLiteral("castle.wav");
        case GameSound::Promotion: return QStringLiteral("promotion.wav");
        case GameSound::Draw: return QStringLiteral("draw.wav");
        case GameSound::LowTime: return QStringLiteral("lowtime.wav");
        case GameSound::Illegal: return QStringLiteral("illegal.wav");
        case GameSound::GameStart: return QStringLiteral("gamestart.wav");
        case GameSound::Count: break;
        }
        return QStringLiteral("move.wav");
    }

    void reloadEffects() {
        if (!tempDir_.isValid()) return;
        for (std::size_t index = 0; index < effects_.size(); ++index) {
            const auto sound = static_cast<GameSound>(index);
            auto& effect = effects_[index];
            effect.disconnect();
            QObject::connect(&effect, &QSoundEffect::statusChanged, &effect, [this, index] {
                if (!pending_ || static_cast<std::size_t>(*pending_) != index) return;
                if (effects_[index].status() == QSoundEffect::Ready) play(*pending_, true);
                else if (effects_[index].status() == QSoundEffect::Error) pending_.reset();
            });

            QUrl sourceUrl;
            if (settings_.profile == SoundProfile::CustomFolder && !settings_.customSoundDir.trimmed().isEmpty()) {
                const QString customPath = QDir(settings_.customSoundDir).filePath(customFileName(sound));
                if (QFileInfo::exists(customPath)) {
                    sourceUrl = QUrl::fromLocalFile(customPath);
                }
            }
            if (!sourceUrl.isValid()) {
                const SoundProfile synthProf = (settings_.profile == SoundProfile::CustomFolder)
                    ? SoundProfile::ClassicWood : settings_.profile;
                const QString outPath = tempDir_.filePath(
                    QStringLiteral("p%1_%2").arg(static_cast<int>(synthProf)).arg(customFileName(sound)));
                if (!QFileInfo::exists(outPath)) {
                    QFile f(outPath);
                    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                        f.write(sound_synth::synthesizeEventWav(sound, synthProf));
                    }
                }
                sourceUrl = QUrl::fromLocalFile(outPath);
            }
            effect.setSource(sourceUrl);
        }
    }

    GameSoundSettings settings_;
    bool loadedOnce_ = false;
    QTemporaryDir tempDir_;
    std::optional<GameSound> pending_;
    QSoundEffect* playing_ = nullptr;
    std::array<QSoundEffect, static_cast<std::size_t>(GameSound::Count)> effects_;
};

class AmbientMusicPlayer final {
public:
    AmbientMusicPlayer() {
        audioOutput_.setVolume(0.25f);
        player_.setAudioOutput(&audioOutput_);
        player_.setLoops(QMediaPlayer::Infinite);
    }

    void applySettings(const GameSoundSettings& settings) {
        audioOutput_.setVolume(static_cast<float>(std::clamp(settings.musicVolume, 0, 100)) / 100.0f);
        if (!settings.musicEnabled) {
            stop();
            return;
        }
        startTrack(settings.musicTrack, settings.customMusicFile, settings.musicVolume);
    }

    void startTrack(MusicTrack track, const QString& customFile, int volume) {
        audioOutput_.setVolume(static_cast<float>(std::clamp(volume, 0, 100)) / 100.0f);
        QUrl url;
        if (track == MusicTrack::CustomFile && !customFile.trimmed().isEmpty() && QFileInfo::exists(customFile)) {
            url = QUrl::fromLocalFile(customFile);
        } else if (tempDir_.isValid()) {
            const MusicTrack synthTrack = (track == MusicTrack::FocusLibrary) ? MusicTrack::FocusLibrary : MusicTrack::AmbientPiano;
            const QString path = tempDir_.filePath(
                synthTrack == MusicTrack::FocusLibrary ? QStringLiteral("focus_library.wav") : QStringLiteral("ambient_piano.wav"));
            if (!QFileInfo::exists(path)) {
                QFile f(path);
                if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                    f.write(sound_synth::synthesizeMusicLoopWav(synthTrack));
                }
            }
            url = QUrl::fromLocalFile(path);
        }
        if (!url.isValid()) return;
        if (currentUrl_ != url) {
            currentUrl_ = url;
            player_.setSource(url);
        }
        player_.play();
    }

    void stop() {
        player_.stop();
    }

private:
    QTemporaryDir tempDir_;
    QAudioOutput audioOutput_;
    QMediaPlayer player_;
    QUrl currentUrl_;
};

} // namespace zelyrachess::ui
#endif
