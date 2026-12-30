// ============================================================================
// ui.cpp — Reusable User Interface Drawing Helpers
// ============================================================================
// This file implements all shared visual building blocks used across the
// game's screens:
//   1. Private helper functions (recursive comma formatter, instructor mood
//      accent colors).
//   2. Text drawing helpers (regular, bold, horizontally centered, and
//      automatic word-wrapping inside a box).
//   3. Layout widgets (rounded panels, standard buttons, pill toggle buttons,
//      bottom footer bar, and aspect-preserving cover images).
//   4. Gameplay visual widgets (dynamic crosshair with reload bar and
//      hitmarkers, rotated weapon sprite with 2x2 matrix muzzle tracking,
//      instructor dialogue banner, dashed circles, and arrows).
//   5. Animation easing and number formatting helpers.
// ============================================================================

#include "ui.hpp"
#include "raymath.h"

#include <cctype>
#include <cmath>
#include <cstring>
#include <string>

namespace sr {

// ============================================================================
// Private Helper Functions (Only Visible Inside This File)
// ============================================================================
namespace {

// Recursion (Lectures 28-30): formats a non-negative integer with thousands
// commas (for example, 12500 becomes "12,500").
std::string FormatPositiveGroupedRecursive(long long value) {
    // Base case: numbers under 1000 need no comma.
    if (value < 1000) {
        return std::to_string(value);
    }

    // Extract the rightmost 3 digits and pad with leading zeroes so that
    // values like 1005 produce "005" instead of "5".
    long long lastThreeDigits = value % 1000;
    std::string group = std::to_string(lastThreeDigits);
    while (group.size() < 3) {
        group = "0" + group;
    }

    // Recursive step: format the remaining higher digits, then attach "," + group.
    std::string higherDigits = FormatPositiveGroupedRecursive(value / 1000);
    return higherDigits + "," + group;
}

// Returns the highlight color matching the instructor's current emotion.
Color MoodAccent(InstructorMood mood) {
    if (mood == MOOD_ALERT) {
        return colors::kOrange;
    }
    if (mood == MOOD_PROUD || mood == MOOD_EXCITED) {
        return colors::kGreen;
    }
    if (mood == MOOD_NEUTRAL) {
        return colors::kBlue;
    }
    return colors::kGold;
}

}  // namespace

// ============================================================================
// Text Drawing Helpers
// ============================================================================

// Draws regular-weight text at (x, y) using the app's loaded regular font.
void UiText(const App& app, const char* text, float x, float y, float size, Color color) {
    Vector2 position = {x, y};
    DrawTextEx(app.RegularFont(), text, position, size, 0.5f, color);
}

// Draws bold text at (x, y) using the app's loaded bold font.
void UiBold(const App& app, const char* text, float x, float y, float size, Color color) {
    Vector2 position = {x, y};
    DrawTextEx(app.BoldFont(), text, position, size, 0.6f, color);
}

// Draws text horizontally centered around centerX at vertical position y.
void UiCentered(const App& app, const char* text, float centerX, float y, float size, Color color, bool bold) {
    // Pick the font and letter spacing based on whether bold was requested.
    const Font* font = &app.RegularFont();
    float letterSpacing = 0.5f;
    if (bold) {
        font = &app.BoldFont();
        letterSpacing = 0.6f;
    }

    // Measure the rendered width so we can shift left by half the width.
    Vector2 measuredSize = MeasureTextEx(*font, text, size, letterSpacing);
    float drawX = centerX - (measuredSize.x * 0.5f);
    Vector2 position = {drawX, y};
    DrawTextEx(*font, text, position, size, letterSpacing, color);
}

// Draws multi-line text inside rect, wrapping words automatically when a line
// would exceed rect.width and stopping before overflowing rect.height.
// Returns the total vertical height (in pixels) used by the drawn lines.
float UiWrapped(const App& app, const char* text, Rectangle rect, float size, float lineHeight, Color color) {
    std::string currentLine;
    const char* cursor = text;
    float currentY = rect.y;

    while (*cursor != '\0') {
        // Skip leading spaces, tabs, and carriage returns before the next word.
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r') {
            ++cursor;
        }
        if (*cursor == '\0') {
            break;
        }

        // If we hit an explicit newline character, draw the current line and move down.
        if (*cursor == '\n') {
            UiText(app, currentLine.c_str(), rect.x, currentY, size, color);
            currentLine.clear();
            currentY += lineHeight;
            ++cursor;
            continue;
        }

        // Read characters until the next whitespace character to extract one word.
        const char* wordStart = cursor;
        while (*cursor != '\0' && !std::isspace(static_cast<unsigned char>(*cursor))) {
            ++cursor;
        }
        std::size_t wordLength = static_cast<std::size_t>(cursor - wordStart);
        std::string word(wordStart, wordLength);

        // Build what the line would look like if we append this word.
        std::string candidateLine;
        if (currentLine.empty()) {
            candidateLine = word;
        } else {
            candidateLine = currentLine + " " + word;
        }

        // Check whether adding this word makes the line wider than the box.
        bool exceedsBoxWidth = false;
        if (!currentLine.empty()) {
            float candidateWidth = MeasureTextEx(app.RegularFont(), candidateLine.c_str(), size, 0.5f).x;
            if (candidateWidth > rect.width) {
                exceedsBoxWidth = true;
            }
        }

        if (exceedsBoxWidth) {
            // Stop early if drawing this line would extend past the bottom edge.
            if (currentY + size > rect.y + rect.height) {
                return currentY - rect.y;
            }
            UiText(app, currentLine.c_str(), rect.x, currentY, size, color);
            currentY += lineHeight;
            currentLine = word;
        } else {
            currentLine = candidateLine;
        }
    }

