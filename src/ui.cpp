#include "ui.hpp"
#include "raymath.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

namespace sr {

void UiText(const App& app, const char* text, float x, float y, float size, Color color) {
    DrawTextEx(app.RegularFont(), text, {x, y}, size, 0.5f, color);
}

void UiBold(const App& app, const char* text, float x, float y, float size, Color color) {
    DrawTextEx(app.BoldFont(), text, {x, y}, size, 0.6f, color);
}

void UiCentered(const App& app, const char* text, float centerX, float y,
                float size, Color color, bool bold) {
    const Font& font = bold ? app.BoldFont() : app.RegularFont();
    const float spacing = bold ? 0.6f : 0.5f;
    const float width = MeasureTextEx(font, text, size, spacing).x;
    DrawTextEx(font, text, {centerX - width * 0.5f, y}, size, spacing, color);
}

float UiWrapped(const App& app, const char* text, Rectangle rect,
                float size, float lineHeight, Color color) {
    std::string line;
    const char* cursor = text;
    float y = rect.y;
    while (*cursor != '\0') {
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r') ++cursor;
        if (*cursor == '\0') break;
        if (*cursor == '\n') {
            UiText(app, line.c_str(), rect.x, y, size, color);
            line.clear();
            y += lineHeight;
            ++cursor;
            continue;
        }
        const char* start = cursor;
        while (*cursor != '\0' && !std::isspace(static_cast<unsigned char>(*cursor))) ++cursor;
        const std::string word(start, static_cast<std::size_t>(cursor - start));
        const std::string candidate = line.empty() ? word : (line + " " + word);
        if (!line.empty() && MeasureTextEx(app.RegularFont(), candidate.c_str(), size, 0.5f).x > rect.width) {
            if (y + size > rect.y + rect.height) return y - rect.y;
            UiText(app, line.c_str(), rect.x, y, size, color);
            y += lineHeight;
            line = word;
        } else {
            line = candidate;
        }
    }
    if (!line.empty() && y + size <= rect.y + rect.height) {
        UiText(app, line.c_str(), rect.x, y, size, color);
        y += lineHeight;
    }
    return y - rect.y;
}

void UiPanel(Rectangle rect, float roundness, Color fill, Color border, float borderWidth) {
    DrawRectangleRounded({rect.x + 2.0f, rect.y + 4.0f, rect.width, rect.height},
                         roundness, 16, Fade(BLACK, 0.28f));
    DrawRectangleRounded(rect, roundness, 16, fill);
    DrawRectangleRoundedLinesEx(rect, roundness, 16, borderWidth, border);
}

void UiButton(const App& app, const char* label, Rectangle rect,
              bool enabled, bool focused, bool primary) {
    const bool hover = enabled && CheckCollisionPointRec(app.Mouse(), rect);
    Color bg = primary && enabled ? colors::kGold : colors::kPanel;
    Color text = primary && enabled ? colors::kBg : colors::kText;
    const float size = std::char_traits<char>::length(label) > 42 ? 18.0f : 21.0f;
    if (!enabled) {
        bg = colors::kInset;
        text = {104, 114, 124, 255};
    } else if (hover) {
        bg = primary ? Color{255, 210, 82, 255} : colors::kPanelHi;
    }
    const Rectangle drawRect{rect.x, rect.y + (hover ? -1.5f : 0.0f), rect.width, rect.height};
    DrawRectangleRounded({rect.x + 2.0f, rect.y + 5.0f, rect.width, rect.height},
                         0.16f, 14, Fade(BLACK, hover ? 0.34f : 0.22f));
    DrawRectangleRounded(drawRect, 0.16f, 14, bg);
    if (enabled && !primary) {
        DrawRectangleRounded({drawRect.x + 1.0f, drawRect.y + 6.0f, 3.5f, drawRect.height - 12.0f},
                             0.5f, 8, (hover || focused) ? colors::kGold : Fade(colors::kBorder, 0.45f));
    }
    DrawRectangleRoundedLinesEx(drawRect, 0.16f, 14, (hover || focused) ? 2.0f : 1.0f,
                                enabled && (hover || focused) ? colors::kGold : Fade(colors::kBorder, 0.38f));
    UiCentered(app, label, drawRect.x + drawRect.width * 0.5f,
               drawRect.y + (drawRect.height - size) * 0.5f - 1.0f, size, text, true);
}

void UiPillButton(const App& app, const char* label, Rectangle rect, bool active) {
    const bool hover = CheckCollisionPointRec(app.Mouse(), rect);
    const Color bg = active ? colors::kGold : (hover ? colors::kPanelHi : colors::kInset);
    const Color fg = active ? colors::kBg : (hover ? colors::kText : colors::kMuted);
    DrawRectangleRounded(rect, 0.45f, 14, bg);
    DrawRectangleRoundedLinesEx(rect, 0.45f, 14, active ? 1.8f : 1.0f,
                                active ? colors::kGold : (hover ? colors::kBorder : Fade(colors::kBorder, 0.35f)));
    UiCentered(app, label, rect.x + rect.width * 0.5f, rect.y + (rect.height - 16.0f) * 0.5f, 16.0f, fg, true);
}

void UiFooter(const App& app, const char* text) {
    DrawRectangle(0, kScreenHeight - kBottomBarHeight, kScreenWidth, kBottomBarHeight, colors::kInset);
    DrawLine(24, kScreenHeight - kBottomBarHeight, kScreenWidth - 24, kScreenHeight - kBottomBarHeight,
             Fade(colors::kBorder, 0.24f));
    UiCentered(app, text, kScreenWidth * 0.5f, 689.0f, 17.5f, colors::kMuted, false);
}

void UiCrosshair(Vector2 point, float flash, float spreadPx,
                 float hitmarkerAlpha, bool hitmarkerGold,
                 float reloadProgress, bool onTarget) {
    const float dynamicGap = std::clamp(4.0f + spreadPx * 0.42f + (flash > 0.0f ? 4.5f : 0.0f), 4.0f, 26.0f);
    const float length = (flash > 0.0f ? 14.0f : 10.5f) + dynamicGap;
    const Color reticleColor = onTarget ? colors::kGreen : colors::kGold;

    if (reloadProgress > 0.0f && reloadProgress < 1.0f) {
        DrawRing(point, 18.0f, 21.5f, 0.0f, 360.0f, 40, Fade(BLACK, 0.55f));
        DrawRing(point, 18.5f, 21.0f, -90.0f, -90.0f + 360.0f * reloadProgress, 40, colors::kGold);
    }
    if (spreadPx > 14.0f) {
        UiDashedCircle(point, std::min(spreadPx * 0.85f, 42.0f), 1.0f, Fade(reticleColor, 0.22f));
    }

    const Vector2 a[4] = {
        {point.x - length, point.y}, {point.x + dynamicGap, point.y},
        {point.x, point.y - length}, {point.x, point.y + dynamicGap}
    };
    const Vector2 b[4] = {
        {point.x - dynamicGap, point.y}, {point.x + length, point.y},
        {point.x, point.y - dynamicGap}, {point.x, point.y + length}
    };
    for (int i = 0; i < 4; ++i) {
        DrawLineEx(a[i], b[i], 3.8f, Fade(BLACK, 0.65f));
        DrawLineEx(a[i], b[i], 1.7f, reticleColor);
    }
    DrawCircleV(point, 1.7f, reticleColor);

    if (hitmarkerAlpha > 0.01f) {
        const Color hmColor = Fade(hitmarkerGold ? colors::kGold : colors::kGreen, hitmarkerAlpha);
        const float inner = 6.0f;
        const float outer = hitmarkerGold ? 15.0f : 12.5f;
        const float dirs[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
        for (const auto& d : dirs) {
            const Vector2 p1{point.x + d[0] * inner, point.y + d[1] * inner};
            const Vector2 p2{point.x + d[0] * outer, point.y + d[1] * outer};
            DrawLineEx(p1, p2, 3.6f, Fade(BLACK, 0.55f * hitmarkerAlpha));
            DrawLineEx(p1, p2, 2.0f, hmColor);
        }
    }
}

namespace {
Vector2 TransformPart(Vector2 center, float x, float y, float scale, float angleDeg) {
    const float rad = angleDeg * DEG2RAD;
    return {center.x + (x * std::cos(rad) - y * std::sin(rad)) * scale,
            center.y + (x * std::sin(rad) + y * std::cos(rad)) * scale};
}
void DrawGunPart(Vector2 center, float x, float y, float w, float h,
                 float scale, float angleDeg, Color color, float localAngle = 0.0f) {
    const Vector2 p = TransformPart(center, x, y, scale, angleDeg);
    DrawRectanglePro({p.x, p.y, w * scale, h * scale},
                     {w * scale * 0.5f, h * scale * 0.5f}, angleDeg + localAngle, color);
}
}  // namespace

void UiWeaponIcon(int index, Vector2 center, float scale) {
    const float tilt = -12.0f;
    const Color darkSteel{34, 40, 48, 255}, gunMetal{76, 84, 96, 255}, brightSteel{142, 152, 166, 255};
    const Color polymer{48, 54, 62, 255}, walnut{116, 76, 46, 255}, walnutHi{146, 98, 60, 255};
    const Color olive{72, 86, 70, 255}, opticBlue{116, 178, 240, 255};

    DrawGunPart({center.x + 2.0f * scale, center.y + 5.0f * scale}, 0, 0, 88, 12, scale, tilt, Fade(BLACK, 0.22f));

    switch (index) {
        case 0:
            DrawGunPart(center, -4, -10, 62, 13, scale, tilt, gunMetal);
            DrawGunPart(center, -4, -14, 60, 3, scale, tilt, brightSteel);
            DrawGunPart(center, -2, -2, 54, 6, scale, tilt, polymer);
            DrawGunPart(center, -22, 14, 15, 28, scale, tilt, polymer, 15.0f);
            DrawGunPart(center, -6, 7, 16, 3, scale, tilt, darkSteel);
            DrawGunPart(center, 24, -18, 4, 4, scale, tilt, colors::kGold);
            break;
        case 1:
            DrawGunPart(center, -2, -6, 66, 16, scale, tilt, Color{62, 76, 88, 255});
            DrawGunPart(center, 40, -6, 20, 6, scale, tilt, darkSteel);
            DrawGunPart(center, 10, 16, 10, 32, scale, tilt, darkSteel, 6.0f);
            DrawGunPart(center, -16, 12, 12, 22, scale, tilt, polymer, 16.0f);
            DrawGunPart(center, -46, -6, 24, 3.5f, scale, tilt, brightSteel);
            DrawGunPart(center, -2, -18, 16, 8, scale, tilt, darkSteel);
            DrawGunPart(center, 2, -18, 4, 5, scale, tilt, opticBlue);
            break;
        case 2:
            DrawGunPart(center, -6, -6, 42, 16, scale, tilt, olive);
            DrawGunPart(center, 28, -7, 30, 11, scale, tilt, darkSteel);
            DrawGunPart(center, 52, -7, 22, 5, scale, tilt, darkSteel);
            DrawGunPart(center, 8, 13, 12, 24, scale, tilt, darkSteel, -14.0f);
            DrawGunPart(center, -16, 12, 11, 21, scale, tilt, polymer, 18.0f);
            DrawGunPart(center, -42, -5, 32, 8, scale, tilt, polymer);
            DrawGunPart(center, -54, 1, 14, 20, scale, tilt, olive);
            DrawGunPart(center, -4, -19, 18, 9, scale, tilt, darkSteel);
            DrawGunPart(center, 1, -19, 4, 6, scale, tilt, colors::kGold);
            break;
        case 3:
            DrawGunPart(center, 16, -9, 76, 7, scale, tilt, darkSteel);
            DrawGunPart(center, 18, -2, 56, 5, scale, tilt, gunMetal);
            DrawGunPart(center, 26, -1, 28, 10, scale, tilt, walnut);
            DrawGunPart(center, -14, -5, 28, 14, scale, tilt, gunMetal);
            DrawGunPart(center, -44, 4, 36, 15, scale, tilt, walnut, -10.0f);
            DrawGunPart(center, -44, 0, 32, 4, scale, tilt, walnutHi, -10.0f);
            break;
        case 4:
            DrawGunPart(center, 36, -6, 56, 5, scale, tilt, darkSteel);
            DrawGunPart(center, 66, -6, 12, 8, scale, tilt, brightSteel);
            DrawGunPart(center, 14, -6, 30, 11, scale, tilt, Color{62, 70, 92, 255});
            DrawGunPart(center, -14, -5, 34, 14, scale, tilt, Color{72, 82, 106, 255});
            DrawGunPart(center, 0, 10, 12, 16, scale, tilt, darkSteel);
            DrawGunPart(center, -48, -2, 36, 14, scale, tilt, polymer);
            DrawGunPart(center, -6, -19, 44, 8, scale, tilt, darkSteel);
            DrawGunPart(center, 21, -19, 3, 9, scale, tilt, opticBlue);
            break;
        default:
            DrawGunPart(center, 24, -11, 46, 10, scale, tilt, brightSteel);
            DrawGunPart(center, -6, -7, 24, 18, scale, tilt, gunMetal);
            DrawGunPart(center, -3, -8, 17, 15, scale, tilt, brightSteel);
            DrawGunPart(center, -20, -14, 7, 7, scale, tilt, colors::kGold, -28.0f);
            DrawGunPart(center, -24, 12, 16, 28, scale, tilt, walnut, 24.0f);
            DrawGunPart(center, 44, -18, 5, 5, scale, tilt, colors::kOrange);
            break;
    }
}

Vector2 UiGunSprite(const App& app, int index, Vector2 center, float maxW, float maxH, float angleDeg) {
    constexpr std::array<float, kGunCount> kMuzzleRelY = {{
        0.155f, 0.328f, 0.327f, 0.253f, 0.414f, 0.178f
    }};
    const int safeIdx = std::clamp(index, 0, static_cast<int>(kGunCount) - 1);
    const Texture2D* tex = app.GunTexture(safeIdx);
    if (tex == nullptr || tex->width <= 0 || tex->height <= 0) {
        UiWeaponIcon(safeIdx, center, maxW / 130.0f);
        return {center.x - maxW * 0.45f, center.y - maxH * 0.2f};
    }

    const float texW = static_cast<float>(tex->width);
    const float texH = static_cast<float>(tex->height);
    const float scale = std::min(maxW / texW, maxH / texH);
    const float drawW = texW * scale;
    const float drawH = texH * scale;
    const Rectangle src{0.0f, 0.0f, texW, texH};
    const Vector2 origin{drawW * 0.5f, drawH * 0.5f};

    // Subtle dark drop shadow behind weapon silhouette
    DrawTexturePro(*tex, src, {center.x + 3.0f, center.y + 5.0f, drawW, drawH},
                   origin, angleDeg, Fade(BLACK, 0.42f));
    DrawTexturePro(*tex, src, {center.x, center.y, drawW, drawH},
                   origin, angleDeg, WHITE);

    const float localX = -drawW * 0.48f;
    const float localY = (kMuzzleRelY[static_cast<std::size_t>(safeIdx)] - 0.5f) * drawH;
    const float rad = angleDeg * DEG2RAD;
    return {
        center.x + localX * std::cos(rad) - localY * std::sin(rad),
        center.y + localX * std::sin(rad) + localY * std::cos(rad)
    };
}

void UiInstructorAvatar(Vector2 center, float radius, InstructorMood mood, float elapsed, bool speaking) {
    Color accent = colors::kGold;
    switch (mood) {
        case InstructorMood::Alert: accent = colors::kOrange; break;
        case InstructorMood::Proud:
        case InstructorMood::Excited: accent = colors::kGreen; break;
        case InstructorMood::Encouraging: accent = colors::kGold; break;
        case InstructorMood::Neutral: accent = colors::kBlue; break;
    }

    const float cx = center.x;
    const float cy = center.y;
    const float r = radius;

    if (speaking) {
        const float pulse = 0.16f + 0.08f * std::sin(elapsed * 9.0f);
        DrawCircleV(center, r + 3.2f, Fade(accent, pulse));
    }

    // Medallion backdrop
    DrawCircleV(center, r, {20, 27, 36, 255});
    DrawCircleV({cx, cy - r * 0.15f}, r * 0.72f, Fade(accent, 0.07f));

    // Tactical range jacket shoulders (kept strictly inside medallion radius)
    DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + r * 0.62f), r * 0.66f, r * 0.32f, {54, 70, 60, 255});
    DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + r * 0.66f), r * 0.34f, r * 0.24f, {30, 38, 46, 255});
    // Gold instructor badge pin on chest
    DrawRectangleRounded({cx - r * 0.44f, cy + r * 0.54f, r * 0.20f, r * 0.11f}, 0.35f, 4, colors::kGold);

    // Neck
    DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + r * 0.38f), r * 0.16f, r * 0.18f, {196, 152, 118, 255});

    // Headset top band
    DrawRing({cx, cy - r * 0.06f}, r * 0.42f, r * 0.52f, 192.0f, 348.0f, 28, {44, 52, 60, 255});

    // Head
    const Color skin{216, 174, 138, 255};
    DrawEllipse(static_cast<int>(cx), static_cast<int>(cy - r * 0.04f), r * 0.36f, r * 0.42f, skin);

    // Neat trimmed beard & jawline
    DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + r * 0.21f), r * 0.29f, r * 0.19f, {38, 32, 29, 255});
    DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + r * 0.13f), r * 0.25f, r * 0.15f, skin);

    // Short tactical haircut
    DrawEllipse(static_cast<int>(cx), static_cast<int>(cy - r * 0.30f), r * 0.35f, r * 0.19f, {30, 26, 24, 255});
    DrawRectangleRounded({cx - r * 0.36f, cy - r * 0.30f, r * 0.10f, r * 0.18f}, 0.3f, 4, {30, 26, 24, 255});
    DrawRectangleRounded({cx + r * 0.26f, cy - r * 0.30f, r * 0.10f, r * 0.18f}, 0.3f, 4, {30, 26, 24, 255});

    // Hearing protection earcups
    const Color earCup{48, 56, 66, 255};
    DrawRectangleRounded({cx - r * 0.52f, cy - r * 0.19f, r * 0.18f, r * 0.34f}, 0.45f, 8, earCup);
    DrawRectangleRounded({cx + r * 0.34f, cy - r * 0.19f, r * 0.18f, r * 0.34f}, 0.45f, 8, earCup);
    DrawRectangleRounded({cx - r * 0.47f, cy - r * 0.11f, r * 0.06f, r * 0.18f}, 0.4f, 4, colors::kGold);
    DrawRectangleRounded({cx + r * 0.41f, cy - r * 0.11f, r * 0.06f, r * 0.18f}, 0.4f, 4, colors::kGold);

    // Tactical amber shooting glasses
    const Color frame{34, 40, 48, 255};
    const Color lens{226, 176, 62, 225};
    DrawRectangleRounded({cx - r * 0.31f, cy - r * 0.14f, r * 0.26f, r * 0.16f}, 0.35f, 6, frame);
    DrawRectangleRounded({cx + r * 0.05f, cy - r * 0.14f, r * 0.26f, r * 0.16f}, 0.35f, 6, frame);
    DrawRectangleRounded({cx - r * 0.28f, cy - r * 0.12f, r * 0.20f, r * 0.11f}, 0.30f, 6, lens);
    DrawRectangleRounded({cx + r * 0.08f, cy - r * 0.12f, r * 0.20f, r * 0.11f}, 0.30f, 6, lens);
    DrawLineEx({cx - r * 0.05f, cy - r * 0.08f}, {cx + r * 0.05f, cy - r * 0.08f}, 1.6f, frame);
    // Subtle lens glint
    DrawLineEx({cx - r * 0.24f, cy - r * 0.09f}, {cx - r * 0.16f, cy - r * 0.04f}, 1.1f, Fade(WHITE, 0.55f));
    DrawLineEx({cx + r * 0.12f, cy - r * 0.09f}, {cx + r * 0.20f, cy - r * 0.04f}, 1.1f, Fade(WHITE, 0.55f));

    // Mouth / expression
    if (speaking) {
        const float open = 0.03f + 0.04f * std::fabs(std::sin(elapsed * 16.0f));
        DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + r * 0.19f), r * 0.11f, r * open, {64, 34, 30, 255});
    } else if (mood == InstructorMood::Alert) {
        DrawLineEx({cx - r * 0.10f, cy + r * 0.19f}, {cx + r * 0.10f, cy + r * 0.19f}, 1.5f, {78, 44, 36, 255});
    } else {
        // Confident smile
        DrawLineEx({cx - r * 0.11f, cy + r * 0.17f}, {cx, cy + r * 0.21f}, 1.5f, {78, 44, 36, 255});
        DrawLineEx({cx, cy + r * 0.21f}, {cx + r * 0.11f, cy + r * 0.17f}, 1.5f, {78, 44, 36, 255});
    }

    // Boom mic from left earcup with status LED
    DrawLineEx({cx - r * 0.42f, cy + r * 0.08f}, {cx - r * 0.15f, cy + r * 0.21f}, 1.6f, {36, 42, 48, 255});
    DrawCircleV({cx - r * 0.14f, cy + r * 0.21f}, r * 0.06f, speaking ? colors::kGreen : colors::kGold);

    // Outer metallic ring
    DrawRing(center, r - 1.8f, r + 0.5f, 0.0f, 360.0f, 64, accent);
}

