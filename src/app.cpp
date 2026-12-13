#include "app.hpp"
#include "ui.hpp"

#include <cmath>
#include <ctime>

namespace sr {

namespace {

bool UsesMenuMusic(GameState s) {
    return s == STATE_MAIN_MENU || s == STATE_HOW_TO_PLAY || s == STATE_TERMS_AND_NAME || s == STATE_GUN_VAULT;
}

bool Clicked(const Input& in, Rectangle r) {
    return in.clicked && CheckCollisionPointRec(in.mouse, r);
}

Font LoadUiFont(const std::string& filename, bool& owned) {
    std::string path;
    owned = false;
    if (!App::FindAsset(filename, path)) return GetFontDefault();
    int fileSize = 0;
    unsigned char* data = LoadFileData(path.c_str(), &fileSize);
    if (!data || fileSize <= 0) return GetFontDefault();

    const int kBase = 96, kAscii = 95, kGlyphs = kAscii + 1, kPad = 8;
    int codepoints[kGlyphs];
    for (int i = 0; i < kAscii; ++i) codepoints[i] = 32 + i;
    codepoints[kAscii] = 0x00A9;

    Font f = {};
    f.baseSize = kBase; f.glyphCount = kGlyphs; f.glyphPadding = kPad;
    f.glyphs = LoadFontData(data, fileSize, kBase, codepoints, kGlyphs, FONT_DEFAULT);
    UnloadFileData(data);
    if (!f.glyphs) return GetFontDefault();

    Image atlas = GenImageFontAtlas(f.glyphs, &f.recs, kGlyphs, kBase, kPad, 0);
    f.texture = LoadTextureFromImage(atlas);
    UnloadImage(atlas);
    if (f.texture.id != 0) {
        GenTextureMipmaps(&f.texture);
        SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
        owned = true;
        return f;
    }
    UnloadFont(f);
    return GetFontDefault();
}

}  // namespace

bool App::FindAsset(const std::string& rel, std::string& outPath) {
    const char* rawDir = GetApplicationDirectory();
    std::string dir = rawDir ? rawDir : "";
    std::string candidates[3] = {dir + "assets/" + rel, "assets/" + rel, dir + "../assets/" + rel};
    for (int i = 0; i < 3; ++i) {
        if (FileExists(candidates[i].c_str())) { outPath = candidates[i]; return true; }
    }
    outPath.clear();
    return false;
}

void App::Init(bool noAudio, const std::string& musicOverride) {
    Shutdown();
    state_ = STATE_MAIN_MENU;
    playerName_.clear();
    termsFocus_ = kTermsFocusName;
    nextSeed_ = static_cast<unsigned int>(std::time(nullptr));
    font_ = LoadUiFont("fonts/BarlowSemiCondensed-Regular.ttf", ownsFont_);
    bold_ = LoadUiFont("fonts/BarlowSemiCondensed-SemiBold.ttf", ownsBold_);

    static const char* const kTexPaths[TEX_COUNT] = {
        "instructor_aneeq.png", "instructor_avatar.png", "club_logo.png", "aneeq_logo.png",
        "unit_badge.png", "force_badge.png", "stamp_passed.png", "stamp_try_again.png",
        "settings_icon.png", "gun_vault_bg.png", "target_sprite.png",
        "guns/p9_sidearm.png", "guns/smg9.png", "guns/ar7_carbine.png",
        "guns/sg12_scatter.png", "guns/mk2_dmr.png", "guns/jf40_revolver.png"
    };
    for (int i = 0; i < TEX_COUNT; ++i) {
        std::string fullPath;
        if (FindAsset(kTexPaths[i], fullPath)) {
            Texture2D tex = LoadTexture(fullPath.c_str());
            if (tex.id != 0) {
                GenTextureMipmaps(&tex);
                SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
                textures_[i] = tex;
                hasTex_[i] = true;
            }
        }
    }

    std::string videoPath;
    if (FindAsset("menu_bg.mp4", videoPath) && menuVideo_.Open(videoPath) && menuVideo_.FrameRgba()) {
        Image img = {const_cast<unsigned char*>(menuVideo_.FrameRgba()), menuVideo_.Width(),
                     menuVideo_.Height(), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        Texture2D tex = LoadTextureFromImage(img);
        if (tex.id != 0) { SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR); menuVideoTex_ = tex; hasMenuVideoTex_ = true; }
    }

    bool savedMuted = false, savedSfx = true, savedInf = false;
    float savedMaster = 1.0f, savedMusic = 0.65f, savedSfxVol = 1.0f;
    std::string ignoredName;
    history_.LoadFromFile(savePath_, ignoredName, savedMuted, savedSfx, &savedMaster, &savedMusic, &savedSfxVol, &savedInf);
    infiniteAmmoPref_ = savedInf;

    std::string musicPath = musicOverride, menuMusicPath;
    if (musicPath.empty()) FindAsset("gta6_theme.mp3", musicPath);
    FindAsset("menu_theme.mp3", menuMusicPath);
    audio_.Init(noAudio, musicPath, menuMusicPath, savedMuted, savedSfx);
    audio_.SetMasterVolumeLevel(savedMaster);
    audio_.SetMusicVolumeLevel(savedMusic);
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
    for (int i = 0; i < TEX_COUNT; ++i) {
        if (hasTex_[i]) { UnloadTexture(textures_[i]); hasTex_[i] = false; textures_[i] = {}; }
    }
    if (hasMenuVideoTex_) { UnloadTexture(menuVideoTex_); hasMenuVideoTex_ = false; menuVideoTex_ = {}; }
    menuVideo_.Close();
    initialized_ = false;
}

const Texture2D* App::GunTexture(int idx) const {
    if (idx < 0 || idx >= kGunCount) return nullptr;
    TextureId id = static_cast<TextureId>(TEX_GUN_0 + idx);
    return hasTex_[id] ? &textures_[id] : nullptr;
}

void App::SaveProgress() const {
    history_.SaveToFile(savePath_, "", audio_.IsMusicMuted(), audio_.IsSfxEnabled(),
                        audio_.MasterVolume(), audio_.MusicVolume(), audio_.SfxVolume(), infiniteAmmoPref_);
}

void App::ApplySettingsSlider(int row, float value) {
    float v = ClampFloat(value, 0.0f, 1.0f);
    if (row == 0) audio_.SetMasterVolumeLevel(v);
    else if (row == 1) { audio_.SetMusicVolumeLevel(v); if (v > 0.01f && audio_.IsMusicMuted()) audio_.ToggleMusicMute(); }
    else if (row == 2) { audio_.SetSfxVolumeLevel(v); if (v > 0.01f && !audio_.IsSfxEnabled()) audio_.ToggleSfx(); }
}

float App::ReadSettingsSlider(int row) const {
    return (row == 0) ? audio_.MasterVolume() : ((row == 1) ? audio_.MusicVolume() : audio_.SfxVolume());
}

Input App::PollInput(Rectangle vp) const {
    Input in;
    Vector2 raw = GetMousePosition();
    float sx = (vp.width > 0.0f) ? (kScreenWidth / vp.width) : 1.0f;
    float sy = (vp.height > 0.0f) ? (kScreenHeight / vp.height) : 1.0f;
    in.mouse = {ClampFloat((raw.x - vp.x) * sx, 0.0f, static_cast<float>(kScreenWidth)),
                ClampFloat((raw.y - vp.y) * sy, 0.0f, static_cast<float>(kScreenHeight))};
    in.clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    in.held = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    in.rightClicked = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    in.enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    in.escape = IsKeyPressed(KEY_ESCAPE);
    in.left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
    in.right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
    in.up = IsKeyPressed(KEY_UP);
    in.down = IsKeyPressed(KEY_DOWN);
    in.tab = IsKeyPressed(KEY_TAB);
    in.space = IsKeyPressed(KEY_SPACE);
    in.backspace = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);
    in.retry = IsKeyPressed(KEY_R);
    in.next = IsKeyPressed(KEY_N);
    in.mute = IsKeyPressed(KEY_M);
    in.toggleSfx = IsKeyPressed(KEY_V);
    in.pause = IsKeyPressed(KEY_P);
    in.toggleFullscreen = IsKeyPressed(KEY_F11) || ((IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) && IsKeyPressed(KEY_ENTER));
    in.fullscreenKey = IsKeyPressed(KEY_F);
    for (int k = 0; k < 6; ++k) if (IsKeyPressed(KEY_ONE + k)) in.numberKey = k;
    int cp = 0;
    while ((cp = GetCharPressed()) > 0 && in.characterCount < kMaxInputChars) in.characters[in.characterCount++] = cp;
    return in;
}

