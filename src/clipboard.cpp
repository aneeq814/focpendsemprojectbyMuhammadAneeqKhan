#include "ui.hpp"
#include "raymath.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace sr {

namespace {

struct Paper { Vector2 center; float width, height, angle; };

// 2x2 Rotation Matrix (Lectures 31-32: 2D Arrays & Matrix Algebra)
Vector2 RotatedOffset(Vector2 center, Vector2 offset, float angle) {
    float rotMatrix[2][2], rx = 0.0f, ry = 0.0f;
    BuildRotationMatrix2D(angle, rotMatrix);
    MultiplyMatrix2x2Vec(rotMatrix, offset.x, offset.y, rx, ry);
    return {center.x + rx, center.y + ry};
}

Vector2 PaperPoint(Paper p, float x, float y) { return RotatedOffset(p.center, {x - p.width * 0.5f, y - p.height * 0.5f}, p.angle); }

void PaperRect(Paper p, Color col) {
    for (int i = 5; i >= 1; --i) {
        float f = static_cast<float>(i);
        DrawRectanglePro({p.center.x + 3 + f, p.center.y + 4 + f, p.width + f, p.height + f},
                         {(p.width + f) * 0.5f, (p.height + f) * 0.5f}, p.angle, Fade(BLACK, 0.055f));
    }
    DrawRectanglePro({p.center.x, p.center.y, p.width, p.height}, {p.width * 0.5f, p.height * 0.5f}, p.angle, col);
}

void PaperText(const App& app, Paper p, const char* txt, float x, float y, float sz, Color col, bool bold) {
    DrawTextPro(bold ? app.BoldFont() : app.RegularFont(), txt, PaperPoint(p, x, y), {0, 0}, p.angle, sz, 0.5f, col);
}

void PaperWrapped(const App& app, Paper p, const char* txt, float x, float y, float maxW, float sz, float lh, Color col, int maxLines) {
    std::string line;
    const char* cur = txt;
    int drawn = 0;
    while (*cur && drawn < maxLines) {
        while (*cur == ' ' || *cur == '\t') ++cur;
        if (!*cur) break;
        const char* start = cur;
        while (*cur && *cur != ' ' && *cur != '\t') ++cur;
        std::string word(start, static_cast<std::size_t>(cur - start));
        std::string cand = line.empty() ? word : (line + " " + word);
        if (!line.empty() && MeasureTextEx(app.RegularFont(), cand.c_str(), sz, 0.5f).x > maxW) {
            PaperText(app, p, line.c_str(), x, y + drawn * lh, sz, col, false);
            ++drawn; line = word;
        } else line = cand;
    }
    if (!line.empty() && drawn < maxLines) PaperText(app, p, line.c_str(), x, y + drawn * lh, sz, col, false);
}

void DrawDeskAndBoard(float y) {
    DrawRectangleGradientV(-24, -24, kScreenWidth + 48, kScreenHeight + 48, {58, 39, 30, 255}, {29, 22, 20, 255});
    for (int gy = -13; gy < kScreenHeight + 24; gy += 17) {
        Vector2 prev = {-24.0f, static_cast<float>(gy)};
        for (int gx = 0; gx <= kScreenWidth + 32; gx += 32) {
            Vector2 next = {static_cast<float>(gx), gy + std::sin(gx * 0.009f + gy * 0.15f) * 2.4f};
            DrawLineEx(prev, next, 1.0f, {86, 60, 44, 37});
            prev = next;
        }
    }
    DrawRectangleRounded({150, y + 13, 1000, 614}, 0.035f, 10, Fade(BLACK, 0.35f));
    DrawRectangleRounded({140, y, 1000, 614}, 0.035f, 10, {77, 51, 35, 255});
    DrawRectangleRounded({145, y + 5, 990, 604}, 0.035f, 10, {108, 76, 48, 255});
    for (int i = 0; i < 35; ++i) DrawLineEx({154, y + 19 + i * 16.5f}, {1127, y + 20.7f + i * 16.5f}, 1.0f, {137, 99, 60, 55});
    DrawRectangleRounded({582, y - 10, 116, 35}, 0.2f, 8, {39, 39, 36, 255});
    DrawRectangleRounded({584, y - 13, 112, 32}, 0.2f, 8, {148, 150, 143, 255});
    DrawRectangle(592, static_cast<int>(y) - 9, 96, 6, {193, 196, 185, 255});
    DrawRectangleRounded({611, y - 19, 58, 18}, 0.45f, 8, {101, 106, 103, 255});
    DrawRectangleRounded({617, y - 15, 46, 8}, 0.5f, 8, {43, 38, 31, 255});
}

const float kSheetTopY = 102.0f, kSheetH = 332.0f;
const float kSheetBullseyeY = kSheetTopY + kSheetH * 0.649f;
const float kSheetShotRadius = kSheetH / 2.85f;

Vector2 ShotOnPaper(const ShotRecord& s) {
    float r = (s.referenceRadius > 0.0f) ? s.referenceRadius : 1.0f;
    return {ClampFloat(210.0f + s.relX / r * kSheetShotRadius, 24.0f, 396.0f),
            ClampFloat(kSheetBullseyeY + s.relY / r * kSheetShotRadius, 98.0f, 438.0f)};
}

int VisibleHoles(const App& app, float& interval) {
    int count = app.CurrentSession().ShotCount();
    float el = app.ClipboardElapsed() - 0.5f;
    interval = 0.06f;
    if (count == 0 || el <= 0.0f) return 0;
    float dur = (count * 0.06f < 2.7f) ? (count * 0.06f) : 2.7f;
    interval = dur / count;
    return (el >= dur) ? count : static_cast<int>(count * (el / dur));
}

void DrawTargetSheet(const App& app, Paper p) {
    const ShotRecord* shots = app.CurrentSession().Shots();
    int shotCount = app.CurrentSession().ShotCount();
    float interval = 0.06f;
    int shown = VisibleHoles(app, interval);
    char buf[96];

    PaperRect(p, colors::kPaper);
    PaperText(app, p, "QUALIFICATION TARGET", 26, 22, 24, colors::kInk, true);
    PaperText(app, p, "FIVE-RING SERIES / NORMALIZED SHOT REPLAY", 26, 53, 13, {110, 105, 91, 255}, false);
    DrawLineEx(PaperPoint(p, 26, 76), PaperPoint(p, 394, 76), 1.0f, {185, 176, 154, 255});
    std::snprintf(buf, sizeof(buf), "IMPACTS  %d / %d", shown, app.CurrentSession().ShotsFired());
    PaperText(app, p, buf, 26, 83, 13, {110, 105, 91, 255}, false);

    if (app.HasTexture(TEX_TARGET)) {
        const Texture2D& tex = app.GetTexture(TEX_TARGET);
        float sw = kSheetH * (static_cast<float>(tex.width) / ((tex.height > 1) ? static_cast<float>(tex.height) : 1.0f));
        Vector2 c = PaperPoint(p, 210.0f, kSheetTopY + kSheetH * 0.5f);
        DrawTexturePro(tex, {0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)},
                       {c.x, c.y, sw, kSheetH}, {sw * 0.5f, kSheetH * 0.5f}, p.angle, WHITE);
    }

