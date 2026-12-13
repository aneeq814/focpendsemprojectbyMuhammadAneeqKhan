#pragma once

#include "audio.hpp"
#include "instructor.hpp"
#include "range_model.hpp"
#include "vfx.hpp"
#include "video_bg.hpp"
#include "raylib.h"
#include <string>

namespace sr {

const int kMaxInputChars = 64;

// Enum-indexed Texture Array replaces 17 repetitive Texture2D/bool fields (Lectures 25 & 36)
enum TextureId {
    TEX_INSTRUCTOR = 0, TEX_INSTRUCTOR_AVATAR, TEX_CLUB_LOGO, TEX_ANEEQ_LOGO,
    TEX_UNIT_BADGE, TEX_FORCE_BADGE, TEX_STAMP_PASSED, TEX_STAMP_TRY_AGAIN,
    TEX_SETTINGS_ICON, TEX_GUN_VAULT_BG, TEX_TARGET,
    TEX_GUN_0, TEX_GUN_1, TEX_GUN_2, TEX_GUN_3, TEX_GUN_4, TEX_GUN_5,
    TEX_COUNT
};

struct Input {
    Vector2 mouse = {};
    bool clicked = false, held = false, rightClicked = false;
    bool enter = false, escape = false, left = false, right = false, up = false, down = false;
    bool tab = false, space = false, backspace = false, retry = false, next = false;
    bool mute = false, toggleSfx = false, pause = false, toggleFullscreen = false, fullscreenKey = false;
    int numberKey = -1, characterCount = 0;
    int characters[kMaxInputChars] = {};
};

class App {
public:
    App() = default;
    ~App() { Shutdown(); }

    void Init(bool noAudio, const std::string& musicOverride);
    void Shutdown();
    Input PollInput(Rectangle viewport) const;
    void Update(const Input& input, float dt);
    void Draw(Rectangle viewport);

    Camera2D MakeCamera(Vector2 shakeOffset = {0.0f, 0.0f}) const;
    void BeginViewportScissor() const;
    void BeginLogicalScissor(float x, float y, float width, float height) const;
    void StartSession();
    void CompleteSession();
    void ChangeState(GameState nextState);
    void ToggleFullscreenMode();

    static bool FindAsset(const std::string& relativePath, std::string& outPath);

    static const int kTermsFocusSelectAll = kTermCount;
    static const int kTermsFocusName = kTermsFocusSelectAll + 1;
    static const int kTermsFocusProceed = kTermsFocusName + 1;
    static const int kTermsFocusCount = kTermsFocusProceed + 1;

    static Rectangle MainButtonRect(int i) { return {38.0f, 274.0f + 64.0f * i, 434.0f, 52.0f}; }
    static Rectangle MainLeaderboardRect() { return {492.0f, 34.0f, 330.0f, 594.0f}; }
    static Rectangle MainSettingsIconRect() { return {1206.0f, 34.0f, 54.0f, 54.0f}; }
    static Rectangle SettingsModalRect() { return {330.0f, 96.0f, 620.0f, 528.0f}; }
    static Rectangle SettingsCloseXRect() { return {904.0f, 110.0f, 32.0f, 32.0f}; }
    static Rectangle SettingsSliderMinusRect(int r) { return {364.0f, 188.0f + r * 72.0f, 34.0f, 30.0f}; }
    static Rectangle SettingsSliderTrackRect(int r) { return {408.0f, 196.0f + r * 72.0f, 464.0f, 14.0f}; }
    static Rectangle SettingsSliderPlusRect(int r) { return {882.0f, 188.0f + r * 72.0f, 34.0f, 30.0f}; }
    static Rectangle SettingsToggleRect(int i) { return {(i % 2 == 0) ? 364.0f : 650.0f, 398.0f + (i / 2) * 48.0f, 266.0f, 36.0f}; }
    static Rectangle SettingsResetRect() { return {364.0f, 548.0f, 210.0f, 46.0f}; }
    static Rectangle SettingsDoneRect() { return {604.0f, 548.0f, 312.0f, 46.0f}; }
    static Rectangle TermsRowRect(int i) { return {132.0f, 110.0f + 77.0f * i, 1016.0f, 69.0f}; }
    static Rectangle TermsSelectAllRect() { return {958.0f, 497.0f, 190.0f, 36.0f}; }
    static Rectangle TermsMusicToggleRect() { return {796.0f, 634.0f, 174.0f, 30.0f}; }
    static Rectangle TermsSfxToggleRect() { return {980.0f, 634.0f, 150.0f, 30.0f}; }
    static Rectangle NameInputRect() { return {140.0f, 544.0f, 620.0f, 76.0f}; }
    static Rectangle ProceedButtonRect() { return {800.0f, 548.0f, 330.0f, 68.0f}; }
    static Rectangle VaultModePillRect(int i) { return {26.0f + i * 176.0f, 16.0f, 168.0f, 32.0f}; }
    static Rectangle VaultMusicToggleRect() { return {744.0f, 16.0f, 152.0f, 32.0f}; }
    static Rectangle VaultSfxToggleRect() { return {904.0f, 16.0f, 134.0f, 32.0f}; }
    static Rectangle VaultInfiniteAmmoRect() { return {1048.0f, 16.0f, 206.0f, 32.0f}; }
    static Rectangle VaultCardRect(int i) { return {26.0f + 420.0f * (i % 3), 58.0f + 278.0f * (i / 3), 400.0f, 268.0f}; }
    static Rectangle ClipboardTabRect(int i) {
        const float x[4] = {190.0f, 385.0f, 580.0f, 895.0f}, w[4] = {180.0f, 180.0f, 290.0f, 235.0f};
        return {x[i], 671.0f, w[i], 39.0f};
    }
    static Rectangle EndingButtonRect(int i) { return (i == 0) ? Rectangle{355.0f, 393.0f, 370.0f, 58.0f} : Rectangle{747.0f, 393.0f, 178.0f, 58.0f}; }
    static Rectangle PauseButtonRect(int i) { return {470.0f, 250.0f + i * 58.0f, 340.0f, 46.0f}; }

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
    bool IsSettingsOpen() const { return settingsOpen_; }
    int ActiveSettingsSlider() const { return activeSettingsSlider_; }
    bool IsFullscreenMode() const { return isFullscreen_; }

