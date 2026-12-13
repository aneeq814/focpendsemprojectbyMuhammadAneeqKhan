#include "ui.hpp"
#include "raymath.h"

#include <cmath>
#include <cstdio>

namespace sr {

namespace {

void DrawSlateBackground(float elapsed) {
    DrawRectangleGradientV(0, 0, kScreenWidth, kScreenHeight, {16, 22, 29, 255}, {9, 13, 18, 255});
    for (int x = 0; x < kScreenWidth; x += 80) DrawLine(x, 0, x, kScreenHeight, {22, 29, 36, 255});
    for (int y = 0; y < kScreenHeight; y += 80) DrawLine(0, y, kScreenWidth, y, {18, 24, 31, 255});
    DrawLine(0, static_cast<int>(std::fmod(elapsed * 28.0f, static_cast<float>(kScreenHeight))),
             kScreenWidth, static_cast<int>(std::fmod(elapsed * 28.0f, static_cast<float>(kScreenHeight))), Fade(colors::kGold, 0.04f));
}

void DrawStatBar(const App& app, const char* label, const char* val, float x, float y, float ratio, Color col) {
    const float kBarW = 184.0f;
    UiText(app, label, x, y, 16.0f, colors::kMuted);
    UiText(app, val, x + kBarW - MeasureTextEx(app.RegularFont(), val, 15.0f, 0.5f).x, y, 15.0f, colors::kText);
    DrawRectangleRounded({x, y + 18.0f, kBarW, 10.0f}, 0.5f, 4, colors::kInset);
    DrawRectangleRounded({x, y + 18.0f, kBarW * ClampFloat(ratio, 0.0f, 1.0f), 10.0f}, 0.5f, 4, col);
}

void DrawCornerBrackets(Rectangle r, float len, float thick, Color col) {
    float x1 = r.x, y1 = r.y, x2 = r.x + r.width, y2 = r.y + r.height;
    DrawLineEx({x1, y1}, {x1 + len, y1}, thick, col); DrawLineEx({x1, y1}, {x1, y1 + len}, thick, col);
    DrawLineEx({x2, y1}, {x2 - len, y1}, thick, col); DrawLineEx({x2, y1}, {x2, y1 + len}, thick, col);
    DrawLineEx({x1, y2}, {x1 + len, y2}, thick, col); DrawLineEx({x1, y2}, {x1, y2 - len}, thick, col);
    DrawLineEx({x2, y2}, {x2 - len, y2}, thick, col); DrawLineEx({x2, y2}, {x2, y2 - len}, thick, col);
}

void DrawSmallSquareBtn(const App& app, Rectangle r, const char* label, float fontSize, float yOff, Color hoverCol) {
    bool hover = CheckCollisionPointRec(app.Mouse(), r);
    DrawRectangleRounded(r, 0.25f, 8, hover ? hoverCol : colors::kInset);
    DrawRectangleRoundedLinesEx(r, 0.25f, 8, 1.2f, hover ? hoverCol : Fade(colors::kBorder, 0.5f));
    UiCentered(app, label, r.x + r.width * 0.5f, r.y + yOff, fontSize, hover ? colors::kBg : colors::kText, true);
}

void DrawCircularLogo(const Texture2D& tex, Vector2 center, float size, Color ringColor) {
    DrawCircleV({center.x + 3.0f, center.y + 5.0f}, size * 0.5f, Fade(BLACK, 0.42f));
    DrawRing(center, size * 0.5f - 0.5f, size * 0.5f + 2.0f, 0.0f, 360.0f, 72, ringColor);
    DrawTexturePro(tex, {0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)},
                   {center.x, center.y, size, size}, {size * 0.5f, size * 0.5f}, 0.0f, WHITE);
}

void DrawRangeTarget(const App& app, const Target& target) {
    float radius = target.radius * UiEaseOutBack(target.spawnProgress);
    if (!app.HasTexture(TEX_TARGET)) return;
    const Texture2D& tex = app.GetTexture(TEX_TARGET);
    float aspect = static_cast<float>(tex.width) / ((tex.height > 1) ? static_cast<float>(tex.height) : 1.0f);
    float dstH = radius * 2.85f, dstW = dstH * aspect;
    Rectangle dst = {target.x - dstW * 0.503f, target.y - dstH * 0.649f, dstW, dstH};
    Rectangle src = {0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};

    DrawLineEx({target.x, static_cast<float>(kTopBarHeight)}, {target.x, dst.y + 4.0f}, 1.5f, Fade(BLACK, 0.32f));
    DrawRectangle(static_cast<int>(target.x - 10), static_cast<int>(dst.y - 3), 20, 6, {48, 52, 56, 255});
    DrawTexturePro(tex, src, {dst.x + 4.0f, dst.y + 6.0f, dst.width, dst.height}, {0, 0}, 0.0f, Fade(BLACK, 0.34f));

    Color tint = target.isHit ? Color{155, 255, 180, 255} : (target.isBonus ? Color{255, 228, 145, 255} : WHITE);
    DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, tint);

    float bLen = ClampFloat(dst.width * 0.22f, 10.0f, 18.0f);
    Rectangle box = {dst.x - 4.0f, dst.y - 4.0f, dst.width + 8.0f, dst.height + 8.0f};
    if (target.isBonus && !target.isHit) {
        DrawCornerBrackets(box, bLen, 2.5f, colors::kGold);
        UiCentered(app, "BONUS x3", target.x, dst.y - 22.0f, 15.0f, colors::kGold, true);
    }
    if (target.isHit) {
        DrawCornerBrackets(box, bLen, 3.0f, target.isHeadshot ? colors::kGold : colors::kGreen);
        DrawCircleV({target.hitX, target.hitY}, 5.2f, {218, 210, 188, 255});
        DrawCircleV({target.hitX, target.hitY}, 3.4f, {18, 20, 19, 255});
    } else {
        float ratio = ClampFloat(target.timeRemaining / target.maxLifetime, 0.0f, 1.0f);
        DrawRectangleRec({dst.x, dst.y + dst.height + 5.0f, dst.width, 4.5f}, colors::kInset);
        DrawRectangleRec({dst.x, dst.y + dst.height + 5.0f, dst.width * ratio, 4.5f},
                         (ratio <= 0.30f) ? Color{241, 103, 60, 255} : colors::kGreen);
    }
}

