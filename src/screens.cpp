// ============================================================================
// screens.cpp — Rendering Code for All 6 Game Screens
// ============================================================================
// This file draws every screen in the Shooting Range Simulator except the
// end-of-round evaluation clipboard (which lives in src/clipboard.cpp):
//
//   1. DrawMainMenu      — Title, menu buttons, Top-10 leaderboard, instructor
//                          portrait, settings gear button, and settings modal.
//   2. DrawHowToPlay     — Tactical Field Manual showing all 7 live target
//                          types, Active Reload & Combo mechanics, keycaps,
//                          and drill modes.
//   3. DrawTermsAndName  — Five safety acknowledgment checkboxes and the
//                          trainee name entry box.
//   4. DrawGunVault      — 2x3 Armory weapon grid (using a 2D array and nested
//                          row/col loops), weapon stat bars, drill selector,
//                          and Night Ops toggle.
//   5. DrawShootingRange — The live firing bay, targets, visual effects,
//                          weapon recoil, Night Ops flashlight overlay,
//                          top HUD bar, tactical strips, and pause modal.
//   6. DrawEndingScreen  — Thank-you screen shown when exiting or finishing.
//
// Shared helper functions at the top of this file (inside an anonymous
// namespace) draw reusable visual pieces like the animated grid background,
// stat bars, corner brackets, keycaps, target previews, and the settings modal.
// ============================================================================

#include "ui.hpp"
#include "raymath.h"

#include <cmath>
#include <cstdio>

