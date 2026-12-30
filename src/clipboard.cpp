// ============================================================================
// clipboard.cpp — Post-Drill Evaluation Clipboard Screen
// ============================================================================
// This file renders the animated end-of-session clipboard that slides onto
// the desk after a shooting drill finishes. Its timeline plays out like this:
//   - 0.0s .. 0.5s : Wooden clipboard slides up onto the desk with ease-out.
//   - 0.5s+        : Left paper sheet appears and replays each bullet hole
//                    in order (or red X marks for hostage hits).
//   - 2.0s+        : Right scorecard appears and types out the 6 stat rows
//                    one character at a time.
//   - 2.8s+        : Dashed shot-grouping circle and mean-impact arrow appear.
//   - 3.2s+        : Best-shot ring callout and Instructor Aneeq's note appear.
//   - 3.6s+        : PASSED / TRY AGAIN ink stamp slams down with screen shake.
//   - 4.0s+        : Bottom action tabs (Retry, Next Drill, Menu, Mute) fade in.
// ============================================================================

#include "ui.hpp"
#include "raymath.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace sr {

// ============================================================================
// Private Paper Geometry, Helpers, and Sheet Drawing Functions
// ============================================================================
namespace {

// Describes a tilted rectangular sheet of paper (or sticky note) on the board.
struct Paper {
    Vector2 center;
    float width;
    float height;
    float angle;
};

// Target paper layout constants (in local coordinates of the left sheet).
const float kSheetTopY = 102.0f;
const float kSheetHeight = 332.0f;
const float kSheetBullseyeY = kSheetTopY + (kSheetHeight * 0.649f);
const float kSheetShotRadius = kSheetHeight / 2.85f;

// 2x2 Rotation Matrix (Lectures 31-32: 2D Arrays & Matrix Algebra):
// Rotates a local offset vector around center by angle (in degrees).
Vector2 RotatedOffset(Vector2 center, Vector2 offset, float angle) {
    float rotMatrix[2][2] = {};
    float rotatedX = 0.0f;
    float rotatedY = 0.0f;

    BuildRotationMatrix2D(angle, rotMatrix);
    MultiplyMatrix2x2Vec(rotMatrix, offset.x, offset.y, rotatedX, rotatedY);
    return {center.x + rotatedX, center.y + rotatedY};
}

// Converts a point (localX, localY) measured from a paper's top-left corner
// into tilted screen coordinates.
Vector2 PaperPoint(Paper paper, float localX, float localY) {
    Vector2 offsetFromCenter = {
        localX - (paper.width * 0.5f),
        localY - (paper.height * 0.5f)
    };
    return RotatedOffset(paper.center, offsetFromCenter, paper.angle);
}

// Draws a tilted paper rectangle with a layered soft drop shadow underneath.
void PaperRect(Paper paper, Color fillColor) {
    // Draw 5 stacked translucent shadow rectangles to create a soft shadow edge.
    for (int layer = 5; layer >= 1; --layer) {
        float layerOffset = static_cast<float>(layer);
        Rectangle shadowRect = {
            paper.center.x + 3.0f + layerOffset,
            paper.center.y + 4.0f + layerOffset,
            paper.width + layerOffset,
            paper.height + layerOffset
        };
        Vector2 shadowOrigin = {
            (paper.width + layerOffset) * 0.5f,
            (paper.height + layerOffset) * 0.5f
        };
        DrawRectanglePro(shadowRect, shadowOrigin, paper.angle, Fade(BLACK, 0.055f));
    }

    // Draw the paper sheet itself on top of its shadow.
    Rectangle sheetRect = {paper.center.x, paper.center.y, paper.width, paper.height};
    Vector2 sheetOrigin = {paper.width * 0.5f, paper.height * 0.5f};
    DrawRectanglePro(sheetRect, sheetOrigin, paper.angle, fillColor);
}

// Draws a single line of rotated text aligned with a paper sheet's tilt angle.
void PaperText(const App& app,
               Paper paper,
               const char* text,
               float localX,
               float localY,
               float fontSize,
               Color color,
               bool bold) {
    const Font* font = &app.RegularFont();
    if (bold) {
        font = &app.BoldFont();
    }

    Vector2 screenPoint = PaperPoint(paper, localX, localY);
    Vector2 origin = {0.0f, 0.0f};
    DrawTextPro(*font, text, screenPoint, origin, paper.angle, fontSize, 0.5f, color);
}

// Draws word-wrapped rotated text onto a paper sheet, stopping after maxLines.
void PaperWrapped(const App& app,
                  Paper paper,
                  const char* text,
                  float localX,
                  float localY,
                  float maxWidth,
                  float fontSize,
                  float lineHeight,
                  Color color,
                  int maxLines) {
    std::string currentLine;
    const char* cursor = text;
    int linesDrawn = 0;

    while (*cursor != '\0' && linesDrawn < maxLines) {
        // Skip spaces and tabs before the next word.
        while (*cursor == ' ' || *cursor == '\t') {
            ++cursor;
        }
        if (*cursor == '\0') {
            break;
        }

        // Scan forward to extract the next word.
        const char* wordStart = cursor;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t') {
            ++cursor;
        }
        std::size_t wordLength = static_cast<std::size_t>(cursor - wordStart);
        std::string word(wordStart, wordLength);

        // Build what the current line would become if we append this word.
        std::string candidateLine;
        if (currentLine.empty()) {
            candidateLine = word;
        } else {
            candidateLine = currentLine + " " + word;
        }

        // Wrap to the next line if the candidate line exceeds maxWidth.
        bool overflowsWidth = false;
        if (!currentLine.empty()) {
            float candidateWidth = MeasureTextEx(app.RegularFont(), candidateLine.c_str(), fontSize, 0.5f).x;
            if (candidateWidth > maxWidth) {
                overflowsWidth = true;
            }
        }

        if (overflowsWidth) {
            float lineY = localY + (static_cast<float>(linesDrawn) * lineHeight);
            PaperText(app, paper, currentLine.c_str(), localX, lineY, fontSize, color, false);
            ++linesDrawn;
            currentLine = word;
        } else {
            currentLine = candidateLine;
        }
    }

