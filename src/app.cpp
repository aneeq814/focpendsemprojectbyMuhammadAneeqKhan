// ============================================================================
// app.cpp — Main Application Controller Implementation
// ============================================================================
// This file implements class `sr::App`, which connects every piece of the game:
//   1. Asset loading & cleanup (fonts, PNG textures, menu video, save file)
//   2. Input polling (converting window mouse pixels into 1280x720 coordinates)
//   3. Window & screen state management (fullscreen toggle, switching screens)
//   4. Per-screen update logic:
//        - Main Menu & Settings modal
//        - Terms & Name pre-screening screen
//        - Gun Vault (mode + weapon selection)
//        - Live Shooting Range (shooting, reloads, VFX, audio, boss/milestones)
//        - End-of-Session Clipboard results
//   5. Rendering pipeline (camera, scissor clipping, Night Ops lightmap,
//      screen drawing dispatch, and the custom aiming crosshair)
// ============================================================================

#include "app.hpp"
#include "ui.hpp"

#include <cmath>
#include <cstdio>
#include <ctime>

namespace sr {

// ============================================================================
// File-Local Helper Functions (only visible inside app.cpp)
// ============================================================================
namespace {

// Returns true for screens that play the ambient menu music track
bool UsesMenuMusic(GameState state) {
    bool isMenuScreen = (state == STATE_MAIN_MENU)
        || (state == STATE_HOW_TO_PLAY)
        || (state == STATE_TERMS_AND_NAME)
        || (state == STATE_GUN_VAULT);
    return isMenuScreen;
}

// Returns true if the player left-clicked inside the given UI rectangle this frame
bool Clicked(const Input& input, Rectangle rect) {
    bool clickedInside = input.clicked && CheckCollisionPointRec(input.mouse, rect);
    return clickedInside;
}

// Loads a TrueType (.ttf) font at high resolution (96 px) with mipmaps so text
// looks crisp at every size. Falls back to raylib's built-in font if missing.
Font LoadUiFont(const std::string& filename, bool& owned) {
    std::string fullPath;
    owned = false;

    if (!App::FindAsset(filename, fullPath)) {
        return GetFontDefault();
    }

    int fileSize = 0;
    unsigned char* fileData = LoadFileData(fullPath.c_str(), &fileSize);
    if (fileData == nullptr || fileSize <= 0) {
        return GetFontDefault();
    }

    // Build the list of characters to rasterize:
    //   - All 95 standard printable ASCII characters (32 ' ' through 126 '~')
    //   - Plus the copyright symbol (0x00A9) used in the footer
    const int kBaseFontSize = 96;
    const int kAsciiCount = 95;
    const int kGlyphCount = kAsciiCount + 1;
    const int kGlyphPadding = 8;

    int codepoints[kGlyphCount];
    for (int i = 0; i < kAsciiCount; ++i) {
        codepoints[i] = 32 + i;
    }
    codepoints[kAsciiCount] = 0x00A9;

    // Decode vector glyph shapes from the raw TTF bytes
    Font font = {};
    font.baseSize = kBaseFontSize;
    font.glyphCount = kGlyphCount;
    font.glyphPadding = kGlyphPadding;
    font.glyphs = LoadFontData(fileData, fileSize, kBaseFontSize, codepoints, kGlyphCount, FONT_DEFAULT);
    UnloadFileData(fileData);

    if (font.glyphs == nullptr) {
        return GetFontDefault();
    }

    // Pack all glyphs into a single atlas image and upload it to the GPU
    Image atlas = GenImageFontAtlas(font.glyphs, &font.recs, kGlyphCount, kBaseFontSize, kGlyphPadding, 0);
    font.texture = LoadTextureFromImage(atlas);
    UnloadImage(atlas);

    if (font.texture.id != 0) {
        GenTextureMipmaps(&font.texture);
        SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
        owned = true;
        return font;
    }

    UnloadFont(font);
    return GetFontDefault();
}

}  // namespace

// ============================================================================
// Asset Discovery, Initialization, and Shutdown
// ============================================================================

// Searches common locations for an asset file inside the assets/ folder
bool App::FindAsset(const std::string& relativePath, std::string& outPath) {
    const char* rawDirectory = GetApplicationDirectory();
    std::string appDirectory;
    if (rawDirectory != nullptr) {
        appDirectory = rawDirectory;
    }

    std::string candidates[3] = {
        appDirectory + "assets/" + relativePath,
        "assets/" + relativePath,
        appDirectory + "../assets/" + relativePath
    };

    for (int i = 0; i < 3; ++i) {
        if (FileExists(candidates[i].c_str())) {
            outPath = candidates[i];
            return true;
        }
    }

    outPath.clear();
    return false;
}

// Loads all fonts, PNG images, background video, save file, Night Ops lightmap, and audio
void App::Init(bool noAudio, const std::string& musicOverride) {
    // Clean up any previous resources in case Init() is called more than once
    Shutdown();

    // Reset starting screen, player name, focus, and random seed
    state_ = STATE_MAIN_MENU;
    playerName_.clear();
    termsFocus_ = kTermsFocusName;
    nextSeed_ = static_cast<unsigned int>(std::time(nullptr));

    // Load regular and semibold UI fonts
    font_ = LoadUiFont("fonts/BarlowSemiCondensed-Regular.ttf", ownsFont_);
    bold_ = LoadUiFont("fonts/BarlowSemiCondensed-SemiBold.ttf", ownsBold_);

    // Load every PNG texture listed in enum TextureId (order matches app.hpp)
    static const char* const kTexturePaths[TEX_COUNT] = {
        "instructor_aneeq.png",
        "instructor_avatar.png",
        "club_logo.png",
        "aneeq_logo.png",
        "unit_badge.png",
        "force_badge.png",
        "stamp_passed.png",
        "stamp_try_again.png",
        "settings_icon.png",
        "gun_vault_bg.png",
        "target_sprite.png",
        "guns/p9_sidearm.png",
        "guns/smg9.png",
        "guns/ar7_carbine.png",
        "guns/sg12_scatter.png",
        "guns/mk2_dmr.png",
        "guns/jf40_revolver.png",
        "ranks/rank_recruit.png",
        "ranks/rank_marksman.png",
        "ranks/rank_sharpshooter.png",
        "ranks/rank_expert.png"
    };

    for (int i = 0; i < TEX_COUNT; ++i) {
        std::string fullPath;
        if (FindAsset(kTexturePaths[i], fullPath)) {
            Texture2D loadedTexture = LoadTexture(fullPath.c_str());
            if (loadedTexture.id != 0) {
                GenTextureMipmaps(&loadedTexture);
                SetTextureFilter(loadedTexture, TEXTURE_FILTER_TRILINEAR);
                textures_[i] = loadedTexture;
                hasTex_[i] = true;
            }
        }
    }

    // Open the looping main-menu background video if present on disk
    std::string videoPath;
    if (FindAsset("menu_bg.mp4", videoPath) && menuVideo_.Open(videoPath) && menuVideo_.FrameRgba() != nullptr) {
        Image frameImage = {};
        frameImage.data = const_cast<unsigned char*>(menuVideo_.FrameRgba());
        frameImage.width = menuVideo_.Width();
        frameImage.height = menuVideo_.Height();
        frameImage.mipmaps = 1;
        frameImage.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

        Texture2D videoTexture = LoadTextureFromImage(frameImage);
        if (videoTexture.id != 0) {
            SetTextureFilter(videoTexture, TEXTURE_FILTER_BILINEAR);
            menuVideoTex_ = videoTexture;
            hasMenuVideoTex_ = true;
        }
    }

    // Load saved leaderboard, recent history, audio sliders, and gameplay toggles
    bool savedMuted = false;
    bool savedSfx = true;
    bool savedInfiniteAmmo = false;
    bool savedNightOps = false;
    float savedMasterVolume = 1.0f;
    float savedMusicVolume = 0.65f;
    float savedSfxVolume = 1.0f;
    std::string ignoredName;

    history_.LoadFromFile(savePath_,
                          ignoredName,
                          savedMuted,
                          savedSfx,
                          &savedMasterVolume,
                          &savedMusicVolume,
                          &savedSfxVolume,
                          &savedInfiniteAmmo,
                          &savedNightOps);

    infiniteAmmoPref_ = savedInfiniteAmmo;
    nightOpsPref_ = savedNightOps;

    // Allocate the low-resolution 320x180 offscreen texture used for Night Ops lighting
    lightMap_ = LoadRenderTexture(320, 180);
    hasLightMap_ = (lightMap_.id != 0);
    if (hasLightMap_) {
        SetTextureFilter(lightMap_.texture, TEXTURE_FILTER_BILINEAR);
    }

    // Locate music tracks and initialize the audio engine
    std::string musicPath = musicOverride;
    std::string menuMusicPath;
    if (musicPath.empty()) {
        FindAsset("gta6_theme.mp3", musicPath);
    }
    FindAsset("menu_theme.mp3", menuMusicPath);

    audio_.Init(noAudio, musicPath, menuMusicPath, savedMuted, savedSfx);
    audio_.SetMasterVolumeLevel(savedMasterVolume);
    audio_.SetMusicVolumeLevel(savedMusicVolume);
    audio_.SetSfxVolumeLevel(savedSfxVolume);
    audio_.StartMenuMusic();

    initialized_ = true;
}

// Saves progress and releases every GPU texture, font, video decoder, and audio stream
void App::Shutdown() {
    if (initialized_) {
        SaveProgress();
    }

    session_.Dispose();
    audio_.Shutdown();

    if (ownsFont_) {
        UnloadFont(font_);
        ownsFont_ = false;
    }

    if (ownsBold_) {
        UnloadFont(bold_);
        ownsBold_ = false;
    }

    for (int i = 0; i < TEX_COUNT; ++i) {
        if (hasTex_[i]) {
            UnloadTexture(textures_[i]);
            hasTex_[i] = false;
            textures_[i] = {};
        }
    }

    if (hasMenuVideoTex_) {
        UnloadTexture(menuVideoTex_);
        hasMenuVideoTex_ = false;
        menuVideoTex_ = {};
    }

    if (hasLightMap_) {
        UnloadRenderTexture(lightMap_);
        hasLightMap_ = false;
        lightMap_ = {};
    }

    menuVideo_.Close();
    initialized_ = false;
}

// Returns a pointer to the loaded weapon PNG for gunIndex (0..5), or nullptr if unavailable
const Texture2D* App::GunTexture(int gunIndex) const {
    if (gunIndex < 0 || gunIndex >= kGunCount) {
        return nullptr;
    }

    TextureId textureId = static_cast<TextureId>(TEX_GUN_0 + gunIndex);
    if (hasTex_[textureId]) {
        return &textures_[textureId];
    }

    return nullptr;
}

// Writes the player's leaderboard, recent runs, volumes, and toggles to disk
void App::SaveProgress() const {
    history_.SaveToFile(savePath_,
                        "",
                        audio_.IsMusicMuted(),
                        audio_.IsSfxEnabled(),
                        audio_.MasterVolume(),
                        audio_.MusicVolume(),
                        audio_.SfxVolume(),
                        infiniteAmmoPref_,
                        nightOpsPref_);
}

// ============================================================================
// Settings Volume Slider Helpers
// ============================================================================

// Applies a normalized slider value (0.0 to 1.0) to Master (0), Music (1), or SFX (2)
void App::ApplySettingsSlider(int row, float value) {
    float clampedValue = ClampFloat(value, 0.0f, 1.0f);

    if (row == 0) {
        audio_.SetMasterVolumeLevel(clampedValue);
    } else if (row == 1) {
        audio_.SetMusicVolumeLevel(clampedValue);
        // Automatically unmute music if the user raises the music slider above 1%
        if (clampedValue > 0.01f && audio_.IsMusicMuted()) {
            audio_.ToggleMusicMute();
        }
    } else if (row == 2) {
        audio_.SetSfxVolumeLevel(clampedValue);
        // Automatically re-enable SFX if the user raises the SFX slider above 1%
        if (clampedValue > 0.01f && !audio_.IsSfxEnabled()) {
            audio_.ToggleSfx();
        }
    }
}

// Reads the current normalized volume (0.0 to 1.0) for a settings slider row
float App::ReadSettingsSlider(int row) const {
    if (row == 0) {
        return audio_.MasterVolume();
    } else if (row == 1) {
        return audio_.MusicVolume();
    } else {
        return audio_.SfxVolume();
    }
}

// ============================================================================
// Input Polling and Fullscreen Toggle
// ============================================================================

// Collects all mouse and keyboard events for this frame into one Input snapshot
Input App::PollInput(Rectangle viewport) const {
    Input input;

    // Convert window-space mouse pixels into logical 1280x720 game coordinates
    Vector2 rawMouse = GetMousePosition();

    float scaleX = 1.0f;
    if (viewport.width > 0.0f) {
        scaleX = static_cast<float>(kScreenWidth) / viewport.width;
    }

    float scaleY = 1.0f;
    if (viewport.height > 0.0f) {
        scaleY = static_cast<float>(kScreenHeight) / viewport.height;
    }

    float logicalX = ClampFloat((rawMouse.x - viewport.x) * scaleX, 0.0f, static_cast<float>(kScreenWidth));
    float logicalY = ClampFloat((rawMouse.y - viewport.y) * scaleY, 0.0f, static_cast<float>(kScreenHeight));
    input.mouse = {logicalX, logicalY};

    // Mouse buttons
    input.clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    input.held = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    input.rightClicked = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);