void HudMetric(const App& app, const char* label, const char* value, float x, Color color) {
    UiText(app, label, x, 6.0f, 12.5f, colors::kMuted);
    UiBold(app, value, x, 21.0f, 25.0f, color);
}

std::string FitTextWithEllipsis(const Font& font, const std::string& text, float fontSize, float spacing, float maxWidth) {
    if (maxWidth <= 0.0f || text.empty()) return "";
    if (MeasureTextEx(font, text.c_str(), fontSize, spacing).x <= maxWidth) return text;
    std::string out = text;
    while (out.size() > 1) {
        out.pop_back();
        std::string cand = out + "...";
        if (MeasureTextEx(font, cand.c_str(), fontSize, spacing).x <= maxWidth) return cand;
    }
    return "...";
}

void DrawMainLeaderboard(const App& app) {
    Rectangle lb = App::MainLeaderboardRect();
    DrawRectangleRounded({lb.x - 4.0f, lb.y - 4.0f, lb.width + 8.0f, lb.height + 8.0f}, 0.025f, 16, Fade(colors::kGold, 0.05f));
    DrawRectangleRounded({lb.x + 6.0f, lb.y + 10.0f, lb.width, lb.height}, 0.025f, 16, Fade(BLACK, 0.45f));
    DrawRectangleRec(lb, Fade(Color{15, 20, 27, 255}, 0.88f));
    DrawRectangleRec({lb.x + 1.0f, lb.y + 1.0f, lb.width - 2.0f, 66.0f}, Fade(Color{24, 32, 41, 255}, 0.85f));

    DrawRectangle(static_cast<int>(lb.x + 16.0f), static_cast<int>(lb.y + 22.0f), 20, 3, colors::kGold);
    UiBold(app, "LEADERBOARD", lb.x + 44.0f, lb.y + 12.0f, 23.0f, colors::kGold);
    UiText(app, "TOP 10 HIGHEST SCORES", lb.x + 16.0f, lb.y + 41.0f, 13.5f, colors::kMuted);

    Rectangle badge = {lb.x + lb.width - 74.0f, lb.y + 15.0f, 58.0f, 22.0f};
    DrawRectangleRounded(badge, 0.4f, 8, Fade(colors::kGold, 0.14f));
    DrawRectangleRoundedLinesEx(badge, 0.4f, 8, 1.0f, Fade(colors::kGold, 0.48f));
    UiCentered(app, "TOP 10", badge.x + badge.width * 0.5f, badge.y + 4.5f, 12.5f, colors::kGold, true);

    DrawLine(static_cast<int>(lb.x + 12.0f), static_cast<int>(lb.y + 67.0f),
             static_cast<int>(lb.x + lb.width - 12.0f), static_cast<int>(lb.y + 67.0f), Fade(colors::kBorder, 0.32f));

    UiBold(app, "#", lb.x + 28.0f, lb.y + 74.0f, 13.0f, colors::kMuted);
    UiBold(app, "PLAYER", lb.x + 58.0f, lb.y + 74.0f, 13.0f, colors::kMuted);
    float scoreHdrW = MeasureTextEx(app.BoldFont(), "SCORE", 13.0f, 0.6f).x;
    UiBold(app, "SCORE", lb.x + lb.width - 22.0f - scoreHdrW, lb.y + 74.0f, 13.0f, colors::kMuted);
    DrawLine(static_cast<int>(lb.x + 12.0f), static_cast<int>(lb.y + 93.0f),
             static_cast<int>(lb.x + lb.width - 12.0f), static_cast<int>(lb.y + 93.0f), Fade(colors::kBorder, 0.24f));

    const LeaderboardEntry* entries = app.History().Leaderboard();
    int count = app.History().LeaderboardCount();
    const Color kSilver = {206, 218, 230, 255};
    const Color kBronze = {228, 152, 86, 255};

    for (int i = 0; i < kLeaderboardSize; ++i) {
        Rectangle row = {lb.x + 12.0f, lb.y + 100.0f + i * 45.0f, lb.width - 24.0f, 40.0f};
        char rankBuf[8];
        std::snprintf(rankBuf, sizeof(rankBuf), "#%d", i + 1);
        Rectangle pill = {row.x + 6.0f, row.y + 8.0f, 34.0f, 24.0f};

        if (i < count) {
            bool topThree = (i < 3);
            Color accent = (i == 0) ? colors::kGold : ((i == 1) ? kSilver : ((i == 2) ? kBronze : colors::kMuted));
            Color rowFill = (i == 0) ? Fade(colors::kGold, 0.14f)
                          : (i == 1) ? Fade(kSilver, 0.10f)
                          : (i == 2) ? Fade(kBronze, 0.10f)
                          : ((i % 2 == 0) ? Fade(colors::kPanel, 0.56f) : Fade(colors::kInset, 0.68f));
            Color rowBorder = topThree ? Fade(accent, 0.42f) : Fade(colors::kBorder, 0.20f);

            DrawRectangleRounded(row, 0.18f, 8, rowFill);
            DrawRectangleRoundedLinesEx(row, 0.18f, 8, topThree ? 1.2f : 1.0f, rowBorder);

            DrawRectangleRounded(pill, 0.35f, 8, topThree ? accent : Fade(colors::kInset, 0.85f));
            if (!topThree) DrawRectangleRoundedLinesEx(pill, 0.35f, 8, 1.0f, Fade(colors::kBorder, 0.30f));
            UiCentered(app, rankBuf, pill.x + pill.width * 0.5f, pill.y + 4.5f, 14.5f, topThree ? colors::kBg : colors::kMuted, true);

            std::string scoreStr = FormatGroupedNumber(entries[i].score);
            float scoreW = MeasureTextEx(app.BoldFont(), scoreStr.c_str(), 18.0f, 0.6f).x;
            float scoreX = row.x + row.width - 10.0f - scoreW;
            UiBold(app, scoreStr.c_str(), scoreX, row.y + 11.0f, 18.0f, (i == 0) ? colors::kGold : colors::kText);

            float nameX = row.x + 48.0f;
            float maxNameW = scoreX - nameX - 10.0f;
            const Font& nameFont = topThree ? app.BoldFont() : app.RegularFont();
            float nameSpacing = topThree ? 0.6f : 0.5f;
            std::string fitted = FitTextWithEllipsis(nameFont, entries[i].name, 17.5f, nameSpacing, maxNameW);
            if (topThree) UiBold(app, fitted.c_str(), nameX, row.y + 11.0f, 17.5f, colors::kText);
            else UiText(app, fitted.c_str(), nameX, row.y + 11.0f, 17.5f, colors::kText);
        } else {
            DrawRectangleRounded(row, 0.18f, 8, Fade(colors::kInset, 0.42f));
            DrawRectangleRoundedLinesEx(row, 0.18f, 8, 1.0f, Fade(colors::kBorder, 0.12f));
            UiCentered(app, rankBuf, pill.x + pill.width * 0.5f, pill.y + 4.5f, 14.0f, Fade(colors::kMuted, 0.42f), true);
            UiText(app, "---", row.x + 48.0f, row.y + 11.0f, 16.5f, Fade(colors::kMuted, 0.35f));
            float dashW = MeasureTextEx(app.RegularFont(), "--", 16.5f, 0.5f).x;
            UiText(app, "--", row.x + row.width - 10.0f - dashW, row.y + 11.0f, 16.5f, Fade(colors::kMuted, 0.35f));
        }
    }

    DrawLine(static_cast<int>(lb.x + 12.0f), static_cast<int>(lb.y + 554.0f),
             static_cast<int>(lb.x + lb.width - 12.0f), static_cast<int>(lb.y + 554.0f), Fade(colors::kBorder, 0.25f));
    if (count == 0) {
        UiCentered(app, "Complete an Evaluation to claim #1!", lb.x + lb.width * 0.5f, lb.y + 564.0f, 14.5f, colors::kGold, true);
    } else {
        UiCentered(app, "Ranked by highest evaluation score", lb.x + lb.width * 0.5f, lb.y + 565.0f, 13.5f, colors::kMuted, false);
    }

    DrawRectangleLinesEx(lb, 1.5f, Fade(colors::kBorder, 0.55f));
    DrawCornerBrackets({lb.x - 1.0f, lb.y - 1.0f, lb.width + 2.0f, lb.height + 2.0f}, 18.0f, 2.4f, colors::kGold);
}