    const Session& CurrentSession() const { return session_; }
    const RunHistory& History() const { return history_; }
    const AudioEngine& Audio() const { return audio_; }
    const VfxManager& Vfx() const { return vfx_; }
    const InstructorCoach& Instructor() const { return instructor_; }
    const Font& RegularFont() const { return font_; }
    const Font& BoldFont() const { return bold_; }
    bool HasTexture(TextureId id) const { return hasTex_[id]; }
    const Texture2D& GetTexture(TextureId id) const { return textures_[id]; }
    const Texture2D* GunTexture(int idx) const;
    bool HasMenuVideoTexture() const { return hasMenuVideoTex_; }
    const Texture2D& MenuVideoTexture() const { return menuVideoTex_; }

private:
    void SaveProgress() const;
    void ApplySettingsSlider(int row, float value);
    float ReadSettingsSlider(int row) const;
    void UpdateMainMenu(const Input& input);
    void UpdateTerms(const Input& input);
    void UpdateVault(const Input& input);
    void UpdateRange(const Input& input, float dt);
    void UpdateClipboard(const Input& input, float dt);

    GameState state_ = STATE_MAIN_MENU;
    DrillMode selectedDrill_ = DRILL_EVALUATION;
    bool exitProgram_ = false, isFreePractice_ = false, paused_ = false, infiniteAmmoPref_ = false;
    bool settingsOpen_ = false, isFullscreen_ = false, wasMaximizedBeforeFs_ = false;
    bool triggerArmed_ = false, stampSoundPlayed_ = false, initialized_ = false;
    int activeSettingsSlider_ = -1, savedWindowW_ = kScreenWidth, savedWindowH_ = kScreenHeight;
    int selectedGunIndex_ = 0, menuFocus_ = 0, termsFocus_ = kTermsFocusName, lastTypedChars_ = 0;
    Vector2 savedWindowPos_ = {100.0f, 80.0f}, mouse_ = {-30.0f, -30.0f};
    Rectangle viewport_ = {0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)};
    float elapsed_ = 0.0f, clipboardElapsed_ = 0.0f, displayScore_ = 0.0f;
    unsigned int nextSeed_ = 0;
    bool termsChecked_[kTermCount] = {};
    std::string playerName_, savePath_ = "shooting_range_save.cfg";

    Session session_;
    RunHistory history_;
    AudioEngine audio_;
    VfxManager vfx_;
    InstructorCoach instructor_;
    VideoBackground menuVideo_;

    Font font_ = {}, bold_ = {};
    bool ownsFont_ = false, ownsBold_ = false, hasMenuVideoTex_ = false;
    Texture2D menuVideoTex_ = {}, textures_[TEX_COUNT] = {};
    bool hasTex_[TEX_COUNT] = {};
};

void DrawMainMenu(const App& app);
void DrawHowToPlay(const App& app);
void DrawTermsAndName(const App& app);
void DrawGunVault(const App& app);
void DrawShootingRange(const App& app);
void DrawEndClipboard(const App& app);
void DrawEndingScreen(const App& app);

}  // namespace sr