    // Draw the final line if there is remaining text and room left.
    if (!currentLine.empty() && linesDrawn < maxLines) {
        float lineY = localY + (static_cast<float>(linesDrawn) * lineHeight);
        PaperText(app, paper, currentLine.c_str(), localX, lineY, fontSize, color, false);
    }
}

// Draws the dark wooden desk backdrop, subtle wavy wood grain, the wooden
// clipboard backing at vertical position boardY, and the top metal spring clip.
void DrawDeskAndBoard(float boardY) {
    // Desk surface vertical gradient (oversized by 24px so camera shake never reveals edges).
    Color deskTopColor = {58, 39, 30, 255};
    Color deskBottomColor = {29, 22, 20, 255};
    DrawRectangleGradientV(-24, -24, kScreenWidth + 48, kScreenHeight + 48, deskTopColor, deskBottomColor);

    // Subtle wavy horizontal wood-grain lines across the desk.
    Color woodGrainColor = {86, 60, 44, 37};
    for (int grainY = -13; grainY < kScreenHeight + 24; grainY += 17) {
        Vector2 previousPoint = {-24.0f, static_cast<float>(grainY)};
        for (int grainX = 0; grainX <= kScreenWidth + 32; grainX += 32) {
            float gxFloat = static_cast<float>(grainX);
            float gyFloat = static_cast<float>(grainY);
            float waveY = std::sin((gxFloat * 0.009f) + (gyFloat * 0.15f)) * 2.4f;
            Vector2 nextPoint = {gxFloat, gyFloat + waveY};
            DrawLineEx(previousPoint, nextPoint, 1.0f, woodGrainColor);
            previousPoint = nextPoint;
        }
    }

    // Clipboard drop shadow, dark outer bevel, and lighter inner wooden face.
    Rectangle boardShadow = {150.0f, boardY + 13.0f, 1000.0f, 614.0f};
    Rectangle boardFrame = {140.0f, boardY, 1000.0f, 614.0f};
    Rectangle boardSurface = {145.0f, boardY + 5.0f, 990.0f, 604.0f};
    DrawRectangleRounded(boardShadow, 0.035f, 10, Fade(BLACK, 0.35f));
    DrawRectangleRounded(boardFrame, 0.035f, 10, Color{77, 51, 35, 255});
    DrawRectangleRounded(boardSurface, 0.035f, 10, Color{108, 76, 48, 255});

    // Horizontal board grain streaks across the clipboard wood.
    Color boardGrainColor = {137, 99, 60, 55};
    for (int lineIndex = 0; lineIndex < 35; ++lineIndex) {
        float lineOffset = static_cast<float>(lineIndex) * 16.5f;
        Vector2 lineStart = {154.0f, boardY + 19.0f + lineOffset};
        Vector2 lineEnd = {1127.0f, boardY + 20.7f + lineOffset};
        DrawLineEx(lineStart, lineEnd, 1.0f, boardGrainColor);
    }

    // Top-center metal clipboard clamp (shadow, metallic plate, highlight, and wire loop).
    Rectangle clipShadow = {582.0f, boardY - 10.0f, 116.0f, 35.0f};
    Rectangle clipBody = {584.0f, boardY - 13.0f, 112.0f, 32.0f};
    Rectangle clipTopArch = {611.0f, boardY - 19.0f, 58.0f, 18.0f};
    Rectangle clipArchCutout = {617.0f, boardY - 15.0f, 46.0f, 8.0f};

    DrawRectangleRounded(clipShadow, 0.2f, 8, Color{39, 39, 36, 255});
    DrawRectangleRounded(clipBody, 0.2f, 8, Color{148, 150, 143, 255});
    DrawRectangle(592, static_cast<int>(boardY) - 9, 96, 6, Color{193, 196, 185, 255});
    DrawRectangleRounded(clipTopArch, 0.45f, 8, Color{101, 106, 103, 255});
    DrawRectangleRounded(clipArchCutout, 0.5f, 8, Color{43, 38, 31, 255});
}

// Maps a recorded shot's normalized offset onto the left target sheet's local coordinates.
Vector2 ShotOnPaper(const ShotRecord& shot) {
    float referenceRadius = 1.0f;
    if (shot.referenceRadius > 0.0f) {
        referenceRadius = shot.referenceRadius;
    }

    float normalizedX = shot.relX / referenceRadius;
    float normalizedY = shot.relY / referenceRadius;

    float paperX = ClampFloat(210.0f + (normalizedX * kSheetShotRadius), 24.0f, 396.0f);
    float paperY = ClampFloat(kSheetBullseyeY + (normalizedY * kSheetShotRadius), 98.0f, 438.0f);
    return {paperX, paperY};
}

// Computes how many bullet holes have popped onto the target sheet so far, and
// outputs the time gap (interval) between consecutive hole animations.
int VisibleHoles(const App& app, float& interval) {
    int shotCount = app.CurrentSession().ShotCount();
    float replayElapsed = app.ClipboardElapsed() - 0.5f;
    interval = 0.06f;

    if (shotCount == 0 || replayElapsed <= 0.0f) {
        return 0;
    }

    // Cap the total hole replay duration at 2.7 seconds so high-shot runs stay snappy.
    float totalDuration = static_cast<float>(shotCount) * 0.06f;
    if (totalDuration > 2.7f) {
        totalDuration = 2.7f;
    }

    interval = totalDuration / static_cast<float>(shotCount);
    if (replayElapsed >= totalDuration) {
        return shotCount;
    }

    float progressRatio = replayElapsed / totalDuration;
    return static_cast<int>(static_cast<float>(shotCount) * progressRatio);
}

