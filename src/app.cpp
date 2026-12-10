#include "app.hpp"
#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>

namespace sr {

namespace {
bool UsesMenuMusic(GameState state) noexcept {
    return state == GameState::MainMenu ||
           state == GameState::HowToPlay ||
           state == GameState::TermsAndName ||
           state == GameState::GunVault;
}

bool Clicked(const Input& input, Rectangle rect) {
    return input.clicked && CheckCollisionPointRec(input.mouse, rect);
}

Font LoadUiFont(const std::string& filename, bool& owned) {
    std::string path;
    owned = false;
    if (App::FindAsset(filename, path)) {
        int fileSize = 0;
        unsigned char* fileData = LoadFileData(path.c_str(), &fileSize);
        if (fileData != nullptr && fileSize > 0) {
            constexpr int kFontBaseSize = 96;
            constexpr int kAsciiCount = 95;
            constexpr int kGlyphCount = kAsciiCount + 1;
            constexpr int kGlyphPadding = 8;

            std::array<int, kGlyphCount> codepoints{};
            for (int i = 0; i < kAsciiCount; ++i) {
                codepoints[static_cast<std::size_t>(i)] = 32 + i;
            }
            codepoints[static_cast<std::size_t>(kAsciiCount)] = 0x00A9;  // Copyright symbol

            Font loaded{};
            loaded.baseSize = kFontBaseSize;
            loaded.glyphCount = kGlyphCount;
            loaded.glyphPadding = kGlyphPadding;
            loaded.glyphs = LoadFontData(fileData, fileSize, kFontBaseSize, codepoints.data(), kGlyphCount, FONT_DEFAULT);
            UnloadFileData(fileData);

            if (loaded.glyphs != nullptr) {
                Image atlas = GenImageFontAtlas(loaded.glyphs, &loaded.recs, kGlyphCount, kFontBaseSize, kGlyphPadding, 0);
                loaded.texture = LoadTextureFromImage(atlas);
                UnloadImage(atlas);
                if (loaded.texture.id != 0) {
                    GenTextureMipmaps(&loaded.texture);
                    SetTextureFilter(loaded.texture, TEXTURE_FILTER_TRILINEAR);
                    owned = true;
                    return loaded;
                }
                UnloadFont(loaded);
            }
        }
    }
    return GetFontDefault();
}
}  // namespace

App::App() = default;
App::~App() { Shutdown(); }

Rectangle App::MainButtonRect(int index) {
    return {112.0f, 296.0f + 68.0f * static_cast<float>(index), 534.0f, 53.0f};
}
Rectangle App::MainSettingsIconRect() { return {1206.0f, 34.0f, 54.0f, 54.0f}; }
Rectangle App::SettingsModalRect() { return {330.0f, 96.0f, 620.0f, 528.0f}; }
Rectangle App::SettingsCloseXRect() { return {904.0f, 110.0f, 32.0f, 32.0f}; }
Rectangle App::SettingsSliderMinusRect(int row) {
    return {364.0f, 188.0f + static_cast<float>(row) * 72.0f, 34.0f, 30.0f};
}
Rectangle App::SettingsSliderTrackRect(int row) {
    return {408.0f, 196.0f + static_cast<float>(row) * 72.0f, 464.0f, 14.0f};
}
Rectangle App::SettingsSliderPlusRect(int row) {
    return {882.0f, 188.0f + static_cast<float>(row) * 72.0f, 34.0f, 30.0f};
}
Rectangle App::SettingsToggleRect(int index) {
    return {index % 2 == 0 ? 364.0f : 650.0f,
            398.0f + static_cast<float>(index / 2) * 48.0f, 266.0f, 36.0f};
}
Rectangle App::SettingsResetRect() { return {364.0f, 548.0f, 210.0f, 46.0f}; }
Rectangle App::SettingsDoneRect() { return {604.0f, 548.0f, 312.0f, 46.0f}; }
Rectangle App::TermsRowRect(int index) {
    return {132.0f, 110.0f + 77.0f * static_cast<float>(index), 1016.0f, 69.0f};
}
Rectangle App::TermsSelectAllRect() { return {958.0f, 497.0f, 190.0f, 36.0f}; }
Rectangle App::TermsMusicToggleRect() { return {796.0f, 634.0f, 174.0f, 30.0f}; }
Rectangle App::TermsSfxToggleRect() { return {980.0f, 634.0f, 150.0f, 30.0f}; }
Rectangle App::NameInputRect() { return {140.0f, 544.0f, 620.0f, 76.0f}; }
Rectangle App::ProceedButtonRect() { return {800.0f, 548.0f, 330.0f, 68.0f}; }
Rectangle App::VaultModePillRect(int index) {
    return {26.0f + static_cast<float>(index) * 176.0f, 16.0f, 168.0f, 32.0f};
}
Rectangle App::VaultMusicToggleRect() { return {744.0f, 16.0f, 152.0f, 32.0f}; }
Rectangle App::VaultSfxToggleRect() { return {904.0f, 16.0f, 134.0f, 32.0f}; }
Rectangle App::VaultInfiniteAmmoRect() { return {1048.0f, 16.0f, 206.0f, 32.0f}; }
Rectangle App::VaultCardRect(int index) {
    return {26.0f + 420.0f * static_cast<float>(index % 3),
            58.0f + 278.0f * static_cast<float>(index / 3), 400.0f, 268.0f};
}
Rectangle App::ClipboardTabRect(int index) {
    constexpr float x[4] = {190.0f, 385.0f, 580.0f, 895.0f};
    constexpr float w[4] = {180.0f, 180.0f, 290.0f, 235.0f};
    return {x[index], 671.0f, w[index], 39.0f};
}
Rectangle App::EndingButtonRect(int index) {
    return index == 0 ? Rectangle{355.0f, 393.0f, 370.0f, 58.0f}
                      : Rectangle{747.0f, 393.0f, 178.0f, 58.0f};
}
Rectangle App::PauseButtonRect(int index) {
    return {470.0f, 250.0f + static_cast<float>(index) * 58.0f, 340.0f, 46.0f};
}

bool App::FindAsset(const std::string& relativePath, std::string& outPath) {
    const std::string appDir = GetApplicationDirectory() ? GetApplicationDirectory() : "";
    const std::array<std::string, 3> candidates = {{
        appDir + "assets/" + relativePath,
        "assets/" + relativePath,
        appDir + "../assets/" + relativePath
    }};
    for (const auto& c : candidates) {
        if (FileExists(c.c_str())) {
            outPath = c;
            return true;
        }
    }
    outPath.clear();
    return false;
}

void App::Init(bool noAudio, const std::string& musicOverride) {
    Shutdown();
    state_ = GameState::MainMenu;
    playerName_.clear();
    termsFocus_ = kTermsFocusName;
    nextSeed_ = static_cast<std::uint32_t>(std::time(nullptr));
    font_ = LoadUiFont("fonts/BarlowSemiCondensed-Regular.ttf", ownsFont_);
    bold_ = LoadUiFont("fonts/BarlowSemiCondensed-SemiBold.ttf", ownsBold_);

    std::string instructorPath;
    if (FindAsset("instructor_aneeq.png", instructorPath)) {
        Texture2D tex = LoadTexture(instructorPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            instructorTex_ = tex;
            hasInstructorTex_ = true;
        }
    }

    std::string instructorAvatarPath;
    if (FindAsset("instructor_avatar.png", instructorAvatarPath)) {
        Texture2D tex = LoadTexture(instructorAvatarPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            instructorAvatarTex_ = tex;
            hasInstructorAvatarTex_ = true;
        }
    }

    std::string logoPath;
    if (FindAsset("club_logo.png", logoPath)) {
        Texture2D tex = LoadTexture(logoPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            clubLogoTex_ = tex;
            hasClubLogoTex_ = true;
        }
    }

    std::string aneeqLogoPath;
    if (FindAsset("aneeq_logo.png", aneeqLogoPath)) {
        Texture2D tex = LoadTexture(aneeqLogoPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            aneeqLogoTex_ = tex;
            hasAneeqLogoTex_ = true;
        }
    }

    std::string unitBadgePath;
    if (FindAsset("unit_badge.png", unitBadgePath)) {
        Texture2D tex = LoadTexture(unitBadgePath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            unitBadgeTex_ = tex;
            hasUnitBadgeTex_ = true;
        }
    }

    std::string forceBadgePath;
    if (FindAsset("force_badge.png", forceBadgePath)) {
        Texture2D tex = LoadTexture(forceBadgePath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            forceBadgeTex_ = tex;
            hasForceBadgeTex_ = true;
        }
    }

    std::string stampPassedPath;
    if (FindAsset("stamp_passed.png", stampPassedPath)) {
        Texture2D tex = LoadTexture(stampPassedPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            stampPassedTex_ = tex;
            hasStampPassedTex_ = true;
        }
    }

    std::string stampTryAgainPath;
    if (FindAsset("stamp_try_again.png", stampTryAgainPath)) {
        Texture2D tex = LoadTexture(stampTryAgainPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            stampTryAgainTex_ = tex;
            hasStampTryAgainTex_ = true;
        }
    }

    constexpr std::array<const char*, kGunCount> kGunAssetPaths = {{
        "guns/p9_sidearm.png",
        "guns/smg9.png",
        "guns/ar7_carbine.png",
        "guns/sg12_scatter.png",
        "guns/mk2_dmr.png",
        "guns/jf40_revolver.png"
    }};
    for (std::size_t i = 0; i < kGunCount; ++i) {
        std::string gunPath;
        if (FindAsset(kGunAssetPaths[i], gunPath)) {
            Texture2D tex = LoadTexture(gunPath.c_str());
            if (tex.id != 0) {
                GenTextureMipmaps(&tex);
                SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
                gunTextures_[i] = tex;
                hasGunTexture_[i] = true;
            }
        }
    }

    std::string settingsIconPath;
    if (FindAsset("settings_icon.png", settingsIconPath)) {
        Texture2D tex = LoadTexture(settingsIconPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            settingsIconTex_ = tex;
            hasSettingsIconTex_ = true;
        }
    }

    std::string gunVaultBgPath;
    if (FindAsset("gun_vault_bg.png", gunVaultBgPath)) {
        Texture2D tex = LoadTexture(gunVaultBgPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            gunVaultBgTex_ = tex;
            hasGunVaultBgTex_ = true;
        }
    }

    std::string targetPath;
    if (FindAsset("target_sprite.png", targetPath)) {
        Texture2D tex = LoadTexture(targetPath.c_str());
        if (tex.id != 0) {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            targetTex_ = tex;
            hasTargetTex_ = true;
        }
    }

    std::string menuVideoPath;
    if (FindAsset("menu_bg.mp4", menuVideoPath) && menuVideo_.Open(menuVideoPath) &&
        menuVideo_.FrameRgba() != nullptr) {
        Image img{};
        img.data = const_cast<std::uint8_t*>(menuVideo_.FrameRgba());
        img.width = menuVideo_.Width();
        img.height = menuVideo_.Height();
        img.mipmaps = 1;
        img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        Texture2D tex = LoadTextureFromImage(img);
        if (tex.id != 0) {
            SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
            menuVideoTex_ = tex;
            hasMenuVideoTex_ = true;
        }
    }

    bool savedMuted = false;
    bool savedSfx = true;
    float savedMasterVol = 1.0f;
    float savedMusicVol = 0.65f;
    float savedSfxVol = 1.0f;
    bool savedInfiniteAmmo = false;
    std::string ignoredSavedName;
    history_.LoadFromFile(savePath_, ignoredSavedName, savedMuted, savedSfx,
                          &savedMasterVol, &savedMusicVol, &savedSfxVol, &savedInfiniteAmmo);
    infiniteAmmoPref_ = savedInfiniteAmmo;

    std::string musicPath = musicOverride;
    if (musicPath.empty()) FindAsset("gta6_theme.mp3", musicPath);
    std::string menuMusicPath;
    FindAsset("menu_theme.mp3", menuMusicPath);
    audio_.Init(noAudio, musicPath, menuMusicPath, savedMuted, savedSfx);
    audio_.SetMasterVolumeLevel(savedMasterVol);
    audio_.SetMusicVolumeLevel(savedMusicVol);
    audio_.SetSfxVolumeLevel(savedSfxVol);
    audio_.StartMenuMusic();
    initialized_ = true;
}

void App::Shutdown() {
    if (initialized_) SaveProgress();
    session_.Dispose();
    audio_.Shutdown();
    if (ownsFont_) { UnloadFont(font_); ownsFont_ = false; }
    if (ownsBold_) { UnloadFont(bold_); ownsBold_ = false; }
    if (hasInstructorTex_) { UnloadTexture(instructorTex_); hasInstructorTex_ = false; instructorTex_ = {}; }
    if (hasInstructorAvatarTex_) { UnloadTexture(instructorAvatarTex_); hasInstructorAvatarTex_ = false; instructorAvatarTex_ = {}; }
    if (hasClubLogoTex_) { UnloadTexture(clubLogoTex_); hasClubLogoTex_ = false; clubLogoTex_ = {}; }
    if (hasAneeqLogoTex_) { UnloadTexture(aneeqLogoTex_); hasAneeqLogoTex_ = false; aneeqLogoTex_ = {}; }
    if (hasUnitBadgeTex_) { UnloadTexture(unitBadgeTex_); hasUnitBadgeTex_ = false; unitBadgeTex_ = {}; }
    if (hasForceBadgeTex_) { UnloadTexture(forceBadgeTex_); hasForceBadgeTex_ = false; forceBadgeTex_ = {}; }
    if (hasStampPassedTex_) { UnloadTexture(stampPassedTex_); hasStampPassedTex_ = false; stampPassedTex_ = {}; }
    if (hasStampTryAgainTex_) { UnloadTexture(stampTryAgainTex_); hasStampTryAgainTex_ = false; stampTryAgainTex_ = {}; }
    if (hasSettingsIconTex_) { UnloadTexture(settingsIconTex_); hasSettingsIconTex_ = false; settingsIconTex_ = {}; }
    if (hasGunVaultBgTex_) { UnloadTexture(gunVaultBgTex_); hasGunVaultBgTex_ = false; gunVaultBgTex_ = {}; }
    if (hasTargetTex_) { UnloadTexture(targetTex_); hasTargetTex_ = false; targetTex_ = {}; }
    if (hasMenuVideoTex_) { UnloadTexture(menuVideoTex_); hasMenuVideoTex_ = false; menuVideoTex_ = {}; }
    menuVideo_.Close();
    for (std::size_t i = 0; i < kGunCount; ++i) {
        if (hasGunTexture_[i]) {
            UnloadTexture(gunTextures_[i]);
            hasGunTexture_[i] = false;
            gunTextures_[i] = {};
        }
    }
    initialized_ = false;
}

const Texture2D* App::GunTexture(int index) const noexcept {
    if (index < 0 || index >= static_cast<int>(kGunCount)) return nullptr;
    const std::size_t idx = static_cast<std::size_t>(index);
    return hasGunTexture_[idx] ? &gunTextures_[idx] : nullptr;
}

void App::SaveProgress() const {
    history_.SaveToFile(savePath_, "", audio_.IsMusicMuted(), audio_.IsSfxEnabled(),
                        audio_.MasterVolume(), audio_.MusicVolume(), audio_.SfxVolume(),
                        infiniteAmmoPref_);
}

Input App::PollInput(Rectangle viewport) const {
    Input input{};
    const Vector2 rawMouse = GetMousePosition();
    const float sx = viewport.width > 0.0f ? static_cast<float>(kScreenWidth) / viewport.width : 1.0f;
    const float sy = viewport.height > 0.0f ? static_cast<float>(kScreenHeight) / viewport.height : 1.0f;
    input.mouse = {
        std::clamp((rawMouse.x - viewport.x) * sx, 0.0f, static_cast<float>(kScreenWidth)),
        std::clamp((rawMouse.y - viewport.y) * sy, 0.0f, static_cast<float>(kScreenHeight))
    };
    input.clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    input.held = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    input.rightClicked = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    input.enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    input.escape = IsKeyPressed(KEY_ESCAPE);
    input.left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
    input.right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
    input.up = IsKeyPressed(KEY_UP);
    input.down = IsKeyPressed(KEY_DOWN);
    input.tab = IsKeyPressed(KEY_TAB);
    input.space = IsKeyPressed(KEY_SPACE);
    input.backspace = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);
    input.retry = IsKeyPressed(KEY_R);
    input.next = IsKeyPressed(KEY_N);
    input.mute = IsKeyPressed(KEY_M);
    input.toggleSfx = IsKeyPressed(KEY_V);
    input.pause = IsKeyPressed(KEY_P);
    input.toggleFullscreen = IsKeyPressed(KEY_F11) ||
                             ((IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) && IsKeyPressed(KEY_ENTER));
    input.fullscreenKey = IsKeyPressed(KEY_F);
    for (int k = 0; k < 6; ++k) {
        if (IsKeyPressed(KEY_ONE + k)) input.numberKey = k;
    }
    int codepoint = 0;
    while ((codepoint = GetCharPressed()) > 0) {
        if (input.characters.size() < 64) input.characters.push_back(codepoint);
    }
    return input;
}

