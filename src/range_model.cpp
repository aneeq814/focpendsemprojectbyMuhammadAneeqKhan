#include "range_model.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>

namespace sr {

const std::array<Gun, kGunCount> kGuns = {{
    {
        "P9 Sidearm",
        "Calm semi-auto sidearm. Forgiving and steady.",
        "Calm semi-auto sidearm.\nForgiving and steady.",
        "BALANCED",
        FireMode::SemiAutomatic,
        1.0f, 0.55f, 15, 0.85f, 0.65f, 1,
        1.15f, 0.14f, 0.95f, 2.2f
    },
    {
        "SMG-9",
        "Very fast automatic. Spray and pray at close range.",
        "Very fast automatic. Spray and\npray at close range.",
        "HIGH ROF",
        FireMode::Automatic,
        1.0f, 0.40f, 32, 0.72f, 0.90f, 1,
        1.40f, 0.16f, 0.85f, 2.6f
    },
    {
        "AR-7 Carbine",
        "Automatic carbine. Fast, but it climbs as you spray.",
        "Automatic carbine. Fast, but it\nclimbs as you spray.",
        "VERSATILE",
        FireMode::Automatic,
        1.1f, 0.80f, 30, 0.78f, 0.85f, 1,
        1.55f, 0.22f, 0.80f, 3.4f
    },
    {
        "SG-12 Scatter",
        "Pump scattergun. One pull throws a wide pattern.",
        "Pump scattergun. One pull\nthrows a wide pattern.",
        "SCATTER x5",
        FireMode::SemiAutomatic,
        1.1f, 0.35f, 8, 0.25f, 0.25f, 5,
        1.70f, 0.34f, 0.75f, 6.2f
    },
    {
        "MK-2 DMR",
        "Slow, precise marksman rifle. Hits count double.",
        "Slow, precise marksman rifle.\nHits count double.",
        "MARKSMAN 2x",
        FireMode::SemiAutomatic,
        2.0f, 0.95f, 10, 0.92f, 0.35f, 1,
        1.50f, 0.20f, 0.90f, 4.4f
    },
    {
        "JF-40 Revolver",
        "Heavy hand cannon. Slow to fire, huge score per hit.",
        "Heavy hand cannon. Slow to\nfire, huge score per hit.",
        "MAGNUM 2.5x",
        FireMode::SemiAutomatic,
        2.5f, 0.75f, 6, 0.88f, 0.28f, 1,
        1.65f, 0.30f, 0.82f, 6.8f
    }
}};

const std::array<std::string_view, kTermCount> kTermsTitles = {{
    "Prototype & Non-Certification Notice",
    "Abstract Simulation Scope",
    "Boundary & Lane Discipline",
    "Session Timer Compliance",
    "Provisional Scoring Threshold"
}};

const std::array<std::string_view, kTermCount> kTermsText = {{
    "I understand this application is a preliminary software prototype and not a certified evaluation or licensing examination.",
    "I acknowledge that this simulation models abstract target-interaction mechanics only and does not represent real-world equipment handling or ballistics.",
    "I will keep cursor interactions confined to active target lanes and begin only after the session timer activates.",
    "I will cease clicking immediately once the countdown timer reaches 0.0s and the session concludes.",
    "I understand that all scores, accuracy metrics, and pass/review indicators are provisional and subject to external review."
}};

DrillConfig GetDrillConfig(DrillMode mode) noexcept {
    switch (mode) {
        case DrillMode::Evaluation:
            return {DrillMode::Evaluation, "STANDARD EVALUATION", "EVALUATION (60s)",
                    "60-second official qualification  |  1,000 pts to pass",
                    kEvaluationSeconds, kPassScore, 46.0f, 62.0f, 0.70f, 1.30f, 0.20f, 1.0f, false};
        case DrillMode::RapidDrill:
            return {DrillMode::RapidDrill, "RAPID DRILL", "RAPID (60s)",
                    "60-second high-tempo sprint  |  400 pts to pass",
                    kRapidSeconds, kRapidPassScore, 44.0f, 58.0f, 0.45f, 0.85f, 0.25f, 1.15f, false};
        case DrillMode::PrecisionGauntlet:
            return {DrillMode::PrecisionGauntlet, "PRECISION GAUNTLET", "PRECISION (90s)",
                    "90-second compact targets  |  700 pts to pass",
                    kPrecisionSeconds, kPrecisionPassScore, 34.0f, 48.0f, 0.58f, 1.05f, 0.30f, 1.28f, false};
        case DrillMode::FreePractice:
            return {DrillMode::FreePractice, "FREE PRACTICE", "FREE PRACTICE",
                    "Untimed open bay  |  1-6 switch weapons  |  Enter finishes",
                    kEvaluationSeconds, kPassScore, 46.0f, 62.0f, 0.65f, 1.20f, 0.22f, 1.0f, true};
    }
    return GetDrillConfig(DrillMode::Evaluation);
}

bool IsInsideFiringArea(float x, float y) noexcept {
    return std::isfinite(x) && std::isfinite(y) &&
           x >= 0.0f && x < static_cast<float>(kScreenWidth) &&
           y > static_cast<float>(kTopBarHeight) &&
           y < static_cast<float>(kScreenHeight - kBottomBarHeight);
}

bool IsInsideHeadshotZone(const Target& target, float x, float y) noexcept {
    if (!std::isfinite(x) || !std::isfinite(y) || target.radius <= 0.0f) {
        return false;
    }
    const float headCenterY = target.y + target.radius * kTargetHeadOffsetYRatio;
    const float rx = target.radius * kTargetHeadRadiusXRatio;
    const float ry = target.radius * kTargetHeadRadiusYRatio;
    const float nx = (x - target.x) / rx;
    const float ny = (y - headCenterY) / ry;
    return (nx * nx + ny * ny) <= 1.0f;
}

bool IsInsideTargetHitbox(const Target& target, float x, float y) noexcept {
    if (!std::isfinite(x) || !std::isfinite(y) || target.radius <= 0.0f) {
        return false;
    }
    return IsInsideHeadshotZone(target, x, y) ||
           std::hypot(x - target.x, y - target.y) <= target.radius;
}

int CalculateRingScore(float distance, float radius) noexcept {
    if (!std::isfinite(distance) || !std::isfinite(radius) ||
        radius <= 0.0f || distance < 0.0f || distance > radius) {
        return 0;
    }
    for (int score = 5; score >= 1; --score) {
        if (distance <= radius * static_cast<float>(6 - score) / 5.0f) {
            return score;
        }
    }
    return 1;
}

int CalculatePoints(int ringScore, bool bonus, float multiplier, bool headshot) noexcept {
    const float points = static_cast<float>(ringScore) *
                         (bonus ? static_cast<float>(kBonusMultiplier) : 1.0f) *
                         (headshot ? static_cast<float>(kHeadshotMultiplier) : 1.0f) *
                         multiplier;
    return static_cast<int>(std::floor(points + 0.5f));
}

std::string_view DetermineRank(int score, int passScore) noexcept {
    const float scale = passScore > 0
        ? static_cast<float>(passScore) / static_cast<float>(kPassScore)
        : 1.0f;
    if (score >= static_cast<int>(std::lround(static_cast<float>(kRankExpert) * scale))) {
        return "Expert";
    }
    if (score >= static_cast<int>(std::lround(static_cast<float>(kRankSharpshooter) * scale))) {
        return "Sharpshooter";
    }
    if (score >= static_cast<int>(std::lround(static_cast<float>(kRankMarksman) * scale))) {
        return "Marksman";
    }
    return "Recruit";
}

bool HasPlayerName(std::string_view name) noexcept {
    return std::any_of(name.begin(), name.end(), [](unsigned char c) {
        return !std::isspace(c);
    });
}

std::string TrimWhitespace(std::string_view text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return std::string(text.substr(begin, end - begin));
}

bool AllTermsChecked(const std::array<bool, kTermCount>& checked) noexcept {
    return std::all_of(checked.begin(), checked.end(), [](bool v) { return v; });
}

Session::Session() {
    Dispose();
}

void Session::Dispose() {
    mode_ = DrillMode::Evaluation;
    isFreePractice_ = false;
    finished_ = false;
    storageError_ = false;
    timeLeft_ = kEvaluationSeconds;
    elapsed_ = 0.0f;
    spawnTimer_ = 0.15f;
    fireCooldown_ = 0.0f;
    recoilBloom_ = 0.0f;
    ammoInMag_ = 15;
    magCapacity_ = 15;
    isReloading_ = false;
    reloadTimer_ = 0.0f;
    reloadDuration_ = 1.2f;
    rngState_ = 0x6d2b79f5u;
    targets_.fill(Target{});
    shots_.clear();
    shots_.shrink_to_fit();
    shotsFired_ = 0;
    hits_ = 0;
    misses_ = 0;
    bullseyes_ = 0;
    headshots_ = 0;
    bonusHits_ = 0;
    expiredTargets_ = 0;
    totalPoints_ = 0;
    currentStreak_ = 0;
    bestStreak_ = 0;
    fastestHit_ = -1.0f;
    reactionTimeSum_ = 0.0;
    reactionTimeSamples_ = 0;
    bestShotIndex_.reset();
}

void Session::Start(DrillMode mode, const Gun& gun, std::uint32_t seed) {
    const bool keepInfinite = infiniteAmmo_;
    Dispose();
    infiniteAmmo_ = keepInfinite;
    mode_ = mode;
    const DrillConfig cfg = GetDrillConfig(mode);
    isFreePractice_ = cfg.untimed;
    timeLeft_ = cfg.durationSeconds;
    spawnTimer_ = 0.15f;
    rngState_ = seed != 0u ? seed : 0x6d2b79f5u;
    ammoInMag_ = gun.ammoCapacity;
    magCapacity_ = gun.ammoCapacity;
    reloadDuration_ = gun.reloadSeconds;
    shots_.reserve(256);
}

void Session::Start(bool practice, const Gun& gun, std::uint32_t seed) {
    Start(practice ? DrillMode::FreePractice : DrillMode::Evaluation, gun, seed);
}

void Session::SwitchWeapon(const Gun& gun) {
    ammoInMag_ = gun.ammoCapacity;
    magCapacity_ = gun.ammoCapacity;
    reloadDuration_ = gun.reloadSeconds;
    isReloading_ = false;
    reloadTimer_ = 0.0f;
    fireCooldown_ = 0.0f;
    recoilBloom_ = 0.0f;
}

void Session::Abort() {
    Dispose();
}

float Session::RandomUnit() {
    std::uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return static_cast<float>(x >> 8) * (1.0f / 16777216.0f);
}

float Session::RandomBetween(float low, float high) {
    return low + (high - low) * RandomUnit();
}

void Session::SteerBonus(Target& target) {
    const DrillConfig cfg = GetDrillConfig(mode_);
    const float angle = RandomBetween(0.0f, 6.28318530718f);
    const float speed = RandomBetween(170.0f, 285.0f) * cfg.bonusSpeedScale;
    target.vx = std::cos(angle) * speed;
    target.vy = std::sin(angle) * speed;
    target.steeringTimer = RandomBetween(0.18f, 0.42f);
}

bool Session::SpawnTarget() {
    if (finished_) return false;
    auto it = std::find_if(targets_.begin(), targets_.end(),
                           [](const Target& t) { return !t.active; });
    if (it == targets_.end()) return false;

    const DrillConfig cfg = GetDrillConfig(mode_);
    Target candidate{};
    candidate.active = true;
    candidate.isBonus = RandomUnit() < cfg.bonusProbability;
    candidate.radius = candidate.isBonus
        ? (mode_ == DrillMode::PrecisionGauntlet ? 34.0f : 40.0f)
        : RandomBetween(cfg.minRadius, cfg.maxRadius);
    candidate.maxLifetime = mode_ == DrillMode::PrecisionGauntlet ? 3.9f : 4.5f;
    candidate.timeRemaining = candidate.maxLifetime;
    candidate.spawnProgress = 0.0f;

    int attempt = 0;
    for (; attempt < 24; ++attempt) {
        bool overlaps = false;
        const float padding = candidate.radius + 12.0f;
        candidate.x = RandomBetween(kLaneLeft + padding, kLaneRight - padding);
        candidate.y = RandomBetween(kLaneTop + padding + 14.0f, kLaneBottom - padding);
        for (const Target& other : targets_) {
            if (!other.active) continue;
            const float separation = candidate.radius + other.radius + 24.0f;
            if (std::fabs(other.x - candidate.x) < separation &&
                std::fabs(other.y - candidate.y) < separation) {
                overlaps = true;
                break;
            }
        }
        if (!overlaps) break;
    }
    if (attempt == 24) return false;

    if (candidate.isBonus) {
        SteerBonus(candidate);
    }
    *it = candidate;
    return true;
}

UpdateEvents Session::Update(float dt, const Gun& gun) {
    UpdateEvents events{};
    if (finished_ || !std::isfinite(dt) || dt <= 0.0f) return events;

    if (!isFreePractice_ && dt >= timeLeft_) {
        elapsed_ += timeLeft_;
        timeLeft_ = 0.0f;
        finished_ = true;
        events.sessionEnded = true;
        return events;
    }

    const int prevWholeSec = static_cast<int>(std::ceil(timeLeft_));
    elapsed_ += dt;
    if (!isFreePractice_) {
        timeLeft_ -= dt;
        const int currWholeSec = static_cast<int>(std::ceil(timeLeft_));
        if (currWholeSec < prevWholeSec && currWholeSec <= 10 && currWholeSec >= 1) {
            events.countdownTickSecond = currWholeSec;
        }
    }

    fireCooldown_ = std::max(0.0f, fireCooldown_ - dt);
    recoilBloom_ = std::max(0.0f, recoilBloom_ - gun.recoilRecovery * dt);

    if (isReloading_) {
        reloadTimer_ -= dt;
        if (reloadTimer_ <= 0.0f) {
            isReloading_ = false;
            reloadTimer_ = 0.0f;
            ammoInMag_ = magCapacity_;
            events.reloadCompleted = true;
        }
    }

    for (Target& target : targets_) {
        if (!target.active) continue;
        target.spawnProgress = std::min(1.0f, target.spawnProgress + dt / 0.16f);

        if (target.isHit) {
            target.hitDisplayTimer = std::max(0.0f, target.hitDisplayTimer - dt);
            if (target.hitDisplayTimer <= 0.000001f) {
                target.active = false;
            }
            continue;
        }

        target.timeRemaining -= dt;
        if (target.timeRemaining <= 0.0f) {
            target.active = false;
            if (expiredTargets_ < std::numeric_limits<int>::max()) {
                ++expiredTargets_;
            }
            continue;
        }

        if (target.isBonus) {
            target.steeringTimer -= dt;
            if (target.steeringTimer <= 0.0f) {
                SteerBonus(target);
            }
            target.x += target.vx * dt;
            target.y += target.vy * dt;
            target.radius = std::max(22.0f, target.radius - 4.0f * dt);
            const float padding = target.radius + 12.0f;
            if (target.x < kLaneLeft + padding || target.x > kLaneRight - padding) {
                target.vx = -target.vx;
            }
            if (target.y < kLaneTop + padding + 14.0f || target.y > kLaneBottom - padding) {
                target.vy = -target.vy;
            }
            target.x = std::clamp(target.x, kLaneLeft + padding, kLaneRight - padding);
            target.y = std::clamp(target.y, kLaneTop + padding + 14.0f, kLaneBottom - padding);
        }
    }

    const DrillConfig cfg = GetDrillConfig(mode_);
    spawnTimer_ -= dt;
    if (spawnTimer_ <= 0.0f) {
        SpawnTarget();
        spawnTimer_ = RandomBetween(cfg.spawnMin, cfg.spawnMax);
    }

    return events;
}

bool Session::StartReload(const Gun& gun) {
    if (finished_ || infiniteAmmo_ || isReloading_ || ammoInMag_ >= magCapacity_) {
        return false;
    }
    isReloading_ = true;
    reloadDuration_ = gun.reloadSeconds;
    reloadTimer_ = gun.reloadSeconds;
    return true;
}

ShotRecord Session::ResolveImpact(const Gun& gun, float x, float y, TriggerOutcome* outcome) {
    ShotRecord record{};
    record.x = x;
    record.y = y;
    record.reactionTime = -1.0f;

    Target* hit = nullptr;
    Target* nearest = nullptr;
    float nearestDistance = std::numeric_limits<float>::max();

    for (int i = static_cast<int>(kMaxTargets) - 1; i >= 0; --i) {
        Target& target = targets_[static_cast<std::size_t>(i)];
        if (!target.active) continue;
        const float dx = x - target.x;
        const float dy = y - target.y;
        const float distance = std::hypot(dx, dy);
        const float headDy = y - (target.y + target.radius * kTargetHeadOffsetYRatio);
        const float effectiveDist = std::min(distance, std::hypot(dx, headDy));
        if (effectiveDist < nearestDistance) {
            nearest = &target;
            nearestDistance = effectiveDist;
        }
        if (!target.isHit) {
            if (IsInsideHeadshotZone(target, x, y)) {
                hit = &target;
                record.isHeadshot = true;
                record.ringScore = 5;
                break;
            }
            if (distance <= target.radius) {
                hit = &target;
                record.ringScore = CalculateRingScore(distance, target.radius);
                break;
            }
        }
    }

    if (hit != nullptr) {
        record.isHit = true;
        record.isBonus = hit->isBonus;
        record.points = CalculatePoints(record.ringScore, hit->isBonus, gun.scoreMultiplier, record.isHeadshot);
        record.reactionTime = std::max(0.0f, hit->maxLifetime - hit->timeRemaining);
        record.relX = x - hit->x;
        record.relY = y - hit->y;
        record.referenceRadius = hit->radius;

        hit->isHit = true;
        hit->isHeadshot = record.isHeadshot;
        hit->hitDisplayTimer = kHitDisplaySeconds;
        hit->lastPointsEarned = record.points;
        hit->lastRingScore = record.ringScore;
        hit->hitX = x;
        hit->hitY = y;

        ++hits_;
        if (record.ringScore == 5) ++bullseyes_;
        if (record.isHeadshot) ++headshots_;
        if (record.isBonus) ++bonusHits_;
        ++currentStreak_;
        if (currentStreak_ > bestStreak_) {
            bestStreak_ = currentStreak_;
        }
        if (fastestHit_ < 0.0f || record.reactionTime < fastestHit_) {
            fastestHit_ = record.reactionTime;
        }
        reactionTimeSum_ += static_cast<double>(record.reactionTime);
        ++reactionTimeSamples_;

        totalPoints_ += record.points;

        if (currentStreak_ > 0 && (currentStreak_ % kStreakMilestoneStep) == 0) {
            totalPoints_ += kStreakMilestoneBonus;
            if (outcome != nullptr) {
                outcome->streakMilestone = true;
                outcome->streakBonusAwarded += kStreakMilestoneBonus;
                outcome->pointsEarned += kStreakMilestoneBonus;
            }
        }

        const std::size_t thisIndex = shots_.size();
        if (!bestShotIndex_.has_value() ||
            record.points > shots_[*bestShotIndex_].points ||
            (record.points == shots_[*bestShotIndex_].points &&
             record.reactionTime < shots_[*bestShotIndex_].reactionTime)) {
            bestShotIndex_ = thisIndex;
        }

        if (outcome != nullptr) {
            ++outcome->hitsInShot;
            outcome->pointsEarned += record.points;
            outcome->highestRing = std::max(outcome->highestRing, record.ringScore);
            outcome->hitBonus = outcome->hitBonus || record.isBonus;
            outcome->hitBullseye = outcome->hitBullseye || (record.ringScore == 5);
            outcome->hitHeadshot = outcome->hitHeadshot || record.isHeadshot;
            outcome->hitCenterX = x;
            outcome->hitCenterY = y;
        }
    } else {
        ++misses_;
        currentStreak_ = 0;
        if (nearest != nullptr) {
            record.relX = x - nearest->x;
            record.relY = y - nearest->y;
            record.referenceRadius = nearest->radius;
        } else {
            record.relX = x - static_cast<float>(kScreenWidth) * 0.5f;
            record.relY = y - static_cast<float>(kTopBarHeight + kScreenHeight - kBottomBarHeight) * 0.5f;
            record.referenceRadius = 200.0f;
        }
        if (outcome != nullptr) {
            ++outcome->missesInShot;
        }
    }

    ++shotsFired_;
    shots_.push_back(record);
    return record;
}

bool Session::RecordImpact(const Gun& gun, float x, float y) {
    if (finished_ || !std::isfinite(x) || !std::isfinite(y)) return false;
    if (shotsFired_ >= std::numeric_limits<int>::max() - 5 ||
        totalPoints_ >= std::numeric_limits<int>::max() - 200) {
        storageError_ = true;
        return false;
    }
    ResolveImpact(gun, x, y, nullptr);
    return true;
}

float Session::CurrentSpreadPx(const Gun& gun) const noexcept {
    const float baseSpread = (1.0f - gun.accuracy) * 45.0f;
    const float bloomSpread = recoilBloom_ * 22.0f;
    return baseSpread + bloomSpread;
}

float Session::ReloadProgress() const noexcept {
    if (!isReloading_ || reloadDuration_ <= 0.0f) return 0.0f;
    return std::clamp(1.0f - reloadTimer_ / reloadDuration_, 0.0f, 1.0f);
}

TriggerOutcome Session::Trigger(const Gun& gun, float x, float y, bool pressed, bool held) {
    TriggerOutcome outcome{};
    const bool wantsFire = gun.IsAutomatic() ? held : pressed;
    if (finished_ || fireCooldown_ > 0.0f || !wantsFire || !IsInsideFiringArea(x, y)) {
        return outcome;
    }
    if (isReloading_) {
        if (pressed) outcome.dryFired = true;
        return outcome;
    }
    if (!infiniteAmmo_ && ammoInMag_ <= 0) {
        outcome.dryFired = true;
        outcome.reloadStarted = StartReload(gun);
        return outcome;
    }
    if (shotsFired_ >= std::numeric_limits<int>::max() - 5 ||
        totalPoints_ >= std::numeric_limits<int>::max() - 200) {
        storageError_ = true;
        return outcome;
    }

    outcome.fired = true;
    fireCooldown_ = 1.0f / (gun.fireRate * 8.0f);
    if (!infiniteAmmo_) {
        --ammoInMag_;
    }

    const float spread = CurrentSpreadPx(gun);
    outcome.pellets.reserve(static_cast<std::size_t>(gun.pelletsPerShot));
    for (int p = 0; p < gun.pelletsPerShot; ++p) {
        const float impactX = x + RandomBetween(-spread, spread);
        const float impactY = y + RandomBetween(-spread, spread);
        outcome.pellets.push_back(ResolveImpact(gun, impactX, impactY, &outcome));
    }

    recoilBloom_ = std::min(1.0f, recoilBloom_ + gun.recoilPerShot);

    if (!infiniteAmmo_ && ammoInMag_ == 0) {
        outcome.reloadStarted = StartReload(gun);
    }

    return outcome;
}

void Session::FinishPractice() {
    if (isFreePractice_) {
        finished_ = true;
    }
}

float Session::Accuracy() const noexcept {
    if (shotsFired_ <= 0) return -1.0f;
    return static_cast<float>(hits_) * 100.0f / static_cast<float>(shotsFired_);
}

float Session::AverageReactionTime() const noexcept {
    if (reactionTimeSamples_ <= 0) return -1.0f;
    return static_cast<float>(reactionTimeSum_ / static_cast<double>(reactionTimeSamples_));
}

int Session::PassScore() const noexcept {
    return GetDrillConfig(mode_).passScore;
}

bool Session::IsPassed() const noexcept {
    return totalPoints_ >= PassScore();
}

void RunHistory::Append(int score) {
    isNewBest_ = score > personalBestScore_;
    if (isNewBest_) {
        personalBestScore_ = score;
    }
    if (count_ < static_cast<int>(kHistoryLength)) {
        scores_[static_cast<std::size_t>(count_++)] = score;
    } else {
        for (std::size_t i = 0; i + 1 < kHistoryLength; ++i) {
            scores_[i] = scores_[i + 1];
        }
        scores_[kHistoryLength - 1] = score;
    }
    if (totalRunsCompleted_ < std::numeric_limits<unsigned long>::max()) {
        ++totalRunsCompleted_;
    }
}

bool RunHistory::SaveToFile(const std::string& path, std::string_view lastPlayerName,
                            bool musicMuted, bool sfxEnabled,
                            float masterVolume, float musicVolume, float sfxVolume,
                            bool infiniteAmmo) const {
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;
    out << "personal_best=" << personalBestScore_ << "\n";
    out << "total_runs=" << totalRunsCompleted_ << "\n";
    out << "count=" << count_ << "\n";
    out << "scores=";
    for (int i = 0; i < count_; ++i) {
        if (i > 0) out << ",";
        out << scores_[static_cast<std::size_t>(i)];
    }
    out << "\n";
    out << "player_name=" << lastPlayerName << "\n";
    out << "music_muted=" << (musicMuted ? 1 : 0) << "\n";
    out << "sfx_enabled=" << (sfxEnabled ? 1 : 0) << "\n";
    out << "master_volume=" << std::clamp(masterVolume, 0.0f, 1.0f) << "\n";
    out << "music_volume=" << std::clamp(musicVolume, 0.0f, 1.0f) << "\n";
    out << "sfx_volume=" << std::clamp(sfxVolume, 0.0f, 1.0f) << "\n";
    out << "infinite_ammo=" << (infiniteAmmo ? 1 : 0) << "\n";
    return out.good();
}

bool RunHistory::LoadFromFile(const std::string& path, std::string& lastPlayerNameOut,
                              bool& musicMutedOut, bool& sfxEnabledOut,
                              float* masterVolumeOut, float* musicVolumeOut,
                              float* sfxVolumeOut, bool* infiniteAmmoOut) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    std::string line;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        const std::string val = line.substr(eq + 1);
        try {
            if (key == "personal_best") {
                personalBestScore_ = std::max(0, std::stoi(val));
            } else if (key == "total_runs") {
                totalRunsCompleted_ = std::stoul(val);
            } else if (key == "count") {
                count_ = std::clamp(std::stoi(val), 0, static_cast<int>(kHistoryLength));
            } else if (key == "scores") {
                std::stringstream ss(val);
                std::string token;
                int idx = 0;
                while (std::getline(ss, token, ',') && idx < static_cast<int>(kHistoryLength)) {
                    if (!token.empty()) {
                        scores_[static_cast<std::size_t>(idx++)] = std::max(0, std::stoi(token));
                    }
                }
                count_ = idx;
            } else if (key == "player_name") {
                lastPlayerNameOut = val.substr(0, kNameMaxLength);
            } else if (key == "music_muted") {
                musicMutedOut = (val == "1");
            } else if (key == "sfx_enabled") {
                sfxEnabledOut = (val != "0");
            } else if (key == "master_volume" && masterVolumeOut != nullptr) {
                *masterVolumeOut = std::clamp(std::stof(val), 0.0f, 1.0f);
            } else if (key == "music_volume" && musicVolumeOut != nullptr) {
                *musicVolumeOut = std::clamp(std::stof(val), 0.0f, 1.0f);
            } else if (key == "sfx_volume" && sfxVolumeOut != nullptr) {
                *sfxVolumeOut = std::clamp(std::stof(val), 0.0f, 1.0f);
            } else if (key == "infinite_ammo" && infiniteAmmoOut != nullptr) {
                *infiniteAmmoOut = (val == "1");
            }
        } catch (...) {
        }
    }
    isNewBest_ = false;
    return true;
}

}  // namespace sr