void DrawSettingsModal(const App& app) {
    DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.72f));
    Rectangle modal = App::SettingsModalRect();
    UiPanel(modal, 0.04f, colors::kPanel, colors::kGold, 2.0f);

    if (app.HasTexture(TEX_SETTINGS_ICON)) {
        const Texture2D& g = app.GetTexture(TEX_SETTINGS_ICON);
        DrawTexturePro(g, {0, 0, static_cast<float>(g.width), static_cast<float>(g.height)},
                       {modal.x + 42.0f, modal.y + 30.0f, 28.0f, 28.0f}, {14.0f, 14.0f}, std::fmod(app.Elapsed() * 22.0f, 360.0f), colors::kGold);
    }
    UiBold(app, "GAME SETTINGS", modal.x + 66.0f, modal.y + 17.0f, 25.0f, colors::kGold);
    DrawSmallSquareBtn(app, App::SettingsCloseXRect(), "X", 18.0f, 6.0f, colors::kOrange);
    DrawLine(static_cast<int>(modal.x + 28), static_cast<int>(modal.y + 56), static_cast<int>(modal.x + modal.width - 28), static_cast<int>(modal.y + 56), Fade(colors::kBorder, 0.35f));

    const char* labels[3] = {"Master Volume", "Music Volume", "Sound Effects (SFX)"};
    float vals[3] = {app.Audio().MasterVolume(), app.Audio().MusicVolume(), app.Audio().SfxVolume()};
    bool muted[3] = {false, app.Audio().IsMusicMuted(), !app.Audio().IsSfxEnabled()};
    Color cols[3] = {colors::kGold, colors::kGreen, colors::kBlue};

    for (int row = 0; row < 3; ++row) {
        Rectangle mBtn = App::SettingsSliderMinusRect(row), tr = App::SettingsSliderTrackRect(row), pBtn = App::SettingsSliderPlusRect(row);
        float v = ClampFloat(vals[row], 0.0f, 1.0f);
        Color fillCol = muted[row] ? Fade(colors::kMuted, 0.55f) : cols[row];
        UiBold(app, labels[row], mBtn.x, mBtn.y - 24.0f, 17.0f, colors::kText);
        if (muted[row]) UiBold(app, "(MUTED)", mBtn.x + MeasureTextEx(app.BoldFont(), labels[row], 17.0f, 0.6f).x + 10.0f, mBtn.y - 22.0f, 14.0f, colors::kOrange);

        char pct[16];
        std::snprintf(pct, sizeof(pct), "%d%%", static_cast<int>(std::lround(v * 100.0f)));
        UiBold(app, pct, pBtn.x + pBtn.width - MeasureTextEx(app.BoldFont(), pct, 17.0f, 0.6f).x, mBtn.y - 24.0f, 17.0f, muted[row] ? colors::kMuted : colors::kGold);

        DrawSmallSquareBtn(app, mBtn, "-", 21.0f, 3.0f, colors::kGold);
        DrawRectangleRounded(tr, 0.5f, 8, colors::kInset);
        DrawRectangleRoundedLinesEx(tr, 0.5f, 8, 1.0f, Fade(colors::kBorder, 0.35f));
        if (v > 0.005f) DrawRectangleRounded({tr.x, tr.y, (tr.width * v > 10.0f) ? tr.width * v : 10.0f, tr.height}, 0.5f, 8, fillCol);

        bool active = (app.ActiveSettingsSlider() == row) || CheckCollisionPointRec(app.Mouse(), {tr.x - 6, tr.y - 8, tr.width + 12, tr.height + 16});
        Vector2 thumb = {tr.x + tr.width * v, tr.y + tr.height * 0.5f};
        float rad = active ? 10.5f : 9.0f;
        DrawCircleV({thumb.x + 1.0f, thumb.y + 2.0f}, rad, Fade(BLACK, 0.4f));
        DrawCircleV(thumb, rad, colors::kText);
        DrawRing(thumb, rad - 2.2f, rad, 0.0f, 360.0f, 32, active ? colors::kGold : fillCol);
        DrawSmallSquareBtn(app, pBtn, "+", 21.0f, 3.0f, colors::kGold);
    }

    DrawLine(static_cast<int>(modal.x + 28), 380, static_cast<int>(modal.x + modal.width - 28), 380, Fade(colors::kBorder, 0.30f));
    UiPillButton(app, !app.Audio().IsMusicMuted() ? "MUSIC: ENABLED" : "MUSIC: MUTED", App::SettingsToggleRect(0), !app.Audio().IsMusicMuted());
    UiPillButton(app, app.Audio().IsSfxEnabled() ? "SFX: ENABLED" : "SFX: DISABLED", App::SettingsToggleRect(1), app.Audio().IsSfxEnabled());
    UiPillButton(app, app.IsFullscreenMode() ? "DISPLAY: FULLSCREEN" : "DISPLAY: WINDOWED", App::SettingsToggleRect(2), app.IsFullscreenMode());
    UiPillButton(app, app.InfiniteAmmoPref() ? "AMMO: INFINITE" : "AMMO: TACTICAL RELOAD", App::SettingsToggleRect(3), app.InfiniteAmmoPref());
    UiCentered(app, "Preferences save automatically  |  Press Esc or click outside to close", modal.x + modal.width * 0.5f, 502.0f, 14.5f, colors::kMuted, false);
    DrawLine(static_cast<int>(modal.x + 28), 530, static_cast<int>(modal.x + modal.width - 28), 530, Fade(colors::kBorder, 0.30f));
    UiButton(app, "RESET DEFAULTS", App::SettingsResetRect(), true, false, false);
    UiButton(app, "SAVE & CLOSE", App::SettingsDoneRect(), true, false, true);
}

}  // namespace