namespace sr {

namespace {

// ----------------------------------------------------------------------------
// Helper: DrawSlateBackground
// Draws the dark blue-gray backdrop with a faint grid and a slowly moving
// gold horizontal scanline used on menus and info screens.
// ----------------------------------------------------------------------------
void DrawSlateBackground(float elapsed) {
    Color topColor = {16, 22, 29, 255};
    Color bottomColor = {9, 13, 18, 255};
    DrawRectangleGradientV(0, 0, kScreenWidth, kScreenHeight, topColor, bottomColor);

    Color verticalGridColor = {22, 29, 36, 255};
    for (int gridX = 0; gridX < kScreenWidth; gridX += 80) {
        DrawLine(gridX, 0, gridX, kScreenHeight, verticalGridColor);
    }

    Color horizontalGridColor = {18, 24, 31, 255};
    for (int gridY = 0; gridY < kScreenHeight; gridY += 80) {
        DrawLine(0, gridY, kScreenWidth, gridY, horizontalGridColor);
    }

    float scanlineFloatY = std::fmod(elapsed * 28.0f, static_cast<float>(kScreenHeight));
    int scanlineY = static_cast<int>(scanlineFloatY);
    Color scanlineColor = Fade(colors::kGold, 0.04f);
    DrawLine(0, scanlineY, kScreenWidth, scanlineY, scanlineColor);
}

// ----------------------------------------------------------------------------
// Helper: DrawStatBar
// Draws one labeled progress bar inside a Gun Vault weapon card (for Score,
// Capacity, Accuracy, or Fire rate).
// ----------------------------------------------------------------------------
void DrawStatBar(const App& app,
                 const char* label,
                 const char* valueText,
                 float x,
                 float y,
                 float ratio,
                 Color fillColor) {
    const float kBarWidth = 184.0f;

    UiText(app, label, x, y, 16.0f, colors::kMuted);

    Vector2 valueSize = MeasureTextEx(app.RegularFont(), valueText, 15.0f, 0.5f);
    float valueX = x + kBarWidth - valueSize.x;
    UiText(app, valueText, valueX, y, 15.0f, colors::kText);

    Rectangle trackRect = {x, y + 18.0f, kBarWidth, 10.0f};
    DrawRectangleRounded(trackRect, 0.5f, 4, colors::kInset);

    float clampedRatio = ClampFloat(ratio, 0.0f, 1.0f);
    Rectangle fillRect = {x, y + 18.0f, kBarWidth * clampedRatio, 10.0f};
    DrawRectangleRounded(fillRect, 0.5f, 4, fillColor);
}

// ----------------------------------------------------------------------------
// Helper: DrawCornerBrackets
// Draws L-shaped tactical brackets at all four corners of a rectangle.
// ----------------------------------------------------------------------------
void DrawCornerBrackets(Rectangle rect, float bracketLength, float thickness, Color color) {
    float left = rect.x;
    float top = rect.y;
    float right = rect.x + rect.width;
    float bottom = rect.y + rect.height;

    // Top-left corner
    DrawLineEx({left, top}, {left + bracketLength, top}, thickness, color);
    DrawLineEx({left, top}, {left, top + bracketLength}, thickness, color);

    // Top-right corner
    DrawLineEx({right, top}, {right - bracketLength, top}, thickness, color);
    DrawLineEx({right, top}, {right, top + bracketLength}, thickness, color);

    // Bottom-left corner
    DrawLineEx({left, bottom}, {left + bracketLength, bottom}, thickness, color);
    DrawLineEx({left, bottom}, {left, bottom - bracketLength}, thickness, color);

    // Bottom-right corner
    DrawLineEx({right, bottom}, {right - bracketLength, bottom}, thickness, color);
    DrawLineEx({right, bottom}, {right, bottom - bracketLength}, thickness, color);
}

// ----------------------------------------------------------------------------
// Helper: DrawSmallSquareButton
// Draws a compact rounded square button (used for "-", "+", and "X" in the
// Settings modal). Highlights when the mouse pointer hovers over it.
// ----------------------------------------------------------------------------
void DrawSmallSquareButton(const App& app,
                           Rectangle buttonRect,
                           const char* label,
                           float fontSize,
                           float labelOffsetY,
                           Color hoverColor) {
    bool isHovered = CheckCollisionPointRec(app.Mouse(), buttonRect);

    Color backgroundColor = colors::kInset;
    Color borderColor = Fade(colors::kBorder, 0.5f);
    Color textColor = colors::kText;

    if (isHovered) {
        backgroundColor = hoverColor;
        borderColor = hoverColor;
        textColor = colors::kBg;
    }

    DrawRectangleRounded(buttonRect, 0.25f, 8, backgroundColor);
    DrawRectangleRoundedLinesEx(buttonRect, 0.25f, 8, 1.2f, borderColor);

    float centerX = buttonRect.x + buttonRect.width * 0.5f;
    UiCentered(app, label, centerX, buttonRect.y + labelOffsetY, fontSize, textColor, true);
}

// ----------------------------------------------------------------------------
// Helper: DrawCircularLogo
// Draws a circular emblem texture with a drop shadow and a colored outer ring.
// ----------------------------------------------------------------------------
void DrawCircularLogo(const Texture2D& texture, Vector2 center, float diameter, Color ringColor) {
    float radius = diameter * 0.5f;

    Vector2 shadowCenter = {center.x + 3.0f, center.y + 5.0f};
    DrawCircleV(shadowCenter, radius, Fade(BLACK, 0.42f));

    DrawRing(center, radius - 0.5f, radius + 2.0f, 0.0f, 360.0f, 72, ringColor);

    Rectangle sourceRect = {
        0.0f,
        0.0f,
        static_cast<float>(texture.width),
        static_cast<float>(texture.height)
    };
    Rectangle destRect = {center.x, center.y, diameter, diameter};
    Vector2 origin = {radius, radius};
    DrawTexturePro(texture, sourceRect, destRect, origin, 0.0f, WHITE);
}

// ----------------------------------------------------------------------------
// Helper: DrawKeycap
// Draws a 3D-styled keyboard keycap (like "LMB", "R", or "Esc") and returns
// its pixel width so the caller can position the next text right beside it.
// ----------------------------------------------------------------------------
float DrawKeycap(const App& app, float x, float y, const char* label, Color accentColor = colors::kGold) {
    Vector2 labelSize = MeasureTextEx(app.BoldFont(), label, 13.5f, 0.6f);
    float keyWidth = labelSize.x + 16.0f;
    if (keyWidth < 30.0f) {
        keyWidth = 30.0f;
    }

    Rectangle baseRect = {x, y + 3.0f, keyWidth, 24.0f};
    Rectangle faceRect = {x, y, keyWidth, 24.0f};

    Color baseColor = {10, 14, 19, 255};
    Color faceColor = {38, 46, 56, 255};
    DrawRectangleRounded(baseRect, 0.28f, 6, baseColor);
    DrawRectangleRounded(faceRect, 0.28f, 6, faceColor);
    DrawRectangleRoundedLinesEx(faceRect, 0.28f, 6, 1.2f, Fade(accentColor, 0.55f));

    // Thin top shine line to give the keycap depth
    Vector2 shineStart = {x + 5.0f, y + 1.5f};
    Vector2 shineEnd = {x + keyWidth - 5.0f, y + 1.5f};
    DrawLineEx(shineStart, shineEnd, 1.0f, Fade(WHITE, 0.16f));

    float centerX = x + keyWidth * 0.5f;
    UiCentered(app, label, centerX, y + 5.0f, 13.5f, accentColor, true);
    return keyWidth;
}

// ----------------------------------------------------------------------------
// Helper: DrawMiniTargetPreview
// Draws the small preview box on the left side of each card in the How to Play
// Target Field Guide (indices 0 through 7).
// ----------------------------------------------------------------------------
void DrawMiniTargetPreview(const App& app, Rectangle bayRect, int cardIndex) {
    float centerX = bayRect.x + bayRect.width * 0.5f;
    float centerY = bayRect.y + bayRect.height * 0.5f;

    Color bayFill = {15, 21, 28, 255};
    DrawRectangleRounded(bayRect, 0.12f, 8, bayFill);
    DrawRectangleRoundedLinesEx(bayRect, 0.12f, 8, 1.0f, Fade(colors::kBorder, 0.28f));

    // Card 4: Blast Canister (drawn from shapes)
    if (cardIndex == 4) {
        float canisterRadius = 22.0f;
        float pulse = 0.65f + 0.35f * std::sin(app.Elapsed() * 9.0f);

        Color glowColor = {255, 92, 42, 255};
        DrawCircleV({centerX, centerY + 2.0f}, canisterRadius * 1.22f, Fade(glowColor, 0.18f * pulse));

        Rectangle bodyRect = {
            centerX - canisterRadius * 0.72f,
            centerY - canisterRadius * 0.92f + 2.0f,
            canisterRadius * 1.44f,
            canisterRadius * 1.84f
        };
        Color bodyFill = {186, 44, 38, 255};
        Color bodyBorder = {255, 168, 86, 255};
        DrawRectangleRounded(bodyRect, 0.25f, 6, bodyFill);
        DrawRectangleRoundedLinesEx(bodyRect, 0.25f, 6, 1.8f, bodyBorder);

        Rectangle capRect = {
            centerX - canisterRadius * 0.42f,
            bodyRect.y - 5.0f,
            canisterRadius * 0.84f,
            7.0f
        };
        Color capColor = {74, 82, 92, 255};
        DrawRectangleRounded(capRect, 0.4f, 4, capColor);

        Rectangle bandRect = {bodyRect.x + 2.0f, centerY - 4.0f, bodyRect.width - 4.0f, 13.0f};
        DrawRectangleRec(bandRect, colors::kGold);
        UiCentered(app, "TNT", centerX, centerY - 4.0f, 12.5f, colors::kBg, true);

        Color blinkLightColor = {255, 224, 96, 255};
        DrawCircleV({centerX, bodyRect.y + 8.0f}, 3.5f, Fade(blinkLightColor, pulse));

        Rectangle bracketBox = {
            bodyRect.x - 5.0f,
            bodyRect.y - 7.0f,
            bodyRect.width + 10.0f,
            bodyRect.height + 12.0f
        };
        DrawCornerBrackets(bracketBox, 9.0f, 2.0f, colors::kOrange);
        return;
    }

    // Card 5: Slow-Mo Chrono Orb (animated spinning clock orb)
    if (cardIndex == 5) {
        float orbRadius = 24.0f;
        const Color kCyan = {92, 232, 255, 255};
        float pulse = 0.65f + 0.35f * std::sin(app.Elapsed() * 7.5f);
        Vector2 orbCenter = {centerX, centerY};

        DrawCircleV(orbCenter, orbRadius * 1.25f, Fade(kCyan, 0.16f * pulse));

        Color orbFill = {20, 48, 66, 240};
        DrawCircleV(orbCenter, orbRadius, orbFill);
        DrawRing(orbCenter, orbRadius - 3.2f, orbRadius, 0.0f, 360.0f, 36, kCyan);

        float arcRotation = std::fmod(app.Elapsed() * 130.0f, 360.0f);
        DrawRing(orbCenter, orbRadius * 0.56f, orbRadius * 0.68f, arcRotation, arcRotation + 220.0f, 28, Fade(WHITE, 0.82f));

        float handAngle = app.Elapsed() * 3.0f;
        Vector2 movingHandEnd = {
            centerX + std::cos(handAngle) * orbRadius * 0.45f,
            centerY + std::sin(handAngle) * orbRadius * 0.45f
        };
        Vector2 fixedHandEnd = {centerX, centerY - orbRadius * 0.55f};
        DrawLineEx(orbCenter, movingHandEnd, 2.0f, WHITE);
        DrawLineEx(orbCenter, fixedHandEnd, 2.0f, kCyan);
        DrawCircleV(orbCenter, 3.0f, WHITE);

        float boxRadius = orbRadius + 4.0f;
        Rectangle bracketBox = {
            centerX - boxRadius,
            centerY - boxRadius,
            boxRadius * 2.0f,
            boxRadius * 2.0f
        };
        DrawCornerBrackets(bracketBox, 9.0f, 2.0f, kCyan);
        return;
    }

    // Card 7: Active Reload + Combo Meter diagram
    if (cardIndex == 7) {
        UiCentered(app, "ACTIVE RELOAD", centerX, bayRect.y + 12.0f, 11.0f, colors::kMuted, true);

        float barWidth = bayRect.width - 18.0f;
        float barX = bayRect.x + 9.0f;
        float barY = bayRect.y + 32.0f;
        float barHeight = 11.0f;

        float sweepRatio = std::fmod(app.Elapsed() * 0.65f, 1.0f);
        bool isInGoldZone = (sweepRatio >= kActiveReloadMin && sweepRatio <= kActiveReloadMax);

        Rectangle reloadTrack = {barX, barY, barWidth, barHeight};
        Color trackFill = {34, 41, 49, 255};
        DrawRectangleRounded(reloadTrack, 0.5f, 6, trackFill);

        Rectangle goldZoneRect = {
            barX + barWidth * kActiveReloadMin,
            barY,
            barWidth * (kActiveReloadMax - kActiveReloadMin),
            barHeight
        };
        Color goldZoneColor = colors::kGold;
        const char* statusText = "GOLD ZONE";
        Color statusColor = colors::kGold;
        if (isInGoldZone) {
            goldZoneColor = {255, 236, 130, 255};
            statusText = "TAP R NOW!";
            statusColor = colors::kGreen;
        }
        DrawRectangleRec(goldZoneRect, goldZoneColor);

        Rectangle needleRect = {
            barX + barWidth * sweepRatio - 1.5f,
            barY - 3.0f,
            3.0f,
            barHeight + 6.0f
        };
        DrawRectangleRec(needleRect, WHITE);
        UiCentered(app, statusText, centerX, barY + 16.0f, 11.0f, statusColor, true);

        int dividerY = static_cast<int>(bayRect.y + 66.0f);
        DrawLine(static_cast<int>(barX), dividerY, static_cast<int>(barX + barWidth), dividerY, Fade(colors::kBorder, 0.3f));

        UiCentered(app, "COMBO TIERS", centerX, bayRect.y + 72.0f, 11.0f, colors::kMuted, true);

        const char* tierLabels[3] = {"x1.5", "x2.0", "x2.5"};
        const Color tierColors[3] = {colors::kGreen, colors::kGold, {255, 118, 72, 255}};
        for (int tierIndex = 0; tierIndex < 3; ++tierIndex) {
            float pillX = bayRect.x + 7.0f + tierIndex * 26.0f;
            Rectangle pillRect = {pillX, bayRect.y + 90.0f, 24.0f, 18.0f};
            DrawRectangleRounded(pillRect, 0.35f, 4, Fade(tierColors[tierIndex], 0.22f));
            DrawRectangleRoundedLinesEx(pillRect, 0.35f, 4, 1.0f, tierColors[tierIndex]);
            UiCentered(app, tierLabels[tierIndex], pillX + 12.0f, bayRect.y + 93.0f, 10.5f, tierColors[tierIndex], true);
        }
        return;
    }

    // Silhouette-based previews:
    // 0 = Standard, 1 = Bonus, 2 = Armored, 3 = No-Shoot, 6 = Juggernaut Boss
    Color targetTint = WHITE;
    if (cardIndex == 1) {
        targetTint = {255, 228, 145, 255};
    } else if (cardIndex == 2) {
        targetTint = {158, 192, 224, 255};
    } else if (cardIndex == 3) {
        targetTint = {98, 196, 255, 255};
    } else if (cardIndex == 6) {
        targetTint = {236, 134, 128, 255};
    }

    float destHeight = 84.0f;
    if (cardIndex == 6) {
        destHeight = 88.0f;
    }
    float targetRadius = destHeight / 2.85f;
    float targetY = bayRect.y + 14.0f + destHeight * 0.649f;
    if (cardIndex == 2) {
        targetY += 4.0f;
    }
    if (cardIndex == 6) {
        targetY -= 3.0f;
    }

    if (app.HasTexture(TEX_TARGET)) {
        const Texture2D& targetTexture = app.GetTexture(TEX_TARGET);
        float safeHeight = 1.0f;
        if (targetTexture.height > 1) {
            safeHeight = static_cast<float>(targetTexture.height);
        }
        float aspectRatio = static_cast<float>(targetTexture.width) / safeHeight;
        float destWidth = destHeight * aspectRatio;

        Rectangle sourceRect = {
            0.0f,
            0.0f,
            static_cast<float>(targetTexture.width),
            static_cast<float>(targetTexture.height)
        };
        Rectangle destRect = {
            centerX - destWidth * 0.503f,
            targetY - destHeight * 0.649f,
            destWidth,
            destHeight
        };
        Rectangle shadowRect = {destRect.x + 2.0f, destRect.y + 3.0f, destRect.width, destRect.height};
        DrawTexturePro(targetTexture, sourceRect, shadowRect, {0.0f, 0.0f}, 0.0f, Fade(BLACK, 0.35f));
        DrawTexturePro(targetTexture, sourceRect, destRect, {0.0f, 0.0f}, 0.0f, targetTint);

        Rectangle bracketBox = {
            destRect.x - 3.0f,
            destRect.y - 3.0f,
            destRect.width + 6.0f,
            destRect.height + 6.0f
        };
        if (cardIndex == 1) {
            DrawCornerBrackets(bracketBox, 9.0f, 2.0f, colors::kGold);
        } else if (cardIndex == 2) {
            DrawCornerBrackets(bracketBox, 9.0f, 2.0f, colors::kBlue);
        } else if (cardIndex == 3) {
            Color friendlyBlue = {78, 194, 255, 255};
            DrawCornerBrackets(bracketBox, 9.0f, 2.0f, friendlyBlue);
        } else if (cardIndex == 6) {
            Color bossRed = {246, 82, 74, 255};
            DrawCornerBrackets(bracketBox, 10.0f, 2.2f, bossRed);
        }
    } else {
        DrawCircleV({centerX, targetY}, targetRadius, targetTint);
        DrawRing({centerX, targetY}, targetRadius * 0.4f, targetRadius * 0.65f, 0.0f, 360.0f, 24, colors::kBg);
    }

    // Draw special overlays specific to each silhouette target type
    if (cardIndex == 0) {
        // Highlight headshot ring on the Standard target
        float headY = targetY + targetRadius * kTargetHeadOffsetYRatio;
        DrawRing({centerX, headY}, 6.0f, 7.6f, 0.0f, 360.0f, 20, Fade(colors::kGold, 0.85f));
    } else if (cardIndex == 2) {
        // Armored vest chest plate + 2 HP pips
        Rectangle plateRect = {
            centerX - targetRadius * 0.56f,
            targetY - targetRadius * 0.36f,
            targetRadius * 1.12f,
            targetRadius * 0.72f
        };
        Color vestFill = {42, 62, 84, 255};
        DrawRectangleRounded(plateRect, 0.22f, 4, Fade(vestFill, 0.68f));
        DrawRectangleRoundedLinesEx(plateRect, 0.22f, 4, 1.5f, colors::kBlue);
        for (int hpIndex = 0; hpIndex < 2; ++hpIndex) {
            Rectangle pipRect = {centerX - 15.0f + hpIndex * 17.0f, bayRect.y + 6.0f, 13.0f, 4.5f};
            DrawRectangleRounded(pipRect, 0.4f, 4, colors::kBlue);
        }
    } else if (cardIndex == 3) {
        // Blue friendly NO-SHOOT circle with red slash
        const Color kFriendlyBlue = {78, 194, 255, 255};
        Color emblemFill = {16, 36, 54, 255};
        Color slashRed = {248, 86, 76, 255};
        DrawCircleV({centerX, targetY}, targetRadius * 0.46f, Fade(emblemFill, 0.82f));
        DrawRing({centerX, targetY}, targetRadius * 0.40f, targetRadius * 0.50f, 0.0f, 360.0f, 24, kFriendlyBlue);
        Vector2 slashStart = {centerX - targetRadius * 0.30f, targetY - targetRadius * 0.30f};
        Vector2 slashEnd = {centerX + targetRadius * 0.30f, targetY + targetRadius * 0.30f};
        DrawLineEx(slashStart, slashEnd, 2.4f, slashRed);
    } else if (cardIndex == 6) {
        // Juggernaut Boss armor plate, gold headshot visor cue, and 5 HP bars
        const Color kBossRed = {246, 82, 74, 255};
        Rectangle plateRect = {
            centerX - targetRadius * 0.62f,
            targetY - targetRadius * 0.40f,
            targetRadius * 1.24f,
            targetRadius * 0.80f
        };
        Color bossPlateFill = {62, 26, 28, 255};
        DrawRectangleRounded(plateRect, 0.20f, 4, Fade(bossPlateFill, 0.75f));
        DrawRectangleRoundedLinesEx(plateRect, 0.20f, 4, 1.8f, kBossRed);

        float headY = targetY + targetRadius * kTargetHeadOffsetYRatio;
        DrawRing({centerX, headY}, targetRadius * 0.28f, targetRadius * 0.36f, 0.0f, 360.0f, 24, colors::kGold);

        for (int hpIndex = 0; hpIndex < 5; ++hpIndex) {
            Rectangle hpBarRect = {
                bayRect.x + 11.0f + hpIndex * 14.0f,
                bayRect.y + bayRect.height - 11.0f,
                11.0f,
                5.0f
            };
            DrawRectangleRounded(hpBarRect, 0.3f, 4, kBossRed);
        }
    }
}

// ----------------------------------------------------------------------------
// Helper: DrawRangeTarget
// Draws one active target hanging downrange during a shooting session.
// Handles TNT canisters, Chrono orbs, Standard, Bonus, Armored, No-Shoot,
// and Juggernaut Boss targets, plus their lifetime bars and hit markers.
// ----------------------------------------------------------------------------
void DrawRangeTarget(const App& app, const Target& target) {
    float radius = target.radius * UiEaseOutBack(target.spawnProgress);
    float minLabelY = static_cast<float>(kTopBarHeight + 8);

    // 1. Explosive TNT Canister target
    if (target.IsExplosive()) {
        float topY = target.y - radius * 1.15f;
        Vector2 railAnchor = {target.x, static_cast<float>(kTopBarHeight)};
        DrawLineEx(railAnchor, {target.x, topY}, 1.5f, Fade(BLACK, 0.32f));

        float pulse = 0.65f + 0.35f * std::sin(app.Elapsed() * 10.0f);
        if (!target.isHit) {
            DrawCircleV({target.x + 3.0f, target.y + 5.0f}, radius * 1.04f, Fade(BLACK, 0.35f));

            Color auraColor = {255, 92, 42, 255};
            DrawCircleV({target.x, target.y}, radius * 1.18f, Fade(auraColor, 0.14f * pulse));

            Rectangle bodyRect = {
                target.x - radius * 0.72f,
                target.y - radius * 0.96f,
                radius * 1.44f,
                radius * 1.92f
            };
            Color bodyFill = {186, 44, 38, 255};
            Color bodyBorder = {255, 168, 86, 255};
            DrawRectangleRounded(bodyRect, 0.25f, 8, bodyFill);
            DrawRectangleRoundedLinesEx(bodyRect, 0.25f, 8, 2.2f, bodyBorder);

            // Metallic top cap and yellow hazard band
            Rectangle capRect = {
                target.x - radius * 0.42f,
                bodyRect.y - 6.0f,
                radius * 0.84f,
                9.0f
            };
            Color capColor = {74, 82, 92, 255};
            DrawRectangleRounded(capRect, 0.4f, 6, capColor);

            Rectangle hazardBand = {
                bodyRect.x + 3.0f,
                target.y - radius * 0.24f,
                bodyRect.width - 6.0f,
                radius * 0.48f
            };
            Color hazardYellow = {244, 194, 56, 255};
            DrawRectangleRec(hazardBand, hazardYellow);
            UiCentered(app, "TNT", target.x, target.y - 8.5f, 16.0f, colors::kBg, true);

            Color fuseLightColor = {255, 224, 96, 255};
            DrawCircleV({target.x, bodyRect.y + 11.0f}, 4.5f, Fade(fuseLightColor, pulse));

            Rectangle bracketBox = {
                bodyRect.x - 5.0f,
                bodyRect.y - 8.0f,
                bodyRect.width + 10.0f,
                bodyRect.height + 14.0f
            };
            DrawCornerBrackets(bracketBox, 12.0f, 2.4f, colors::kOrange);

            float labelY = bracketBox.y - 20.0f;
            if (labelY < minLabelY) {
                labelY = minLabelY;
            }
            UiCentered(app, "BLAST", target.x, labelY, 14.5f, colors::kOrange, true);

            float lifeRatio = ClampFloat(target.timeRemaining / target.maxLifetime, 0.0f, 1.0f);
            Rectangle barTrack = {bodyRect.x, bodyRect.y + bodyRect.height + 6.0f, bodyRect.width, 4.5f};
            Rectangle barFill = {bodyRect.x, bodyRect.y + bodyRect.height + 6.0f, bodyRect.width * lifeRatio, 4.5f};
            DrawRectangleRec(barTrack, colors::kInset);
            DrawRectangleRec(barFill, colors::kOrange);
        } else {
            DrawCircleV({target.x, target.y}, radius * 1.15f, Fade(colors::kOrange, 0.32f));
        }
        return;
    }

    // 2. Bullet-Time Chrono Orb target
    if (target.IsChrono()) {
        Vector2 railAnchor = {target.x, static_cast<float>(kTopBarHeight)};
        DrawLineEx(railAnchor, {target.x, target.y - radius}, 1.5f, Fade(BLACK, 0.28f));

        const Color kCyan = {92, 232, 255, 255};
        float pulse = 0.65f + 0.35f * std::sin(app.Elapsed() * 8.0f);
        Vector2 orbCenter = {target.x, target.y};

        if (!target.isHit) {
            DrawCircleV({target.x + 3.0f, target.y + 5.0f}, radius, Fade(BLACK, 0.35f));
            DrawCircleV(orbCenter, radius * 1.24f, Fade(kCyan, 0.16f * pulse));

            Color orbFill = {20, 48, 66, 240};
            DrawCircleV(orbCenter, radius, orbFill);
            DrawRing(orbCenter, radius - 4.0f, radius, 0.0f, 360.0f, 40, kCyan);

            float arcRotation = std::fmod(app.Elapsed() * 140.0f, 360.0f);
            DrawRing(orbCenter, radius * 0.56f, radius * 0.68f, arcRotation, arcRotation + 220.0f, 32, Fade(WHITE, 0.80f));

            // Stylized clock hands
            float handAngle = app.Elapsed() * 3.2f;
            Vector2 movingHandEnd = {
                target.x + std::cos(handAngle) * radius * 0.45f,
                target.y + std::sin(handAngle) * radius * 0.45f
            };
            Vector2 fixedHandEnd = {target.x, target.y - radius * 0.55f};
            DrawLineEx(orbCenter, movingHandEnd, 2.4f, WHITE);
            DrawLineEx(orbCenter, fixedHandEnd, 2.2f, kCyan);
            DrawCircleV(orbCenter, 3.5f, WHITE);

            float boxRadius = radius + 5.0f;
            Rectangle bracketBox = {
                target.x - boxRadius,
                target.y - boxRadius,
                boxRadius * 2.0f,
                boxRadius * 2.0f
            };
            DrawCornerBrackets(bracketBox, 12.0f, 2.4f, kCyan);

            float labelY = bracketBox.y - 20.0f;
            if (labelY < minLabelY) {
                labelY = minLabelY;
            }
            UiCentered(app, "SLOW-MO", target.x, labelY, 14.0f, kCyan, true);

            float lifeRatio = ClampFloat(target.timeRemaining / target.maxLifetime, 0.0f, 1.0f);
            Rectangle barTrack = {target.x - radius, target.y + radius + 6.0f, radius * 2.0f, 4.5f};
            Rectangle barFill = {target.x - radius, target.y + radius + 6.0f, radius * 2.0f * lifeRatio, 4.5f};
            DrawRectangleRec(barTrack, colors::kInset);
            DrawRectangleRec(barFill, kCyan);
        } else {
            DrawRing(orbCenter, radius * 0.9f, radius * 1.25f, 0.0f, 360.0f, 36, Fade(kCyan, 0.55f));
        }
        return;
    }

    // 3. Silhouette targets (Standard, Gold Bonus, Armored, No-Shoot, Juggernaut Boss)
    if (!app.HasTexture(TEX_TARGET)) {
        return;
    }

    const Texture2D& targetTexture = app.GetTexture(TEX_TARGET);
    float safeHeight = 1.0f;
    if (targetTexture.height > 1) {
        safeHeight = static_cast<float>(targetTexture.height);
    }
    float aspectRatio = static_cast<float>(targetTexture.width) / safeHeight;
    float destHeight = radius * 2.85f;
    float destWidth = destHeight * aspectRatio;

    Rectangle destRect = {
        target.x - destWidth * 0.503f,
        target.y - destHeight * 0.649f,
        destWidth,
        destHeight
    };
    Rectangle sourceRect = {
        0.0f,
        0.0f,
        static_cast<float>(targetTexture.width),
        static_cast<float>(targetTexture.height)
    };

    // Overhead hanging wire, clip clamp, and drop shadow
    Vector2 wireStart = {target.x, static_cast<float>(kTopBarHeight)};
    Vector2 wireEnd = {target.x, destRect.y + 4.0f};
    DrawLineEx(wireStart, wireEnd, 1.5f, Fade(BLACK, 0.32f));

    Color clampColor = {48, 52, 56, 255};
    DrawRectangle(static_cast<int>(target.x - 10), static_cast<int>(destRect.y - 3), 20, 6, clampColor);

    Rectangle shadowRect = {destRect.x + 4.0f, destRect.y + 6.0f, destRect.width, destRect.height};
    DrawTexturePro(targetTexture, sourceRect, shadowRect, {0.0f, 0.0f}, 0.0f, Fade(BLACK, 0.34f));

    // Pick the silhouette color tint based on target type and hit/armor state
    Color tintColor = WHITE;
    if (target.isHit) {
        if (target.IsHostage()) {
            tintColor = {255, 112, 98, 255};
        } else {
            tintColor = {155, 255, 180, 255};
        }
    } else if (target.IsHostage()) {
        tintColor = {98, 196, 255, 255};
    } else if (target.IsJuggernaut()) {
        if (target.armorFlashTimer > 0.0f) {
            tintColor = {255, 236, 200, 255};
        } else {
            tintColor = {236, 134, 128, 255};
        }
    } else if (target.IsArmored()) {
        if (target.armorFlashTimer > 0.0f) {
            tintColor = {232, 246, 255, 255};
        } else if (target.armorHp > 1) {
            tintColor = {158, 192, 224, 255};
        } else {
            tintColor = {226, 206, 174, 255};
        }
    } else if (target.IsBonusTarget()) {
        tintColor = {255, 228, 145, 255};
    }
    DrawTexturePro(targetTexture, sourceRect, destRect, {0.0f, 0.0f}, 0.0f, tintColor);

    float bracketLength = ClampFloat(destRect.width * 0.22f, 10.0f, 18.0f);
    Rectangle bracketBox = {
        destRect.x - 4.0f,
        destRect.y - 4.0f,
        destRect.width + 8.0f,
        destRect.height + 8.0f
    };

    // Draw live tactical overlays before the target is eliminated
    if (!target.isHit) {
        if (target.IsJuggernaut()) {
            const Color kBossRed = {246, 82, 74, 255};
            DrawCornerBrackets(bracketBox, bracketLength + 4.0f, 3.2f, kBossRed);

            // Heavy steel chest armor and gold headshot visor cue
            Rectangle chestPlate = {
                target.x - radius * 0.62f,
                target.y - radius * 0.42f,
                radius * 1.24f,
                radius * 0.84f
            };
            Color plateFill = {62, 26, 28, 255};
            DrawRectangleRounded(chestPlate, 0.2f, 6, Fade(plateFill, 0.72f));
            DrawRectangleRoundedLinesEx(chestPlate, 0.2f, 6, 2.2f, kBossRed);

            float headY = target.y + radius * kTargetHeadOffsetYRatio;
            DrawRing({target.x, headY}, radius * 0.28f, radius * 0.34f, 0.0f, 360.0f, 28, Fade(colors::kGold, 0.78f));

            float bossLabelY = destRect.y - 26.0f;
            if (bossLabelY < minLabelY) {
                bossLabelY = minLabelY;
            }
            UiCentered(app, "JUGGERNAUT BOSS", target.x, bossLabelY, 15.0f, kBossRed, true);
        } else if (target.IsHostage()) {
            const Color kFriendlyBlue = {78, 194, 255, 255};
            DrawCornerBrackets(bracketBox, bracketLength, 2.5f, kFriendlyBlue);

            // Friendly NO-SHOOT chest emblem
            Color emblemFill = {16, 36, 54, 255};
            Color slashRed = {248, 86, 76, 255};
            DrawCircleV({target.x, target.y}, radius * 0.42f, Fade(emblemFill, 0.78f));
            DrawRing({target.x, target.y}, radius * 0.38f, radius * 0.46f, 0.0f, 360.0f, 32, kFriendlyBlue);
            Vector2 slashStart = {target.x - radius * 0.27f, target.y - radius * 0.27f};
            Vector2 slashEnd = {target.x + radius * 0.27f, target.y + radius * 0.27f};
            DrawLineEx(slashStart, slashEnd, 3.0f, slashRed);

            float hostageLabelY = destRect.y - 25.0f;
            if (hostageLabelY < minLabelY) {
                hostageLabelY = minLabelY;
            }
            Rectangle badgePill = {target.x - 42.0f, hostageLabelY, 84.0f, 19.0f};
            Color pillFill = {14, 34, 52, 255};
            DrawRectangleRounded(badgePill, 0.45f, 8, Fade(pillFill, 0.90f));
            DrawRectangleRoundedLinesEx(badgePill, 0.45f, 8, 1.3f, kFriendlyBlue);
            UiCentered(app, "NO-SHOOT", target.x, badgePill.y + 2.5f, 13.5f, kFriendlyBlue, true);
        } else if (target.IsArmored()) {
            bool isCracked = (target.armorHp <= 1);
            Color armorColor = colors::kBlue;
            Color plateBaseColor = {42, 62, 84, 255};
            const char* armorLabel = "ARMORED";
            if (isCracked) {
                armorColor = colors::kOrange;
                plateBaseColor = {92, 74, 58, 255};
                armorLabel = "CRACKED";
            }

            DrawCornerBrackets(bracketBox, bracketLength, 2.5f, armorColor);

            // Steel vest chest plate overlay (head remains exposed for 1-tap headshots)
            Rectangle chestPlate = {
                target.x - radius * 0.56f,
                target.y - radius * 0.36f,
                radius * 1.12f,
                radius * 0.72f
            };
            DrawRectangleRounded(chestPlate, 0.22f, 6, Fade(plateBaseColor, 0.62f));
            DrawRectangleRoundedLinesEx(chestPlate, 0.22f, 6, 1.8f, Fade(armorColor, 0.90f));

            if (isCracked) {
                // Diagonal armor crack lines and impact dent
                Vector2 crackStart = {chestPlate.x + 6.0f, chestPlate.y + 6.0f};
                Vector2 crackMid = {
                    chestPlate.x + chestPlate.width * 0.55f,
                    chestPlate.y + chestPlate.height * 0.52f
                };
                Vector2 crackEnd = {
                    chestPlate.x + chestPlate.width - 7.0f,
                    chestPlate.y + chestPlate.height - 6.0f
                };
                DrawLineEx(crackStart, crackMid, 2.0f, colors::kOrange);
                DrawLineEx(crackMid, crackEnd, 2.0f, colors::kOrange);
                DrawCircleV({target.hitX, target.hitY}, 4.5f, Fade(colors::kOrange, 0.85f));
            }

            float minArmorLabelY = static_cast<float>(kTopBarHeight + 6);
            float armorLabelY = destRect.y - 31.0f;
            if (armorLabelY < minArmorLabelY) {
                armorLabelY = minArmorLabelY;
            }
            UiCentered(app, armorLabel, target.x, armorLabelY, 13.5f, armorColor, true);

            for (int hpIndex = 0; hpIndex < target.maxArmorHp; ++hpIndex) {
                float pipX = target.x - 17.0f + hpIndex * 19.0f;
                Rectangle pipRect = {pipX, armorLabelY + 17.0f, 15.0f, 5.5f};
                Color pipColor = Fade(colors::kInset, 0.85f);
                if (hpIndex < target.armorHp) {
                    pipColor = armorColor;
                }
                DrawRectangleRounded(pipRect, 0.4f, 4, pipColor);
            }
        } else if (target.IsBonusTarget()) {
            DrawCornerBrackets(bracketBox, bracketLength, 2.5f, colors::kGold);

            float bonusLabelY = destRect.y - 22.0f;
            if (bonusLabelY < minLabelY) {
                bonusLabelY = minLabelY;
            }
            UiCentered(app, "BONUS x3", target.x, bonusLabelY, 15.0f, colors::kGold, true);
        }
    }

    // Draw either the hit marker (if hit) or the remaining lifetime bar (if still active)
    if (target.isHit) {
        if (target.IsHostage()) {
            Color penaltyRed = {246, 82, 74, 255};
            DrawCornerBrackets(bracketBox, bracketLength, 3.0f, penaltyRed);
            DrawLineEx({target.x - 16.0f, target.y - 16.0f}, {target.x + 16.0f, target.y + 16.0f}, 4.0f, penaltyRed);
            DrawLineEx({target.x + 16.0f, target.y - 16.0f}, {target.x - 16.0f, target.y + 16.0f}, 4.0f, penaltyRed);
        } else {
            Color hitBracketColor = colors::kGreen;
            if (target.isHeadshot) {
                hitBracketColor = colors::kGold;
            }
            DrawCornerBrackets(bracketBox, bracketLength, 3.0f, hitBracketColor);

            Color holeRimColor = {218, 210, 188, 255};
            Color holeCenterColor = {18, 20, 19, 255};
            DrawCircleV({target.hitX, target.hitY}, 5.2f, holeRimColor);
            DrawCircleV({target.hitX, target.hitY}, 3.4f, holeCenterColor);
        }
    } else {
        float lifeRatio = ClampFloat(target.timeRemaining / target.maxLifetime, 0.0f, 1.0f);
        Rectangle barTrack = {destRect.x, destRect.y + destRect.height + 5.0f, destRect.width, 4.5f};
        DrawRectangleRec(barTrack, colors::kInset);

        Color barColor = colors::kGreen;
        if (target.IsHostage()) {
            barColor = {78, 194, 255, 255};
        } else if (lifeRatio <= 0.30f) {
            barColor = {241, 103, 60, 255};
        }
        Rectangle barFill = {destRect.x, destRect.y + destRect.height + 5.0f, destRect.width * lifeRatio, 4.5f};
        DrawRectangleRec(barFill, barColor);
    }
}

// ----------------------------------------------------------------------------
// Helper: DrawHudMetric
// Draws a small label stacked above a large bold number in the top range HUD.
// ----------------------------------------------------------------------------
void DrawHudMetric(const App& app, const char* label, const char* valueText, float x, Color valueColor) {
    UiText(app, label, x, 6.0f, 12.5f, colors::kMuted);
    UiBold(app, valueText, x, 21.0f, 25.0f, valueColor);
}

// ----------------------------------------------------------------------------
// Helper: FitTextWithEllipsis
// Trims a long string and appends "..." until it fits inside maxWidth pixels.
// Used for long player names on the Top-10 leaderboard.
// ----------------------------------------------------------------------------
std::string FitTextWithEllipsis(const Font& font,
                                const std::string& text,
                                float fontSize,
                                float spacing,
                                float maxWidth) {
    if (maxWidth <= 0.0f || text.empty()) {
        return "";
    }

    float fullWidth = MeasureTextEx(font, text.c_str(), fontSize, spacing).x;
    if (fullWidth <= maxWidth) {
        return text;
    }

    std::string trimmed = text;
    while (trimmed.size() > 1) {
        trimmed.pop_back();
        std::string candidate = trimmed + "...";
        float candidateWidth = MeasureTextEx(font, candidate.c_str(), fontSize, spacing).x;
        if (candidateWidth <= maxWidth) {
            return candidate;
        }
    }

    return "...";
}

// ----------------------------------------------------------------------------
// Helper: DrawMainLeaderboard
// Draws the center Top-10 Leaderboard panel on the Main Menu screen.
// ----------------------------------------------------------------------------
void DrawMainLeaderboard(const App& app) {
    Rectangle boardRect = App::MainLeaderboardRect();

    // Outer subtle gold glow and drop shadow
    Rectangle glowRect = {
        boardRect.x - 4.0f,
        boardRect.y - 4.0f,
        boardRect.width + 8.0f,
        boardRect.height + 8.0f
    };
    DrawRectangleRounded(glowRect, 0.025f, 16, Fade(colors::kGold, 0.05f));

    Rectangle shadowRect = {
        boardRect.x + 6.0f,
        boardRect.y + 10.0f,
        boardRect.width,
        boardRect.height
    };
    DrawRectangleRounded(shadowRect, 0.025f, 16, Fade(BLACK, 0.45f));

    // Main panel background and header band
    Color panelBg = {15, 20, 27, 255};
    DrawRectangleRec(boardRect, Fade(panelBg, 0.88f));

    Rectangle headerBand = {boardRect.x + 1.0f, boardRect.y + 1.0f, boardRect.width - 2.0f, 66.0f};
    Color headerBg = {24, 32, 41, 255};
    DrawRectangleRec(headerBand, Fade(headerBg, 0.85f));

    // Header title and TOP 10 badge
    DrawRectangle(static_cast<int>(boardRect.x + 16.0f), static_cast<int>(boardRect.y + 22.0f), 20, 3, colors::kGold);
    UiBold(app, "LEADERBOARD", boardRect.x + 44.0f, boardRect.y + 12.0f, 23.0f, colors::kGold);
    UiText(app, "TOP 10 HIGHEST SCORES", boardRect.x + 16.0f, boardRect.y + 41.0f, 13.5f, colors::kMuted);

    Rectangle badgeRect = {boardRect.x + boardRect.width - 74.0f, boardRect.y + 15.0f, 58.0f, 22.0f};
    DrawRectangleRounded(badgeRect, 0.4f, 8, Fade(colors::kGold, 0.14f));
    DrawRectangleRoundedLinesEx(badgeRect, 0.4f, 8, 1.0f, Fade(colors::kGold, 0.48f));
    UiCentered(app, "TOP 10", badgeRect.x + badgeRect.width * 0.5f, badgeRect.y + 4.5f, 12.5f, colors::kGold, true);

    // Header divider line and column labels
    int lineLeft = static_cast<int>(boardRect.x + 12.0f);
    int lineRight = static_cast<int>(boardRect.x + boardRect.width - 12.0f);
    DrawLine(lineLeft, static_cast<int>(boardRect.y + 67.0f), lineRight, static_cast<int>(boardRect.y + 67.0f), Fade(colors::kBorder, 0.32f));

    UiBold(app, "#", boardRect.x + 28.0f, boardRect.y + 74.0f, 13.0f, colors::kMuted);
    UiBold(app, "PLAYER", boardRect.x + 58.0f, boardRect.y + 74.0f, 13.0f, colors::kMuted);
    float scoreHeaderWidth = MeasureTextEx(app.BoldFont(), "SCORE", 13.0f, 0.6f).x;
    float scoreHeaderX = boardRect.x + boardRect.width - 22.0f - scoreHeaderWidth;
    UiBold(app, "SCORE", scoreHeaderX, boardRect.y + 74.0f, 13.0f, colors::kMuted);
    DrawLine(lineLeft, static_cast<int>(boardRect.y + 93.0f), lineRight, static_cast<int>(boardRect.y + 93.0f), Fade(colors::kBorder, 0.24f));

    // Draw all 10 leaderboard slots (filled scores first, empty placeholders after)
    const LeaderboardEntry* entries = app.History().Leaderboard();
    int entryCount = app.History().LeaderboardCount();
    const Color kSilver = {206, 218, 230, 255};
    const Color kBronze = {228, 152, 86, 255};

    for (int rankIndex = 0; rankIndex < kLeaderboardSize; ++rankIndex) {
        Rectangle rowRect = {
            boardRect.x + 12.0f,
            boardRect.y + 100.0f + rankIndex * 45.0f,
            boardRect.width - 24.0f,
            40.0f
        };
        char rankText[8];
        std::snprintf(rankText, sizeof(rankText), "#%d", rankIndex + 1);
        Rectangle rankPill = {rowRect.x + 6.0f, rowRect.y + 8.0f, 34.0f, 24.0f};
        float pillCenterX = rankPill.x + rankPill.width * 0.5f;

        if (rankIndex < entryCount) {
            bool isTopThree = (rankIndex < 3);

            Color rankAccent = colors::kMuted;
            Color rowFill = Fade(colors::kInset, 0.68f);
            if (rankIndex == 0) {
                rankAccent = colors::kGold;
                rowFill = Fade(colors::kGold, 0.14f);
            } else if (rankIndex == 1) {
                rankAccent = kSilver;
                rowFill = Fade(kSilver, 0.10f);
            } else if (rankIndex == 2) {
                rankAccent = kBronze;
                rowFill = Fade(kBronze, 0.10f);
            } else if (rankIndex % 2 == 0) {
                rowFill = Fade(colors::kPanel, 0.56f);
            }

            Color rowBorder = Fade(colors::kBorder, 0.20f);
            float rowBorderWidth = 1.0f;
            Color pillFill = Fade(colors::kInset, 0.85f);
            Color rankTextColor = colors::kMuted;
            if (isTopThree) {
                rowBorder = Fade(rankAccent, 0.42f);
                rowBorderWidth = 1.2f;
                pillFill = rankAccent;
                rankTextColor = colors::kBg;
            }

            DrawRectangleRounded(rowRect, 0.18f, 8, rowFill);
            DrawRectangleRoundedLinesEx(rowRect, 0.18f, 8, rowBorderWidth, rowBorder);

            DrawRectangleRounded(rankPill, 0.35f, 8, pillFill);
            if (!isTopThree) {
                DrawRectangleRoundedLinesEx(rankPill, 0.35f, 8, 1.0f, Fade(colors::kBorder, 0.30f));
            }
            UiCentered(app, rankText, pillCenterX, rankPill.y + 4.5f, 14.5f, rankTextColor, true);

            // Right-aligned score value
            std::string scoreText = FormatGroupedNumber(entries[rankIndex].score);
            float scoreWidth = MeasureTextEx(app.BoldFont(), scoreText.c_str(), 18.0f, 0.6f).x;
            float scoreX = rowRect.x + rowRect.width - 10.0f - scoreWidth;
            Color scoreColor = colors::kText;
            if (rankIndex == 0) {
                scoreColor = colors::kGold;
            }
            UiBold(app, scoreText.c_str(), scoreX, rowRect.y + 11.0f, 18.0f, scoreColor);

            // Left-aligned player name, truncated with "..." if too wide
            float nameX = rowRect.x + 48.0f;
            float maxNameWidth = scoreX - nameX - 10.0f;
            if (isTopThree) {
                std::string fittedName = FitTextWithEllipsis(app.BoldFont(), entries[rankIndex].name, 17.5f, 0.6f, maxNameWidth);
                UiBold(app, fittedName.c_str(), nameX, rowRect.y + 11.0f, 17.5f, colors::kText);
            } else {
                std::string fittedName = FitTextWithEllipsis(app.RegularFont(), entries[rankIndex].name, 17.5f, 0.5f, maxNameWidth);
                UiText(app, fittedName.c_str(), nameX, rowRect.y + 11.0f, 17.5f, colors::kText);
            }
        } else {
            // Empty placeholder slot
            DrawRectangleRounded(rowRect, 0.18f, 8, Fade(colors::kInset, 0.42f));
            DrawRectangleRoundedLinesEx(rowRect, 0.18f, 8, 1.0f, Fade(colors::kBorder, 0.12f));
            UiCentered(app, rankText, pillCenterX, rankPill.y + 4.5f, 14.0f, Fade(colors::kMuted, 0.42f), true);
            UiText(app, "---", rowRect.x + 48.0f, rowRect.y + 11.0f, 16.5f, Fade(colors::kMuted, 0.35f));

            float dashWidth = MeasureTextEx(app.RegularFont(), "--", 16.5f, 0.5f).x;
            float dashX = rowRect.x + rowRect.width - 10.0f - dashWidth;
            UiText(app, "--", dashX, rowRect.y + 11.0f, 16.5f, Fade(colors::kMuted, 0.35f));
        }
    }

    // Bottom caption inside the leaderboard panel
    DrawLine(lineLeft, static_cast<int>(boardRect.y + 554.0f), lineRight, static_cast<int>(boardRect.y + 554.0f), Fade(colors::kBorder, 0.25f));
    float boardCenterX = boardRect.x + boardRect.width * 0.5f;
    if (entryCount == 0) {
        UiCentered(app, "Complete an Evaluation to claim #1!", boardCenterX, boardRect.y + 564.0f, 14.5f, colors::kGold, true);
    } else {
        UiCentered(app, "Ranked by highest evaluation score", boardCenterX, boardRect.y + 565.0f, 13.5f, colors::kMuted, false);
    }

    // Outer border and gold corner brackets
    DrawRectangleLinesEx(boardRect, 1.5f, Fade(colors::kBorder, 0.55f));
    Rectangle outerBracketRect = {
        boardRect.x - 1.0f,
        boardRect.y - 1.0f,
        boardRect.width + 2.0f,
        boardRect.height + 2.0f
    };
    DrawCornerBrackets(outerBracketRect, 18.0f, 2.4f, colors::kGold);
}

// ----------------------------------------------------------------------------
// Helper: DrawSettingsModal
// Draws the pop-up Game Settings dialog over the Main Menu with volume
// sliders, audio/display/gameplay toggles, and a two-click Leaderboard Erase.
// ----------------------------------------------------------------------------
void DrawSettingsModal(const App& app) {
    // Darken the whole screen behind the modal
    DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.72f));

