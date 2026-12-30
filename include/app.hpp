// ============================================================================
// app.hpp — Main Application Controller (Connects Input, Logic, Audio, and UI)
// ============================================================================
// Class App is the "conductor" of the whole game. It owns:
//   - The active GameState (which of the 7 screens is showing)
//   - All loaded fonts and PNG textures
//   - The 6 helper subsystems: Session, RunHistory, AudioEngine, VfxManager,
//     InstructorCoach, and VideoBackground
//   - Button/panel rectangles shared between click detection and screen drawing
// ============================================================================

#pragma once

#include "audio.hpp"
#include "instructor.hpp"
#include "range_model.hpp"
#include "vfx.hpp"
#include "video_bg.hpp"
#include "raylib.h"
#include <string>

namespace sr {

// Maximum number of typed keyboard characters captured in a single frame
const int kMaxInputChars = 64;

// Enum-indexed Texture Array: each image loaded from assets/ has an ID here
enum TextureId {
    TEX_INSTRUCTOR = 0,
    TEX_INSTRUCTOR_AVATAR,
    TEX_CLUB_LOGO,
    TEX_ANEEQ_LOGO,
    TEX_UNIT_BADGE,
    TEX_FORCE_BADGE,
    TEX_STAMP_PASSED,
    TEX_STAMP_TRY_AGAIN,
    TEX_SETTINGS_ICON,
    TEX_GUN_VAULT_BG,
    TEX_TARGET,
    TEX_GUN_0,
    TEX_GUN_1,
    TEX_GUN_2,
    TEX_GUN_3,
    TEX_GUN_4,
    TEX_GUN_5,
    TEX_RANK_RECRUIT,
    TEX_RANK_MARKSMAN,
    TEX_RANK_SHARPSHOOTER,
    TEX_RANK_EXPERT,
    TEX_COUNT
};

// Snapshot of all mouse and keyboard actions collected once per frame
struct Input {
    Vector2 mouse = {};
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
    int characterCount = 0;
    int characters[kMaxInputChars] = {};
};

class App {
public:
    App() = default;

    ~App() {
        Shutdown();
    }

    // Core frame-loop entry points (called from src/main.cpp)
    void Init(bool noAudio, const std::string& musicOverride);
    void Shutdown();
    Input PollInput(Rectangle viewport) const;
    void Update(const Input& input, float deltaSeconds);
    void Draw(Rectangle viewport);

    // Viewport, camera, and state transitions
    Camera2D MakeCamera(Vector2 shakeOffset = {0.0f, 0.0f}) const;
    void BeginViewportScissor() const;
    void BeginLogicalScissor(float x, float y, float width, float height) const;
    void StartSession();
    void CompleteSession();
    void ChangeState(GameState nextState);
    void ToggleFullscreenMode();

    static bool FindAsset(const std::string& relativePath, std::string& outPath);

    // Focus indices used for keyboard navigation on the Terms & Name screen
    static const int kTermsFocusSelectAll = kTermCount;
    static const int kTermsFocusName = kTermsFocusSelectAll + 1;
    static const int kTermsFocusProceed = kTermsFocusName + 1;
    static const int kTermsFocusCount = kTermsFocusProceed + 1;

    // ------------------------------------------------------------------------
    // Shared UI Layout Rectangles (used by both Update click checks and Draw)
    // ------------------------------------------------------------------------
    static Rectangle MainButtonRect(int index) {
        return {38.0f, 274.0f + 64.0f * index, 434.0f, 52.0f};
    }

    static Rectangle MainLeaderboardRect() {
        return {492.0f, 34.0f, 330.0f, 594.0f};
    }

    static Rectangle MainSettingsIconRect() {
        return {1206.0f, 34.0f, 54.0f, 54.0f};
    }

    static Rectangle SettingsModalRect() {
        return {330.0f, 76.0f, 620.0f, 568.0f};
    }

    static Rectangle SettingsCloseXRect() {
        return {904.0f, 90.0f, 32.0f, 32.0f};
    }

    static Rectangle SettingsSliderMinusRect(int row) {
        return {364.0f, 168.0f + row * 72.0f, 34.0f, 30.0f};
    }

    static Rectangle SettingsSliderTrackRect(int row) {
        return {408.0f, 176.0f + row * 72.0f, 464.0f, 14.0f};
    }

    static Rectangle SettingsSliderPlusRect(int row) {
        return {882.0f, 168.0f + row * 72.0f, 34.0f, 30.0f};
    }

    static Rectangle SettingsToggleRect(int index) {
        float x = 650.0f;
        if (index % 2 == 0) {
            x = 364.0f;
        }
        float y = 378.0f + (index / 2) * 48.0f;
        return {x, y, 266.0f, 36.0f};
    }

    static Rectangle SettingsEraseLeaderboardRect() {
        return {650.0f, 474.0f, 266.0f, 36.0f};
    }