void DrawMainMenu(const App& app) {
    const char* labels[4] = {"Start Evaluation", "How to Play?", "Free Practice", "Quit (I cannot handle a weapon :) I am afraid)"};
    if (app.HasMenuVideoTexture()) {
        UiDrawTextureCover(app.MenuVideoTexture(), {0, 0, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)}, 0.5f);
        DrawRectangleGradientH(0, 0, 560, kScreenHeight, Fade(Color{8, 12, 18, 255}, 0.78f), Fade(Color{8, 12, 18, 255}, 0.32f));
        DrawRectangle(560, 0, kScreenWidth - 560, kScreenHeight, Fade(Color{8, 12, 18, 255}, 0.32f));
        DrawRectangleGradientV(0, 620, kScreenWidth, 100, Fade(Color{8, 12, 18, 255}, 0.0f), Fade(Color{8, 12, 18, 255}, 0.68f));
    } else {
        DrawSlateBackground(app.Elapsed());
    }

    DrawRectangle(38, 50, 28, 3, colors::kGold);
    UiBold(app, "FOCP END SEMESTER PROJECT", 76, 42, 15.5f, colors::kGold);
    UiText(app, "VIRTUAL FIREARM PRE-SCREENING", 38, 96, 19.5f, colors::kMuted);
    UiBold(app, "SHOOTING RANGE", 36, 132, 58, colors::kText);
    UiBold(app, "SIMULATOR GAME", 38, 194, 40, colors::kGold);

    if (app.HasTexture(TEX_CLUB_LOGO))
        DrawCircularLogo(app.GetTexture(TEX_CLUB_LOGO), app.HasTexture(TEX_ANEEQ_LOGO) ? Vector2{342, 74} : Vector2{430, 74}, 78.0f, Fade(colors::kGold, 0.45f));
    if (app.HasTexture(TEX_ANEEQ_LOGO))
        DrawCircularLogo(app.GetTexture(TEX_ANEEQ_LOGO), {430, 74}, 78.0f, Fade(colors::kText, 0.42f));

    for (int i = 0; i < 4; ++i) UiButton(app, labels[i], App::MainButtonRect(i), true, app.MenuFocus() == i, i == 0);

    if (app.History().PersonalBestScore() > 0) {
        char pbBuf[96];
        std::snprintf(pbBuf, sizeof(pbBuf), "Personal Best: %s pts  (%lu completed runs)",
                      FormatGroupedNumber(app.History().PersonalBestScore()).c_str(), app.History().TotalRunsCompleted());
        UiBold(app, pbBuf, 38, 550, 18, colors::kGreen);
    } else {
        UiText(app, "60-second evaluation  /  1,000 points to pass", 38, 550, 18.5f, colors::kMuted);
    }
    UiText(app, "F / F11: Fullscreen  |  Settings (top-right) for audio & display", 38, 584, 15, colors::kMuted);

    DrawMainLeaderboard(app);

    if (app.HasTexture(TEX_INSTRUCTOR)) {
        Rectangle frame = {840, 34, 352, 594}, art = {844, 38, 344, 586};
        DrawRectangleRounded({frame.x - 5, frame.y - 5, frame.width + 10, frame.height + 10}, 0.025f, 16, Fade(colors::kGold, 0.06f));
        DrawRectangleRounded({frame.x + 8, frame.y + 12, frame.width, frame.height}, 0.025f, 16, Fade(BLACK, 0.50f));
        DrawRectangleRec(frame, {18, 24, 31, 255});
        UiDrawTextureCover(app.GetTexture(TEX_INSTRUCTOR), art, 0.25f);

        DrawRectangleGradientV(static_cast<int>(art.x), static_cast<int>(art.y), static_cast<int>(art.width), 42, Fade(Color{10, 14, 19, 255}, 0.45f), Fade(Color{10, 14, 19, 255}, 0.0f));
        int scrim = static_cast<int>(art.y + art.height) - 144;
        DrawRectangleGradientV(static_cast<int>(art.x), scrim, static_cast<int>(art.width), 72, Fade(Color{10, 14, 19, 255}, 0.0f), Fade(Color{10, 14, 19, 255}, 0.74f));
        DrawRectangleGradientV(static_cast<int>(art.x), scrim + 72, static_cast<int>(art.width), 72, Fade(Color{10, 14, 19, 255}, 0.74f), Fade(Color{10, 14, 19, 255}, 0.94f));

        Rectangle badge = {art.x + 14, art.y + 14, 184, 26};
        DrawRectangleRounded(badge, 0.4f, 10, Fade(Color{12, 17, 23, 255}, 0.78f));
        DrawRectangleRoundedLinesEx(badge, 0.4f, 10, 1.0f, Fade(colors::kGold, 0.45f));
        DrawCircleV({badge.x + 14, badge.y + 13}, 4.0f, Fade(colors::kGreen, 0.65f + 0.35f * std::sin(app.Elapsed() * 3.5f)));
        UiBold(app, "INSTRUCTOR ON DUTY", badge.x + 26, badge.y + 6, 13.5f, colors::kText);

        float tx = art.x + 18.0f, by = art.y + art.height;
        DrawRectangle(static_cast<int>(tx), static_cast<int>(by - 96), 24, 3, colors::kGold);
        UiBold(app, "INSTRUCTOR ANEEQ", tx + 32, by - 106, 22, colors::kGold);
        UiText(app, "RANGE OFFICER  |  EVALUATION LEAD", tx, by - 76, 13.0f, {194, 205, 216, 255});
        UiWrapped(app, "Ready to qualify? I'll guide you from the armory to the firing line.", {tx, by - 54, art.width - 36, 44}, 15.0f, 18.5f, colors::kText);
        DrawRectangleLinesEx(art, 1.0f, Fade(BLACK, 0.50f));
        DrawRectangleLinesEx(frame, 1.5f, Fade(colors::kBorder, 0.55f));
        DrawCornerBrackets({frame.x - 1, frame.y - 1, frame.width + 2, frame.height + 2}, 20.0f, 2.6f, colors::kGold);
    }

    DrawLine(38, 660, 1242, 660, Fade(colors::kBorder, 0.3f));
    UiCentered(app, "\xC2\xA9 Copyright Reserved By Respective Owner Muhammad Aneeq Khan.", 640, 677, 20, colors::kGold, false);

    Rectangle gearBtn = App::MainSettingsIconRect();
    bool gHover = !app.IsSettingsOpen() && CheckCollisionPointRec(app.Mouse(), gearBtn), gAct = app.IsSettingsOpen();
    UiPanel(gearBtn, 0.24f, (gHover || gAct) ? colors::kPanelHi : colors::kPanel, (gHover || gAct) ? colors::kGold : Fade(colors::kBorder, 0.55f), (gHover || gAct) ? 2.0f : 1.2f);
    Vector2 gc = {gearBtn.x + gearBtn.width * 0.5f, gearBtn.y + gearBtn.height * 0.5f};
    if (app.HasTexture(TEX_SETTINGS_ICON)) {
        const Texture2D& gt = app.GetTexture(TEX_SETTINGS_ICON);
        DrawTexturePro(gt, {0, 0, static_cast<float>(gt.width), static_cast<float>(gt.height)},
                       {gc.x, gc.y, 38, 38}, {19, 19}, (gHover || gAct) ? std::fmod(app.Elapsed() * 38.0f, 360.0f) : 0.0f,
                       (gHover || gAct) ? Color{255, 232, 160, 255} : WHITE);
    }
    UiCentered(app, "SETTINGS", gc.x, gearBtn.y + gearBtn.height + 5.0f, 11.5f, (gHover || gAct) ? colors::kGold : colors::kMuted, true);
    if (app.IsSettingsOpen()) DrawSettingsModal(app);
}