    Rectangle modalRect = App::SettingsModalRect();
    UiPanel(modalRect, 0.04f, colors::kPanel, colors::kGold, 2.0f);

    // Spinning settings gear icon + modal header
    if (app.HasTexture(TEX_SETTINGS_ICON)) {
        const Texture2D& gearTexture = app.GetTexture(TEX_SETTINGS_ICON);
        Rectangle gearSource = {
            0.0f,
            0.0f,
            static_cast<float>(gearTexture.width),
            static_cast<float>(gearTexture.height)
        };
        Rectangle gearDest = {modalRect.x + 42.0f, modalRect.y + 30.0f, 28.0f, 28.0f};
        float gearAngle = std::fmod(app.Elapsed() * 22.0f, 360.0f);
        DrawTexturePro(gearTexture, gearSource, gearDest, {14.0f, 14.0f}, gearAngle, colors::kGold);
    }

    UiBold(app, "GAME SETTINGS", modalRect.x + 66.0f, modalRect.y + 17.0f, 25.0f, colors::kGold);
    DrawSmallSquareButton(app, App::SettingsCloseXRect(), "X", 18.0f, 6.0f, colors::kOrange);

    int dividerLeft = static_cast<int>(modalRect.x + 28.0f);
    int dividerRight = static_cast<int>(modalRect.x + modalRect.width - 28.0f);
    DrawLine(dividerLeft, static_cast<int>(modalRect.y + 56.0f), dividerRight, static_cast<int>(modalRect.y + 56.0f), Fade(colors::kBorder, 0.35f));

    // Three volume slider rows: Master, Music, and Sound Effects
    const char* sliderLabels[3] = {"Master Volume", "Music Volume", "Sound Effects (SFX)"};
    float sliderValues[3] = {
        app.Audio().MasterVolume(),
        app.Audio().MusicVolume(),
        app.Audio().SfxVolume()
    };
    bool sliderMuted[3] = {
        false,
        app.Audio().IsMusicMuted(),
        !app.Audio().IsSfxEnabled()
    };
    Color sliderColors[3] = {colors::kGold, colors::kGreen, colors::kBlue};

