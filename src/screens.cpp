#include "ui.hpp"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace sr {

namespace {
void DrawSlateBackground(float elapsed) {
    DrawRectangle(0, 0, kScreenWidth, kScreenHeight, colors::kBg);
    DrawRectangleGradientV(0, 0, kScreenWidth, kScreenHeight, {16, 22, 29, 255}, {9, 13, 18, 255});
    for (int x = 0; x < kScreenWidth; x += 80) {
        DrawLine(x, 0, x, kScreenHeight, {22, 29, 36, 255});
    }
    for (int y = 0; y < kScreenHeight; y += 80) {
        DrawLine(0, y, kScreenWidth, y, {18, 24, 31, 255});
    }
    const float sweepY = std::fmod(elapsed * 28.0f, static_cast<float>(kScreenHeight));
    DrawLine(0, static_cast<int>(sweepY), kScreenWidth, static_cast<int>(sweepY), Fade(colors::kGold, 0.04f));
}

void DrawStatBar(const App& app, const char* label, const char* value,
                 float x, float y, float ratio, Color color) {
    constexpr float kBarW = 184.0f;
    const float valueWidth = MeasureTextEx(app.RegularFont(), value, 15.0f, 0.5f).x;
    UiText(app, label, x, y, 16.0f, colors::kMuted);
    UiText(app, value, x + kBarW - valueWidth, y, 15.0f, colors::kText);
    DrawRectangleRounded({x, y + 18.0f, kBarW, 10.0f}, 0.5f, 4, colors::kInset);
    DrawRectangleRounded({x, y + 18.0f, kBarW * std::clamp(ratio, 0.0f, 1.0f), 10.0f}, 0.5f, 4, color);
}

void DrawCornerBrackets(Rectangle rect, float length, float thickness, Color color) {
    const float x1 = rect.x;
    const float y1 = rect.y;
    const float x2 = rect.x + rect.width;
    const float y2 = rect.y + rect.height;
    DrawLineEx({x1, y1}, {x1 + length, y1}, thickness, color);
    DrawLineEx({x1, y1}, {x1, y1 + length}, thickness, color);
    DrawLineEx({x2, y1}, {x2 - length, y1}, thickness, color);
    DrawLineEx({x2, y1}, {x2, y1 + length}, thickness, color);
    DrawLineEx({x1, y2}, {x1 + length, y2}, thickness, color);
    DrawLineEx({x1, y2}, {x1, y2 - length}, thickness, color);
    DrawLineEx({x2, y2}, {x2 - length, y2}, thickness, color);
    DrawLineEx({x2, y2}, {x2, y2 - length}, thickness, color);
}

void DrawRangeTarget(const App& app, const Target& target) {
    const float scale = UiEaseOutBack(target.spawnProgress);
    const float radius = target.radius * scale;

    if (app.HasTargetTexture()) {
        constexpr float kTargetHeightScale = 2.85f;
        constexpr float kTargetAnchorX = 0.503f;
        constexpr float kTargetAnchorY = 0.649f;

        const Texture2D& tex = app.TargetTexture();
        const float aspect = static_cast<float>(tex.width) / std::max(1.0f, static_cast<float>(tex.height));
        const float dstH = radius * kTargetHeightScale;
        const float dstW = dstH * aspect;
        const Rectangle dst{target.x - dstW * kTargetAnchorX, target.y - dstH * kTargetAnchorY, dstW, dstH};
        const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};

        DrawLineEx({target.x, static_cast<float>(kTopBarHeight)}, {target.x, dst.y + 4.0f}, 1.5f, Fade(BLACK, 0.32f));
        DrawRectangle(static_cast<int>(target.x - 10), static_cast<int>(dst.y - 3), 20, 6, {48, 52, 56, 255});

        DrawTexturePro(tex, src, {dst.x + 4.0f, dst.y + 6.0f, dst.width, dst.height}, {0.0f, 0.0f}, 0.0f,
                       Fade(BLACK, 0.34f));

        Color tint = WHITE;
        if (target.isHit) tint = Color{155, 255, 180, 255};
        else if (target.isBonus) tint = Color{255, 228, 145, 255};
        DrawTexturePro(tex, src, dst, {0.0f, 0.0f}, 0.0f, tint);

        const float bracketLen = std::clamp(dst.width * 0.22f, 10.0f, 18.0f);
        if (target.isBonus && !target.isHit) {
            DrawCornerBrackets({dst.x - 4.0f, dst.y - 4.0f, dst.width + 8.0f, dst.height + 8.0f},
                               bracketLen, 2.5f, colors::kGold);
            UiCentered(app, "BONUS x3", target.x, dst.y - 22.0f, 15.0f, colors::kGold, true);
        }
        if (target.isHit) {
            DrawCornerBrackets({dst.x - 4.0f, dst.y - 4.0f, dst.width + 8.0f, dst.height + 8.0f},
                               bracketLen, 3.0f, target.isHeadshot ? colors::kGold : colors::kGreen);
            DrawCircleV({target.hitX, target.hitY}, 5.2f, {218, 210, 188, 255});
            DrawCircleV({target.hitX, target.hitY}, 3.4f, {18, 20, 19, 255});
        } else {
            const float ratio = std::clamp(target.timeRemaining / target.maxLifetime, 0.0f, 1.0f);
            DrawRectangleRec({dst.x, dst.y + dst.height + 5.0f, dst.width, 4.5f}, colors::kInset);
            DrawRectangleRec({dst.x, dst.y + dst.height + 5.0f, dst.width * ratio, 4.5f},
                             ratio <= 0.30f ? Color{241, 103, 60, 255} : colors::kGreen);
        }
        return;
    }

    const float half = radius + 8.0f;
    const Rectangle paper{target.x - half, target.y - half, half * 2.0f, half * 2.0f};

    DrawLineEx({target.x, static_cast<float>(kTopBarHeight)}, {target.x, paper.y}, 1.5f, Fade(BLACK, 0.32f));
    DrawRectangle(static_cast<int>(target.x - 10), static_cast<int>(paper.y - 5), 20, 6, {48, 52, 56, 255});

    DrawRectangleRec({paper.x + 4.0f, paper.y + 6.0f, paper.width, paper.height}, Fade(BLACK, 0.28f));
    DrawRectangleRec(paper, colors::kPaper);
    DrawRectangleLinesEx(paper, 1.0f, {187, 184, 173, 255});
    UiFiveRings(app, {target.x, target.y}, radius, true);