void DrawHowToPlay(const App& app) {
    const char* headings[4] = {"01  /  CHOOSE A DRILL & WEAPON", "02  /  AIM, FIRE & RELOAD", "03  /  READ THE TARGETS", "04  /  SCORING & STREAKS"};
    const char* body[4] = {
        "Accept the 5 acknowledgments, enter your name, then choose Evaluation (60s), Rapid (60s), or Precision (90s); or launch Free Practice directly from the Main Menu.",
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
        UiBold(app, headings[i], 112, 172.0f + i * 108.0f, 20, colors::kGold);
        UiWrapped(app, body[i], {112, 202.0f + i * 108.0f, 625, 70}, 18, 22, colors::kText);
    }
    if (app.HasTexture(TEX_TARGET)) {
        const Texture2D& tex = app.GetTexture(TEX_TARGET);
        float pw = 222.0f * (static_cast<float>(tex.width) / ((tex.height > 1) ? static_cast<float>(tex.height) : 1.0f));
        Rectangle src = {0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)};
        Rectangle dst = {990.0f - pw * 0.5f, 171.0f, pw, 222.0f};
        DrawTexturePro(tex, src, {dst.x + 4, dst.y + 6, dst.width, dst.height}, {0, 0}, 0.0f, Fade(BLACK, 0.36f));
        DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, WHITE);
    }
    UiCentered(app, "BONUS x3", 990, 408, 24, colors::kGold, true);
    UiWrapped(app, "20% of targets are bonuses: they zigzag, bounce and shrink. Their timer turns orange-red in its final 30%.", {812, 447, 355, 83}, 18, 22, colors::kText);
    UiWrapped(app, "Bar clicks are ignored. Expired targets are not misses. Remaining targets at 0.0s are not expired.", {812, 534, 355, 70}, 16.5f, 20, colors::kMuted);
    UiText(app, "Results: R = Retry  /  N = Next Drill  /  Esc = Menu  /  M = Mute  /  Space = Skip Reveal", 90, 645, 19, colors::kMuted);
    UiButton(app, "BACK", {1020, 635, 155, 45}, true, false, false);
    UiFooter(app, "Enter or Esc: return to the main menu");
}