    static Rectangle SettingsResetRect() {
        return {364.0f, 572.0f, 210.0f, 46.0f};
    }

    static Rectangle SettingsDoneRect() {
        return {604.0f, 572.0f, 312.0f, 46.0f};
    }

    static Rectangle HowToPlayBackRect() {
        return {1082.0f, 622.0f, 156.0f, 44.0f};
    }

    static Rectangle TermsRowRect(int index) {
        return {132.0f, 110.0f + 77.0f * index, 1016.0f, 69.0f};
    }

    static Rectangle TermsSelectAllRect() {
        return {958.0f, 497.0f, 190.0f, 36.0f};
    }

    static Rectangle TermsMusicToggleRect() {
        return {796.0f, 634.0f, 174.0f, 30.0f};
    }

    static Rectangle TermsSfxToggleRect() {
        return {980.0f, 634.0f, 150.0f, 30.0f};
    }

    static Rectangle NameInputRect() {
        return {140.0f, 544.0f, 620.0f, 76.0f};
    }

    static Rectangle ProceedButtonRect() {
        return {800.0f, 548.0f, 330.0f, 68.0f};
    }

    static Rectangle VaultModePillRect(int index) {
        return {24.0f + index * 138.0f, 16.0f, 132.0f, 32.0f};
    }

    static Rectangle VaultMusicToggleRect() {
        return {732.0f, 16.0f, 148.0f, 32.0f};
    }

    static Rectangle VaultSfxToggleRect() {
        return {888.0f, 16.0f, 130.0f, 32.0f};
    }

    static Rectangle VaultInfiniteAmmoRect() {
        return {1026.0f, 16.0f, 230.0f, 32.0f};
    }

    static Rectangle VaultNightOpsRect() {
        return {1042.0f, 612.0f, 212.0f, 62.0f};
    }

    static Rectangle VaultLoadoutPanelRect() {
        return {576.0f, 612.0f, 456.0f, 62.0f};
    }

    static Rectangle VaultFinishRect() {
        return {584.0f, 639.0f, 144.0f, 28.0f};
    }

    static Rectangle VaultLaserRect() {
        return {734.0f, 639.0f, 134.0f, 28.0f};
    }

    static Rectangle VaultReticleRect() {
        return {874.0f, 639.0f, 150.0f, 28.0f};
    }

    static Rectangle VaultCardRect(int index) {
        int col = index % 3;
        int row = index / 3;
        return {26.0f + 420.0f * col, 58.0f + 278.0f * row, 400.0f, 268.0f};
    }

    static Rectangle ClipboardTabRect(int index) {
        const float tabX[4] = {190.0f, 385.0f, 580.0f, 895.0f};
        const float tabWidth[4] = {180.0f, 180.0f, 290.0f, 235.0f};
        return {tabX[index], 671.0f, tabWidth[index], 39.0f};
    }

    static Rectangle EndingButtonRect(int index) {
        if (index == 0) {
            return {355.0f, 393.0f, 370.0f, 58.0f};
        }
        return {747.0f, 393.0f, 178.0f, 58.0f};
    }

    static Rectangle PauseButtonRect(int index) {
        return {470.0f, 250.0f + index * 58.0f, 340.0f, 46.0f};
    }

    // ------------------------------------------------------------------------
    // Read-Only Getters (used by Draw functions so they can't mutate game state)
    // ------------------------------------------------------------------------
    bool ShouldExit() const { return exitProgram_; }
    DrillMode SelectedDrill() const { return selectedDrill_; }
    bool IsFreePracticeMode() const { return isFreePractice_; }
    bool IsPaused() const { return paused_; }
    const bool* TermsChecked() const { return termsChecked_; }
    const std::string& PlayerName() const { return playerName_; }
    int SelectedGunIndex() const { return selectedGunIndex_; }
    const Gun& SelectedGun() const { return kGuns[selectedGunIndex_]; }
    int MenuFocus() const { return menuFocus_; }
    int TermsFocus() const { return termsFocus_; }
    float Elapsed() const { return elapsed_; }
    float ClipboardElapsed() const { return clipboardElapsed_; }
    float DisplayScore() const { return displayScore_; }
    Vector2 Mouse() const { return mouse_; }
    bool InfiniteAmmoPref() const { return infiniteAmmoPref_; }
    bool NightOpsPref() const { return nightOpsPref_; }
    GunFinish ActiveGunFinish() const { return history_.GunMastery(selectedGunIndex_).finish; }
    bool IsActiveGunLaserEquipped() const { return history_.IsGunLaserEquipped(selectedGunIndex_); }
    ReticleStyle ActiveReticleStyle() const { return history_.EquippedReticle(); }
    const std::string& LastRunUnlockBanner() const { return lastRunUnlockBanner_; }
    int RunPbTarget() const { return runPbTarget_; }
    int RunTop1Target() const { return runTop1Target_; }
    const std::string& RunTop1Name() const { return runTop1Name_; }
    bool HasLightMap() const { return hasLightMap_; }
    const RenderTexture2D& LightMap() const { return lightMap_; }
    bool IsSettingsOpen() const { return settingsOpen_; }
    bool IsConfirmingEraseLeaderboard() const { return confirmEraseLeaderboard_; }
    int ActiveSettingsSlider() const { return activeSettingsSlider_; }
    bool IsFullscreenMode() const { return isFullscreen_; }