    // Navigation and editing keys
    input.enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    input.escape = IsKeyPressed(KEY_ESCAPE);
    input.left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
    input.right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
    input.up = IsKeyPressed(KEY_UP);
    input.down = IsKeyPressed(KEY_DOWN);
    input.tab = IsKeyPressed(KEY_TAB);
    input.space = IsKeyPressed(KEY_SPACE);
    input.backspace = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);

    // Action hotkeys
    input.retry = IsKeyPressed(KEY_R);
    input.next = IsKeyPressed(KEY_N);
    input.mute = IsKeyPressed(KEY_M);
    input.toggleSfx = IsKeyPressed(KEY_V);
    input.pause = IsKeyPressed(KEY_P);

    bool altHeld = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
    input.toggleFullscreen = IsKeyPressed(KEY_F11) || (altHeld && IsKeyPressed(KEY_ENTER));
    input.fullscreenKey = IsKeyPressed(KEY_F);

    // Weapon hotkeys 1..6 (stored as zero-based indices 0..5)
    for (int keyIndex = 0; keyIndex < 6; ++keyIndex) {
        if (IsKeyPressed(KEY_ONE + keyIndex)) {
            input.numberKey = keyIndex;
        }
    }

    // Drain any typed text characters queued by the operating system this frame
    int codepoint = GetCharPressed();
    while (codepoint > 0 && input.characterCount < kMaxInputChars) {
        input.characters[input.characterCount] = codepoint;
        input.characterCount = input.characterCount + 1;
        codepoint = GetCharPressed();
    }

    return input;
}

// Switches between normal resizable window mode and borderless fullscreen mode
void App::ToggleFullscreenMode() {
    if (!isFullscreen_) {
        // Remember current window size and position so we can restore them later
        wasMaximizedBeforeFs_ = IsWindowMaximized();
        if (wasMaximizedBeforeFs_) {
            RestoreWindow();
        }

        savedWindowPos_ = GetWindowPosition();
        savedWindowW_ = ClampInt(GetScreenWidth(), 640, 16384);
        savedWindowH_ = ClampInt(GetScreenHeight(), 360, 16384);

        // Expand an undecorated window to cover the active monitor cleanly
        int monitorIndex = GetCurrentMonitor();
        Vector2 monitorPos = GetMonitorPosition(monitorIndex);
        SetWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowPosition(static_cast<int>(monitorPos.x), static_cast<int>(monitorPos.y));
        SetWindowSize(GetMonitorWidth(monitorIndex), GetMonitorHeight(monitorIndex));
        isFullscreen_ = true;
    } else {
        // Restore window title bar, saved size, saved position, and maximized state
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(savedWindowW_, savedWindowH_);
        SetWindowPosition(static_cast<int>(savedWindowPos_.x), static_cast<int>(savedWindowPos_.y));
        if (wasMaximizedBeforeFs_) {
            MaximizeWindow();
        }
        isFullscreen_ = false;
    }
}

// ============================================================================
// State Transitions and Session Lifecycle
// ============================================================================

// Switches to a new screen, updating background music and resetting modal flags
void App::ChangeState(GameState nextState) {
    if (state_ == STATE_END_CLIPBOARD && nextState != STATE_END_CLIPBOARD) {
        audio_.StopResultsMusic();
    }

    bool wasMenuMusic = UsesMenuMusic(state_);
    bool nextMenuMusic = UsesMenuMusic(nextState);
    if (wasMenuMusic && !nextMenuMusic) {
        audio_.StopMenuMusic();
    } else if (!wasMenuMusic && nextMenuMusic) {
        audio_.StartMenuMusic();
    }

    paused_ = false;
    settingsOpen_ = false;
    confirmEraseLeaderboard_ = false;
    activeSettingsSlider_ = -1;
    state_ = nextState;
}