    if (target.isBonus && !target.isHit) {
        DrawRectangleLinesEx(paper, 2.5f, colors::kGold);
        UiCentered(app, "BONUS x3", target.x, paper.y - 22.0f, 15.0f, colors::kGold, true);
    }
    if (target.isHit) {
        DrawRectangleLinesEx(paper, 4.0f, colors::kGreen);
        DrawCircleV({target.hitX, target.hitY}, 5.0f, {192, 185, 164, 255});
        DrawCircleV({target.hitX, target.hitY}, 3.4f, {29, 32, 30, 255});
    } else {
        const float ratio = std::clamp(target.timeRemaining / target.maxLifetime, 0.0f, 1.0f);
        DrawRectangleRec({paper.x, paper.y + paper.height + 5.0f, paper.width, 4.5f}, colors::kInset);
        DrawRectangleRec({paper.x, paper.y + paper.height + 5.0f, paper.width * ratio, 4.5f},
                         ratio <= 0.30f ? Color{241, 103, 60, 255} : colors::kGreen);
    }
}

void HudMetric(const App& app, const char* label, const char* value, float x, Color color) {
    UiText(app, label, x, 6.0f, 12.5f, colors::kMuted);
    UiBold(app, value, x, 21.0f, 25.0f, color);
}
}  // namespace