    for (int i = 0; i < shown; ++i) {
        Vector2 pt = PaperPoint(p, ShotOnPaper(shots[i]).x, ShotOnPaper(shots[i]).y);
        float sc = 0.65f + 0.35f * ClampFloat((app.ClipboardElapsed() - 0.5f - (i + 1) * interval) / 0.09f, 0.0f, 1.0f);
        DrawCircleV(pt, 5.2f * sc, {220, 212, 188, 255});
        DrawCircleV(pt, 3.6f * sc, {24, 24, 22, 255});
    }

    if (app.ClipboardElapsed() >= 2.8f && shown > 0) {
        Vector2 mean = {0, 0};
        for (int i = 0; i < shown; ++i) { Vector2 pt = ShotOnPaper(shots[i]); mean.x += pt.x / shown; mean.y += pt.y / shown; }
        double sq = 0.0;
        for (int i = 0; i < shown; ++i) { Vector2 pt = ShotOnPaper(shots[i]); sq += (pt.x - mean.x) * (pt.x - mean.x) + (pt.y - mean.y) * (pt.y - mean.y); }
        float r = ClampFloat(static_cast<float>(std::sqrt(sq / shown)) * 2.0f, 12.0f, 180.0f);
        float mx = (mean.x - 14 < p.width - 14 - mean.x) ? (mean.x - 14) : (p.width - 14 - mean.x);
        float my = (mean.y - 83 < 447 - mean.y) ? (mean.y - 83) : (447 - mean.y);
        r = ClampFloat(r, 8.0f, (mx < my) ? mx : my);
        UiDashedCircle(PaperPoint(p, mean.x, mean.y), r, 1.4f, {102, 184, 158, 240});
        UiArrow(PaperPoint(p, 210.0f, kSheetBullseyeY), PaperPoint(p, mean.x, mean.y), 1.8f, {102, 184, 158, 255});
        PaperText(app, p, "DASHED GROUP / MEAN IMPACT", 26, 450, 13, {73, 99, 91, 255}, false);
    }