// Draws the left sheet on the clipboard: target silhouette, animated bullet
// holes, dashed grouping circle, mean-impact arrow, best shot callout, and seal.
void DrawTargetSheet(const App& app, Paper paper) {
    const ShotRecord* shots = app.CurrentSession().Shots();
    int shotCount = app.CurrentSession().ShotCount();
    float holeInterval = 0.06f;
    int visibleShotCount = VisibleHoles(app, holeInterval);
    char textBuffer[96] = {};

    // Sheet background and header titles.
    PaperRect(paper, colors::kPaper);
    PaperText(app, paper, "QUALIFICATION TARGET", 26.0f, 22.0f, 24.0f, colors::kInk, true);
    PaperText(app, paper, "FIVE-RING SERIES / NORMALIZED SHOT REPLAY", 26.0f, 53.0f, 13.0f, Color{110, 105, 91, 255}, false);

    Vector2 dividerLeft = PaperPoint(paper, 26.0f, 76.0f);
    Vector2 dividerRight = PaperPoint(paper, 394.0f, 76.0f);
    DrawLineEx(dividerLeft, dividerRight, 1.0f, Color{185, 176, 154, 255});

    std::snprintf(textBuffer, sizeof(textBuffer), "IMPACTS  %d / %d", visibleShotCount, app.CurrentSession().ShotsFired());
    PaperText(app, paper, textBuffer, 26.0f, 83.0f, 13.0f, Color{110, 105, 91, 255}, false);

    // Draw the paper silhouette target graphic centered on the sheet.
    if (app.HasTexture(TEX_TARGET)) {
        const Texture2D& targetTexture = app.GetTexture(TEX_TARGET);
        float textureHeight = 1.0f;
        if (targetTexture.height > 1) {
            textureHeight = static_cast<float>(targetTexture.height);
        }

        float scaledWidth = kSheetHeight * (static_cast<float>(targetTexture.width) / textureHeight);
        Vector2 targetCenter = PaperPoint(paper, 210.0f, kSheetTopY + (kSheetHeight * 0.5f));

        Rectangle sourceRect = {0.0f, 0.0f, static_cast<float>(targetTexture.width), static_cast<float>(targetTexture.height)};
        Rectangle destRect = {targetCenter.x, targetCenter.y, scaledWidth, kSheetHeight};
        Vector2 origin = {scaledWidth * 0.5f, kSheetHeight * 0.5f};
        DrawTexturePro(targetTexture, sourceRect, destRect, origin, paper.angle, WHITE);
    }

    // Draw each replayed shot hole with a quick pop-in scale animation.
    for (int shotIndex = 0; shotIndex < visibleShotCount; ++shotIndex) {
        Vector2 localPosition = ShotOnPaper(shots[shotIndex]);
        Vector2 screenPoint = PaperPoint(paper, localPosition.x, localPosition.y);

        float holeAge = app.ClipboardElapsed() - 0.5f - (static_cast<float>(shotIndex + 1) * holeInterval);
        float popProgress = ClampFloat(holeAge / 0.09f, 0.0f, 1.0f);
        float holeScale = 0.65f + (0.35f * popProgress);

        if (shots[shotIndex].isHostageHit) {
            // Hostage hits are marked with a red pencil X.
            float markHalfSize = 5.0f * holeScale;
            Vector2 topLeft = {screenPoint.x - markHalfSize, screenPoint.y - markHalfSize};
            Vector2 bottomRight = {screenPoint.x + markHalfSize, screenPoint.y + markHalfSize};
            Vector2 topRight = {screenPoint.x + markHalfSize, screenPoint.y - markHalfSize};
            Vector2 bottomLeft = {screenPoint.x - markHalfSize, screenPoint.y + markHalfSize};
            DrawLineEx(topLeft, bottomRight, 2.2f, colors::kPencil);
            DrawLineEx(topRight, bottomLeft, 2.2f, colors::kPencil);
        } else {
            // Normal hits show a light torn-paper ring around a dark bullet hole.
            DrawCircleV(screenPoint, 5.2f * holeScale, Color{220, 212, 188, 255});
            DrawCircleV(screenPoint, 3.6f * holeScale, Color{24, 24, 22, 255});
        }
    }

    // At 2.8 seconds, draw the average impact arrow and dashed shot-grouping circle.
    if (app.ClipboardElapsed() >= 2.8f && visibleShotCount > 0) {
        // Step 1: Compute the mean (average) impact location across visible shots.
        Vector2 meanPoint = {0.0f, 0.0f};
        float shotCountFloat = static_cast<float>(visibleShotCount);
        for (int shotIndex = 0; shotIndex < visibleShotCount; ++shotIndex) {
            Vector2 shotPos = ShotOnPaper(shots[shotIndex]);
            meanPoint.x += shotPos.x / shotCountFloat;
            meanPoint.y += shotPos.y / shotCountFloat;
        }

        // Step 2: Compute the root-mean-square spread distance from the mean point.
        double sumSquaredDistance = 0.0;
        for (int shotIndex = 0; shotIndex < visibleShotCount; ++shotIndex) {
            Vector2 shotPos = ShotOnPaper(shots[shotIndex]);
            double deltaX = static_cast<double>(shotPos.x - meanPoint.x);
            double deltaY = static_cast<double>(shotPos.y - meanPoint.y);
            sumSquaredDistance += (deltaX * deltaX) + (deltaY * deltaY);
        }
        float rawGroupRadius = static_cast<float>(std::sqrt(sumSquaredDistance / static_cast<double>(visibleShotCount))) * 2.0f;
        float groupRadius = ClampFloat(rawGroupRadius, 12.0f, 180.0f);

        // Step 3: Clamp the circle radius so it stays neatly inside the paper margins.
        float marginLeft = meanPoint.x - 14.0f;
        float marginRight = paper.width - 14.0f - meanPoint.x;
        float maxRadiusX = marginRight;
        if (marginLeft < marginRight) {
            maxRadiusX = marginLeft;
        }

        float marginTop = meanPoint.y - 83.0f;
        float marginBottom = 447.0f - meanPoint.y;
        float maxRadiusY = marginBottom;
        if (marginTop < marginBottom) {
            maxRadiusY = marginTop;
        }

        float maxAllowedRadius = maxRadiusY;
        if (maxRadiusX < maxRadiusY) {
            maxAllowedRadius = maxRadiusX;
        }
        groupRadius = ClampFloat(groupRadius, 8.0f, maxAllowedRadius);

        // Step 4: Draw the teal dashed grouping circle, bullseye-to-mean arrow, and legend.
        Vector2 meanScreen = PaperPoint(paper, meanPoint.x, meanPoint.y);
        Vector2 bullseyeScreen = PaperPoint(paper, 210.0f, kSheetBullseyeY);
        UiDashedCircle(meanScreen, groupRadius, 1.4f, Color{102, 184, 158, 240});
        UiArrow(bullseyeScreen, meanScreen, 1.8f, Color{102, 184, 158, 255});
        PaperText(app, paper, "DASHED GROUP / MEAN IMPACT", 26.0f, 450.0f, 13.0f, Color{73, 99, 91, 255}, false);
    }

    // At 3.2 seconds, circle the single best shot and print its details below.
    if (app.ClipboardElapsed() >= 3.2f) {
        int bestIndex = app.CurrentSession().BestShotIndex();
        if (bestIndex < 0 || bestIndex >= shotCount) {
            PaperText(app, paper, "BEST SHOT / --", 26.0f, 480.0f, 20.0f, Color{117, 111, 96, 255}, true);
            PaperText(app, paper, "No scored hits in this session.", 26.0f, 507.0f, 16.0f, colors::kInk, false);
        } else {
            const ShotRecord& bestShot = shots[bestIndex];
            Vector2 bestLocal = ShotOnPaper(bestShot);
            Vector2 bestScreen = PaperPoint(paper, bestLocal.x, bestLocal.y);

            // Red pencil ring around the best shot and pointer arrow from the label.
            DrawRing(bestScreen, 11.4f, 12.6f, 0.0f, 360.0f, 64, colors::kPencil);
            Vector2 arrowStart = PaperPoint(paper, 250.0f, 476.0f);
            Vector2 arrowEnd = {bestScreen.x + 10.0f, bestScreen.y + 9.0f};
            UiArrow(arrowStart, arrowEnd, 1.1f, Fade(colors::kPencil, 0.8f));

            PaperText(app, paper, "BEST SHOT", 26.0f, 480.0f, 20.0f, colors::kPencil, true);

            const char* bonusSuffix = "";
            if (bestShot.isBonus) {
                bonusSuffix = " x3";
            }

            if (bestShot.isHeadshot) {
                std::snprintf(textBuffer, sizeof(textBuffer), "+%d pts / HEADSHOT%s / %.2f s",
                              bestShot.points, bonusSuffix, bestShot.reactionTime);
            } else {
                std::snprintf(textBuffer, sizeof(textBuffer), "+%d pts / ring %d%s / %.2f s",
                              bestShot.points, bestShot.ringScore, bonusSuffix, bestShot.reactionTime);
            }
            PaperText(app, paper, textBuffer, 26.0f, 507.0f, 17.0f, colors::kInk, false);
        }
    }

    // Draw the club seal emblem in the bottom-right corner of the target sheet.
    if (app.HasTexture(TEX_CLUB_LOGO)) {
        const Texture2D& logoTexture = app.GetTexture(TEX_CLUB_LOGO);
        Vector2 sealCenter = PaperPoint(paper, 356.0f, 502.0f);
        Vector2 sealShadow = {sealCenter.x + 1.5f, sealCenter.y + 2.5f};
        DrawCircleV(sealShadow, 47.0f, Fade(BLACK, 0.16f));

        Rectangle sourceRect = {0.0f, 0.0f, static_cast<float>(logoTexture.width), static_cast<float>(logoTexture.height)};
        Rectangle destRect = {sealCenter.x, sealCenter.y, 94.0f, 94.0f};
        Vector2 origin = {47.0f, 47.0f};
        DrawTexturePro(logoTexture, sourceRect, destRect, origin, paper.angle, WHITE);
    }

    PaperText(app, paper, "PROTOTYPE / NOT A CERTIFIED EVALUATION", 26.0f, 541.0f, 12.0f, Color{125, 118, 100, 255}, false);
}