void DrawTermsAndName(const App& app) {
    bool allChecked = AllTermsChecked(app.TermsChecked());
    bool ready = allChecked && HasPlayerName(app.PlayerName());
    int accepted = 0;
    char buf[80];
    Rectangle nameRect = App::NameInputRect();
    DrawSlateBackground(app.Elapsed());
    UiBold(app, "EVALUATION TERMS & CONDITIONS", 140, 42, 33, colors::kGold);
    UiText(app, "Read and accept each acknowledgment. All five are required.", 140, 84, 19, colors::kMuted);

    const bool* checkedArr = app.TermsChecked();
    for (int i = 0; i < kTermCount; ++i) {
        Rectangle row = App::TermsRowRect(i), box = {row.x + 12, row.y + 12, 26, 26};
        bool checked = checkedArr[i];
        DrawRectangleRounded(row, 0.14f, 6, CheckCollisionPointRec(app.Mouse(), row) ? Color{35, 43, 51, 255} : Color{23, 29, 35, 255});
        if (app.TermsFocus() == i) DrawRectangleRoundedLinesEx(row, 0.14f, 6, 1.2f, Fade(colors::kGold, 0.65f));
        DrawRectangleRounded(box, 0.2f, 4, checked ? colors::kGold : colors::kInset);
        DrawRectangleRoundedLinesEx(box, 0.2f, 4, 1.5f, checked ? colors::kGold : colors::kBorder);
        if (checked) {
            DrawLineEx({box.x + 6, box.y + 13}, {box.x + 11, box.y + 19}, 2.5f, colors::kBg);
            DrawLineEx({box.x + 11, box.y + 19}, {box.x + 21, box.y + 7}, 2.5f, colors::kBg);
            ++accepted;
        }
        UiBold(app, kTermsTitles[i], row.x + 54, row.y + 5, 18, colors::kText);
        UiWrapped(app, kTermsText[i], {row.x + 54, row.y + 29, 941, 40}, 17, 19, colors::kMuted);
    }

    std::snprintf(buf, sizeof(buf), "%d of %d acknowledgments accepted", accepted, kTermCount);
    UiText(app, buf, 140, 505, 19, allChecked ? colors::kGreen : colors::kMuted);
    UiButton(app, allChecked ? "DESELECT ALL" : "SELECT ALL", App::TermsSelectAllRect(), true, app.TermsFocus() == App::kTermsFocusSelectAll, !allChecked);

    UiPanel(nameRect, 0.14f, colors::kPanel, (app.TermsFocus() == App::kTermsFocusName) ? colors::kGold : colors::kBorder, 1.5f);
    UiText(app, "Enter Trainee Name:", 160, nameRect.y + 10.0f, 17, colors::kGold);
    if (!app.PlayerName().empty()) UiText(app, app.PlayerName().c_str(), 160, nameRect.y + 36.0f, 25, colors::kText);
    else UiText(app, "Your name (up to 24 characters)", 160, nameRect.y + 39.0f, 20, Fade(colors::kMuted, 0.65f));
    if (app.TermsFocus() == App::kTermsFocusName && std::fmod(app.Elapsed(), 1.0f) < 0.55f)
        DrawRectangle(static_cast<int>(160.0f + MeasureTextEx(app.RegularFont(), app.PlayerName().c_str(), 25, 0.5f).x) + 2, static_cast<int>(nameRect.y) + 40, 2, 22, colors::kGold);
    std::snprintf(buf, sizeof(buf), "%d / 24", static_cast<int>(app.PlayerName().size()));
    UiText(app, buf, 690, nameRect.y + 11.0f, 16, colors::kMuted);

    UiButton(app, ready ? "PROCEED TO ARMORY >>" : "CHECK ALL & ENTER NAME", App::ProceedButtonRect(), ready, app.TermsFocus() == App::kTermsFocusProceed, ready);
    UiPillButton(app, !app.Audio().IsMusicMuted() ? "MUSIC: ON (M)" : "MUSIC: OFF (M)", App::TermsMusicToggleRect(), !app.Audio().IsMusicMuted());
    UiPillButton(app, app.Audio().IsSfxEnabled() ? "SFX: ON (V)" : "SFX: OFF (V)", App::TermsSfxToggleRect(), app.Audio().IsSfxEnabled());

    std::string tip = InstructorCoach::TermsGuidance(accepted, HasPlayerName(app.PlayerName()), app.PlayerName());
    UiInstructorBanner(app, {646, 18, 502, 82}, "EVALUATION BRIEFING", tip.c_str(), ready ? MOOD_PROUD : MOOD_ENCOURAGING, false);
    UiFooter(app, "Tab: focus   |   Space: check   |   Enter: proceed when ready   |   Esc: back");
}