void UiInstructorBanner(const App& app, Rectangle rect, const char* roleTag,
                        const char* text, InstructorMood mood, bool speaking) {
    Color accent = colors::kGold;
    switch (mood) {
        case InstructorMood::Alert: accent = colors::kOrange; break;
        case InstructorMood::Proud:
        case InstructorMood::Excited: accent = colors::kGreen; break;
        case InstructorMood::Encouraging: accent = colors::kGold; break;
        case InstructorMood::Neutral: accent = colors::kBlue; break;
    }

    UiPanel(rect, 0.14f, {20, 27, 35, 242},
            speaking ? accent : Fade(accent, 0.55f), speaking ? 1.8f : 1.2f);
    DrawRectangleRounded({rect.x + 2.0f, rect.y + 8.0f, 3.5f, rect.height - 16.0f},
                         0.5f, 6, accent);

    const float avatarRadius = std::clamp(rect.height * 0.40f, 20.0f, 30.0f);
    const Vector2 avatarCenter{rect.x + 14.0f + avatarRadius, rect.y + rect.height * 0.5f};
    if (app.HasInstructorAvatarTexture()) {
        if (speaking) {
            const float pulse = 0.18f + 0.10f * std::sin(app.Elapsed() * 9.0f);
            DrawCircleV(avatarCenter, avatarRadius + 3.5f, Fade(accent, pulse));
        }
        const Texture2D& avatar = app.InstructorAvatarTexture();
        const float diameter = avatarRadius * 2.0f;
        DrawCircleV({avatarCenter.x + 1.5f, avatarCenter.y + 2.5f}, avatarRadius, Fade(BLACK, 0.35f));
        DrawTexturePro(avatar,
                       {0.0f, 0.0f, static_cast<float>(avatar.width), static_cast<float>(avatar.height)},
                       {avatarCenter.x, avatarCenter.y, diameter, diameter},
                       {avatarRadius, avatarRadius}, 0.0f, WHITE);
        DrawRing(avatarCenter, avatarRadius - 1.6f, avatarRadius + 0.6f, 0.0f, 360.0f, 64, accent);
    } else {
        UiInstructorAvatar(avatarCenter, avatarRadius, mood, app.Elapsed(), speaking);
    }

    const float textX = avatarCenter.x + avatarRadius + 14.0f;
    const float textW = rect.x + rect.width - textX - 14.0f;

    UiBold(app, "INSTRUCTOR ANEEQ", textX, rect.y + 6.0f, 14.5f, colors::kGold);
    if (roleTag != nullptr && roleTag[0] != '\0') {
        const float nameW = MeasureTextEx(app.BoldFont(), "INSTRUCTOR ANEEQ", 14.5f, 0.6f).x;
        UiText(app, roleTag, textX + nameW + 10.0f, rect.y + 7.0f, 13.0f, colors::kMuted);
    }

    // Animated radio audio equalizer bars when speaking
    if (speaking) {
        const float eqX = rect.x + rect.width - 28.0f;
        const float eqBaseY = rect.y + 19.0f;
        for (int i = 0; i < 3; ++i) {
            const float h = 4.0f + 7.0f * (0.5f + 0.5f * std::sin(app.Elapsed() * 14.0f + static_cast<float>(i) * 1.9f));
            DrawRectangleRounded({eqX + static_cast<float>(i) * 5.0f, eqBaseY - h, 3.0f, h}, 0.4f, 4, accent);
        }
    }

    const float fontSize = rect.height >= 72.0f ? 16.0f : 15.5f;
    const float lineHeight = rect.height >= 72.0f ? 19.0f : 17.5f;
    UiWrapped(app, text, {textX, rect.y + 23.0f, textW, rect.height - 26.0f}, fontSize, lineHeight, colors::kText);
}

