#pragma once

#include "raylib.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace sr {

enum class SoundId : std::size_t {
    GunP9 = 0,
    GunSmg,
    GunAr,
    GunShotgun,
    GunDmr,
    GunRevolver,
    HitPaper,
    HitBullseye,
    HitBonus,
    MissThud,
    DryFire,
    ReloadStart,
    ReloadFinish,
    UiHover,
    UiClick,
    CountdownTick,
    TypewriterKey,
    StampThud,
    StreakUp,
    Count
};

class AudioEngine {
public:
    AudioEngine() = default;
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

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
    void ToggleSfx();
    void SetMasterVolumeLevel(float volume);
    void SetMusicVolumeLevel(float volume);
    void SetSfxVolumeLevel(float volume);

    [[nodiscard]] bool IsAudioReady() const noexcept { return audioReady_; }
    [[nodiscard]] bool IsMenuMusicLoaded() const noexcept { return menuMusicLoaded_; }
    [[nodiscard]] bool IsMenuMusicPlaying() const noexcept { return menuMusicPlaying_; }
    [[nodiscard]] bool IsMusicLoaded() const noexcept { return musicLoaded_; }
    [[nodiscard]] bool IsMusicMuted() const noexcept { return musicMuted_; }
    [[nodiscard]] bool IsMusicPlaying() const noexcept { return musicPlaying_; }
    [[nodiscard]] bool IsSfxEnabled() const noexcept { return sfxEnabled_; }
    [[nodiscard]] float MasterVolume() const noexcept { return masterVolume_; }
    [[nodiscard]] float MusicVolume() const noexcept { return musicVolume_; }
    [[nodiscard]] float SfxVolume() const noexcept { return sfxVolume_; }
    [[nodiscard]] const std::string& MusicStatus() const noexcept { return musicStatus_; }

private:
    static constexpr std::size_t kSoundCount = static_cast<std::size_t>(SoundId::Count);
    static constexpr std::size_t kPolyphony = 4;

    struct SoundSlot {
        Sound base{};
        std::array<Sound, kPolyphony> aliases{};
        std::size_t cursor = 0;
        float baseVolume = 1.0f;
        bool loaded = false;
    };

    void SynthesizeAll();
    void LoadFromPcm(SoundId id, const short* samples, std::size_t sampleCount, int sampleRate, float baseVolume);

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
    Music menuMusic_{};
    Music endScreenMusic_{};
    std::string musicStatus_{"Music not supplied: assets/gta6_theme.mp3"};
    std::array<SoundSlot, kSoundCount> slots_{};
    std::uint32_t jitterRng_ = 0x51a7c3d9u;
};

}  // namespace sr