// Starts a fresh shooting round with the chosen drill mode, gun, and modifiers
void App::StartSession() {
    // Advance the random seed using the golden-ratio constant so every run differs
    nextSeed_ += 0x9e3779b9u;

    // Gun Game always begins on Tier 1 (the P9 Sidearm, index 0)
    if (selectedDrill_ == DRILL_GUN_GAME) {
        selectedGunIndex_ = 0;
    }

    session_.SetInfiniteAmmo(infiniteAmmoPref_);
    session_.SetNightOps(nightOpsPref_);
    session_.SetLaserSightActive(history_.IsGunLaserEquipped(selectedGunIndex_));
    session_.Start(selectedDrill_, SelectedGun(), nextSeed_);
    lastRunUnlockBanner_.clear();

    // Snapshot the player's current records so we can announce live record breaks
    runPbTarget_ = history_.PersonalBestScore();
    if (history_.LeaderboardCount() > 0) {
        runTop1Target_ = history_.Leaderboard()[0].score;
        runTop1Name_ = history_.Leaderboard()[0].name;
    } else {
        runTop1Target_ = 0;
        runTop1Name_.clear();
    }

    announcedPbBeat_ = false;
    announcedTop1Beat_ = false;

    // Reset visual effects and brief Instructor Aneeq for the new run
    vfx_.Clear();
    instructor_.ResetForSession(playerName_, selectedDrill_, SelectedGun());
    if (nightOpsPref_) {
        instructor_.Say(
            "NIGHT OPS LIVE! Track targets with your flashlight (+15% score bonus) - muzzle flash lights the bay!",
            MOOD_ALERT,
            3.6f,
            true);
    }

    // Require the player to release the mouse click from the menu before firing
    triggerArmed_ = false;
    paused_ = false;
    displayScore_ = 0.0f;

    ChangeState(STATE_SHOOTING_RANGE);
}

// Records scores and transitions to the animated End-of-Session Clipboard
void App::CompleteSession() {
    if (state_ != STATE_SHOOTING_RANGE || !session_.IsFinished()) {
        return;
    }

    history_.Append(session_.TotalPoints());
    if (!session_.IsFreePractice() && HasPlayerName(playerName_) && session_.TotalPoints() > 0) {
        history_.RecordLeaderboardScore(playerName_, session_.TotalPoints());
    }

    // Record per-gun mastery kills & headshots across all weapons used during the run
    bool unlockedCarbon = false;
    bool unlockedLaser = false;
    bool unlockedGold = false;
    bool unlockedDot = false;
    bool unlockedHolo = false;
    bool unlockedChevron = false;

    for (int gunIndex = 0; gunIndex < kGunCount; ++gunIndex) {
        int kills = session_.GunKills(gunIndex);
        int hs = session_.GunHeadshots(gunIndex);
        if (kills > 0 || hs > 0) {
            MasteryUnlockReport rep = history_.RecordWeaponStats(gunIndex, kills, hs);
            if (rep.unlockedCarbon) unlockedCarbon = true;
            if (rep.unlockedLaser) unlockedLaser = true;
            if (rep.unlockedGold) unlockedGold = true;
            if (rep.unlockedDotReticle) unlockedDot = true;
            if (rep.unlockedHoloReticle) unlockedHolo = true;
            if (rep.unlockedChevronReticle) unlockedChevron = true;
        }
    }

    lastRunUnlockBanner_.clear();
    auto appendUnlock = [&](const char* label) {
        if (!lastRunUnlockBanner_.empty()) {
            lastRunUnlockBanner_ += " + ";
        }
        lastRunUnlockBanner_ += label;
    };
    if (unlockedGold) appendUnlock("GOLD FINISH");
    if (unlockedLaser) appendUnlock("RED LASER");
    if (unlockedCarbon) appendUnlock("CARBON FINISH");
    if (unlockedChevron) appendUnlock("CHEVRON SIGHT");
    else if (unlockedHolo) appendUnlock("HOLO SIGHT");
    else if (unlockedDot) appendUnlock("DOT SIGHT");

    SaveProgress();

    clipboardElapsed_ = 0.0f;
    lastTypedChars_ = 0;
    stampSoundPlayed_ = false;

    ChangeState(STATE_END_CLIPBOARD);
    audio_.StartResultsMusic();
}

// ============================================================================
// Screen Update Handlers
// ============================================================================

// Handles input on the Main Menu and its pop-up Settings modal
void App::UpdateMainMenu(const Input& input) {
    // Pressing 'F' on the Main Menu toggles fullscreen immediately
    if (input.fullscreenKey) {
        ToggleFullscreenMode();
        audio_.Play(SND_UI_CLICK);
        return;
    }

    // ------------------------------------------------------------------------
    // Settings Modal (captures all input while open)
    // ------------------------------------------------------------------------
    if (settingsOpen_) {
        // Finish dragging a volume slider when the left mouse button is released
        if (!input.held && activeSettingsSlider_ >= 0) {
            activeSettingsSlider_ = -1;
            SaveProgress();
        }

        // Close modal via Escape, X button, Done button, or clicking outside the panel
        bool clickedOutsideModal = input.clicked && !CheckCollisionPointRec(input.mouse, SettingsModalRect());
        if (input.escape || Clicked(input, SettingsCloseXRect()) || Clicked(input, SettingsDoneRect()) || clickedOutsideModal) {
            settingsOpen_ = false;
            confirmEraseLeaderboard_ = false;
            activeSettingsSlider_ = -1;
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
            return;
        }

        // Two-step confirmation button for erasing the leaderboard
        if (Clicked(input, SettingsEraseLeaderboardRect())) {
            if (history_.LeaderboardCount() > 0) {
                if (!confirmEraseLeaderboard_) {
                    confirmEraseLeaderboard_ = true;
                } else {
                    history_.ClearLeaderboard();
                    confirmEraseLeaderboard_ = false;
                    SaveProgress();
                }
                audio_.Play(SND_UI_CLICK);
            }
            return;
        }

        // Clicking anywhere else inside the modal cancels a pending erase confirmation
        if (input.clicked) {
            confirmEraseLeaderboard_ = false;
        }

        // Check minus/plus buttons and drag-start hitboxes for the 3 volume sliders
        for (int row = 0; row < 3; ++row) {
            if (Clicked(input, SettingsSliderMinusRect(row))) {
                ApplySettingsSlider(row, ReadSettingsSlider(row) - 0.05f);
                audio_.Play(SND_UI_CLICK);
                SaveProgress();
                return;
            }

            if (Clicked(input, SettingsSliderPlusRect(row))) {
                ApplySettingsSlider(row, ReadSettingsSlider(row) + 0.05f);
                audio_.Play(SND_UI_CLICK);
                SaveProgress();
                return;
            }

            Rectangle sliderTrack = SettingsSliderTrackRect(row);
            Rectangle expandedTrack = {
                sliderTrack.x - 6.0f,
                sliderTrack.y - 8.0f,
                sliderTrack.width + 12.0f,
                sliderTrack.height + 16.0f
            };
            if (input.clicked && CheckCollisionPointRec(input.mouse, expandedTrack)) {
                activeSettingsSlider_ = row;
            }
        }

        // Continuously update whichever slider is currently being dragged
        if (activeSettingsSlider_ >= 0 && input.held) {
            Rectangle sliderTrack = SettingsSliderTrackRect(activeSettingsSlider_);
            float normalizedPosition = (input.mouse.x - sliderTrack.x) / sliderTrack.width;
            ApplySettingsSlider(activeSettingsSlider_, normalizedPosition);
            return;
        }

        // Settings toggle switches (Music Mute, SFX, Fullscreen, Infinite Ammo, Night Ops)
        if (Clicked(input, SettingsToggleRect(0))) {
            audio_.ToggleMusicMute();
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
            return;
        }
        if (Clicked(input, SettingsToggleRect(1))) {
            audio_.ToggleSfx();
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
            return;
        }
        if (Clicked(input, SettingsToggleRect(2))) {
            ToggleFullscreenMode();
            audio_.Play(SND_UI_CLICK);
            return;
        }
        if (Clicked(input, SettingsToggleRect(3))) {
            infiniteAmmoPref_ = !infiniteAmmoPref_;
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
            return;
        }
        if (Clicked(input, SettingsToggleRect(4))) {
            nightOpsPref_ = !nightOpsPref_;
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
            return;
        }

        // Restore all audio and gameplay settings back to factory defaults
        if (Clicked(input, SettingsResetRect())) {
            audio_.SetMasterVolumeLevel(1.0f);
            audio_.SetMusicVolumeLevel(0.65f);
            audio_.SetSfxVolumeLevel(1.0f);
            if (audio_.IsMusicMuted()) {
                audio_.ToggleMusicMute();
            }
            if (!audio_.IsSfxEnabled()) {
                audio_.ToggleSfx();
            }
            infiniteAmmoPref_ = false;
            nightOpsPref_ = false;
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
        }
        return;
    }

    // ------------------------------------------------------------------------
    // Normal Main Menu Buttons & Shortcuts
    // ------------------------------------------------------------------------
    if (Clicked(input, MainSettingsIconRect())) {
        settingsOpen_ = true;
        confirmEraseLeaderboard_ = false;
        activeSettingsSlider_ = -1;
        audio_.Play(SND_UI_CLICK);
        return;
    }

    if (input.mute) {
        audio_.ToggleMusicMute();
        audio_.Play(SND_UI_CLICK);
        SaveProgress();
        return;
    }

    // Move keyboard highlight up/down through the 4 main buttons
    int activatedButton = -1;
    if (input.down || input.tab) {
        menuFocus_ = (menuFocus_ + 1) % 4;
        audio_.Play(SND_UI_HOVER);
    }
    if (input.up) {
        menuFocus_ = (menuFocus_ + 3) % 4;
        audio_.Play(SND_UI_HOVER);
    }
    if (input.enter) {
        activatedButton = menuFocus_;
    }

    // Also check direct mouse clicks on each of the 4 main menu buttons
    for (int i = 0; i < 4; ++i) {
        if (Clicked(input, MainButtonRect(i))) {
            activatedButton = i;
        }
    }

    if (activatedButton >= 0) {
        audio_.Play(SND_UI_CLICK);
    }

    if (activatedButton == 0) {
        // Button 0: Start Official Evaluation (requires signing safety terms + name)
        isFreePractice_ = false;
        selectedDrill_ = DRILL_EVALUATION;
        for (int i = 0; i < kTermCount; ++i) {
            termsChecked_[i] = false;
        }
        playerName_.clear();
        termsFocus_ = kTermsFocusName;
        ChangeState(STATE_TERMS_AND_NAME);
    } else if (activatedButton == 1) {
        // Button 1: How to Play briefing
        ChangeState(STATE_HOW_TO_PLAY);
    } else if (activatedButton == 2) {
        // Button 2: Free Practice (skips terms, goes straight to Gun Vault)
        isFreePractice_ = true;
        selectedDrill_ = DRILL_FREE_PRACTICE;
        playerName_.clear();
        ChangeState(STATE_GUN_VAULT);
    } else if (activatedButton == 3) {
        // Button 3: Exit program
        exitProgram_ = true;
    }
}

