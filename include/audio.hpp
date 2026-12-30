// ============================================================================
// audio.hpp — Sound Effects Synthesizer and Background Music Player
// ============================================================================
// This header declares AudioEngine, which manages:
//   - Synthesized sound effects (gunshots, hits, reloads, explosions, UI clicks)
//   - Looping MP3 music streams for the Main Menu and End Clipboard screen
//   - Master / Music / SFX volume sliders and mute toggles
// ============================================================================

#pragma once

#include "raylib.h"
#include <string>

namespace sr {

// Every synthesized sound effect has its own ID (used as an index into slots_[])
enum SoundId {
    SND_GUN_P9 = 0,
    SND_GUN_SMG,
    SND_GUN_AR,
    SND_GUN_SHOTGUN,
    SND_GUN_DMR,
    SND_GUN_REVOLVER,
    SND_HIT_PAPER,
    SND_HIT_BULLSEYE,
    SND_HIT_BONUS,
    SND_MISS_THUD,
    SND_DRY_FIRE,
    SND_RELOAD_START,
    SND_RELOAD_FINISH,
    SND_UI_HOVER,
    SND_UI_CLICK,
    SND_COUNTDOWN_TICK,
    SND_TYPEWRITER_KEY,
    SND_STAMP_THUD,
    SND_STREAK_UP,
    SND_ARMOR_CLANG,
    SND_ARMOR_BREAK,
    SND_HOSTAGE_PENALTY,
    SND_ACTIVE_RELOAD_OK,
    SND_RELOAD_JAM,
    SND_LIFE_LOST,
    SND_EXPLOSION,
    SND_BULLET_TIME,
    SND_BOSS_ALARM,
    SND_COUNT
};

// Number of overlapping copies per sound (so rapid gunshots don't cut each other off)
const int kAudioPolyphony = 4;

// Holds one sound effect plus 4 playable aliases that share the same audio buffer
struct SoundSlot {
    Sound base = {};
    Sound aliases[kAudioPolyphony] = {};
    int cursor = 0;
    float baseVolume = 1.0f;
    bool loaded = false;
};

class AudioEngine {
public:
    AudioEngine() = default;

    ~AudioEngine() {
        Shutdown();
    }

    // Initialization and cleanup
    void Init(bool noAudio,
              const std::string& musicPath,
              const std::string& menuMusicPath,
              bool startMuted,
              bool sfxEnabled);
    void Shutdown();

    // Playing sound effects and background music
    void Play(SoundId id, float pitchJitter = 0.04f, float volumeScale = 1.0f);
    void PlayPitched(SoundId id, float basePitch, float pitchJitter = 0.02f, float volumeScale = 1.0f);
    void PlayWeaponFire(int gunIndex);

    void StartMenuMusic();
    void StopMenuMusic();
    void StartResultsMusic();
    void StopResultsMusic();
    void UpdateMusic();

    // Volume and mute controls
    void ToggleMusicMute();

    void ToggleSfx() {
        sfxEnabled_ = !sfxEnabled_;
    }

    void SetMasterVolumeLevel(float volume);
    void SetMusicVolumeLevel(float volume);
    void SetSfxVolumeLevel(float volume);

    // Getters
    bool IsMusicMuted() const { return musicMuted_; }
    bool IsSfxEnabled() const { return sfxEnabled_; }
    float MasterVolume() const { return masterVolume_; }
    float MusicVolume() const { return musicVolume_; }
    float SfxVolume() const { return sfxVolume_; }
    const std::string& MusicStatus() const { return musicStatus_; }

private:
    void SynthesizeAll();
    void LoadAndFreePcm(SoundId id, short* samples, int sampleCount, float baseVolume);

    bool audioReady_ = false;
    bool menuMusicLoaded_ = false;
    bool menuMusicPlaying_ = false;
    bool musicLoaded_ = false;
    bool musicMuted_ = false;
    bool musicPlaying_ = false;
    bool sfxEnabled_ = true;

    float masterVolume_ = 1.0f;
    float musicVolume_ = 0.65f;
    float sfxVolume_ = 1.0f;

    Music menuMusic_ = {};
    Music endScreenMusic_ = {};
    std::string musicStatus_ = "Music not supplied: assets/gta6_theme.mp3";

    SoundSlot slots_[SND_COUNT];
    unsigned int jitterRng_ = 0x51a7c3d9u;
};

}  // namespace sr