    if (app.ClipboardElapsed() >= 3.2f) {
        int bestIdx = app.CurrentSession().BestShotIndex();
        if (bestIdx < 0 || bestIdx >= shotCount) {
            PaperText(app, p, "BEST SHOT / --", 26, 480, 20, {117, 111, 96, 255}, true);
            PaperText(app, p, "No scored hits in this session.", 26, 507, 16, colors::kInk, false);
        } else {
            const ShotRecord& best = shots[bestIdx];
            Vector2 bp = PaperPoint(p, ShotOnPaper(best).x, ShotOnPaper(best).y);
            DrawRing(bp, 11.4f, 12.6f, 0, 360, 64, colors::kPencil);
            UiArrow(PaperPoint(p, 250, 476), {bp.x + 10, bp.y + 9}, 1.1f, Fade(colors::kPencil, 0.8f));
            PaperText(app, p, "BEST SHOT", 26, 480, 20, colors::kPencil, true);
            if (best.isHeadshot) std::snprintf(buf, sizeof(buf), "+%d pts / HEADSHOT%s / %.2f s", best.points, best.isBonus ? " x3" : "", best.reactionTime);
            else std::snprintf(buf, sizeof(buf), "+%d pts / ring %d%s / %.2f s", best.points, best.ringScore, best.isBonus ? " x3" : "", best.reactionTime);
            PaperText(app, p, buf, 26, 507, 17, colors::kInk, false);
        }
    }
    if (app.HasTexture(TEX_CLUB_LOGO)) {
        const Texture2D& logo = app.GetTexture(TEX_CLUB_LOGO);
        Vector2 sc = PaperPoint(p, 356, 502);
        DrawCircleV({sc.x + 1.5f, sc.y + 2.5f}, 47.0f, Fade(BLACK, 0.16f));
        DrawTexturePro(logo, {0, 0, static_cast<float>(logo.width), static_cast<float>(logo.height)}, {sc.x, sc.y, 94, 94}, {47, 47}, p.angle, WHITE);
    }
    PaperText(app, p, "PROTOTYPE / NOT A CERTIFIED EVALUATION", 26, 541, 12, {125, 118, 100, 255}, false);
}