// Maps a rank title string to its corresponding rank badge texture ID.
TextureId RankBadgeTexture(const char* rank) {
    if (std::strcmp(rank, "Expert") == 0) {
        return TEX_RANK_EXPERT;
    }
    if (std::strcmp(rank, "Sharpshooter") == 0) {
        return TEX_RANK_SHARPSHOOTER;
    }
    if (std::strcmp(rank, "Marksman") == 0) {
        return TEX_RANK_MARKSMAN;
    }
    return TEX_RANK_RECRUIT;
}

// Draws the right sheet on the clipboard: trainee header, rank badge,
// typewriter-animated stats, instructor debrief note, last-5-runs sticky note
// chart, animated PASSED/TRY AGAIN stamp, and pass-score standard.
void DrawScorecard(const App& app, Paper paper) {
    const Session& session = app.CurrentSession();
    std::string traineeName = "Guest";
    if (HasPlayerName(app.PlayerName())) {
        traineeName = app.PlayerName();
    }
    char textBuffer[128] = {};

    // Sheet background and titles.
    PaperRect(paper, colors::kPaper);
    PaperText(app, paper, "INSTRUCTOR ANEEQ'S", 26.0f, 23.0f, 17.0f, colors::kInk, true);
    PaperText(app, paper, "CLIPBOARD", 25.0f, 44.0f, 33.0f, colors::kInk, true);

    std::snprintf(textBuffer, sizeof(textBuffer), "TRAINEE: %s", traineeName.c_str());
    PaperText(app, paper, textBuffer, 26.0f, 93.0f, 18.0f, colors::kInk, true);

    // Format the weapon and drill mode subtitle line.
    if (session.IsGunGame()) {
        if (session.GunGameMasteries() > 0) {
            std::snprintf(textBuffer, sizeof(textBuffer), "ARSENAL MASTER x%d / %s",
                          session.GunGameMasteries(), GetDrillConfig(session.Mode()).label);
        } else {
            std::snprintf(textBuffer, sizeof(textBuffer), "TIER %d/6 (%s) / GUN GAME",
                          session.GunGameGunIndex() + 1, app.SelectedGun().name);
        }
    } else if (session.IsSurvival()) {
        std::snprintf(textBuffer, sizeof(textBuffer), "%s / SURVIVAL (WAVE %d)",
                      app.SelectedGun().name, session.SurvivalWave());
    } else {
        std::snprintf(textBuffer, sizeof(textBuffer), "%s / %s",
                      app.SelectedGun().name, GetDrillConfig(session.Mode()).label);
    }
    PaperText(app, paper, textBuffer, 26.0f, 119.0f, 14.5f, Color{117, 110, 93, 255}, false);

    // Draw the earned rank badge in the top-right corner of the scorecard.
    const char* rankTitle = DetermineRank(session.TotalPoints(), session.PassScore());
    TextureId rankTexId = RankBadgeTexture(rankTitle);

    if (app.HasTexture(rankTexId)) {
        const Texture2D& badgeTexture = app.GetTexture(rankTexId);
        Vector2 badgeCenter = PaperPoint(paper, 368.0f, 70.0f);
        const float badgeSize = 118.0f;
        Rectangle sourceRect = {0.0f, 0.0f, static_cast<float>(badgeTexture.width), static_cast<float>(badgeTexture.height)};
        Rectangle shadowDest = {badgeCenter.x + 2.0f, badgeCenter.y + 3.0f, badgeSize, badgeSize};
        Rectangle badgeDest = {badgeCenter.x, badgeCenter.y, badgeSize, badgeSize};
        Vector2 origin = {badgeSize * 0.5f, badgeSize * 0.5f};

        DrawTexturePro(badgeTexture, sourceRect, shadowDest, origin, paper.angle, Fade(BLACK, 0.22f));
        DrawTexturePro(badgeTexture, sourceRect, badgeDest, origin, paper.angle, WHITE);
    } else {
        // Fallback rectangular rank patch if the PNG badge texture is missing.
        Vector2 patchCenter = PaperPoint(paper, 371.0f, 63.0f);
        Rectangle patchRect = {patchCenter.x, patchCenter.y, 91.0f, 90.0f};
        Vector2 patchOrigin = {45.5f, 45.0f};
        DrawRectanglePro(patchRect, patchOrigin, paper.angle, Color{64, 88, 103, 255});
        PaperText(app, paper, "RANK", 358.0f, 30.0f, 12.0f, colors::kPaper, true);

        float rankTextWidth = MeasureTextEx(app.BoldFont(), rankTitle, 14.0f, 0.5f).x;
        PaperText(app, paper, rankTitle, 371.0f - (rankTextWidth * 0.5f), 76.0f, 14.0f, colors::kPaper, true);
    }

    // Build the 6 fixed-width summary lines shown in the middle of the scorecard.
    std::string statLines[6];

    std::snprintf(textBuffer, sizeof(textBuffer), "Shots fired ........ %10s",
                  FormatGroupedNumber(session.ShotsFired()).c_str());
    statLines[0] = textBuffer;

    std::snprintf(textBuffer, sizeof(textBuffer), "Hits / Bullseyes ... %6d /%2d",
                  session.Hits(), session.Bullseyes());
    statLines[1] = textBuffer;

    std::string accuracyText = "--";
    if (session.ShotsFired() > 0) {
        accuracyText = std::to_string(static_cast<int>(session.Accuracy())) + "%";
    }
    std::snprintf(textBuffer, sizeof(textBuffer), "Accuracy ........... %10s", accuracyText.c_str());
    statLines[2] = textBuffer;

    std::snprintf(textBuffer, sizeof(textBuffer), "Best streak ........ %10d", session.BestStreak());
    statLines[3] = textBuffer;

    if (session.FastestHit() < 0.0f) {
        std::snprintf(textBuffer, sizeof(textBuffer), "Fastest hit ........ %10s", "--");
    } else {
        std::snprintf(textBuffer, sizeof(textBuffer), "Fastest hit ........ %8.2f s", session.FastestHit());
    }
    statLines[4] = textBuffer;

    std::snprintf(textBuffer, sizeof(textBuffer), "Score .............. %10s",
                  FormatGroupedNumber(session.TotalPoints()).c_str());
    statLines[5] = textBuffer;

    // Reveal characters progressively from 2.0s to 3.2s like a monospace typewriter.
    int totalCharacters = 0;
    for (int rowIndex = 0; rowIndex < 6; ++rowIndex) {
        totalCharacters += static_cast<int>(statLines[rowIndex].size());
    }

    float typingProgress = ClampFloat((app.ClipboardElapsed() - 2.0f) / 1.2f, 0.0f, 1.0f);
    int remainingCharacters = static_cast<int>(static_cast<float>(totalCharacters) * typingProgress);

    for (int rowIndex = 0; rowIndex < 6; ++rowIndex) {
        int rowLength = static_cast<int>(statLines[rowIndex].size());
        int charsToDraw = ClampInt(remainingCharacters, 0, rowLength);

        for (int colIndex = 0; colIndex < charsToDraw; ++colIndex) {
            char singleChar[2] = {statLines[rowIndex][static_cast<std::size_t>(colIndex)], '\0'};
            float charWidth = MeasureTextEx(app.RegularFont(), singleChar, 19.0f, 0.0f).x;
            float charLocalX = 26.0f + (static_cast<float>(colIndex) * 11.3f) + ((11.3f - charWidth) * 0.5f);
            float charLocalY = 146.0f + (static_cast<float>(rowIndex) * 26.5f);
            Vector2 charScreen = PaperPoint(paper, charLocalX, charLocalY);
            Vector2 origin = {0.0f, 0.0f};
            DrawTextPro(app.RegularFont(), singleChar, charScreen, origin, paper.angle, 19.0f, 0.0f, colors::kInk);
        }

        remainingCharacters -= rowLength;
    }

    // At 3.2 seconds, draw Instructor Aneeq's personalized debrief note.
    if (app.ClipboardElapsed() >= 3.2f) {
        Vector2 noteLineLeft = PaperPoint(paper, 26.0f, 308.0f);
        Vector2 noteLineRight = PaperPoint(paper, 412.0f, 308.0f);
        DrawLineEx(noteLineLeft, noteLineRight, 1.0f, Color{185, 176, 154, 255});

        PaperText(app, paper, "INSTRUCTOR ANEEQ'S NOTE:", 26.0f, 314.0f, 13.0f, colors::kPencil, true);
        std::string debriefNote = InstructorCoach::DebriefNote(session, traineeName);
        PaperWrapped(app, paper, debriefNote.c_str(), 26.0f, 331.0f, 386.0f, 14.5f, 16.5f, colors::kInk, 2);
    }

    // Draw the yellow tilted sticky note showing the player's last 5 run scores.
    Paper stickyNote = {PaperPoint(paper, 129.0f, 448.0f), 206.0f, 150.0f, -3.0f};
    PaperRect(stickyNote, Color{232, 215, 149, 255});
    PaperText(app, stickyNote, "LAST 5 RUNS", 14.0f, 11.0f, 16.0f, colors::kInk, true);

    if (app.History().IsNewBest()) {
        Vector2 badgeCenter = PaperPoint(stickyNote, 149.0f, 39.0f);
        Rectangle badgeBox = {badgeCenter.x, badgeCenter.y, 83.0f, 19.0f};
        Vector2 boxOrigin = {41.5f, 9.5f};
        Vector2 textOrigin = {31.0f, 7.0f};
        DrawRectanglePro(badgeBox, boxOrigin, -7.0f, Fade(colors::kPencil, 0.14f));
        DrawTextPro(app.BoldFont(), "NEW BEST", badgeCenter, textOrigin, -7.0f, 13.0f, 0.5f, colors::kPencil);
    }

    // Find the highest score so we can scale the sparkline vertically.
    const RunHistory& history = app.History();
    const int* historyScores = history.Scores();
    float maxChartScore = static_cast<float>(session.PassScore());
    for (int runIndex = 0; runIndex < history.Count(); ++runIndex) {
        float runScore = static_cast<float>(historyScores[runIndex]);
        if (runScore > maxChartScore) {
            maxChartScore = runScore;
        }
    }
    maxChartScore *= 1.13f;

    // Convert each recent run score into a plotted point on the sticky note.
    Vector2 chartPoints[kHistoryLength] = {};
    for (int runIndex = 0; runIndex < history.Count(); ++runIndex) {
        float pointX = 103.0f;
        if (history.Count() > 1) {
            pointX = 20.0f + (static_cast<float>(runIndex) * 166.0f / static_cast<float>(history.Count() - 1));
        }

        float normalizedHeight = static_cast<float>(historyScores[runIndex]) / maxChartScore;
        float pointY = 117.0f - (normalizedHeight * 56.0f);
        chartPoints[runIndex] = PaperPoint(stickyNote, pointX, pointY);

        std::string scoreLabel = std::to_string(historyScores[runIndex]);
        PaperText(app, stickyNote, scoreLabel.c_str(), pointX - 10.0f, pointY - 15.0f, 11.0f, colors::kInk, false);
    }

    // Connect the points with a teal line strip and dot markers.
    Color chartLineColor = {58, 91, 93, 255};
    if (history.Count() > 1) {
        DrawLineStrip(chartPoints, history.Count(), chartLineColor);
    }
    for (int runIndex = 0; runIndex < history.Count(); ++runIndex) {
        DrawCircleV(chartPoints[runIndex], 3.0f, chartLineColor);
    }

    // At 3.6 seconds, slam the PASSED or TRY AGAIN ink stamp onto the scorecard.
    if (app.ClipboardElapsed() >= 3.6f) {
        TextureId stampTextureId = TEX_STAMP_TRY_AGAIN;
        if (session.IsPassed()) {
            stampTextureId = TEX_STAMP_PASSED;
        }

        float stampProgress = ClampFloat((app.ClipboardElapsed() - 3.6f) / 0.16f, 0.0f, 1.0f);
        float stampSize = 148.0f * (1.0f + ((1.0f - stampProgress) * 0.75f));

        if (app.HasTexture(stampTextureId)) {
            const Texture2D& stampTexture = app.GetTexture(stampTextureId);
            Vector2 stampCenter = PaperPoint(paper, 334.0f, 434.0f);
            float stampAlpha = 0.90f * ClampFloat((stampProgress * 2.5f) + 0.35f, 0.0f, 1.0f);

            Rectangle sourceRect = {0.0f, 0.0f, static_cast<float>(stampTexture.width), static_cast<float>(stampTexture.height)};
            Rectangle destRect = {stampCenter.x, stampCenter.y, stampSize, stampSize};
            Vector2 origin = {stampSize * 0.5f, stampSize * 0.5f};
            DrawTexturePro(stampTexture, sourceRect, destRect, origin, paper.angle - 4.0f, Fade(WHITE, stampAlpha));
        }
    }

    // Print the passing score threshold at the bottom-right of the scorecard.
    PaperText(app, paper, "PASS STANDARD", 263.0f, 511.0f, 13.0f, Color{112, 106, 90, 255}, true);
    std::string passStandardText = FormatGroupedNumber(session.PassScore()) + " POINTS";
    PaperText(app, paper, passStandardText.c_str(), 267.0f, 529.0f, 16.0f, colors::kInk, true);
}