void App::ToggleFullscreenMode() {
    if (!isFullscreen_) {
        wasMaximizedBeforeFs_ = IsWindowMaximized();
        if (wasMaximizedBeforeFs_) {
            RestoreWindow();
        }
        savedWindowPos_ = GetWindowPosition();
        savedWindowW_ = std::max(640, GetScreenWidth());
        savedWindowH_ = std::max(360, GetScreenHeight());

        const int monitor = GetCurrentMonitor();
        const Vector2 monPos = GetMonitorPosition(monitor);
        const int monW = GetMonitorWidth(monitor);
        const int monH = GetMonitorHeight(monitor);

        SetWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowPosition(static_cast<int>(monPos.x), static_cast<int>(monPos.y));
        SetWindowSize(monW, monH);
        isFullscreen_ = true;
    } else {
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(savedWindowW_, savedWindowH_);
        SetWindowPosition(static_cast<int>(savedWindowPos_.x), static_cast<int>(savedWindowPos_.y));
        if (wasMaximizedBeforeFs_) {
            MaximizeWindow();
        }
        isFullscreen_ = false;
    }
}

void App::ChangeState(GameState nextState) {
    if (state_ == GameState::EndClipboard && nextState != GameState::EndClipboard) {
        audio_.StopResultsMusic();
    }
    const bool wasMenuMusic = UsesMenuMusic(state_);
    const bool nextMenuMusic = UsesMenuMusic(nextState);
    if (wasMenuMusic && !nextMenuMusic) {
        audio_.StopMenuMusic();
    } else if (!wasMenuMusic && nextMenuMusic) {
        audio_.StartMenuMusic();
    }
    paused_ = false;
    settingsOpen_ = false;
    activeSettingsSlider_ = -1;
    state_ = nextState;
}

