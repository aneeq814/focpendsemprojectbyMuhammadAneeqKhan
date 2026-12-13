#include "audio.hpp"
#include "range_model.hpp"

#include <cmath>
#include <cstdint>

namespace sr {

namespace {

const int kSampleRate = 44100;
const float kTwoPi = 6.28318530718f;
const int kMusicStreamBufferFrames = 32768;  // ~682 ms/half at 48 kHz prevents MP4 stutter
const float kStereoUnityGain = 1.45f;        // Compensates raylib pan law (0.6875 -> ~1.0)

float NextNoiseSigned(unsigned int& state) {
    std::uint32_t x = state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    state = x;
    return static_cast<float>(x >> 8) * (2.0f / 16777216.0f) - 1.0f;
}

// Dynamic Heap Allocation (Lecture 39): converts float waveform to 16-bit PCM
short* FloatToPcmHeap(const float* samples, int count) {
    short* pcm = new short[count];
    for (int i = 0; i < count; ++i) pcm[i] = static_cast<short>(ClampFloat(samples[i], -1.0f, 1.0f) * 32000.0f);
    return pcm;
}

short* MakeGunshotPcm(float dur, float bodyFreq, float decay, float lpAlpha,
                      float punchMix, float metalFreq, unsigned int seed, int& n) {
    n = static_cast<int>(dur * kSampleRate);
    float* buf = new float[n];
    unsigned int rng = seed ? seed : 1u;
    float lp = 0.0f;
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / kSampleRate;
        float noise = NextNoiseSigned(rng);
        lp += lpAlpha * (noise - lp);
        float body = std::sin(kTwoPi * (bodyFreq * std::exp(-t * 18.0f) + 38.0f) * t) * std::exp(-t * decay * 1.45f);
        float metal = (metalFreq > 0.0f) ? std::sin(kTwoPi * metalFreq * t) * std::exp(-t * 42.0f) * 0.16f : 0.0f;
        float s = noise * std::exp(-t * 95.0f) * 0.85f + lp * std::exp(-t * decay) * 0.85f + body * punchMix + metal;
        buf[i] = std::tanh(s * 1.75f) * 0.92f;
    }
    short* pcm = FloatToPcmHeap(buf, n);
    delete[] buf;
    return pcm;
}

short* MakePaperHitPcm(bool bullseye, bool bonus, int& n) {
    n = static_cast<int>((bonus ? 0.34f : (bullseye ? 0.28f : 0.09f)) * kSampleRate);
    float* buf = new float[n];
    unsigned int rng = bullseye ? 0x1357u : 0x2468u;
    float lp = 0.0f;
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / kSampleRate;
        lp += 0.28f * (NextNoiseSigned(rng) - lp);
        float s = lp * std::exp(-t * 48.0f) * 0.72f + std::sin(kTwoPi * 170.0f * t) * std::exp(-t * 52.0f) * 0.35f;
        if (bullseye) s += (std::sin(kTwoPi * 1174.66f * t) * 0.40f + std::sin(kTwoPi * 1760.0f * t) * 0.22f) * std::exp(-t * 12.0f);
        if (bonus) {
            float c1 = std::sin(kTwoPi * 880.0f * t) * std::exp(-t * 10.0f);
            float t2 = t - 0.055f;
            float c2 = (t2 >= 0.0f) ? (std::sin(kTwoPi * 1318.5f * t2) + 0.6f * std::sin(kTwoPi * 1760.0f * t2)) * std::exp(-t2 * 9.0f) : 0.0f;
            s += c1 * 0.35f + c2 * 0.38f;
        }
        buf[i] = std::tanh(s * 1.15f) * 0.85f;
    }
    short* pcm = FloatToPcmHeap(buf, n);
    delete[] buf;
    return pcm;
}

short* MakeToneClickPcm(float dur, float fA, float fB, float decay, float noiseMix, unsigned int seed, int& n) {
    n = static_cast<int>(dur * kSampleRate);
    float* buf = new float[n];
    unsigned int rng = seed ? seed : 1u;
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / kSampleRate;
        float tone = 0.65f * std::sin(kTwoPi * fA * t) + 0.35f * std::sin(kTwoPi * fB * t);
        buf[i] = (tone * (1.0f - noiseMix) * std::exp(-t * decay) + NextNoiseSigned(rng) * noiseMix * std::exp(-t * decay * 1.4f)) * 0.82f;
    }
    short* pcm = FloatToPcmHeap(buf, n);
    delete[] buf;
    return pcm;
}