void App::ToggleFullscreenMode() {
    if (!isFullscreen_) {
        wasMaximizedBeforeFs_ = IsWindowMaximized();
        if (wasMaximizedBeforeFs_) RestoreWindow();
        savedWindowPos_ = GetWindowPosition();
        savedWindowW_ = ClampInt(GetScreenWidth(), 640, 16384);
        savedWindowH_ = ClampInt(GetScreenHeight(), 360, 16384);
        int mon = GetCurrentMonitor();
        Vector2 pos = GetMonitorPosition(mon);
        SetWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowPosition(static_cast<int>(pos.x), static_cast<int>(pos.y));
        SetWindowSize(GetMonitorWidth(mon), GetMonitorHeight(mon));
        isFullscreen_ = true;
    } else {
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(savedWindowW_, savedWindowH_);
        SetWindowPosition(static_cast<int>(savedWindowPos_.x), static_cast<int>(savedWindowPos_.y));
        if (wasMaximizedBeforeFs_) MaximizeWindow();
        isFullscreen_ = false;
    }
}

void App::ChangeState(GameState next) {
    if (state_ == STATE_END_CLIPBOARD && next != STATE_END_CLIPBOARD) audio_.StopResultsMusic();
    bool wasMenu = UsesMenuMusic(state_), nextMenu = UsesMenuMusic(next);
    if (wasMenu && !nextMenu) audio_.StopMenuMusic();
    else if (!wasMenu && nextMenu) audio_.StartMenuMusic();
    paused_ = settingsOpen_ = false;
    activeSettingsSlider_ = -1;
    state_ = next;
}