// Handles safety checklist checkboxes, player name typing, and Proceed button
void App::UpdateTerms(const Input& input) {
    if (input.escape) {
        audio_.Play(SND_UI_CLICK);
        ChangeState(STATE_MAIN_MENU);
        return;
    }

    // Allow 'M' to mute music only when the player is not typing in the Name box
    bool pressedMuteOutsideNameBox = (termsFocus_ != kTermsFocusName) && input.mute;
    if (Clicked(input, TermsMusicToggleRect()) || pressedMuteOutsideNameBox) {
        audio_.ToggleMusicMute();
        audio_.Play(SND_UI_CLICK);
        SaveProgress();
        return;
    }

    if (Clicked(input, TermsSfxToggleRect())) {
        audio_.ToggleSfx();
        audio_.Play(SND_UI_CLICK);
        SaveProgress();
        return;
    }

    if (input.tab) {
        termsFocus_ = (termsFocus_ + 1) % kTermsFocusCount;
        audio_.Play(SND_UI_HOVER);
    }

    // Check mouse clicks on each individual safety rule row
    for (int i = 0; i < kTermCount; ++i) {
        if (Clicked(input, TermsRowRect(i))) {
            termsChecked_[i] = !termsChecked_[i];
            termsFocus_ = i;
            audio_.Play(SND_UI_CLICK);
        }
    }

    // Check the "Select All / Clear All" toggle button (via mouse or keyboard)
    bool clickedSelectAll = Clicked(input, TermsSelectAllRect());
    bool keyboardSelectAll = (termsFocus_ == kTermsFocusSelectAll)
        && (input.space || (input.enter && !AllTermsChecked(termsChecked_)));

    if (clickedSelectAll || keyboardSelectAll) {
        bool newCheckedState = !AllTermsChecked(termsChecked_);
        for (int i = 0; i < kTermCount; ++i) {
            termsChecked_[i] = newCheckedState;
        }

        // If all terms were just checked and the name is still empty, jump focus to Name
        if (newCheckedState && !HasPlayerName(playerName_)) {
            termsFocus_ = kTermsFocusName;
        } else {
            termsFocus_ = kTermsFocusSelectAll;
        }

        audio_.Play(SND_UI_CLICK);
        return;
    }

    if (Clicked(input, NameInputRect())) {
        termsFocus_ = kTermsFocusName;
    }

    // Pressing Space while focused on a checklist row toggles that checkbox
    if (termsFocus_ < kTermCount && input.space) {
        termsChecked_[termsFocus_] = !termsChecked_[termsFocus_];
        audio_.Play(SND_UI_CLICK);
    }

    // Handle keyboard text typing and Backspace when focused on the Name input box
    if (termsFocus_ == kTermsFocusName) {
        for (int i = 0; i < input.characterCount; ++i) {
            int codepoint = input.characters[i];
            bool isPrintableAscii = (codepoint >= 32 && codepoint <= 125);
            bool hasRoom = static_cast<int>(playerName_.size()) < kNameMaxLength;
            if (isPrintableAscii && hasRoom) {
                playerName_.push_back(static_cast<char>(codepoint));
            }
        }

        if (input.backspace && !playerName_.empty()) {
            playerName_.pop_back();
        }
    }

    // Proceed to the Gun Vault once every term is checked and a valid name is entered
    bool readyToProceed = AllTermsChecked(termsChecked_) && HasPlayerName(playerName_);
    bool triggeredProceed = Clicked(input, ProceedButtonRect()) || input.enter;
    if (readyToProceed && triggeredProceed) {
        playerName_ = TrimWhitespace(playerName_);
        isFreePractice_ = false;
        if (selectedDrill_ == DRILL_FREE_PRACTICE) {
            selectedDrill_ = DRILL_EVALUATION;
        }
        audio_.Play(SND_UI_CLICK);
        ChangeState(STATE_GUN_VAULT);
    }
}

// Handles drill mode selection, modifier toggles, and weapon cards in the Gun Vault
void App::UpdateVault(const Input& input) {
    if (input.escape) {
        audio_.Play(SND_UI_CLICK);
        ChangeState(STATE_MAIN_MENU);
        return;
    }

    if (input.mute || Clicked(input, VaultMusicToggleRect())) {
        audio_.ToggleMusicMute();
        audio_.Play(SND_UI_CLICK);
        SaveProgress();
        return;
    }

    if (Clicked(input, VaultSfxToggleRect())) {
        audio_.ToggleSfx();
        audio_.Play(SND_UI_CLICK);
        SaveProgress();
        return;
    }

    // Drill mode pill bar (shown only for scored drills, not Free Practice)
    if (!isFreePractice_) {
        const DrillMode evalModes[5] = {
            DRILL_EVALUATION,
            DRILL_RAPID,
            DRILL_PRECISION,
            DRILL_GUN_GAME,
            DRILL_SURVIVAL
        };

        for (int i = 0; i < 5; ++i) {
            if (Clicked(input, VaultModePillRect(i))) {
                selectedDrill_ = evalModes[i];
                if (selectedDrill_ == DRILL_GUN_GAME) {
                    selectedGunIndex_ = 0;
                }
                audio_.Play(SND_UI_CLICK);
                return;
            }
        }
    }

    // Modifier toggles (Infinite Ammo and Night Ops darkness mode)
    if (Clicked(input, VaultInfiniteAmmoRect())) {
        infiniteAmmoPref_ = !infiniteAmmoPref_;
        audio_.Play(SND_UI_CLICK);
        SaveProgress();
        return;
    }

    if (Clicked(input, VaultNightOpsRect())) {
        nightOpsPref_ = !nightOpsPref_;
        audio_.Play(SND_UI_CLICK);
        SaveProgress();
        return;
    }

    // Mastery cosmetic & perk loadout controls for the currently selected weapon
    if (Clicked(input, VaultFinishRect())) {
        if (history_.CycleGunFinish(selectedGunIndex_)) {
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
        } else {
            audio_.Play(SND_DRY_FIRE, 0.02f, 0.7f);
        }
        return;
    }

    if (Clicked(input, VaultLaserRect())) {
        if (history_.ToggleGunLaser(selectedGunIndex_)) {
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
        } else {
            audio_.Play(SND_DRY_FIRE, 0.02f, 0.7f);
        }
        return;
    }

    if (Clicked(input, VaultReticleRect())) {
        if (history_.CycleReticleStyle()) {
            audio_.Play(SND_UI_CLICK);
            SaveProgress();
        } else {
            audio_.Play(SND_DRY_FIRE, 0.02f, 0.7f);
        }
        return;
    }

    // Keyboard weapon selection (arrow keys, WASD, or number keys 1..6)
    if (input.right) {
        selectedGunIndex_ = (selectedGunIndex_ + 1) % kGunCount;
        audio_.Play(SND_UI_HOVER);
    }
    if (input.left) {
        selectedGunIndex_ = (selectedGunIndex_ + kGunCount - 1) % kGunCount;
        audio_.Play(SND_UI_HOVER);
    }
    if (input.up || input.down) {
        selectedGunIndex_ = (selectedGunIndex_ + 3) % kGunCount;
        audio_.Play(SND_UI_HOVER);
    }
    if (input.numberKey >= 0 && input.numberKey < kGunCount) {
        selectedGunIndex_ = input.numberKey;
        audio_.Play(SND_UI_HOVER);
    }

    // Clicking a weapon card selects it; clicking an already-selected card launches the run
    for (int i = 0; i < kGunCount; ++i) {
        if (Clicked(input, VaultCardRect(i))) {
            audio_.Play(SND_UI_CLICK);
            if (selectedGunIndex_ == i) {
                StartSession();
            } else {
                selectedGunIndex_ = i;
            }
            return;
        }
    }

    if (input.enter) {
        audio_.Play(SND_UI_CLICK);
        StartSession();
    }
}