short* MakeReloadPcm(bool finish, int& n) {
    n = static_cast<int>((finish ? 0.20f : 0.16f) * kSampleRate);
    float* buf = new float[n];
    unsigned int rng = finish ? 0x9988u : 0x7766u;
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / kSampleRate;
        float c1 = (std::sin(kTwoPi * (finish ? 1450.0f : 920.0f) * t) + 0.5f * NextNoiseSigned(rng)) * std::exp(-t * 65.0f);
        float dt2 = t - (finish ? 0.065f : 0.05f);
        float c2 = (dt2 > 0.0f) ? (std::sin(kTwoPi * (finish ? 2150.0f : 640.0f) * dt2) * 0.55f + 0.65f * NextNoiseSigned(rng)) * std::exp(-dt2 * 52.0f) : 0.0f;
        buf[i] = std::tanh((c1 * 0.55f + c2 * 0.72f) * 1.2f) * 0.8f;
    }
    short* pcm = FloatToPcmHeap(buf, n);
    delete[] buf;
    return pcm;
}

short* MakeStreakPcm(int& n) {
    n = static_cast<int>(0.32f * kSampleRate);
    float* buf = new float[n];
    const float freqs[3] = {587.33f, 880.0f, 1174.66f}, starts[3] = {0.0f, 0.065f, 0.13f};
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / kSampleRate, s = 0.0f;
        for (int k = 0; k < 3; ++k) {
            if (t >= starts[k]) {
                float dt = t - starts[k];
                s += (std::sin(kTwoPi * freqs[k] * dt) + 0.3f * std::sin(kTwoPi * freqs[k] * 2.0f * dt)) * std::exp(-dt * 12.0f) * 0.34f;
            }
        }
        buf[i] = ClampFloat(s, -1.0f, 1.0f);
    }
    short* pcm = FloatToPcmHeap(buf, n);
    delete[] buf;
    return pcm;
}

short* MakeStampPcm(int& n) {
    n = static_cast<int>(0.24f * kSampleRate);
    float* buf = new float[n];
    unsigned int rng = 0x55aau;
    float lp = 0.0f;
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / kSampleRate;
        lp += 0.12f * (NextNoiseSigned(rng) - lp);
        float thump = std::sin(kTwoPi * (110.0f * std::exp(-t * 14.0f) + 32.0f) * t) * std::exp(-t * 18.0f);
        buf[i] = std::tanh((thump * 0.95f + lp * std::exp(-t * 25.0f) * 0.75f) * 1.4f) * 0.9f;
    }
    short* pcm = FloatToPcmHeap(buf, n);
    delete[] buf;
    return pcm;
}

}  // namespace

void AudioEngine::Init(bool noAudio, const std::string& musicPath, const std::string& menuMusicPath,
                       bool startMuted, bool sfxEnabled) {
    Shutdown();
    musicMuted_ = startMuted;
    sfxEnabled_ = sfxEnabled;
    musicStatus_ = "Music not supplied: assets/gta6_theme.mp3";

    if (!noAudio) { InitAudioDevice(); audioReady_ = IsAudioDeviceReady(); }
    if (audioReady_) {
        SetMasterVolume(masterVolume_);
        SetAudioStreamBufferSizeDefault(kMusicStreamBufferFrames);
        SynthesizeAll();
    }
    if (audioReady_ && !menuMusicPath.empty() && FileExists(menuMusicPath.c_str())) {
        menuMusic_ = LoadMusicStream(menuMusicPath.c_str());
        menuMusicLoaded_ = (menuMusic_.ctxData != nullptr);
        if (menuMusicLoaded_) { menuMusic_.looping = true; SetMusicVolume(menuMusic_, musicVolume_ * kStereoUnityGain); }
    }
    if (audioReady_ && !musicPath.empty() && FileExists(musicPath.c_str())) {
        endScreenMusic_ = LoadMusicStream(musicPath.c_str());
        musicLoaded_ = (endScreenMusic_.ctxData != nullptr);
        if (musicLoaded_) {
            endScreenMusic_.looping = true;
            SetMusicVolume(endScreenMusic_, musicVolume_ * kStereoUnityGain);
            musicStatus_ = "RESULTS MUSIC  /  M to mute or unmute";
        } else {
            musicStatus_ = "Music could not be decoded; continuing with synthesized SFX.";
        }
    } else if (!audioReady_) {
        musicStatus_ = noAudio ? "Audio disabled (--no-audio)" : "No audio device; continuing silently.";
    }
}