void App::StartSession() {
    nextSeed_ += 0x9e3779b9u;
    session_.SetInfiniteAmmo(infiniteAmmoPref_);
    session_.Start(selectedDrill_, SelectedGun(), nextSeed_);
    vfx_.Clear();
    instructor_.ResetForSession(playerName_, selectedDrill_, SelectedGun());
    triggerArmed_ = false;
    displayScore_ = 0.0f;
    paused_ = false;
    ChangeState(GameState::ShootingRange);
}

void App::CompleteSession() {
    if (state_ != GameState::ShootingRange || !session_.IsFinished()) return;
    history_.Append(session_.TotalPoints());
    SaveProgress();
    clipboardElapsed_ = 0.0f;
    lastTypedChars_ = 0;
    stampSoundPlayed_ = false;
    ChangeState(GameState::EndClipboard);
    audio_.StartResultsMusic();
}

void App::UpdateMainMenu(const Input& input) {
    if (input.fullscreenKey) {
        ToggleFullscreenMode();
        audio_.Play(SoundId::UiClick);
        return;
    }

    if (settingsOpen_) {
        if (!input.held && activeSettingsSlider_ >= 0) {
            activeSettingsSlider_ = -1;
            SaveProgress();
        }

        if (input.escape || Clicked(input, SettingsCloseXRect()) || Clicked(input, SettingsDoneRect())) {
            settingsOpen_ = false;
            activeSettingsSlider_ = -1;
            audio_.Play(SoundId::UiClick);
            SaveProgress();
            return;
        }
        if (input.clicked && !CheckCollisionPointRec(input.mouse, SettingsModalRect())) {
            settingsOpen_ = false;
            activeSettingsSlider_ = -1;
            audio_.Play(SoundId::UiClick);
            SaveProgress();
            return;
        }

        auto applySlider = [this](int row, float value) {
            const float clamped = std::clamp(value, 0.0f, 1.0f);
            if (row == 0) audio_.SetMasterVolumeLevel(clamped);
            else if (row == 1) {
                audio_.SetMusicVolumeLevel(clamped);
                if (clamped > 0.01f && audio_.IsMusicMuted()) audio_.ToggleMusicMute();
            } else if (row == 2) {
                audio_.SetSfxVolumeLevel(clamped);
                if (clamped > 0.01f && !audio_.IsSfxEnabled()) audio_.ToggleSfx();
            }
        };
        auto readSlider = [this](int row) -> float {
            if (row == 0) return audio_.MasterVolume();
            if (row == 1) return audio_.MusicVolume();
            return audio_.SfxVolume();
        };

        for (int row = 0; row < 3; ++row) {
            if (Clicked(input, SettingsSliderMinusRect(row))) {
                applySlider(row, readSlider(row) - 0.05f);
                audio_.Play(SoundId::UiClick);
                SaveProgress();
                return;
            }
            if (Clicked(input, SettingsSliderPlusRect(row))) {
                applySlider(row, readSlider(row) + 0.05f);
                audio_.Play(SoundId::UiClick);
                SaveProgress();
                return;
            }
            const Rectangle track = SettingsSliderTrackRect(row);
            const Rectangle hitZone{track.x - 6.0f, track.y - 8.0f, track.width + 12.0f, track.height + 16.0f};
            if (input.clicked && CheckCollisionPointRec(input.mouse, hitZone)) {
                activeSettingsSlider_ = row;
            }
        }
        if (activeSettingsSlider_ >= 0 && input.held) {
            const Rectangle track = SettingsSliderTrackRect(activeSettingsSlider_);
            const float ratio = std::clamp((input.mouse.x - track.x) / track.width, 0.0f, 1.0f);
            applySlider(activeSettingsSlider_, ratio);
            return;
        }

        if (Clicked(input, SettingsToggleRect(0))) {
            audio_.ToggleMusicMute();
            audio_.Play(SoundId::UiClick);
            SaveProgress();
            return;
        }
        if (Clicked(input, SettingsToggleRect(1))) {
            audio_.ToggleSfx();
            audio_.Play(SoundId::UiClick);
            SaveProgress();
            return;
        }
        if (Clicked(input, SettingsToggleRect(2))) {
            ToggleFullscreenMode();
            audio_.Play(SoundId::UiClick);
            return;
        }
        if (Clicked(input, SettingsToggleRect(3))) {
            infiniteAmmoPref_ = !infiniteAmmoPref_;
            audio_.Play(SoundId::UiClick);
            SaveProgress();
            return;
        }
        if (Clicked(input, SettingsResetRect())) {
            audio_.SetMasterVolumeLevel(1.0f);
            audio_.SetMusicVolumeLevel(0.65f);
            audio_.SetSfxVolumeLevel(1.0f);
            if (audio_.IsMusicMuted()) audio_.ToggleMusicMute();
            if (!audio_.IsSfxEnabled()) audio_.ToggleSfx();
            infiniteAmmoPref_ = false;
            audio_.Play(SoundId::UiClick);
            SaveProgress();
            return;
        }
        return;
    }

    if (Clicked(input, MainSettingsIconRect())) {
        settingsOpen_ = true;
        activeSettingsSlider_ = -1;
        audio_.Play(SoundId::UiClick);
        return;
    }
    if (input.mute) {
        audio_.ToggleMusicMute();
        audio_.Play(SoundId::UiClick);
        SaveProgress();
        return;
    }

    int activate = -1;
    if (input.down || input.tab) { menuFocus_ = (menuFocus_ + 1) % 4; audio_.Play(SoundId::UiHover); }
    if (input.up) { menuFocus_ = (menuFocus_ + 3) % 4; audio_.Play(SoundId::UiHover); }
    if (input.enter) activate = menuFocus_;
    for (int i = 0; i < 4; ++i) {
        if (Clicked(input, MainButtonRect(i))) activate = i;
    }
    if (activate >= 0) audio_.Play(SoundId::UiClick);
    switch (activate) {
        case 0:
            isFreePractice_ = false;
            selectedDrill_ = DrillMode::Evaluation;
            termsChecked_.fill(false);
            playerName_.clear();
            termsFocus_ = kTermsFocusName;
            ChangeState(GameState::TermsAndName);
            break;
        case 1: ChangeState(GameState::HowToPlay); break;
        case 2:
            isFreePractice_ = true;
            selectedDrill_ = DrillMode::FreePractice;
            ChangeState(GameState::GunVault);
            break;
        case 3: exitProgram_ = true; break;
        default: break;
    }
}

