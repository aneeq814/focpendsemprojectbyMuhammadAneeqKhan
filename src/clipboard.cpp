#include "ui.hpp"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace sr {

namespace {
struct Paper {
    Vector2 center;
    float width;
    float height;
    float angle;
};

Vector2 RotatedOffset(Vector2 center, Vector2 offset, float angle) {
    const float rad = angle * DEG2RAD;
    return {center.x + offset.x * std::cos(rad) - offset.y * std::sin(rad),
            center.y + offset.x * std::sin(rad) + offset.y * std::cos(rad)};
}

Vector2 PaperPoint(Paper paper, float x, float y) {
    return RotatedOffset(paper.center, {x - paper.width * 0.5f, y - paper.height * 0.5f}, paper.angle);
}

void PaperRectangle(Paper paper, Color color) {
    for (int i = 5; i >= 1; --i) {
        const float f = static_cast<float>(i);
        DrawRectanglePro({paper.center.x + 3.0f + f, paper.center.y + 4.0f + f,
                          paper.width + f, paper.height + f},
                         {(paper.width + f) * 0.5f, (paper.height + f) * 0.5f},
                         paper.angle, Fade(BLACK, 0.055f));
    }
    DrawRectanglePro({paper.center.x, paper.center.y, paper.width, paper.height},
                     {paper.width * 0.5f, paper.height * 0.5f}, paper.angle, color);
}

void PaperText(const App& app, Paper paper, const char* text,
               float x, float y, float size, Color color, bool bold) {
    DrawTextPro(bold ? app.BoldFont() : app.RegularFont(), text, PaperPoint(paper, x, y),
                {0, 0}, paper.angle, size, 0.5f, color);
}

void PaperWrapped(const App& app, Paper paper, const char* text,
                  float x, float y, float maxWidth, float size, float lineHeight, Color color, int maxLines) {
    const Font& font = app.RegularFont();
    std::string line;
    const char* cursor = text;
    int drawn = 0;
    while (*cursor != '\0' && drawn < maxLines) {
        while (*cursor == ' ' || *cursor == '\t') ++cursor;
        if (*cursor == '\0') break;
        const char* start = cursor;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t') ++cursor;
        const std::string word(start, static_cast<std::size_t>(cursor - start));
        const std::string candidate = line.empty() ? word : (line + " " + word);
        if (!line.empty() && MeasureTextEx(font, candidate.c_str(), size, 0.5f).x > maxWidth) {
            PaperText(app, paper, line.c_str(), x, y + static_cast<float>(drawn) * lineHeight, size, color, false);
            ++drawn;
            line = word;
        } else {
            line = candidate;
        }
    }
    if (!line.empty() && drawn < maxLines) {
        PaperText(app, paper, line.c_str(), x, y + static_cast<float>(drawn) * lineHeight, size, color, false);
    }
}

void PaperLine(Paper paper, float x1, float y1, float x2, float y2, float thickness, Color color) {
    DrawLineEx(PaperPoint(paper, x1, y1), PaperPoint(paper, x2, y2), thickness, color);
}

void DrawDesk() {
    DrawRectangle(-24, -24, kScreenWidth + 48, kScreenHeight + 48, {43, 29, 24, 255});
    DrawRectangleGradientV(-24, -24, kScreenWidth + 48, kScreenHeight + 48, {58, 39, 30, 255}, {29, 22, 20, 255});
    for (int y = -13; y < kScreenHeight + 24; y += 17) {
        Vector2 prev{-24.0f, static_cast<float>(y)};
        for (int x = 0; x <= kScreenWidth + 32; x += 32) {
            const float ripple = std::sin(static_cast<float>(x) * 0.009f + static_cast<float>(y) * 0.15f) * 2.4f;
            const Vector2 next{static_cast<float>(x), static_cast<float>(y) + ripple};
            DrawLineEx(prev, next, 1.0f, {86, 60, 44, 37});
            prev = next;
        }
    }
}

void DrawBoard(float y) {
    DrawRectangleRounded({150, y + 13, 1000, 614}, 0.035f, 10, Fade(BLACK, 0.35f));
    DrawRectangleRounded({140, y, 1000, 614}, 0.035f, 10, {77, 51, 35, 255});
    DrawRectangleRounded({145, y + 5, 990, 604}, 0.035f, 10, {108, 76, 48, 255});
    for (int i = 0; i < 35; ++i) {
        const float lineY = y + 19.0f + static_cast<float>(i) * 16.5f;
        DrawLineEx({154, lineY}, {1127, lineY + 1.7f}, 1.0f, {137, 99, 60, 55});
    }
    DrawRectangleRounded({582, y - 10, 116, 35}, 0.2f, 8, {39, 39, 36, 255});
    DrawRectangleRounded({584, y - 13, 112, 32}, 0.2f, 8, {148, 150, 143, 255});
    DrawRectangle(592, static_cast<int>(y) - 9, 96, 6, {193, 196, 185, 255});
    DrawRectangleRounded({611, y - 19, 58, 18}, 0.45f, 8, {101, 106, 103, 255});
    DrawRectangleRounded({617, y - 15, 46, 8}, 0.5f, 8, {43, 38, 31, 255});
}

constexpr float kSheetSilhouetteTopY = 102.0f;
constexpr float kSheetSilhouetteH = 332.0f;
constexpr float kSheetAnchorY = 0.649f;
constexpr float kSheetHeightScale = 2.85f;
constexpr float kSheetBullseyeY = kSheetSilhouetteTopY + kSheetSilhouetteH * kSheetAnchorY;
constexpr float kSheetShotRadius = kSheetSilhouetteH / kSheetHeightScale;

Vector2 ShotOnPaper(const ShotRecord& shot, bool useSilhouette) {
    const float radius = shot.referenceRadius > 0.0f ? shot.referenceRadius : 1.0f;
    const float centerY = useSilhouette ? kSheetBullseyeY : 268.0f;
    const float scale = useSilhouette ? kSheetShotRadius : 148.0f;
    return {std::clamp(210.0f + shot.relX / radius * scale, 24.0f, 396.0f),
            std::clamp(centerY + shot.relY / radius * scale, 98.0f, 438.0f)};
}

std::size_t VisibleHoles(const App& app, float& interval) {
    const std::size_t count = app.CurrentSession().Shots().size();
    const float elapsed = app.ClipboardElapsed() - 0.5f;
    interval = 0.06f;
    if (count == 0 || elapsed <= 0.0f) return 0;
    const float duration = std::min(2.7f, static_cast<float>(count) * 0.06f);
    interval = duration / static_cast<float>(count);
    if (elapsed >= duration) return count;
    return static_cast<std::size_t>(static_cast<double>(count) * static_cast<double>(elapsed / duration));
}

void DrawTargetSheet(const App& app, Paper paper) {
    const auto& shots = app.CurrentSession().Shots();
    float interval = 0.06f;
    const std::size_t shown = VisibleHoles(app, interval);
    char buffer[96];

    PaperRectangle(paper, colors::kPaper);
    PaperText(app, paper, "QUALIFICATION TARGET", 26, 22, 24, colors::kInk, true);
    PaperText(app, paper, "FIVE-RING SERIES / NORMALIZED SHOT REPLAY", 26, 53, 13, {110, 105, 91, 255}, false);
    PaperLine(paper, 26, 76, 394, 76, 1.0f, {185, 176, 154, 255});
    std::snprintf(buffer, sizeof(buffer), "IMPACTS  %zu / %d", shown, app.CurrentSession().ShotsFired());
    PaperText(app, paper, buffer, 26, 83, 13, {110, 105, 91, 255}, false);
    const bool useSilhouette = app.HasTargetTexture();
    if (useSilhouette) {
        const Texture2D& tex = app.TargetTexture();
        const float aspect = static_cast<float>(tex.width) / std::max(1.0f, static_cast<float>(tex.height));
        const float spriteW = kSheetSilhouetteH * aspect;
        const Vector2 center = PaperPoint(paper, 210.0f, kSheetSilhouetteTopY + kSheetSilhouetteH * 0.5f);
        DrawTexturePro(tex,
                       {0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)},
                       {center.x, center.y, spriteW, kSheetSilhouetteH},
                       {spriteW * 0.5f, kSheetSilhouetteH * 0.5f},
                       paper.angle, WHITE);
    } else {
        UiFiveRings(app, PaperPoint(paper, 210, 268), 148, true);
    }