void AudioEngine::LoadAndFreePcm(SoundId id, short* samples, int sampleCount, float baseVolume) {
    if (audioReady_ && samples != nullptr && sampleCount > 0) {
        Wave wave = {static_cast<unsigned int>(sampleCount), static_cast<unsigned int>(kSampleRate), 16, 1, samples};
        SoundSlot& slot = slots_[id];
        slot.base = LoadSoundFromWave(wave);
        slot.baseVolume = baseVolume;
        SetSoundVolume(slot.base, baseVolume * sfxVolume_);
        for (int i = 0; i < kAudioPolyphony; ++i) {
            slot.aliases[i] = LoadSoundAlias(slot.base);
            SetSoundVolume(slot.aliases[i], baseVolume * sfxVolume_);
        }
        slot.cursor = 0;
        slot.loaded = true;
    }
    delete[] samples;
}

void AudioEngine::SynthesizeAll() {
    struct GunSpec { SoundId id; float dur, freq, dec, lp, punch, metal, vol; unsigned int seed; };
    const GunSpec guns[6] = {
        {SND_GUN_P9,       0.16f, 220.0f, 26.0f, 0.38f, 0.45f, 1850.0f, 0.55f, 101u},
        {SND_GUN_SMG,      0.11f, 280.0f, 34.0f, 0.46f, 0.35f, 2400.0f, 0.45f, 202u},
        {SND_GUN_AR,       0.19f, 185.0f, 21.0f, 0.32f, 0.55f, 1600.0f, 0.54f, 303u},
        {SND_GUN_SHOTGUN,  0.35f, 105.0f, 11.5f, 0.22f, 0.85f,  620.0f, 0.72f, 404u},
        {SND_GUN_DMR,      0.26f, 155.0f, 15.0f, 0.28f, 0.65f, 2100.0f, 0.64f, 505u},
        {SND_GUN_REVOLVER, 0.32f, 125.0f, 12.5f, 0.24f, 0.80f, 1320.0f, 0.70f, 606u}
    };
    struct ToneSpec { SoundId id; float dur, fA, fB, dec, noise, vol; unsigned int seed; };
    const ToneSpec tones[6] = {
        {SND_MISS_THUD,      0.080f,  115.0f,   74.0f,  36.0f, 0.65f, 0.32f,  707u},
        {SND_DRY_FIRE,       0.045f, 2200.0f, 3400.0f,  85.0f, 0.50f, 0.48f,  808u},
        {SND_UI_HOVER,       0.025f,  920.0f, 1380.0f, 130.0f, 0.10f, 0.14f,  909u},
        {SND_UI_CLICK,       0.045f,  640.0f, 1280.0f,  72.0f, 0.20f, 0.32f, 1010u},
        {SND_COUNTDOWN_TICK, 0.075f,  980.0f, 1960.0f,  34.0f, 0.05f, 0.36f, 1111u},
        {SND_TYPEWRITER_KEY, 0.032f, 1650.0f, 2900.0f, 105.0f, 0.65f, 0.24f, 1212u}
    };
    int n = 0;
    short* pcm = nullptr;
    for (int i = 0; i < 6; ++i) {
        pcm = MakeGunshotPcm(guns[i].dur, guns[i].freq, guns[i].dec, guns[i].lp,
                             guns[i].punch, guns[i].metal, guns[i].seed, n);
        LoadAndFreePcm(guns[i].id, pcm, n, guns[i].vol);
    }
    for (int i = 0; i < 6; ++i) {
        pcm = MakeToneClickPcm(tones[i].dur, tones[i].fA, tones[i].fB,
                               tones[i].dec, tones[i].noise, tones[i].seed, n);
        LoadAndFreePcm(tones[i].id, pcm, n, tones[i].vol);
    }
    pcm = MakePaperHitPcm(false, false, n); LoadAndFreePcm(SND_HIT_PAPER,     pcm, n, 0.48f);
    pcm = MakePaperHitPcm(true,  false, n); LoadAndFreePcm(SND_HIT_BULLSEYE,  pcm, n, 0.56f);
    pcm = MakePaperHitPcm(true,  true,  n); LoadAndFreePcm(SND_HIT_BONUS,     pcm, n, 0.60f);
    pcm = MakeReloadPcm(false, n);          LoadAndFreePcm(SND_RELOAD_START,  pcm, n, 0.52f);
    pcm = MakeReloadPcm(true,  n);          LoadAndFreePcm(SND_RELOAD_FINISH, pcm, n, 0.58f);
    pcm = MakeStampPcm(n);                  LoadAndFreePcm(SND_STAMP_THUD,    pcm, n, 0.72f);
    pcm = MakeStreakPcm(n);                 LoadAndFreePcm(SND_STREAK_UP,     pcm, n, 0.46f);
}