void DrawMainMenu(const App& app) {
    const char* labels[4] = {
        "Start Evaluation", "How to Play?", "Free Practice",
        "Quit (I cannot handle a weapon :) I am afraid)"
    };
    const Vector2 center{968.0f, 322.0f};
    if (app.HasMenuVideoTexture()) {
        const Texture2D& vid = app.MenuVideoTexture();
        const float vw = static_cast<float>(vid.width);
        const float vh = static_cast<float>(vid.height);
        const float dstAspect = static_cast<float>(kScreenWidth) / static_cast<float>(kScreenHeight);
        const float srcAspect = vw / std::max(1.0f, vh);
        Rectangle src{0.0f, 0.0f, vw, vh};
        if (srcAspect > dstAspect) {
            src.width = vh * dstAspect;
            src.x = (vw - src.width) * 0.5f;
        } else {
            src.height = vw / dstAspect;
            src.y = (vh - src.height) * 0.5f;
        }
        DrawTexturePro(vid, src,
                       {0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)},
                       {0.0f, 0.0f}, 0.0f, WHITE);
        // Cinematic readability scrim so UI text pops while moving range glows cleanly behind
        DrawRectangleGradientH(0, 0, 760, kScreenHeight,
                               Fade(Color{8, 12, 18, 255}, 0.72f), Fade(Color{8, 12, 18, 255}, 0.28f));
        DrawRectangle(760, 0, kScreenWidth - 760, kScreenHeight, Fade(Color{8, 12, 18, 255}, 0.28f));
        DrawRectangleGradientV(0, 620, kScreenWidth, 100,
                               Fade(Color{8, 12, 18, 255}, 0.0f), Fade(Color{8, 12, 18, 255}, 0.68f));
    } else {
        DrawSlateBackground(app.Elapsed());
    }

    DrawRectangle(112, 59, 32, 3, colors::kGold);
    UiBold(app, "FOCP END SEMESTER PROJECT", 156, 51, 16, colors::kGold);
    UiText(app, "VIRTUAL FIREARM PRE-SCREENING", 112, 113, 24, colors::kMuted);
    UiBold(app, "SHOOTING RANGE", 108, 152, 65, colors::kText);
    UiBold(app, "SIMULATOR GAME", 111, 218, 45, colors::kGold);

    constexpr float kLogoSize = 112.0f;
    const Vector2 clubLogoCenter = app.HasAneeqLogoTexture() ? Vector2{532.0f, 86.0f} : Vector2{604.0f, 92.0f};
    if (app.HasClubLogoTexture()) {
        const Texture2D& logo = app.ClubLogoTexture();
        DrawCircleV({clubLogoCenter.x + 3.0f, clubLogoCenter.y + 5.0f}, kLogoSize * 0.5f, Fade(BLACK, 0.42f));
        DrawRing(clubLogoCenter, kLogoSize * 0.5f - 0.5f, kLogoSize * 0.5f + 2.0f, 0.0f, 360.0f, 72, Fade(colors::kGold, 0.45f));
        DrawTexturePro(logo,
                       {0.0f, 0.0f, static_cast<float>(logo.width), static_cast<float>(logo.height)},
                       {clubLogoCenter.x, clubLogoCenter.y, kLogoSize, kLogoSize},
                       {kLogoSize * 0.5f, kLogoSize * 0.5f}, 0.0f, WHITE);
    }
    if (app.HasAneeqLogoTexture()) {
        const Texture2D& aneeqLogo = app.AneeqLogoTexture();
        const Vector2 aneeqCenter{664.0f, 86.0f};
        DrawCircleV({aneeqCenter.x + 3.0f, aneeqCenter.y + 5.0f}, kLogoSize * 0.5f, Fade(BLACK, 0.42f));
        DrawRing(aneeqCenter, kLogoSize * 0.5f - 0.5f, kLogoSize * 0.5f + 2.0f, 0.0f, 360.0f, 72, Fade(colors::kText, 0.42f));
        DrawTexturePro(aneeqLogo,
                       {0.0f, 0.0f, static_cast<float>(aneeqLogo.width), static_cast<float>(aneeqLogo.height)},
                       {aneeqCenter.x, aneeqCenter.y, kLogoSize, kLogoSize},
                       {kLogoSize * 0.5f, kLogoSize * 0.5f}, 0.0f, WHITE);
    }

    for (int i = 0; i < 4; ++i) {
        UiButton(app, labels[i], App::MainButtonRect(i), true, app.MenuFocus() == i, i == 0);
    }

    char pbBuf[96];
    if (app.History().PersonalBestScore() > 0) {
        std::snprintf(pbBuf, sizeof(pbBuf), "Personal Best: %s pts  (%lu completed runs)",
                      FormatGroupedNumber(app.History().PersonalBestScore()).c_str(),
                      app.History().TotalRunsCompleted());
        UiBold(app, pbBuf, 112, 586, 19, colors::kGreen);
    } else {
        UiText(app, "60-second evaluation  /  1,000 points to pass", 112, 588, 20, colors::kMuted);
    }
    UiText(app, "F / F11: Fullscreen  |  Open Settings (top-right) for audio & display", 112, 618, 16, colors::kMuted);

    if (app.HasInstructorTexture()) {
        const Texture2D& tex = app.InstructorTexture();
        const Rectangle frame{748.0f, 34.0f, 444.0f, 594.0f};
        const Rectangle art{frame.x + 4.0f, frame.y + 4.0f, frame.width - 8.0f, frame.height - 8.0f};

        const float texW = static_cast<float>(tex.width);
        const float texH = static_cast<float>(tex.height);
        const float dstAspect = art.width / art.height;
        const float srcAspect = texW / texH;
        Rectangle src{0.0f, 0.0f, texW, texH};
        if (srcAspect > dstAspect) {
            src.width = texH * dstAspect;
            src.x = (texW - src.width) * 0.5f;
        } else {
            src.height = texW / dstAspect;
            src.y = (texH - src.height) * 0.25f;
        }

        // Ambient glow and drop shadow
        DrawRectangleRounded({frame.x - 5.0f, frame.y - 5.0f, frame.width + 10.0f, frame.height + 10.0f},
                             0.025f, 16, Fade(colors::kGold, 0.06f));
        DrawRectangleRounded({frame.x + 8.0f, frame.y + 12.0f, frame.width, frame.height},
                             0.025f, 16, Fade(BLACK, 0.50f));

        // Frame & crisp artwork
        DrawRectangleRec(frame, {18, 24, 31, 255});
        DrawTexturePro(tex, src, art, {0.0f, 0.0f}, 0.0f, WHITE);

        // Top subtle vignette & bottom cinematic gradient scrim
        DrawRectangleGradientV(static_cast<int>(art.x), static_cast<int>(art.y),
                               static_cast<int>(art.width), 42,
                               Fade(Color{10, 14, 19, 255}, 0.45f), Fade(Color{10, 14, 19, 255}, 0.0f));
        const int scrimTop = static_cast<int>(art.y + art.height) - 144;
        DrawRectangleGradientV(static_cast<int>(art.x), scrimTop,
                               static_cast<int>(art.width), 72,
                               Fade(Color{10, 14, 19, 255}, 0.0f), Fade(Color{10, 14, 19, 255}, 0.74f));
        DrawRectangleGradientV(static_cast<int>(art.x), scrimTop + 72,
                               static_cast<int>(art.width), 72,
                               Fade(Color{10, 14, 19, 255}, 0.74f), Fade(Color{10, 14, 19, 255}, 0.94f));

        // Top-left live range status pill
        const Rectangle badge{art.x + 14.0f, art.y + 14.0f, 184.0f, 26.0f};
        DrawRectangleRounded(badge, 0.4f, 10, Fade(Color{12, 17, 23, 255}, 0.78f));
        DrawRectangleRoundedLinesEx(badge, 0.4f, 10, 1.0f, Fade(colors::kGold, 0.45f));
        const float dotAlpha = 0.65f + 0.35f * std::sin(app.Elapsed() * 3.5f);
        DrawCircleV({badge.x + 14.0f, badge.y + 13.0f}, 4.0f, Fade(colors::kGreen, dotAlpha));
        UiBold(app, "INSTRUCTOR ON DUTY", badge.x + 26.0f, badge.y + 6.0f, 13.5f, colors::kText);

        // Bottom nameplate overlay
        const float textX = art.x + 18.0f;
        const float baseY = art.y + art.height;
        DrawRectangle(static_cast<int>(textX), static_cast<int>(baseY - 96.0f), 26, 3, colors::kGold);
        UiBold(app, "INSTRUCTOR ANEEQ", textX + 34.0f, baseY - 107.0f, 24.0f, colors::kGold);
        UiText(app, "RANGE OFFICER  |  EVALUATION LEAD", textX, baseY - 76.0f, 13.5f, {194, 205, 216, 255});
        UiWrapped(app, "Ready to qualify? I'll guide you from the armory to the firing line.",
                  {textX, baseY - 54.0f, art.width - 36.0f, 44.0f}, 15.5f, 19.0f, colors::kText);

        // Outer border & tactical gold corner brackets
        DrawRectangleLinesEx(art, 1.0f, Fade(BLACK, 0.50f));
        DrawRectangleLinesEx(frame, 1.5f, Fade(colors::kBorder, 0.55f));

        constexpr float kBracket = 20.0f;
        constexpr float kThick = 2.6f;
        const float fx1 = frame.x - 1.0f;
        const float fy1 = frame.y - 1.0f;
        const float fx2 = frame.x + frame.width + 1.0f;
        const float fy2 = frame.y + frame.height + 1.0f;
        DrawLineEx({fx1, fy1}, {fx1 + kBracket, fy1}, kThick, colors::kGold);
        DrawLineEx({fx1, fy1}, {fx1, fy1 + kBracket}, kThick, colors::kGold);
        DrawLineEx({fx2, fy1}, {fx2 - kBracket, fy1}, kThick, colors::kGold);
        DrawLineEx({fx2, fy1}, {fx2, fy1 + kBracket}, kThick, colors::kGold);
        DrawLineEx({fx1, fy2}, {fx1 + kBracket, fy2}, kThick, colors::kGold);
        DrawLineEx({fx1, fy2}, {fx1, fy2 - kBracket}, kThick, colors::kGold);
        DrawLineEx({fx2, fy2}, {fx2 - kBracket, fy2}, kThick, colors::kGold);
        DrawLineEx({fx2, fy2}, {fx2, fy2 - kBracket}, kThick, colors::kGold);
    } else {
        UiInstructorBanner(app, {747, 24, 441, 64}, "RANGE OFFICER",
                           "Ready to qualify? I'll guide you from the armory to the firing line.",
                           InstructorMood::Encouraging, false);

        UiPanel({747, 98, 441, 459}, 0.04f, Fade(colors::kPanel, 0.35f), {52, 64, 76, 255}, 1.0f);
        for (int i = 1; i <= 5; ++i) {
            const float pulse = (i == 1) ? (std::sin(app.Elapsed() * 3.0f) * 2.0f) : 0.0f;
            DrawRing(center, static_cast<float>(i) * 35.0f - 1.0f + pulse,
                     static_cast<float>(i) * 35.0f + 0.4f + pulse,
                     0, 360, 120, i == 1 ? Fade(colors::kGold, 0.65f) : Color{55, 65, 74, 255});
        }
        DrawLine(778, static_cast<int>(center.y), 1158, static_cast<int>(center.y), {38, 46, 54, 255});
        DrawLine(static_cast<int>(center.x), 132, static_cast<int>(center.x), 512, {38, 46, 54, 255});
        DrawCircleV(center, 3.5f, colors::kGold);
        UiText(app, "01", 766, 112, 15, colors::kMuted);
        UiText(app, "ABSTRACT TARGET SERIES", 945, 529, 13, colors::kMuted);
        UiCentered(app, "FOCUS. TIMING. PRECISION.", 968, 587, 20, colors::kGold, true);
        UiCentered(app, "Five rings. Six weapons. Four drills.", 968, 618, 18, colors::kMuted, false);
    }
    DrawLine(112, 660, 1188, 660, Fade(colors::kBorder, 0.3f));
    UiCentered(app, "\xC2\xA9 Copyright Reserved By Respective Owner Muhammad Aneeq Khan.", 640, 677, 20, colors::kGold, false);

    // Top-right Settings Gear icon button
    {
        const Rectangle gearBtn = App::MainSettingsIconRect();
        const bool hover = !app.IsSettingsOpen() && CheckCollisionPointRec(app.Mouse(), gearBtn);
        const bool active = app.IsSettingsOpen();
        UiPanel(gearBtn, 0.24f, active ? colors::kPanelHi : (hover ? colors::kPanelHi : colors::kPanel),
                (hover || active) ? colors::kGold : Fade(colors::kBorder, 0.55f),
                (hover || active) ? 2.0f : 1.2f);
        const Vector2 gearCenter{gearBtn.x + gearBtn.width * 0.5f, gearBtn.y + gearBtn.height * 0.5f};
        const float spin = (hover || active) ? std::fmod(app.Elapsed() * 38.0f, 360.0f) : 0.0f;
        if (app.HasSettingsIconTexture()) {
            const Texture2D& gearTex = app.SettingsIconTexture();
            constexpr float kIconSize = 38.0f;
            DrawTexturePro(gearTex,
                           {0.0f, 0.0f, static_cast<float>(gearTex.width), static_cast<float>(gearTex.height)},
                           {gearCenter.x, gearCenter.y, kIconSize, kIconSize},
                           {kIconSize * 0.5f, kIconSize * 0.5f}, spin,
                           (hover || active) ? Color{255, 232, 160, 255} : WHITE);
        } else {
            DrawRing(gearCenter, 10.0f, 15.0f, 0.0f, 360.0f, 24, (hover || active) ? colors::kGold : colors::kText);
            DrawCircleV(gearCenter, 4.5f, colors::kBg);
        }
        UiCentered(app, "SETTINGS", gearCenter.x, gearBtn.y + gearBtn.height + 5.0f, 11.5f,
                   (hover || active) ? colors::kGold : colors::kMuted, true);
    }

    if (app.IsSettingsOpen()) {
        DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.72f));
        const Rectangle modal = App::SettingsModalRect();
        UiPanel(modal, 0.04f, colors::kPanel, colors::kGold, 2.0f);

        // Header bar
        if (app.HasSettingsIconTexture()) {
            const Texture2D& gearTex = app.SettingsIconTexture();
            const float spin = std::fmod(app.Elapsed() * 22.0f, 360.0f);
            DrawTexturePro(gearTex,
                           {0.0f, 0.0f, static_cast<float>(gearTex.width), static_cast<float>(gearTex.height)},
                           {modal.x + 42.0f, modal.y + 30.0f, 28.0f, 28.0f},
                           {14.0f, 14.0f}, spin, colors::kGold);
        }
        UiBold(app, "GAME SETTINGS", modal.x + 66.0f, modal.y + 17.0f, 25.0f, colors::kGold);

        const Rectangle closeBtn = App::SettingsCloseXRect();
        const bool closeHover = CheckCollisionPointRec(app.Mouse(), closeBtn);
        DrawRectangleRounded(closeBtn, 0.25f, 8, closeHover ? colors::kOrange : colors::kInset);
        DrawRectangleRoundedLinesEx(closeBtn, 0.25f, 8, 1.2f, closeHover ? colors::kOrange : Fade(colors::kBorder, 0.5f));
        UiCentered(app, "X", closeBtn.x + closeBtn.width * 0.5f, closeBtn.y + 6.0f, 18.0f,
                   closeHover ? colors::kBg : colors::kText, true);

        DrawLine(static_cast<int>(modal.x + 28.0f), static_cast<int>(modal.y + 56.0f),
                 static_cast<int>(modal.x + modal.width - 28.0f), static_cast<int>(modal.y + 56.0f),
                 Fade(colors::kBorder, 0.35f));

        // 3 Volume Sliders: Master, Music, Sound Effects
        const char* sliderLabels[3] = {"Master Volume", "Music Volume", "Sound Effects (SFX)"};
        const float sliderValues[3] = {
            app.Audio().MasterVolume(),
            app.Audio().MusicVolume(),
            app.Audio().SfxVolume()
        };
        const bool sliderMuted[3] = {
            false,
            app.Audio().IsMusicMuted(),
            !app.Audio().IsSfxEnabled()
        };
        const Color sliderColors[3] = {colors::kGold, colors::kGreen, colors::kBlue};

        for (int row = 0; row < 3; ++row) {
            const Rectangle minusBtn = App::SettingsSliderMinusRect(row);
            const Rectangle track = App::SettingsSliderTrackRect(row);
            const Rectangle plusBtn = App::SettingsSliderPlusRect(row);
            const float val = std::clamp(sliderValues[row], 0.0f, 1.0f);
            const Color fillColor = sliderMuted[row] ? Fade(colors::kMuted, 0.55f) : sliderColors[row];

            UiBold(app, sliderLabels[row], minusBtn.x, minusBtn.y - 24.0f, 17.0f, colors::kText);
            if (sliderMuted[row]) {
                const float labelW = MeasureTextEx(app.BoldFont(), sliderLabels[row], 17.0f, 0.6f).x;
                UiBold(app, "(MUTED)", minusBtn.x + labelW + 10.0f, minusBtn.y - 22.0f, 14.0f, colors::kOrange);
            }

            char pctBuf[16];
            std::snprintf(pctBuf, sizeof(pctBuf), "%d%%", static_cast<int>(std::lround(val * 100.0f)));
            const float pctW = MeasureTextEx(app.BoldFont(), pctBuf, 17.0f, 0.6f).x;
            UiBold(app, pctBuf, plusBtn.x + plusBtn.width - pctW, minusBtn.y - 24.0f, 17.0f,
                   sliderMuted[row] ? colors::kMuted : colors::kGold);

            // Minus button
            const bool minusHover = CheckCollisionPointRec(app.Mouse(), minusBtn);
            DrawRectangleRounded(minusBtn, 0.25f, 8, minusHover ? colors::kGold : colors::kInset);
            DrawRectangleRoundedLinesEx(minusBtn, 0.25f, 8, 1.2f, minusHover ? colors::kGold : Fade(colors::kBorder, 0.5f));
            UiCentered(app, "-", minusBtn.x + minusBtn.width * 0.5f, minusBtn.y + 3.0f, 21.0f,
                       minusHover ? colors::kBg : colors::kText, true);

            // Track & fill
            DrawRectangleRounded(track, 0.5f, 8, colors::kInset);
            DrawRectangleRoundedLinesEx(track, 0.5f, 8, 1.0f, Fade(colors::kBorder, 0.35f));
            if (val > 0.005f) {
                DrawRectangleRounded({track.x, track.y, std::max(10.0f, track.width * val), track.height},
                                     0.5f, 8, fillColor);
            }

            // Draggable thumb knob
            const Rectangle hitZone{track.x - 6.0f, track.y - 8.0f, track.width + 12.0f, track.height + 16.0f};
            const bool thumbActive = (app.ActiveSettingsSlider() == row) || CheckCollisionPointRec(app.Mouse(), hitZone);
            const Vector2 thumbPos{track.x + track.width * val, track.y + track.height * 0.5f};
            const float thumbRadius = thumbActive ? 10.5f : 9.0f;
            DrawCircleV({thumbPos.x + 1.0f, thumbPos.y + 2.0f}, thumbRadius, Fade(BLACK, 0.4f));
            DrawCircleV(thumbPos, thumbRadius, colors::kText);
            DrawRing(thumbPos, thumbRadius - 2.2f, thumbRadius, 0.0f, 360.0f, 32,
                     thumbActive ? colors::kGold : fillColor);

            // Plus button
            const bool plusHover = CheckCollisionPointRec(app.Mouse(), plusBtn);
            DrawRectangleRounded(plusBtn, 0.25f, 8, plusHover ? colors::kGold : colors::kInset);
            DrawRectangleRoundedLinesEx(plusBtn, 0.25f, 8, 1.2f, plusHover ? colors::kGold : Fade(colors::kBorder, 0.5f));
            UiCentered(app, "+", plusBtn.x + plusBtn.width * 0.5f, plusBtn.y + 3.0f, 21.0f,
                       plusHover ? colors::kBg : colors::kText, true);
        }

        DrawLine(static_cast<int>(modal.x + 28.0f), 380,
                 static_cast<int>(modal.x + modal.width - 28.0f), 380, Fade(colors::kBorder, 0.30f));

        // 2x2 Quick Toggle Pills
        const bool isFullscreen = app.IsFullscreenMode();
        UiPillButton(app, !app.Audio().IsMusicMuted() ? "MUSIC: ENABLED" : "MUSIC: MUTED",
                     App::SettingsToggleRect(0), !app.Audio().IsMusicMuted());
        UiPillButton(app, app.Audio().IsSfxEnabled() ? "SFX: ENABLED" : "SFX: DISABLED",
                     App::SettingsToggleRect(1), app.Audio().IsSfxEnabled());
        UiPillButton(app, isFullscreen ? "DISPLAY: FULLSCREEN" : "DISPLAY: WINDOWED",
                     App::SettingsToggleRect(2), isFullscreen);
        UiPillButton(app, app.InfiniteAmmoPref() ? "AMMO: INFINITE" : "AMMO: TACTICAL RELOAD",
                     App::SettingsToggleRect(3), app.InfiniteAmmoPref());

        UiCentered(app, "Preferences save automatically  |  Press Esc or click outside to close",
                   modal.x + modal.width * 0.5f, 502.0f, 14.5f, colors::kMuted, false);

        DrawLine(static_cast<int>(modal.x + 28.0f), 530,
                 static_cast<int>(modal.x + modal.width - 28.0f), 530, Fade(colors::kBorder, 0.30f));

        UiButton(app, "RESET DEFAULTS", App::SettingsResetRect(), true, false, false);
        UiButton(app, "SAVE & CLOSE", App::SettingsDoneRect(), true, false, true);
    }
}