    for (std::size_t i = 0; i < shown; ++i) {
        const Vector2 shotPt = ShotOnPaper(shots[i], useSilhouette);
        const Vector2 p = PaperPoint(paper, shotPt.x, shotPt.y);
        const float age = app.ClipboardElapsed() - 0.5f - static_cast<float>(i + 1) * interval;
        const float scale = 0.65f + 0.35f * std::clamp(age / 0.09f, 0.0f, 1.0f);
        DrawCircleV(p, 5.2f * scale, useSilhouette ? Color{220, 212, 188, 255} : Color{186, 176, 148, 255});
        DrawCircleV(p, 3.6f * scale, useSilhouette ? Color{24, 24, 22, 255} : Color{43, 41, 35, 255});
    }

    if (app.ClipboardElapsed() >= 2.8f && shown > 0) {
        Vector2 mean{0.0f, 0.0f};
        for (std::size_t i = 0; i < shown; ++i) {
            const Vector2 pt = ShotOnPaper(shots[i], useSilhouette);
            mean.x += pt.x / static_cast<float>(shown);
            mean.y += pt.y / static_cast<float>(shown);
        }
        double sqDist = 0.0;
        for (std::size_t i = 0; i < shown; ++i) {
            const Vector2 pt = ShotOnPaper(shots[i], useSilhouette);
            sqDist += static_cast<double>((pt.x - mean.x) * (pt.x - mean.x) + (pt.y - mean.y) * (pt.y - mean.y));
        }
        float radius = std::max(12.0f, static_cast<float>(std::sqrt(sqDist / static_cast<double>(shown))) * 2.0f);
        radius = std::min(radius, std::min(mean.x - 14.0f, paper.width - 14.0f - mean.x));
        radius = std::min(radius, std::min(mean.y - 83.0f, 447.0f - mean.y));
        const Color groupColor = useSilhouette ? Color{102, 184, 158, 240} : Color{77, 105, 96, 230};
        const Color arrowColor = useSilhouette ? Color{102, 184, 158, 255} : Color{73, 99, 91, 255};
        UiDashedCircle(PaperPoint(paper, mean.x, mean.y), std::max(radius, 8.0f), 1.4f, groupColor);
        UiArrow(PaperPoint(paper, 210.0f, useSilhouette ? kSheetBullseyeY : 268.0f),
                PaperPoint(paper, mean.x, mean.y), 1.8f, arrowColor);
        PaperText(app, paper, "DASHED GROUP / MEAN IMPACT", 26, 450, 13, {73, 99, 91, 255}, false);
    }

