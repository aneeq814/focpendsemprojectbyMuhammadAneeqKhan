#include "ui.hpp"
#include "raymath.h"

#include <cctype>
#include <cmath>
#include <cstring>
#include <string>

namespace sr {

namespace {
// Recursion (Lectures 28-30): formats positive integers with thousands commas
std::string FormatPositiveGroupedRecursive(long long value) {
    if (value < 1000) return std::to_string(value);
    std::string group = std::to_string(value % 1000);
    while (group.size() < 3) group = "0" + group;
    return FormatPositiveGroupedRecursive(value / 1000) + "," + group;
}

Color MoodAccent(InstructorMood mood) {
    if (mood == MOOD_ALERT) return colors::kOrange;
    if (mood == MOOD_PROUD || mood == MOOD_EXCITED) return colors::kGreen;
    if (mood == MOOD_NEUTRAL) return colors::kBlue;
    return colors::kGold;
}
}  // namespace

void UiText(const App& app, const char* text, float x, float y, float size, Color color) {
    DrawTextEx(app.RegularFont(), text, {x, y}, size, 0.5f, color);
}

void UiBold(const App& app, const char* text, float x, float y, float size, Color color) {
    DrawTextEx(app.BoldFont(), text, {x, y}, size, 0.6f, color);
}

void UiCentered(const App& app, const char* text, float centerX, float y, float size, Color color, bool bold) {
    const Font& font = bold ? app.BoldFont() : app.RegularFont();
    float spacing = bold ? 0.6f : 0.5f;
    DrawTextEx(font, text, {centerX - MeasureTextEx(font, text, size, spacing).x * 0.5f, y}, size, spacing, color);
}

float UiWrapped(const App& app, const char* text, Rectangle rect, float size, float lineHeight, Color color) {
    std::string line;
    const char* cursor = text;
    float y = rect.y;
    while (*cursor != '\0') {
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r') ++cursor;
        if (*cursor == '\0') break;
        if (*cursor == '\n') { UiText(app, line.c_str(), rect.x, y, size, color); line.clear(); y += lineHeight; ++cursor; continue; }
        const char* start = cursor;
        while (*cursor != '\0' && !std::isspace(static_cast<unsigned char>(*cursor))) ++cursor;
        std::string word(start, static_cast<std::size_t>(cursor - start));
        std::string cand = line.empty() ? word : (line + " " + word);
        if (!line.empty() && MeasureTextEx(app.RegularFont(), cand.c_str(), size, 0.5f).x > rect.width) {
            if (y + size > rect.y + rect.height) return y - rect.y;
            UiText(app, line.c_str(), rect.x, y, size, color);
            y += lineHeight; line = word;
        } else {
            line = cand;
        }
    }
    if (!line.empty() && y + size <= rect.y + rect.height) { UiText(app, line.c_str(), rect.x, y, size, color); y += lineHeight; }
    return y - rect.y;
}

void UiPanel(Rectangle r, float roundness, Color fill, Color border, float borderWidth) {
    DrawRectangleRounded({r.x + 2.0f, r.y + 4.0f, r.width, r.height}, roundness, 16, Fade(BLACK, 0.28f));
    DrawRectangleRounded(r, roundness, 16, fill);
    DrawRectangleRoundedLinesEx(r, roundness, 16, borderWidth, border);
}

void UiButton(const App& app, const char* label, Rectangle rect, bool enabled, bool focused, bool primary) {
    bool hover = enabled && CheckCollisionPointRec(app.Mouse(), rect);
    Color bg = !enabled ? colors::kInset : (hover ? (primary ? Color{255, 210, 82, 255} : colors::kPanelHi) : (primary ? colors::kGold : colors::kPanel));
    Color text = !enabled ? Color{104, 114, 124, 255} : (primary ? colors::kBg : colors::kText);
    float size = (std::strlen(label) > 42) ? 18.0f : 21.0f;
    Rectangle drawRect = {rect.x, rect.y + (hover ? -1.5f : 0.0f), rect.width, rect.height};
    DrawRectangleRounded({rect.x + 2.0f, rect.y + 5.0f, rect.width, rect.height}, 0.16f, 14, Fade(BLACK, hover ? 0.34f : 0.22f));
    DrawRectangleRounded(drawRect, 0.16f, 14, bg);
    if (enabled && !primary)
        DrawRectangleRounded({drawRect.x + 1.0f, drawRect.y + 6.0f, 3.5f, drawRect.height - 12.0f}, 0.5f, 8, (hover || focused) ? colors::kGold : Fade(colors::kBorder, 0.45f));
    DrawRectangleRoundedLinesEx(drawRect, 0.16f, 14, (hover || focused) ? 2.0f : 1.0f, enabled && (hover || focused) ? colors::kGold : Fade(colors::kBorder, 0.38f));
    UiCentered(app, label, drawRect.x + drawRect.width * 0.5f, drawRect.y + (drawRect.height - size) * 0.5f - 1.0f, size, text, true);
}

void UiPillButton(const App& app, const char* label, Rectangle r, bool active) {
    bool hover = CheckCollisionPointRec(app.Mouse(), r);
    DrawRectangleRounded(r, 0.45f, 14, active ? colors::kGold : (hover ? colors::kPanelHi : colors::kInset));
    DrawRectangleRoundedLinesEx(r, 0.45f, 14, active ? 1.8f : 1.0f, active ? colors::kGold : (hover ? colors::kBorder : Fade(colors::kBorder, 0.35f)));
    UiCentered(app, label, r.x + r.width * 0.5f, r.y + (r.height - 16.0f) * 0.5f, 16.0f, active ? colors::kBg : (hover ? colors::kText : colors::kMuted), true);
}

void UiFooter(const App& app, const char* text) {
    DrawRectangle(0, kScreenHeight - kBottomBarHeight, kScreenWidth, kBottomBarHeight, colors::kInset);
    DrawLine(24, kScreenHeight - kBottomBarHeight, kScreenWidth - 24, kScreenHeight - kBottomBarHeight, Fade(colors::kBorder, 0.24f));
    UiCentered(app, text, kScreenWidth * 0.5f, 689.0f, 17.5f, colors::kMuted, false);
}

// Shared aspect-preserving cover crop for video, portraits, and backdrops
void UiDrawTextureCover(const Texture2D& tex, Rectangle dst, float yAlign) {
    float tw = static_cast<float>(tex.width), th = (tex.height > 1) ? static_cast<float>(tex.height) : 1.0f;
    float srcAsp = tw / th, dstAsp = dst.width / ((dst.height > 1.0f) ? dst.height : 1.0f);
    Rectangle src = {0.0f, 0.0f, tw, th};
    if (srcAsp > dstAsp) { src.width = th * dstAsp; src.x = (tw - src.width) * 0.5f; }
    else { src.height = tw / dstAsp; src.y = (th - src.height) * yAlign; }
    DrawTexturePro(tex, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
}

void UiCrosshair(Vector2 p, float flash, float spreadPx, float hmAlpha, bool hmGold, float reloadProg, bool onTarget) {
    float gap = ClampFloat(4.0f + spreadPx * 0.42f + (flash > 0.0f ? 4.5f : 0.0f), 4.0f, 26.0f);
    float len = (flash > 0.0f ? 14.0f : 10.5f) + gap;
    Color col = onTarget ? colors::kGreen : colors::kGold;

    if (reloadProg > 0.0f && reloadProg < 1.0f) {
        DrawRing(p, 18.0f, 21.5f, 0.0f, 360.0f, 40, Fade(BLACK, 0.55f));
        DrawRing(p, 18.5f, 21.0f, -90.0f, -90.0f + 360.0f * reloadProg, 40, colors::kGold);
    }
    if (spreadPx > 14.0f) UiDashedCircle(p, ClampFloat(spreadPx * 0.85f, 0.0f, 42.0f), 1.0f, Fade(col, 0.22f));

    const Vector2 a[4] = {{p.x - len, p.y}, {p.x + gap, p.y}, {p.x, p.y - len}, {p.x, p.y + gap}};
    const Vector2 b[4] = {{p.x - gap, p.y}, {p.x + len, p.y}, {p.x, p.y - gap}, {p.x, p.y + len}};
    for (int i = 0; i < 4; ++i) { DrawLineEx(a[i], b[i], 3.8f, Fade(BLACK, 0.65f)); DrawLineEx(a[i], b[i], 1.7f, col); }
    DrawCircleV(p, 1.7f, col);

    if (hmAlpha > 0.01f) {
        Color hmCol = Fade(hmGold ? colors::kGold : colors::kGreen, hmAlpha);
        float out = hmGold ? 15.0f : 12.5f;
        const float dirs[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
        for (int i = 0; i < 4; ++i) {
            Vector2 p1 = {p.x + dirs[i][0] * 6.0f, p.y + dirs[i][1] * 6.0f};
            Vector2 p2 = {p.x + dirs[i][0] * out, p.y + dirs[i][1] * out};
            DrawLineEx(p1, p2, 3.6f, Fade(BLACK, 0.55f * hmAlpha));
            DrawLineEx(p1, p2, 2.0f, hmCol);
        }
    }
}

Vector2 UiGunSprite(const App& app, int index, Vector2 center, float maxW, float maxH, float angleDeg) {
    const float kMuzzleRelY[kGunCount] = {0.155f, 0.328f, 0.327f, 0.253f, 0.414f, 0.178f};
    int safeIdx = ClampInt(index, 0, kGunCount - 1);
    const Texture2D* tex = app.GunTexture(safeIdx);
    if (!tex || tex->width <= 0 || tex->height <= 0) return {center.x - maxW * 0.45f, center.y - maxH * 0.2f};

    float tw = static_cast<float>(tex->width), th = static_cast<float>(tex->height);
    float scale = (maxW / tw < maxH / th) ? (maxW / tw) : (maxH / th);
    float dw = tw * scale, dh = th * scale;
    Rectangle src = {0.0f, 0.0f, tw, th};
    Vector2 orig = {dw * 0.5f, dh * 0.5f};
    DrawTexturePro(*tex, src, {center.x + 3.0f, center.y + 5.0f, dw, dh}, orig, angleDeg, Fade(BLACK, 0.42f));
    DrawTexturePro(*tex, src, {center.x, center.y, dw, dh}, orig, angleDeg, WHITE);

    // 2x2 Rotation Matrix (Lectures 31-32): rotates barrel tip into screen coordinates
    float rotMatrix[2][2], rx = 0.0f, ry = 0.0f;
    BuildRotationMatrix2D(angleDeg, rotMatrix);
    MultiplyMatrix2x2Vec(rotMatrix, -dw * 0.48f, (kMuzzleRelY[safeIdx] - 0.5f) * dh, rx, ry);
    return {center.x + rx, center.y + ry};
}

void UiInstructorBanner(const App& app, Rectangle rect, const char* roleTag,
                        const char* text, InstructorMood mood, bool speaking) {
    Color accent = MoodAccent(mood);
    UiPanel(rect, 0.14f, {20, 27, 35, 242}, speaking ? accent : Fade(accent, 0.55f), speaking ? 1.8f : 1.2f);
    DrawRectangleRounded({rect.x + 2.0f, rect.y + 8.0f, 3.5f, rect.height - 16.0f}, 0.5f, 6, accent);

    float r = ClampFloat(rect.height * 0.40f, 20.0f, 30.0f);
    Vector2 c = {rect.x + 14.0f + r, rect.y + rect.height * 0.5f};
    if (speaking) DrawCircleV(c, r + 3.5f, Fade(accent, 0.18f + 0.10f * std::sin(app.Elapsed() * 9.0f)));
    DrawCircleV({c.x + 1.5f, c.y + 2.5f}, r, Fade(BLACK, 0.35f));
    if (app.HasTexture(TEX_INSTRUCTOR_AVATAR)) {
        const Texture2D& av = app.GetTexture(TEX_INSTRUCTOR_AVATAR);
        DrawTexturePro(av, {0, 0, static_cast<float>(av.width), static_cast<float>(av.height)},
                       {c.x, c.y, r * 2.0f, r * 2.0f}, {r, r}, 0.0f, WHITE);
    } else {
        DrawCircleV(c, r, {28, 36, 46, 255});
    }
    DrawRing(c, r - 1.6f, r + 0.6f, 0.0f, 360.0f, 64, accent);

    float tx = c.x + r + 14.0f, tw = rect.x + rect.width - tx - 14.0f;
    UiBold(app, "INSTRUCTOR ANEEQ", tx, rect.y + 6.0f, 14.5f, colors::kGold);
    if (roleTag && roleTag[0] != '\0')
        UiText(app, roleTag, tx + MeasureTextEx(app.BoldFont(), "INSTRUCTOR ANEEQ", 14.5f, 0.6f).x + 10.0f, rect.y + 7.0f, 13.0f, colors::kMuted);
    if (speaking) {
        for (int i = 0; i < 3; ++i) {
            float h = 4.0f + 7.0f * (0.5f + 0.5f * std::sin(app.Elapsed() * 14.0f + i * 1.9f));
            DrawRectangleRounded({rect.x + rect.width - 28.0f + i * 5.0f, rect.y + 19.0f - h, 3.0f, h}, 0.4f, 4, accent);
        }
    }
    UiWrapped(app, text, {tx, rect.y + 23.0f, tw, rect.height - 26.0f},
              (rect.height >= 72.0f) ? 16.0f : 15.5f, (rect.height >= 72.0f) ? 19.0f : 17.5f, colors::kText);
}

void UiDashedCircle(Vector2 center, float radius, float thickness, Color color) {
    if (radius < 2.0f) return;
    for (int i = 0; i < 36; ++i) {
        float a = i * 10.0f * DEG2RAD, b = a + 5.5f * DEG2RAD;
        DrawLineEx({center.x + std::cos(a) * radius, center.y + std::sin(a) * radius},
                   {center.x + std::cos(b) * radius, center.y + std::sin(b) * radius}, thickness, color);
    }
}

void UiArrow(Vector2 start, Vector2 end, float thickness, Color color) {
    Vector2 d = Vector2Subtract(end, start);
    float len = Vector2Length(d);
    if (len < 3.0f) { DrawCircleV(end, 2.5f, color); return; }
    d = Vector2Scale(d, 1.0f / len);
    DrawLineEx(start, end, thickness, color);
    DrawLineEx(end, {end.x - d.x * 8.0f + d.y * 4.0f, end.y - d.y * 8.0f - d.x * 4.0f}, thickness, color);
    DrawLineEx(end, {end.x - d.x * 8.0f - d.y * 4.0f, end.y - d.y * 8.0f + d.x * 4.0f}, thickness, color);
}

float UiEaseOutBack(float t) {
    float u = ClampFloat(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}

std::string FormatGroupedNumber(int number) {
    if (number < 0) return "-" + FormatPositiveGroupedRecursive(-static_cast<long long>(number));
    return FormatPositiveGroupedRecursive(static_cast<long long>(number));
}

}  // namespace sr