void DrawHowToPlay(const App& app) {
    const char* headings[4] = {
        "01  /  CHOOSE A DRILL & WEAPON", "02  /  AIM, FIRE & RELOAD",
        "03  /  READ THE TARGETS", "04  /  SCORING & STREAKS"
    };
    const char* body[4] = {
        "Accept the 5 acknowledgments, enter your name, then choose Evaluation (60s), Rapid (60s), Precision (90s), or Free Practice (untimed, 1-6 switches weapons).",
        "Left click fires semi-auto; hold for automatic. Press R or Right-Click to reload (or toggle Infinite Ammo in the Vault). P or Esc opens the Pause menu.",
        "Five torso rings score 1-5 (red center = 5), and the head zone scores a 2x HEADSHOT. Hits turn the target green for 0.8s; orange circles mark misses.",
        "Points = ring x weapon multiplier x bonus (x2 on headshots). Every 5 consecutive hits awards a +5 streak bonus. F (Main Menu) or F11 toggles fullscreen; V toggles SFX."
    };
    DrawSlateBackground(app.Elapsed());
    UiBold(app, "HOW TO PLAY?", 88, 46, 40, colors::kGold);
    UiText(app, "An abstract target-interaction drill, not real-world equipment training.", 90, 101, 22, colors::kMuted);
    UiPanel({88, 150, 675, 462}, 0.03f, colors::kPanel, Fade(colors::kBorder, 0.35f));
    UiPanel({787, 150, 405, 462}, 0.03f, colors::kPanel, Fade(colors::kBorder, 0.35f));
    for (int i = 0; i < 4; ++i) {
        const float y = 172.0f + static_cast<float>(i) * 108.0f;
        UiBold(app, headings[i], 112, y, 20, colors::kGold);
        UiWrapped(app, body[i], {112, y + 30, 625, 70}, 18, 22, colors::kText);
    }
    if (app.HasTargetTexture()) {
        const Texture2D& tex = app.TargetTexture();
        const float aspect = static_cast<float>(tex.width) / std::max(1.0f, static_cast<float>(tex.height));
        constexpr float kPreviewH = 222.0f;
        const float previewW = kPreviewH * aspect;
        const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
        const Rectangle dst{990.0f - previewW * 0.5f, 282.0f - kPreviewH * 0.5f, previewW, kPreviewH};
        DrawTexturePro(tex, src, {dst.x + 4.0f, dst.y + 6.0f, dst.width, dst.height}, {0.0f, 0.0f}, 0.0f,
                       Fade(BLACK, 0.36f));
        DrawTexturePro(tex, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
    } else {
        UiFiveRings(app, {990, 291}, 100, true);
    }
    UiCentered(app, "BONUS x3", 990, 408, 24, colors::kGold, true);
    UiWrapped(app, "20% of targets are bonuses: they zigzag, bounce and shrink. Their timer turns orange-red in its final 30%.",
              {812, 447, 355, 83}, 18, 22, colors::kText);
    UiWrapped(app, "Bar clicks are ignored. Expired targets are not misses. Remaining targets at 0.0s are not expired.",
              {812, 534, 355, 70}, 16.5f, 20, colors::kMuted);
    UiText(app, "Results: R = Retry  /  N = Next Drill  /  Esc = Menu  /  M = Mute  /  Space = Skip Reveal", 90, 645, 19, colors::kMuted);
    UiButton(app, "BACK", {1020, 635, 155, 45}, true, false, false);
    UiFooter(app, "Enter or Esc: return to the main menu");
}

void DrawTermsAndName(const App& app) {
    const bool allTermsChecked = AllTermsChecked(app.TermsChecked());
    const bool ready = allTermsChecked && HasPlayerName(app.PlayerName());
    int accepted = 0;
    char buffer[80];
    const Rectangle nameRect = App::NameInputRect();
    DrawSlateBackground(app.Elapsed());
    UiBold(app, "EVALUATION TERMS & CONDITIONS", 140, 42, 33, colors::kGold);
    UiText(app, "Read and accept each acknowledgment. All five are required.", 140, 84, 19, colors::kMuted);

    for (int i = 0; i < static_cast<int>(kTermCount); ++i) {
        const Rectangle row = App::TermsRowRect(i);
        const Rectangle box{row.x + 12, row.y + 12, 26, 26};
        const bool hover = CheckCollisionPointRec(app.Mouse(), row);
        const bool checked = app.TermsChecked()[static_cast<std::size_t>(i)];
        DrawRectangleRounded(row, 0.14f, 6, hover ? Color{35, 43, 51, 255} : Color{23, 29, 35, 255});
        if (app.TermsFocus() == i) DrawRectangleRoundedLinesEx(row, 0.14f, 6, 1.2f, Fade(colors::kGold, 0.65f));
        DrawRectangleRounded(box, 0.2f, 4, checked ? colors::kGold : colors::kInset);
        DrawRectangleRoundedLinesEx(box, 0.2f, 4, 1.5f, checked ? colors::kGold : colors::kBorder);
        if (checked) {
            DrawLineEx({box.x + 6, box.y + 13}, {box.x + 11, box.y + 19}, 2.5f, colors::kBg);
            DrawLineEx({box.x + 11, box.y + 19}, {box.x + 21, box.y + 7}, 2.5f, colors::kBg);
            ++accepted;
        }
        UiBold(app, kTermsTitles[static_cast<std::size_t>(i)].data(), row.x + 54, row.y + 5, 18, colors::kText);
        UiWrapped(app, kTermsText[static_cast<std::size_t>(i)].data(), {row.x + 54, row.y + 29, 941, 40},
                  17, 19, colors::kMuted);
    }

    std::snprintf(buffer, sizeof(buffer), "%d of %zu acknowledgments accepted", accepted, kTermCount);
    UiText(app, buffer, 140, 505, 19, allTermsChecked ? colors::kGreen : colors::kMuted);
    UiButton(app, allTermsChecked ? "DESELECT ALL" : "SELECT ALL",
             App::TermsSelectAllRect(), true, app.TermsFocus() == App::kTermsFocusSelectAll, !allTermsChecked);

    UiPanel(nameRect, 0.14f, colors::kPanel,
            app.TermsFocus() == App::kTermsFocusName ? colors::kGold : colors::kBorder, 1.5f);
    UiText(app, "Enter Trainee Name:", 160, nameRect.y + 10.0f, 17, colors::kGold);
    if (!app.PlayerName().empty()) UiText(app, app.PlayerName().c_str(), 160, nameRect.y + 36.0f, 25, colors::kText);
    else UiText(app, "Your name (up to 24 characters)", 160, nameRect.y + 39.0f, 20, Fade(colors::kMuted, 0.65f));
    if (app.TermsFocus() == App::kTermsFocusName && std::fmod(app.Elapsed(), 1.0f) < 0.55f) {
        const float x = 160.0f + MeasureTextEx(app.RegularFont(), app.PlayerName().c_str(), 25, 0.5f).x;
        DrawRectangle(static_cast<int>(x) + 2, static_cast<int>(nameRect.y) + 40, 2, 22, colors::kGold);
    }
    std::snprintf(buffer, sizeof(buffer), "%zu / 24", app.PlayerName().size());
    UiText(app, buffer, 690, nameRect.y + 11.0f, 16, colors::kMuted);

    UiButton(app, ready ? "PROCEED TO ARMORY >>" : "CHECK ALL & ENTER NAME",
             App::ProceedButtonRect(), ready, app.TermsFocus() == App::kTermsFocusProceed, ready);

    const bool musicOn = !app.Audio().IsMusicMuted();
    UiPillButton(app, musicOn ? "MUSIC: ON (M)" : "MUSIC: OFF (M)", App::TermsMusicToggleRect(), musicOn);
    UiPillButton(app, app.Audio().IsSfxEnabled() ? "SFX: ON (V)" : "SFX: OFF (V)",
                 App::TermsSfxToggleRect(), app.Audio().IsSfxEnabled());

    const std::string termsTip = InstructorCoach::TermsGuidance(
        accepted, HasPlayerName(app.PlayerName()), app.PlayerName());
    UiInstructorBanner(app, {646, 18, 502, 82}, "EVALUATION BRIEFING",
                       termsTip.c_str(),
                       ready ? InstructorMood::Proud : InstructorMood::Encouraging, false);

    UiFooter(app, "Tab: focus   |   Space: check   |   Enter: proceed when ready   |   Esc: back");
}

void DrawGunVault(const App& app) {
    if (app.HasGunVaultBgTexture()) {
        const Texture2D& bg = app.GunVaultBgTexture();
        const float bw = static_cast<float>(bg.width);
        const float bh = static_cast<float>(bg.height);
        const float dstAspect = static_cast<float>(kScreenWidth) / static_cast<float>(kScreenHeight);
        const float srcAspect = bw / std::max(1.0f, bh);
        Rectangle src{0.0f, 0.0f, bw, bh};
        if (srcAspect > dstAspect) {
            src.width = bh * dstAspect;
            src.x = (bw - src.width) * 0.5f;
        } else {
            src.height = bw / dstAspect;
            src.y = (bh - src.height) * 0.5f;
        }
        DrawTexturePro(bg, src,
                       {0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)},
                       {0.0f, 0.0f}, 0.0f, WHITE);
        // Subtle atmospheric scrim so cards, pills, and banner read crisply over the armory
        DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(Color{8, 12, 17, 255}, 0.28f));
        DrawRectangleGradientV(0, 0, kScreenWidth, 72,
                               Fade(Color{8, 12, 17, 255}, 0.58f), Fade(Color{8, 12, 17, 255}, 0.0f));
        DrawRectangleGradientV(0, 600, kScreenWidth, 120,
                               Fade(Color{8, 12, 17, 255}, 0.0f), Fade(Color{8, 12, 17, 255}, 0.62f));
    } else {
        DrawSlateBackground(app.Elapsed());
    }
    constexpr DrillMode modes[4] = {
        DrillMode::Evaluation, DrillMode::RapidDrill,
        DrillMode::PrecisionGauntlet, DrillMode::FreePractice
    };
    for (int i = 0; i < 4; ++i) {
        const DrillConfig cfg = GetDrillConfig(modes[i]);
        UiPillButton(app, cfg.shortLabel.data(), App::VaultModePillRect(i), app.SelectedDrill() == modes[i]);
    }
    const bool musicOn = !app.Audio().IsMusicMuted();
    UiPillButton(app, musicOn ? "MUSIC: ON (M)" : "MUSIC: OFF (M)", App::VaultMusicToggleRect(), musicOn);
    UiPillButton(app, app.Audio().IsSfxEnabled() ? "SFX: ON (V)" : "SFX: OFF (V)",
                 App::VaultSfxToggleRect(), app.Audio().IsSfxEnabled());
    UiPillButton(app, app.InfiniteAmmoPref() ? "INFINITE AMMO: ON" : "TACTICAL RELOAD",
                 App::VaultInfiniteAmmoRect(), app.InfiniteAmmoPref());

    int previewGunIndex = app.SelectedGunIndex();
    for (int i = 0; i < static_cast<int>(kGunCount); ++i) {
        const Rectangle card = App::VaultCardRect(i);
        const Gun& gun = kGuns[static_cast<std::size_t>(i)];
        const bool selected = (i == app.SelectedGunIndex());
        const bool hover = CheckCollisionPointRec(app.Mouse(), card);
        if (hover) previewGunIndex = i;
        char value[32];

        const Color cardFill = app.HasGunVaultBgTexture()
            ? Fade(selected ? colors::kPanelHi : colors::kPanel, selected ? 0.80f : 0.72f)
            : (selected ? colors::kPanelHi : colors::kPanel);
        UiPanel(card, 0.05f, cardFill,
                selected ? colors::kGold : (hover ? colors::kMuted : Fade(colors::kBorder, 0.5f)),
                selected ? 2.5f : 1.5f);

        if (selected) {
            UiCentered(app, "SELECTED", card.x + card.width * 0.5f, card.y + 8, 15, colors::kGold, true);
        } else {
            UiText(app, gun.roleTag.data(), card.x + 18, card.y + 9, 13, Fade(colors::kGold, 0.78f));
        }
        UiCentered(app, gun.name.data(), card.x + card.width * 0.5f, card.y + 27, 25, colors::kText, true);
        UiWrapped(app, gun.wrappedDescription.data(), {card.x + 18, card.y + 60, 360, 40}, 16.5f, 19, colors::kMuted);

        std::snprintf(value, sizeof(value), "%.1fx", gun.scoreMultiplier);
        DrawStatBar(app, "Score", value, card.x + 18, card.y + 106, gun.scoreMultiplier / 2.5f, colors::kGold);
        std::snprintf(value, sizeof(value), "%d rds", gun.ammoCapacity);
        DrawStatBar(app, "Capacity", value, card.x + 18, card.y + 142, static_cast<float>(gun.ammoCapacity) / 32.0f, colors::kGreen);
        std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(gun.accuracy * 100.0f)));
        DrawStatBar(app, "Accuracy", value, card.x + 18, card.y + 178, gun.accuracy, colors::kText);
        std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(gun.fireRate * 100.0f)));
        DrawStatBar(app, "Fire rate", value, card.x + 18, card.y + 214, gun.fireRate, colors::kBlue);

        std::snprintf(value, sizeof(value), "RANGE %d%%", static_cast<int>(std::lround(gun.range * 100.0f)));
        UiCentered(app, value, card.x + 298, card.y + 105, 14, colors::kMuted, false);
        const Rectangle bay{card.x + 210, card.y + 124, 176, 98};
        DrawRectangleRounded(bay, 0.12f, 10, Fade(colors::kInset, 0.72f));
        DrawRectangleRoundedLinesEx(bay, 0.12f, 10, 1.0f,
                                    selected ? Fade(colors::kGold, 0.35f) : Fade(colors::kBorder, 0.22f));
        UiGunSprite(app, i, {bay.x + bay.width * 0.5f, bay.y + bay.height * 0.5f}, 164.0f, 86.0f, 0.0f);
        UiCentered(app, gun.FireModeLabel().data(), card.x + 298, card.y + 230, 15.5f, colors::kMuted, false);
    }

    const std::string armoryTip = InstructorCoach::ArmoryGuidance(
        previewGunIndex, app.SelectedDrill(), app.InfiniteAmmoPref(), app.PlayerName());
    UiInstructorBanner(app, {26, 612, 1228, 62}, "ARMORY GUIDE",
                       armoryTip.c_str(), InstructorMood::Encouraging, false);

    UiFooter(app, "Arrows/A/D or 1-6: browse   |   Enter or double-click card: start   |   Esc: back");
}