    // Draw any leftover text on the final line if it fits inside the box height.
    if (!currentLine.empty() && currentY + size <= rect.y + rect.height) {
        UiText(app, currentLine.c_str(), rect.x, currentY, size, color);
        currentY += lineHeight;
    }

    return currentY - rect.y;
}

// ============================================================================
// Panels, Buttons, Footer, and Background Image Helpers
// ============================================================================

// Draws a rounded rectangular panel with a soft drop shadow and crisp border.
void UiPanel(Rectangle rect, float roundness, Color fill, Color border, float borderWidth) {
    Rectangle shadowRect = {rect.x + 2.0f, rect.y + 4.0f, rect.width, rect.height};
    DrawRectangleRounded(shadowRect, roundness, 16, Fade(BLACK, 0.28f));
    DrawRectangleRounded(rect, roundness, 16, fill);
    DrawRectangleRoundedLinesEx(rect, roundness, 16, borderWidth, border);
}

// Draws an interactive rounded button with hover lift, focus highlight, and
// primary (gold) or secondary (dark slate) styling.
void UiButton(const App& app, const char* label, Rectangle rect, bool enabled, bool focused, bool primary) {
    bool isHovered = enabled && CheckCollisionPointRec(app.Mouse(), rect);
    bool isHighlighted = isHovered || focused;

    // Choose background fill color based on enabled, hover, and primary flags.
    Color backgroundColor = colors::kPanel;
    if (!enabled) {
        backgroundColor = colors::kInset;
    } else if (isHovered) {
        if (primary) {
            backgroundColor = Color{255, 210, 82, 255};
        } else {
            backgroundColor = colors::kPanelHi;
        }
    } else {
        if (primary) {
            backgroundColor = colors::kGold;
        } else {
            backgroundColor = colors::kPanel;
        }
    }

    // Choose text color for strong contrast against the background.
    Color textColor = colors::kText;
    if (!enabled) {
        textColor = Color{104, 114, 124, 255};
    } else if (primary) {
        textColor = colors::kBg;
    }

    // Slightly shrink the font size for very long button labels.
    float fontSize = 21.0f;
    if (std::strlen(label) > 42) {
        fontSize = 18.0f;
    }

    // Lift the button upward slightly and darken its shadow when hovered.
    float hoverOffsetY = 0.0f;
    float shadowAlpha = 0.22f;
    if (isHovered) {
        hoverOffsetY = -1.5f;
        shadowAlpha = 0.34f;
    }

    Rectangle drawRect = {rect.x, rect.y + hoverOffsetY, rect.width, rect.height};
    Rectangle shadowRect = {rect.x + 2.0f, rect.y + 5.0f, rect.width, rect.height};
    DrawRectangleRounded(shadowRect, 0.16f, 14, Fade(BLACK, shadowAlpha));
    DrawRectangleRounded(drawRect, 0.16f, 14, backgroundColor);

    // Secondary enabled buttons get a slim vertical accent bar on the left edge.
    if (enabled && !primary) {
        Color accentColor = Fade(colors::kBorder, 0.45f);
        if (isHighlighted) {
            accentColor = colors::kGold;
        }
        Rectangle accentStrip = {drawRect.x + 1.0f, drawRect.y + 6.0f, 3.5f, drawRect.height - 12.0f};
        DrawRectangleRounded(accentStrip, 0.5f, 8, accentColor);
    }

    // Draw the button outline (thicker and gold when highlighted).
    float borderThickness = 1.0f;
    if (isHighlighted) {
        borderThickness = 2.0f;
    }

    Color borderColor = Fade(colors::kBorder, 0.38f);
    if (enabled && isHighlighted) {
        borderColor = colors::kGold;
    }
    DrawRectangleRoundedLinesEx(drawRect, 0.16f, 14, borderThickness, borderColor);

    // Draw the centered bold label inside the button.
    float labelCenterX = drawRect.x + (drawRect.width * 0.5f);
    float labelY = drawRect.y + ((drawRect.height - fontSize) * 0.5f) - 1.0f;
    UiCentered(app, label, labelCenterX, labelY, fontSize, textColor, true);
}