void App::UpdateTerms(const Input& input) {
    if (input.escape) { audio_.Play(SoundId::UiClick); ChangeState(GameState::MainMenu); return; }
    if (Clicked(input, TermsMusicToggleRect()) || (termsFocus_ != kTermsFocusName && input.mute)) {
        audio_.ToggleMusicMute();
        audio_.Play(SoundId::UiClick);
        SaveProgress();
        return;
    }
    if (Clicked(input, TermsSfxToggleRect())) {
        audio_.ToggleSfx();
        audio_.Play(SoundId::UiClick);
        SaveProgress();
        return;
    }
    if (input.tab) { termsFocus_ = (termsFocus_ + 1) % kTermsFocusCount; audio_.Play(SoundId::UiHover); }
    for (int i = 0; i < static_cast<int>(kTermCount); ++i) {
        if (Clicked(input, TermsRowRect(i))) {
            termsChecked_[static_cast<std::size_t>(i)] = !termsChecked_[static_cast<std::size_t>(i)];
            termsFocus_ = i;
            audio_.Play(SoundId::UiClick);
        }
    }
    if (Clicked(input, TermsSelectAllRect())) {
        const bool selectAll = !AllTermsChecked(termsChecked_);
        termsChecked_.fill(selectAll);
        termsFocus_ = (selectAll && !HasPlayerName(playerName_)) ? kTermsFocusName : kTermsFocusSelectAll;
        audio_.Play(SoundId::UiClick);
        return;
    }
    if (Clicked(input, NameInputRect())) termsFocus_ = kTermsFocusName;
    if (termsFocus_ < static_cast<int>(kTermCount) && input.space) {
        termsChecked_[static_cast<std::size_t>(termsFocus_)] = !termsChecked_[static_cast<std::size_t>(termsFocus_)];
        audio_.Play(SoundId::UiClick);
    }
    if (termsFocus_ == kTermsFocusSelectAll &&
        (input.space || (input.enter && !AllTermsChecked(termsChecked_)))) {
        const bool selectAll = !AllTermsChecked(termsChecked_);
        termsChecked_.fill(selectAll);
        audio_.Play(SoundId::UiClick);
        return;
    }
    if (termsFocus_ == kTermsFocusName) {
        for (int c : input.characters) {
            if (c >= 32 && c <= 125 && playerName_.size() < kNameMaxLength) {
                playerName_.push_back(static_cast<char>(c));
            }
        }
        if (input.backspace && !playerName_.empty()) playerName_.pop_back();
    }
    if (AllTermsChecked(termsChecked_) && HasPlayerName(playerName_) &&
        (Clicked(input, ProceedButtonRect()) || input.enter)) {
        playerName_ = TrimWhitespace(playerName_);
        audio_.Play(SoundId::UiClick);
        ChangeState(GameState::GunVault);
    }
}

