#pragma once

#include "audio.hpp"
#include "instructor.hpp"
#include "range_model.hpp"
#include "vfx.hpp"
#include "video_bg.hpp"
#include "raylib.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace sr {

struct Input {
    Vector2 mouse{};
    bool clicked = false;
    bool held = false;
    bool rightClicked = false;
    bool enter = false;
    bool escape = false;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool tab = false;
    bool space = false;
    bool backspace = false;
    bool retry = false;
    bool next = false;
    bool mute = false;
    bool toggleSfx = false;
    bool pause = false;
    bool toggleFullscreen = false;
    bool fullscreenKey = false;
    int numberKey = -1;
    std::vector<int> characters;
};

class App {
public:
    App();
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    void Init(bool noAudio, const std::string& musicOverride);
    void Shutdown();

    Input PollInput(Rectangle viewport) const;
    void Update(const Input& input, float dt);
    void Draw(Rectangle viewport);

    [[nodiscard]] Camera2D MakeCamera(Vector2 shakeOffset = {0.0f, 0.0f}) const noexcept;
    void BeginViewportScissor() const noexcept;
    void BeginLogicalScissor(float x, float y, float width, float height) const noexcept;

    void StartSession();
    void CompleteSession();
    void ChangeState(GameState nextState);
    void ToggleFullscreenMode();

    static bool FindAsset(const std::string& relativePath, std::string& outPath);

    static Rectangle MainButtonRect(int index);
    static Rectangle MainSettingsIconRect();
    static Rectangle SettingsModalRect();
    static Rectangle SettingsCloseXRect();
    static Rectangle SettingsSliderMinusRect(int row);
    static Rectangle SettingsSliderTrackRect(int row);
    static Rectangle SettingsSliderPlusRect(int row);
    static Rectangle SettingsToggleRect(int index);
    static Rectangle SettingsResetRect();
    static Rectangle SettingsDoneRect();
    static constexpr int kTermsFocusSelectAll = static_cast<int>(kTermCount);
    static constexpr int kTermsFocusName = kTermsFocusSelectAll + 1;
    static constexpr int kTermsFocusProceed = kTermsFocusName + 1;
    static constexpr int kTermsFocusCount = kTermsFocusProceed + 1;

    static Rectangle TermsRowRect(int index);
    static Rectangle TermsSelectAllRect();
    static Rectangle TermsMusicToggleRect();
    static Rectangle TermsSfxToggleRect();
    static Rectangle NameInputRect();
    static Rectangle ProceedButtonRect();
    static Rectangle VaultModePillRect(int index);
    static Rectangle VaultMusicToggleRect();
    static Rectangle VaultSfxToggleRect();
    static Rectangle VaultCardRect(int index);
    static Rectangle VaultInfiniteAmmoRect();
    static Rectangle ClipboardTabRect(int index);
    static Rectangle EndingButtonRect(int index);
    static Rectangle PauseButtonRect(int index);

    [[nodiscard]] GameState State() const noexcept { return state_; }
    [[nodiscard]] bool ShouldExit() const noexcept { return exitProgram_; }
    [[nodiscard]] DrillMode SelectedDrill() const noexcept { return selectedDrill_; }
    [[nodiscard]] bool IsFreePractice() const noexcept { return isFreePractice_; }
    [[nodiscard]] bool IsPaused() const noexcept { return paused_; }
    [[nodiscard]] const std::array<bool, kTermCount>& TermsChecked() const noexcept { return termsChecked_; }
    [[nodiscard]] const std::string& PlayerName() const noexcept { return playerName_; }
    [[nodiscard]] int SelectedGunIndex() const noexcept { return selectedGunIndex_; }
    [[nodiscard]] const Gun& SelectedGun() const noexcept { return kGuns[static_cast<std::size_t>(selectedGunIndex_)]; }
    [[nodiscard]] int MenuFocus() const noexcept { return menuFocus_; }
    [[nodiscard]] int TermsFocus() const noexcept { return termsFocus_; }
    [[nodiscard]] float Elapsed() const noexcept { return elapsed_; }
    [[nodiscard]] float ClipboardElapsed() const noexcept { return clipboardElapsed_; }
    [[nodiscard]] float DisplayScore() const noexcept { return displayScore_; }
    [[nodiscard]] Vector2 Mouse() const noexcept { return mouse_; }
    [[nodiscard]] bool InfiniteAmmoPref() const noexcept { return infiniteAmmoPref_; }
    [[nodiscard]] bool IsSettingsOpen() const noexcept { return settingsOpen_; }
    [[nodiscard]] int ActiveSettingsSlider() const noexcept { return activeSettingsSlider_; }
    [[nodiscard]] bool IsFullscreenMode() const noexcept { return isFullscreen_; }