    // Access to helper subsystems and loaded graphics assets
    const Session& CurrentSession() const { return session_; }
    const RunHistory& History() const { return history_; }
    const AudioEngine& Audio() const { return audio_; }
    const VfxManager& Vfx() const { return vfx_; }
    const InstructorCoach& Instructor() const { return instructor_; }
    const Font& RegularFont() const { return font_; }
    const Font& BoldFont() const { return bold_; }
    bool HasTexture(TextureId id) const { return hasTex_[id]; }
    const Texture2D& GetTexture(TextureId id) const { return textures_[id]; }
    const Texture2D* GunTexture(int gunIndex) const;
    bool HasMenuVideoTexture() const { return hasMenuVideoTex_; }
    const Texture2D& MenuVideoTexture() const { return menuVideoTex_; }

private:
    void SaveProgress() const;
    void ApplySettingsSlider(int row, float value);
    float ReadSettingsSlider(int row) const;
    void UpdateMainMenu(const Input& input);
    void UpdateTerms(const Input& input);
    void UpdateVault(const Input& input);
    void UpdateRange(const Input& input, float deltaSeconds);
    void UpdateClipboard(const Input& input, float deltaSeconds);
    void UpdateNightOpsLightMap();

    // Active screen and gameplay options
    GameState state_ = STATE_MAIN_MENU;
    DrillMode selectedDrill_ = DRILL_EVALUATION;
    bool exitProgram_ = false;
    bool isFreePractice_ = false;
    bool paused_ = false;
    bool infiniteAmmoPref_ = false;
    bool nightOpsPref_ = false;

    // Settings modal & window state
    bool settingsOpen_ = false;
    bool confirmEraseLeaderboard_ = false;
    bool isFullscreen_ = false;
    bool wasMaximizedBeforeFs_ = false;
    int activeSettingsSlider_ = -1;
    int savedWindowW_ = kScreenWidth;
    int savedWindowH_ = kScreenHeight;
    Vector2 savedWindowPos_ = {100.0f, 80.0f};

    // Session & clipboard runtime flags
    bool triggerArmed_ = false;
    bool stampSoundPlayed_ = false;
    bool initialized_ = false;
    bool announcedPbBeat_ = false;
    bool announcedTop1Beat_ = false;
    bool hasLightMap_ = false;

    int runPbTarget_ = 0;
    int runTop1Target_ = 0;
    std::string runTop1Name_;
    std::string lastRunUnlockBanner_;
    RenderTexture2D lightMap_ = {};

    // Selection, timers, and input state
    int selectedGunIndex_ = 0;
    int menuFocus_ = 0;
    int termsFocus_ = kTermsFocusName;
    int lastTypedChars_ = 0;
    Vector2 mouse_ = {-30.0f, -30.0f};
    Rectangle viewport_ = {0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)};
    float elapsed_ = 0.0f;
    float clipboardElapsed_ = 0.0f;
    float displayScore_ = 0.0f;
    unsigned int nextSeed_ = 0;
    bool termsChecked_[kTermCount] = {};
    std::string playerName_;
    std::string savePath_ = "shooting_range_save.cfg";

    // The 6 core helper subsystems
    Session session_;
    RunHistory history_;
    AudioEngine audio_;
    VfxManager vfx_;
    InstructorCoach instructor_;
    VideoBackground menuVideo_;

    // Loaded fonts, menu video texture, and PNG textures
    Font font_ = {};
    Font bold_ = {};
    bool ownsFont_ = false;
    bool ownsBold_ = false;
    bool hasMenuVideoTex_ = false;
    Texture2D menuVideoTex_ = {};
    Texture2D textures_[TEX_COUNT] = {};
    bool hasTex_[TEX_COUNT] = {};
};

// ----------------------------------------------------------------------------
// Screen Drawing Functions (implemented in src/screens.cpp and src/clipboard.cpp)
// ----------------------------------------------------------------------------
void DrawMainMenu(const App& app);
void DrawHowToPlay(const App& app);
void DrawTermsAndName(const App& app);
void DrawGunVault(const App& app);
void DrawShootingRange(const App& app);
void DrawEndClipboard(const App& app);
void DrawEndingScreen(const App& app);

}  // namespace sr