// Runs one frame of live Shooting Range gameplay: pause, reloads, targets, firing, VFX, and audio
void App::UpdateRange(const Input& input, float deltaSeconds) {
    // ------------------------------------------------------------------------
    // Step 1: Pause Toggle and Pause Overlay Buttons
    // ------------------------------------------------------------------------
    if (input.escape || input.pause) {
        paused_ = !paused_;
        audio_.Play(SND_UI_CLICK);
        return;
    }

    if (paused_) {
        if (Clicked(input, PauseButtonRect(0))) {
            paused_ = false;
            audio_.Play(SND_UI_CLICK);
        } else if (Clicked(input, PauseButtonRect(1))) {
            audio_.Play(SND_UI_CLICK);
            StartSession();
        } else if (Clicked(input, PauseButtonRect(2))) {
            audio_.ToggleSfx();
            audio_.Play(SND_UI_CLICK);
        } else if (Clicked(input, PauseButtonRect(3))) {
            audio_.Play(SND_UI_CLICK);
            session_.Abort();
            vfx_.Clear();
            ChangeState(STATE_MAIN_MENU);
        }
        return;
    }

    // ------------------------------------------------------------------------
    // Step 2: Free Practice Quick Weapon Switching (Keys 1..6)
    // ------------------------------------------------------------------------
    if (isFreePractice_ && input.numberKey >= 0 && input.numberKey < kGunCount) {
        selectedGunIndex_ = input.numberKey;
        session_.SwitchWeapon(SelectedGun());
        session_.SetLaserSightActive(history_.IsGunLaserEquipped(selectedGunIndex_));
        audio_.Play(SND_RELOAD_FINISH);
        instructor_.OnWeaponSwitched(SelectedGun(), playerName_);
    }

    // ------------------------------------------------------------------------
    // Step 3: Manual Reload and Active Reload Timing Challenge (R or Right-Click)
    // ------------------------------------------------------------------------
    if (input.retry || input.rightClicked) {
        if (session_.IsReloading()) {
            ActiveReloadResult activeReload = session_.TryActiveReload(SelectedGun());

            if (activeReload == ACTIVE_RELOAD_PERFECT) {
                audio_.Play(SND_ACTIVE_RELOAD_OK, 0.02f);
                vfx_.SpawnActiveReloadBurst(input.mouse, true);
                vfx_.SpawnPopup({input.mouse.x, input.mouse.y - 38.0f},
                                "PERFECT RELOAD!",
                                "STEADY HANDS +20%",
                                colors::kGold,
                                24.0f,
                                1.15f);
                instructor_.OnActiveReload(activeReload, playerName_);
            } else if (activeReload == ACTIVE_RELOAD_JAMMED) {
                audio_.Play(SND_RELOAD_JAM, 0.03f);
                vfx_.SpawnActiveReloadBurst(input.mouse, false);
                vfx_.SpawnPopup({input.mouse.x, input.mouse.y - 38.0f},
                                "JAMMED!",
                                "+0.5s DELAY",
                                colors::kOrange,
                                23.0f,
                                1.0f);
                instructor_.OnActiveReload(activeReload, playerName_);
            }
        } else if (session_.StartReload(SelectedGun())) {
            audio_.Play(SND_RELOAD_START);
            instructor_.OnReloadStarted(session_, playerName_);
        }
    }

    // ------------------------------------------------------------------------
    // Step 4: Update Aim Position, Target Movement, and Session Timers
    // ------------------------------------------------------------------------
    session_.SetAimPosition(input.mouse.x, input.mouse.y);

    if (isFreePractice_ && input.enter) {
        session_.FinishPractice();
    } else {
        UpdateEvents events = session_.Update(deltaSeconds, SelectedGun());

        if (events.reloadCompleted) {
            audio_.Play(SND_RELOAD_FINISH);
            instructor_.OnReloadCompleted(playerName_);
        }

        if (events.countdownTickSecond > 0) {
            audio_.Play(SND_COUNTDOWN_TICK);
        }

        if (events.survivalLivesLost > 0) {
            audio_.Play(SND_LIFE_LOST, 0.02f);
            vfx_.SpawnHostageAlert({events.escapedX, events.escapedY});
            vfx_.SpawnPopup({events.escapedX, events.escapedY - 22.0f},
                            "TARGET ESCAPED!",
                            "-1 LIFE",
                            Color{246, 82, 74, 255},
                            24.0f,
                            1.2f);
            instructor_.OnSurvivalLifeLost(session_.SurvivalLives(), playerName_);
        }
    }

    if (session_.IsFinished()) {
        CompleteSession();
        return;
    }

    // ------------------------------------------------------------------------
    // Step 5: Weapon Trigger, Hit Detection, Audio, and Visual Effects
    // ------------------------------------------------------------------------
    if (!input.held) {
        triggerArmed_ = true;
    }

    if (triggerArmed_) {
        const Gun& gun = SelectedGun();
        TriggerOutcome outcome = session_.Trigger(gun, input.mouse.x, input.mouse.y, input.clicked, input.held);

        if (outcome.dryFired) {
            audio_.Play(SND_DRY_FIRE);
            if (outcome.reloadStarted) {
                audio_.Play(SND_RELOAD_START);
                instructor_.OnReloadStarted(session_, playerName_);
            } else {
                instructor_.OnDryFire();
            }
        } else if (outcome.fired) {
            // Play gunshot audio, camera recoil shake, viewmodel kick, and barrel smoke
            audio_.PlayWeaponFire(selectedGunIndex_);
            vfx_.AddShake(gun.shakeIntensity);
            bool isShotgun = (selectedGunIndex_ == 3);
            vfx_.TriggerWeaponKick(0.55f + gun.recoilPerShot, isShotgun);
            vfx_.SpawnMuzzleSmoke({985.0f, 608.0f});

            if (outcome.reloadStarted) {
                audio_.Play(SND_RELOAD_START);
                instructor_.OnReloadStarted(session_, playerName_);
            }

            // Handle accidental hit on a blue NO-SHOOT hostage target
            if (outcome.hitHostage) {
                audio_.Play(SND_HOSTAGE_PENALTY, 0.02f);
                vfx_.SpawnHostageAlert({outcome.hitCenterX, outcome.hitCenterY});

                std::string hostageSubtitle = "NO-SHOOT PENALTY!";
                if (session_.IsSurvival()) {
                    hostageSubtitle = "NO-SHOOT! -1 LIFE";
                }

                vfx_.SpawnPopup({outcome.hitCenterX, outcome.hitCenterY - 24.0f},
                                "-" + std::to_string(outcome.hostagePenalty),
                                hostageSubtitle,
                                Color{246, 82, 74, 255},
                                26.0f,
                                1.15f);
            }

            // Handle one or more valid target hits from this shot
            if (outcome.hitsInShot > 0) {
                // Raise hit sound pitch slightly as the player's streak climbs
                float streakOffset = static_cast<float>(session_.CurrentStreak() - 1) * 0.045f;
                float comboPitch = 1.0f + ClampFloat(streakOffset, 0.0f, 0.55f);

                bool isGoldHit = outcome.hitBonus
                    || outcome.hitHeadshot
                    || outcome.hitArmorBreak
                    || outcome.hitExplosive
                    || outcome.hitChrono
                    || outcome.hitBossDefeated;

                // Play impact VFX and sound matching the type of target struck
                if (outcome.hitExplosive) {
                    vfx_.TriggerHitmarker(true, true);
                    vfx_.SpawnExplosion({outcome.blastCenterX, outcome.blastCenterY});
                    audio_.Play(SND_EXPLOSION, 0.03f, 1.0f);
                } else if (outcome.hitChrono) {
                    vfx_.TriggerHitmarker(true, true);
                    vfx_.SpawnChronoWarp({outcome.hitCenterX, outcome.hitCenterY});
                    audio_.Play(SND_BULLET_TIME, 0.02f, 1.0f);
                } else if (outcome.hitBossDefeated) {
                    vfx_.TriggerHitmarker(true, true);
                    vfx_.SpawnBossDefeat({outcome.hitCenterX, outcome.hitCenterY});
                    audio_.PlayPitched(SND_ARMOR_BREAK, 0.85f, 0.02f, 1.0f);
                    audio_.PlayPitched(SND_STREAK_UP, 1.28f, 0.01f, 1.0f);
                } else if (outcome.hitBossChip) {
                    vfx_.TriggerHitmarker(outcome.hitHeadshot, outcome.hitHeadshot);
                    vfx_.SpawnArmorSparks({outcome.hitCenterX, outcome.hitCenterY}, outcome.hitHeadshot);
                    SoundId bossChipSound = SND_ARMOR_CLANG;
                    if (outcome.hitHeadshot) {
                        bossChipSound = SND_ARMOR_BREAK;
                    }
                    audio_.PlayPitched(bossChipSound, comboPitch, 0.02f, 1.0f);
                } else if (outcome.hitArmorBreak) {
                    vfx_.TriggerHitmarker(true, true);
                    vfx_.SpawnArmorSparks({outcome.hitCenterX, outcome.hitCenterY}, true);
                    audio_.PlayPitched(SND_ARMOR_BREAK, comboPitch, 0.02f, 1.0f);
                } else if (outcome.hitArmorChip) {
                    vfx_.TriggerHitmarker(false, false);
                    vfx_.SpawnArmorSparks({outcome.hitCenterX, outcome.hitCenterY}, false);
                    audio_.PlayPitched(SND_ARMOR_CLANG, comboPitch, 0.02f, 1.0f);
                } else {
                    bool isCriticalHit = outcome.hitBullseye || outcome.hitHeadshot;
                    vfx_.TriggerHitmarker(isCriticalHit, isGoldHit);
                    vfx_.SpawnHitBurst({outcome.hitCenterX, outcome.hitCenterY}, isCriticalHit, isGoldHit);

                    SoundId hitSound = SND_HIT_PAPER;
                    if (isGoldHit) {
                        hitSound = SND_HIT_BONUS;
                    } else if (outcome.hitBullseye) {
                        hitSound = SND_HIT_BULLSEYE;
                    }
                    audio_.PlayPitched(hitSound, comboPitch, 0.025f, 1.0f);
                }

                // Choose the floating callout subtitle for this hit
                std::string tag;
                if (outcome.hitExplosive) {
                    if (outcome.explosiveKills > 0) {
                        tag = "BLAST x" + std::to_string(outcome.explosiveKills) + " CLEARED!";
                    } else {
                        tag = "CANISTER DETONATED!";
                    }
                } else if (outcome.hitChrono) {
                    tag = "BULLET TIME 3.5s!";
                } else if (outcome.hitBossDefeated) {
                    if (outcome.bossLifeRestored) {
                        tag = "BOSS DOWN! +5s +1 LIFE";
                    } else {
                        tag = "JUGGERNAUT DOWN! +5s";
                    }
                } else if (outcome.hitBossChip) {
                    if (outcome.hitHeadshot) {
                        tag = "BOSS CRIT -" + std::to_string(outcome.bossDamageDealt) + " HP!";
                    } else {
                        tag = "BOSS -" + std::to_string(outcome.bossDamageDealt) + " HP";
                    }
                } else if (outcome.hitArmorBreak && outcome.hitHeadshot) {
                    tag = "ARMOR HEADSHOT!";
                } else if (outcome.hitArmorBreak) {
                    tag = "ARMOR SHATTER!";
                } else if (outcome.hitArmorChip) {
                    tag = "ARMOR CRACKED!";
                } else if (outcome.hitHeadshot && outcome.hitBonus) {
                    tag = "HEADSHOT x3!";
                } else if (outcome.hitHeadshot) {
                    tag = "HEADSHOT! x2";
                } else if (outcome.hitBonus) {
                    tag = "BONUS x3";
                } else if (outcome.hitBullseye) {
                    tag = "BULLSEYE!";
                }

                // Append either a Survival time bonus or the active combo multiplier
                if (outcome.timeBonusAdded >= 0.05f && !outcome.hitBossDefeated) {
                    char timeBuffer[24];
                    std::snprintf(timeBuffer, sizeof(timeBuffer), "+%.1fs", outcome.timeBonusAdded);
                    if (tag.empty()) {
                        tag = std::string(timeBuffer);
                    } else {
                        tag = tag + "  " + timeBuffer;
                    }
                } else if (session_.ComboMultiplier() > 1.01f
                           && !outcome.hitArmorChip
                           && !outcome.hitBossChip
                           && !outcome.hitExplosive
                           && !outcome.hitChrono) {
                    char comboBuffer[24];
                    std::snprintf(comboBuffer, sizeof(comboBuffer), "x%.2g COMBO", session_.ComboMultiplier());
                    if (tag.empty()) {
                        tag = std::string(comboBuffer);
                    } else {
                        tag = tag + " | " + comboBuffer;
                    }
                }

                // Pick the floating score popup color based on the hit category
                Color popupColor = colors::kGreen;
                if (outcome.hitChrono) {
                    popupColor = Color{112, 238, 255, 255};
                } else if (outcome.hitExplosive) {
                    popupColor = colors::kOrange;
                } else if (outcome.hitArmorChip || (outcome.hitBossChip && !outcome.hitHeadshot)) {
                    popupColor = colors::kBlue;
                } else if (isGoldHit) {
                    popupColor = colors::kGold;
                }

                float popupFontSize = 22.0f;
                if (isGoldHit || outcome.hitBullseye) {
                    popupFontSize = 26.0f;
                }

                vfx_.SpawnPopup({outcome.hitCenterX, outcome.hitCenterY - 22.0f},
                                "+" + std::to_string(outcome.pointsEarned),
                                tag,
                                popupColor,
                                popupFontSize);

                // Trigger center-screen banner announcements for major events
                if (outcome.bossSpawned) {
                    audio_.Play(SND_BOSS_ALARM, 0.01f, 1.0f);
                    vfx_.AddShake(5.5f);
                    vfx_.SpawnPopup({640.0f, 168.0f},
                                    "JUGGERNAUT BOSS INCOMING!",
                                    "HEADSHOTS DEAL 3x DAMAGE!",
                                    Color{246, 82, 74, 255},
                                    28.0f,
                                    1.65f);
                } else if (outcome.gunGamePromoted) {
                    selectedGunIndex_ = outcome.promotedGunIndex;
                    audio_.PlayPitched(SND_STREAK_UP, 1.24f, 0.01f, 1.0f);

                    std::string promoTitle;
                    std::string promoSubtitle;
                    if (outcome.gunGameMastered) {
                        promoTitle = "ARSENAL MASTERED!";
                        promoSubtitle = "+" + std::to_string(kGunGameMasterBonus) + " PTS  |  LOOPING";
                    } else {
                        promoTitle = "TIER UP -> " + std::string(kGuns[outcome.promotedGunIndex].name);
                        promoSubtitle = "+" + std::to_string(kGunGameTierBonus) + " PTS  |  TIER "
                            + std::to_string(outcome.promotedGunIndex + 1) + "/6";
                    }

                    vfx_.SpawnPopup({640.0f, 164.0f}, promoTitle, promoSubtitle, colors::kGold, 28.0f, 1.45f);
                } else if (outcome.survivalWaveUp) {
                    audio_.PlayPitched(SND_STREAK_UP, 1.15f, 0.01f, 1.0f);

                    std::string waveSubtitle = "+50 PTS  |  +3.0s TIME";
                    if (outcome.survivalLifeRestored) {
                        waveSubtitle = "+50 PTS  |  +3.0s  |  +1 LIFE!";
                    }

                    vfx_.SpawnPopup({640.0f, 164.0f},
                                    "WAVE " + std::to_string(outcome.newWave) + "!",
                                    waveSubtitle,
                                    colors::kGreen,
                                    28.0f,
                                    1.45f);
                } else if (outcome.streakMilestone) {
                    float milestonePitch = 1.0f + ClampFloat(static_cast<float>(session_.CurrentStreak()) * 0.02f, 0.0f, 0.35f);
                    audio_.PlayPitched(SND_STREAK_UP, milestonePitch, 0.01f, 1.0f);

                    std::string tierLabel = ComboTierLabel(session_.CurrentStreak());
                    std::string milestoneSubtitle = "+" + std::to_string(outcome.streakBonusAwarded) + " BONUS";
                    if (!tierLabel.empty()) {
                        milestoneSubtitle = milestoneSubtitle + "  |  " + tierLabel;
                    }

                    vfx_.SpawnPopup({640.0f, 128.0f},
                                    std::to_string(session_.CurrentStreak()) + " HIT STREAK!",
                                    milestoneSubtitle,
                                    colors::kGold,
                                    28.0f,
                                    1.2f);
                }
            } else if (!outcome.hitHostage) {
                // Shot missed every target -> play wall thud and spawn dust puffs at each pellet
                audio_.Play(SND_MISS_THUD);
                for (int i = 0; i < outcome.pelletCount; ++i) {
                    vfx_.SpawnMissDust({outcome.pellets[i].x, outcome.pellets[i].y});
                }
            }

            if (session_.IsGunGame()) {
                selectedGunIndex_ = session_.GunGameGunIndex();
                session_.SetLaserSightActive(history_.IsGunLaserEquipped(selectedGunIndex_));
            }

            instructor_.OnShotFired(outcome, session_, SelectedGun(), playerName_);

            if (session_.IsFinished()) {
                CompleteSession();
                return;
            }
        }
    }

    // ------------------------------------------------------------------------
    // Step 6: Live Personal Best & #1 Leaderboard Record Detection
    // ------------------------------------------------------------------------
    if (!session_.IsFreePractice()) {
        int currentPoints = session_.TotalPoints();

        if (runTop1Target_ > 0 && !announcedTop1Beat_ && currentPoints > runTop1Target_) {
            announcedTop1Beat_ = true;
            announcedPbBeat_ = true;
            audio_.PlayPitched(SND_STREAK_UP, 1.35f, 0.01f, 1.0f);
            vfx_.SpawnPopup({640.0f, 134.0f},
                            "NEW #1 LEADERBOARD!",
                            "SURPASSED " + FormatGroupedNumber(runTop1Target_) + " PTS!",
                            colors::kGold,
                            27.0f,
                            1.45f);
            instructor_.OnRecordBroken(true, playerName_);
        } else if (runPbTarget_ > 0 && !announcedPbBeat_ && currentPoints > runPbTarget_) {
            announcedPbBeat_ = true;
            audio_.PlayPitched(SND_STREAK_UP, 1.28f, 0.01f, 1.0f);
            vfx_.SpawnPopup({640.0f, 134.0f},
                            "NEW PERSONAL BEST!",
                            "BEAT " + FormatGroupedNumber(runPbTarget_) + " PTS!",
                            colors::kGreen,
                            26.0f,
                            1.35f);
            instructor_.OnRecordBroken(false, playerName_);
        }
    }

    // ------------------------------------------------------------------------
    // Step 7: Advance Instructor Coaching, Smooth Score Counter, and VFX
    // ------------------------------------------------------------------------
    instructor_.Update(deltaSeconds, session_, SelectedGun(), playerName_);
    if (instructor_.ConsumeCueSound()) {
        audio_.Play(SND_UI_HOVER, 0.04f, 0.22f);
    }

    float scoreTarget = static_cast<float>(session_.TotalPoints());
    float scoreLerpFactor = ClampFloat(deltaSeconds * 14.0f, 0.0f, 1.0f);
    displayScore_ += (scoreTarget - displayScore_) * scoreLerpFactor;

    vfx_.Update(deltaSeconds);
}