    for (int rowIndex = 0; rowIndex < 3; ++rowIndex) {
        Rectangle minusRect = App::SettingsSliderMinusRect(rowIndex);
        Rectangle trackRect = App::SettingsSliderTrackRect(rowIndex);
        Rectangle plusRect = App::SettingsSliderPlusRect(rowIndex);

        float clampedValue = ClampFloat(sliderValues[rowIndex], 0.0f, 1.0f);
        Color activeFillColor = sliderColors[rowIndex];
        Color percentTextColor = colors::kGold;
        if (sliderMuted[rowIndex]) {
            activeFillColor = Fade(colors::kMuted, 0.55f);
            percentTextColor = colors::kMuted;
        }

        UiBold(app, sliderLabels[rowIndex], minusRect.x, minusRect.y - 24.0f, 17.0f, colors::kText);
        if (sliderMuted[rowIndex]) {
            float labelWidth = MeasureTextEx(app.BoldFont(), sliderLabels[rowIndex], 17.0f, 0.6f).x;
            UiBold(app, "(MUTED)", minusRect.x + labelWidth + 10.0f, minusRect.y - 22.0f, 14.0f, colors::kOrange);
        }

        char percentText[16];
        int percentNumber = static_cast<int>(std::lround(clampedValue * 100.0f));
        std::snprintf(percentText, sizeof(percentText), "%d%%", percentNumber);
        float percentWidth = MeasureTextEx(app.BoldFont(), percentText, 17.0f, 0.6f).x;
        float percentX = plusRect.x + plusRect.width - percentWidth;
        UiBold(app, percentText, percentX, minusRect.y - 24.0f, 17.0f, percentTextColor);

        DrawSmallSquareButton(app, minusRect, "-", 21.0f, 3.0f, colors::kGold);
        DrawRectangleRounded(trackRect, 0.5f, 8, colors::kInset);
        DrawRectangleRoundedLinesEx(trackRect, 0.5f, 8, 1.0f, Fade(colors::kBorder, 0.35f));

        if (clampedValue > 0.005f) {
            float fillWidth = trackRect.width * clampedValue;
            if (fillWidth < 10.0f) {
                fillWidth = 10.0f;
            }
            Rectangle fillRect = {trackRect.x, trackRect.y, fillWidth, trackRect.height};
            DrawRectangleRounded(fillRect, 0.5f, 8, activeFillColor);
        }

        Rectangle sliderHitArea = {
            trackRect.x - 6.0f,
            trackRect.y - 8.0f,
            trackRect.width + 12.0f,
            trackRect.height + 16.0f
        };
        bool isSliderHovered = CheckCollisionPointRec(app.Mouse(), sliderHitArea);
        bool isSliderActive = (app.ActiveSettingsSlider() == rowIndex) || isSliderHovered;

        Vector2 thumbCenter = {trackRect.x + trackRect.width * clampedValue, trackRect.y + trackRect.height * 0.5f};
        float thumbRadius = 9.0f;
        Color thumbRingColor = activeFillColor;
        if (isSliderActive) {
            thumbRadius = 10.5f;
            thumbRingColor = colors::kGold;
        }

        DrawCircleV({thumbCenter.x + 1.0f, thumbCenter.y + 2.0f}, thumbRadius, Fade(BLACK, 0.4f));
        DrawCircleV(thumbCenter, thumbRadius, colors::kText);
        DrawRing(thumbCenter, thumbRadius - 2.2f, thumbRadius, 0.0f, 360.0f, 32, thumbRingColor);

        DrawSmallSquareButton(app, plusRect, "+", 21.0f, 3.0f, colors::kGold);
    }

    // Divider line above toggle buttons
    DrawLine(dividerLeft, 360, dividerRight, 360, Fade(colors::kBorder, 0.30f));

    // Toggle 0: Music on/off
    bool musicEnabled = !app.Audio().IsMusicMuted();
    const char* musicLabel = "MUSIC: MUTED";
    if (musicEnabled) {
        musicLabel = "MUSIC: ENABLED";
    }
    UiPillButton(app, musicLabel, App::SettingsToggleRect(0), musicEnabled);

    // Toggle 1: Sound effects on/off
    bool sfxEnabled = app.Audio().IsSfxEnabled();
    const char* sfxLabel = "SFX: DISABLED";
    if (sfxEnabled) {
        sfxLabel = "SFX: ENABLED";
    }
    UiPillButton(app, sfxLabel, App::SettingsToggleRect(1), sfxEnabled);

    // Toggle 2: Fullscreen / Windowed display
    bool isFullscreen = app.IsFullscreenMode();
    const char* displayLabel = "DISPLAY: WINDOWED";
    if (isFullscreen) {
        displayLabel = "DISPLAY: FULLSCREEN";
    }
    UiPillButton(app, displayLabel, App::SettingsToggleRect(2), isFullscreen);

    // Toggle 3: Infinite Ammo / Tactical Reload
    bool infiniteAmmo = app.InfiniteAmmoPref();
    const char* ammoLabel = "AMMO: TACTICAL RELOAD";
    if (infiniteAmmo) {
        ammoLabel = "AMMO: INFINITE";
    }
    UiPillButton(app, ammoLabel, App::SettingsToggleRect(3), infiniteAmmo);

    // Toggle 4: Night Ops flashlight mode
    bool nightOps = app.NightOpsPref();
    const char* nightOpsLabel = "NIGHT OPS: OFF";
    if (nightOps) {
        nightOpsLabel = "NIGHT OPS: ON (+15%)";
    }
    UiPillButton(app, nightOpsLabel, App::SettingsToggleRect(4), nightOps);

    // Erase Leaderboard button (requires two clicks to confirm)
    Rectangle eraseRect = App::SettingsEraseLeaderboardRect();
    int leaderboardCount = app.History().LeaderboardCount();
    bool hasEntries = (leaderboardCount > 0);
    bool isEraseHovered = hasEntries && CheckCollisionPointRec(app.Mouse(), eraseRect);
    bool isConfirmingErase = hasEntries && app.IsConfirmingEraseLeaderboard();

    Color eraseFill = colors::kInset;
    Color eraseBorder = Fade(colors::kBorder, 0.25f);
    Color eraseTextColor = Fade(colors::kMuted, 0.55f);
    float eraseBorderWidth = 1.2f;

    if (hasEntries) {
        if (isConfirmingErase) {
            if (isEraseHovered) {
                eraseFill = {230, 82, 58, 255};
            } else {
                eraseFill = {204, 68, 48, 255};
            }
            eraseBorder = colors::kGold;
            eraseTextColor = colors::kText;
            eraseBorderWidth = 1.8f;
        } else if (isEraseHovered) {
            eraseFill = Fade(colors::kOrange, 0.22f);
            eraseBorder = colors::kOrange;
            eraseTextColor = colors::kText;
            eraseBorderWidth = 1.8f;
        } else {
            eraseFill = colors::kInset;
            eraseBorder = Fade(colors::kOrange, 0.55f);
            eraseTextColor = colors::kOrange;
        }
    }

    DrawRectangleRounded(eraseRect, 0.42f, 14, eraseFill);
    DrawRectangleRoundedLinesEx(eraseRect, 0.42f, 14, eraseBorderWidth, eraseBorder);

    char eraseLabel[64];
    if (!hasEntries) {
        std::snprintf(eraseLabel, sizeof(eraseLabel), "LEADERBOARD EMPTY");
    } else if (isConfirmingErase) {
        std::snprintf(eraseLabel, sizeof(eraseLabel), "CLICK AGAIN TO ERASE!");
    } else {
        std::snprintf(eraseLabel, sizeof(eraseLabel), "ERASE LEADERBOARD (%d)", leaderboardCount);
    }

    float eraseCenterX = eraseRect.x + eraseRect.width * 0.5f;
    float eraseTextY = eraseRect.y + (eraseRect.height - 15.0f) * 0.5f;
    UiCentered(app, eraseLabel, eraseCenterX, eraseTextY, 15.0f, eraseTextColor, true);

    // Bottom hint, divider, and Reset / Save buttons
    float modalCenterX = modalRect.x + modalRect.width * 0.5f;
    UiCentered(app,
               "Preferences save automatically  |  Press Esc or click outside to close",
               modalCenterX,
               528.0f,
               14.5f,
               colors::kMuted,
               false);
    DrawLine(dividerLeft, 554, dividerRight, 554, Fade(colors::kBorder, 0.30f));

    UiButton(app, "RESET DEFAULTS", App::SettingsResetRect(), true, false, false);
    UiButton(app, "SAVE & CLOSE", App::SettingsDoneRect(), true, false, true);
}

}  // namespace

// ============================================================================
// SCREEN 1: DrawMainMenu
// Draws the title screen, 4 main action buttons, Top-10 leaderboard,
// Instructor Aneeq's portrait card, copyright footer, and Settings button.
// ============================================================================
void DrawMainMenu(const App& app) {
    const char* menuButtonLabels[4] = {
        "Start Evaluation",
        "How to Play?",
        "Free Practice",
        "Quit (I cannot handle a weapon :) I am afraid)"
    };

    // Background: looping menu video if loaded, otherwise the dark slate grid
    if (app.HasMenuVideoTexture()) {
        Rectangle fullScreenRect = {0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)};
        UiDrawTextureCover(app.MenuVideoTexture(), fullScreenRect, 0.5f);

        Color darkTint = {8, 12, 18, 255};
        DrawRectangleGradientH(0, 0, 560, kScreenHeight, Fade(darkTint, 0.78f), Fade(darkTint, 0.32f));
        DrawRectangle(560, 0, kScreenWidth - 560, kScreenHeight, Fade(darkTint, 0.32f));
        DrawRectangleGradientV(0, 620, kScreenWidth, 100, Fade(darkTint, 0.0f), Fade(darkTint, 0.68f));
    } else {
        DrawSlateBackground(app.Elapsed());
    }

    // Left column: project badge and game title
    DrawRectangle(38, 50, 28, 3, colors::kGold);
    UiBold(app, "FOCP END SEMESTER PROJECT", 76.0f, 42.0f, 15.5f, colors::kGold);
    UiText(app, "VIRTUAL FIREARM PRE-SCREENING", 38.0f, 96.0f, 19.5f, colors::kMuted);
    UiBold(app, "SHOOTING RANGE", 36.0f, 132.0f, 58.0f, colors::kText);
    UiBold(app, "SIMULATOR GAME", 38.0f, 194.0f, 40.0f, colors::kGold);

    // Optional club and developer circular emblems beside the header
    if (app.HasTexture(TEX_CLUB_LOGO)) {
        Vector2 clubLogoCenter = {430.0f, 74.0f};
        if (app.HasTexture(TEX_ANEEQ_LOGO)) {
            clubLogoCenter = {342.0f, 74.0f};
        }
        DrawCircularLogo(app.GetTexture(TEX_CLUB_LOGO), clubLogoCenter, 78.0f, Fade(colors::kGold, 0.45f));
    }
    if (app.HasTexture(TEX_ANEEQ_LOGO)) {
        DrawCircularLogo(app.GetTexture(TEX_ANEEQ_LOGO), {430.0f, 74.0f}, 78.0f, Fade(colors::kText, 0.42f));
    }

    // Four main navigation buttons
    for (int buttonIndex = 0; buttonIndex < 4; ++buttonIndex) {
        bool isFocused = (app.MenuFocus() == buttonIndex);
        bool isPrimary = (buttonIndex == 0);
        UiButton(app, menuButtonLabels[buttonIndex], App::MainButtonRect(buttonIndex), true, isFocused, isPrimary);
    }

    // Personal Best summary (if the player has completed at least one run)
    if (app.History().PersonalBestScore() > 0) {
        char personalBestText[96];
        std::string bestScoreFormatted = FormatGroupedNumber(app.History().PersonalBestScore());
        std::snprintf(personalBestText,
                      sizeof(personalBestText),
                      "Personal Best: %s pts  (%lu completed runs)",
                      bestScoreFormatted.c_str(),
                      app.History().TotalRunsCompleted());
        UiBold(app, personalBestText, 38.0f, 550.0f, 18.0f, colors::kGreen);
    } else {
        UiText(app, "60-second evaluation  /  500 points to pass", 38.0f, 550.0f, 18.5f, colors::kMuted);
    }
    UiText(app, "F / F11: Fullscreen  |  Settings (top-right) for audio & display", 38.0f, 584.0f, 15.0f, colors::kMuted);

    // Center column: Top-10 Leaderboard
    DrawMainLeaderboard(app);

    // Right column: Instructor Aneeq portrait card
    if (app.HasTexture(TEX_INSTRUCTOR)) {
        Rectangle frameRect = {840.0f, 34.0f, 352.0f, 594.0f};
        Rectangle artRect = {844.0f, 38.0f, 344.0f, 586.0f};

        Rectangle glowRect = {
            frameRect.x - 5.0f,
            frameRect.y - 5.0f,
            frameRect.width + 10.0f,
            frameRect.height + 10.0f
        };
        DrawRectangleRounded(glowRect, 0.025f, 16, Fade(colors::kGold, 0.06f));

        Rectangle shadowRect = {
            frameRect.x + 8.0f,
            frameRect.y + 12.0f,
            frameRect.width,
            frameRect.height
        };
        DrawRectangleRounded(shadowRect, 0.025f, 16, Fade(BLACK, 0.50f));

        Color frameBg = {18, 24, 31, 255};
        DrawRectangleRec(frameRect, frameBg);
        UiDrawTextureCover(app.GetTexture(TEX_INSTRUCTOR), artRect, 0.25f);

        // Soft dark gradients at the top and bottom of the portrait so text stays readable
        Color scrimColor = {10, 14, 19, 255};
        int artX = static_cast<int>(artRect.x);
        int artY = static_cast<int>(artRect.y);
        int artWidth = static_cast<int>(artRect.width);
        DrawRectangleGradientV(artX, artY, artWidth, 42, Fade(scrimColor, 0.45f), Fade(scrimColor, 0.0f));

        int bottomScrimY = static_cast<int>(artRect.y + artRect.height) - 144;
        DrawRectangleGradientV(artX, bottomScrimY, artWidth, 72, Fade(scrimColor, 0.0f), Fade(scrimColor, 0.74f));
        DrawRectangleGradientV(artX, bottomScrimY + 72, artWidth, 72, Fade(scrimColor, 0.74f), Fade(scrimColor, 0.94f));

        // Top-left "INSTRUCTOR ON DUTY" status pill with pulsing green light
        Rectangle dutyBadge = {artRect.x + 14.0f, artRect.y + 14.0f, 184.0f, 26.0f};
        Color dutyBadgeBg = {12, 17, 23, 255};
        DrawRectangleRounded(dutyBadge, 0.4f, 10, Fade(dutyBadgeBg, 0.78f));
        DrawRectangleRoundedLinesEx(dutyBadge, 0.4f, 10, 1.0f, Fade(colors::kGold, 0.45f));

        float dutyPulse = 0.65f + 0.35f * std::sin(app.Elapsed() * 3.5f);
        DrawCircleV({dutyBadge.x + 14.0f, dutyBadge.y + 13.0f}, 4.0f, Fade(colors::kGreen, dutyPulse));
        UiBold(app, "INSTRUCTOR ON DUTY", dutyBadge.x + 26.0f, dutyBadge.y + 6.0f, 13.5f, colors::kText);

        // Instructor name, role, and greeting caption
        float textLeft = artRect.x + 18.0f;
        float artBottom = artRect.y + artRect.height;
        DrawRectangle(static_cast<int>(textLeft), static_cast<int>(artBottom - 96.0f), 24, 3, colors::kGold);
        UiBold(app, "INSTRUCTOR ANEEQ", textLeft + 32.0f, artBottom - 106.0f, 22.0f, colors::kGold);

        Color roleTextColor = {194, 205, 216, 255};
        UiText(app, "RANGE OFFICER  |  EVALUATION LEAD", textLeft, artBottom - 76.0f, 13.0f, roleTextColor);

        Rectangle greetingRect = {textLeft, artBottom - 54.0f, artRect.width - 36.0f, 44.0f};
        UiWrapped(app,
                  "Ready to qualify? I'll guide you from the armory to the firing line.",
                  greetingRect,
                  15.0f,
                  18.5f,
                  colors::kText);

        DrawRectangleLinesEx(artRect, 1.0f, Fade(BLACK, 0.50f));
        DrawRectangleLinesEx(frameRect, 1.5f, Fade(colors::kBorder, 0.55f));
        Rectangle outerFrameBrackets = {
            frameRect.x - 1.0f,
            frameRect.y - 1.0f,
            frameRect.width + 2.0f,
            frameRect.height + 2.0f
        };
        DrawCornerBrackets(outerFrameBrackets, 20.0f, 2.6f, colors::kGold);
    }

    // Bottom copyright footer line
    DrawLine(38, 660, 1242, 660, Fade(colors::kBorder, 0.3f));
    UiCentered(app, "\xC2\xA9 Copyright Reserved By Respective Owner Muhammad Aneeq Khan.", 640.0f, 677.0f, 20.0f, colors::kGold, false);

    // Top-right Settings gear button
    Rectangle gearRect = App::MainSettingsIconRect();
    bool isSettingsOpen = app.IsSettingsOpen();
    bool isGearHovered = !isSettingsOpen && CheckCollisionPointRec(app.Mouse(), gearRect);
    bool isGearHighlighted = isGearHovered || isSettingsOpen;

    Color gearPanelFill = colors::kPanel;
    Color gearPanelBorder = Fade(colors::kBorder, 0.55f);
    float gearBorderWidth = 1.2f;
    float gearSpinAngle = 0.0f;
    Color gearIconTint = WHITE;
    Color gearLabelColor = colors::kMuted;

    if (isGearHighlighted) {
        gearPanelFill = colors::kPanelHi;
        gearPanelBorder = colors::kGold;
        gearBorderWidth = 2.0f;
        gearSpinAngle = std::fmod(app.Elapsed() * 38.0f, 360.0f);
        gearIconTint = {255, 232, 160, 255};
        gearLabelColor = colors::kGold;
    }

    UiPanel(gearRect, 0.24f, gearPanelFill, gearPanelBorder, gearBorderWidth);
    Vector2 gearCenter = {gearRect.x + gearRect.width * 0.5f, gearRect.y + gearRect.height * 0.5f};
    if (app.HasTexture(TEX_SETTINGS_ICON)) {
        const Texture2D& gearTexture = app.GetTexture(TEX_SETTINGS_ICON);
        Rectangle gearSource = {
            0.0f,
            0.0f,
            static_cast<float>(gearTexture.width),
            static_cast<float>(gearTexture.height)
        };
        Rectangle gearDest = {gearCenter.x, gearCenter.y, 38.0f, 38.0f};
        DrawTexturePro(gearTexture, gearSource, gearDest, {19.0f, 19.0f}, gearSpinAngle, gearIconTint);
    }
    UiCentered(app, "SETTINGS", gearCenter.x, gearRect.y + gearRect.height + 5.0f, 11.5f, gearLabelColor, true);

    // Draw the Settings modal on top if the player opened it
    if (isSettingsOpen) {
        DrawSettingsModal(app);
    }
}

