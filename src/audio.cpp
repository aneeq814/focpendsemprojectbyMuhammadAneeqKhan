#include "audio.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace sr {

namespace {

constexpr int kSampleRate = 44100;
constexpr float kTwoPi = 6.28318530718f;

class SynthRng {
public:
    explicit SynthRng(std::uint32_t seed) : state_(seed ? seed : 1u) {}
    float NextSigned() {
        std::uint32_t x = state_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state_ = x;
        return static_cast<float>(x >> 8) * (2.0f / 16777216.0f) - 1.0f;
    }

private:
    std::uint32_t state_;
};

std::vector<short> ToPcm(const std::vector<float>& samples) {
    std::vector<short> out(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        out[i] = static_cast<short>(std::clamp(samples[i], -1.0f, 1.0f) * 32000.0f);
    }
    return out;
}

std::vector<short> MakeGunshot(float duration, float bodyFreq, float decay,
                               float lowpassAlpha, float punchMix, float metallicFreq,
                               std::uint32_t seed) {
    const std::size_t n = static_cast<std::size_t>(duration * static_cast<float>(kSampleRate));
    std::vector<float> buf(n, 0.0f);
    SynthRng rng(seed);
    float lp = 0.0f;
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float noise = rng.NextSigned();
        lp += lowpassAlpha * (noise - lp);

        const float crackEnv = std::exp(-t * 95.0f);
        const float tailEnv = std::exp(-t * decay);
        const float bodyEnv = std::exp(-t * (decay * 1.45f));
        const float pitchDrop = bodyFreq * std::exp(-t * 18.0f) + 38.0f;
        const float body = std::sin(kTwoPi * pitchDrop * t) * bodyEnv;
        const float metal = metallicFreq > 0.0f
            ? std::sin(kTwoPi * metallicFreq * t) * std::exp(-t * 42.0f) * 0.16f
            : 0.0f;

        const float sample = noise * crackEnv * 0.85f + lp * tailEnv * 0.85f + body * punchMix + metal;
        buf[i] = std::tanh(sample * 1.75f) * 0.92f;
    }
    return ToPcm(buf);
}

std::vector<short> MakePaperHit(bool bullseye, bool bonus) {
    const float duration = bonus ? 0.34f : (bullseye ? 0.28f : 0.09f);
    const std::size_t n = static_cast<std::size_t>(duration * static_cast<float>(kSampleRate));
    std::vector<float> buf(n, 0.0f);
    SynthRng rng(bullseye ? 0x1357u : 0x2468u);
    float lp = 0.0f;
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float noise = rng.NextSigned();
        lp += 0.28f * (noise - lp);
        float s = lp * std::exp(-t * 48.0f) * 0.72f +
                  std::sin(kTwoPi * 170.0f * t) * std::exp(-t * 52.0f) * 0.35f;
        if (bullseye) {
            s += (std::sin(kTwoPi * 1174.66f * t) * 0.40f +
                  std::sin(kTwoPi * 1760.0f * t) * 0.22f) * std::exp(-t * 12.0f);
        }
        if (bonus) {
            const float chord1 = std::sin(kTwoPi * 880.0f * t) * std::exp(-t * 10.0f);
            const float t2 = std::max(0.0f, t - 0.055f);
            const float chord2 = t >= 0.055f
                ? (std::sin(kTwoPi * 1318.5f * t2) + 0.6f * std::sin(kTwoPi * 1760.0f * t2)) *
                      std::exp(-t2 * 9.0f)
                : 0.0f;
            s += (chord1 * 0.35f + chord2 * 0.38f);
        }
        buf[i] = std::tanh(s * 1.15f) * 0.85f;
    }
    return ToPcm(buf);
}

std::vector<short> MakeToneClick(float duration, float freqA, float freqB,
                                 float decay, float noiseMix, std::uint32_t seed) {
    const std::size_t n = static_cast<std::size_t>(duration * static_cast<float>(kSampleRate));
    std::vector<float> buf(n, 0.0f);
    SynthRng rng(seed);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float env = std::exp(-t * decay);
        const float tone = 0.65f * std::sin(kTwoPi * freqA * t) +
                           0.35f * std::sin(kTwoPi * freqB * t);
        const float nval = rng.NextSigned() * noiseMix * std::exp(-t * decay * 1.4f);
        buf[i] = (tone * (1.0f - noiseMix) * env + nval) * 0.82f;
    }
    return ToPcm(buf);
}

