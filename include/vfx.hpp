// ============================================================================
// vfx.hpp — Visual Effects Manager (Particles, Popups, Shells, Screen Shake)
// ============================================================================
// This header declares VfxManager, which animates all temporary visual polish
// on the shooting range:
//   - Particles (sparks, dust, smoke, confetti bursts)
//   - Floating score popups ("+100", "HEADSHOT! x2", "PERFECT RELOAD!")
//   - Ejected brass / red shotgun shell casings
//   - Expanding shockwave rings (explosions, bullet-time warp)
//   - Camera shake, weapon recoil kick, muzzle flash, and edge screen flashes
// ============================================================================

#pragma once

#include "raylib.h"
#include <string>

namespace sr {

// Maximum number of simultaneous visual effects stored in fixed 1D arrays
const int kMaxParticles = 240;
const int kMaxPopups = 28;
const int kMaxShells = 32;
const int kMaxShockwaves = 8;

// An expanding circular ring (used for TNT blasts, Chrono slow-mo, and Boss defeat)
struct Shockwave {
    Vector2 pos = {};
    float radius = 0.0f;
    float maxRadius = 200.0f;
    float life = 0.0f;
    float maxLife = 0.42f;
    Color color = WHITE;
};

// One flying spark, dust puff, or debris piece
struct Particle {
    Vector2 pos = {};
    Vector2 vel = {};
    float size = 3.0f;
    float life = 0.0f;
    float maxLife = 0.4f;
    float gravity = 280.0f;
    float rotation = 0.0f;
    float spin = 0.0f;
    Color color = WHITE;
    bool isSquare = false;
};

// Floating text that drifts upward and fades out
struct FloatingPopup {
    Vector2 pos = {};
    Vector2 vel = {};
    std::string text;
    std::string subtext;
    float life = 0.0f;
    float maxLife = 0.9f;
    float fontSize = 24.0f;
    Color color = WHITE;
};

// An empty bullet casing ejected to the right when a gun fires
struct ShellCasing {
    Vector2 pos = {};
    Vector2 vel = {};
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
    void Update(float deltaSeconds);

    // Trigger immediate feedback effects
    void AddShake(float pixels);
    void TriggerHitmarker(bool bullseye, bool bonus);
    void TriggerWeaponKick(float kickAmount, bool isShotgun);

    // Spawn bursts and animations at a screen position
    void SpawnHitBurst(Vector2 position, bool bullseye, bool bonus);
    void SpawnArmorSparks(Vector2 position, bool shatter);
    void SpawnHostageAlert(Vector2 position);
    void SpawnActiveReloadBurst(Vector2 position, bool perfect);
    void SpawnShockwave(Vector2 position, float maxRadius, Color color, float duration = 0.42f);
    void SpawnExplosion(Vector2 position);
    void SpawnChronoWarp(Vector2 position);
    void SpawnBossDefeat(Vector2 position);
    void SpawnMissDust(Vector2 position);
    void SpawnMuzzleSmoke(Vector2 position);
    void SpawnPopup(Vector2 position,
                    const std::string& text,
                    const std::string& subtext,
                    Color color,
                    float fontSize = 24.0f,
                    float duration = 0.95f);

    // Read current effect values for rendering
    Vector2 ShakeOffset(float elapsed) const;
    float HitmarkerAlpha() const;
    bool HitmarkerIsGold() const { return hitmarkerGold_; }
    float WeaponKick() const { return weaponKick_; }
    float MuzzleFlash() const { return muzzleFlash_; }
    float RedFlashAlpha() const;
    float GoldFlashAlpha() const;

    // Read-only access to the effect arrays
    const Particle* Particles() const { return particles_; }
    int ParticleCount() const { return particleCount_; }
    const FloatingPopup* Popups() const { return popups_; }
    int PopupCount() const { return popupCount_; }
    const ShellCasing* Shells() const { return shells_; }
    int ShellCount() const { return shellCount_; }
    const Shockwave* Shockwaves() const { return shockwaves_; }
    int ShockwaveCount() const { return shockwaveCount_; }

private:
    float RandRange(float low, float high);

    Particle particles_[kMaxParticles];
    FloatingPopup popups_[kMaxPopups];
    ShellCasing shells_[kMaxShells];
    Shockwave shockwaves_[kMaxShockwaves];

    int particleCount_ = 0;
    int popupCount_ = 0;
    int shellCount_ = 0;
    int shockwaveCount_ = 0;

    float shakePixels_ = 0.0f;
    float hitmarkerTimer_ = 0.0f;
    float weaponKick_ = 0.0f;
    float muzzleFlash_ = 0.0f;
    float redFlashTimer_ = 0.0f;
    float goldFlashTimer_ = 0.0f;
    bool hitmarkerGold_ = false;

    unsigned int rng_ = 0x2468ace1u;
};

}  // namespace sr