void App::UpdateVault(const Input& input) {
    if (input.escape) { audio_.Play(SoundId::UiClick); ChangeState(GameState::MainMenu); return; }

    if (input.mute || Clicked(input, VaultMusicToggleRect())) {
        audio_.ToggleMusicMute();
        audio_.Play(SoundId::UiClick);
        SaveProgress();
        return;
    }
    if (Clicked(input, VaultSfxToggleRect())) {
        audio_.ToggleSfx();
        audio_.Play(SoundId::UiClick);
        SaveProgress();
        return;
    }

    constexpr DrillMode modes[4] = {
        DrillMode::Evaluation, DrillMode::RapidDrill,
        DrillMode::PrecisionGauntlet, DrillMode::FreePractice
    };
    for (int i = 0; i < 4; ++i) {
        if (Clicked(input, VaultModePillRect(i))) {
            selectedDrill_ = modes[i];
            isFreePractice_ = (selectedDrill_ == DrillMode::FreePractice);
            audio_.Play(SoundId::UiClick);
            return;
        }
    }
    if (Clicked(input, VaultInfiniteAmmoRect())) {
        infiniteAmmoPref_ = !infiniteAmmoPref_;
        audio_.Play(SoundId::UiClick);
        return;
    }

    if (input.right) { selectedGunIndex_ = (selectedGunIndex_ + 1) % static_cast<int>(kGunCount); audio_.Play(SoundId::UiHover); }
    if (input.left)  { selectedGunIndex_ = (selectedGunIndex_ + static_cast<int>(kGunCount) - 1) % static_cast<int>(kGunCount); audio_.Play(SoundId::UiHover); }
    if (input.up || input.down) { selectedGunIndex_ = (selectedGunIndex_ + 3) % static_cast<int>(kGunCount); audio_.Play(SoundId::UiHover); }
    if (input.numberKey >= 0 && input.numberKey < static_cast<int>(kGunCount)) {
        selectedGunIndex_ = input.numberKey;
        audio_.Play(SoundId::UiHover);
    }

    for (int i = 0; i < static_cast<int>(kGunCount); ++i) {
        if (Clicked(input, VaultCardRect(i))) {
            audio_.Play(SoundId::UiClick);
            if (selectedGunIndex_ == i) StartSession();
            else selectedGunIndex_ = i;
            return;
        }
    }
    if (input.enter) { audio_.Play(SoundId::UiClick); StartSession(); }
}