std::vector<short> MakeReloadSound(bool finish) {
    const float duration = finish ? 0.20f : 0.16f;
    const std::size_t n = static_cast<std::size_t>(duration * static_cast<float>(kSampleRate));
    std::vector<float> buf(n, 0.0f);
    SynthRng rng(finish ? 0x9988u : 0x7766u);
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float click1 = (std::sin(kTwoPi * (finish ? 1450.0f : 920.0f) * t) +
                              0.5f * rng.NextSigned()) * std::exp(-t * 65.0f);
        const float dt2 = t - (finish ? 0.065f : 0.05f);
        float click2 = 0.0f;
        if (dt2 > 0.0f) {
            click2 = (std::sin(kTwoPi * (finish ? 2150.0f : 640.0f) * dt2) * 0.55f +
                      0.65f * rng.NextSigned()) * std::exp(-dt2 * 52.0f);
        }
        buf[i] = std::tanh((click1 * 0.55f + click2 * 0.72f) * 1.2f) * 0.8f;
    }
    return ToPcm(buf);
}

std::vector<short> MakeStreakArpeggio() {
    const float duration = 0.32f;
    const std::size_t n = static_cast<std::size_t>(duration * static_cast<float>(kSampleRate));
    std::vector<float> buf(n, 0.0f);
    const float freqs[3] = {587.33f, 880.0f, 1174.66f};
    const float starts[3] = {0.0f, 0.065f, 0.13f};
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        float s = 0.0f;
        for (int k = 0; k < 3; ++k) {
            if (t >= starts[k]) {
                const float dt = t - starts[k];
                s += (std::sin(kTwoPi * freqs[k] * dt) + 0.3f * std::sin(kTwoPi * freqs[k] * 2.0f * dt)) *
                     std::exp(-dt * 12.0f) * 0.34f;
            }
        }
        buf[i] = std::clamp(s, -1.0f, 1.0f);
    }
    return ToPcm(buf);
}

std::vector<short> MakeStampThud() {
    const float duration = 0.24f;
    const std::size_t n = static_cast<std::size_t>(duration * static_cast<float>(kSampleRate));
    std::vector<float> buf(n, 0.0f);
    SynthRng rng(0x55aau);
    float lp = 0.0f;
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        lp += 0.12f * (rng.NextSigned() - lp);
        const float thump = std::sin(kTwoPi * (110.0f * std::exp(-t * 14.0f) + 32.0f) * t) *
                            std::exp(-t * 18.0f);
        buf[i] = std::tanh((thump * 0.95f + lp * std::exp(-t * 25.0f) * 0.75f) * 1.4f) * 0.9f;
    }
    return ToPcm(buf);
}

}  // namespace

AudioEngine::~AudioEngine() { Shutdown(); }

void AudioEngine::Init(bool noAudio, const std::string& musicPath, const std::string& menuMusicPath,
                       bool startMuted, bool sfxEnabled) {
    Shutdown();
    musicMuted_ = startMuted;
    sfxEnabled_ = sfxEnabled;
    musicStatus_ = "Music not supplied: assets/gta6_theme.mp3";

    if (!noAudio) {
        InitAudioDevice();
        audioReady_ = IsAudioDeviceReady();
    }
    if (audioReady_) {
        SetMasterVolume(masterVolume_);
        SynthesizeAll();
    }

    if (audioReady_ && !menuMusicPath.empty() && FileExists(menuMusicPath.c_str())) {
        menuMusic_ = LoadMusicStream(menuMusicPath.c_str());
        menuMusicLoaded_ = menuMusic_.ctxData != nullptr;
        if (menuMusicLoaded_) {
            menuMusic_.looping = true;
            SetMusicVolume(menuMusic_, musicVolume_ * 0.85f);
        }
    }

    if (audioReady_ && !musicPath.empty() && FileExists(musicPath.c_str())) {
        endScreenMusic_ = LoadMusicStream(musicPath.c_str());
        musicLoaded_ = endScreenMusic_.ctxData != nullptr;
        if (musicLoaded_) {
            endScreenMusic_.looping = true;
            SetMusicVolume(endScreenMusic_, musicVolume_);
            musicStatus_ = "RESULTS MUSIC  /  M to mute or unmute";
        } else {
            musicStatus_ = "Music could not be decoded; continuing with synthesized SFX.";
        }
    } else if (!audioReady_) {
        musicStatus_ = noAudio ? "Audio disabled (--no-audio)"
                               : "No audio device; continuing silently.";
    }
}