void AudioEngine::Shutdown() {
    if (menuMusicLoaded_) { StopMusicStream(menuMusic_); UnloadMusicStream(menuMusic_); menuMusicLoaded_ = menuMusicPlaying_ = false; }
    if (musicLoaded_) { StopMusicStream(endScreenMusic_); UnloadMusicStream(endScreenMusic_); musicLoaded_ = musicPlaying_ = false; }
    for (int i = 0; i < SND_COUNT; ++i) {
        if (!slots_[i].loaded) continue;
        for (int a = 0; a < kAudioPolyphony; ++a) UnloadSoundAlias(slots_[i].aliases[a]);
        UnloadSound(slots_[i].base);
        slots_[i].loaded = false;
    }
    if (audioReady_) { CloseAudioDevice(); audioReady_ = false; }
}

void AudioEngine::Play(SoundId id, float pitchJitter, float volumeScale) {
    if (!audioReady_ || !sfxEnabled_ || !slots_[id].loaded) return;
    Sound& voice = slots_[id].aliases[slots_[id].cursor];
    slots_[id].cursor = (slots_[id].cursor + 1) % kAudioPolyphony;
    SetSoundPitch(voice, 1.0f + NextNoiseSigned(jitterRng_) * pitchJitter);
    SetSoundVolume(voice, ClampFloat(slots_[id].baseVolume * volumeScale * sfxVolume_, 0.0f, 1.0f));
    PlaySound(voice);
}

void AudioEngine::PlayWeaponFire(int gunIndex) {
    Play(static_cast<SoundId>(ClampInt(gunIndex, 0, 5)), 0.045f);
}

void AudioEngine::StartMenuMusic() {
    if (!menuMusicLoaded_) return;
    PlayMusicStream(menuMusic_);
    menuMusicPlaying_ = true;
    if (musicMuted_) PauseMusicStream(menuMusic_); else UpdateMusicStream(menuMusic_);
}

void AudioEngine::StopMenuMusic() {
    if (menuMusicLoaded_) StopMusicStream(menuMusic_);
    menuMusicPlaying_ = false;
}

void AudioEngine::StartResultsMusic() {
    if (!musicLoaded_) return;
    PlayMusicStream(endScreenMusic_);
    musicPlaying_ = true;
    if (musicMuted_) PauseMusicStream(endScreenMusic_); else UpdateMusicStream(endScreenMusic_);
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
        if (musicMuted_) PauseMusicStream(menuMusic_); else { ResumeMusicStream(menuMusic_); UpdateMusicStream(menuMusic_); }
    }
    if (musicLoaded_ && musicPlaying_) {
        if (musicMuted_) PauseMusicStream(endScreenMusic_); else { ResumeMusicStream(endScreenMusic_); UpdateMusicStream(endScreenMusic_); }
    }
}

void AudioEngine::SetMasterVolumeLevel(float volume) {
    masterVolume_ = ClampFloat(volume, 0.0f, 1.0f);
    if (audioReady_) SetMasterVolume(masterVolume_);
}

void AudioEngine::SetMusicVolumeLevel(float volume) {
    musicVolume_ = ClampFloat(volume, 0.0f, 1.0f);
    if (menuMusicLoaded_) SetMusicVolume(menuMusic_, musicVolume_ * kStereoUnityGain);
    if (musicLoaded_) SetMusicVolume(endScreenMusic_, musicVolume_ * kStereoUnityGain);
}

void AudioEngine::SetSfxVolumeLevel(float volume) {
    sfxVolume_ = ClampFloat(volume, 0.0f, 1.0f);
}

}  // namespace sr