// ============================================================================
// SCREEN 2: DrawHowToPlay
// Draws the Tactical Field Manual: 8 visual target/mechanic cards, stylized
// keyboard/mouse keycaps, drill descriptions, and clipboard shortcut hints.
// ============================================================================
void DrawHowToPlay(const App& app) {
    DrawSlateBackground(app.Elapsed());

    // Screen header
    DrawRectangle(42, 30, 24, 3, colors::kGold);
    UiBold(app, "TACTICAL FIELD MANUAL", 74.0f, 22.0f, 14.5f, colors::kGold);
    UiBold(app, "HOW TO PLAY", 42.0f, 42.0f, 38.0f, colors::kText);
    UiText(app,
           "Identify targets fast, chain combos up to x2.5, and hit the gold Active Reload zone.",
           290.0f,
           56.0f,
           17.5f,
           colors::kMuted);

    // ------------------------------------------------------------------------
    // Section 01: Visual Target Field Guide (2 rows x 4 columns = 8 cards)
    // ------------------------------------------------------------------------
    Rectangle guidePanel = {42.0f, 96.0f, 1196.0f, 338.0f};
    UiPanel(guidePanel, 0.025f, Fade(colors::kPanel, 0.90f), Fade(colors::kBorder, 0.38f));
    UiBold(app, "01  /  TARGET FIELD GUIDE & COMBAT MECHANICS", 58.0f, 105.0f, 16.5f, colors::kGold);

    const char* guideHintText = "Hover any card to inspect  |  7 live target types";
    float guideHintWidth = MeasureTextEx(app.RegularFont(), guideHintText, 14.5f, 0.5f).x;
    UiText(app, guideHintText, 1224.0f - guideHintWidth, 106.0f, 14.5f, colors::kMuted);

    struct GuideCard {
        const char* title;
        const char* badge;
        const char* description;
        Color accentColor;
    };

    const GuideCard kGuideCards[8] = {
        {"STANDARD",       "HEADSHOT = 2x",   "Torso rings score 1-5 pts. Head zone awards 2x bullseye points.",           colors::kGreen},
        {"GOLD BONUS",     "BONUS x3 PTS",    "Zigzags, bounces & shrinks. Headshots pay massive 6x points!",              colors::kGold},
        {"ARMORED",        "1-TAP HEADSHOT",  "Takes 2 body hits OR 1 clean headshot to shatter (1.5x pts).",              colors::kBlue},
        {"NO-SHOOT",       "DO NOT SHOOT!",   "Blue friendly. Shooting costs -40 pts, combo & 1 Survival life.",           {78, 194, 255, 255}},
        {"BLAST CANISTER", "CLEARS HOSTILES", "Shockwave clears nearby hostiles while sparing blue friendlies.",           colors::kOrange},
        {"SLOW-MO ORB",    "3.5s SLOW-MO",    "Slows world & targets to 35% while your gun stays 100% speed!",             {92, 232, 255, 255}},
        {"JUGGERNAUT",     "SURVIVAL BOSS",   "Wave 3+ Boss. Headshots deal 3x dmg! +150 pts, +5s & +1 life.",             {246, 82, 74, 255}},
        {"COMBO & RELOAD", "HIT GOLD ZONE",   "Tap R/RMB in gold zone for +20% boost & tight spread. Chain -> x2.5!",      colors::kGold}
    };

    for (int cardIndex = 0; cardIndex < 8; ++cardIndex) {
        int column = cardIndex % 4;
        int row = cardIndex / 4;
        Rectangle cardRect = {56.0f + column * 295.0f, 132.0f + row * 152.0f, 283.0f, 140.0f};
        bool isHovered = CheckCollisionPointRec(app.Mouse(), cardRect);

        float liftOffsetY = 0.0f;
        Color cardFill = {24, 31, 39, 255};
        Color cardBorder = Fade(kGuideCards[cardIndex].accentColor, 0.36f);
        float cardBorderWidth = 1.1f;

        if (isHovered) {
            liftOffsetY = -2.0f;
            cardFill = colors::kPanelHi;
            cardBorder = kGuideCards[cardIndex].accentColor;
            cardBorderWidth = 1.8f;
        }

        Rectangle drawCardRect = {cardRect.x, cardRect.y + liftOffsetY, cardRect.width, cardRect.height};
        UiPanel(drawCardRect, 0.08f, cardFill, cardBorder, cardBorderWidth);

        Rectangle previewBayRect = {drawCardRect.x + 10.0f, drawCardRect.y + 11.0f, 90.0f, 118.0f};
        DrawMiniTargetPreview(app, previewBayRect, cardIndex);

        float textX = drawCardRect.x + 110.0f;
        float textWidth = drawCardRect.width - 120.0f;
        UiBold(app, kGuideCards[cardIndex].title, textX, drawCardRect.y + 12.0f, 16.5f, colors::kText);

        Rectangle badgeRect = {textX, drawCardRect.y + 35.0f, textWidth, 21.0f};
        DrawRectangleRounded(badgeRect, 0.45f, 8, Fade(kGuideCards[cardIndex].accentColor, 0.16f));
        DrawRectangleRoundedLinesEx(badgeRect, 0.45f, 8, 1.0f, Fade(kGuideCards[cardIndex].accentColor, 0.60f));
        float badgeCenterX = badgeRect.x + badgeRect.width * 0.5f;
        UiCentered(app, kGuideCards[cardIndex].badge, badgeCenterX, badgeRect.y + 3.5f, 12.5f, kGuideCards[cardIndex].accentColor, true);

        Rectangle descRect = {textX, drawCardRect.y + 62.0f, textWidth, 70.0f};
        UiWrapped(app, kGuideCards[cardIndex].description, descRect, 13.5f, 16.5f, colors::kMuted);
    }

    // ------------------------------------------------------------------------
    // Section 02: Stylized Keycap Controls
    // ------------------------------------------------------------------------
    Rectangle controlsPanel = {42.0f, 446.0f, 738.0f, 162.0f};
    UiPanel(controlsPanel, 0.03f, Fade(colors::kPanel, 0.90f), Fade(colors::kBorder, 0.38f));
    UiBold(app, "02  /  CONTROLS & KEYCAPS", 58.0f, 456.0f, 16.5f, colors::kGold);

    const float kColumn1X = 58.0f;
    const float kColumn2X = 414.0f;

    // Controls Row 1: Fire & Reload
    float firstKeyWidth = DrawKeycap(app, kColumn1X, 488.0f, "LMB");
    UiText(app, "Fire  (Hold for Automatic)", kColumn1X + firstKeyWidth + 10.0f, 493.0f, 15.5f, colors::kText);

    firstKeyWidth = DrawKeycap(app, kColumn2X, 488.0f, "R");
    UiText(app, "/", kColumn2X + firstKeyWidth + 5.0f, 493.0f, 15.0f, colors::kMuted);
    float secondKeyWidth = DrawKeycap(app, kColumn2X + firstKeyWidth + 16.0f, 488.0f, "RMB");
    UiText(app, "Reload & Active Reload", kColumn2X + firstKeyWidth + 16.0f + secondKeyWidth + 10.0f, 493.0f, 15.5f, colors::kText);

    // Controls Row 2: Weapon Switch & Pause
    firstKeyWidth = DrawKeycap(app, kColumn1X, 527.0f, "1 - 6", colors::kGreen);
    UiText(app, "Switch Weapon (Free Practice)", kColumn1X + firstKeyWidth + 10.0f, 532.0f, 15.5f, colors::kText);

    firstKeyWidth = DrawKeycap(app, kColumn2X, 527.0f, "P", colors::kBlue);
    UiText(app, "/", kColumn2X + firstKeyWidth + 5.0f, 532.0f, 15.0f, colors::kMuted);
    secondKeyWidth = DrawKeycap(app, kColumn2X + firstKeyWidth + 16.0f, 527.0f, "Esc", colors::kBlue);
    UiText(app, "Pause Session / Go Back", kColumn2X + firstKeyWidth + 16.0f + secondKeyWidth + 10.0f, 532.0f, 15.5f, colors::kText);

    // Controls Row 3: Fullscreen & Audio Mute
    firstKeyWidth = DrawKeycap(app, kColumn1X, 566.0f, "F11", colors::kText);
    UiText(app, "/", kColumn1X + firstKeyWidth + 5.0f, 571.0f, 15.0f, colors::kMuted);
    secondKeyWidth = DrawKeycap(app, kColumn1X + firstKeyWidth + 16.0f, 566.0f, "F", colors::kText);
    UiText(app, "Borderless Fullscreen", kColumn1X + firstKeyWidth + 16.0f + secondKeyWidth + 10.0f, 571.0f, 15.5f, colors::kText);

    firstKeyWidth = DrawKeycap(app, kColumn2X, 566.0f, "M", colors::kText);
    UiText(app, "/", kColumn2X + firstKeyWidth + 5.0f, 571.0f, 15.0f, colors::kMuted);
    secondKeyWidth = DrawKeycap(app, kColumn2X + firstKeyWidth + 16.0f, 566.0f, "V", colors::kText);
    UiText(app, "Mute Music / Toggle SFX", kColumn2X + firstKeyWidth + 16.0f + secondKeyWidth + 10.0f, 571.0f, 15.5f, colors::kText);

    // ------------------------------------------------------------------------
    // Section 03: Drills & Modifiers Legend
    // ------------------------------------------------------------------------
    Rectangle drillsPanel = {794.0f, 446.0f, 444.0f, 162.0f};
    UiPanel(drillsPanel, 0.03f, Fade(colors::kPanel, 0.90f), Fade(colors::kBorder, 0.38f));
    UiBold(app, "03  /  DRILLS & MODIFIERS", 810.0f, 456.0f, 16.5f, colors::kGold);

    struct ModeLine {
        const char* tag;
        const char* description;
        Color accentColor;
    };

    const ModeLine kModeLines[4] = {
        {"EVAL / RAPID / PREC:", "Timed qualification drills (60s-90s)",  colors::kGold},
        {"GUN GAME (75s):",      "Auto-upgrades all 6 guns every 4 kills", colors::kGreen},
        {"SURVIVAL:",            "3 lives; kills add time, Boss at Wave 3+", {246, 82, 74, 255}},
        {"NIGHT OPS (+15%):",    "Flashlight mode in Armory or Settings", {136, 198, 255, 255}}
    };

    for (int modeIndex = 0; modeIndex < 4; ++modeIndex) {
        float lineY = 487.0f + modeIndex * 28.0f;
        DrawCircleV({815.0f, lineY + 8.0f}, 3.8f, kModeLines[modeIndex].accentColor);
        UiBold(app, kModeLines[modeIndex].tag, 826.0f, lineY, 14.5f, kModeLines[modeIndex].accentColor);

        float tagWidth = MeasureTextEx(app.BoldFont(), kModeLines[modeIndex].tag, 14.5f, 0.6f).x;
        UiText(app, kModeLines[modeIndex].description, 826.0f + tagWidth + 7.0f, lineY + 0.5f, 14.0f, colors::kText);
    }

    // Bottom clipboard shortcut keycaps and BACK button
    float cursorX = 42.0f;
    UiBold(app, "CLIPBOARD:", cursorX, 634.0f, 15.0f, colors::kMuted);
    cursorX += MeasureTextEx(app.BoldFont(), "CLIPBOARD:", 15.0f, 0.6f).x + 14.0f;

    struct KeyHint {
        const char* keyLabel;
        const char* actionLabel;
        Color accentColor;
    };

    const KeyHint kClipboardHints[4] = {
        {"R",     "Retry",       colors::kGold},
        {"N",     "Next Drill",  colors::kGold},
        {"Space", "Skip Reveal", colors::kGold},
        {"Esc",   "Menu",        colors::kBlue}
    };

    for (int hintIndex = 0; hintIndex < 4; ++hintIndex) {
        float capWidth = DrawKeycap(app, cursorX, 630.0f, kClipboardHints[hintIndex].keyLabel, kClipboardHints[hintIndex].accentColor);
        cursorX += capWidth + 7.0f;
        UiText(app, kClipboardHints[hintIndex].actionLabel, cursorX, 635.0f, 15.0f, colors::kText);
        float actionWidth = MeasureTextEx(app.RegularFont(), kClipboardHints[hintIndex].actionLabel, 15.0f, 0.5f).x;
        cursorX += actionWidth + 22.0f;
    }

    UiButton(app, "BACK", App::HowToPlayBackRect(), true, false, true);
    UiFooter(app, "Enter or Esc: return to the main menu");
}

// ============================================================================
// SCREEN 3: DrawTermsAndName
// Draws the 5 safety acknowledgment checkboxes, the trainee name text box,
// the Proceed button, audio toggles, and Instructor Aneeq's briefing banner.
// ============================================================================
void DrawTermsAndName(const App& app) {
    bool allChecked = AllTermsChecked(app.TermsChecked());
    bool isReadyToProceed = allChecked && HasPlayerName(app.PlayerName());
    int acceptedCount = 0;
    char statusText[80];
    Rectangle nameBoxRect = App::NameInputRect();

    DrawSlateBackground(app.Elapsed());
    UiBold(app, "EVALUATION TERMS & CONDITIONS", 140.0f, 42.0f, 33.0f, colors::kGold);
    UiText(app, "Read and accept each acknowledgment. All five are required.", 140.0f, 84.0f, 19.0f, colors::kMuted);

    // Draw all 5 safety acknowledgment rows
    const bool* checkedTerms = app.TermsChecked();
    for (int termIndex = 0; termIndex < kTermCount; ++termIndex) {
        Rectangle rowRect = App::TermsRowRect(termIndex);
        Rectangle checkBoxRect = {rowRect.x + 12.0f, rowRect.y + 12.0f, 26.0f, 26.0f};
        bool isChecked = checkedTerms[termIndex];
        bool isRowHovered = CheckCollisionPointRec(app.Mouse(), rowRect);

        Color rowFill = {23, 29, 35, 255};
        if (isRowHovered) {
            rowFill = {35, 43, 51, 255};
        }
        DrawRectangleRounded(rowRect, 0.14f, 6, rowFill);

        if (app.TermsFocus() == termIndex) {
            DrawRectangleRoundedLinesEx(rowRect, 0.14f, 6, 1.2f, Fade(colors::kGold, 0.65f));
        }

        Color boxFill = colors::kInset;
        Color boxBorder = colors::kBorder;
        if (isChecked) {
            boxFill = colors::kGold;
            boxBorder = colors::kGold;
        }
        DrawRectangleRounded(checkBoxRect, 0.2f, 4, boxFill);
        DrawRectangleRoundedLinesEx(checkBoxRect, 0.2f, 4, 1.5f, boxBorder);

        if (isChecked) {
            // Draw checkmark inside the gold box
            Vector2 checkStart = {checkBoxRect.x + 6.0f, checkBoxRect.y + 13.0f};
            Vector2 checkMid = {checkBoxRect.x + 11.0f, checkBoxRect.y + 19.0f};
            Vector2 checkEnd = {checkBoxRect.x + 21.0f, checkBoxRect.y + 7.0f};
            DrawLineEx(checkStart, checkMid, 2.5f, colors::kBg);
            DrawLineEx(checkMid, checkEnd, 2.5f, colors::kBg);
            ++acceptedCount;
        }

        UiBold(app, kTermsTitles[termIndex], rowRect.x + 54.0f, rowRect.y + 5.0f, 18.0f, colors::kText);
        Rectangle termBodyRect = {rowRect.x + 54.0f, rowRect.y + 29.0f, 941.0f, 40.0f};
        UiWrapped(app, kTermsText[termIndex], termBodyRect, 17.0f, 19.0f, colors::kMuted);
    }

    // Acceptance counter and Select All / Deselect All button
    std::snprintf(statusText, sizeof(statusText), "%d of %d acknowledgments accepted", acceptedCount, kTermCount);
    Color countColor = colors::kMuted;
    const char* selectAllLabel = "SELECT ALL";
    if (allChecked) {
        countColor = colors::kGreen;
        selectAllLabel = "DESELECT ALL";
    }
    UiText(app, statusText, 140.0f, 505.0f, 19.0f, countColor);

    bool selectAllFocused = (app.TermsFocus() == App::kTermsFocusSelectAll);
    UiButton(app, selectAllLabel, App::TermsSelectAllRect(), true, selectAllFocused, !allChecked);

    // Trainee Name input box
    bool isNameFocused = (app.TermsFocus() == App::kTermsFocusName);
    Color nameBorderColor = colors::kBorder;
    if (isNameFocused) {
        nameBorderColor = colors::kGold;
    }
    UiPanel(nameBoxRect, 0.14f, colors::kPanel, nameBorderColor, 1.5f);
    UiText(app, "Enter Trainee Name:", 160.0f, nameBoxRect.y + 10.0f, 17.0f, colors::kGold);

    if (!app.PlayerName().empty()) {
        UiText(app, app.PlayerName().c_str(), 160.0f, nameBoxRect.y + 36.0f, 25.0f, colors::kText);
    } else {
        UiText(app, "Your name (up to 24 characters)", 160.0f, nameBoxRect.y + 39.0f, 20.0f, Fade(colors::kMuted, 0.65f));
    }

    // Blinking gold text caret when the name box is focused
    bool cursorBlinkVisible = (std::fmod(app.Elapsed(), 1.0f) < 0.55f);
    if (isNameFocused && cursorBlinkVisible) {
        float nameWidth = MeasureTextEx(app.RegularFont(), app.PlayerName().c_str(), 25.0f, 0.5f).x;
        int caretX = static_cast<int>(160.0f + nameWidth) + 2;
        int caretY = static_cast<int>(nameBoxRect.y) + 40;
        DrawRectangle(caretX, caretY, 2, 22, colors::kGold);
    }

    std::snprintf(statusText, sizeof(statusText), "%d / 24", static_cast<int>(app.PlayerName().size()));
    UiText(app, statusText, 690.0f, nameBoxRect.y + 11.0f, 16.0f, colors::kMuted);

    // Proceed to Armory button
    const char* proceedLabel = "CHECK ALL & ENTER NAME";
    if (isReadyToProceed) {
        proceedLabel = "PROCEED TO ARMORY >>";
    }
    bool proceedFocused = (app.TermsFocus() == App::kTermsFocusProceed);
    UiButton(app, proceedLabel, App::ProceedButtonRect(), isReadyToProceed, proceedFocused, isReadyToProceed);

    // Quick Music & SFX toggle pills
    bool musicOn = !app.Audio().IsMusicMuted();
    const char* musicLabel = "MUSIC: OFF (M)";
    if (musicOn) {
        musicLabel = "MUSIC: ON (M)";
    }
    UiPillButton(app, musicLabel, App::TermsMusicToggleRect(), musicOn);

    bool sfxOn = app.Audio().IsSfxEnabled();
    const char* sfxLabel = "SFX: OFF (V)";
    if (sfxOn) {
        sfxLabel = "SFX: ON (V)";
    }
    UiPillButton(app, sfxLabel, App::TermsSfxToggleRect(), sfxOn);

    // Instructor briefing banner at top-right
    std::string briefingTip = InstructorCoach::TermsGuidance(acceptedCount, HasPlayerName(app.PlayerName()), app.PlayerName());
    InstructorMood briefingMood = MOOD_ENCOURAGING;
    if (isReadyToProceed) {
        briefingMood = MOOD_PROUD;
    }
    Rectangle bannerRect = {646.0f, 18.0f, 502.0f, 82.0f};
    UiInstructorBanner(app, bannerRect, "EVALUATION BRIEFING", briefingTip.c_str(), briefingMood, false);
    UiFooter(app, "Tab: focus   |   Space: check   |   Enter: proceed when ready   |   Esc: back");
}