void App::UpdateRange(const Input& input, float dt) {
    if (input.escape || input.pause) {
        paused_ = !paused_;
        audio_.Play(SoundId::UiClick);
        return;
    }
    if (paused_) {
        if (Clicked(input, PauseButtonRect(0))) { paused_ = false; audio_.Play(SoundId::UiClick); }
        else if (Clicked(input, PauseButtonRect(1))) { audio_.Play(SoundId::UiClick); StartSession(); }
        else if (Clicked(input, PauseButtonRect(2))) { audio_.ToggleSfx(); audio_.Play(SoundId::UiClick); }
        else if (Clicked(input, PauseButtonRect(3))) {
            audio_.Play(SoundId::UiClick);
            session_.Abort();
            vfx_.Clear();
            ChangeState(GameState::MainMenu);
        }
        return;
    }

    const std::string& activeName = playerName_;

    if (isFreePractice_ && input.numberKey >= 0 && input.numberKey < static_cast<int>(kGunCount)) {
        selectedGunIndex_ = input.numberKey;
        session_.SwitchWeapon(SelectedGun());
        audio_.Play(SoundId::ReloadFinish);
        instructor_.OnWeaponSwitched(SelectedGun(), activeName);
    }

    if (input.retry || input.rightClicked) {
        if (session_.StartReload(SelectedGun())) {
            audio_.Play(SoundId::ReloadStart);
            instructor_.OnReloadStarted(session_, activeName);
        }
    }

    if (isFreePractice_ && input.enter) {
        session_.FinishPractice();
    } else {
        const UpdateEvents ev = session_.Update(dt, SelectedGun());
        if (ev.reloadCompleted) {
            audio_.Play(SoundId::ReloadFinish);
            instructor_.OnReloadCompleted(activeName);
        }
        if (ev.countdownTickSecond > 0) audio_.Play(SoundId::CountdownTick);
    }

    if (session_.IsFinished()) {
        CompleteSession();
        return;
    }

    if (!input.held) triggerArmed_ = true;
    if (triggerArmed_) {
        const Gun& gun = SelectedGun();
        const TriggerOutcome out = session_.Trigger(gun, input.mouse.x, input.mouse.y, input.clicked, input.held);
        if (out.dryFired) {
            audio_.Play(SoundId::DryFire);
            if (out.reloadStarted) {
                audio_.Play(SoundId::ReloadStart);
                instructor_.OnReloadStarted(session_, activeName);
            } else {
                instructor_.OnDryFire();
            }
        } else if (out.fired) {
            audio_.PlayWeaponFire(selectedGunIndex_);
            vfx_.AddShake(gun.shakeIntensity);
            vfx_.TriggerWeaponKick(0.55f + gun.recoilPerShot, selectedGunIndex_ == 3);
            vfx_.SpawnMuzzleSmoke({985.0f, 608.0f});
            if (out.reloadStarted) {
                audio_.Play(SoundId::ReloadStart);
                instructor_.OnReloadStarted(session_, activeName);
            }

            if (out.hitsInShot > 0) {
                const bool goldHighlight = out.hitBonus || out.hitHeadshot;
                vfx_.TriggerHitmarker(out.hitBullseye || out.hitHeadshot, goldHighlight);
                vfx_.SpawnHitBurst({out.hitCenterX, out.hitCenterY}, out.hitBullseye || out.hitHeadshot, goldHighlight);
                if (out.hitBonus || out.hitHeadshot) audio_.Play(SoundId::HitBonus);
                else if (out.hitBullseye) audio_.Play(SoundId::HitBullseye);
                else audio_.Play(SoundId::HitPaper);

                std::string tag;
                if (out.hitHeadshot && out.hitBonus) tag = "HEADSHOT x3!";
                else if (out.hitHeadshot) tag = "HEADSHOT! x2";
                else if (out.hitBonus) tag = "BONUS x3";
                else if (out.hitBullseye) tag = "BULLSEYE!";

                vfx_.SpawnPopup({out.hitCenterX, out.hitCenterY - 22.0f},
                                "+" + std::to_string(out.pointsEarned), tag,
                                goldHighlight ? colors::kGold : colors::kGreen,
                                goldHighlight || out.hitBullseye ? 26.0f : 22.0f);
                if (out.streakMilestone) {
                    audio_.Play(SoundId::StreakUp);
                    vfx_.SpawnPopup({640.0f, 128.0f},
                                    std::to_string(session_.CurrentStreak()) + " HIT STREAK!",
                                    "+" + std::to_string(out.streakBonusAwarded) + " BONUS",
                                    colors::kGold, 28.0f, 1.2f);
                }
            } else {
                audio_.Play(SoundId::MissThud);
                for (const ShotRecord& p : out.pellets) vfx_.SpawnMissDust({p.x, p.y});
            }

            instructor_.OnShotFired(out, session_, gun, activeName);
        }
    }

    instructor_.Update(dt, session_, SelectedGun(), activeName);
    if (instructor_.ConsumeCueSound()) {
        audio_.Play(SoundId::UiHover, 0.04f, 0.22f);
    }

    displayScore_ += (static_cast<float>(session_.TotalPoints()) - displayScore_) * std::min(1.0f, dt * 14.0f);
    vfx_.Update(dt);
}