// Draws a compact rounded pill toggle button (used for mode selectors and audio toggles).
void UiPillButton(const App& app, const char* label, Rectangle rect, bool active) {
    bool isHovered = CheckCollisionPointRec(app.Mouse(), rect);

    float fontSize = 16.0f;
    if (rect.width < 140.0f) {
        fontSize = 14.5f;
    }

    // Select fill, border, and text colors for active, hovered, or idle states.
    Color fillColor = colors::kInset;
    float borderThickness = 1.0f;
    Color borderColor = Fade(colors::kBorder, 0.35f);
    Color textColor = colors::kMuted;

    if (active) {
        fillColor = colors::kGold;
        borderThickness = 1.8f;
        borderColor = colors::kGold;
        textColor = colors::kBg;
    } else if (isHovered) {
        fillColor = colors::kPanelHi;
        borderColor = colors::kBorder;
        textColor = colors::kText;
    }

    DrawRectangleRounded(rect, 0.45f, 14, fillColor);
    DrawRectangleRoundedLinesEx(rect, 0.45f, 14, borderThickness, borderColor);

    float labelCenterX = rect.x + (rect.width * 0.5f);
    float labelY = rect.y + ((rect.height - fontSize) * 0.5f);
    UiCentered(app, label, labelCenterX, labelY, fontSize, textColor, true);
}

// Draws the dark bottom status/shortcut bar shared by menu screens.
void UiFooter(const App& app, const char* text) {
    int barTopY = kScreenHeight - kBottomBarHeight;
    DrawRectangle(0, barTopY, kScreenWidth, kBottomBarHeight, colors::kInset);
    DrawLine(24, barTopY, kScreenWidth - 24, barTopY, Fade(colors::kBorder, 0.24f));
    UiCentered(app, text, static_cast<float>(kScreenWidth) * 0.5f, 689.0f, 17.5f, colors::kMuted, false);
}

// Draws a texture so it completely covers the destination rectangle without
// stretching (aspect-preserving "cover" crop used for video, portraits, and backdrops).
void UiDrawTextureCover(const Texture2D& tex, Rectangle dst, float yAlign) {
    float textureWidth = static_cast<float>(tex.width);
    float textureHeight = 1.0f;
    if (tex.height > 1) {
        textureHeight = static_cast<float>(tex.height);
    }

    float destinationHeight = 1.0f;
    if (dst.height > 1.0f) {
        destinationHeight = dst.height;
    }

    float sourceAspect = textureWidth / textureHeight;
    float destinationAspect = dst.width / destinationHeight;

    // Crop either the left/right edges or the top/bottom edges to match aspects.
    Rectangle sourceRect = {0.0f, 0.0f, textureWidth, textureHeight};
    if (sourceAspect > destinationAspect) {
        sourceRect.width = textureHeight * destinationAspect;
        sourceRect.x = (textureWidth - sourceRect.width) * 0.5f;
    } else {
        sourceRect.height = textureWidth / destinationAspect;
        sourceRect.y = (textureHeight - sourceRect.height) * yAlign;
    }

    Vector2 origin = {0.0f, 0.0f};
    DrawTexturePro(tex, sourceRect, dst, origin, 0.0f, WHITE);
}

// ============================================================================
// Gameplay Visual Widgets
// ============================================================================

