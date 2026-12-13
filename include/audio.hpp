#pragma once

#include "raylib.h"
#include <string>

namespace sr {

enum SoundId {
    SND_GUN_P9 = 0, SND_GUN_SMG, SND_GUN_AR, SND_GUN_SHOTGUN, SND_GUN_DMR, SND_GUN_REVOLVER,
    SND_HIT_PAPER, SND_HIT_BULLSEYE, SND_HIT_BONUS, SND_MISS_THUD, SND_DRY_FIRE,
    SND_RELOAD_START, SND_RELOAD_FINISH, SND_UI_HOVER, SND_UI_CLICK,
    SND_COUNTDOWN_TICK, SND_TYPEWRITER_KEY, SND_STAMP_THUD, SND_STREAK_UP, SND_COUNT
};

const int kAudioPolyphony = 4;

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
    ~AudioEngine() { Shutdown(); }

    void Init(bool noAudio, const std::string& musicPath, const std::string& menuMusicPath,
              bool startMuted, bool sfxEnabled);
    void Shutdown();

    void Play(SoundId id, float pitchJitter = 0.04f, float volumeScale = 1.0f);
    void PlayWeaponFire(int gunIndex);
    void StartMenuMusic();
    void StopMenuMusic();
    void StartResultsMusic();
    void StopResultsMusic();
    void UpdateMusic();

    void ToggleMusicMute();
    void ToggleSfx() { sfxEnabled_ = !sfxEnabled_; }
    void SetMasterVolumeLevel(float volume);
    void SetMusicVolumeLevel(float volume);
    void SetSfxVolumeLevel(float volume);

    bool IsMusicMuted() const { return musicMuted_; }
    bool IsSfxEnabled() const { return sfxEnabled_; }
    float MasterVolume() const { return masterVolume_; }
    float MusicVolume() const { return musicVolume_; }
    float SfxVolume() const { return sfxVolume_; }
    const std::string& MusicStatus() const { return musicStatus_; }

private:
    void SynthesizeAll();
    void LoadAndFreePcm(SoundId id, short* samples, int sampleCount, float baseVolume);

    bool audioReady_ = false, menuMusicLoaded_ = false, menuMusicPlaying_ = false;
    bool musicLoaded_ = false, musicMuted_ = false, musicPlaying_ = false, sfxEnabled_ = true;
    float masterVolume_ = 1.0f, musicVolume_ = 0.65f, sfxVolume_ = 1.0f;
    Music menuMusic_ = {}, endScreenMusic_ = {};
    std::string musicStatus_ = "Music not supplied: assets/gta6_theme.mp3";
    SoundSlot slots_[SND_COUNT];
    unsigned int jitterRng_ = 0x51a7c3d9u;
};

}  // namespace sr