void DrawShootingRange(const App& app) {
    const Session& session = app.CurrentSession();
    const Gun& gun = app.SelectedGun();
    const DrillConfig cfg = GetDrillConfig(session.Mode());
    char value[64];

    const Vector2 shakeOffset = app.IsPaused() ? Vector2{0.0f, 0.0f} : app.Vfx().ShakeOffset(app.Elapsed());

    EndMode2D();
    BeginMode2D(app.MakeCamera(shakeOffset));
    DrawRectangleGradientV(-24, kTopBarHeight - 24, kScreenWidth + 48, 584, {46, 58, 68, 255}, {64, 79, 90, 255});
    for (int i = 0; i < 4; ++i) {
        const float lx = 180.0f + static_cast<float>(i) * 306.0f;
        DrawTriangle({lx, static_cast<float>(kTopBarHeight)},
                     {lx - 170.0f, 610.0f}, {lx + 170.0f, 610.0f}, Fade(colors::kGold, 0.032f));
    }
    for (int x = 0; x < kScreenWidth; x += 120) {
        DrawLine(x, kTopBarHeight, x, 610, {76, 92, 104, 255});
        DrawLine(x + 2, kTopBarHeight, x + 2, 610, {48, 62, 73, 255});
    }
    DrawRectangle(-24, kTopBarHeight, kScreenWidth + 48, 12, {28, 34, 40, 255});
    DrawLine(-24, kTopBarHeight + 12, kScreenWidth + 24, kTopBarHeight + 12, {92, 102, 112, 255});

    DrawRectangle(-24, 610, kScreenWidth + 48, 94, {94, 70, 52, 255});
    DrawRectangle(-24, 610, kScreenWidth + 48, 7, {46, 42, 38, 255});
    DrawLine(-24, 646, kScreenWidth + 24, 646, {112, 84, 60, 255});
    for (int x = -300; x < 1550; x += 240) {
        DrawLine(x + 70, 617, x, 680, {76, 57, 44, 255});
    }

    UiText(app, cfg.subtitle.data(), 24, 76, 14, {168, 184, 194, 255});

    app.BeginLogicalScissor(0.0f, static_cast<float>(kTopBarHeight + 1),
                            static_cast<float>(kScreenWidth),
                            static_cast<float>(kScreenHeight - kTopBarHeight - kBottomBarHeight - 1));
    for (const Target& target : session.Targets()) {
        if (target.active) DrawRangeTarget(app, target);
    }
    for (const ShotRecord& shot : session.Shots()) {
        if (!shot.isHit) DrawRing({shot.x, shot.y}, 5.0f, 6.4f, 0, 360, 24, colors::kOrange);
    }
    for (const Particle& p : app.Vfx().Particles()) {
        const float alpha = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        if (p.isSquare) {
            DrawRectanglePro({p.pos.x, p.pos.y, p.size, p.size}, {p.size * 0.5f, p.size * 0.5f},
                             p.rotation, Fade(p.color, alpha));
        } else {
            DrawCircleV(p.pos, p.size * 0.5f, Fade(p.color, alpha));
        }
    }
    for (const ShellCasing& s : app.Vfx().Shells()) {
        const float alpha = std::clamp(s.life / 0.25f, 0.0f, 1.0f);
        DrawRectanglePro({s.pos.x, s.pos.y, s.isShotgunShell ? 12.0f : 9.0f, s.isShotgunShell ? 5.0f : 3.5f},
                         {5.0f, 2.0f}, s.angle, Fade(s.isShotgunShell ? Color{198, 54, 48, 255} : colors::kGold, alpha));
    }
    for (const FloatingPopup& f : app.Vfx().Popups()) {
        const float alpha = std::clamp(f.life / (f.maxLife * 0.5f), 0.0f, 1.0f);
        UiCentered(app, f.text.c_str(), f.pos.x + 1.0f, f.pos.y + 1.0f, f.fontSize, Fade(BLACK, 0.55f * alpha), true);
        UiCentered(app, f.text.c_str(), f.pos.x, f.pos.y, f.fontSize, Fade(f.color, alpha), true);
        if (!f.subtext.empty()) {
            UiCentered(app, f.subtext.c_str(), f.pos.x, f.pos.y + f.fontSize - 2.0f, 14.0f, Fade(colors::kGold, alpha), true);
        }
    }

    const float kick = app.Vfx().WeaponKick();
    const float gunAngle = 12.0f + kick * 10.0f - (session.IsReloading() ? 14.0f : 0.0f);
    const Vector2 gunPos{1112.0f + kick * 18.0f, 628.0f + kick * 12.0f + (session.IsReloading() ? 24.0f : 0.0f)};
    const Vector2 muzzlePos = UiGunSprite(app, app.SelectedGunIndex(), gunPos, 286.0f, 122.0f, gunAngle);
    if (app.Vfx().MuzzleFlash() > 0.0f) {
        const float flashScale = 0.75f + 0.5f * std::clamp(app.Vfx().MuzzleFlash() / 0.07f, 0.0f, 1.0f);
        DrawCircleV(muzzlePos, 26.0f * flashScale, Fade(colors::kOrange, 0.35f));
        DrawCircleV(muzzlePos, 17.0f * flashScale, Fade(colors::kGold, 0.65f));
        DrawCircleV(muzzlePos, 8.5f * flashScale, Fade(WHITE, 0.92f));
    }
    app.BeginViewportScissor();
    EndMode2D();
    BeginMode2D(app.MakeCamera());

    DrawRectangle(0, 0, kScreenWidth, kTopBarHeight, colors::kInset);
    DrawLine(0, kTopBarHeight, kScreenWidth, kTopBarHeight, Fade(colors::kBorder, 0.35f));
    const int dividers[5] = {196, 344, 488, 672, 858};
    for (int d : dividers) DrawLine(d, 10, d, 48, {52, 60, 68, 255});

    if (session.IsFreePractice()) std::snprintf(value, sizeof(value), "FREE / %.0fs", session.Elapsed());
    else std::snprintf(value, sizeof(value), "%.1fs", std::ceil(session.TimeLeft() * 10.0f) / 10.0f);
    HudMetric(app, "TIME LEFT", value, 22, !session.IsFreePractice() && session.TimeLeft() <= 15.0f ? colors::kOrange : colors::kGold);

    std::snprintf(value, sizeof(value), "%d", session.Hits());
    HudMetric(app, "HITS", value, 218, colors::kGreen);
    std::snprintf(value, sizeof(value), "%d", session.Misses());
    HudMetric(app, "MISSES", value, 366, colors::kOrange);
    HudMetric(app, "POINTS", FormatGroupedNumber(static_cast<int>(std::lround(app.DisplayScore()))).c_str(), 510, colors::kText);

    if (session.ShotsFired() == 0) std::snprintf(value, sizeof(value), "--");
    else std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(session.Accuracy()));
    HudMetric(app, "ACCURACY", value, 694, colors::kText);

    UiBold(app, gun.name.data(), 880, 6, 20, colors::kText);
    if (session.InfiniteAmmo()) {
        UiBold(app, "AMMO: INF", 880, 30, 15, colors::kGold);
    } else if (session.IsReloading()) {
        UiBold(app, "RELOADING...", 880, 30, 15, colors::kGold);
        DrawRectangleRounded({1000, 34, 130, 8}, 0.5f, 4, colors::kPanel);
        DrawRectangleRounded({1000, 34, 130.0f * session.ReloadProgress(), 8}, 0.5f, 4, colors::kGold);
    } else {
        std::snprintf(value, sizeof(value), "MAG %d / %d", session.AmmoInMag(), session.MagCapacity());
        UiBold(app, value, 880, 30, 15, session.AmmoInMag() <= 2 ? colors::kOrange : colors::kGreen);
    }
    if (session.CurrentStreak() >= 3) {
        std::snprintf(value, sizeof(value), "STREAK x%d", session.CurrentStreak());
        UiBold(app, value, 1146, 18, 18, colors::kGold);
    }

    const std::string liveTip = app.Instructor().VisibleMessage();
    UiInstructorBanner(app, {18, 613, 896, 62}, "LIVE COACH",
                       liveTip.c_str(), app.Instructor().Mood(),
                       !app.IsPaused() && app.Instructor().IsSpeaking());

    UiFooter(app, session.IsFreePractice()
        ? "LMB: Fire  |  R / RMB: Reload  |  1-6: Switch Gun  |  Enter: Finish  |  P/Esc: Pause"
        : "LMB: Fire  |  Hold: Auto  |  R / RMB: Reload  |  P / Esc: Pause");

    if (app.IsPaused()) {
        DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.65f));
        UiPanel({430, 175, 420, 345}, 0.05f, colors::kPanel, colors::kGold, 2.0f);
        UiCentered(app, "SESSION PAUSED", 640, 198, 28, colors::kGold, true);
        UiButton(app, "RESUME DRILL", App::PauseButtonRect(0), true, false, true);
        UiButton(app, "RESTART DRILL", App::PauseButtonRect(1), true, false, false);
        UiButton(app, app.Audio().IsSfxEnabled() ? "SOUND EFFECTS: ON" : "SOUND EFFECTS: OFF",
                 App::PauseButtonRect(2), true, false, false);
        UiButton(app, "ABORT TO MAIN MENU", App::PauseButtonRect(3), true, false, false);
    }
}

void DrawEndingScreen(const App& app) {
    DrawSlateBackground(app.Elapsed());
    DrawRing({640, 147}, 40, 42, 0, 360, 80, colors::kGold);
    DrawRing({640, 147}, 20, 21, 0, 360, 64, Fade(colors::kGold, 0.6f));
    DrawCircle(640, 147, 4, colors::kGold);
    UiCentered(app, "Thank You for Checking out my", 640, 232, 38, colors::kGold, true);
    UiCentered(app, "Shooting Range Simulator Game", 640, 278, 46, colors::kText, true);
    UiCentered(app, "Developed by Muhammad Aneeq Khan", 640, 341, 23, colors::kMuted, false);
    UiButton(app, "RETURN TO MAIN MENU", App::EndingButtonRect(0), true, false, true);
    UiButton(app, "QUIT", App::EndingButtonRect(1), true, false, false);
    UiCentered(app, "All scores are provisional. This is not a certified evaluation.", 640, 530, 19, colors::kMuted, false);
    UiFooter(app, "Enter: return to the main menu");
}

}  // namespace sr