// Draws a flat badge texture spinning in pseudo-3D like a thick metallic gold
// coin by scaling its width by |cos(angle)| and layering gold rim ellipses.
void DrawSpinningMedallion(const Texture2D& texture, Vector2 center, float size, float angleRad) {
    float halfSize = size * 0.5f;
    float cosAngle = std::cos(angleRad);
    float sinAngle = std::sin(angleRad);
    float widthScale = std::fabs(cosAngle);

    float drawWidth = size * widthScale;
    float radiusX = halfSize * widthScale;

    // Shift the front face slightly left/right depending on which side faces the viewer.
    float faceDirection = -2.6f;
    if (cosAngle >= 0.0f) {
        faceDirection = 2.6f;
    }
    float faceOffset = faceDirection * sinAngle;

    // Draw the dark drop shadow beneath the spinning coin.
    float shadowRadiusX = 4.0f;
    if (radiusX + 3.0f > 4.0f) {
        shadowRadiusX = radiusX + 3.0f;
    }
    int shadowCenterX = static_cast<int>(std::lround(center.x + 3.0f));
    int shadowCenterY = static_cast<int>(std::lround(center.y + 5.0f));
    DrawEllipse(shadowCenterX, shadowCenterY, shadowRadiusX, halfSize, Fade(BLACK, 0.42f));

    // Stack 7 thin metallic ellipses from back edge to front edge for 3D coin thickness.
    for (int sliceIndex = 0; sliceIndex <= 6; ++sliceIndex) {
        float sliceRatio = static_cast<float>(sliceIndex) / 6.0f;
        float offsetX = Lerp(-faceOffset, faceOffset, sliceRatio);

        float rimRadiusX = 2.2f;
        if (radiusX + 1.6f > 2.2f) {
            rimRadiusX = radiusX + 1.6f;
        }

        Color rimColor = Color{176, 136, 42, 255};
        if (sliceIndex == 6) {
            rimColor = Fade(colors::kGold, 0.72f);
        }

        int sliceCenterX = static_cast<int>(std::lround(center.x + offsetX));
        int sliceCenterY = static_cast<int>(std::lround(center.y));
        DrawEllipse(sliceCenterX, sliceCenterY, rimRadiusX, halfSize + 1.4f, rimColor);
    }

    // Draw the coin's textured emblem face when it is not turned completely edge-on.
    if (drawWidth >= 1.0f) {
        unsigned char brightness = static_cast<unsigned char>(185.0f + (70.0f * widthScale));
        Color tintColor = {brightness, brightness, brightness, 255};

        Rectangle sourceRect = {0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
        Rectangle destRect = {center.x + faceOffset, center.y, drawWidth, size};
        Vector2 origin = {drawWidth * 0.5f, halfSize};
        DrawTexturePro(texture, sourceRect, destRect, origin, 0.0f, tintColor);
    }
}

}  // namespace

