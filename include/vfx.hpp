#pragma once

#include "raylib.h"
#include <string>

namespace sr {

const int kMaxParticles = 240, kMaxPopups = 28, kMaxShells = 32;

struct Particle {
    Vector2 pos = {}, vel = {};
    float size = 3.0f, life = 0.0f, maxLife = 0.4f, gravity = 280.0f, rotation = 0.0f, spin = 0.0f;
    Color color = WHITE;
    bool isSquare = false;
};

struct FloatingPopup {
    Vector2 pos = {}, vel = {};
    std::string text, subtext;
    float life = 0.0f, maxLife = 0.9f, fontSize = 24.0f;
    Color color = WHITE;
};

struct ShellCasing {
    Vector2 pos = {}, vel = {};
    float angle = 0.0f, spin = 0.0f, life = 0.0f, maxLife = 1.1f;
    bool isShotgunShell = false, bounced = false;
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
    void SpawnPopup(Vector2 pos, const std::string& text, const std::string& subtext,
                    Color color, float fontSize = 24.0f, float duration = 0.95f);

    Vector2 ShakeOffset(float elapsed) const;
    float HitmarkerAlpha() const;
    bool HitmarkerIsGold() const { return hitmarkerGold_; }
    float WeaponKick() const { return weaponKick_; }
    float MuzzleFlash() const { return muzzleFlash_; }

    const Particle* Particles() const { return particles_; }
    int ParticleCount() const { return particleCount_; }
    const FloatingPopup* Popups() const { return popups_; }
    int PopupCount() const { return popupCount_; }
    const ShellCasing* Shells() const { return shells_; }
    int ShellCount() const { return shellCount_; }

private:
    float RandRange(float lo, float hi);

    Particle particles_[kMaxParticles];
    FloatingPopup popups_[kMaxPopups];
    ShellCasing shells_[kMaxShells];
    int particleCount_ = 0, popupCount_ = 0, shellCount_ = 0;
    float shakePixels_ = 0.0f, hitmarkerTimer_ = 0.0f, weaponKick_ = 0.0f, muzzleFlash_ = 0.0f;
    bool hitmarkerGold_ = false;
    unsigned int rng_ = 0x2468ace1u;
};

}  // namespace sr