void DrawGunVault(const App& app) {
    if (app.HasTexture(TEX_GUN_VAULT_BG)) {
        UiDrawTextureCover(app.GetTexture(TEX_GUN_VAULT_BG), {0, 0, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)}, 0.5f);
        DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(Color{8, 12, 17, 255}, 0.28f));
        DrawRectangleGradientV(0, 0, kScreenWidth, 72, Fade(Color{8, 12, 17, 255}, 0.58f), Fade(Color{8, 12, 17, 255}, 0.0f));
        DrawRectangleGradientV(0, 600, kScreenWidth, 120, Fade(Color{8, 12, 17, 255}, 0.0f), Fade(Color{8, 12, 17, 255}, 0.62f));
    } else {
        DrawSlateBackground(app.Elapsed());
    }

    if (app.IsFreePracticeMode()) {
        UiPillButton(app, GetDrillConfig(DRILL_FREE_PRACTICE).shortLabel, App::VaultModePillRect(0), true);
        UiText(app, "UNTIMED OPEN BAY  |  1-6 SWITCHES WEAPON IN-RANGE", 206.0f, 23.0f, 15.0f, colors::kMuted);
    } else {
        const DrillMode evalModes[3] = {DRILL_EVALUATION, DRILL_RAPID, DRILL_PRECISION};
        for (int i = 0; i < 3; ++i) {
            UiPillButton(app, GetDrillConfig(evalModes[i]).shortLabel, App::VaultModePillRect(i), app.SelectedDrill() == evalModes[i]);
        }
    }
    UiPillButton(app, !app.Audio().IsMusicMuted() ? "MUSIC: ON (M)" : "MUSIC: OFF (M)", App::VaultMusicToggleRect(), !app.Audio().IsMusicMuted());
    UiPillButton(app, app.Audio().IsSfxEnabled() ? "SFX: ON (V)" : "SFX: OFF (V)", App::VaultSfxToggleRect(), app.Audio().IsSfxEnabled());
    UiPillButton(app, app.InfiniteAmmoPref() ? "INFINITE AMMO: ON" : "TACTICAL RELOAD", App::VaultInfiniteAmmoRect(), app.InfiniteAmmoPref());

    // 2D Array + Nested Loops (Lectures 13 & 31): 2 rows x 3 columns Armory weapon grid
    const int kVaultGrid[2][3] = {{0, 1, 2}, {3, 4, 5}};
    int previewGun = app.SelectedGunIndex();
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            int i = kVaultGrid[row][col];
            Rectangle card = App::VaultCardRect(i);
            const Gun& gun = kGuns[i];
            bool sel = (i == app.SelectedGunIndex()), hov = CheckCollisionPointRec(app.Mouse(), card);
            if (hov) previewGun = i;
            char val[32];

            Color fill = app.HasTexture(TEX_GUN_VAULT_BG) ? Fade(sel ? colors::kPanelHi : colors::kPanel, sel ? 0.80f : 0.72f) : (sel ? colors::kPanelHi : colors::kPanel);
            UiPanel(card, 0.05f, fill, sel ? colors::kGold : (hov ? colors::kMuted : Fade(colors::kBorder, 0.5f)), sel ? 2.5f : 1.5f);
            if (sel) UiCentered(app, "SELECTED", card.x + card.width * 0.5f, card.y + 8, 15, colors::kGold, true);
            else UiText(app, gun.roleTag, card.x + 18, card.y + 9, 13, Fade(colors::kGold, 0.78f));
            UiCentered(app, gun.name, card.x + card.width * 0.5f, card.y + 27, 25, colors::kText, true);
            UiWrapped(app, gun.wrappedDescription, {card.x + 18, card.y + 60, 360, 40}, 16.5f, 19, colors::kMuted);

            std::snprintf(val, sizeof(val), "%.1fx", gun.scoreMultiplier); DrawStatBar(app, "Score", val, card.x + 18, card.y + 106, gun.scoreMultiplier / 2.5f, colors::kGold);
            std::snprintf(val, sizeof(val), "%d rds", gun.ammoCapacity);   DrawStatBar(app, "Capacity", val, card.x + 18, card.y + 142, gun.ammoCapacity / 32.0f, colors::kGreen);
            std::snprintf(val, sizeof(val), "%d%%", static_cast<int>(std::lround(gun.accuracy * 100.0f))); DrawStatBar(app, "Accuracy", val, card.x + 18, card.y + 178, gun.accuracy, colors::kText);
            std::snprintf(val, sizeof(val), "%d%%", static_cast<int>(std::lround(gun.fireRate * 100.0f))); DrawStatBar(app, "Fire rate", val, card.x + 18, card.y + 214, gun.fireRate, colors::kBlue);

            std::snprintf(val, sizeof(val), "RANGE %d%%", static_cast<int>(std::lround(gun.range * 100.0f)));
            UiCentered(app, val, card.x + 298, card.y + 105, 14, colors::kMuted, false);
            Rectangle bay = {card.x + 210, card.y + 124, 176, 98};
            DrawRectangleRounded(bay, 0.12f, 10, Fade(colors::kInset, 0.72f));
            DrawRectangleRoundedLinesEx(bay, 0.12f, 10, 1.0f, sel ? Fade(colors::kGold, 0.35f) : Fade(colors::kBorder, 0.22f));
            UiGunSprite(app, i, {bay.x + bay.width * 0.5f, bay.y + bay.height * 0.5f}, 164.0f, 86.0f, 0.0f);
            UiCentered(app, gun.FireModeLabel(), card.x + 298, card.y + 230, 15.5f, colors::kMuted, false);
        }
    }

    std::string tip = InstructorCoach::ArmoryGuidance(previewGun, app.SelectedDrill(), app.InfiniteAmmoPref(), app.PlayerName());
    UiInstructorBanner(app, {26, 612, 1228, 62}, "ARMORY GUIDE", tip.c_str(), MOOD_ENCOURAGING, false);
    UiFooter(app, "Arrows/A/D or 1-6: browse   |   Enter or double-click card: start   |   Esc: back");
}