void UiFiveRings(const App& app, Vector2 center, float radius, bool labels) {
    DrawCircleV(center, radius, {241, 237, 225, 255});
    DrawCircleV(center, radius * 0.4f, {233, 227, 210, 255});
    DrawCircleV(center, radius * 0.2f, {186, 54, 52, 255});
    for (int ring = 1; ring <= 5; ++ring) {
        const float r = radius * static_cast<float>(ring) / 5.0f;
        DrawRing(center, r - (radius > 100.0f ? 1.25f : 0.8f), r + 0.35f,
                 0.0f, 360.0f, 96, {56, 57, 54, 255});
    }
    if (labels) {
        const float fontSize = radius > 100.0f ? 15.0f : 11.0f;
        const Font& font = app.BoldFont();
        for (int score = 1; score <= 4; ++score) {
            char text[2] = {static_cast<char>('0' + score), '\0'};
            const Vector2 sz = MeasureTextEx(font, text, fontSize, 0.0f);
            const float x = center.x + radius * (1.1f - static_cast<float>(score) * 0.2f);
            DrawTextEx(font, text, {x - sz.x * 0.5f, center.y - sz.y * 0.5f},
                       fontSize, 0.0f, {79, 77, 68, 255});
        }
        const Vector2 sz5 = MeasureTextEx(font, "5", fontSize, 0.0f);
        DrawTextEx(font, "5", {center.x - sz5.x * 0.5f, center.y - sz5.y * 0.5f},
                   fontSize, 0.0f, colors::kPaper);
    }
}