// Draws the dynamic aiming crosshair with recoil spread expansion, active-reload
// progress ring and bar, hostage "no-shoot" warning, and diagonal hitmarker ticks.
void UiCrosshair(Vector2 point,
                 float flash,
                 float spreadPx,
                 float hitmarkerAlpha,
                 bool hitmarkerGold,
                 float reloadProgress,
                 int hoverKind,
                 ActiveReloadState reloadState,
                 bool activeBoost,
                 ReticleStyle reticleStyle) {
    // Expand the crosshair gap and arm length briefly right after firing.
    float flashGapBonus = 0.0f;
    float armLength = 10.5f;
    if (flash > 0.0f) {
        flashGapBonus = 4.5f;
        armLength = 14.0f;
    }

    float centerGap = ClampFloat(4.0f + (spreadPx * 0.42f) + flashGapBonus, 4.0f, 26.0f);
    float outerRadius = armLength + centerGap;

    // Choose crosshair color: red on hostage, green on target, cyan if boosted, else gold.
    Color crosshairColor = colors::kGold;
    if (hoverKind == 2) {
        crosshairColor = Color{248, 86, 76, 255};
    } else if (hoverKind == 1) {
        crosshairColor = colors::kGreen;
    } else if (activeBoost) {
        crosshairColor = Color{112, 232, 248, 255};
    }

    bool isReloading = (reloadProgress > 0.0f && reloadProgress < 1.0f);

    // Draw a subtle cyan halo when an active-reload boost is active (and not reloading).
    if (activeBoost && !isReloading) {
        DrawRing(point, 15.0f, 16.6f, 0.0f, 360.0f, 36, Fade(Color{112, 232, 248, 255}, 0.52f));
    }

    // Draw the circular reload ring and horizontal active-reload timing bar.
    if (isReloading) {
        bool isJammed = (reloadState == RELOAD_JAMMED);

        // Dark background track ring.
        DrawRing(point, 18.0f, 21.5f, 0.0f, 360.0f, 40, Fade(BLACK, 0.55f));

        // Gold sweet-spot arc around the ring (hidden if the player jammed the reload).
        if (!isJammed) {
            float sweetSpotStartDeg = -90.0f + (360.0f * kActiveReloadMin);
            float sweetSpotEndDeg = -90.0f + (360.0f * kActiveReloadMax);
            DrawRing(point, 18.0f, 22.2f, sweetSpotStartDeg, sweetSpotEndDeg, 24, Fade(colors::kGold, 0.62f));
        }

        // Progress arc filling clockwise from 12 o'clock (-90 degrees).
        Color progressRingColor = colors::kGold;
        if (isJammed) {
            progressRingColor = Color{246, 82, 74, 255};
        }
        float progressEndDeg = -90.0f + (360.0f * reloadProgress);
        DrawRing(point, 18.5f, 21.0f, -90.0f, progressEndDeg, 40, progressRingColor);

        // Horizontal active-reload timing bar positioned right underneath the crosshair.
        float barWidth = 74.0f;
        float barHeight = 7.0f;
        float barX = point.x - (barWidth * 0.5f);
        float barY = point.y + 27.0f;

        Rectangle barOutline = {barX - 1.5f, barY - 1.5f, barWidth + 3.0f, barHeight + 3.0f};
        DrawRectangleRounded(barOutline, 0.5f, 6, Fade(BLACK, 0.72f));

        Rectangle barTrack = {barX, barY, barWidth, barHeight};
        DrawRectangleRounded(barTrack, 0.5f, 6, Color{34, 41, 49, 255});

        if (!isJammed) {
            float zoneX = barX + (barWidth * kActiveReloadMin);
            float zoneWidth = barWidth * (kActiveReloadMax - kActiveReloadMin);
            bool inSweetSpot = (reloadProgress >= kActiveReloadMin && reloadProgress <= kActiveReloadMax);

            Color zoneColor = colors::kGold;
            if (inSweetSpot) {
                zoneColor = Color{255, 236, 130, 255};
            }

            Rectangle sweetSpotRect = {zoneX, barY, zoneWidth, barHeight};
            DrawRectangleRec(sweetSpotRect, zoneColor);
        } else {
            Rectangle jammedBar = {barX, barY, barWidth * reloadProgress, barHeight};
            DrawRectangleRounded(jammedBar, 0.5f, 6, Color{236, 78, 66, 255});
        }

        // White vertical needle moving across the reload bar.
        float needleX = barX + (barWidth * reloadProgress);
        Rectangle needleRect = {needleX - 1.5f, barY - 2.0f, 3.0f, barHeight + 4.0f};
        DrawRectangleRec(needleRect, WHITE);
    }

    // Show a faint dashed spread circle when weapon inaccuracy becomes wide.
    if (spreadPx > 14.0f) {
        float spreadRadius = ClampFloat(spreadPx * 0.85f, 0.0f, 42.0f);
        UiDashedCircle(point, spreadRadius, 1.0f, Fade(crosshairColor, 0.22f));
    }

    // Draw a red "do not shoot" circle-with-slash icon when aiming at a hostage.
    if (hoverKind == 2) {
        Color warningRed = Color{248, 86, 76, 255};
        DrawRing(point, 11.5f, 13.5f, 0.0f, 360.0f, 32, Fade(warningRed, 0.85f));
        Vector2 slashStart = {point.x - 8.5f, point.y - 8.5f};
        Vector2 slashEnd = {point.x + 8.5f, point.y + 8.5f};
        DrawLineEx(slashStart, slashEnd, 2.0f, Fade(warningRed, 0.9f));
    }

    // Draw the active reticle style (Classic Cross, Precision Dot, Holo Ring, or Chevron)
    if (reticleStyle == RETICLE_DOT) {
        // Ultra-clean precision glowing center dot + subtle spread corner ticks
        DrawCircleV(point, 4.4f, Fade(BLACK, 0.72f));
        DrawCircleV(point, 2.7f, crosshairColor);
        DrawCircleV(point, 1.1f, Fade(WHITE, 0.85f));
        float tickInner = centerGap + 4.0f;
        float tickOuter = tickInner + 4.5f;
        const Vector2 tStarts[4] = {
            {point.x - tickOuter, point.y},
            {point.x + tickInner, point.y},
            {point.x, point.y - tickOuter},
            {point.x, point.y + tickInner}
        };
        const Vector2 tEnds[4] = {
            {point.x - tickInner, point.y},
            {point.x + tickOuter, point.y},
            {point.x, point.y - tickInner},
            {point.x, point.y + tickOuter}
        };
        for (int i = 0; i < 4; ++i) {
            DrawLineEx(tStarts[i], tEnds[i], 2.8f, Fade(BLACK, 0.45f));
            DrawLineEx(tStarts[i], tEnds[i], 1.3f, Fade(crosshairColor, 0.72f));
        }
    } else if (reticleStyle == RETICLE_HOLO) {
        // EOTech-style holographic circle-dot reticle with cardinal hash ticks
        float holoRadius = ClampFloat(10.5f + (spreadPx * 0.36f) + (flashGapBonus * 0.75f), 10.5f, 26.0f);
        DrawRing(point, holoRadius - 2.2f, holoRadius + 2.2f, 0.0f, 360.0f, 44, Fade(BLACK, 0.55f));
        DrawRing(point, holoRadius - 0.9f, holoRadius + 0.9f, 0.0f, 360.0f, 44, crosshairColor);
        float hashLen = 4.5f;
        const Vector2 hStarts[4] = {
            {point.x - holoRadius - hashLen, point.y},
            {point.x + holoRadius, point.y},
            {point.x, point.y - holoRadius - hashLen},
            {point.x, point.y + holoRadius}
        };
        const Vector2 hEnds[4] = {
            {point.x - holoRadius, point.y},
            {point.x + holoRadius + hashLen, point.y},
            {point.x, point.y - holoRadius},
            {point.x, point.y + holoRadius + hashLen}
        };
        for (int i = 0; i < 4; ++i) {
            DrawLineEx(hStarts[i], hEnds[i], 3.4f, Fade(BLACK, 0.62f));
            DrawLineEx(hStarts[i], hEnds[i], 1.6f, crosshairColor);
        }
        DrawCircleV(point, 3.2f, Fade(BLACK, 0.70f));
        DrawCircleV(point, 1.9f, crosshairColor);
    } else if (reticleStyle == RETICLE_CHEVRON) {
        // Tactical ACOG chevron caret (apex aligned cleanly to exact aim point) + side ticks
        float leg = 9.5f;
        Vector2 leftLeg = {point.x - leg, point.y + leg};
        Vector2 rightLeg = {point.x + leg, point.y + leg};
        DrawLineEx(leftLeg, point, 4.0f, Fade(BLACK, 0.72f));
        DrawLineEx(point, rightLeg, 4.0f, Fade(BLACK, 0.72f));
        DrawLineEx(leftLeg, point, 2.0f, crosshairColor);
        DrawLineEx(point, rightLeg, 2.0f, crosshairColor);
        DrawCircleV(point, 1.5f, Fade(WHITE, 0.85f));
        float stadiaIn = centerGap + 6.0f;
        float stadiaOut = stadiaIn + 7.5f;
        DrawLineEx({point.x - stadiaOut, point.y}, {point.x - stadiaIn, point.y}, 3.2f, Fade(BLACK, 0.55f));
        DrawLineEx({point.x + stadiaIn, point.y}, {point.x + stadiaOut, point.y}, 3.2f, Fade(BLACK, 0.55f));
        DrawLineEx({point.x - stadiaOut, point.y}, {point.x - stadiaIn, point.y}, 1.5f, Fade(crosshairColor, 0.82f));
        DrawLineEx({point.x + stadiaIn, point.y}, {point.x + stadiaOut, point.y}, 1.5f, Fade(crosshairColor, 0.82f));
    } else {
        // Classic 4-arm crosshair with dark outlines and center aiming dot
        const Vector2 armStarts[4] = {
            {point.x - outerRadius, point.y},
            {point.x + centerGap, point.y},
            {point.x, point.y - outerRadius},
            {point.x, point.y + centerGap}
        };
        const Vector2 armEnds[4] = {
            {point.x - centerGap, point.y},
            {point.x + outerRadius, point.y},
            {point.x, point.y - centerGap},
            {point.x, point.y + outerRadius}
        };
        for (int armIndex = 0; armIndex < 4; ++armIndex) {
            DrawLineEx(armStarts[armIndex], armEnds[armIndex], 3.8f, Fade(BLACK, 0.65f));
            DrawLineEx(armStarts[armIndex], armEnds[armIndex], 1.7f, crosshairColor);
        }
        DrawCircleV(point, 1.7f, crosshairColor);
    }

    // Draw the diagonal "X" hitmarker ticks briefly after a scored hit.
    if (hitmarkerAlpha > 0.01f) {
        Color baseHitmarkerColor = colors::kGreen;
        float outerDistance = 12.5f;
        if (hitmarkerGold) {
            baseHitmarkerColor = colors::kGold;
            outerDistance = 15.0f;
        }
        Color hitmarkerColor = Fade(baseHitmarkerColor, hitmarkerAlpha);

        const float diagonalDirs[4][2] = {
            {-1.0f, -1.0f},
            {1.0f, -1.0f},
            {-1.0f, 1.0f},
            {1.0f, 1.0f}
        };
        for (int tickIndex = 0; tickIndex < 4; ++tickIndex) {
            float dirX = diagonalDirs[tickIndex][0];
            float dirY = diagonalDirs[tickIndex][1];
            Vector2 innerPoint = {point.x + (dirX * 6.0f), point.y + (dirY * 6.0f)};
            Vector2 outerPoint = {point.x + (dirX * outerDistance), point.y + (dirY * outerDistance)};
            DrawLineEx(innerPoint, outerPoint, 3.6f, Fade(BLACK, 0.55f * hitmarkerAlpha));
            DrawLineEx(innerPoint, outerPoint, 2.0f, hitmarkerColor);
        }
    }
}