void DrawShootingRange(const App& app) {
    const Session& s = app.CurrentSession();
    const Gun& gun = app.SelectedGun();
    char val[64];

    EndMode2D();
    BeginMode2D(app.MakeCamera(app.IsPaused() ? Vector2{0, 0} : app.Vfx().ShakeOffset(app.Elapsed())));
    DrawRectangleGradientV(-24, kTopBarHeight - 24, kScreenWidth + 48, 584, {46, 58, 68, 255}, {64, 79, 90, 255});
    for (int i = 0; i < 4; ++i) {
        float lx = 180.0f + i * 306.0f;
        DrawTriangle({lx, static_cast<float>(kTopBarHeight)}, {lx - 170, 610}, {lx + 170, 610}, Fade(colors::kGold, 0.032f));
    }
    for (int x = 0; x < kScreenWidth; x += 120) { DrawLine(x, kTopBarHeight, x, 610, {76, 92, 104, 255}); DrawLine(x + 2, kTopBarHeight, x + 2, 610, {48, 62, 73, 255}); }
    DrawRectangle(-24, kTopBarHeight, kScreenWidth + 48, 12, {28, 34, 40, 255});
    DrawLine(-24, kTopBarHeight + 12, kScreenWidth + 24, kTopBarHeight + 12, {92, 102, 112, 255});
    DrawRectangle(-24, 610, kScreenWidth + 48, 94, {94, 70, 52, 255});
    DrawRectangle(-24, 610, kScreenWidth + 48, 7, {46, 42, 38, 255});
    DrawLine(-24, 646, kScreenWidth + 24, 646, {112, 84, 60, 255});
    for (int x = -300; x < 1550; x += 240) DrawLine(x + 70, 617, x, 680, {76, 57, 44, 255});
    UiText(app, GetDrillConfig(s.Mode()).subtitle, 24, 76, 14, {168, 184, 194, 255});

    app.BeginLogicalScissor(0, static_cast<float>(kTopBarHeight + 1), static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight - kTopBarHeight - kBottomBarHeight - 1));
    const Target* targets = s.Targets();
    for (int i = 0; i < kMaxTargets; ++i) if (targets[i].active) DrawRangeTarget(app, targets[i]);

    const ShotRecord* shots = s.Shots();
    for (int i = 0; i < s.ShotCount(); ++i) if (!shots[i].isHit) DrawRing({shots[i].x, shots[i].y}, 5.0f, 6.4f, 0, 360, 24, colors::kOrange);

    const Particle* parts = app.Vfx().Particles();
    for (int i = 0; i < app.Vfx().ParticleCount(); ++i) {
        float a = ClampFloat(parts[i].life / parts[i].maxLife, 0.0f, 1.0f);
        if (parts[i].isSquare) DrawRectanglePro({parts[i].pos.x, parts[i].pos.y, parts[i].size, parts[i].size}, {parts[i].size * 0.5f, parts[i].size * 0.5f}, parts[i].rotation, Fade(parts[i].color, a));
        else DrawCircleV(parts[i].pos, parts[i].size * 0.5f, Fade(parts[i].color, a));
    }
    const ShellCasing* shells = app.Vfx().Shells();
    for (int i = 0; i < app.Vfx().ShellCount(); ++i) {
        float a = ClampFloat(shells[i].life / 0.25f, 0.0f, 1.0f);
        DrawRectanglePro({shells[i].pos.x, shells[i].pos.y, shells[i].isShotgunShell ? 12.0f : 9.0f, shells[i].isShotgunShell ? 5.0f : 3.5f},
                         {5, 2}, shells[i].angle, Fade(shells[i].isShotgunShell ? Color{198, 54, 48, 255} : colors::kGold, a));
    }
    const FloatingPopup* pops = app.Vfx().Popups();
    for (int i = 0; i < app.Vfx().PopupCount(); ++i) {
        float a = ClampFloat(pops[i].life / (pops[i].maxLife * 0.5f), 0.0f, 1.0f);
        UiCentered(app, pops[i].text.c_str(), pops[i].pos.x + 1, pops[i].pos.y + 1, pops[i].fontSize, Fade(BLACK, 0.55f * a), true);
        UiCentered(app, pops[i].text.c_str(), pops[i].pos.x, pops[i].pos.y, pops[i].fontSize, Fade(pops[i].color, a), true);
        if (!pops[i].subtext.empty()) UiCentered(app, pops[i].subtext.c_str(), pops[i].pos.x, pops[i].pos.y + pops[i].fontSize - 2, 14.0f, Fade(colors::kGold, a), true);
    }

    float kick = app.Vfx().WeaponKick();
    Vector2 muzzle = UiGunSprite(app, app.SelectedGunIndex(), {1112 + kick * 18, 628 + kick * 12 + (s.IsReloading() ? 24 : 0)}, 286, 122, 12 + kick * 10 - (s.IsReloading() ? 14 : 0));
    if (app.Vfx().MuzzleFlash() > 0.0f) {
        float fs = 0.75f + 0.5f * ClampFloat(app.Vfx().MuzzleFlash() / 0.07f, 0.0f, 1.0f);
        DrawCircleV(muzzle, 26 * fs, Fade(colors::kOrange, 0.35f));
        DrawCircleV(muzzle, 17 * fs, Fade(colors::kGold, 0.65f));
        DrawCircleV(muzzle, 8.5f * fs, Fade(WHITE, 0.92f));
    }
    app.BeginViewportScissor();
    EndMode2D();
    BeginMode2D(app.MakeCamera());

    DrawRectangle(0, 0, kScreenWidth, kTopBarHeight, colors::kInset);
    DrawLine(0, kTopBarHeight, kScreenWidth, kTopBarHeight, Fade(colors::kBorder, 0.35f));
    const int divs[5] = {196, 344, 488, 672, 858};
    for (int i = 0; i < 5; ++i) DrawLine(divs[i], 10, divs[i], 48, {52, 60, 68, 255});

    if (s.IsFreePractice()) std::snprintf(val, sizeof(val), "FREE / %.0fs", s.Elapsed());
    else std::snprintf(val, sizeof(val), "%.1fs", std::ceil(s.TimeLeft() * 10.0f) / 10.0f);
    HudMetric(app, "TIME LEFT", val, 22, (!s.IsFreePractice() && s.TimeLeft() <= 15.0f) ? colors::kOrange : colors::kGold);
    std::snprintf(val, sizeof(val), "%d", s.Hits());   HudMetric(app, "HITS", val, 218, colors::kGreen);
    std::snprintf(val, sizeof(val), "%d", s.Misses()); HudMetric(app, "MISSES", val, 366, colors::kOrange);
    HudMetric(app, "POINTS", FormatGroupedNumber(static_cast<int>(std::lround(app.DisplayScore()))).c_str(), 510, colors::kText);
    if (s.ShotsFired() == 0) std::snprintf(val, sizeof(val), "--"); else std::snprintf(val, sizeof(val), "%d%%", static_cast<int>(s.Accuracy()));
    HudMetric(app, "ACCURACY", val, 694, colors::kText);

    UiBold(app, gun.name, 880, 6, 20, colors::kText);
    if (s.InfiniteAmmo()) UiBold(app, "AMMO: INF", 880, 30, 15, colors::kGold);
    else if (s.IsReloading()) {
        UiBold(app, "RELOADING...", 880, 30, 15, colors::kGold);
        DrawRectangleRounded({1000, 34, 130, 8}, 0.5f, 4, colors::kPanel);
        DrawRectangleRounded({1000, 34, 130.0f * s.ReloadProgress(), 8}, 0.5f, 4, colors::kGold);
    } else {
        std::snprintf(val, sizeof(val), "MAG %d / %d", s.AmmoInMag(), s.MagCapacity());
        UiBold(app, val, 880, 30, 15, (s.AmmoInMag() <= 2) ? colors::kOrange : colors::kGreen);
    }
    if (s.CurrentStreak() >= 3) { std::snprintf(val, sizeof(val), "STREAK x%d", s.CurrentStreak()); UiBold(app, val, 1146, 18, 18, colors::kGold); }

    std::string liveTip = app.Instructor().VisibleMessage();
    UiInstructorBanner(app, {18, 613, 896, 62}, "LIVE COACH", liveTip.c_str(), app.Instructor().Mood(), !app.IsPaused() && app.Instructor().IsSpeaking());
    UiFooter(app, s.IsFreePractice()
        ? "LMB: Fire  |  R / RMB: Reload  |  1-6: Switch Gun  |  Enter: Finish  |  P/Esc: Pause"
        : "LMB: Fire  |  Hold: Auto  |  R / RMB: Reload  |  P / Esc: Pause");

    if (app.IsPaused()) {
        DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.65f));
        UiPanel({430, 175, 420, 345}, 0.05f, colors::kPanel, colors::kGold, 2.0f);
        UiCentered(app, "SESSION PAUSED", 640, 198, 28, colors::kGold, true);
        UiButton(app, "RESUME DRILL", App::PauseButtonRect(0), true, false, true);
        UiButton(app, "RESTART DRILL", App::PauseButtonRect(1), true, false, false);
        UiButton(app, app.Audio().IsSfxEnabled() ? "SOUND EFFECTS: ON" : "SOUND EFFECTS: OFF", App::PauseButtonRect(2), true, false, false);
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