// ============================================================================
// SCREEN 4: DrawGunVault
// Draws the Armory screen: drill mode selector pills, audio/ammo toggles,
// the 2x3 grid of 6 weapons (using kVaultGrid[2][3] + nested row/col loops),
// the Armory Guide instructor banner, and the Night Ops flashlight toggle.
// ============================================================================
void DrawGunVault(const App& app) {
    // Armory backdrop photo (or slate grid fallback)
    if (app.HasTexture(TEX_GUN_VAULT_BG)) {
        Rectangle fullScreenRect = {0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)};
        UiDrawTextureCover(app.GetTexture(TEX_GUN_VAULT_BG), fullScreenRect, 0.5f);

        Color darkTint = {8, 12, 17, 255};
        DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(darkTint, 0.28f));
        DrawRectangleGradientV(0, 0, kScreenWidth, 72, Fade(darkTint, 0.58f), Fade(darkTint, 0.0f));
        DrawRectangleGradientV(0, 600, kScreenWidth, 120, Fade(darkTint, 0.0f), Fade(darkTint, 0.62f));
    } else {
        DrawSlateBackground(app.Elapsed());
    }

    // Top-left drill mode selector pills
    if (app.IsFreePracticeMode()) {
        UiPillButton(app, GetDrillConfig(DRILL_FREE_PRACTICE).shortLabel, App::VaultModePillRect(0), true);
        UiText(app, "UNTIMED OPEN BAY  |  1-6 SWITCHES WEAPON IN-RANGE", 174.0f, 23.0f, 15.0f, colors::kMuted);
    } else {
        const DrillMode evaluationModes[5] = {
            DRILL_EVALUATION,
            DRILL_RAPID,
            DRILL_PRECISION,
            DRILL_GUN_GAME,
            DRILL_SURVIVAL
        };
        for (int modeIndex = 0; modeIndex < 5; ++modeIndex) {
            bool isActiveMode = (app.SelectedDrill() == evaluationModes[modeIndex]);
            UiPillButton(app,
                         GetDrillConfig(evaluationModes[modeIndex]).shortLabel,
                         App::VaultModePillRect(modeIndex),
                         isActiveMode);
        }
    }

    // Top-right audio and ammo toggles
    bool musicOn = !app.Audio().IsMusicMuted();
    const char* musicLabel = "MUSIC: OFF (M)";
    if (musicOn) {
        musicLabel = "MUSIC: ON (M)";
    }
    UiPillButton(app, musicLabel, App::VaultMusicToggleRect(), musicOn);

    bool sfxOn = app.Audio().IsSfxEnabled();
    const char* sfxLabel = "SFX: OFF (V)";
    if (sfxOn) {
        sfxLabel = "SFX: ON (V)";
    }
    UiPillButton(app, sfxLabel, App::VaultSfxToggleRect(), sfxOn);

    bool infiniteAmmoOn = app.InfiniteAmmoPref();
    const char* ammoLabel = "TACTICAL RELOAD";
    if (infiniteAmmoOn) {
        ammoLabel = "INFINITE AMMO: ON";
    }
    UiPillButton(app, ammoLabel, App::VaultInfiniteAmmoRect(), infiniteAmmoOn);

    // 2D Array + Nested Loops (Lectures 13 & 31): 2 rows x 3 columns Armory weapon grid
    const int kVaultGrid[2][3] = {{0, 1, 2}, {3, 4, 5}};
    int previewGunIndex = app.SelectedGunIndex();

    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            int gunIndex = kVaultGrid[row][col];
            Rectangle cardRect = App::VaultCardRect(gunIndex);
            const Gun& gun = kGuns[gunIndex];

            bool isSelected = (gunIndex == app.SelectedGunIndex());
            bool isHovered = CheckCollisionPointRec(app.Mouse(), cardRect);
            if (isHovered) {
                previewGunIndex = gunIndex;
            }

            bool isGunGame = (!app.IsFreePracticeMode() && app.SelectedDrill() == DRILL_GUN_GAME);

            // Pick card background fill (semi-transparent when the armory photo is visible)
            Color baseFill = colors::kPanel;
            if (isSelected) {
                baseFill = colors::kPanelHi;
            }
            Color cardFill = baseFill;
            if (app.HasTexture(TEX_GUN_VAULT_BG)) {
                float cardAlpha = 0.72f;
                if (isSelected) {
                    cardAlpha = 0.80f;
                }
                cardFill = Fade(baseFill, cardAlpha);
            }

            // Pick card border color and thickness
            Color cardBorder = Fade(colors::kBorder, 0.5f);
            float cardBorderWidth = 1.5f;
            if (isSelected) {
                cardBorder = colors::kGold;
                cardBorderWidth = 2.5f;
            } else if (isHovered) {
                cardBorder = colors::kMuted;
            }

            UiPanel(cardRect, 0.05f, cardFill, cardBorder, cardBorderWidth);

            // Top card status tag (Gun Game tier, SELECTED, or weapon role tag)
            float cardCenterX = cardRect.x + cardRect.width * 0.5f;
            if (isGunGame) {
                char tierText[24];
                Color tierColor = colors::kGreen;
                if (gunIndex == 0) {
                    std::snprintf(tierText, sizeof(tierText), "TIER 1 (START)");
                    tierColor = colors::kGold;
                } else {
                    std::snprintf(tierText, sizeof(tierText), "TIER %d", gunIndex + 1);
                }
                UiCentered(app, tierText, cardCenterX, cardRect.y + 8.0f, 15.0f, tierColor, true);
            } else if (isSelected) {
                UiCentered(app, "SELECTED", cardCenterX, cardRect.y + 8.0f, 15.0f, colors::kGold, true);
            } else {
                UiText(app, gun.roleTag, cardRect.x + 18.0f, cardRect.y + 9.0f, 13.0f, Fade(colors::kGold, 0.78f));
            }

            // Top-right per-weapon mastery badge (Gold Master / Silver / Bronze / Kill progress)
            const WeaponMastery& mastery = app.History().GunMastery(gunIndex);
            int tier = app.History().MasteryTier(gunIndex);
            char masteryTag[24];
            Color masteryColor = colors::kMuted;
            if (tier >= 3) {
                std::snprintf(masteryTag, sizeof(masteryTag), "GOLD MASTER");
                masteryColor = colors::kGold;
            } else if (tier == 2) {
                std::snprintf(masteryTag, sizeof(masteryTag), "SILVER  %dHS", mastery.headshots);
                masteryColor = Color{186, 224, 248, 255};
            } else if (tier == 1) {
                std::snprintf(masteryTag, sizeof(masteryTag), "BRONZE  %dK", mastery.kills);
                masteryColor = Color{228, 162, 96, 255};
            } else {
                std::snprintf(masteryTag, sizeof(masteryTag), "%d / %d KILLS", mastery.kills, kMasteryTier1Kills);
                masteryColor = Fade(colors::kMuted, 0.80f);
            }
            float mTagW = MeasureTextEx(app.BoldFont(), masteryTag, 12.0f, 0.6f).x;
            UiBold(app, masteryTag, cardRect.x + cardRect.width - 16.0f - mTagW, cardRect.y + 10.0f, 12.0f, masteryColor);

            // Weapon name and short wrapped description
            UiCentered(app, gun.name, cardCenterX, cardRect.y + 27.0f, 25.0f, colors::kText, true);
            Rectangle descRect = {cardRect.x + 18.0f, cardRect.y + 60.0f, 360.0f, 40.0f};
            UiWrapped(app, gun.wrappedDescription, descRect, 16.5f, 19.0f, colors::kMuted);

            // Four stat bars on the left half of the card
            char statText[32];

            std::snprintf(statText, sizeof(statText), "%.1fx", gun.scoreMultiplier);
            DrawStatBar(app, "Score", statText, cardRect.x + 18.0f, cardRect.y + 106.0f, gun.scoreMultiplier / 2.5f, colors::kGold);

            std::snprintf(statText, sizeof(statText), "%d rds", gun.ammoCapacity);
            DrawStatBar(app, "Capacity", statText, cardRect.x + 18.0f, cardRect.y + 142.0f, gun.ammoCapacity / 32.0f, colors::kGreen);

            int accuracyPercent = static_cast<int>(std::lround(gun.accuracy * 100.0f));
            std::snprintf(statText, sizeof(statText), "%d%%", accuracyPercent);
            DrawStatBar(app, "Accuracy", statText, cardRect.x + 18.0f, cardRect.y + 178.0f, gun.accuracy, colors::kText);

            int fireRatePercent = static_cast<int>(std::lround(gun.fireRate * 100.0f));
            std::snprintf(statText, sizeof(statText), "%d%%", fireRatePercent);
            DrawStatBar(app, "Fire rate", statText, cardRect.x + 18.0f, cardRect.y + 214.0f, gun.fireRate, colors::kBlue);

            // Right half of the card: Range label, weapon sprite preview bay, and fire mode
            int rangePercent = static_cast<int>(std::lround(gun.range * 100.0f));
            std::snprintf(statText, sizeof(statText), "RANGE %d%%", rangePercent);
            UiCentered(app, statText, cardRect.x + 298.0f, cardRect.y + 105.0f, 14.0f, colors::kMuted, false);

            Rectangle spriteBayRect = {cardRect.x + 210.0f, cardRect.y + 124.0f, 176.0f, 98.0f};
            DrawRectangleRounded(spriteBayRect, 0.12f, 10, Fade(colors::kInset, 0.72f));

            Color bayBorderColor = Fade(colors::kBorder, 0.22f);
            if (isSelected) {
                bayBorderColor = Fade(colors::kGold, 0.35f);
            }
            DrawRectangleRoundedLinesEx(spriteBayRect, 0.12f, 10, 1.0f, bayBorderColor);

            Vector2 spriteCenter = {
                spriteBayRect.x + spriteBayRect.width * 0.5f,
                spriteBayRect.y + spriteBayRect.height * 0.5f
            };
            UiGunSprite(app, gunIndex, spriteCenter, 164.0f, 86.0f, 0.0f, mastery.finish);
            if (app.History().IsGunLaserEquipped(gunIndex)) {
                DrawCircleV({spriteBayRect.x + 14.0f, spriteBayRect.y + 13.0f}, 3.5f, Color{255, 58, 52, 255});
                UiBold(app, "LASER", spriteBayRect.x + 22.0f, spriteBayRect.y + 7.5f, 11.5f, Color{255, 118, 112, 255});
            }
            if (mastery.finish != FINISH_STANDARD) {
                const char* fLabel = GunFinishLabel(mastery.finish);
                float fw = MeasureTextEx(app.BoldFont(), fLabel, 11.5f, 0.6f).x;
                Color fCol = (mastery.finish == FINISH_GOLD) ? colors::kGold : Color{170, 206, 236, 255};
                UiBold(app, fLabel, spriteBayRect.x + spriteBayRect.width - 10.0f - fw, spriteBayRect.y + 7.5f, 11.5f, fCol);
            }
            UiCentered(app, gun.FireModeLabel(), cardRect.x + 298.0f, cardRect.y + 230.0f, 15.5f, colors::kMuted, false);
        }
    }

    // Bottom-left Armory Guide banner
    std::string armoryTip = InstructorCoach::ArmoryGuidance(previewGunIndex,
                                                            app.SelectedDrill(),
                                                            app.InfiniteAmmoPref(),
                                                            app.PlayerName());
    Rectangle guideBannerRect = {26.0f, 612.0f, 540.0f, 62.0f};
    UiInstructorBanner(app, guideBannerRect, "ARMORY GUIDE", armoryTip.c_str(), MOOD_ENCOURAGING, false);

    // Bottom-center Mastery & Cosmetic Loadout Panel (for the currently selected weapon)
    Rectangle loadoutRect = App::VaultLoadoutPanelRect();
    int selGun = app.SelectedGunIndex();
    const WeaponMastery& selMastery = app.History().GunMastery(selGun);
    UiPanel(loadoutRect, 0.14f, Color{20, 27, 35, 242}, Fade(colors::kGold, 0.45f), 1.3f);

    char headerBuf[64];
    std::snprintf(headerBuf, sizeof(headerBuf), "%s  |  %d KILLS  |  %d HS",
                  kGuns[selGun].name, selMastery.kills, selMastery.headshots);
    UiBold(app, headerBuf, loadoutRect.x + 12.0f, loadoutRect.y + 6.0f, 13.5f, colors::kText);

    char nextBuf[48];
    Color nextCol = colors::kGold;
    if (!app.History().IsFinishUnlocked(selGun, FINISH_CARBON)) {
        std::snprintf(nextBuf, sizeof(nextBuf), "Carbon & Dot at %dK", kMasteryTier1Kills);
        nextCol = colors::kMuted;
    } else if (!app.History().IsLaserUnlocked(selGun)) {
        std::snprintf(nextBuf, sizeof(nextBuf), "Laser & Holo at %dK", kMasteryTier2Kills);
        nextCol = Color{186, 224, 248, 255};
    } else if (!app.History().IsFinishUnlocked(selGun, FINISH_GOLD)) {
        std::snprintf(nextBuf, sizeof(nextBuf), "Gold & Chevron at %d HS", kMasteryTier3Headshots);
        nextCol = colors::kGold;
    } else {
        std::snprintf(nextBuf, sizeof(nextBuf), "MASTERED - ALL UNLOCKED");
        nextCol = colors::kGreen;
    }
    float nextW = MeasureTextEx(app.BoldFont(), nextBuf, 12.5f, 0.6f).x;
    UiBold(app, nextBuf, loadoutRect.x + loadoutRect.width - 12.0f - nextW, loadoutRect.y + 7.0f, 12.5f, nextCol);

    auto drawLoadoutPill = [&](Rectangle r, const char* label, bool unlocked, bool active, Color activeCol) {
        bool hov = unlocked && CheckCollisionPointRec(app.Mouse(), r);
        Color bg = !unlocked ? Fade(colors::kInset, 0.85f)
                             : (active ? Fade(activeCol, 0.24f) : (hov ? colors::kPanelHi : colors::kInset));
        Color border = !unlocked ? Fade(colors::kBorder, 0.22f)
                                 : (active ? activeCol : (hov ? colors::kBorder : Fade(colors::kBorder, 0.45f)));
        Color txt = !unlocked ? Fade(colors::kMuted, 0.55f)
                              : (active ? activeCol : colors::kText);
        DrawRectangleRounded(r, 0.42f, 10, bg);
        DrawRectangleRoundedLinesEx(r, 0.42f, 10, active ? 1.5f : 1.0f, border);
        UiCentered(app, label, r.x + r.width * 0.5f, r.y + (r.height - 13.0f) * 0.5f, 13.0f, txt, true);
    };

    bool anyExtraFinish = app.History().IsFinishUnlocked(selGun, FINISH_CARBON) ||
                          app.History().IsFinishUnlocked(selGun, FINISH_GOLD);
    char finishBtn[32];
    if (!anyExtraFinish) {
        std::snprintf(finishBtn, sizeof(finishBtn), "FINISH [10K]");
    } else {
        std::snprintf(finishBtn, sizeof(finishBtn), "FINISH: %s", GunFinishLabel(selMastery.finish));
    }
    drawLoadoutPill(App::VaultFinishRect(), finishBtn, anyExtraFinish,
                    selMastery.finish != FINISH_STANDARD,
                    (selMastery.finish == FINISH_GOLD) ? colors::kGold : Color{168, 212, 245, 255});

    bool laserUnlocked = app.History().IsLaserUnlocked(selGun);
    bool laserOn = app.History().IsGunLaserEquipped(selGun);
    const char* laserBtn = !laserUnlocked ? "LASER [25K]" : (laserOn ? "LASER: ON" : "LASER: OFF");
    drawLoadoutPill(App::VaultLaserRect(), laserBtn, laserUnlocked, laserOn, Color{255, 88, 82, 255});

    bool anyExtraReticle = app.History().IsReticleUnlocked(RETICLE_DOT) ||
                           app.History().IsReticleUnlocked(RETICLE_HOLO) ||
                           app.History().IsReticleUnlocked(RETICLE_CHEVRON);
    char reticleBtn[32];
    if (!anyExtraReticle) {
        std::snprintf(reticleBtn, sizeof(reticleBtn), "SIGHT [10K]");
    } else {
        std::snprintf(reticleBtn, sizeof(reticleBtn), "SIGHT: %s", ReticleStyleLabel(app.ActiveReticleStyle()));
    }
    drawLoadoutPill(App::VaultReticleRect(), reticleBtn, anyExtraReticle,
                    app.ActiveReticleStyle() != RETICLE_CLASSIC, colors::kGreen);

    // Bottom-right Night Ops flashlight toggle card
    Rectangle nightOpsRect = App::VaultNightOpsRect();
    bool isNightOpsOn = app.NightOpsPref();
    bool isNightOpsHovered = CheckCollisionPointRec(app.Mouse(), nightOpsRect);

    Color nightOpsFill = colors::kInset;
    Color nightOpsBorder = Fade(colors::kBorder, 0.45f);
    float nightOpsBorderWidth = 1.2f;
    Color moonColor = Fade(colors::kMuted, 0.45f);
    Color moonCutoutColor = colors::kInset;
    const char* nightOpsTitle = "NIGHT OPS: OFF";
    Color nightOpsTitleColor = colors::kText;
    const char* nightOpsSubtitle = "Click for Flashlight";
    Color nightOpsSubtitleColor = colors::kMuted;

    if (isNightOpsOn) {
        nightOpsFill = {26, 36, 56, 245};
        nightOpsBorder = colors::kGold;
        nightOpsBorderWidth = 2.0f;
        moonColor = colors::kGold;
        moonCutoutColor = {26, 36, 56, 255};
        nightOpsTitle = "NIGHT OPS: ON";
        nightOpsTitleColor = colors::kGold;
        nightOpsSubtitle = "Flashlight (+15% pts)";
        nightOpsSubtitleColor = {150, 212, 255, 255};
    } else if (isNightOpsHovered) {
        nightOpsFill = colors::kPanelHi;
        nightOpsBorder = colors::kBorder;
        moonCutoutColor = colors::kPanelHi;
    }

    UiPanel(nightOpsRect, 0.16f, nightOpsFill, nightOpsBorder, nightOpsBorderWidth);

    // Draw a crescent moon icon by overlapping two circles
    DrawCircleV({nightOpsRect.x + 24.0f, nightOpsRect.y + 31.0f}, 9.5f, moonColor);
    DrawCircleV({nightOpsRect.x + 28.0f, nightOpsRect.y + 28.0f}, 7.5f, moonCutoutColor);

    UiBold(app, nightOpsTitle, nightOpsRect.x + 44.0f, nightOpsRect.y + 12.0f, 17.5f, nightOpsTitleColor);
    UiText(app, nightOpsSubtitle, nightOpsRect.x + 44.0f, nightOpsRect.y + 35.0f, 13.5f, nightOpsSubtitleColor);

    UiFooter(app, "Arrows/A/D or 1-6: browse   |   Enter or double-click card: start   |   Esc: back");
}