void DrawScorecard(const App& app, Paper p) {
    const Session& s = app.CurrentSession();
    std::string name = HasPlayerName(app.PlayerName()) ? app.PlayerName() : "Guest";
    char buf[128];

    PaperRect(p, colors::kPaper);
    PaperText(app, p, "INSTRUCTOR ANEEQ'S", 26, 23, 17, colors::kInk, true);
    PaperText(app, p, "CLIPBOARD", 25, 44, 33, colors::kInk, true);
    std::snprintf(buf, sizeof(buf), "TRAINEE: %s", name.c_str()); PaperText(app, p, buf, 26, 93, 18, colors::kInk, true);
    std::snprintf(buf, sizeof(buf), "%s / %s", app.SelectedGun().name, GetDrillConfig(s.Mode()).label);
    PaperText(app, p, buf, 26, 119, 14.5f, {117, 110, 93, 255}, false);

    const char* rank = DetermineRank(s.TotalPoints(), s.PassScore());
    Vector2 pc = PaperPoint(p, 371, 63);
    DrawRectanglePro({pc.x, pc.y, 91, 90}, {45.5f, 45.0f}, p.angle, {64, 88, 103, 255});
    PaperText(app, p, "RANK", 358, 30, 12, colors::kPaper, true);
    PaperText(app, p, rank, 371 - MeasureTextEx(app.BoldFont(), rank, 14, 0.5f).x * 0.5f, 76, 14, colors::kPaper, true);

    std::string lines[6];
    std::snprintf(buf, sizeof(buf), "Shots fired ........ %10s", FormatGroupedNumber(s.ShotsFired()).c_str()); lines[0] = buf;
    std::snprintf(buf, sizeof(buf), "Hits / Bullseyes ... %6d /%2d", s.Hits(), s.Bullseyes()); lines[1] = buf;
    std::string acc = s.ShotsFired() ? (std::to_string(static_cast<int>(s.Accuracy())) + "%") : "--";
    std::snprintf(buf, sizeof(buf), "Accuracy ........... %10s", acc.c_str()); lines[2] = buf;
    std::snprintf(buf, sizeof(buf), "Best streak ........ %10d", s.BestStreak()); lines[3] = buf;
    if (s.FastestHit() < 0.0f) std::snprintf(buf, sizeof(buf), "Fastest hit ........ %10s", "--");
    else std::snprintf(buf, sizeof(buf), "Fastest hit ........ %8.2f s", s.FastestHit()); lines[4] = buf;
    std::snprintf(buf, sizeof(buf), "Score .............. %10s", FormatGroupedNumber(s.TotalPoints()).c_str()); lines[5] = buf;

    int totalChars = 0;
    for (int i = 0; i < 6; ++i) totalChars += static_cast<int>(lines[i].size());
    int avail = static_cast<int>(totalChars * ClampFloat((app.ClipboardElapsed() - 2.0f) / 1.2f, 0.0f, 1.0f));
    for (int r = 0; r < 6; ++r) {
        int len = static_cast<int>(lines[r].size()), shown = ClampInt(avail, 0, len);
        for (int c = 0; c < shown; ++c) {
            char ch[2] = {lines[r][static_cast<std::size_t>(c)], '\0'};
            float cw = MeasureTextEx(app.RegularFont(), ch, 19.0f, 0.0f).x;
            DrawTextPro(app.RegularFont(), ch, PaperPoint(p, 26 + c * 11.3f + (11.3f - cw) * 0.5f, 146 + r * 26.5f), {0, 0}, p.angle, 19.0f, 0.0f, colors::kInk);
        }
        avail -= len;
    }

    if (app.ClipboardElapsed() >= 3.2f) {
        DrawLineEx(PaperPoint(p, 26, 308), PaperPoint(p, 412, 308), 1.0f, {185, 176, 154, 255});
        PaperText(app, p, "INSTRUCTOR ANEEQ'S NOTE:", 26, 314, 13.0f, colors::kPencil, true);
        std::string debrief = InstructorCoach::DebriefNote(s, name);
        PaperWrapped(app, p, debrief.c_str(), 26, 331, 386, 14.5f, 16.5f, colors::kInk, 2);
    }

    Paper note = {PaperPoint(p, 129, 448), 206, 150, -3.0f};
    PaperRect(note, {232, 215, 149, 255});
    PaperText(app, note, "LAST 5 RUNS", 14, 11, 16, colors::kInk, true);
    if (app.History().IsNewBest()) {
        Vector2 nc = PaperPoint(note, 149, 39);
        DrawRectanglePro({nc.x, nc.y, 83, 19}, {41.5f, 9.5f}, -7, Fade(colors::kPencil, 0.14f));
        DrawTextPro(app.BoldFont(), "NEW BEST", nc, {31, 7}, -7, 13, 0.5f, colors::kPencil);
    }

    const RunHistory& hist = app.History();
    const int* hs = hist.Scores();
    float maxS = static_cast<float>(s.PassScore());
    for (int i = 0; i < hist.Count(); ++i) if (hs[i] > maxS) maxS = static_cast<float>(hs[i]);
    maxS *= 1.13f;

    Vector2 pts[kHistoryLength] = {};
    for (int i = 0; i < hist.Count(); ++i) {
        float x = (hist.Count() == 1) ? 103.0f : (20.0f + i * 166.0f / (hist.Count() - 1));
        float y = 117.0f - hs[i] / maxS * 56.0f;
        pts[i] = PaperPoint(note, x, y);
        PaperText(app, note, std::to_string(hs[i]).c_str(), x - 10, y - 15, 11, colors::kInk, false);
    }
    if (hist.Count() > 1) DrawLineStrip(pts, hist.Count(), {58, 91, 93, 255});
    for (int i = 0; i < hist.Count(); ++i) DrawCircleV(pts[i], 3.0f, {58, 91, 93, 255});

    if (app.ClipboardElapsed() >= 3.6f) {
        TextureId stId = s.IsPassed() ? TEX_STAMP_PASSED : TEX_STAMP_TRY_AGAIN;
        float prog = ClampFloat((app.ClipboardElapsed() - 3.6f) / 0.16f, 0.0f, 1.0f);
        float sz = 148.0f * (1.0f + (1.0f - prog) * 0.75f);
        if (app.HasTexture(stId)) {
            const Texture2D& st = app.GetTexture(stId);
            Vector2 c = PaperPoint(p, 334, 434);
            DrawTexturePro(st, {0, 0, static_cast<float>(st.width), static_cast<float>(st.height)},
                           {c.x, c.y, sz, sz}, {sz * 0.5f, sz * 0.5f}, p.angle - 4.0f, Fade(WHITE, 0.90f * ClampFloat(prog * 2.5f + 0.35f, 0.0f, 1.0f)));
        }
    }
    PaperText(app, p, "PASS STANDARD", 263, 511, 13, {112, 106, 90, 255}, true);
    PaperText(app, p, (FormatGroupedNumber(s.PassScore()) + " POINTS").c_str(), 267, 529, 16, colors::kInk, true);
}