// ============================================================================
// Public Clipboard Screen Entry Point
// ============================================================================

// Draws the entire post-drill evaluation clipboard screen, including the
// sliding desk/clipboard camera, both evaluation sheets, title banner,
// spinning medallions, music caption, and bottom action tabs.
void DrawEndClipboard(const App& app) {
    float elapsed = app.ClipboardElapsed();

    // Slide the wooden clipboard smoothly from below the screen to y = 58.
    float slideProgress = UiEaseOutBack(elapsed / 0.5f);
    float boardY = Lerp(static_cast<float>(kScreenHeight) + 50.0f, 58.0f, slideProgress);

    // Apply a short impact shake right when the PASSED / TRY AGAIN stamp lands at 3.6s.
    Vector2 shakeOffset = {0.0f, 0.0f};
    if (elapsed >= 3.6f && elapsed <= 3.85f) {
        float shakeDecay = 1.0f - ClampFloat((elapsed - 3.6f) / 0.25f, 0.0f, 1.0f);
        float shakeStrength = 6.0f * shakeDecay;
        shakeOffset.x = std::sin(elapsed * 179.0f) * shakeStrength;
        shakeOffset.y = std::cos(elapsed * 211.0f) * shakeStrength;
    }

    // Temporarily switch to the shaken camera to draw the desk, board, and paper sheets.
    EndMode2D();
    BeginMode2D(app.MakeCamera(shakeOffset));
    DrawDeskAndBoard(boardY);

    if (elapsed >= 0.5f) {
        Paper targetSheet = {{390.0f, boardY + 302.0f}, 420.0f, 560.0f, -2.0f};
        DrawTargetSheet(app, targetSheet);
    }
    if (elapsed >= 2.0f) {
        Paper scorecardSheet = {{860.0f, boardY + 302.0f}, 440.0f, 560.0f, 1.0f};
        DrawScorecard(app, scorecardSheet);
    }

    // Restore the unshaken camera for HUD overlays (title, medallions, tabs).
    EndMode2D();
    BeginMode2D(app.MakeCamera());

    // Draw the dark floating title pill at the top center of the screen.
    const char* titleText = "Instructor Aneeq's Evaluation Clipboard";
    float titleWidth = MeasureTextEx(app.BoldFont(), titleText, 23.0f, 0.6f).x;
    Rectangle titlePill = {640.0f - (titleWidth * 0.5f) - 22.0f, 4.0f, titleWidth + 44.0f, 30.0f};
    DrawRectangleRounded(titlePill, 0.45f, 12, Fade(Color{18, 12, 10, 255}, 0.72f));
    DrawRectangleRoundedLinesEx(titlePill, 0.45f, 12, 1.0f, Fade(colors::kGold, 0.38f));

    // Title text with a 1px drop shadow behind it.
    UiCentered(app, titleText, 641.0f, 8.5f, 23.0f, Fade(BLACK, 0.65f), true);
    UiCentered(app, titleText, 640.0f, 7.5f, 23.0f, Color{246, 232, 194, 255}, true);

    // Draw the vertical column of 3 spinning medallions on the left side.
    const TextureId badgeIds[3] = {TEX_CLUB_LOGO, TEX_UNIT_BADGE, TEX_FORCE_BADGE};
    for (int badgeIndex = 0; badgeIndex < 3; ++badgeIndex) {
        if (app.HasTexture(badgeIds[badgeIndex])) {
            Vector2 badgeCenter = {70.0f, 76.0f + (static_cast<float>(badgeIndex) * 124.0f)};
            DrawSpinningMedallion(app.GetTexture(badgeIds[badgeIndex]), badgeCenter, 106.0f, app.Elapsed() * 1.25f);
        }
    }

    // Show newly earned Weapon Mastery unlocks beneath the left sheet once revealed.
    if (elapsed >= 3.2f && !app.LastRunUnlockBanner().empty()) {
        std::string unlockText = "UNLOCKED: " + app.LastRunUnlockBanner() + " (ARMORY)";
        float fontSize = 13.5f;
        float textW = MeasureTextEx(app.BoldFont(), unlockText.c_str(), fontSize, 0.6f).x;
        if (textW > 510.0f) {
            fontSize = 12.0f;
            textW = MeasureTextEx(app.BoldFont(), unlockText.c_str(), fontSize, 0.6f).x;
        }
        float pillW = ClampFloat(textW + 28.0f, 340.0f, 540.0f);
        Rectangle unlockPill = {426.0f - pillW * 0.5f, 640.0f, pillW, 25.0f};
        DrawRectangleRounded(unlockPill, 0.45f, 10, Fade(Color{24, 18, 12, 255}, 0.88f));
        DrawRectangleRoundedLinesEx(unlockPill, 0.45f, 10, 1.3f, colors::kGold);
        UiCentered(app, unlockText.c_str(), unlockPill.x + unlockPill.width * 0.5f, unlockPill.y + (25.0f - fontSize) * 0.5f, fontSize, colors::kGold, true);
    }

    // Show the active music track label beneath the scorecard after 2.0 seconds.
    if (elapsed >= 2.0f) {
        UiCentered(app, app.Audio().MusicStatus().c_str(), 879.0f, 647.0f, 14.0f, Color{213, 198, 170, 255}, false);
    }

    // Fade in the 4 paper action tabs along the bottom edge starting at 4.0 seconds.
    if (elapsed >= 4.0f) {
        const char* muteLabel = "Mute Music (M)";
        if (app.Audio().IsMusicMuted()) {
            muteLabel = "Unmute Music (M)";
        }

        const char* tabLabels[4] = {
            "Retry (R)",
            "Next Drill (N)",
            "Menu (Esc)",
            muteLabel
        };

        float tabAlpha = ClampFloat((elapsed - 4.0f) / 0.28f, 0.0f, 1.0f);
        for (int tabIndex = 0; tabIndex < 4; ++tabIndex) {
            Rectangle tabRect = App::ClipboardTabRect(tabIndex);
            bool isHovered = CheckCollisionPointRec(app.Mouse(), tabRect);

            Color tabFillColor = colors::kPaper;
            Color tabTopAccent = Color{174, 161, 127, 255};
            if (isHovered) {
                tabFillColor = Color{255, 249, 222, 255};
                tabTopAccent = colors::kGold;
            }

            Rectangle tabShadow = {tabRect.x + 2.0f, tabRect.y + 3.0f, tabRect.width, tabRect.height};
            Rectangle tabTopStrip = {tabRect.x, tabRect.y, tabRect.width, 2.5f};

            DrawRectangleRec(tabShadow, Fade(BLACK, 0.25f * tabAlpha));
            DrawRectangleRec(tabRect, Fade(tabFillColor, tabAlpha));
            DrawRectangleRec(tabTopStrip, Fade(tabTopAccent, tabAlpha));

            float tabCenterX = tabRect.x + (tabRect.width * 0.5f);
            UiCentered(app, tabLabels[tabIndex], tabCenterX, tabRect.y + 7.0f, 21.0f, Fade(colors::kInk, tabAlpha), true);
        }
    }
}

}  // namespace sr