// Advances the End-of-Session Clipboard reveal animation and handles its bottom tabs
void App::UpdateClipboard(const Input& input, float deltaSeconds) {
    clipboardElapsed_ += deltaSeconds;

    // Clicking or pressing Space skips straight to the fully revealed clipboard
    if (clipboardElapsed_ < 4.0f && (input.space || input.clicked)) {
        clipboardElapsed_ = 4.0f;
    }

    // Play typewriter key clicks while the remarks paragraph types out (2.0s to 3.3s)
    if (clipboardElapsed_ >= 2.0f && clipboardElapsed_ <= 3.3f) {
        float typingProgress = ClampFloat((clipboardElapsed_ - 2.0f) / 1.2f, 0.0f, 1.0f);
        int typedCharacters = static_cast<int>(180.0f * typingProgress);
        if (typedCharacters / 5 > lastTypedChars_ / 5) {
            audio_.Play(SND_TYPEWRITER_KEY, 0.08f, 0.25f);
        }
        lastTypedChars_ = typedCharacters;
    }

    // Play heavy rubber-stamp thud when the PASSED / TRY AGAIN stamp lands at 3.6s
    if (!stampSoundPlayed_ && clipboardElapsed_ >= 3.6f) {
        stampSoundPlayed_ = true;
        audio_.Play(SND_STAMP_THUD, 0.02f);
    }

    bool tabsVisible = (clipboardElapsed_ >= 4.0f);

    if (input.mute || (tabsVisible && Clicked(input, ClipboardTabRect(3)))) {
        audio_.ToggleMusicMute();
        SaveProgress();
    }

    if (tabsVisible) {
        if (input.retry || Clicked(input, ClipboardTabRect(0))) {
            audio_.Play(SND_UI_CLICK);
            StartSession();
        } else if (input.next || Clicked(input, ClipboardTabRect(1))) {
            audio_.Play(SND_UI_CLICK);
            ChangeState(STATE_GUN_VAULT);
        } else if (input.escape || Clicked(input, ClipboardTabRect(2))) {
            audio_.Play(SND_UI_CLICK);
            ChangeState(STATE_ENDING_SCREEN);
        }
    }
}