// Draws a scaled, rotated weapon sprite centered at center and returns the
// exact screen position of its barrel tip (muzzle) for muzzle-flash placement.
Vector2 UiGunSprite(const App& app,
                    int index,
                    Vector2 center,
                    float maxW,
                    float maxH,
                    float angleDeg,
                    GunFinish finish) {
    // Normalized vertical muzzle height (0 = top of sprite, 1 = bottom) for each gun.
    const float kMuzzleRelY[kGunCount] = {0.155f, 0.328f, 0.327f, 0.253f, 0.414f, 0.178f};
    int safeIndex = ClampInt(index, 0, kGunCount - 1);
    const Texture2D* texture = app.GunTexture(safeIndex);

    // Fallback position if the gun texture is missing.
    if (texture == nullptr || texture->width <= 0 || texture->height <= 0) {
        return {center.x - (maxW * 0.45f), center.y - (maxH * 0.2f)};
    }

    // Compute a uniform scale factor so the gun fits inside maxW x maxH without distortion.
    float textureWidth = static_cast<float>(texture->width);
    float textureHeight = static_cast<float>(texture->height);
    float scaleX = maxW / textureWidth;
    float scaleY = maxH / textureHeight;
    float scale = scaleY;
    if (scaleX < scaleY) {
        scale = scaleX;
    }

    float drawWidth = textureWidth * scale;
    float drawHeight = textureHeight * scale;
    Rectangle sourceRect = {0.0f, 0.0f, textureWidth, textureHeight};
    Vector2 origin = {drawWidth * 0.5f, drawHeight * 0.5f};

    // Choose metallic color tint based on unlocked weapon finish.
    Color spriteTint = WHITE;
    if (finish == FINISH_CARBON) {
        spriteTint = Color{118, 130, 144, 255};
    } else if (finish == FINISH_GOLD) {
        spriteTint = Color{255, 214, 102, 255};
    }

    // Draw a soft shadow slightly below/right of the weapon, then the weapon itself.
    Rectangle shadowDest = {center.x + 3.0f, center.y + 5.0f, drawWidth, drawHeight};
    Rectangle spriteDest = {center.x, center.y, drawWidth, drawHeight};
    DrawTexturePro(*texture, sourceRect, shadowDest, origin, angleDeg, Fade(BLACK, 0.42f));
    DrawTexturePro(*texture, sourceRect, spriteDest, origin, angleDeg, spriteTint);

    // Subtle additive metallic sheen pass for Carbon and Gold mastery finishes.
    if (finish == FINISH_GOLD || finish == FINISH_CARBON) {
        float sheenPulse = 0.55f + 0.45f * std::sin(app.Elapsed() * 2.6f + static_cast<float>(safeIndex));
        Color sheenTint = (finish == FINISH_GOLD)
            ? Fade(Color{255, 232, 136, 255}, 0.16f + 0.12f * sheenPulse)
            : Fade(Color{165, 198, 232, 255}, 0.10f + 0.06f * sheenPulse);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawTexturePro(*texture, sourceRect, spriteDest, origin, angleDeg, sheenTint);
        EndBlendMode();
    }

    // 2x2 Rotation Matrix (Lectures 31-32): rotates barrel tip into screen coordinates.
    float rotMatrix[2][2] = {};
    float rotatedX = 0.0f;
    float rotatedY = 0.0f;
    float localMuzzleX = -drawWidth * 0.48f;
    float localMuzzleY = (kMuzzleRelY[safeIndex] - 0.5f) * drawHeight;

    BuildRotationMatrix2D(angleDeg, rotMatrix);
    MultiplyMatrix2x2Vec(rotMatrix, localMuzzleX, localMuzzleY, rotatedX, rotatedY);
    return {center.x + rotatedX, center.y + rotatedY};
}