// ============================================================================
// SCREEN 5: DrawShootingRange
// Draws the live firing range: shaken range bay, targets, bullet impacts,
// explosions/particles/shell casings, weapon & muzzle flash, Night Ops
// flashlight lightmap, score popups, tactical strips, top HUD, live coach,
// and the Pause overlay modal.
// ============================================================================
void DrawShootingRange(const App& app) {
    const Session& session = app.CurrentSession();
    const Gun& gun = app.SelectedGun();
    char textBuffer[64];

    // ------------------------------------------------------------------------
    // Step 1: Apply screen shake to the range world (paused = zero shake)
    // ------------------------------------------------------------------------
    Vector2 shakeOffset = {0.0f, 0.0f};
    if (!app.IsPaused()) {
        shakeOffset = app.Vfx().ShakeOffset(app.Elapsed());
    }
    EndMode2D();
    BeginMode2D(app.MakeCamera(shakeOffset));

    // Range back wall gradient
    Color wallTopColor = {46, 58, 68, 255};
    Color wallBottomColor = {64, 79, 90, 255};
    DrawRectangleGradientV(-24, kTopBarHeight - 24, kScreenWidth + 48, 584, wallTopColor, wallBottomColor);

    // Four soft overhead spotlight cones
    for (int lightIndex = 0; lightIndex < 4; ++lightIndex) {
        float lightX = 180.0f + lightIndex * 306.0f;
        Vector2 topPoint = {lightX, static_cast<float>(kTopBarHeight)};
        Vector2 bottomLeft = {lightX - 170.0f, 610.0f};
        Vector2 bottomRight = {lightX + 170.0f, 610.0f};
        DrawTriangle(topPoint, bottomLeft, bottomRight, Fade(colors::kGold, 0.032f));
    }

    // Vertical acoustic wall panel seams
    Color seamLight = {76, 92, 104, 255};
    Color seamDark = {48, 62, 73, 255};
    for (int seamX = 0; seamX < kScreenWidth; seamX += 120) {
        DrawLine(seamX, kTopBarHeight, seamX, 610, seamLight);
        DrawLine(seamX + 2, kTopBarHeight, seamX + 2, 610, seamDark);
    }

    // Overhead metal target track rail
    Color railFill = {28, 34, 40, 255};
    Color railEdge = {92, 102, 112, 255};
    DrawRectangle(-24, kTopBarHeight, kScreenWidth + 48, 12, railFill);
    DrawLine(-24, kTopBarHeight + 12, kScreenWidth + 24, kTopBarHeight + 12, railEdge);

    // Wooden shooting bench counter at the bottom of the bay
    Color benchWood = {94, 70, 52, 255};
    Color benchTrim = {46, 42, 38, 255};
    Color benchHighlight = {112, 84, 60, 255};
    Color benchPlankLine = {76, 57, 44, 255};
    DrawRectangle(-24, 610, kScreenWidth + 48, 94, benchWood);
    DrawRectangle(-24, 610, kScreenWidth + 48, 7, benchTrim);
    DrawLine(-24, 646, kScreenWidth + 24, 646, benchHighlight);
    for (int plankX = -300; plankX < 1550; plankX += 240) {
        DrawLine(plankX + 70, 617, plankX, 680, benchPlankLine);
    }

    // ------------------------------------------------------------------------
    // Step 2: Clip world objects to the firing lane and draw targets & VFX
    // ------------------------------------------------------------------------
    float playfieldY = static_cast<float>(kTopBarHeight + 1);
    float playfieldHeight = static_cast<float>(kScreenHeight - kTopBarHeight - kBottomBarHeight - 1);
    app.BeginLogicalScissor(0.0f, playfieldY, static_cast<float>(kScreenWidth), playfieldHeight);

    // Active targets downrange
    const Target* targets = session.Targets();
    for (int targetIndex = 0; targetIndex < kMaxTargets; ++targetIndex) {
        if (targets[targetIndex].active) {
            DrawRangeTarget(app, targets[targetIndex]);
        }
    }

    // Recorded misses (orange rings) and accidental hostage hits (red X marks)
    const ShotRecord* shots = session.Shots();
    for (int shotIndex = 0; shotIndex < session.ShotCount(); ++shotIndex) {
        const ShotRecord& shot = shots[shotIndex];
        if (shot.isHostageHit) {
            Color penaltyRed = {246, 82, 74, 255};
            DrawLineEx({shot.x - 6.0f, shot.y - 6.0f}, {shot.x + 6.0f, shot.y + 6.0f}, 2.4f, penaltyRed);
            DrawLineEx({shot.x + 6.0f, shot.y - 6.0f}, {shot.x - 6.0f, shot.y + 6.0f}, 2.4f, penaltyRed);
        } else if (!shot.isHit) {
            DrawRing({shot.x, shot.y}, 5.0f, 6.4f, 0.0f, 360.0f, 24, colors::kOrange);
        }
    }

    // Expanding explosion / shockwave rings
    const Shockwave* shockwaves = app.Vfx().Shockwaves();
    for (int waveIndex = 0; waveIndex < app.Vfx().ShockwaveCount(); ++waveIndex) {
        const Shockwave& wave = shockwaves[waveIndex];
        float waveAlpha = ClampFloat(wave.life / wave.maxLife, 0.0f, 1.0f);

        float thinInnerRadius = 0.0f;
        if (wave.radius > 6.0f) {
            thinInnerRadius = wave.radius - 5.5f;
        }
        DrawRing(wave.pos, thinInnerRadius, wave.radius, 0.0f, 360.0f, 56, Fade(wave.color, waveAlpha * 0.85f));

        float wideInnerRadius = 0.0f;
        if (wave.radius > 16.0f) {
            wideInnerRadius = wave.radius - 16.0f;
        }
        DrawRing(wave.pos, wideInnerRadius, wave.radius, 0.0f, 360.0f, 56, Fade(wave.color, waveAlpha * 0.22f));
    }

    // Sparks, debris squares, and smoke particles
    const Particle* particles = app.Vfx().Particles();
    for (int particleIndex = 0; particleIndex < app.Vfx().ParticleCount(); ++particleIndex) {
        const Particle& particle = particles[particleIndex];
        float particleAlpha = ClampFloat(particle.life / particle.maxLife, 0.0f, 1.0f);
        if (particle.isSquare) {
            Rectangle squareRect = {particle.pos.x, particle.pos.y, particle.size, particle.size};
            Vector2 squareOrigin = {particle.size * 0.5f, particle.size * 0.5f};
            DrawRectanglePro(squareRect, squareOrigin, particle.rotation, Fade(particle.color, particleAlpha));
        } else {
            DrawCircleV(particle.pos, particle.size * 0.5f, Fade(particle.color, particleAlpha));
        }
    }

    // Ejected brass bullet casings and red shotgun shells
    const ShellCasing* shells = app.Vfx().Shells();
    for (int shellIndex = 0; shellIndex < app.Vfx().ShellCount(); ++shellIndex) {
        const ShellCasing& shell = shells[shellIndex];
        float shellAlpha = ClampFloat(shell.life / 0.25f, 0.0f, 1.0f);

        float shellWidth = 9.0f;
        float shellHeight = 3.5f;
        Color shellColor = colors::kGold;
        if (shell.isShotgunShell) {
            shellWidth = 12.0f;
            shellHeight = 5.0f;
            shellColor = {198, 54, 48, 255};
        }

        Rectangle shellRect = {shell.pos.x, shell.pos.y, shellWidth, shellHeight};
        DrawRectanglePro(shellRect, {5.0f, 2.0f}, shell.angle, Fade(shellColor, shellAlpha));
    }

    // Player's weapon in the lower-right corner (tilts and kicks back on shot/reload)
    float kick = app.Vfx().WeaponKick();
    float reloadOffsetY = 0.0f;
    float reloadAngleOffset = 0.0f;
    if (session.IsReloading()) {
        reloadOffsetY = 24.0f;
        reloadAngleOffset = 14.0f;
    }
    Vector2 gunCenter = {1112.0f + kick * 18.0f, 628.0f + kick * 12.0f + reloadOffsetY};
    float gunAngle = 12.0f + kick * 10.0f - reloadAngleOffset;
    Vector2 muzzlePos = UiGunSprite(app,
                                    app.SelectedGunIndex(),
                                    gunCenter,
                                    286.0f,
                                    122.0f,
                                    gunAngle,
                                    app.ActiveGunFinish());

    // Daytime Red Laser Sight (in Night Ops with lightmap we draw it after the lightmap so it glows through darkness!)
    bool showLaser = (!app.IsPaused() && !session.IsReloading() && app.IsActiveGunLaserEquipped());
    if (showLaser && !(session.NightOps() && app.HasLightMap())) {
        UiLaserSight(muzzlePos, app.Mouse(), app.Elapsed());
    }

    // Three-layer muzzle flash burst at the barrel tip
    if (app.Vfx().MuzzleFlash() > 0.0f) {
        float flashScale = 0.75f + 0.5f * ClampFloat(app.Vfx().MuzzleFlash() / 0.07f, 0.0f, 1.0f);
        DrawCircleV(muzzlePos, 26.0f * flashScale, Fade(colors::kOrange, 0.35f));
        DrawCircleV(muzzlePos, 17.0f * flashScale, Fade(colors::kGold, 0.65f));
        DrawCircleV(muzzlePos, 8.5f * flashScale, Fade(WHITE, 0.92f));
    }

    // Restore full viewport scissor and switch back to the steady (unshaken) UI camera
    app.BeginViewportScissor();
    EndMode2D();
    BeginMode2D(app.MakeCamera());

    // ------------------------------------------------------------------------
    // Step 3: Night Ops Flashlight Lightmap (drawn unshaken so edges stay clean)
    // ------------------------------------------------------------------------
    if (session.NightOps() && app.HasLightMap()) {
        app.BeginLogicalScissor(0.0f, playfieldY, static_cast<float>(kScreenWidth), playfieldHeight);
        const Texture2D& lightTexture = app.LightMap().texture;
        Rectangle lightSource = {
            0.0f,
            0.0f,
            static_cast<float>(lightTexture.width),
            -static_cast<float>(lightTexture.height)
        };
        Rectangle lightDest = {0.0f, 0.0f, static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)};
        BeginBlendMode(BLEND_MULTIPLIED);
        DrawTexturePro(lightTexture, lightSource, lightDest, {0.0f, 0.0f}, 0.0f, WHITE);
        EndBlendMode();
        if (showLaser) {
            Vector2 shakenMuzzle = {muzzlePos.x + shakeOffset.x, muzzlePos.y + shakeOffset.y};
            UiLaserSight(shakenMuzzle, app.Mouse(), app.Elapsed());
        }
        app.BeginViewportScissor();
    }

    // ------------------------------------------------------------------------
    // Step 4: Floating score popups (+15, HEADSHOT!, BLAST!, etc.)
    // ------------------------------------------------------------------------
    const FloatingPopup* popups = app.Vfx().Popups();
    for (int popupIndex = 0; popupIndex < app.Vfx().PopupCount(); ++popupIndex) {
        const FloatingPopup& popup = popups[popupIndex];
        float popupAlpha = ClampFloat(popup.life / (popup.maxLife * 0.5f), 0.0f, 1.0f);

        // Drop shadow + main popup text
        UiCentered(app, popup.text.c_str(), popup.pos.x + 1.0f, popup.pos.y + 1.0f, popup.fontSize, Fade(BLACK, 0.55f * popupAlpha), true);
        UiCentered(app, popup.text.c_str(), popup.pos.x, popup.pos.y, popup.fontSize, Fade(popup.color, popupAlpha), true);

        if (!popup.subtext.empty()) {
            UiCentered(app, popup.subtext.c_str(), popup.pos.x, popup.pos.y + popup.fontSize - 2.0f, 14.0f, Fade(colors::kGold, popupAlpha), true);
        }
    }

    // ------------------------------------------------------------------------
    // Step 5: Screen-edge status glow borders (Bullet Time, Streak, Flashes)
    // ------------------------------------------------------------------------
    Rectangle screenGlowRect = {
        2.0f,
        static_cast<float>(kTopBarHeight + 2),
        static_cast<float>(kScreenWidth - 4),
        static_cast<float>(kScreenHeight - kTopBarHeight - kBottomBarHeight - 4)
    };

    if (session.IsBulletTimeActive()) {
        float bulletTimePulse = 0.20f + 0.12f * std::sin(app.Elapsed() * 6.0f);
        Color cyanGlow = {92, 232, 255, 255};
        DrawRectangleLinesEx(screenGlowRect, 7.0f, Fade(cyanGlow, bulletTimePulse + 0.25f));
    } else if (session.CurrentStreak() >= 10) {
        float streakPulse = 0.08f + 0.06f * std::sin(app.Elapsed() * 7.5f);
        DrawRectangleLinesEx(screenGlowRect, 5.0f, Fade(colors::kGold, streakPulse + 0.16f));
    }

    if (app.Vfx().RedFlashAlpha() > 0.01f) {
        Color redAlert = {246, 72, 62, 255};
        DrawRectangleLinesEx(screenGlowRect, 10.0f, Fade(redAlert, app.Vfx().RedFlashAlpha() * 0.65f));
    }

    if (app.Vfx().GoldFlashAlpha() > 0.01f) {
        Color boostFlash = {116, 232, 245, 255};
        DrawRectangleLinesEx(screenGlowRect, 8.0f, Fade(boostFlash, app.Vfx().GoldFlashAlpha() * 0.55f));
    }

    // ------------------------------------------------------------------------
    // Step 6: Top Tactical Strips (Left: Pace Bar, Center: Boss/Slow-Mo, Right: Mode)
    // ------------------------------------------------------------------------

    // LEFT TOP STRIP: Live Personal Best / #1 Rival Pace Bar
    if (!session.IsFreePractice()) {
        int currentPoints = session.TotalPoints();
        int pbTarget = app.RunPbTarget();
        int top1Target = app.RunTop1Target();
        int benchmarkScore = session.PassScore();
        std::string benchmarkLabel = "QUALIFY";
        bool hasBeatenRecord = false;

        if (pbTarget > 0 && top1Target > 0) {
            int lowerTarget = pbTarget;
            int higherTarget = top1Target;
            if (top1Target < pbTarget) {
                lowerTarget = top1Target;
                higherTarget = pbTarget;
            }

            if (currentPoints <= lowerTarget) {
                benchmarkScore = lowerTarget;
                if (pbTarget == top1Target) {
                    benchmarkLabel = "PB / #1";
                } else if (lowerTarget == pbTarget) {
                    benchmarkLabel = "PB PACE";
                } else {
                    benchmarkLabel = "#1 RIVAL";
                }
            } else if (currentPoints <= higherTarget) {
                benchmarkScore = higherTarget;
                if (higherTarget == top1Target) {
                    benchmarkLabel = "#1 RIVAL";
                } else {
                    benchmarkLabel = "PB PACE";
                }
            } else {
                benchmarkScore = higherTarget;
                benchmarkLabel = "NEW #1!";
                hasBeatenRecord = true;
            }
        } else if (top1Target > 0) {
            benchmarkScore = top1Target;
            if (currentPoints > top1Target) {
                benchmarkLabel = "NEW #1!";
                hasBeatenRecord = true;
            } else {
                benchmarkLabel = "#1 RIVAL";
            }
        } else if (pbTarget > 0) {
            benchmarkScore = pbTarget;
            if (currentPoints > pbTarget) {
                benchmarkLabel = "NEW PB!";
                hasBeatenRecord = true;
            } else {
                benchmarkLabel = "PB PACE";
            }
        } else if (currentPoints >= session.PassScore()) {
            benchmarkLabel = "PASSED!";
            hasBeatenRecord = true;
        }

        Rectangle paceBox = {20.0f, 66.0f, 324.0f, 34.0f};
        Color paceColor = colors::kBlue;
        if (hasBeatenRecord) {
            paceColor = colors::kGold;
        } else if (currentPoints >= session.PassScore()) {
            paceColor = colors::kGreen;
        }

        UiPanel(paceBox, 0.35f, Fade(colors::kInset, 0.86f), Fade(paceColor, 0.52f), 1.2f);
        UiBold(app, benchmarkLabel.c_str(), paceBox.x + 12.0f, paceBox.y + 5.0f, 14.0f, paceColor);

        int pointDifference = currentPoints - benchmarkScore;
        char paceValueText[48];
        if (pointDifference >= 0) {
            std::snprintf(paceValueText, sizeof(paceValueText), "+%s ahead", FormatGroupedNumber(pointDifference).c_str());
        } else {
            std::snprintf(paceValueText,
                          sizeof(paceValueText),
                          "%s / %s",
                          FormatGroupedNumber(currentPoints).c_str(),
                          FormatGroupedNumber(benchmarkScore).c_str());
        }

        float paceValueWidth = MeasureTextEx(app.BoldFont(), paceValueText, 14.0f, 0.6f).x;
        Color paceValueColor = colors::kText;
        if (hasBeatenRecord) {
            paceValueColor = colors::kGold;
        }
        UiBold(app, paceValueText, paceBox.x + paceBox.width - 12.0f - paceValueWidth, paceBox.y + 5.0f, 14.0f, paceValueColor);

        float paceFillRatio = 1.0f;
        if (benchmarkScore > 0) {
            paceFillRatio = ClampFloat(static_cast<float>(currentPoints) / static_cast<float>(benchmarkScore), 0.0f, 1.0f);
        }
        Rectangle paceTrack = {paceBox.x + 12.0f, paceBox.y + 23.0f, paceBox.width - 24.0f, 6.0f};
        Rectangle paceFill = {paceBox.x + 12.0f, paceBox.y + 23.0f, (paceBox.width - 24.0f) * paceFillRatio, 6.0f};
        DrawRectangleRounded(paceTrack, 0.5f, 4, colors::kPanel);
        DrawRectangleRounded(paceFill, 0.5f, 4, paceColor);
    } else {
        Color subtitleColor = {168, 184, 194, 255};
        UiText(app, GetDrillConfig(session.Mode()).subtitle, 24.0f, 74.0f, 14.0f, subtitleColor);
    }

    // CENTER TOP STRIP: Juggernaut Boss Health Bar, Bullet Time Bar, or Drill Subtitle
    const Target* activeBoss = session.ActiveBoss();
    if (activeBoss != nullptr) {
        Rectangle bossBox = {422.0f, 64.0f, 436.0f, 38.0f};
        const Color kBossRed = {246, 82, 74, 255};
        Color bossBg = {30, 14, 16, 255};
        UiPanel(bossBox, 0.30f, Fade(bossBg, 0.92f), kBossRed, 1.8f);

        std::snprintf(textBuffer, sizeof(textBuffer), "JUGGERNAUT BOSS   [HP %d / %d]", activeBoss->armorHp, activeBoss->maxArmorHp);
        UiBold(app, textBuffer, bossBox.x + 14.0f, bossBox.y + 5.0f, 15.0f, kBossRed);

        char bossTimeText[16];
        std::snprintf(bossTimeText, sizeof(bossTimeText), "%.1fs", activeBoss->timeRemaining);
        float bossTimeWidth = MeasureTextEx(app.BoldFont(), bossTimeText, 14.5f, 0.6f).x;
        UiBold(app, bossTimeText, bossBox.x + bossBox.width - 14.0f - bossTimeWidth, bossBox.y + 5.0f, 14.5f, colors::kGold);

        int segmentCount = 5;
        if (activeBoss->maxArmorHp > 0) {
            segmentCount = activeBoss->maxArmorHp;
        }
        float totalBarWidth = bossBox.width - 28.0f;
        float segmentWidth = (totalBarWidth - (segmentCount - 1) * 4.0f) / static_cast<float>(segmentCount);
        for (int segmentIndex = 0; segmentIndex < segmentCount; ++segmentIndex) {
            Rectangle segmentRect = {
                bossBox.x + 14.0f + segmentIndex * (segmentWidth + 4.0f),
                bossBox.y + 24.0f,
                segmentWidth,
                8.0f
            };
            Color segmentColor = colors::kPanel;
            if (segmentIndex < activeBoss->armorHp) {
                segmentColor = kBossRed;
            }
            DrawRectangleRounded(segmentRect, 0.35f, 4, segmentColor);
        }
    } else if (session.IsBulletTimeActive()) {
        Rectangle bulletTimeBox = {486.0f, 66.0f, 308.0f, 34.0f};
        const Color kCyan = {92, 232, 255, 255};
        Color bulletTimeBg = {14, 34, 48, 255};
        UiPanel(bulletTimeBox, 0.35f, Fade(bulletTimeBg, 0.90f), kCyan, 1.6f);

        float boxCenterX = bulletTimeBox.x + bulletTimeBox.width * 0.5f;
        UiCentered(app, "BULLET TIME  (35% SPEED)", boxCenterX, bulletTimeBox.y + 5.0f, 15.0f, kCyan, true);

        Rectangle btTrack = {bulletTimeBox.x + 16.0f, bulletTimeBox.y + 23.0f, bulletTimeBox.width - 32.0f, 6.0f};
        Rectangle btFill = {
            bulletTimeBox.x + 16.0f,
            bulletTimeBox.y + 23.0f,
            (bulletTimeBox.width - 32.0f) * session.BulletTimeRatio(),
            6.0f
        };
        DrawRectangleRounded(btTrack, 0.5f, 4, colors::kPanel);
        DrawRectangleRounded(btFill, 0.5f, 4, kCyan);
    } else if (!session.IsFreePractice()) {
        Color subtitleColor = {168, 184, 194, 255};
        UiCentered(app, GetDrillConfig(session.Mode()).subtitle, 650.0f, 75.0f, 13.5f, subtitleColor, false);
    }

    // RIGHT TOP STRIP: Mode-specific tactical status badge (Survival / Gun Game / Night Ops)
    if (session.IsSurvival()) {
        Rectangle survivalPill = {1018.0f, 66.0f, 242.0f, 34.0f};
        UiPanel(survivalPill, 0.35f, Fade(colors::kInset, 0.86f), Fade(colors::kGold, 0.45f), 1.2f);

        std::snprintf(textBuffer, sizeof(textBuffer), "WAVE %d", session.SurvivalWave());
        UiBold(app, textBuffer, survivalPill.x + 14.0f, survivalPill.y + 8.0f, 17.5f, colors::kGold);
        UiText(app, "LIVES:", survivalPill.x + 98.0f, survivalPill.y + 9.5f, 14.5f, colors::kMuted);

        for (int lifeIndex = 0; lifeIndex < kSurvivalStartLives; ++lifeIndex) {
            bool isLifeRemaining = (lifeIndex < session.SurvivalLives());
            Vector2 lifeCenter = {survivalPill.x + 158.0f + lifeIndex * 28.0f, survivalPill.y + 17.0f};

            Color lifeFill = Fade(colors::kPanel, 0.85f);
            Color lifeRing = Fade(colors::kBorder, 0.35f);
            if (isLifeRemaining) {
                lifeFill = {236, 78, 72, 255};
                lifeRing = {255, 168, 160, 255};
            }
            DrawCircleV(lifeCenter, 8.0f, lifeFill);
            DrawRing(lifeCenter, 7.5f, 9.2f, 0.0f, 360.0f, 24, lifeRing);
        }
    } else if (session.IsGunGame()) {
        Rectangle gunGamePill = {988.0f, 66.0f, 272.0f, 34.0f};
        UiPanel(gunGamePill, 0.35f, Fade(colors::kInset, 0.86f), Fade(colors::kGold, 0.45f), 1.2f);

        std::snprintf(textBuffer, sizeof(textBuffer), "TIER %d/6", session.GunGameGunIndex() + 1);
        UiBold(app, textBuffer, gunGamePill.x + 14.0f, gunGamePill.y + 8.0f, 17.5f, colors::kGold);
        UiText(app, "NEXT:", gunGamePill.x + 100.0f, gunGamePill.y + 9.5f, 14.0f, colors::kMuted);

        for (int killIndex = 0; killIndex < kGunGameKillsPerTier; ++killIndex) {
            bool isKillDone = (killIndex < session.GunGameKillsInTier());
            Rectangle pipRect = {gunGamePill.x + 148.0f + killIndex * 27.0f, gunGamePill.y + 11.0f, 21.0f, 12.0f};

            Color pipFill = colors::kPanel;
            Color pipBorder = Fade(colors::kBorder, 0.35f);
            if (isKillDone) {
                pipFill = colors::kGreen;
                pipBorder = colors::kGold;
            }
            DrawRectangleRounded(pipRect, 0.35f, 4, pipFill);
            DrawRectangleRoundedLinesEx(pipRect, 0.35f, 4, 1.0f, pipBorder);
        }
    } else if (session.NightOps()) {
        Rectangle nightOpsPill = {1068.0f, 66.0f, 192.0f, 34.0f};
        Color nightOpsBg = {20, 28, 44, 255};
        UiPanel(nightOpsPill, 0.35f, Fade(nightOpsBg, 0.88f), Fade(colors::kGold, 0.55f), 1.2f);
        float pillCenterX = nightOpsPill.x + nightOpsPill.width * 0.5f;
        UiCentered(app, "NIGHT OPS  +15%", pillCenterX, nightOpsPill.y + 9.0f, 15.0f, colors::kGold, true);
    }

    // ------------------------------------------------------------------------
    // Step 7: Top HUD Bar (Time, Hits, Misses, Points, Accuracy, Weapon, Combo)
    // ------------------------------------------------------------------------
    DrawRectangle(0, 0, kScreenWidth, kTopBarHeight, colors::kInset);
    DrawLine(0, kTopBarHeight, kScreenWidth, kTopBarHeight, Fade(colors::kBorder, 0.35f));

    const int dividerPositions[5] = {196, 344, 488, 672, 858};
    Color dividerColor = {52, 60, 68, 255};
    for (int dividerIndex = 0; dividerIndex < 5; ++dividerIndex) {
        DrawLine(dividerPositions[dividerIndex], 10, dividerPositions[dividerIndex], 48, dividerColor);
    }

    // Time Left metric
    if (session.IsFreePractice()) {
        std::snprintf(textBuffer, sizeof(textBuffer), "FREE / %.0fs", session.Elapsed());
    } else {
        float roundedSeconds = std::ceil(session.TimeLeft() * 10.0f) / 10.0f;
        std::snprintf(textBuffer, sizeof(textBuffer), "%.1fs", roundedSeconds);
    }
    Color timerColor = colors::kGold;
    if (!session.IsFreePractice() && session.TimeLeft() <= 10.0f) {
        timerColor = colors::kOrange;
    }
    DrawHudMetric(app, "TIME LEFT", textBuffer, 22.0f, timerColor);

    // Hits and Misses metrics
    std::snprintf(textBuffer, sizeof(textBuffer), "%d", session.Hits());
    DrawHudMetric(app, "HITS", textBuffer, 218.0f, colors::kGreen);

    std::snprintf(textBuffer, sizeof(textBuffer), "%d", session.Misses());
    DrawHudMetric(app, "MISSES", textBuffer, 366.0f, colors::kOrange);

    // Points metric (smoothly animated display score)
    int displayScoreInt = static_cast<int>(std::lround(app.DisplayScore()));
    std::string formattedScore = FormatGroupedNumber(displayScoreInt);
    DrawHudMetric(app, "POINTS", formattedScore.c_str(), 510.0f, colors::kText);

    // Accuracy metric
    if (session.ShotsFired() == 0) {
        std::snprintf(textBuffer, sizeof(textBuffer), "--");
    } else {
        std::snprintf(textBuffer, sizeof(textBuffer), "%d%%", static_cast<int>(session.Accuracy()));
    }
    DrawHudMetric(app, "ACCURACY", textBuffer, 694.0f, colors::kText);

    // Active Weapon name + Active Reload "+20% BOOST" badge
    UiBold(app, gun.name, 876.0f, 6.0f, 19.5f, colors::kText);
    if (session.HasActiveReloadBuff()) {
        Rectangle boostTag = {1046.0f, 7.0f, 80.0f, 18.0f};
        Color boostCyan = {112, 232, 248, 255};
        DrawRectangleRounded(boostTag, 0.4f, 6, Fade(boostCyan, 0.22f));
        DrawRectangleRoundedLinesEx(boostTag, 0.4f, 6, 1.0f, boostCyan);
        float boostCenterX = boostTag.x + boostTag.width * 0.5f;
        UiCentered(app, "BOOST +20%", boostCenterX, boostTag.y + 2.5f, 12.5f, boostCyan, true);
    }

    // Magazine counter or Active Reload progress bar
    if (session.InfiniteAmmo()) {
        UiBold(app, "AMMO: INF", 876.0f, 30.0f, 15.0f, colors::kGold);
    } else if (session.IsReloading()) {
        bool isJammed = (session.ReloadState() == RELOAD_JAMMED);
        const char* reloadLabel = "ACTIVE RELOAD";
        Color reloadLabelColor = colors::kGold;
        Color reloadFillColor = colors::kGreen;
        if (isJammed) {
            reloadLabel = "JAMMED!";
            reloadLabelColor = {246, 82, 74, 255};
            reloadFillColor = {236, 78, 66, 255};
        }
        UiBold(app, reloadLabel, 876.0f, 30.0f, 14.5f, reloadLabelColor);

        Rectangle reloadBarRect = {992.0f, 34.0f, 134.0f, 9.0f};
        DrawRectangleRounded(reloadBarRect, 0.5f, 4, colors::kPanel);

        if (!isJammed) {
            Rectangle sweetSpotRect = {
                reloadBarRect.x + reloadBarRect.width * kActiveReloadMin,
                reloadBarRect.y,
                reloadBarRect.width * (kActiveReloadMax - kActiveReloadMin),
                reloadBarRect.height
            };
            DrawRectangleRec(sweetSpotRect, Fade(colors::kGold, 0.65f));
        }

        Rectangle reloadProgressRect = {
            reloadBarRect.x,
            reloadBarRect.y,
            reloadBarRect.width * session.ReloadProgress(),
            reloadBarRect.height
        };
        DrawRectangleRounded(reloadProgressRect, 0.5f, 4, reloadFillColor);

        Rectangle reloadNeedleRect = {
            reloadBarRect.x + reloadBarRect.width * session.ReloadProgress() - 1.5f,
            reloadBarRect.y - 2.0f,
            3.0f,
            reloadBarRect.height + 4.0f
        };
        DrawRectangleRec(reloadNeedleRect, WHITE);
    } else {
        std::snprintf(textBuffer, sizeof(textBuffer), "MAG %d / %d", session.AmmoInMag(), session.MagCapacity());
        Color ammoColor = colors::kGreen;
        if (session.AmmoInMag() <= 2) {
            ammoColor = colors::kOrange;
        }
        UiBold(app, textBuffer, 876.0f, 30.0f, 15.0f, ammoColor);
    }

    // Combo multiplier meter (appears once the player hits a 3+ streak)
    if (session.CurrentStreak() >= 3) {
        Color comboColor = colors::kGreen;
        if (session.CurrentStreak() >= 15) {
            comboColor = {255, 118, 72, 255};
        } else if (session.CurrentStreak() >= 10) {
            comboColor = colors::kGold;
        }

        std::snprintf(textBuffer, sizeof(textBuffer), "x%.2g  (%d)", session.ComboMultiplier(), session.CurrentStreak());
        UiBold(app, textBuffer, 1142.0f, 8.0f, 19.0f, comboColor);

        const char* tierLabel = ComboTierLabel(session.CurrentStreak());
        UiText(app, tierLabel, 1142.0f, 28.0f, 12.0f, colors::kMuted);

        Rectangle comboTrack = {1142.0f, 44.0f, 118.0f, 6.0f};
        Rectangle comboFill = {1142.0f, 44.0f, 118.0f * session.ComboTimerRatio(), 6.0f};
        DrawRectangleRounded(comboTrack, 0.5f, 4, colors::kPanel);
        DrawRectangleRounded(comboFill, 0.5f, 4, comboColor);
    }

    // ------------------------------------------------------------------------
    // Step 8: Live Coach Instructor Banner & Bottom Controls Footer
    // ------------------------------------------------------------------------
    std::string liveTip = app.Instructor().VisibleMessage();
    bool isInstructorSpeaking = !app.IsPaused() && app.Instructor().IsSpeaking();
    Rectangle liveCoachRect = {18.0f, 613.0f, 896.0f, 62.0f};
    UiInstructorBanner(app, liveCoachRect, "LIVE COACH", liveTip.c_str(), app.Instructor().Mood(), isInstructorSpeaking);

    const char* footerText = "LMB: Fire  |  R / RMB: Reload (Hit Gold Zone!)  |  Spare Blue NO-SHOOT  |  P / Esc: Pause";
    if (session.IsFreePractice()) {
        footerText = "LMB: Fire  |  R / RMB: Active Reload  |  1-6: Switch Gun  |  Enter: Finish  |  P/Esc: Pause";
    }
    UiFooter(app, footerText);

    // ------------------------------------------------------------------------
    // Step 9: Pause Overlay Modal (if the player pressed P or Esc)
    // ------------------------------------------------------------------------
    if (app.IsPaused()) {
        DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(BLACK, 0.65f));
        Rectangle pausePanel = {430.0f, 175.0f, 420.0f, 345.0f};
        UiPanel(pausePanel, 0.05f, colors::kPanel, colors::kGold, 2.0f);
        UiCentered(app, "SESSION PAUSED", 640.0f, 198.0f, 28.0f, colors::kGold, true);

        UiButton(app, "RESUME DRILL", App::PauseButtonRect(0), true, false, true);
        UiButton(app, "RESTART DRILL", App::PauseButtonRect(1), true, false, false);

        const char* sfxPauseLabel = "SOUND EFFECTS: OFF";
        if (app.Audio().IsSfxEnabled()) {
            sfxPauseLabel = "SOUND EFFECTS: ON";
        }
        UiButton(app, sfxPauseLabel, App::PauseButtonRect(2), true, false, false);
        UiButton(app, "ABORT TO MAIN MENU", App::PauseButtonRect(3), true, false, false);
    }
}

