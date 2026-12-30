// ============================================================================
// vfx.cpp — Visual Effects Manager Implementation
// ============================================================================
// This file brings the shooting range to life with temporary visual effects:
//   - Sparks, dust, smoke, and confetti particles
//   - Ejected brass and shotgun shell casings that arc and bounce on the bench
//   - Expanding shockwave rings for explosions, bullet-time, and boss defeats
//   - Floating score and callout popups that drift upward and fade away
//   - Camera shake, gun recoil kick, muzzle flash, and red/gold screen flashes
//
// All effects live in fixed-size arrays declared in vfx.hpp so the game never
// has to allocate heap memory while you are shooting.
// ============================================================================

#include "vfx.hpp"
#include "range_model.hpp"

#include <cmath>
#include <cstdint>

namespace sr {

// ============================================================================
// Reset & Random Helper
// ============================================================================

// Clears every active visual effect and resets all screen-feedback timers.
// Called whenever a new drill starts or the player leaves the range.
void VfxManager::Clear() {
    particleCount_ = 0;
    popupCount_ = 0;
    shellCount_ = 0;
    shockwaveCount_ = 0;

    shakePixels_ = 0.0f;
    hitmarkerTimer_ = 0.0f;
    weaponKick_ = 0.0f;
    muzzleFlash_ = 0.0f;
    redFlashTimer_ = 0.0f;
    goldFlashTimer_ = 0.0f;

    hitmarkerGold_ = false;
}

// Returns a pseudo-random floating-point number between `low` and `high`.
// Uses a fast 32-bit Xorshift generator so particle bursts look varied.
float VfxManager::RandRange(float low, float high) {
    std::uint32_t state = rng_;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    rng_ = state;

    // Keep the top 24 bits and divide by 2^24 to get a fraction in [0.0, 1.0).
    float fraction = static_cast<float>(state >> 8) * (1.0f / 16777216.0f);
    return low + (high - low) * fraction;
}

// ============================================================================
// Immediate Feedback Triggers (Shake, Hitmarker, Recoil & Shell Ejection)
// ============================================================================

// Requests camera shake of `pixels` strength, keeping whichever shake is
// stronger and capping the maximum shake so the screen stays readable.
void VfxManager::AddShake(float pixels) {
    float strongestShake = shakePixels_;
    if (pixels > strongestShake) {
        strongestShake = pixels;
    }
    shakePixels_ = ClampFloat(strongestShake, 0.0f, 10.0f);
}

// Flashes the crosshair hitmarker. Bullseyes and bonus hits stay visible
// slightly longer and render in gold instead of white.
void VfxManager::TriggerHitmarker(bool bullseye, bool bonus) {
    bool isSpecialHit = bullseye || bonus;
    if (isSpecialHit) {
        hitmarkerTimer_ = 0.22f;
    } else {
        hitmarkerTimer_ = 0.14f;
    }
    hitmarkerGold_ = isSpecialHit;
}

// Kicks the first-person weapon graphic upward, flashes the muzzle, and ejects
// an empty shell casing to the right if there is room in the shells array.
void VfxManager::TriggerWeaponKick(float kickAmount, bool isShotgun) {
    weaponKick_ = ClampFloat(weaponKick_ + kickAmount, 0.0f, 1.0f);
    muzzleFlash_ = 0.075f;

    if (shellCount_ < kMaxShells) {
        ShellCasing shell;
        shell.pos = {1042.0f, 616.0f};

        float velocityX = RandRange(130.0f, 235.0f);
        float velocityY = RandRange(-290.0f, -195.0f);
        shell.vel = {velocityX, velocityY};

        shell.angle = RandRange(0.0f, 360.0f);
        shell.spin = RandRange(360.0f, 780.0f);
        shell.life = 0.95f;
        shell.maxLife = 0.95f;
        shell.isShotgunShell = isShotgun;

        shells_[shellCount_] = shell;
        ++shellCount_;
    }
}

// ============================================================================
// Particle Burst Spawners
// ============================================================================

// Spawns a celebratory burst of sparks when a normal, bullseye, or bonus
// target is hit.
void VfxManager::SpawnHitBurst(Vector2 position, bool bullseye, bool bonus) {
    int particleTotal = 9;
    if (bonus) {
        particleTotal = 22;
    } else if (bullseye) {
        particleTotal = 16;
    }

    float maxSpeed = 190.0f;
    if (bonus) {
        maxSpeed = 260.0f;
    }

    float maxSize = 4.2f;
    if (bonus) {
        maxSize = 5.0f;
    }

    for (int index = 0; index < particleTotal && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = RandRange(0.0f, 6.2831853f);
        float speed = RandRange(55.0f, maxSpeed);
        float upwardLift = RandRange(15.0f, 65.0f);

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed - upwardLift
        };
        particle.size = RandRange(2.2f, maxSize);

        float lifetime = RandRange(0.28f, 0.58f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 320.0f;
        particle.rotation = RandRange(0.0f, 360.0f);
        particle.spin = RandRange(-380.0f, 380.0f);
        particle.isSquare = (index % 2 == 0);

        // Pick a color palette based on how valuable the hit was.
        if (bonus) {
            if (index % 3 == 0) {
                particle.color = Color{255, 215, 86, 255};
            } else {
                particle.color = Color{245, 240, 225, 255};
            }
        } else if (bullseye) {
            if (index % 3 == 0) {
                particle.color = Color{244, 194, 56, 255};
            } else {
                particle.color = Color{122, 223, 151, 255};
            }
        } else {
            if (index % 2 == 0) {
                particle.color = Color{245, 240, 225, 255};
            } else {
                particle.color = Color{140, 224, 164, 255};
            }
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// Spawns metallic sparks when hitting an armored plate. When `shatter` is true,
// the burst is larger, faster, and mixed with bright gold shards.
void VfxManager::SpawnArmorSparks(Vector2 position, bool shatter) {
    int particleTotal = 14;
    if (shatter) {
        particleTotal = 26;
    }

    float maxSpeed = 230.0f;
    if (shatter) {
        maxSpeed = 320.0f;
    }

    float maxSize = 3.8f;
    if (shatter) {
        maxSize = 5.2f;
    }

    for (int index = 0; index < particleTotal && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = RandRange(0.0f, 6.2831853f);
        float speed = RandRange(90.0f, maxSpeed);
        float upwardLift = RandRange(25.0f, 90.0f);

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed - upwardLift
        };
        particle.size = RandRange(2.2f, maxSize);

        float lifetime = RandRange(0.24f, 0.52f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 420.0f;
        particle.rotation = RandRange(0.0f, 360.0f);
        particle.spin = RandRange(-520.0f, 520.0f);
        particle.isSquare = true;

        int colorSlot = index % 3;
        if (colorSlot == 0) {
            particle.color = Color{240, 248, 255, 255};
        } else if (colorSlot == 1) {
            if (shatter) {
                particle.color = Color{255, 206, 92, 255};
            } else {
                particle.color = Color{136, 198, 255, 255};
            }
        } else {
            particle.color = Color{186, 208, 232, 255};
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// Triggers a red warning flash, heavy shake, and red/blue alert particles when
// the player accidentally shoots a blue NO-SHOOT friendly target.
void VfxManager::SpawnHostageAlert(Vector2 position) {
    redFlashTimer_ = 0.35f;
    AddShake(6.5f);

    for (int index = 0; index < 16 && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = RandRange(0.0f, 6.2831853f);
        float speed = RandRange(60.0f, 185.0f);

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed - 20.0f
        };
        particle.size = RandRange(2.8f, 5.0f);

        float lifetime = RandRange(0.28f, 0.50f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 240.0f;
        particle.isSquare = (index % 2 == 0);

        if (index % 2 == 0) {
            particle.color = Color{246, 82, 74, 255};
        } else {
            particle.color = Color{110, 205, 255, 255};
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// Spawns an evenly spaced ring of particles around the crosshair to celebrate
// a Perfect Active Reload (gold/cyan) or warn about a jammed reload (orange).
void VfxManager::SpawnActiveReloadBurst(Vector2 position, bool perfect) {
    if (perfect) {
        goldFlashTimer_ = 0.26f;
    } else {
        redFlashTimer_ = 0.20f;
        AddShake(3.2f);
    }

    int particleTotal = 10;
    if (perfect) {
        particleTotal = 18;
    }

    for (int index = 0; index < particleTotal && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = (6.2831853f * static_cast<float>(index)) / static_cast<float>(particleTotal);

        float speed = 0.0f;
        if (perfect) {
            speed = RandRange(85.0f, 175.0f);
        } else {
            speed = RandRange(45.0f, 110.0f);
        }

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed
        };
        particle.size = RandRange(2.4f, 4.4f);

        float lifetime = RandRange(0.22f, 0.42f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 60.0f;
        particle.isSquare = perfect;

        if (perfect) {
            if (index % 2 == 0) {
                particle.color = Color{244, 194, 56, 255};
            } else {
                particle.color = Color{116, 232, 245, 255};
            }
        } else {
            particle.color = Color{245, 110, 62, 255};
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// ============================================================================
// Shockwaves & Major Event Effects (Explosions, Chrono Warp, Boss Defeat)
// ============================================================================

// Adds an expanding circular shockwave ring. If the shockwave array is already
// full, the oldest ring is dropped to make room for the new one.
void VfxManager::SpawnShockwave(Vector2 position, float maxRadius, Color color, float duration) {
    if (shockwaveCount_ >= kMaxShockwaves) {
        for (int index = 0; index + 1 < kMaxShockwaves; ++index) {
            shockwaves_[index] = shockwaves_[index + 1];
        }
        shockwaveCount_ = kMaxShockwaves - 1;
    }

    Shockwave wave;
    wave.pos = position;
    wave.radius = 12.0f;
    wave.maxRadius = maxRadius;
    wave.life = duration;
    wave.maxLife = duration;
    wave.color = color;

    shockwaves_[shockwaveCount_] = wave;
    ++shockwaveCount_;
}

// Spawns a fiery blast with screen shake, an orange shockwave ring, and 42
// flying flame/smoke particles when an explosive canister detonates.
void VfxManager::SpawnExplosion(Vector2 position) {
    AddShake(9.5f);
    goldFlashTimer_ = 0.30f;
    SpawnShockwave(position, kExplosiveBlastRadius, Color{255, 146, 62, 255}, 0.44f);

    for (int index = 0; index < 42 && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = RandRange(0.0f, 6.2831853f);
        float speed = RandRange(95.0f, 380.0f);
        float upwardLift = RandRange(20.0f, 95.0f);

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed - upwardLift
        };
        particle.size = RandRange(3.2f, 7.2f);

        float lifetime = RandRange(0.32f, 0.70f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 290.0f;
        particle.rotation = RandRange(0.0f, 360.0f);
        particle.spin = RandRange(-450.0f, 450.0f);
        particle.isSquare = (index % 3 != 0);

        int colorSlot = index % 4;
        if (colorSlot == 0) {
            particle.color = Color{255, 232, 128, 255};
        } else if (colorSlot == 1) {
            particle.color = Color{255, 126, 52, 255};
        } else if (colorSlot == 2) {
            particle.color = Color{240, 72, 48, 255};
        } else {
            particle.color = Color{92, 96, 104, 210};
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// Spawns a cool cyan shockwave and circular ring of slow-falling sparks when
// a Chrono target triggers Bullet Time.
void VfxManager::SpawnChronoWarp(Vector2 position) {
    goldFlashTimer_ = 0.28f;
    SpawnShockwave(position, 290.0f, Color{92, 224, 255, 255}, 0.48f);

    for (int index = 0; index < 26 && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = (6.2831853f * static_cast<float>(index)) / 26.0f;
        float speed = RandRange(85.0f, 220.0f);

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed
        };
        particle.size = RandRange(2.4f, 4.8f);

        float lifetime = RandRange(0.35f, 0.65f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 20.0f;
        particle.isSquare = false;

        if (index % 2 == 0) {
            particle.color = Color{112, 238, 255, 255};
        } else {
            particle.color = Color{220, 248, 255, 255};
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// Spawns a massive celebration burst (max camera shake, giant gold ring, and
// 48 spinning confetti shards) when the Juggernaut Boss is defeated.
void VfxManager::SpawnBossDefeat(Vector2 position) {
    AddShake(10.0f);
    goldFlashTimer_ = 0.32f;
    SpawnShockwave(position, 360.0f, Color{244, 194, 56, 255}, 0.50f);

    for (int index = 0; index < 48 && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = RandRange(0.0f, 6.2831853f);
        float speed = RandRange(110.0f, 410.0f);
        float upwardLift = RandRange(30.0f, 110.0f);

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed - upwardLift
        };
        particle.size = RandRange(3.2f, 6.8f);

        float lifetime = RandRange(0.38f, 0.78f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 380.0f;
        particle.rotation = RandRange(0.0f, 360.0f);
        particle.spin = RandRange(-520.0f, 520.0f);
        particle.isSquare = true;

        int colorSlot = index % 3;
        if (colorSlot == 0) {
            particle.color = Color{244, 194, 56, 255};
        } else if (colorSlot == 1) {
            particle.color = Color{246, 92, 78, 255};
        } else {
            particle.color = Color{236, 244, 255, 255};
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// ============================================================================
// Subtle Range Details (Miss Dust, Muzzle Smoke, Floating Score Popups)
// ============================================================================

// Spawns a small puff of sparks and concrete dust where a missed shot hits
// the backstop wall.
void VfxManager::SpawnMissDust(Vector2 position) {
    for (int index = 0; index < 6 && particleCount_ < kMaxParticles; ++index) {
        float angleRadians = RandRange(0.0f, 6.2831853f);
        float speed = RandRange(22.0f, 88.0f);

        Particle particle;
        particle.pos = position;
        particle.vel = {
            std::cos(angleRadians) * speed,
            std::sin(angleRadians) * speed - 18.0f
        };
        particle.size = RandRange(2.0f, 4.0f);

        float lifetime = RandRange(0.22f, 0.42f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = 120.0f;

        if (index % 2 == 0) {
            particle.color = Color{244, 143, 66, 210};
        } else {
            particle.color = Color{169, 179, 190, 170};
        }

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// Spawns four soft rising smoke puffs near the weapon barrel after firing.
// Negative gravity makes the smoke gently float upward instead of falling.
void VfxManager::SpawnMuzzleSmoke(Vector2 position) {
    for (int index = 0; index < 4 && particleCount_ < kMaxParticles; ++index) {
        float offsetX = RandRange(-8.0f, 8.0f);
        float offsetY = RandRange(-6.0f, 6.0f);
        float velocityX = RandRange(-18.0f, 24.0f);
        float velocityY = RandRange(-55.0f, -25.0f);

        Particle particle;
        particle.pos = {position.x + offsetX, position.y + offsetY};
        particle.vel = {velocityX, velocityY};
        particle.size = RandRange(5.0f, 11.0f);

        float lifetime = RandRange(0.35f, 0.60f);
        particle.life = lifetime;
        particle.maxLife = lifetime;

        particle.gravity = -20.0f;
        particle.color = Color{215, 220, 226, 95};

        particles_[particleCount_] = particle;
        ++particleCount_;
    }
}

// Spawns a floating text label (like "+100" or "HEADSHOT!") that rises upward.
// If the popup array is full, the oldest popup is removed to make space.
void VfxManager::SpawnPopup(Vector2 position,
                            const std::string& text,
                            const std::string& subtext,
                            Color color,
                            float fontSize,
                            float duration) {
    if (popupCount_ >= kMaxPopups) {
        for (int index = 0; index + 1 < kMaxPopups; ++index) {
            popups_[index] = popups_[index + 1];
        }
        popupCount_ = kMaxPopups - 1;
    }

    FloatingPopup popup;
    popup.pos = position;

    float horizontalDrift = RandRange(-10.0f, 10.0f);
    popup.vel = {horizontalDrift, -48.0f};

    popup.text = text;
    popup.subtext = subtext;
    popup.life = duration;
    popup.maxLife = duration;
    popup.fontSize = fontSize;
    popup.color = color;

    popups_[popupCount_] = popup;
    ++popupCount_;
}

// ============================================================================
// Per-Frame Simulation Update
// ============================================================================

// Advances all timers, physics, and animations by `deltaSeconds`, and compacts
// each fixed-size array by removing effects whose lifetime has reached zero.
void VfxManager::Update(float deltaSeconds) {
    if (deltaSeconds <= 0.0f) {
        return;
    }

    // Cool down camera shake, weapon kick, and screen-flash timers.
    shakePixels_ = ClampFloat(shakePixels_ - deltaSeconds * 28.0f, 0.0f, 10.0f);
    hitmarkerTimer_ = ClampFloat(hitmarkerTimer_ - deltaSeconds, 0.0f, 1.0f);
    weaponKick_ = ClampFloat(weaponKick_ - deltaSeconds * 6.5f, 0.0f, 1.0f);
    muzzleFlash_ = ClampFloat(muzzleFlash_ - deltaSeconds, 0.0f, 1.0f);
    redFlashTimer_ = ClampFloat(redFlashTimer_ - deltaSeconds, 0.0f, 1.0f);
    goldFlashTimer_ = ClampFloat(goldFlashTimer_ - deltaSeconds, 0.0f, 1.0f);

    // 1. Update particles and keep only the ones that are still alive.
    int aliveParticles = 0;
    for (int index = 0; index < particleCount_; ++index) {
        Particle& particle = particles_[index];
        particle.life -= deltaSeconds;

        if (particle.life <= 0.0f) {
            continue;
        }

        particle.vel.y += particle.gravity * deltaSeconds;
        particle.pos.x += particle.vel.x * deltaSeconds;
        particle.pos.y += particle.vel.y * deltaSeconds;
        particle.rotation += particle.spin * deltaSeconds;

        if (aliveParticles != index) {
            particles_[aliveParticles] = particle;
        }
        ++aliveParticles;
    }
    particleCount_ = aliveParticles;

    // 2. Update floating popups so they rise smoothly and gently slow down.
    int alivePopups = 0;
    for (int index = 0; index < popupCount_; ++index) {
        FloatingPopup& popup = popups_[index];
        popup.life -= deltaSeconds;

        if (popup.life <= 0.0f) {
            continue;
        }

        popup.pos.x += popup.vel.x * deltaSeconds;
        popup.pos.y += popup.vel.y * deltaSeconds;

        float verticalDamping = ClampFloat(1.0f - deltaSeconds * 2.2f, 0.0f, 1.0f);
        popup.vel.y *= verticalDamping;

        if (alivePopups != index) {
            popups_[alivePopups] = popup;
        }
        ++alivePopups;
    }
    popupCount_ = alivePopups;

    // 3. Update ejected shell casings with gravity and a single bench bounce.
    int aliveShells = 0;
    for (int index = 0; index < shellCount_; ++index) {
        ShellCasing& shell = shells_[index];
        shell.life -= deltaSeconds;

        if (shell.life <= 0.0f) {
            continue;
        }

        shell.vel.y += 980.0f * deltaSeconds;
        shell.pos.x += shell.vel.x * deltaSeconds;
        shell.pos.y += shell.vel.y * deltaSeconds;
        shell.angle += shell.spin * deltaSeconds;

        // Bounce once when the shell reaches the shooting bench at y = 656.
        if (!shell.bounced && shell.pos.y >= 656.0f) {
            shell.pos.y = 656.0f;
            shell.vel.y *= -0.42f;
            shell.vel.x *= 0.72f;
            shell.spin *= 0.65f;
            shell.bounced = true;
        }

        if (aliveShells != index) {
            shells_[aliveShells] = shell;
        }
        ++aliveShells;
    }
    shellCount_ = aliveShells;

    // 4. Expand shockwave rings using a fast-start, smooth-finish ease-out curve.
    int aliveShockwaves = 0;
    for (int index = 0; index < shockwaveCount_; ++index) {
        Shockwave& wave = shockwaves_[index];
        wave.life -= deltaSeconds;

        if (wave.life <= 0.0f) {
            continue;
        }

        float lifeFraction = ClampFloat(wave.life / wave.maxLife, 0.0f, 1.0f);
        float progress = 1.0f - lifeFraction;
        float remaining = 1.0f - progress;
        float easedProgress = 1.0f - remaining * remaining;
        wave.radius = 12.0f + (wave.maxRadius - 12.0f) * easedProgress;

        if (aliveShockwaves != index) {
            shockwaves_[aliveShockwaves] = wave;
        }
        ++aliveShockwaves;
    }
    shockwaveCount_ = aliveShockwaves;
}

// ============================================================================
// Render Queries (Camera Shake & Fade Alphas)
// ============================================================================

// Computes a high-frequency X/Y pixel offset for camera shake based on the
// total elapsed time. Returns {0, 0} when shake has settled.
Vector2 VfxManager::ShakeOffset(float elapsed) const {
    if (shakePixels_ <= 0.05f) {
        return {0.0f, 0.0f};
    }

    float offsetX = std::sin(elapsed * 191.0f) * shakePixels_;
    float offsetY = std::cos(elapsed * 227.0f) * shakePixels_ * 0.75f;
    return {offsetX, offsetY};
}

// Returns the current opacity (0.0 to 1.0) of the crosshair hitmarker.
float VfxManager::HitmarkerAlpha() const {
    if (hitmarkerTimer_ <= 0.0f) {
        return 0.0f;
    }
    return ClampFloat(hitmarkerTimer_ / 0.14f, 0.0f, 1.0f);
}

// Returns the current opacity (0.0 to 1.0) of the red edge-of-screen alert flash.
float VfxManager::RedFlashAlpha() const {
    if (redFlashTimer_ <= 0.0f) {
        return 0.0f;
    }
    return ClampFloat(redFlashTimer_ / 0.35f, 0.0f, 1.0f);
}

// Returns the current opacity (0.0 to 1.0) of the gold edge-of-screen reward flash.
float VfxManager::GoldFlashAlpha() const {
    if (goldFlashTimer_ <= 0.0f) {
        return 0.0f;
    }
    return ClampFloat(goldFlashTimer_ / 0.30f, 0.0f, 1.0f);
}

}  // namespace sr