void AudioEngine::LoadFromPcm(SoundId id, const short* samples, std::size_t sampleCount,
                              int sampleRate, float baseVolume) {
    if (!audioReady_ || samples == nullptr || sampleCount == 0) return;
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(sampleCount);
    wave.sampleRate = static_cast<unsigned int>(sampleRate);
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = const_cast<short*>(samples);

    SoundSlot& slot = slots_[static_cast<std::size_t>(id)];
    slot.base = LoadSoundFromWave(wave);
    slot.baseVolume = baseVolume;
    SetSoundVolume(slot.base, baseVolume * sfxVolume_);
    for (std::size_t i = 0; i < kPolyphony; ++i) {
        slot.aliases[i] = LoadSoundAlias(slot.base);
        SetSoundVolume(slot.aliases[i], baseVolume * sfxVolume_);
    }
    slot.cursor = 0;
    slot.loaded = true;
}

void AudioEngine::SynthesizeAll() {
    auto load = [this](SoundId id, const std::vector<short>& pcm, float vol) {
        LoadFromPcm(id, pcm.data(), pcm.size(), kSampleRate, vol);
    };
    load(SoundId::GunP9,       MakeGunshot(0.16f, 220.0f, 26.0f, 0.38f, 0.45f, 1850.0f, 101u), 0.55f);
    load(SoundId::GunSmg,      MakeGunshot(0.11f, 280.0f, 34.0f, 0.46f, 0.35f, 2400.0f, 202u), 0.45f);
    load(SoundId::GunAr,       MakeGunshot(0.19f, 185.0f, 21.0f, 0.32f, 0.55f, 1600.0f, 303u), 0.54f);
    load(SoundId::GunShotgun,  MakeGunshot(0.35f, 105.0f, 11.5f, 0.22f, 0.85f,  620.0f, 404u), 0.72f);
    load(SoundId::GunDmr,      MakeGunshot(0.26f, 155.0f, 15.0f, 0.28f, 0.65f, 2100.0f, 505u), 0.64f);
    load(SoundId::GunRevolver, MakeGunshot(0.32f, 125.0f, 12.5f, 0.24f, 0.80f, 1320.0f, 606u), 0.70f);

    load(SoundId::HitPaper,      MakePaperHit(false, false), 0.48f);
    load(SoundId::HitBullseye,   MakePaperHit(true,  false), 0.56f);
    load(SoundId::HitBonus,      MakePaperHit(true,  true),  0.60f);
    load(SoundId::MissThud,      MakeToneClick(0.08f, 115.0f, 74.0f, 36.0f, 0.65f, 707u), 0.32f);
    load(SoundId::DryFire,       MakeToneClick(0.045f, 2200.0f, 3400.0f, 85.0f, 0.50f, 808u), 0.48f);
    load(SoundId::ReloadStart,   MakeReloadSound(false), 0.52f);
    load(SoundId::ReloadFinish,  MakeReloadSound(true),  0.58f);
    load(SoundId::UiHover,       MakeToneClick(0.025f, 920.0f, 1380.0f, 130.0f, 0.10f, 909u), 0.14f);
    load(SoundId::UiClick,       MakeToneClick(0.045f, 640.0f, 1280.0f, 72.0f, 0.20f, 1010u), 0.32f);
    load(SoundId::CountdownTick, MakeToneClick(0.075f, 980.0f, 1960.0f, 34.0f, 0.05f, 1111u), 0.36f);
    load(SoundId::TypewriterKey, MakeToneClick(0.032f, 1650.0f, 2900.0f, 105.0f, 0.65f, 1212u), 0.24f);
    load(SoundId::StampThud,     MakeStampThud(), 0.72f);
    load(SoundId::StreakUp,      MakeStreakArpeggio(), 0.46f);
}