    [[nodiscard]] const Session& CurrentSession() const noexcept { return session_; }
    [[nodiscard]] const RunHistory& History() const noexcept { return history_; }
    [[nodiscard]] const AudioEngine& Audio() const noexcept { return audio_; }
    [[nodiscard]] const VfxManager& Vfx() const noexcept { return vfx_; }
    [[nodiscard]] const InstructorCoach& Instructor() const noexcept { return instructor_; }
    [[nodiscard]] const Font& RegularFont() const noexcept { return font_; }
    [[nodiscard]] const Font& BoldFont() const noexcept { return bold_; }
    [[nodiscard]] const Texture2D& InstructorTexture() const noexcept { return instructorTex_; }
    [[nodiscard]] bool HasInstructorTexture() const noexcept { return hasInstructorTex_; }
    [[nodiscard]] const Texture2D& InstructorAvatarTexture() const noexcept { return instructorAvatarTex_; }
    [[nodiscard]] bool HasInstructorAvatarTexture() const noexcept { return hasInstructorAvatarTex_; }
    [[nodiscard]] const Texture2D& ClubLogoTexture() const noexcept { return clubLogoTex_; }
    [[nodiscard]] bool HasClubLogoTexture() const noexcept { return hasClubLogoTex_; }
    [[nodiscard]] const Texture2D& AneeqLogoTexture() const noexcept { return aneeqLogoTex_; }
    [[nodiscard]] bool HasAneeqLogoTexture() const noexcept { return hasAneeqLogoTex_; }
    [[nodiscard]] const Texture2D& UnitBadgeTexture() const noexcept { return unitBadgeTex_; }
    [[nodiscard]] bool HasUnitBadgeTexture() const noexcept { return hasUnitBadgeTex_; }
    [[nodiscard]] const Texture2D& ForceBadgeTexture() const noexcept { return forceBadgeTex_; }
    [[nodiscard]] bool HasForceBadgeTexture() const noexcept { return hasForceBadgeTex_; }
    [[nodiscard]] const Texture2D& StampPassedTexture() const noexcept { return stampPassedTex_; }
    [[nodiscard]] bool HasStampPassedTexture() const noexcept { return hasStampPassedTex_; }
    [[nodiscard]] const Texture2D& StampTryAgainTexture() const noexcept { return stampTryAgainTex_; }
    [[nodiscard]] bool HasStampTryAgainTexture() const noexcept { return hasStampTryAgainTex_; }
    [[nodiscard]] const Texture2D& SettingsIconTexture() const noexcept { return settingsIconTex_; }
    [[nodiscard]] bool HasSettingsIconTexture() const noexcept { return hasSettingsIconTex_; }
    [[nodiscard]] const Texture2D& MenuVideoTexture() const noexcept { return menuVideoTex_; }
    [[nodiscard]] bool HasMenuVideoTexture() const noexcept { return hasMenuVideoTex_; }
    [[nodiscard]] const Texture2D& GunVaultBgTexture() const noexcept { return gunVaultBgTex_; }
    [[nodiscard]] bool HasGunVaultBgTexture() const noexcept { return hasGunVaultBgTex_; }
    [[nodiscard]] const Texture2D& TargetTexture() const noexcept { return targetTex_; }
    [[nodiscard]] bool HasTargetTexture() const noexcept { return hasTargetTex_; }
    [[nodiscard]] const Texture2D* GunTexture(int index) const noexcept;

private:
    void SaveProgress() const;

    void UpdateMainMenu(const Input& input);
    void UpdateTerms(const Input& input);
    void UpdateVault(const Input& input);
    void UpdateRange(const Input& input, float dt);
    void UpdateClipboard(const Input& input, float dt);

    GameState state_ = GameState::MainMenu;
    bool exitProgram_ = false;
    DrillMode selectedDrill_ = DrillMode::Evaluation;
    bool isFreePractice_ = false;
    bool paused_ = false;
    bool infiniteAmmoPref_ = false;
    bool settingsOpen_ = false;
    int activeSettingsSlider_ = -1;
    bool isFullscreen_ = false;
    bool wasMaximizedBeforeFs_ = false;
    Vector2 savedWindowPos_{100.0f, 80.0f};
    int savedWindowW_ = kScreenWidth;
    int savedWindowH_ = kScreenHeight;

    std::array<bool, kTermCount> termsChecked_{};
    std::string playerName_;

    int selectedGunIndex_ = 0;
    int menuFocus_ = 0;
    int termsFocus_ = kTermsFocusName;
    bool triggerArmed_ = false;

    float elapsed_ = 0.0f;
    float clipboardElapsed_ = 0.0f;
    float displayScore_ = 0.0f;
    int lastTypedChars_ = 0;
    bool stampSoundPlayed_ = false;
    std::uint32_t nextSeed_ = 0;
    Vector2 mouse_{-30.0f, -30.0f};
    Rectangle viewport_{0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)};

    Session session_;
    RunHistory history_;
    AudioEngine audio_;
    VfxManager vfx_;
    InstructorCoach instructor_;

    Font font_{};
    Font bold_{};
    bool ownsFont_ = false;
    bool ownsBold_ = false;
    Texture2D instructorTex_{};
    bool hasInstructorTex_ = false;
    Texture2D instructorAvatarTex_{};
    bool hasInstructorAvatarTex_ = false;
    Texture2D clubLogoTex_{};
    bool hasClubLogoTex_ = false;
    Texture2D aneeqLogoTex_{};
    bool hasAneeqLogoTex_ = false;
    Texture2D unitBadgeTex_{};
    bool hasUnitBadgeTex_ = false;
    Texture2D forceBadgeTex_{};
    bool hasForceBadgeTex_ = false;
    Texture2D stampPassedTex_{};
    bool hasStampPassedTex_ = false;
    Texture2D stampTryAgainTex_{};
    bool hasStampTryAgainTex_ = false;
    Texture2D settingsIconTex_{};
    bool hasSettingsIconTex_ = false;
    VideoBackground menuVideo_;
    Texture2D menuVideoTex_{};
    bool hasMenuVideoTex_ = false;
    Texture2D gunVaultBgTex_{};
    bool hasGunVaultBgTex_ = false;
    Texture2D targetTex_{};
    bool hasTargetTex_ = false;
    std::array<Texture2D, kGunCount> gunTextures_{};
    std::array<bool, kGunCount> hasGunTexture_{};
    bool initialized_ = false;
    std::string savePath_{"shooting_range_save.cfg"};
};

void DrawMainMenu(const App& app);
void DrawHowToPlay(const App& app);
void DrawTermsAndName(const App& app);
void DrawGunVault(const App& app);
void DrawShootingRange(const App& app);
void DrawEndClipboard(const App& app);
void DrawEndingScreen(const App& app);

}  // namespace sr