    if (app.ClipboardElapsed() >= 3.2f) {
        const auto bestIdx = app.CurrentSession().BestShotIndex();
        if (!bestIdx.has_value() || *bestIdx >= shots.size()) {
            PaperText(app, paper, "BEST SHOT / --", 26, 480, 20, {117, 111, 96, 255}, true);
            PaperText(app, paper, "No scored hits in this session.", 26, 507, 16, colors::kInk, false);
        } else {
            const ShotRecord& best = shots[*bestIdx];
            const Vector2 bestPt = ShotOnPaper(best, useSilhouette);
            const Vector2 p = PaperPoint(paper, bestPt.x, bestPt.y);
            DrawRing(p, 11.4f, 12.6f, 0, 360, 64, colors::kPencil);
            UiArrow(PaperPoint(paper, 250, 476), {p.x + 10.0f, p.y + 9.0f}, 1.1f, Fade(colors::kPencil, 0.8f));
            PaperText(app, paper, "BEST SHOT", 26, 480, 20, colors::kPencil, true);
            if (best.isHeadshot) {
                std::snprintf(buffer, sizeof(buffer), "+%d pts / HEADSHOT%s / %.2f s",
                              best.points, best.isBonus ? " x3" : "", best.reactionTime);
            } else {
                std::snprintf(buffer, sizeof(buffer), "+%d pts / ring %d%s / %.2f s",
                              best.points, best.ringScore, best.isBonus ? " x3" : "", best.reactionTime);
            }
            PaperText(app, paper, buffer, 26, 507, 17, colors::kInk, false);
        }
    }
    if (app.HasClubLogoTexture()) {
        const Texture2D& logo = app.ClubLogoTexture();
        constexpr float kSealSize = 94.0f;
        const Vector2 sealCenter = PaperPoint(paper, 356, 502);
        DrawCircleV({sealCenter.x + 1.5f, sealCenter.y + 2.5f}, kSealSize * 0.5f, Fade(BLACK, 0.16f));
        DrawTexturePro(logo,
                       {0.0f, 0.0f, static_cast<float>(logo.width), static_cast<float>(logo.height)},
                       {sealCenter.x, sealCenter.y, kSealSize, kSealSize},
                       {kSealSize * 0.5f, kSealSize * 0.5f}, paper.angle, WHITE);
    }
    PaperText(app, paper, "PROTOTYPE / NOT A CERTIFIED EVALUATION", 26, 541, 12, {125, 118, 100, 255}, false);
}