void DrawSpinningMedallion(const Texture2D& tex, Vector2 center, float size, float angleRad) {
    float half = size * 0.5f, cosA = std::cos(angleRad), sinA = std::sin(angleRad), sx = std::fabs(cosA);
    float dw = size * sx, rx = half * sx, faceOff = ((cosA >= 0.0f) ? 2.6f : -2.6f) * sinA;
    DrawEllipse(static_cast<int>(std::lround(center.x + 3)), static_cast<int>(std::lround(center.y + 5)), (rx + 3 > 4) ? rx + 3 : 4, half, Fade(BLACK, 0.42f));
    for (int i = 0; i <= 6; ++i) {
        float ox = Lerp(-faceOff, faceOff, i / 6.0f);
        DrawEllipse(static_cast<int>(std::lround(center.x + ox)), static_cast<int>(std::lround(center.y)),
                    (rx + 1.6f > 2.2f) ? rx + 1.6f : 2.2f, half + 1.4f, (i == 6) ? Fade(colors::kGold, 0.72f) : Color{176, 136, 42, 255});
    }
    if (dw >= 1.0f) {
        unsigned char sh = static_cast<unsigned char>(185.0f + 70.0f * sx);
        DrawTexturePro(tex, {0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)},
                       {center.x + faceOff, center.y, dw, size}, {dw * 0.5f, half}, 0.0f, {sh, sh, sh, 255});
    }
}

}  // namespace