// Draws a glowing tactical red laser beam from the gun barrel tip to the aim point.
void UiLaserSight(Vector2 muzzlePos, Vector2 aimPoint, float elapsed) {
    float flicker = 0.86f + 0.14f * std::sin(elapsed * 28.0f);
    Color outerGlow = Fade(Color{255, 36, 36, 255}, 0.16f * flicker);
    Color midBeam = Fade(Color{255, 58, 52, 255}, 0.45f * flicker);
    Color coreBeam = Fade(Color{255, 198, 190, 255}, 0.86f * flicker);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawLineEx(muzzlePos, aimPoint, 7.0f, outerGlow);
    DrawLineEx(muzzlePos, aimPoint, 2.8f, midBeam);
    DrawLineEx(muzzlePos, aimPoint, 1.15f, coreBeam);

    // Bright red laser dot glowing right on the target at the cursor
    DrawCircleV(aimPoint, 8.5f, Fade(Color{255, 38, 38, 255}, 0.24f * flicker));
    DrawCircleV(aimPoint, 4.2f, Fade(Color{255, 64, 58, 255}, 0.65f * flicker));
    DrawCircleV(aimPoint, 1.9f, Color{255, 224, 218, 255});
    EndBlendMode();
}

// Draws Instructor Aneeq's dialogue card with his circular portrait, mood
// color accent, animated voice bars while speaking, and word-wrapped text.
void UiInstructorBanner(const App& app,
                        Rectangle rect,
                        const char* roleTag,
                        const char* text,
                        InstructorMood mood,
                        bool speaking) {
    Color accentColor = MoodAccent(mood);

    // Brighten and thicken the border while the instructor is actively speaking.
    Color borderColor = Fade(accentColor, 0.55f);
    float borderWidth = 1.2f;
    if (speaking) {
        borderColor = accentColor;
        borderWidth = 1.8f;
    }

    Color panelBackground = {20, 27, 35, 242};
    UiPanel(rect, 0.14f, panelBackground, borderColor, borderWidth);

    // Draw a vertical colored mood bar along the left inside edge.
    Rectangle leftAccentBar = {rect.x + 2.0f, rect.y + 8.0f, 3.5f, rect.height - 16.0f};
    DrawRectangleRounded(leftAccentBar, 0.5f, 6, accentColor);

    // Compute the circular avatar's radius and center point.
    float avatarRadius = ClampFloat(rect.height * 0.40f, 20.0f, 30.0f);
    Vector2 avatarCenter = {rect.x + 14.0f + avatarRadius, rect.y + (rect.height * 0.5f)};

    // Pulsing glow halo behind the avatar while speaking.
    if (speaking) {
        float pulseAlpha = 0.18f + (0.10f * std::sin(app.Elapsed() * 9.0f));
        DrawCircleV(avatarCenter, avatarRadius + 3.5f, Fade(accentColor, pulseAlpha));
    }

    // Soft drop shadow behind the avatar circle.
    Vector2 avatarShadow = {avatarCenter.x + 1.5f, avatarCenter.y + 2.5f};
    DrawCircleV(avatarShadow, avatarRadius, Fade(BLACK, 0.35f));

    // Draw the circular portrait image (or a dark placeholder circle if missing).
    if (app.HasTexture(TEX_INSTRUCTOR_AVATAR)) {
        const Texture2D& avatarTexture = app.GetTexture(TEX_INSTRUCTOR_AVATAR);
        Rectangle sourceRect = {0.0f, 0.0f, static_cast<float>(avatarTexture.width), static_cast<float>(avatarTexture.height)};
        Rectangle destRect = {avatarCenter.x, avatarCenter.y, avatarRadius * 2.0f, avatarRadius * 2.0f};
        Vector2 origin = {avatarRadius, avatarRadius};
        DrawTexturePro(avatarTexture, sourceRect, destRect, origin, 0.0f, WHITE);
    } else {
        DrawCircleV(avatarCenter, avatarRadius, Color{28, 36, 46, 255});
    }
    DrawRing(avatarCenter, avatarRadius - 1.6f, avatarRadius + 0.6f, 0.0f, 360.0f, 64, accentColor);

    // Draw the instructor's name and optional role tag to the right of the avatar.
    float textStartX = avatarCenter.x + avatarRadius + 14.0f;
    float textWidth = (rect.x + rect.width) - textStartX - 14.0f;
    UiBold(app, "INSTRUCTOR ANEEQ", textStartX, rect.y + 6.0f, 14.5f, colors::kGold);

    if (roleTag != nullptr && roleTag[0] != '\0') {
        float nameWidth = MeasureTextEx(app.BoldFont(), "INSTRUCTOR ANEEQ", 14.5f, 0.6f).x;
        float roleX = textStartX + nameWidth + 10.0f;
        UiText(app, roleTag, roleX, rect.y + 7.0f, 13.0f, colors::kMuted);
    }

    // Draw three animated audio-level equalizer bars in the top-right while speaking.
    if (speaking) {
        for (int barIndex = 0; barIndex < 3; ++barIndex) {
            float wavePhase = (app.Elapsed() * 14.0f) + (static_cast<float>(barIndex) * 1.9f);
            float normalizedWave = 0.5f + (0.5f * std::sin(wavePhase));
            float barHeight = 4.0f + (7.0f * normalizedWave);
            float barX = (rect.x + rect.width) - 28.0f + (static_cast<float>(barIndex) * 5.0f);
            Rectangle barRect = {barX, rect.y + 19.0f - barHeight, 3.0f, barHeight};
            DrawRectangleRounded(barRect, 0.4f, 4, accentColor);
        }
    }

    // Slightly adjust dialogue font size for compact or taller banners, then wrap.
    float bodyFontSize = 15.5f;
    float bodyLineHeight = 17.5f;
    if (rect.height >= 72.0f) {
        bodyFontSize = 16.0f;
        bodyLineHeight = 19.0f;
    } else if (rect.width < 620.0f) {
        bodyFontSize = 13.8f;
        bodyLineHeight = 16.0f;
    }

    Rectangle bodyRect = {textStartX, rect.y + 23.0f, textWidth, rect.height - 26.0f};
    UiWrapped(app, text, bodyRect, bodyFontSize, bodyLineHeight, colors::kText);
}