void RoundedOutline(Vector2 center, float width, float height, float radius,
                    float angle, float thickness, Color color) {
    Vector2 points[36];
    const Vector2 corners[4] = {
        {-width * 0.5f + radius, -height * 0.5f + radius},
        { width * 0.5f - radius, -height * 0.5f + radius},
        { width * 0.5f - radius,  height * 0.5f - radius},
        {-width * 0.5f + radius,  height * 0.5f - radius}
    };
    for (int corner = 0; corner < 4; ++corner) {
        for (int i = 0; i <= 8; ++i) {
            const float rad = (180.0f + static_cast<float>(corner) * 90.0f + static_cast<float>(i) * 11.25f) * DEG2RAD;
            points[corner * 9 + i] = RotatedOffset(
                center, {corners[corner].x + std::cos(rad) * radius, corners[corner].y + std::sin(rad) * radius}, angle);
        }
    }
    for (int i = 0; i < 36; ++i) DrawLineEx(points[i], points[(i + 1) % 36], thickness, color);
}

void DrawScorecard(const App& app, Paper paper) {
    const Session& s = app.CurrentSession();
    const DrillConfig cfg = GetDrillConfig(s.Mode());
    const std::string name = HasPlayerName(app.PlayerName()) ? app.PlayerName() : "Guest";
    char buffer[128];

    PaperRectangle(paper, colors::kPaper);
    PaperText(app, paper, "INSTRUCTOR ANEEQ'S", 26, 23, 17, colors::kInk, true);
    PaperText(app, paper, "CLIPBOARD", 25, 44, 33, colors::kInk, true);
    std::snprintf(buffer, sizeof(buffer), "TRAINEE: %s", name.c_str());
    PaperText(app, paper, buffer, 26, 93, 18, colors::kInk, true);
    std::snprintf(buffer, sizeof(buffer), "%s / %s", app.SelectedGun().name.data(), cfg.label.data());
    PaperText(app, paper, buffer, 26, 119, 14.5f, {117, 110, 93, 255}, false);

    const std::string_view rank = DetermineRank(s.TotalPoints(), s.PassScore());
    const Vector2 patchCenter = PaperPoint(paper, 371, 63);
    DrawRectanglePro({patchCenter.x, patchCenter.y, 91, 90}, {45.5f, 45.0f}, paper.angle, {64, 88, 103, 255});
    PaperText(app, paper, "RANK", 358, 30, 12, colors::kPaper, true);
    const float rw = MeasureTextEx(app.BoldFont(), rank.data(), 14, 0.5f).x;
    PaperText(app, paper, rank.data(), 371 - rw * 0.5f, 76, 14, colors::kPaper, true);

    std::array<std::string, 6> lines;
    char lineBuf[64];
    std::snprintf(lineBuf, sizeof(lineBuf), "Shots fired ........ %10s", FormatGroupedNumber(s.ShotsFired()).c_str());
    lines[0] = lineBuf;
    std::snprintf(lineBuf, sizeof(lineBuf), "Hits / Bullseyes ... %6d /%2d", s.Hits(), s.Bullseyes());
    lines[1] = lineBuf;
    std::snprintf(lineBuf, sizeof(lineBuf), "Accuracy ........... %10s",
                  s.ShotsFired() ? (std::to_string(static_cast<int>(s.Accuracy())) + "%").c_str() : "--");
    lines[2] = lineBuf;
    std::snprintf(lineBuf, sizeof(lineBuf), "Best streak ........ %10d", s.BestStreak());
    lines[3] = lineBuf;
    if (s.FastestHit() < 0.0f) std::snprintf(lineBuf, sizeof(lineBuf), "Fastest hit ........ %10s", "--");
    else std::snprintf(lineBuf, sizeof(lineBuf), "Fastest hit ........ %8.2f s", s.FastestHit());
    lines[4] = lineBuf;
    std::snprintf(lineBuf, sizeof(lineBuf), "Score .............. %10s", FormatGroupedNumber(s.TotalPoints()).c_str());
    lines[5] = lineBuf;

    int totalChars = 0;
    for (const auto& l : lines) totalChars += static_cast<int>(l.size());
    int available = static_cast<int>(static_cast<float>(totalChars) *
                                     std::clamp((app.ClipboardElapsed() - 2.0f) / 1.2f, 0.0f, 1.0f));
    for (int row = 0; row < 6; ++row) {
        const int len = static_cast<int>(lines[static_cast<std::size_t>(row)].size());
        const int shown = std::clamp(available, 0, len);
        for (int col = 0; col < shown; ++col) {
            char ch[2] = {lines[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)], '\0'};
            const float charWidth = MeasureTextEx(app.RegularFont(), ch, 19.0f, 0.0f).x;
            const float cellX = 26.0f + static_cast<float>(col) * 11.3f + (11.3f - charWidth) * 0.5f;
            DrawTextPro(app.RegularFont(), ch,
                        PaperPoint(paper, cellX, 146.0f + static_cast<float>(row) * 26.5f),
                        {0, 0}, paper.angle, 19.0f, 0.0f, colors::kInk);
        }
        available -= len;
    }

    if (app.ClipboardElapsed() >= 3.2f) {
        PaperLine(paper, 26, 308, 412, 308, 1.0f, {185, 176, 154, 255});
        PaperText(app, paper, "INSTRUCTOR ANEEQ'S NOTE:", 26, 314, 13.0f, colors::kPencil, true);
        const std::string debrief = InstructorCoach::DebriefNote(s, name);
        PaperWrapped(app, paper, debrief.c_str(), 26, 331, 386, 14.5f, 16.5f, colors::kInk, 2);
    }

    const Paper note{PaperPoint(paper, 129, 448), 206, 150, -3.0f};
    PaperRectangle(note, {232, 215, 149, 255});
    PaperText(app, note, "LAST 5 RUNS", 14, 11, 16, colors::kInk, true);
    if (app.History().IsNewBest()) {
        const Vector2 nc = PaperPoint(note, 149, 39);
        RoundedOutline(nc, 83, 19, 2, -7, 1, colors::kPencil);
        DrawTextPro(app.BoldFont(), "NEW BEST", nc, {31, 7}, -7, 13, 0.5f, colors::kPencil);
    }
    const auto& hist = app.History();
    float maxScore = static_cast<float>(s.PassScore());
    for (int i = 0; i < hist.Count(); ++i) maxScore = std::max(maxScore, static_cast<float>(hist.Scores()[static_cast<std::size_t>(i)]));
    maxScore *= 1.13f;
    Vector2 pts[kHistoryLength]{};
    for (int i = 0; i < hist.Count(); ++i) {
        const float x = hist.Count() == 1 ? 103.0f : 20.0f + static_cast<float>(i) * 166.0f / static_cast<float>(hist.Count() - 1);
        const float y = 117.0f - static_cast<float>(hist.Scores()[static_cast<std::size_t>(i)]) / maxScore * 56.0f;
        pts[i] = PaperPoint(note, x, y);
        PaperText(app, note, std::to_string(hist.Scores()[static_cast<std::size_t>(i)]).c_str(), x - 10, y - 15, 11, colors::kInk, false);
    }
    if (hist.Count() > 1) DrawLineStrip(pts, hist.Count(), {58, 91, 93, 255});
    for (int i = 0; i < hist.Count(); ++i) DrawCircleV(pts[i], 3.0f, {58, 91, 93, 255});

    if (app.ClipboardElapsed() >= 3.6f) {
        const bool passed = s.IsPassed();
        const float progress = std::clamp((app.ClipboardElapsed() - 3.6f) / 0.16f, 0.0f, 1.0f);
        const float scale = 1.0f + (1.0f - progress) * 0.75f;
        const bool hasTex = passed ? app.HasStampPassedTexture() : app.HasStampTryAgainTexture();
        if (hasTex) {
            const Texture2D& stampTex = passed ? app.StampPassedTexture() : app.StampTryAgainTexture();
            const Vector2 center = PaperPoint(paper, 334, 434);
            const float drawnSize = 148.0f * scale;
            const float alpha = 0.90f * std::clamp(progress * 2.5f + 0.35f, 0.0f, 1.0f);
            DrawTexturePro(stampTex,
                           {0.0f, 0.0f, static_cast<float>(stampTex.width), static_cast<float>(stampTex.height)},
                           {center.x, center.y, drawnSize, drawnSize},
                           {drawnSize * 0.5f, drawnSize * 0.5f},
                           paper.angle - 4.0f, Fade(WHITE, alpha));
        } else {
            const char* label = passed ? "PASSED" : "TRY AGAIN";
            const Color c = passed ? Color{43, 110, 72, 230} : Color{161, 53, 46, 230};
            const Vector2 center = PaperPoint(paper, 331, 443);
            const float size = 32.0f * scale;
            const Vector2 ts = MeasureTextEx(app.BoldFont(), label, size, scale);
            RoundedOutline(center, 185 * scale, 75 * scale, 8 * scale, -12, 3 * scale, c);
            RoundedOutline(center, 173 * scale, 63 * scale, 4 * scale, -12, 1.3f * scale, c);
            DrawTextPro(app.BoldFont(), label, RotatedOffset(center, {0, -5 * scale}, -12),
                        {ts.x * 0.5f, ts.y * 0.5f}, -12, size, scale, c);
        }
    }

    PaperText(app, paper, "PASS STANDARD", 263, 511, 13, {112, 106, 90, 255}, true);
    PaperText(app, paper, (FormatGroupedNumber(s.PassScore()) + " POINTS").c_str(), 267, 529, 16, colors::kInk, true);
}