// Master per-frame update: advances global timers, active screen logic, music, and menu video
void App::Update(const Input& input, float deltaSeconds) {
    if (!std::isfinite(deltaSeconds) || deltaSeconds < 0.0f) {
        deltaSeconds = 0.0f;
    }

    elapsed_ += deltaSeconds;
    mouse_ = input.mouse;

    // Global 'V' key toggles sound effects (disabled while typing a name so 'v' can be typed)
    bool typingPlayerName = (state_ == STATE_TERMS_AND_NAME && termsFocus_ == kTermsFocusName);
    if (input.toggleSfx && !typingPlayerName) {
        audio_.ToggleSfx();
        SaveProgress();
    }

    // Dispatch input and simulation to whichever screen is currently active
    switch (state_) {
        case STATE_MAIN_MENU:
            UpdateMainMenu(input);
            break;

        case STATE_HOW_TO_PLAY:
            if (input.mute) {
                audio_.ToggleMusicMute();
                SaveProgress();
            }
            if (input.escape || input.enter || Clicked(input, HowToPlayBackRect())) {
                audio_.Play(SND_UI_CLICK);
                ChangeState(STATE_MAIN_MENU);
            }
            break;

        case STATE_TERMS_AND_NAME:
            UpdateTerms(input);
            break;

        case STATE_GUN_VAULT:
            UpdateVault(input);
            break;

        case STATE_SHOOTING_RANGE:
            UpdateRange(input, deltaSeconds);
            break;

        case STATE_END_CLIPBOARD:
            UpdateClipboard(input, deltaSeconds);
            break;

        case STATE_ENDING_SCREEN:
            if (Clicked(input, EndingButtonRect(0)) || input.enter) {
                audio_.Play(SND_UI_CLICK);
                ChangeState(STATE_MAIN_MENU);
            } else if (Clicked(input, EndingButtonRect(1))) {
                exitProgram_ = true;
            }
            break;
    }

    // Keep streaming background music buffers filled
    if (UsesMenuMusic(state_) || state_ == STATE_END_CLIPBOARD) {
        audio_.UpdateMusic();
    }

    // Upload the next decoded video frame on the Main Menu when ready
    if (state_ == STATE_MAIN_MENU && hasMenuVideoTex_ && menuVideo_.Update(deltaSeconds) && menuVideo_.FrameRgba() != nullptr) {
        UpdateTexture(menuVideoTex_, menuVideo_.FrameRgba());
        audio_.UpdateMusic();
    }
}