// ============================================================================
// SCREEN 6: DrawEndingScreen
// Draws the closing thank-you screen with a target bullseye emblem, developer
// credits, Return to Main Menu / Quit buttons, and a provisional disclaimer.
// ============================================================================
void DrawEndingScreen(const App& app) {
    DrawSlateBackground(app.Elapsed());

    // Concentric gold bullseye target emblem near the top center
    Vector2 emblemCenter = {640.0f, 147.0f};
    DrawRing(emblemCenter, 40.0f, 42.0f, 0.0f, 360.0f, 80, colors::kGold);
    DrawRing(emblemCenter, 20.0f, 21.0f, 0.0f, 360.0f, 64, Fade(colors::kGold, 0.6f));
    DrawCircle(640, 147, 4.0f, colors::kGold);

    // Thank-you message and developer credit
    UiCentered(app, "Thank You for Checking out my", 640.0f, 232.0f, 38.0f, colors::kGold, true);
    UiCentered(app, "Shooting Range Simulator Game", 640.0f, 278.0f, 46.0f, colors::kText, true);
    UiCentered(app, "Developed by Muhammad Aneeq Khan", 640.0f, 341.0f, 23.0f, colors::kMuted, false);

    // Action buttons
    UiButton(app, "RETURN TO MAIN MENU", App::EndingButtonRect(0), true, false, true);
    UiButton(app, "QUIT", App::EndingButtonRect(1), true, false, false);

    // Disclaimer and footer hint
    UiCentered(app, "All scores are provisional. This is not a certified evaluation.", 640.0f, 530.0f, 19.0f, colors::kMuted, false);
    UiFooter(app, "Enter: return to the main menu");
}

}  // namespace sr
