#pragma once

#include "app.hpp"

namespace sr {

namespace colors {
const Color kBg      = {12, 16, 21, 255},   kPanel   = {34, 41, 49, 255};
const Color kPanelHi = {45, 54, 64, 255},   kInset   = {20, 25, 31, 255};
const Color kBorder  = {98, 110, 122, 255}, kText    = {234, 236, 239, 255};
const Color kMuted   = {166, 177, 189, 255}, kGold   = {244, 194, 56, 255};
const Color kGreen   = {116, 224, 148, 255}, kBlue   = {136, 178, 238, 255};
const Color kOrange  = {245, 136, 62, 255},  kPaper  = {245, 240, 225, 255};
const Color kInk     = {46, 45, 40, 255},    kPencil = {172, 55, 46, 255};
}  // namespace colors

void UiText(const App& app, const char* text, float x, float y, float size, Color color);
void UiBold(const App& app, const char* text, float x, float y, float size, Color color);
void UiCentered(const App& app, const char* text, float centerX, float y, float size, Color color, bool bold);
float UiWrapped(const App& app, const char* text, Rectangle rect, float size, float lineHeight, Color color);

void UiPanel(Rectangle rect, float roundness, Color fill, Color border, float borderWidth = 1.0f);
void UiButton(const App& app, const char* label, Rectangle rect, bool enabled, bool focused, bool primary);
void UiPillButton(const App& app, const char* label, Rectangle rect, bool active);
void UiFooter(const App& app, const char* text);
void UiDrawTextureCover(const Texture2D& tex, Rectangle dst, float yAlign = 0.5f);

void UiCrosshair(Vector2 point, float flash, float spreadPx, float hitmarkerAlpha,
                 bool hitmarkerGold, float reloadProgress, bool onTarget);
Vector2 UiGunSprite(const App& app, int index, Vector2 center, float maxW, float maxH, float angleDeg = 0.0f);
void UiInstructorBanner(const App& app, Rectangle rect, const char* roleTag,
                        const char* text, InstructorMood mood, bool speaking);
void UiDashedCircle(Vector2 center, float radius, float thickness, Color color);
void UiArrow(Vector2 start, Vector2 end, float thickness, Color color);

float UiEaseOutBack(float t);
std::string FormatGroupedNumber(int number);

}  // namespace sr