void App::StartSession() {
    nextSeed_ += 0x9e3779b9u;
    session_.SetInfiniteAmmo(infiniteAmmoPref_);
    session_.Start(selectedDrill_, SelectedGun(), nextSeed_);
    vfx_.Clear();
    instructor_.ResetForSession(playerName_, selectedDrill_, SelectedGun());
    triggerArmed_ = paused_ = false;
    displayScore_ = 0.0f;
    ChangeState(STATE_SHOOTING_RANGE);
}

void App::CompleteSession() {
    if (state_ != STATE_SHOOTING_RANGE || !session_.IsFinished()) return;
    history_.Append(session_.TotalPoints());
    if (!session_.IsFreePractice() && HasPlayerName(playerName_) && session_.TotalPoints() > 0) {
        history_.RecordLeaderboardScore(playerName_, session_.TotalPoints());
    }
    SaveProgress();
    clipboardElapsed_ = 0.0f; lastTypedChars_ = 0; stampSoundPlayed_ = false;
    ChangeState(STATE_END_CLIPBOARD);
    audio_.StartResultsMusic();
}

void App::UpdateMainMenu(const Input& in) {
    if (in.fullscreenKey) { ToggleFullscreenMode(); audio_.Play(SND_UI_CLICK); return; }

    if (settingsOpen_) {
        if (!in.held && activeSettingsSlider_ >= 0) { activeSettingsSlider_ = -1; SaveProgress(); }
        if (in.escape || Clicked(in, SettingsCloseXRect()) || Clicked(in, SettingsDoneRect()) ||
            (in.clicked && !CheckCollisionPointRec(in.mouse, SettingsModalRect()))) {
            settingsOpen_ = false; activeSettingsSlider_ = -1; audio_.Play(SND_UI_CLICK); SaveProgress();
            return;
        }
        for (int row = 0; row < 3; ++row) {
            if (Clicked(in, SettingsSliderMinusRect(row))) { ApplySettingsSlider(row, ReadSettingsSlider(row) - 0.05f); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
            if (Clicked(in, SettingsSliderPlusRect(row)))  { ApplySettingsSlider(row, ReadSettingsSlider(row) + 0.05f); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
            Rectangle tr = SettingsSliderTrackRect(row);
            if (in.clicked && CheckCollisionPointRec(in.mouse, {tr.x - 6, tr.y - 8, tr.width + 12, tr.height + 16})) activeSettingsSlider_ = row;
        }
        if (activeSettingsSlider_ >= 0 && in.held) {
            Rectangle tr = SettingsSliderTrackRect(activeSettingsSlider_);
            ApplySettingsSlider(activeSettingsSlider_, (in.mouse.x - tr.x) / tr.width);
            return;
        }
        if (Clicked(in, SettingsToggleRect(0))) { audio_.ToggleMusicMute(); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
        if (Clicked(in, SettingsToggleRect(1))) { audio_.ToggleSfx(); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
        if (Clicked(in, SettingsToggleRect(2))) { ToggleFullscreenMode(); audio_.Play(SND_UI_CLICK); return; }
        if (Clicked(in, SettingsToggleRect(3))) { infiniteAmmoPref_ = !infiniteAmmoPref_; audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
        if (Clicked(in, SettingsResetRect())) {
            audio_.SetMasterVolumeLevel(1.0f); audio_.SetMusicVolumeLevel(0.65f); audio_.SetSfxVolumeLevel(1.0f);
            if (audio_.IsMusicMuted()) audio_.ToggleMusicMute();
            if (!audio_.IsSfxEnabled()) audio_.ToggleSfx();
            infiniteAmmoPref_ = false; audio_.Play(SND_UI_CLICK); SaveProgress();
        }
        return;
    }

    if (Clicked(in, MainSettingsIconRect())) { settingsOpen_ = true; activeSettingsSlider_ = -1; audio_.Play(SND_UI_CLICK); return; }
    if (in.mute) { audio_.ToggleMusicMute(); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }

    int activate = -1;
    if (in.down || in.tab) { menuFocus_ = (menuFocus_ + 1) % 4; audio_.Play(SND_UI_HOVER); }
    if (in.up) { menuFocus_ = (menuFocus_ + 3) % 4; audio_.Play(SND_UI_HOVER); }
    if (in.enter) activate = menuFocus_;
    for (int i = 0; i < 4; ++i) if (Clicked(in, MainButtonRect(i))) activate = i;
    if (activate >= 0) audio_.Play(SND_UI_CLICK);
    if (activate == 0) {
        isFreePractice_ = false; selectedDrill_ = DRILL_EVALUATION;
        for (int i = 0; i < kTermCount; ++i) termsChecked_[i] = false;
        playerName_.clear(); termsFocus_ = kTermsFocusName; ChangeState(STATE_TERMS_AND_NAME);
    } else if (activate == 1) ChangeState(STATE_HOW_TO_PLAY);
    else if (activate == 2) { isFreePractice_ = true; selectedDrill_ = DRILL_FREE_PRACTICE; playerName_.clear(); ChangeState(STATE_GUN_VAULT); }
    else if (activate == 3) exitProgram_ = true;
}

void App::UpdateTerms(const Input& in) {
    if (in.escape) { audio_.Play(SND_UI_CLICK); ChangeState(STATE_MAIN_MENU); return; }
    if (Clicked(in, TermsMusicToggleRect()) || (termsFocus_ != kTermsFocusName && in.mute)) { audio_.ToggleMusicMute(); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
    if (Clicked(in, TermsSfxToggleRect())) { audio_.ToggleSfx(); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
    if (in.tab) { termsFocus_ = (termsFocus_ + 1) % kTermsFocusCount; audio_.Play(SND_UI_HOVER); }
    for (int i = 0; i < kTermCount; ++i) {
        if (Clicked(in, TermsRowRect(i))) { termsChecked_[i] = !termsChecked_[i]; termsFocus_ = i; audio_.Play(SND_UI_CLICK); }
    }
    bool toggleAll = Clicked(in, TermsSelectAllRect()) ||
                     (termsFocus_ == kTermsFocusSelectAll && (in.space || (in.enter && !AllTermsChecked(termsChecked_))));
    if (toggleAll) {
        bool v = !AllTermsChecked(termsChecked_);
        for (int i = 0; i < kTermCount; ++i) termsChecked_[i] = v;
        termsFocus_ = (v && !HasPlayerName(playerName_)) ? kTermsFocusName : kTermsFocusSelectAll;
        audio_.Play(SND_UI_CLICK);
        return;
    }
    if (Clicked(in, NameInputRect())) termsFocus_ = kTermsFocusName;
    if (termsFocus_ < kTermCount && in.space) { termsChecked_[termsFocus_] = !termsChecked_[termsFocus_]; audio_.Play(SND_UI_CLICK); }
    if (termsFocus_ == kTermsFocusName) {
        for (int i = 0; i < in.characterCount; ++i) {
            int c = in.characters[i];
            if (c >= 32 && c <= 125 && static_cast<int>(playerName_.size()) < kNameMaxLength) playerName_.push_back(static_cast<char>(c));
        }
        if (in.backspace && !playerName_.empty()) playerName_.pop_back();
    }
    if (AllTermsChecked(termsChecked_) && HasPlayerName(playerName_) && (Clicked(in, ProceedButtonRect()) || in.enter)) {
        playerName_ = TrimWhitespace(playerName_);
        isFreePractice_ = false;
        if (selectedDrill_ == DRILL_FREE_PRACTICE) selectedDrill_ = DRILL_EVALUATION;
        audio_.Play(SND_UI_CLICK);
        ChangeState(STATE_GUN_VAULT);
    }
}

void App::UpdateVault(const Input& in) {
    if (in.escape) { audio_.Play(SND_UI_CLICK); ChangeState(STATE_MAIN_MENU); return; }
    if (in.mute || Clicked(in, VaultMusicToggleRect())) { audio_.ToggleMusicMute(); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }
    if (Clicked(in, VaultSfxToggleRect())) { audio_.ToggleSfx(); audio_.Play(SND_UI_CLICK); SaveProgress(); return; }

    if (!isFreePractice_) {
        const DrillMode evalModes[3] = {DRILL_EVALUATION, DRILL_RAPID, DRILL_PRECISION};
        for (int i = 0; i < 3; ++i) {
            if (Clicked(in, VaultModePillRect(i))) { selectedDrill_ = evalModes[i]; audio_.Play(SND_UI_CLICK); return; }
        }
    }
    if (Clicked(in, VaultInfiniteAmmoRect())) { infiniteAmmoPref_ = !infiniteAmmoPref_; audio_.Play(SND_UI_CLICK); return; }
    if (in.right) { selectedGunIndex_ = (selectedGunIndex_ + 1) % kGunCount; audio_.Play(SND_UI_HOVER); }
    if (in.left)  { selectedGunIndex_ = (selectedGunIndex_ + kGunCount - 1) % kGunCount; audio_.Play(SND_UI_HOVER); }
    if (in.up || in.down) { selectedGunIndex_ = (selectedGunIndex_ + 3) % kGunCount; audio_.Play(SND_UI_HOVER); }
    if (in.numberKey >= 0 && in.numberKey < kGunCount) { selectedGunIndex_ = in.numberKey; audio_.Play(SND_UI_HOVER); }

    for (int i = 0; i < kGunCount; ++i) {
        if (Clicked(in, VaultCardRect(i))) {
            audio_.Play(SND_UI_CLICK);
            if (selectedGunIndex_ == i) StartSession(); else selectedGunIndex_ = i;
            return;
        }
    }
    if (in.enter) { audio_.Play(SND_UI_CLICK); StartSession(); }
}

void App::UpdateRange(const Input& in, float dt) {
    if (in.escape || in.pause) { paused_ = !paused_; audio_.Play(SND_UI_CLICK); return; }
    if (paused_) {
        if (Clicked(in, PauseButtonRect(0))) { paused_ = false; audio_.Play(SND_UI_CLICK); }
        else if (Clicked(in, PauseButtonRect(1))) { audio_.Play(SND_UI_CLICK); StartSession(); }
        else if (Clicked(in, PauseButtonRect(2))) { audio_.ToggleSfx(); audio_.Play(SND_UI_CLICK); }
        else if (Clicked(in, PauseButtonRect(3))) { audio_.Play(SND_UI_CLICK); session_.Abort(); vfx_.Clear(); ChangeState(STATE_MAIN_MENU); }
        return;
    }

    if (isFreePractice_ && in.numberKey >= 0 && in.numberKey < kGunCount) {
        selectedGunIndex_ = in.numberKey;
        session_.SwitchWeapon(SelectedGun());
        audio_.Play(SND_RELOAD_FINISH);
        instructor_.OnWeaponSwitched(SelectedGun(), playerName_);
    }
    if ((in.retry || in.rightClicked) && session_.StartReload(SelectedGun())) {
        audio_.Play(SND_RELOAD_START);
        instructor_.OnReloadStarted(session_, playerName_);
    }
    if (isFreePractice_ && in.enter) {
        session_.FinishPractice();
    } else {
        UpdateEvents ev = session_.Update(dt, SelectedGun());
        if (ev.reloadCompleted) { audio_.Play(SND_RELOAD_FINISH); instructor_.OnReloadCompleted(playerName_); }
        if (ev.countdownTickSecond > 0) audio_.Play(SND_COUNTDOWN_TICK);
    }
    if (session_.IsFinished()) { CompleteSession(); return; }

    if (!in.held) triggerArmed_ = true;
    if (triggerArmed_) {
        const Gun& gun = SelectedGun();
        TriggerOutcome out = session_.Trigger(gun, in.mouse.x, in.mouse.y, in.clicked, in.held);
        if (out.dryFired) {
            audio_.Play(SND_DRY_FIRE);
            if (out.reloadStarted) { audio_.Play(SND_RELOAD_START); instructor_.OnReloadStarted(session_, playerName_); }
            else instructor_.OnDryFire();
        } else if (out.fired) {
            audio_.PlayWeaponFire(selectedGunIndex_);
            vfx_.AddShake(gun.shakeIntensity);
            vfx_.TriggerWeaponKick(0.55f + gun.recoilPerShot, selectedGunIndex_ == 3);
            vfx_.SpawnMuzzleSmoke({985.0f, 608.0f});
            if (out.reloadStarted) { audio_.Play(SND_RELOAD_START); instructor_.OnReloadStarted(session_, playerName_); }

            if (out.hitsInShot > 0) {
                bool gold = out.hitBonus || out.hitHeadshot;
                vfx_.TriggerHitmarker(out.hitBullseye || out.hitHeadshot, gold);
                vfx_.SpawnHitBurst({out.hitCenterX, out.hitCenterY}, out.hitBullseye || out.hitHeadshot, gold);
                audio_.Play(gold ? SND_HIT_BONUS : (out.hitBullseye ? SND_HIT_BULLSEYE : SND_HIT_PAPER));
                std::string tag = (out.hitHeadshot && out.hitBonus) ? "HEADSHOT x3!"
                    : (out.hitHeadshot ? "HEADSHOT! x2" : (out.hitBonus ? "BONUS x3" : (out.hitBullseye ? "BULLSEYE!" : "")));
                vfx_.SpawnPopup({out.hitCenterX, out.hitCenterY - 22.0f}, "+" + std::to_string(out.pointsEarned),
                                tag, gold ? colors::kGold : colors::kGreen, (gold || out.hitBullseye) ? 26.0f : 22.0f);
                if (out.streakMilestone) {
                    audio_.Play(SND_STREAK_UP);
                    vfx_.SpawnPopup({640.0f, 128.0f}, std::to_string(session_.CurrentStreak()) + " HIT STREAK!",
                                    "+" + std::to_string(out.streakBonusAwarded) + " BONUS", colors::kGold, 28.0f, 1.2f);
                }
            } else {
                audio_.Play(SND_MISS_THUD);
                for (int i = 0; i < out.pelletCount; ++i) vfx_.SpawnMissDust({out.pellets[i].x, out.pellets[i].y});
            }
            instructor_.OnShotFired(out, session_, gun, playerName_);
        }
    }

    instructor_.Update(dt, session_, SelectedGun(), playerName_);
    if (instructor_.ConsumeCueSound()) audio_.Play(SND_UI_HOVER, 0.04f, 0.22f);
    displayScore_ += (static_cast<float>(session_.TotalPoints()) - displayScore_) * ClampFloat(dt * 14.0f, 0.0f, 1.0f);
    vfx_.Update(dt);
}

void App::UpdateClipboard(const Input& in, float dt) {
    clipboardElapsed_ += dt;
    if (clipboardElapsed_ < 4.0f && (in.space || in.clicked)) clipboardElapsed_ = 4.0f;
    if (clipboardElapsed_ >= 2.0f && clipboardElapsed_ <= 3.3f) {
        int typed = static_cast<int>(180.0f * ClampFloat((clipboardElapsed_ - 2.0f) / 1.2f, 0.0f, 1.0f));
        if (typed / 5 > lastTypedChars_ / 5) audio_.Play(SND_TYPEWRITER_KEY, 0.08f, 0.25f);
        lastTypedChars_ = typed;
    }
    if (!stampSoundPlayed_ && clipboardElapsed_ >= 3.6f) { stampSoundPlayed_ = true; audio_.Play(SND_STAMP_THUD, 0.02f); }
    bool tabs = clipboardElapsed_ >= 4.0f;
    if (in.mute || (tabs && Clicked(in, ClipboardTabRect(3)))) { audio_.ToggleMusicMute(); SaveProgress(); }
    if (tabs) {
        if (in.retry || Clicked(in, ClipboardTabRect(0))) { audio_.Play(SND_UI_CLICK); StartSession(); }
        else if (in.next || Clicked(in, ClipboardTabRect(1))) { audio_.Play(SND_UI_CLICK); ChangeState(STATE_GUN_VAULT); }
        else if (in.escape || Clicked(in, ClipboardTabRect(2))) { audio_.Play(SND_UI_CLICK); ChangeState(STATE_ENDING_SCREEN); }
    }
}

void App::Update(const Input& in, float dt) {
    if (!std::isfinite(dt) || dt < 0.0f) dt = 0.0f;
    elapsed_ += dt;
    mouse_ = in.mouse;
    if (in.toggleSfx && !(state_ == STATE_TERMS_AND_NAME && termsFocus_ == kTermsFocusName)) { audio_.ToggleSfx(); SaveProgress(); }

    switch (state_) {
        case STATE_MAIN_MENU: UpdateMainMenu(in); break;
        case STATE_HOW_TO_PLAY:
            if (in.mute) { audio_.ToggleMusicMute(); SaveProgress(); }
            if (in.escape || in.enter || Clicked(in, {1020.0f, 635.0f, 155.0f, 45.0f})) { audio_.Play(SND_UI_CLICK); ChangeState(STATE_MAIN_MENU); }
            break;
        case STATE_TERMS_AND_NAME: UpdateTerms(in); break;
        case STATE_GUN_VAULT: UpdateVault(in); break;
        case STATE_SHOOTING_RANGE: UpdateRange(in, dt); break;
        case STATE_END_CLIPBOARD: UpdateClipboard(in, dt); break;
        case STATE_ENDING_SCREEN:
            if (Clicked(in, EndingButtonRect(0)) || in.enter) { audio_.Play(SND_UI_CLICK); ChangeState(STATE_MAIN_MENU); }
            else if (Clicked(in, EndingButtonRect(1))) exitProgram_ = true;
            break;
    }
    if (UsesMenuMusic(state_) || state_ == STATE_END_CLIPBOARD) audio_.UpdateMusic();
    if (state_ == STATE_MAIN_MENU && hasMenuVideoTex_ && menuVideo_.Update(dt) && menuVideo_.FrameRgba()) {
        UpdateTexture(menuVideoTex_, menuVideo_.FrameRgba());
        audio_.UpdateMusic();
    }
}

Camera2D App::MakeCamera(Vector2 shake) const {
    float s = (viewport_.width > 0.0f) ? (viewport_.width / kScreenWidth) : 1.0f;
    return {{viewport_.x + shake.x * s, viewport_.y + shake.y * s}, {0.0f, 0.0f}, 0.0f, s};
}

void App::BeginViewportScissor() const {
    BeginScissorMode(static_cast<int>(std::floor(viewport_.x)), static_cast<int>(std::floor(viewport_.y)),
                     static_cast<int>(std::ceil(viewport_.width)), static_cast<int>(std::ceil(viewport_.height)));
}

void App::BeginLogicalScissor(float x, float y, float w, float h) const {
    float s = (viewport_.width > 0.0f) ? (viewport_.width / kScreenWidth) : 1.0f;
    BeginScissorMode(static_cast<int>(std::floor(viewport_.x + x * s)), static_cast<int>(std::floor(viewport_.y + y * s)),
                     static_cast<int>(std::ceil(w * s)), static_cast<int>(std::ceil(h * s)));
}

void App::Draw(Rectangle viewport) {
    if (viewport.width < 1.0f || viewport.height < 1.0f) return;
    viewport_ = viewport;
    BeginViewportScissor();
    BeginMode2D(MakeCamera());

    switch (state_) {
        case STATE_MAIN_MENU: DrawMainMenu(*this); break;
        case STATE_HOW_TO_PLAY: DrawHowToPlay(*this); break;
        case STATE_TERMS_AND_NAME: DrawTermsAndName(*this); break;
        case STATE_GUN_VAULT: DrawGunVault(*this); break;
        case STATE_SHOOTING_RANGE: DrawShootingRange(*this); break;
        case STATE_END_CLIPBOARD: DrawEndClipboard(*this); break;
        case STATE_ENDING_SCREEN: DrawEndingScreen(*this); break;
    }

    bool inRange = (state_ == STATE_SHOOTING_RANGE && !paused_), onTarget = false;
    if (inRange) {
        const Target* targets = session_.Targets();
        for (int i = 0; i < kMaxTargets; ++i) {
            if (targets[i].active && !targets[i].isHit && IsInsideTargetHitbox(targets[i], mouse_.x, mouse_.y)) { onTarget = true; break; }
        }
    }
    UiCrosshair(mouse_, inRange ? vfx_.MuzzleFlash() : 0.0f, inRange ? session_.CurrentSpreadPx(SelectedGun()) : 0.0f,
                inRange ? vfx_.HitmarkerAlpha() : 0.0f, vfx_.HitmarkerIsGold(),
                inRange ? session_.ReloadProgress() : 0.0f, onTarget);
    EndMode2D();
    EndScissorMode();
}

}  // namespace sr