// ============================================================================
// Camera, Clipping, Night Ops Lightmap, and Master Drawing
// ============================================================================

// Builds a 2D camera that maps our 1280x720 virtual screen into the window viewport
Camera2D App::MakeCamera(Vector2 shakeOffset) const {
    float scale = 1.0f;
    if (viewport_.width > 0.0f) {
        scale = viewport_.width / static_cast<float>(kScreenWidth);
    }

    Camera2D camera = {};
    camera.offset = {viewport_.x + shakeOffset.x * scale, viewport_.y + shakeOffset.y * scale};
    camera.target = {0.0f, 0.0f};
    camera.rotation = 0.0f;
    camera.zoom = scale;
    return camera;
}

// Clips all drawing strictly to the active 16:9 viewport rectangle
void App::BeginViewportScissor() const {
    int scissorX = static_cast<int>(std::floor(viewport_.x));
    int scissorY = static_cast<int>(std::floor(viewport_.y));
    int scissorWidth = static_cast<int>(std::ceil(viewport_.width));
    int scissorHeight = static_cast<int>(std::ceil(viewport_.height));
    BeginScissorMode(scissorX, scissorY, scissorWidth, scissorHeight);
}

// Clips all drawing to a sub-rectangle given in logical 1280x720 coordinates
void App::BeginLogicalScissor(float x, float y, float width, float height) const {
    float scale = 1.0f;
    if (viewport_.width > 0.0f) {
        scale = viewport_.width / static_cast<float>(kScreenWidth);
    }

    int scissorX = static_cast<int>(std::floor(viewport_.x + x * scale));
    int scissorY = static_cast<int>(std::floor(viewport_.y + y * scale));
    int scissorWidth = static_cast<int>(std::ceil(width * scale));
    int scissorHeight = static_cast<int>(std::ceil(height * scale));
    BeginScissorMode(scissorX, scissorY, scissorWidth, scissorHeight);
}

// Renders the 320x180 darkness & light overlay texture for Night Ops mode
void App::UpdateNightOpsLightMap() {
    if (!hasLightMap_) {
        return;
    }

    const float scaleX = 320.0f / static_cast<float>(kScreenWidth);
    const float scaleY = 180.0f / static_cast<float>(kScreenHeight);

    BeginTextureMode(lightMap_);

    // Fill the lightmap with near-black ambient night darkness
    ClearBackground(Color{14, 19, 29, 255});

    // Gunshot muzzle flash momentarily illuminates the entire shooting bay!
    if (vfx_.MuzzleFlash() > 0.0f) {
        float flashIntensity = ClampFloat(vfx_.MuzzleFlash() / 0.075f, 0.0f, 1.0f);
        DrawRectangle(0, 0, 320, 180, Fade(Color{255, 224, 168, 255}, flashIntensity * 0.64f));
    }

    // Use additive blending so overlapping light cones brighten each other naturally
    BeginBlendMode(BLEND_ADDITIVE);

    // Faint glowing beacons on special targets so they stand out dramatically in the dark
    const Target* targets = session_.Targets();
    for (int i = 0; i < kMaxTargets; ++i) {
        if (!targets[i].active || targets[i].isHit) {
            continue;
        }

        int targetLightX = static_cast<int>(targets[i].x * scaleX);
        int targetLightY = static_cast<int>(targets[i].y * scaleY);

        if (targets[i].IsExplosive()) {
            DrawCircleGradient(targetLightX, targetLightY, 30.0f, Color{165, 58, 38, 255}, Color{0, 0, 0, 0});
        } else if (targets[i].IsChrono()) {
            DrawCircleGradient(targetLightX, targetLightY, 30.0f, Color{42, 165, 200, 255}, Color{0, 0, 0, 0});
        } else if (targets[i].IsJuggernaut()) {
            DrawCircleGradient(targetLightX, targetLightY, 44.0f, Color{155, 42, 42, 255}, Color{0, 0, 0, 0});
        } else if (targets[i].IsBonusTarget()) {
            DrawCircleGradient(targetLightX, targetLightY, 22.0f, Color{120, 96, 36, 255}, Color{0, 0, 0, 0});
        }
    }

    // Active explosion and chrono shockwaves cast bright light across the bay
    const Shockwave* shockwaves = vfx_.Shockwaves();
    for (int i = 0; i < vfx_.ShockwaveCount(); ++i) {
        float alpha = ClampFloat(shockwaves[i].life / shockwaves[i].maxLife, 0.0f, 1.0f);
        int waveX = static_cast<int>(shockwaves[i].pos.x * scaleX);
        int waveY = static_cast<int>(shockwaves[i].pos.y * scaleY);
        float waveRadius = shockwaves[i].radius * scaleX * 0.85f;
        DrawCircleGradient(waveX, waveY, waveRadius, Fade(shockwaves[i].color, alpha * 0.90f), Color{0, 0, 0, 0});
    }

    // Tactical flashlight beam centered on the player's crosshair (wide outer cone + bright core)
    int mouseLightX = static_cast<int>(mouse_.x * scaleX);
    int mouseLightY = static_cast<int>(mouse_.y * scaleY);
    DrawCircleGradient(mouseLightX, mouseLightY, 56.0f, Color{255, 252, 238, 255}, Color{0, 0, 0, 0});
    DrawCircleGradient(mouseLightX, mouseLightY, 32.0f, Color{140, 140, 130, 255}, Color{0, 0, 0, 0});
    if (!paused_ && !session_.IsReloading() && IsActiveGunLaserEquipped()) {
        DrawCircleGradient(mouseLightX, mouseLightY, 14.0f, Color{195, 36, 32, 255}, Color{0, 0, 0, 0});
    }

    EndBlendMode();
    EndTextureMode();
}

// Draws the currently active screen and overlays the custom aiming crosshair on top
void App::Draw(Rectangle viewport) {
    if (viewport.width < 1.0f || viewport.height < 1.0f) {
        return;
    }

    viewport_ = viewport;

    // Refresh the offscreen Night Ops lightmap before beginning the main scene pass
    if (state_ == STATE_SHOOTING_RANGE && session_.NightOps() && hasLightMap_) {
        UpdateNightOpsLightMap();
    }

    BeginViewportScissor();
    BeginMode2D(MakeCamera());

    switch (state_) {
        case STATE_MAIN_MENU:
            DrawMainMenu(*this);
            break;
        case STATE_HOW_TO_PLAY:
            DrawHowToPlay(*this);
            break;
        case STATE_TERMS_AND_NAME:
            DrawTermsAndName(*this);
            break;
        case STATE_GUN_VAULT:
            DrawGunVault(*this);
            break;
        case STATE_SHOOTING_RANGE:
            DrawShootingRange(*this);
            break;
        case STATE_END_CLIPBOARD:
            DrawEndClipboard(*this);
            break;
        case STATE_ENDING_SCREEN:
            DrawEndingScreen(*this);
            break;
    }

    // Determine whether the crosshair is actively aiming on the live range
    bool inActiveRange = (state_ == STATE_SHOOTING_RANGE && !paused_);

    // Check which target (if any) sits directly under the crosshair:
    //   0 = empty background, 1 = hostile target, 2 = blue NO-SHOOT hostage
    int hoverKind = 0;
    if (inActiveRange) {
        const Target* targets = session_.Targets();
        for (int i = kMaxTargets - 1; i >= 0; --i) {
            if (targets[i].active && !targets[i].isHit && IsInsideTargetHitbox(targets[i], mouse_.x, mouse_.y)) {
                if (targets[i].IsHostage()) {
                    hoverKind = 2;
                } else {
                    hoverKind = 1;
                }
                break;
            }
        }
    }

    // Gather live weapon feedback values for the crosshair (zeroed out on menu screens)
    float muzzleFlash = 0.0f;
    float spreadPx = 0.0f;
    float hitmarkerAlpha = 0.0f;
    float reloadProgress = 0.0f;
    ActiveReloadState reloadState = RELOAD_NONE;
    bool activeReloadBoost = false;

    if (inActiveRange) {
        muzzleFlash = vfx_.MuzzleFlash();
        spreadPx = session_.CurrentSpreadPx(SelectedGun());
        hitmarkerAlpha = vfx_.HitmarkerAlpha();
        reloadProgress = session_.ReloadProgress();
        reloadState = session_.ReloadState();
        activeReloadBoost = session_.HasActiveReloadBuff();
    }

    UiCrosshair(mouse_,
                muzzleFlash,
                spreadPx,
                hitmarkerAlpha,
                vfx_.HitmarkerIsGold(),
                reloadProgress,
                hoverKind,
                reloadState,
                activeReloadBoost,
                history_.EquippedReticle());

    EndMode2D();
    EndScissorMode();
}

}  // namespace sr