void App::UpdateClipboard(const Input& input, float dt) {
    clipboardElapsed_ += dt;
    if (clipboardElapsed_ < 4.0f && (input.space || input.clicked)) {
        clipboardElapsed_ = 4.0f;
    }

    if (clipboardElapsed_ >= 2.0f && clipboardElapsed_ <= 3.3f) {
        const int typed = static_cast<int>(180.0f * std::clamp((clipboardElapsed_ - 2.0f) / 1.2f, 0.0f, 1.0f));
        if (typed / 5 > lastTypedChars_ / 5) audio_.Play(SoundId::TypewriterKey, 0.08f, 0.25f);
        lastTypedChars_ = typed;
    }
    if (!stampSoundPlayed_ && clipboardElapsed_ >= 3.6f) {
        stampSoundPlayed_ = true;
        audio_.Play(SoundId::StampThud, 0.02f);
    }

    const bool tabsVisible = clipboardElapsed_ >= 4.0f;
    if (input.mute || (tabsVisible && Clicked(input, ClipboardTabRect(3)))) {
        audio_.ToggleMusicMute();
        SaveProgress();
    }
    if (tabsVisible) {
        if (input.retry || Clicked(input, ClipboardTabRect(0))) { audio_.Play(SoundId::UiClick); StartSession(); }
        else if (input.next || Clicked(input, ClipboardTabRect(1))) { audio_.Play(SoundId::UiClick); ChangeState(GameState::GunVault); }
        else if (input.escape || Clicked(input, ClipboardTabRect(2))) { audio_.Play(SoundId::UiClick); ChangeState(GameState::EndingScreen); }
    }
}