void UiDashedCircle(Vector2 center, float radius, float thickness, Color color) {
    if (radius < 2.0f) return;
    for (int i = 0; i < 36; ++i) {
        const float a = static_cast<float>(i) * 10.0f * DEG2RAD;
        const float b = a + 5.5f * DEG2RAD;
        DrawLineEx({center.x + std::cos(a) * radius, center.y + std::sin(a) * radius},
                   {center.x + std::cos(b) * radius, center.y + std::sin(b) * radius},
                   thickness, color);
    }
}

void UiArrow(Vector2 start, Vector2 end, float thickness, Color color) {
    Vector2 delta = Vector2Subtract(end, start);
    const float length = Vector2Length(delta);
    if (length < 3.0f) { DrawCircleV(end, 2.5f, color); return; }
    delta = Vector2Scale(delta, 1.0f / length);
    DrawLineEx(start, end, thickness, color);
    DrawLineEx(end, {end.x - delta.x * 8.0f + delta.y * 4.0f,
                     end.y - delta.y * 8.0f - delta.x * 4.0f}, thickness, color);
    DrawLineEx(end, {end.x - delta.x * 8.0f - delta.y * 4.0f,
                     end.y - delta.y * 8.0f + delta.x * 4.0f}, thickness, color);
}

float UiEaseOutBack(float t) {
    const float u = std::clamp(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}

std::string FormatGroupedNumber(int number) {
    const bool neg = number < 0;
    const std::string digits = std::to_string(neg ? -static_cast<long long>(number) : static_cast<long long>(number));
    std::string out;
    if (neg) out.push_back('-');
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i > 0 && (digits.size() - i) % 3 == 0) out.push_back(',');
        out.push_back(digits[i]);
    }
    return out;
}

}  // namespace sr