// Draws a circle made of 36 evenly spaced dashed arc segments.
void UiDashedCircle(Vector2 center, float radius, float thickness, Color color) {
    if (radius < 2.0f) {
        return;
    }

    for (int segmentIndex = 0; segmentIndex < 36; ++segmentIndex) {
        float startAngle = static_cast<float>(segmentIndex) * 10.0f * DEG2RAD;
        float endAngle = startAngle + (5.5f * DEG2RAD);

        Vector2 startPoint = {
            center.x + (std::cos(startAngle) * radius),
            center.y + (std::sin(startAngle) * radius)
        };
        Vector2 endPoint = {
            center.x + (std::cos(endAngle) * radius),
            center.y + (std::sin(endAngle) * radius)
        };
        DrawLineEx(startPoint, endPoint, thickness, color);
    }
}

// Draws a straight line from start to end with a V-shaped arrowhead at end.
void UiArrow(Vector2 start, Vector2 end, float thickness, Color color) {
    Vector2 delta = Vector2Subtract(end, start);
    float length = Vector2Length(delta);

    // If the arrow is too short to show a head, draw a small dot instead.
    if (length < 3.0f) {
        DrawCircleV(end, 2.5f, color);
        return;
    }

    // Normalize delta to a unit direction vector pointing from start to end.
    Vector2 direction = Vector2Scale(delta, 1.0f / length);
    DrawLineEx(start, end, thickness, color);

    // Step 8px backward along the shaft and 4px sideways for each arrowhead wing.
    Vector2 leftWing = {
        end.x - (direction.x * 8.0f) + (direction.y * 4.0f),
        end.y - (direction.y * 8.0f) - (direction.x * 4.0f)
    };
    Vector2 rightWing = {
        end.x - (direction.x * 8.0f) - (direction.y * 4.0f),
        end.y - (direction.y * 8.0f) + (direction.x * 4.0f)
    };
    DrawLineEx(end, leftWing, thickness, color);
    DrawLineEx(end, rightWing, thickness, color);
}

// ============================================================================
// Animation Easing and Number Formatting Helpers
// ============================================================================

// "Ease-out back" curve: smoothly slides from 0 to 1 with a slight playful
// overshoot past 1.0 before settling back into place.
float UiEaseOutBack(float t) {
    float clampedT = ClampFloat(t, 0.0f, 1.0f);
    float shifted = clampedT - 1.0f;
    float cubicTerm = 2.70158f * shifted * shifted * shifted;
    float quadraticTerm = 1.70158f * shifted * shifted;
    return 1.0f + cubicTerm + quadraticTerm;
}

// Formats any signed integer with thousands commas (e.g., -12500 -> "-12,500").
std::string FormatGroupedNumber(int number) {
    if (number < 0) {
        long long positiveValue = -static_cast<long long>(number);
        return "-" + FormatPositiveGroupedRecursive(positiveValue);
    }
    return FormatPositiveGroupedRecursive(static_cast<long long>(number));
}

}  // namespace sr
