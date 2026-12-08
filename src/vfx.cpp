#include "vfx.hpp"

#include <algorithm>
#include <cmath>

namespace sr {

void VfxManager::Clear() {
    particles_.clear();
    popups_.clear();
    shells_.clear();
    shakePixels_ = 0.0f;
    hitmarkerTimer_ = 0.0f;
    hitmarkerGold_ = false;
    weaponKick_ = 0.0f;
    muzzleFlash_ = 0.0f;
}

float VfxManager::RandRange(float lo, float hi) {
    std::uint32_t x = rng_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_ = x;
    return lo + (hi - lo) * (static_cast<float>(x >> 8) * (1.0f / 16777216.0f));
}

void VfxManager::AddShake(float pixels) {
    shakePixels_ = std::min(10.0f, std::max(shakePixels_, pixels));
}

void VfxManager::TriggerHitmarker(bool bullseye, bool bonus) {
    hitmarkerTimer_ = (bullseye || bonus) ? 0.22f : 0.14f;
    hitmarkerGold_ = bullseye || bonus;
}

void VfxManager::TriggerWeaponKick(float kickAmount, bool isShotgun) {
    weaponKick_ = std::min(1.0f, weaponKick_ + kickAmount);
    muzzleFlash_ = 0.075f;

    ShellCasing shell{};
    shell.pos = {1042.0f, 616.0f};
    shell.vel = {RandRange(130.0f, 235.0f), RandRange(-290.0f, -195.0f)};
    shell.angle = RandRange(0.0f, 360.0f);
    shell.spin = RandRange(360.0f, 780.0f);
    shell.life = 0.95f;
    shell.maxLife = 0.95f;
    shell.isShotgunShell = isShotgun;
    if (shells_.size() < 32) shells_.push_back(shell);
}

void VfxManager::SpawnHitBurst(Vector2 pos, bool bullseye, bool bonus) {
    const int count = bonus ? 22 : (bullseye ? 16 : 9);
    for (int i = 0; i < count && particles_.size() < 240; ++i) {
        const float angle = RandRange(0.0f, 6.2831853f);
        const float speed = RandRange(55.0f, bonus ? 260.0f : 190.0f);
        Particle p{};
        p.pos = pos;
        p.vel = {std::cos(angle) * speed, std::sin(angle) * speed - RandRange(15.0f, 65.0f)};
        p.size = RandRange(2.2f, bonus ? 5.0f : 4.2f);
        p.maxLife = RandRange(0.28f, 0.58f);
        p.life = p.maxLife;
        p.gravity = 320.0f;
        p.rotation = RandRange(0.0f, 360.0f);
        p.spin = RandRange(-380.0f, 380.0f);
        p.isSquare = (i % 2 == 0);
        if (bonus) {
            p.color = (i % 3 == 0) ? Color{255, 215, 86, 255} : Color{245, 240, 225, 255};
        } else if (bullseye) {
            p.color = (i % 3 == 0) ? Color{244, 194, 56, 255} : Color{122, 223, 151, 255};
        } else {
            p.color = (i % 2 == 0) ? Color{245, 240, 225, 255} : Color{140, 224, 164, 255};
        }
        particles_.push_back(p);
    }
}

void VfxManager::SpawnMissDust(Vector2 pos) {
    for (int i = 0; i < 6 && particles_.size() < 240; ++i) {
        const float angle = RandRange(0.0f, 6.2831853f);
        const float speed = RandRange(22.0f, 88.0f);
        Particle p{};
        p.pos = pos;
        p.vel = {std::cos(angle) * speed, std::sin(angle) * speed - 18.0f};
        p.size = RandRange(2.0f, 4.0f);
        p.maxLife = RandRange(0.22f, 0.42f);
        p.life = p.maxLife;
        p.gravity = 120.0f;
        p.color = (i % 2 == 0) ? Color{244, 143, 66, 210} : Color{169, 179, 190, 170};
        particles_.push_back(p);
    }
}

void VfxManager::SpawnMuzzleSmoke(Vector2 pos) {
    for (int i = 0; i < 4 && particles_.size() < 240; ++i) {
        Particle p{};
        p.pos = {pos.x + RandRange(-8.0f, 8.0f), pos.y + RandRange(-6.0f, 6.0f)};
        p.vel = {RandRange(-18.0f, 24.0f), RandRange(-55.0f, -25.0f)};
        p.size = RandRange(5.0f, 11.0f);
        p.maxLife = RandRange(0.35f, 0.60f);
        p.life = p.maxLife;
        p.gravity = -20.0f;
        p.color = Color{215, 220, 226, 95};
        particles_.push_back(p);
    }
}

void VfxManager::SpawnPopup(Vector2 pos, std::string text, std::string subtext,
                            Color color, float fontSize, float duration) {
    FloatingPopup popup{};
    popup.pos = pos;
    popup.vel = {RandRange(-10.0f, 10.0f), -48.0f};
    popup.text = std::move(text);
    popup.subtext = std::move(subtext);
    popup.life = duration;
    popup.maxLife = duration;
    popup.fontSize = fontSize;
    popup.color = color;
    if (popups_.size() >= 28) popups_.erase(popups_.begin());
    popups_.push_back(std::move(popup));
}

void VfxManager::Update(float dt) {
    if (dt <= 0.0f) return;

    shakePixels_ = std::max(0.0f, shakePixels_ - dt * 28.0f);
    hitmarkerTimer_ = std::max(0.0f, hitmarkerTimer_ - dt);
    weaponKick_ = std::max(0.0f, weaponKick_ - dt * 6.5f);
    muzzleFlash_ = std::max(0.0f, muzzleFlash_ - dt);

    for (Particle& p : particles_) {
        p.life -= dt;
        p.vel.y += p.gravity * dt;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.rotation += p.spin * dt;
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
        [](const Particle& p) { return p.life <= 0.0f; }), particles_.end());

    for (FloatingPopup& f : popups_) {
        f.life -= dt;
        f.pos.x += f.vel.x * dt;
        f.pos.y += f.vel.y * dt;
        f.vel.y *= std::max(0.0f, 1.0f - dt * 2.2f);
    }
    popups_.erase(std::remove_if(popups_.begin(), popups_.end(),
        [](const FloatingPopup& f) { return f.life <= 0.0f; }), popups_.end());

    for (ShellCasing& s : shells_) {
        s.life -= dt;
        s.vel.y += 980.0f * dt;
        s.pos.x += s.vel.x * dt;
        s.pos.y += s.vel.y * dt;
        s.angle += s.spin * dt;
        if (!s.bounced && s.pos.y >= 656.0f) {
            s.pos.y = 656.0f;
            s.vel.y = -s.vel.y * 0.42f;
            s.vel.x *= 0.72f;
            s.spin *= 0.65f;
            s.bounced = true;
        }
    }
    shells_.erase(std::remove_if(shells_.begin(), shells_.end(),
        [](const ShellCasing& s) { return s.life <= 0.0f; }), shells_.end());
}

Vector2 VfxManager::ShakeOffset(float elapsed) const noexcept {
    if (shakePixels_ <= 0.05f) return {0.0f, 0.0f};
    return {
        std::sin(elapsed * 191.0f) * shakePixels_,
        std::cos(elapsed * 227.0f) * shakePixels_ * 0.75f
    };
}

float VfxManager::HitmarkerAlpha() const noexcept {
    if (hitmarkerTimer_ <= 0.0f) return 0.0f;
    return std::clamp(hitmarkerTimer_ / 0.14f, 0.0f, 1.0f);
}

}  // namespace sr
