#pragma once

#include "app.hpp"

namespace sr {

namespace colors {
inline constexpr Color kBg       {12, 16, 21, 255};
inline constexpr Color kPanel    {34, 41, 49, 255};
inline constexpr Color kPanelHi  {45, 54, 64, 255};
inline constexpr Color kInset    {20, 25, 31, 255};
inline constexpr Color kBorder   {98, 110, 122, 255};
inline constexpr Color kText     {234, 236, 239, 255};
inline constexpr Color kMuted    {166, 177, 189, 255};
inline constexpr Color kGold     {244, 194, 56, 255};
inline constexpr Color kGreen    {116, 224, 148, 255};
inline constexpr Color kBlue     {136, 178, 238, 255};
inline constexpr Color kOrange   {245, 136, 62, 255};
inline constexpr Color kPaper    {245, 240, 225, 255};
inline constexpr Color kInk      {46, 45, 40, 255};
inline constexpr Color kPencil   {172, 55, 46, 255};
}  // namespace colors

void UiText(const App& app, const char* text, float x, float y, float size, Color color);
void UiBold(const App& app, const char* text, float x, float y, float size, Color color);
void UiCentered(const App& app, const char* text, float centerX, float y,
                float size, Color color, bool bold);
float UiWrapped(const App& app, const char* text, Rectangle rect,
                float size, float lineHeight, Color color);

void UiPanel(Rectangle rect, float roundness, Color fill, Color border, float borderWidth = 1.0f);
void UiButton(const App& app, const char* label, Rectangle rect,
              bool enabled, bool focused, bool primary);
void UiPillButton(const App& app, const char* label, Rectangle rect, bool active);
void UiFooter(const App& app, const char* text);

void UiCrosshair(Vector2 point, float flash, float spreadPx,
                 float hitmarkerAlpha, bool hitmarkerGold,
                 float reloadProgress, bool onTarget);
void UiWeaponIcon(int index, Vector2 center, float scale);
Vector2 UiGunSprite(const App& app, int index, Vector2 center, float maxW, float maxH, float angleDeg = 0.0f);
void UiInstructorAvatar(Vector2 center, float radius, InstructorMood mood, float elapsed, bool speaking);
void UiInstructorBanner(const App& app, Rectangle rect, const char* roleTag,
                        const char* text, InstructorMood mood, bool speaking);
void UiFiveRings(const App& app, Vector2 center, float radius, bool labels);
void UiDashedCircle(Vector2 center, float radius, float thickness, Color color);
void UiArrow(Vector2 start, Vector2 end, float thickness, Color color);

float UiEaseOutBack(float t);
std::string FormatGroupedNumber(int number);

}  // namespace sr
