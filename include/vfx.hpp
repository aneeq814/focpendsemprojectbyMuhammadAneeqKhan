#pragma once

#include "raylib.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sr {

struct Particle {
    Vector2 pos{};
    Vector2 vel{};
    float size = 3.0f;
    float life = 0.0f;
    float maxLife = 0.4f;
    float gravity = 280.0f;
    float rotation = 0.0f;
    float spin = 0.0f;
    Color color{255, 255, 255, 255};
    bool isSquare = false;
};

struct FloatingPopup {
    Vector2 pos{};
    Vector2 vel{};
    std::string text;
    std::string subtext;
    float life = 0.0f;
    float maxLife = 0.9f;
    float fontSize = 24.0f;
    Color color{255, 255, 255, 255};
};

struct ShellCasing {
    Vector2 pos{};
    Vector2 vel{};
    float angle = 0.0f;
    float spin = 0.0f;
    float life = 0.0f;
    float maxLife = 1.1f;
    bool isShotgunShell = false;
    bool bounced = false;
};

class VfxManager {
public:
    void Clear();
    void Update(float dt);

    void AddShake(float pixels);
    void TriggerHitmarker(bool bullseye, bool bonus);
    void TriggerWeaponKick(float kickAmount, bool isShotgun);

    void SpawnHitBurst(Vector2 pos, bool bullseye, bool bonus);
    void SpawnMissDust(Vector2 pos);
    void SpawnMuzzleSmoke(Vector2 pos);
    void SpawnPopup(Vector2 pos, std::string text, std::string subtext,
                    Color color, float fontSize = 24.0f, float duration = 0.95f);

    [[nodiscard]] Vector2 ShakeOffset(float elapsed) const noexcept;
    [[nodiscard]] float HitmarkerAlpha() const noexcept;
    [[nodiscard]] bool HitmarkerIsGold() const noexcept { return hitmarkerGold_; }
    [[nodiscard]] float WeaponKick() const noexcept { return weaponKick_; }
    [[nodiscard]] float MuzzleFlash() const noexcept { return muzzleFlash_; }

    [[nodiscard]] const std::vector<Particle>& Particles() const noexcept { return particles_; }
    [[nodiscard]] const std::vector<FloatingPopup>& Popups() const noexcept { return popups_; }
    [[nodiscard]] const std::vector<ShellCasing>& Shells() const noexcept { return shells_; }

private:
    float RandRange(float lo, float hi);

    std::vector<Particle> particles_;
    std::vector<FloatingPopup> popups_;
    std::vector<ShellCasing> shells_;
    float shakePixels_ = 0.0f;
    float hitmarkerTimer_ = 0.0f;
    bool hitmarkerGold_ = false;
    float weaponKick_ = 0.0f;
    float muzzleFlash_ = 0.0f;
    std::uint32_t rng_ = 0x2468ace1u;
};

}  // namespace sr
