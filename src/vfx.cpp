#include "vfx.hpp"
#include "range_model.hpp"

#include <cmath>
#include <cstdint>

namespace sr {

void VfxManager::Clear() {
    particleCount_ = popupCount_ = shellCount_ = 0;
    shakePixels_ = hitmarkerTimer_ = weaponKick_ = muzzleFlash_ = 0.0f;
    hitmarkerGold_ = false;
}

float VfxManager::RandRange(float lo, float hi) {
    std::uint32_t x = rng_;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rng_ = x;
    return lo + (hi - lo) * (static_cast<float>(x >> 8) * (1.0f / 16777216.0f));
}

void VfxManager::AddShake(float pixels) {
    shakePixels_ = ClampFloat((pixels > shakePixels_) ? pixels : shakePixels_, 0.0f, 10.0f);
}

void VfxManager::TriggerHitmarker(bool bullseye, bool bonus) {
    hitmarkerTimer_ = (bullseye || bonus) ? 0.22f : 0.14f;
    hitmarkerGold_ = bullseye || bonus;
}

void VfxManager::TriggerWeaponKick(float kickAmount, bool isShotgun) {
    weaponKick_ = ClampFloat(weaponKick_ + kickAmount, 0.0f, 1.0f);
    muzzleFlash_ = 0.075f;
    if (shellCount_ < kMaxShells) {
        ShellCasing s;
        s.pos = {1042.0f, 616.0f};
        s.vel = {RandRange(130.0f, 235.0f), RandRange(-290.0f, -195.0f)};
        s.angle = RandRange(0.0f, 360.0f);
        s.spin = RandRange(360.0f, 780.0f);
        s.life = s.maxLife = 0.95f;
        s.isShotgunShell = isShotgun;
        shells_[shellCount_++] = s;
    }
}

void VfxManager::SpawnHitBurst(Vector2 pos, bool bullseye, bool bonus) {
    int count = bonus ? 22 : (bullseye ? 16 : 9);
    for (int i = 0; i < count && particleCount_ < kMaxParticles; ++i) {
        float a = RandRange(0.0f, 6.2831853f), spd = RandRange(55.0f, bonus ? 260.0f : 190.0f);
        Particle p;
        p.pos = pos;
        p.vel = {std::cos(a) * spd, std::sin(a) * spd - RandRange(15.0f, 65.0f)};
        p.size = RandRange(2.2f, bonus ? 5.0f : 4.2f);
        p.life = p.maxLife = RandRange(0.28f, 0.58f);
        p.gravity = 320.0f; p.rotation = RandRange(0.0f, 360.0f); p.spin = RandRange(-380.0f, 380.0f);
        p.isSquare = (i % 2 == 0);
        if (bonus) p.color = (i % 3 == 0) ? Color{255, 215, 86, 255} : Color{245, 240, 225, 255};
        else if (bullseye) p.color = (i % 3 == 0) ? Color{244, 194, 56, 255} : Color{122, 223, 151, 255};
        else p.color = (i % 2 == 0) ? Color{245, 240, 225, 255} : Color{140, 224, 164, 255};
        particles_[particleCount_++] = p;
    }
}

void VfxManager::SpawnMissDust(Vector2 pos) {
    for (int i = 0; i < 6 && particleCount_ < kMaxParticles; ++i) {
        float a = RandRange(0.0f, 6.2831853f), spd = RandRange(22.0f, 88.0f);
        Particle p;
        p.pos = pos; p.vel = {std::cos(a) * spd, std::sin(a) * spd - 18.0f};
        p.size = RandRange(2.0f, 4.0f); p.life = p.maxLife = RandRange(0.22f, 0.42f);
        p.gravity = 120.0f;
        p.color = (i % 2 == 0) ? Color{244, 143, 66, 210} : Color{169, 179, 190, 170};
        particles_[particleCount_++] = p;
    }
}

void VfxManager::SpawnMuzzleSmoke(Vector2 pos) {
    for (int i = 0; i < 4 && particleCount_ < kMaxParticles; ++i) {
        Particle p;
        p.pos = {pos.x + RandRange(-8.0f, 8.0f), pos.y + RandRange(-6.0f, 6.0f)};
        p.vel = {RandRange(-18.0f, 24.0f), RandRange(-55.0f, -25.0f)};
        p.size = RandRange(5.0f, 11.0f); p.life = p.maxLife = RandRange(0.35f, 0.60f);
        p.gravity = -20.0f; p.color = Color{215, 220, 226, 95};
        particles_[particleCount_++] = p;
    }
}

void VfxManager::SpawnPopup(Vector2 pos, const std::string& text, const std::string& subtext,
                            Color color, float fontSize, float duration) {
    if (popupCount_ >= kMaxPopups) {
        for (int i = 0; i + 1 < kMaxPopups; ++i) popups_[i] = popups_[i + 1];
        popupCount_ = kMaxPopups - 1;
    }
    FloatingPopup f;
    f.pos = pos; f.vel = {RandRange(-10.0f, 10.0f), -48.0f};
    f.text = text; f.subtext = subtext;
    f.life = f.maxLife = duration; f.fontSize = fontSize; f.color = color;
    popups_[popupCount_++] = f;
}

void VfxManager::Update(float dt) {
    if (dt <= 0.0f) return;
    shakePixels_ = ClampFloat(shakePixels_ - dt * 28.0f, 0.0f, 10.0f);
    hitmarkerTimer_ = ClampFloat(hitmarkerTimer_ - dt, 0.0f, 1.0f);
    weaponKick_ = ClampFloat(weaponKick_ - dt * 6.5f, 0.0f, 1.0f);
    muzzleFlash_ = ClampFloat(muzzleFlash_ - dt, 0.0f, 1.0f);

    int wp = 0;
    for (int i = 0; i < particleCount_; ++i) {
        Particle& p = particles_[i];
        p.life -= dt;
        if (p.life <= 0.0f) continue;
        p.vel.y += p.gravity * dt; p.pos.x += p.vel.x * dt; p.pos.y += p.vel.y * dt; p.rotation += p.spin * dt;
        if (wp != i) particles_[wp] = p;
        ++wp;
    }
    particleCount_ = wp;

    int wf = 0;
    for (int i = 0; i < popupCount_; ++i) {
        FloatingPopup& f = popups_[i];
        f.life -= dt;
        if (f.life <= 0.0f) continue;
        f.pos.x += f.vel.x * dt; f.pos.y += f.vel.y * dt;
        f.vel.y *= ClampFloat(1.0f - dt * 2.2f, 0.0f, 1.0f);
        if (wf != i) popups_[wf] = f;
        ++wf;
    }
    popupCount_ = wf;

    int ws = 0;
    for (int i = 0; i < shellCount_; ++i) {
        ShellCasing& s = shells_[i];
        s.life -= dt;
        if (s.life <= 0.0f) continue;
        s.vel.y += 980.0f * dt; s.pos.x += s.vel.x * dt; s.pos.y += s.vel.y * dt; s.angle += s.spin * dt;
        if (!s.bounced && s.pos.y >= 656.0f) {
            s.pos.y = 656.0f; s.vel.y *= -0.42f; s.vel.x *= 0.72f; s.spin *= 0.65f; s.bounced = true;
        }
        if (ws != i) shells_[ws] = s;
        ++ws;
    }
    shellCount_ = ws;
}

Vector2 VfxManager::ShakeOffset(float elapsed) const {
    if (shakePixels_ <= 0.05f) return {0.0f, 0.0f};
    return {std::sin(elapsed * 191.0f) * shakePixels_, std::cos(elapsed * 227.0f) * shakePixels_ * 0.75f};
}

float VfxManager::HitmarkerAlpha() const {
    return (hitmarkerTimer_ <= 0.0f) ? 0.0f : ClampFloat(hitmarkerTimer_ / 0.14f, 0.0f, 1.0f);
}

}  // namespace sr