void DrawVerticalSpinningMedallion(const Texture2D& tex, Vector2 center, float size, float angleRad) {
    const float half = size * 0.5f;
    const float cosA = std::cos(angleRad);
    const float sinA = std::sin(angleRad);
    const float scaleX = std::abs(cosA);
    const float drawnW = size * scaleX;
    const float radiusX = half * scaleX;
    const float faceDir = (cosA >= 0.0f) ? 1.0f : -1.0f;
    const float faceOffsetX = faceDir * 2.6f * sinA;
    const float backOffsetX = -faceOffsetX;

    DrawEllipse(static_cast<int>(std::lround(center.x + 3.0f)),
                static_cast<int>(std::lround(center.y + 5.0f)),
                std::max(radiusX + 3.0f, 4.0f), half, Fade(BLACK, 0.42f));

    // Solid metallic gold rim giving real coin depth when turning edge-on
    constexpr int kRimSteps = 6;
    for (int i = 0; i <= kRimSteps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kRimSteps);
        const float ox = Lerp(backOffsetX, faceOffsetX, t);
        const Color rimColor = (i == kRimSteps) ? Fade(colors::kGold, 0.72f)
                                                : Color{176, 136, 42, 255};
        DrawEllipse(static_cast<int>(std::lround(center.x + ox)),
                    static_cast<int>(std::lround(center.y)),
                    std::max(radiusX + 1.6f, 2.2f), half + 1.4f, rimColor);
    }

    if (drawnW >= 1.0f) {
        const unsigned char shade = static_cast<unsigned char>(185.0f + 70.0f * scaleX);
        const Color tint{shade, shade, shade, 255};
        DrawTexturePro(tex,
                       {0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)},
                       {center.x + faceOffsetX, center.y, drawnW, size},
                       {drawnW * 0.5f, half}, 0.0f, tint);
    }
}
}  // namespace