void App::Update(const Input& input, float dt) {
    if (!std::isfinite(dt) || dt < 0.0f) dt = 0.0f;
    elapsed_ += dt;
    mouse_ = input.mouse;
    const bool typingName = (state_ == GameState::TermsAndName && termsFocus_ == kTermsFocusName);
    if (input.toggleSfx && !typingName) { audio_.ToggleSfx(); SaveProgress(); }

    switch (state_) {
        case GameState::MainMenu: UpdateMainMenu(input); break;
        case GameState::HowToPlay:
            if (input.mute) { audio_.ToggleMusicMute(); SaveProgress(); }
            if (input.escape || input.enter || Clicked(input, {1020.0f, 635.0f, 155.0f, 45.0f})) {
                audio_.Play(SoundId::UiClick);
                ChangeState(GameState::MainMenu);
            }
            break;
        case GameState::TermsAndName: UpdateTerms(input); break;
        case GameState::GunVault: UpdateVault(input); break;
        case GameState::ShootingRange: UpdateRange(input, dt); break;
        case GameState::EndClipboard: UpdateClipboard(input, dt); break;
        case GameState::EndingScreen:
            if (Clicked(input, EndingButtonRect(0)) || input.enter) { audio_.Play(SoundId::UiClick); ChangeState(GameState::MainMenu); }
            else if (Clicked(input, EndingButtonRect(1))) exitProgram_ = true;
            break;
    }
    if (state_ == GameState::MainMenu && hasMenuVideoTex_) {
        if (menuVideo_.Update(dt) && menuVideo_.FrameRgba() != nullptr) {
            UpdateTexture(menuVideoTex_, menuVideo_.FrameRgba());
        }
    }
    if (UsesMenuMusic(state_) || state_ == GameState::EndClipboard) {
        audio_.UpdateMusic();
    }
}

Camera2D App::MakeCamera(Vector2 shakeOffset) const noexcept {
    const float scale = viewport_.width > 0.0f
        ? viewport_.width / static_cast<float>(kScreenWidth)
        : 1.0f;
    Camera2D cam{};
    cam.offset = {viewport_.x + shakeOffset.x * scale, viewport_.y + shakeOffset.y * scale};
    cam.target = {0.0f, 0.0f};
    cam.rotation = 0.0f;
    cam.zoom = scale;
    return cam;
}

void App::BeginViewportScissor() const noexcept {
    BeginScissorMode(static_cast<int>(std::floor(viewport_.x)),
                     static_cast<int>(std::floor(viewport_.y)),
                     static_cast<int>(std::ceil(viewport_.width)),
                     static_cast<int>(std::ceil(viewport_.height)));
}

void App::BeginLogicalScissor(float x, float y, float width, float height) const noexcept {
    const float scale = viewport_.width > 0.0f
        ? viewport_.width / static_cast<float>(kScreenWidth)
        : 1.0f;
    BeginScissorMode(static_cast<int>(std::floor(viewport_.x + x * scale)),
                     static_cast<int>(std::floor(viewport_.y + y * scale)),
                     static_cast<int>(std::ceil(width * scale)),
                     static_cast<int>(std::ceil(height * scale)));
}

void App::Draw(Rectangle viewport) {
    if (viewport.width < 1.0f || viewport.height < 1.0f) return;
    viewport_ = viewport;

    BeginViewportScissor();
    BeginMode2D(MakeCamera());

    switch (state_) {
        case GameState::MainMenu: DrawMainMenu(*this); break;
        case GameState::HowToPlay: DrawHowToPlay(*this); break;
        case GameState::TermsAndName: DrawTermsAndName(*this); break;
        case GameState::GunVault: DrawGunVault(*this); break;
        case GameState::ShootingRange: DrawShootingRange(*this); break;
        case GameState::EndClipboard: DrawEndClipboard(*this); break;
        case GameState::EndingScreen: DrawEndingScreen(*this); break;
    }

    const bool inRange = (state_ == GameState::ShootingRange && !paused_);
    bool onTarget = false;
    if (inRange) {
        for (const Target& t : session_.Targets()) {
            if (t.active && !t.isHit && IsInsideTargetHitbox(t, mouse_.x, mouse_.y)) {
                onTarget = true;
                break;
            }
        }
    }
    UiCrosshair(mouse_,
                inRange ? vfx_.MuzzleFlash() : 0.0f,
                inRange ? session_.CurrentSpreadPx(SelectedGun()) : 0.0f,
                inRange ? vfx_.HitmarkerAlpha() : 0.0f,
                vfx_.HitmarkerIsGold(),
                inRange ? session_.ReloadProgress() : 0.0f,
                onTarget);

    EndMode2D();
    EndScissorMode();
}

}  // namespace sr