void DrawEndClipboard(const App& app) {
    float el = app.ClipboardElapsed();
    float boardY = Lerp(kScreenHeight + 50.0f, 58.0f, UiEaseOutBack(el / 0.5f));
    Vector2 shake = {0, 0};
    if (el >= 3.6f && el <= 3.85f) {
        float str = 6.0f * (1.0f - ClampFloat((el - 3.6f) / 0.25f, 0.0f, 1.0f));
        shake = {std::sin(el * 179.0f) * str, std::cos(el * 211.0f) * str};
    }

    EndMode2D();
    BeginMode2D(app.MakeCamera(shake));
    DrawDeskAndBoard(boardY);
    if (el >= 0.5f) DrawTargetSheet(app, {{390, boardY + 302}, 420, 560, -2});
    if (el >= 2.0f) DrawScorecard(app, {{860, boardY + 302}, 440, 560, 1});
    EndMode2D();
    BeginMode2D(app.MakeCamera());

    const char* title = "Instructor Aneeq's Evaluation Clipboard";
    float tw = MeasureTextEx(app.BoldFont(), title, 23.0f, 0.6f).x;
    Rectangle pill = {640.0f - tw * 0.5f - 22.0f, 4.0f, tw + 44.0f, 30.0f};
    DrawRectangleRounded(pill, 0.45f, 12, Fade(Color{18, 12, 10, 255}, 0.72f));
    DrawRectangleRoundedLinesEx(pill, 0.45f, 12, 1.0f, Fade(colors::kGold, 0.38f));
    UiCentered(app, title, 641.0f, 8.5f, 23.0f, Fade(BLACK, 0.65f), true);
    UiCentered(app, title, 640.0f, 7.5f, 23.0f, {246, 232, 194, 255}, true);

    const TextureId badges[3] = {TEX_CLUB_LOGO, TEX_UNIT_BADGE, TEX_FORCE_BADGE};
    for (int i = 0; i < 3; ++i) {
        if (app.HasTexture(badges[i])) DrawSpinningMedallion(app.GetTexture(badges[i]), {70.0f, 76.0f + i * 124.0f}, 106.0f, app.Elapsed() * 1.25f);
    }

    if (el >= 2.0f) UiCentered(app, app.Audio().MusicStatus().c_str(), 879, 647, 14, {213, 198, 170, 255}, false);
    if (el >= 4.0f) {
        const char* labels[4] = {"Retry (R)", "Next Drill (N)", "Menu (Esc)", app.Audio().IsMusicMuted() ? "Unmute Music (M)" : "Mute Music (M)"};
        float a = ClampFloat((el - 4.0f) / 0.28f, 0.0f, 1.0f);
        for (int i = 0; i < 4; ++i) {
            Rectangle r = App::ClipboardTabRect(i);
            bool hov = CheckCollisionPointRec(app.Mouse(), r);
            DrawRectangleRec({r.x + 2, r.y + 3, r.width, r.height}, Fade(BLACK, 0.25f * a));
            DrawRectangleRec(r, Fade(hov ? Color{255, 249, 222, 255} : colors::kPaper, a));
            DrawRectangleRec({r.x, r.y, r.width, 2.5f}, Fade(hov ? colors::kGold : Color{174, 161, 127, 255}, a));
            UiCentered(app, labels[i], r.x + r.width * 0.5f, r.y + 7, 21, Fade(colors::kInk, a), true);
        }
    }
}

}  // namespace sr