void AudioEngine::Shutdown() {
    if (menuMusicLoaded_) {
        StopMusicStream(menuMusic_);
        UnloadMusicStream(menuMusic_);
        menuMusicLoaded_ = false;
        menuMusicPlaying_ = false;
    }
    if (musicLoaded_) {
        StopMusicStream(endScreenMusic_);
        UnloadMusicStream(endScreenMusic_);
        musicLoaded_ = false;
        musicPlaying_ = false;
    }
    for (SoundSlot& slot : slots_) {
        if (!slot.loaded) continue;
        for (Sound& alias : slot.aliases) UnloadSoundAlias(alias);
        UnloadSound(slot.base);
        slot.loaded = false;
    }
    if (audioReady_) {
        CloseAudioDevice();
        audioReady_ = false;
    }
}

void AudioEngine::Play(SoundId id, float pitchJitter, float volumeScale) {
    if (!audioReady_ || !sfxEnabled_) return;
    SoundSlot& slot = slots_[static_cast<std::size_t>(id)];
    if (!slot.loaded) return;

    Sound& voice = slot.aliases[slot.cursor];
    slot.cursor = (slot.cursor + 1) % kPolyphony;

    std::uint32_t x = jitterRng_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    jitterRng_ = x;
    const float unit = static_cast<float>(x >> 8) * (2.0f / 16777216.0f) - 1.0f;
    SetSoundPitch(voice, 1.0f + unit * pitchJitter);
    SetSoundVolume(voice, std::clamp(slot.baseVolume * volumeScale * sfxVolume_, 0.0f, 1.0f));
    PlaySound(voice);
}

void AudioEngine::PlayWeaponFire(int gunIndex) {
    Play(static_cast<SoundId>(std::clamp(gunIndex, 0, 5)), 0.045f);
}

void AudioEngine::StartMenuMusic() {
    if (!menuMusicLoaded_) return;
    PlayMusicStream(menuMusic_);
    menuMusicPlaying_ = true;
    if (musicMuted_) PauseMusicStream(menuMusic_);
}

void AudioEngine::StopMenuMusic() {
    if (menuMusicLoaded_) StopMusicStream(menuMusic_);
    menuMusicPlaying_ = false;
}

void AudioEngine::StartResultsMusic() {
    if (!musicLoaded_) return;
    PlayMusicStream(endScreenMusic_);
    musicPlaying_ = true;
    if (musicMuted_) PauseMusicStream(endScreenMusic_);
}

void AudioEngine::StopResultsMusic() {
    if (musicLoaded_) StopMusicStream(endScreenMusic_);
    musicPlaying_ = false;
}

void AudioEngine::UpdateMusic() {
    if (menuMusicLoaded_ && menuMusicPlaying_ && !musicMuted_) UpdateMusicStream(menuMusic_);
    if (musicLoaded_ && musicPlaying_ && !musicMuted_) UpdateMusicStream(endScreenMusic_);
}

void AudioEngine::ToggleMusicMute() {
    musicMuted_ = !musicMuted_;
    if (menuMusicLoaded_ && menuMusicPlaying_) {
        if (musicMuted_) PauseMusicStream(menuMusic_);
        else ResumeMusicStream(menuMusic_);
    }
    if (musicLoaded_ && musicPlaying_) {
        if (musicMuted_) PauseMusicStream(endScreenMusic_);
        else ResumeMusicStream(endScreenMusic_);
    }
}

void AudioEngine::ToggleSfx() { sfxEnabled_ = !sfxEnabled_; }

void AudioEngine::SetMasterVolumeLevel(float volume) {
    masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
    if (audioReady_) SetMasterVolume(masterVolume_);
}

void AudioEngine::SetMusicVolumeLevel(float volume) {
    musicVolume_ = std::clamp(volume, 0.0f, 1.0f);
    if (menuMusicLoaded_) SetMusicVolume(menuMusic_, musicVolume_ * 0.85f);
    if (musicLoaded_) SetMusicVolume(endScreenMusic_, musicVolume_);
}

void AudioEngine::SetSfxVolumeLevel(float volume) {
    sfxVolume_ = std::clamp(volume, 0.0f, 1.0f);
}

}  // namespace sr