void DrawEndClipboard(const App& app) {
    const float elapsed = app.ClipboardElapsed();
    const float boardY = Lerp(static_cast<float>(kScreenHeight) + 50.0f, 58.0f, UiEaseOutBack(elapsed / 0.5f));
    const Paper target{{390, boardY + 302}, 420, 560, -2};
    const Paper scorecard{{860, boardY + 302}, 440, 560, 1};

    Vector2 shakeOffset{0.0f, 0.0f};
    if (elapsed >= 3.6f && elapsed <= 3.85f) {
        const float strength = 6.0f * (1.0f - std::clamp((elapsed - 3.6f) / 0.25f, 0.0f, 1.0f));
        shakeOffset = {std::sin(elapsed * 179.0f) * strength, std::cos(elapsed * 211.0f) * strength};
    }

    EndMode2D();
    BeginMode2D(app.MakeCamera(shakeOffset));
    DrawDesk();
    DrawBoard(boardY);
    if (elapsed >= 0.5f) DrawTargetSheet(app, target);
    if (elapsed >= 2.0f) DrawScorecard(app, scorecard);
    EndMode2D();
    BeginMode2D(app.MakeCamera());

    const char* headerTitle = "Instructor Aneeq's Evaluation Clipboard";
    constexpr float kHeaderSize = 23.0f;
    const float headerW = MeasureTextEx(app.BoldFont(), headerTitle, kHeaderSize, 0.6f).x;
    const Rectangle headerPill{640.0f - headerW * 0.5f - 22.0f, 4.0f, headerW + 44.0f, 30.0f};
    DrawRectangleRounded(headerPill, 0.45f, 12, Fade(Color{18, 12, 10, 255}, 0.72f));
    DrawRectangleRoundedLinesEx(headerPill, 0.45f, 12, 1.0f, Fade(colors::kGold, 0.38f));
    UiCentered(app, headerTitle, 641.0f, 8.5f, kHeaderSize, Fade(BLACK, 0.65f), true);
    UiCentered(app, headerTitle, 640.0f, 7.5f, kHeaderSize, {246, 232, 194, 255}, true);

    constexpr float kCornerSize = 106.0f;
    const float medallionAngleRad = app.Elapsed() * 1.25f;
    if (app.HasClubLogoTexture()) {
        DrawVerticalSpinningMedallion(app.ClubLogoTexture(), {70.0f, 76.0f}, kCornerSize, medallionAngleRad);
    }
    if (app.HasUnitBadgeTexture()) {
        DrawVerticalSpinningMedallion(app.UnitBadgeTexture(), {70.0f, 200.0f}, kCornerSize, medallionAngleRad);
    }
    if (app.HasForceBadgeTexture()) {
        DrawVerticalSpinningMedallion(app.ForceBadgeTexture(), {70.0f, 324.0f}, kCornerSize, medallionAngleRad);
    }

    if (elapsed >= 2.0f) {
        UiCentered(app, app.Audio().MusicStatus().c_str(), 879, 647, 14, {213, 198, 170, 255}, false);
    }
    if (elapsed >= 4.0f) {
        const char* labels[4] = {
            "Retry (R)", "Next Drill (N)", "Menu (Esc)",
            app.Audio().IsMusicMuted() ? "Unmute Music (M)" : "Mute Music (M)"
        };
        const float alpha = std::clamp((elapsed - 4.0f) / 0.28f, 0.0f, 1.0f);
        for (int i = 0; i < 4; ++i) {
            const Rectangle rect = App::ClipboardTabRect(i);
            const bool hover = CheckCollisionPointRec(app.Mouse(), rect);
            DrawRectangleRec({rect.x + 2, rect.y + 3, rect.width, rect.height}, Fade(BLACK, 0.25f * alpha));
            DrawRectangleRec(rect, Fade(hover ? Color{255, 249, 222, 255} : colors::kPaper, alpha));
            DrawRectangleRec({rect.x, rect.y, rect.width, 2.5f}, Fade(hover ? colors::kGold : Color{174, 161, 127, 255}, alpha));
            UiCentered(app, labels[i], rect.x + rect.width * 0.5f, rect.y + 7, 21, Fade(colors::kInk, alpha), true);
        }
    }
}

}  // namespace sr
