#include "range_model.hpp"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <limits>

namespace sr {

namespace {

const float kDegToRad = 3.14159265359f / 180.0f;

// Linear Search (Lecture 27): finds first inactive target slot in the 1D array
int FindFreeTargetSlot(const Target targets[kMaxTargets]) {
    for (int i = 0; i < kMaxTargets; ++i) {
        if (!targets[i].active) return i;
    }
    return -1;
}

// Recursion (Lectures 28-30): scans targets front-to-back (31 -> 0) for overlapping hits
int FindHitTargetRecursive(const Target targets[kMaxTargets], int index,
                           float x, float y, bool& isHeadshotOut, int& ringScoreOut) {
    if (index < 0) return -1;
    const Target& target = targets[index];
    if (target.active && !target.isHit) {
        if (IsInsideHeadshotZone(target, x, y)) {
            isHeadshotOut = true;
            ringScoreOut = 5;
            return index;
        }
        float distance = std::hypot(x - target.x, y - target.y);
        if (distance <= target.radius) {
            isHeadshotOut = false;
            ringScoreOut = CalculateRingScore(distance, target.radius);
            return index;
        }
    }
    return FindHitTargetRecursive(targets, index - 1, x, y, isHeadshotOut, ringScoreOut);
}

bool ParseIntSafe(const std::string& text, int& outValue) {
    if (text.empty()) return false;
    char* endPtr = nullptr;
    long v = std::strtol(text.c_str(), &endPtr, 10);
    if (endPtr == text.c_str()) return false;
    outValue = static_cast<int>(v);
    return true;
}

bool ParseFloatSafe(const std::string& text, float& outValue) {
    if (text.empty()) return false;
    char* endPtr = nullptr;
    float v = std::strtof(text.c_str(), &endPtr);
    if (endPtr == text.c_str() || !std::isfinite(v)) return false;
    outValue = v;
    return true;
}

bool EqualsIgnoreCase(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

std::string SanitizeLeaderboardName(const std::string& raw) {
    std::string cleaned;
    cleaned.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(raw[i]);
        if (ch >= 32 && ch <= 125) cleaned.push_back(static_cast<char>(ch));
    }
    cleaned = TrimWhitespace(cleaned);
    if (static_cast<int>(cleaned.size()) > kNameMaxLength) {
        cleaned.resize(static_cast<std::size_t>(kNameMaxLength));
    }
    return cleaned;
}

}  // namespace

const Gun kGuns[kGunCount] = {
    {"P9 Sidearm", "Calm semi-auto sidearm.\nForgiving and steady.", "BALANCED",
     FIRE_SEMI_AUTO, 1.0f, 0.55f, 15, 0.85f, 0.65f, 1, 1.15f, 0.14f, 0.95f, 2.2f},
    {"SMG-9", "Very fast automatic. Spray and\npray at close range.", "HIGH ROF",
     FIRE_AUTOMATIC, 1.0f, 0.40f, 32, 0.72f, 0.90f, 1, 1.40f, 0.16f, 0.85f, 2.6f},
    {"AR-7 Carbine", "Automatic carbine. Fast, but it\nclimbs as you spray.", "VERSATILE",
     FIRE_AUTOMATIC, 1.1f, 0.80f, 30, 0.78f, 0.85f, 1, 1.55f, 0.22f, 0.80f, 3.4f},
    {"SG-12 Scatter", "Pump scattergun. One pull\nthrows a wide pattern.", "SCATTER x5",
     FIRE_SEMI_AUTO, 1.1f, 0.35f, 8, 0.25f, 0.25f, 5, 1.70f, 0.34f, 0.75f, 6.2f},
    {"MK-2 DMR", "Slow, precise marksman rifle.\nHits count double.", "MARKSMAN 2x",
     FIRE_SEMI_AUTO, 2.0f, 0.95f, 10, 0.92f, 0.35f, 1, 1.50f, 0.20f, 0.90f, 4.4f},
    {"JF-40 Revolver", "Heavy hand cannon. Slow to\nfire, huge score per hit.", "MAGNUM 2.5x",
     FIRE_SEMI_AUTO, 2.5f, 0.75f, 6, 0.88f, 0.28f, 1, 1.65f, 0.30f, 0.82f, 6.8f}
};

const char* const kTermsTitles[kTermCount] = {
    "Prototype & Non-Certification Notice",
    "Abstract Simulation Scope",
    "Boundary & Lane Discipline",
    "Session Timer Compliance",
    "Provisional Scoring Threshold"
};

const char* const kTermsText[kTermCount] = {
    "I understand this application is a preliminary software prototype and not a certified evaluation or licensing examination.",
    "I acknowledge that this simulation models abstract target-interaction mechanics only and does not represent real-world equipment handling or ballistics.",
    "I will keep cursor interactions confined to active target lanes and begin only after the session timer activates.",
    "I will cease clicking immediately once the countdown timer reaches 0.0s and the session concludes.",
    "I understand that all scores, accuracy metrics, and pass/review indicators are provisional and subject to external review."
};

float ClampFloat(float value, float low, float high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

int ClampInt(int value, int low, int high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

// 2D Array & Matrix Algebra (Lectures 31-32)
void BuildRotationMatrix2D(float angleDeg, float matrix[2][2]) {
    float rad = angleDeg * kDegToRad;
    float c = std::cos(rad), s = std::sin(rad);
    matrix[0][0] = c; matrix[0][1] = -s;
    matrix[1][0] = s; matrix[1][1] = c;
}

void MultiplyMatrix2x2Vec(const float matrix[2][2], float x, float y, float& outX, float& outY) {
    outX = matrix[0][0] * x + matrix[0][1] * y;
    outY = matrix[1][0] * x + matrix[1][1] * y;
}

DrillConfig GetDrillConfig(DrillMode mode) {
    static const DrillConfig kDrills[4] = {
        {DRILL_EVALUATION, "STANDARD EVALUATION", "EVALUATION (60s)",
         "60-second official qualification  |  1,000 pts to pass",
         kEvaluationSeconds, kPassScore, 46.0f, 62.0f, 0.70f, 1.30f, 0.20f, 1.0f, false},
        {DRILL_RAPID, "RAPID DRILL", "RAPID (60s)",
         "60-second high-tempo sprint  |  400 pts to pass",
         kRapidSeconds, kRapidPassScore, 44.0f, 58.0f, 0.45f, 0.85f, 0.25f, 1.15f, false},
        {DRILL_PRECISION, "PRECISION GAUNTLET", "PRECISION (90s)",
         "90-second compact targets  |  700 pts to pass",
         kPrecisionSeconds, kPrecisionPassScore, 34.0f, 48.0f, 0.58f, 1.05f, 0.30f, 1.28f, false},
        {DRILL_FREE_PRACTICE, "FREE PRACTICE", "FREE PRACTICE",
         "Untimed open bay  |  1-6 switch weapons  |  Enter finishes",
         kEvaluationSeconds, kPassScore, 46.0f, 62.0f, 0.65f, 1.20f, 0.22f, 1.0f, true}
    };
    int idx = ClampInt(static_cast<int>(mode), 0, 3);
    return kDrills[idx];
}

bool IsInsideFiringArea(float x, float y) {
    return std::isfinite(x) && std::isfinite(y) &&
           x >= 0.0f && x < static_cast<float>(kScreenWidth) &&
           y > static_cast<float>(kTopBarHeight) &&
           y < static_cast<float>(kScreenHeight - kBottomBarHeight);
}

bool IsInsideHeadshotZone(const Target& target, float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y) || target.radius <= 0.0f) return false;
    float headY = target.y + target.radius * kTargetHeadOffsetYRatio;
    float nx = (x - target.x) / (target.radius * kTargetHeadRadiusXRatio);
    float ny = (y - headY) / (target.radius * kTargetHeadRadiusYRatio);
    return (nx * nx + ny * ny) <= 1.0f;
}

bool IsInsideTargetHitbox(const Target& target, float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y) || target.radius <= 0.0f) return false;
    return IsInsideHeadshotZone(target, x, y) || std::hypot(x - target.x, y - target.y) <= target.radius;
}

int CalculateRingScore(float distance, float radius) {
    if (!std::isfinite(distance) || !std::isfinite(radius) ||
        radius <= 0.0f || distance < 0.0f || distance > radius) {
        return 0;
    }
    for (int score = 5; score >= 1; --score) {
        if (distance <= radius * static_cast<float>(6 - score) / 5.0f) return score;
    }
    return 1;
}

int CalculatePoints(int ringScore, bool bonus, float multiplier, bool headshot) {
    float pts = static_cast<float>(ringScore) *
                (bonus ? static_cast<float>(kBonusMultiplier) : 1.0f) *
                (headshot ? static_cast<float>(kHeadshotMultiplier) : 1.0f) * multiplier;
    return static_cast<int>(std::floor(pts + 0.5f));
}

const char* DetermineRank(int score, int passScore) {
    float scale = (passScore > 0) ? (static_cast<float>(passScore) / static_cast<float>(kPassScore)) : 1.0f;
    if (score >= static_cast<int>(std::lround(static_cast<float>(kRankExpert) * scale))) return "Expert";
    if (score >= static_cast<int>(std::lround(static_cast<float>(kRankSharpshooter) * scale))) return "Sharpshooter";
    if (score >= static_cast<int>(std::lround(static_cast<float>(kRankMarksman) * scale))) return "Marksman";
    return "Recruit";
}

bool HasPlayerName(const std::string& name) {
    for (int i = 0; i < static_cast<int>(name.size()); ++i) {
        if (!std::isspace(static_cast<unsigned char>(name[i]))) return true;
    }
    return false;
}

std::string TrimWhitespace(const std::string& text) {
    int b = 0, e = static_cast<int>(text.size());
    while (b < e && std::isspace(static_cast<unsigned char>(text[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(text[e - 1]))) --e;
    return text.substr(static_cast<std::size_t>(b), static_cast<std::size_t>(e - b));
}

// Recursion (Lectures 28-30)
bool AllTermsCheckedRecursive(const bool checked[kTermCount], int index) {
    if (index >= kTermCount) return true;
    return checked[index] && AllTermsCheckedRecursive(checked, index + 1);
}

bool AllTermsChecked(const bool checked[kTermCount]) {
    return AllTermsCheckedRecursive(checked, 0);
}

void Session::Dispose() {
    mode_ = DRILL_EVALUATION;
    isFreePractice_ = finished_ = isReloading_ = false;
    timeLeft_ = kEvaluationSeconds;
    elapsed_ = fireCooldown_ = recoilBloom_ = reloadTimer_ = 0.0f;
    spawnTimer_ = 0.15f;
    reloadDuration_ = 1.2f;
    ammoInMag_ = magCapacity_ = 15;
    rngState_ = 0x6d2b79f5u;
    for (int i = 0; i < kMaxTargets; ++i) targets_[i] = Target();
    delete[] shots_;
    shots_ = nullptr;
    shotCount_ = shotCapacity_ = 0;
    shotsFired_ = hits_ = misses_ = bullseyes_ = headshots_ = 0;
    totalPoints_ = currentStreak_ = bestStreak_ = 0;
    bestShotIndex_ = -1;
    fastestHit_ = -1.0f;
}

// Dynamic Heap Array Growth with new[] / delete[] (Lectures 39-40)
void Session::AppendShot(const ShotRecord& record) {
    if (shotCount_ >= shotCapacity_) {
        int newCap = (shotCapacity_ == 0) ? 256 : (shotCapacity_ * 2);
        ShotRecord* next = new ShotRecord[newCap];
        for (int i = 0; i < shotCount_; ++i) next[i] = shots_[i];
        delete[] shots_;
        shots_ = next;
        shotCapacity_ = newCap;
    }
    shots_[shotCount_++] = record;
}

void Session::Start(DrillMode mode, const Gun& gun, unsigned int seed) {
    bool keepInfinite = infiniteAmmo_;
    Dispose();
    infiniteAmmo_ = keepInfinite;
    mode_ = mode;
    DrillConfig cfg = GetDrillConfig(mode);
    isFreePractice_ = cfg.untimed;
    timeLeft_ = cfg.durationSeconds;
    rngState_ = (seed != 0u) ? seed : 0x6d2b79f5u;
    ammoInMag_ = magCapacity_ = gun.ammoCapacity;
    reloadDuration_ = gun.reloadSeconds;
    shotCapacity_ = 256;
    shots_ = new ShotRecord[shotCapacity_];
}

void Session::SwitchWeapon(const Gun& gun) {
    ammoInMag_ = magCapacity_ = gun.ammoCapacity;
    reloadDuration_ = gun.reloadSeconds;
    isReloading_ = false;
    reloadTimer_ = fireCooldown_ = recoilBloom_ = 0.0f;
}

float Session::RandomUnit() {
    std::uint32_t x = rngState_;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rngState_ = x;
    return static_cast<float>(x >> 8) * (1.0f / 16777216.0f);
}

void Session::SteerBonus(Target& target) {
    float angle = RandomBetween(0.0f, 6.28318530718f);
    float speed = RandomBetween(170.0f, 285.0f) * GetDrillConfig(mode_).bonusSpeedScale;
    target.vx = std::cos(angle) * speed;
    target.vy = std::sin(angle) * speed;
    target.steeringTimer = RandomBetween(0.18f, 0.42f);
}

bool Session::SpawnTarget() {
    if (finished_) return false;
    int slot = FindFreeTargetSlot(targets_);
    if (slot < 0) return false;

    DrillConfig cfg = GetDrillConfig(mode_);
    Target cand;
    cand.active = true;
    cand.isBonus = RandomUnit() < cfg.bonusProbability;
    cand.radius = cand.isBonus ? (mode_ == DRILL_PRECISION ? 34.0f : 40.0f)
                               : RandomBetween(cfg.minRadius, cfg.maxRadius);
    cand.maxLifetime = cand.timeRemaining = (mode_ == DRILL_PRECISION) ? 3.9f : 4.5f;
    cand.spawnProgress = 0.0f;

    int attempt = 0;
    for (; attempt < 24; ++attempt) {
        bool overlaps = false;
        float pad = cand.radius + 12.0f;
        cand.x = RandomBetween(kLaneLeft + pad, kLaneRight - pad);
        cand.y = RandomBetween(kLaneTop + pad + 14.0f, kLaneBottom - pad);
        for (int j = 0; j < kMaxTargets; ++j) {
            if (!targets_[j].active) continue;
            float sep = cand.radius + targets_[j].radius + 24.0f;
            if (std::fabs(targets_[j].x - cand.x) < sep && std::fabs(targets_[j].y - cand.y) < sep) {
                overlaps = true;
                break;
            }
        }
        if (!overlaps) break;
    }
    if (attempt == 24) return false;
    if (cand.isBonus) SteerBonus(cand);
    targets_[slot] = cand;
    return true;
}

UpdateEvents Session::Update(float dt, const Gun& gun) {
    UpdateEvents ev;
    if (finished_ || !std::isfinite(dt) || dt <= 0.0f) return ev;

    if (!isFreePractice_ && dt >= timeLeft_) {
        elapsed_ += timeLeft_;
        timeLeft_ = 0.0f;
        finished_ = true;
        ev.sessionEnded = true;
        return ev;
    }

    int prevSec = static_cast<int>(std::ceil(timeLeft_));
    elapsed_ += dt;
    if (!isFreePractice_) {
        timeLeft_ -= dt;
        int curSec = static_cast<int>(std::ceil(timeLeft_));
        if (curSec < prevSec && curSec >= 1 && curSec <= 10) ev.countdownTickSecond = curSec;
    }

    fireCooldown_ = ClampFloat(fireCooldown_ - dt, 0.0f, 10.0f);
    recoilBloom_ = ClampFloat(recoilBloom_ - gun.recoilRecovery * dt, 0.0f, 1.0f);

    if (isReloading_) {
        reloadTimer_ -= dt;
        if (reloadTimer_ <= 0.0f) {
            isReloading_ = false;
            reloadTimer_ = 0.0f;
            ammoInMag_ = magCapacity_;
            ev.reloadCompleted = true;
        }
    }

    // Pointer Arithmetic traversal over targets_[32] (Lectures 38 & 40)
    for (Target* t = targets_; t < targets_ + kMaxTargets; ++t) {
        if (!t->active) continue;
        t->spawnProgress = ClampFloat(t->spawnProgress + dt / 0.16f, 0.0f, 1.0f);
        if (t->isHit) {
            t->hitDisplayTimer -= dt;
            if (t->hitDisplayTimer <= 0.000001f) t->active = false;
            continue;
        }
        t->timeRemaining -= dt;
        if (t->timeRemaining <= 0.0f) {
            t->active = false;
            continue;
        }
        if (t->isBonus) {
            t->steeringTimer -= dt;
            if (t->steeringTimer <= 0.0f) SteerBonus(*t);
            t->x += t->vx * dt;
            t->y += t->vy * dt;
            t->radius = ClampFloat(t->radius - 4.0f * dt, 22.0f, 64.0f);
            float pad = t->radius + 12.0f;
            if (t->x < kLaneLeft + pad || t->x > kLaneRight - pad) t->vx = -t->vx;
            if (t->y < kLaneTop + pad + 14.0f || t->y > kLaneBottom - pad) t->vy = -t->vy;
            t->x = ClampFloat(t->x, kLaneLeft + pad, kLaneRight - pad);
            t->y = ClampFloat(t->y, kLaneTop + pad + 14.0f, kLaneBottom - pad);
        }
    }

    DrillConfig cfg = GetDrillConfig(mode_);
    spawnTimer_ -= dt;
    if (spawnTimer_ <= 0.0f) {
        SpawnTarget();
        spawnTimer_ = RandomBetween(cfg.spawnMin, cfg.spawnMax);
    }
    return ev;
}

bool Session::StartReload(const Gun& gun) {
    if (finished_ || infiniteAmmo_ || isReloading_ || ammoInMag_ >= magCapacity_) return false;
    isReloading_ = true;
    reloadDuration_ = reloadTimer_ = gun.reloadSeconds;
    return true;
}

ShotRecord Session::ResolveImpact(const Gun& gun, float x, float y, TriggerOutcome* out) {
    ShotRecord rec;
    rec.x = x; rec.y = y;

    Target* nearest = nullptr;
    float bestDist = std::numeric_limits<float>::max();
    for (int i = kMaxTargets - 1; i >= 0; --i) {
        if (!targets_[i].active) continue;
        float d1 = std::hypot(x - targets_[i].x, y - targets_[i].y);
        float d2 = std::hypot(x - targets_[i].x, y - (targets_[i].y + targets_[i].radius * kTargetHeadOffsetYRatio));
        float d = (d1 < d2) ? d1 : d2;
        if (d < bestDist) { nearest = &targets_[i]; bestDist = d; }
    }

    bool isHead = false;
    int ring = 0;
    int hitIdx = FindHitTargetRecursive(targets_, kMaxTargets - 1, x, y, isHead, ring);
    Target* hit = (hitIdx >= 0) ? &targets_[hitIdx] : nullptr;

    if (hit != nullptr) {
        rec.isHit = true; rec.isHeadshot = isHead; rec.ringScore = ring; rec.isBonus = hit->isBonus;
        rec.points = CalculatePoints(ring, hit->isBonus, gun.scoreMultiplier, isHead);
        rec.reactionTime = ClampFloat(hit->maxLifetime - hit->timeRemaining, 0.0f, 99.0f);
        rec.relX = x - hit->x; rec.relY = y - hit->y; rec.referenceRadius = hit->radius;

        hit->isHit = true; hit->isHeadshot = isHead;
        hit->hitDisplayTimer = kHitDisplaySeconds; hit->hitX = x; hit->hitY = y;

        ++hits_;
        if (ring == 5) ++bullseyes_;
        if (isHead) ++headshots_;
        ++currentStreak_;
        if (currentStreak_ > bestStreak_) bestStreak_ = currentStreak_;
        if (fastestHit_ < 0.0f || rec.reactionTime < fastestHit_) fastestHit_ = rec.reactionTime;
        totalPoints_ += rec.points;

        if (currentStreak_ % kStreakMilestoneStep == 0) {
            totalPoints_ += kStreakMilestoneBonus;
            if (out) {
                out->streakMilestone = true;
                out->streakBonusAwarded += kStreakMilestoneBonus;
                out->pointsEarned += kStreakMilestoneBonus;
            }
        }
        if (bestShotIndex_ < 0 || rec.points > shots_[bestShotIndex_].points ||
            (rec.points == shots_[bestShotIndex_].points && rec.reactionTime < shots_[bestShotIndex_].reactionTime)) {
            bestShotIndex_ = shotCount_;
        }
        if (out) {
            ++out->hitsInShot;
            out->pointsEarned += rec.points;
            out->hitBonus = out->hitBonus || rec.isBonus;
            out->hitBullseye = out->hitBullseye || (ring == 5);
            out->hitHeadshot = out->hitHeadshot || isHead;
            out->hitCenterX = x; out->hitCenterY = y;
        }
    } else {
        ++misses_;
        currentStreak_ = 0;
        if (nearest) {
            rec.relX = x - nearest->x; rec.relY = y - nearest->y; rec.referenceRadius = nearest->radius;
        } else {
            rec.relX = x - kScreenWidth * 0.5f;
            rec.relY = y - (kTopBarHeight + kScreenHeight - kBottomBarHeight) * 0.5f;
            rec.referenceRadius = 200.0f;
        }
        if (out) ++out->missesInShot;
    }

    ++shotsFired_;
    AppendShot(rec);
    return rec;
}

bool Session::RecordImpact(const Gun& gun, float x, float y) {
    if (finished_ || !std::isfinite(x) || !std::isfinite(y)) return false;
    ResolveImpact(gun, x, y, nullptr);
    return true;
}

float Session::CurrentSpreadPx(const Gun& gun) const {
    return (1.0f - gun.accuracy) * 45.0f + recoilBloom_ * 22.0f;
}

float Session::ReloadProgress() const {
    return (!isReloading_ || reloadDuration_ <= 0.0f) ? 0.0f : ClampFloat(1.0f - reloadTimer_ / reloadDuration_, 0.0f, 1.0f);
}

TriggerOutcome Session::Trigger(const Gun& gun, float x, float y, bool pressed, bool held) {
    TriggerOutcome out;
    bool wantsFire = gun.IsAutomatic() ? held : pressed;
    if (finished_ || fireCooldown_ > 0.0f || !wantsFire || !IsInsideFiringArea(x, y)) return out;
    if (isReloading_) { if (pressed) out.dryFired = true; return out; }
    if (!infiniteAmmo_ && ammoInMag_ <= 0) {
        out.dryFired = true;
        out.reloadStarted = StartReload(gun);
        return out;
    }

    out.fired = true;
    fireCooldown_ = 1.0f / (gun.fireRate * 8.0f);
    if (!infiniteAmmo_) --ammoInMag_;

    float spread = CurrentSpreadPx(gun);
    int pellets = ClampInt(gun.pelletsPerShot, 1, kMaxPelletsPerShot);
    for (int p = 0; p < pellets; ++p) {
        out.pellets[out.pelletCount++] = ResolveImpact(
            gun, x + RandomBetween(-spread, spread), y + RandomBetween(-spread, spread), &out);
    }
    recoilBloom_ = ClampFloat(recoilBloom_ + gun.recoilPerShot, 0.0f, 1.0f);
    if (!infiniteAmmo_ && ammoInMag_ == 0) out.reloadStarted = StartReload(gun);
    return out;
}

float Session::Accuracy() const {
    return (shotsFired_ <= 0) ? -1.0f : (static_cast<float>(hits_) * 100.0f / static_cast<float>(shotsFired_));
}

void RunHistory::Append(int score) {
    isNewBest_ = score > personalBestScore_;
    if (isNewBest_) personalBestScore_ = score;
    if (count_ < kHistoryLength) {
        scores_[count_++] = score;
    } else {
        for (int i = 0; i + 1 < kHistoryLength; ++i) scores_[i] = scores_[i + 1];
        scores_[kHistoryLength - 1] = score;
    }
    ++totalRunsCompleted_;
}

void RunHistory::SortLeaderboardDescending() {
    for (int i = 1; i < leaderboardCount_; ++i) {
        LeaderboardEntry key = leaderboard_[i];
        int j = i - 1;
        while (j >= 0 && leaderboard_[j].score < key.score) {
            leaderboard_[j + 1] = leaderboard_[j];
            --j;
        }
        leaderboard_[j + 1] = key;
    }
}

bool RunHistory::RecordLeaderboardScore(const std::string& playerName, int score) {
    if (score <= 0) return false;
    std::string name = SanitizeLeaderboardName(playerName);
    if (name.empty()) return false;

    for (int i = 0; i < leaderboardCount_; ++i) {
        if (EqualsIgnoreCase(leaderboard_[i].name, name)) {
            if (score > leaderboard_[i].score) {
                leaderboard_[i].name = name;
                leaderboard_[i].score = score;
                SortLeaderboardDescending();
                return true;
            }
            return false;
        }
    }

    if (leaderboardCount_ < kLeaderboardSize) {
        leaderboard_[leaderboardCount_++] = {name, score};
        SortLeaderboardDescending();
        return true;
    }

    if (score > leaderboard_[kLeaderboardSize - 1].score) {
        leaderboard_[kLeaderboardSize - 1] = {name, score};
        SortLeaderboardDescending();
        return true;
    }
    return false;
}

// Selection Sort (Lecture 27)
int RunHistory::GetSortedScoresDescending(int outScores[kHistoryLength]) const {
    for (int i = 0; i < count_; ++i) outScores[i] = scores_[i];
    for (int i = 0; i < count_ - 1; ++i) {
        int maxIdx = i;
        for (int j = i + 1; j < count_; ++j) {
            if (outScores[j] > outScores[maxIdx]) maxIdx = j;
        }
        int tmp = outScores[i]; outScores[i] = outScores[maxIdx]; outScores[maxIdx] = tmp;
    }
    return count_;
}

bool RunHistory::SaveToFile(const std::string& path, const std::string& lastPlayerName,
                            bool musicMuted, bool sfxEnabled, float masterVolume,
                            float musicVolume, float sfxVolume, bool infiniteAmmo) const {
    std::ofstream out(path.c_str(), std::ios::trunc);
    if (!out.is_open()) return false;
    out << "personal_best=" << personalBestScore_ << "\ntotal_runs=" << totalRunsCompleted_
        << "\ncount=" << count_ << "\nscores=";
    for (int i = 0; i < count_; ++i) out << (i > 0 ? "," : "") << scores_[i];
    out << "\nplayer_name=" << lastPlayerName
        << "\nmusic_muted=" << (musicMuted ? 1 : 0)
        << "\nsfx_enabled=" << (sfxEnabled ? 1 : 0)
        << "\nmaster_volume=" << ClampFloat(masterVolume, 0.0f, 1.0f)
        << "\nmusic_volume=" << ClampFloat(musicVolume, 0.0f, 1.0f)
        << "\nsfx_volume=" << ClampFloat(sfxVolume, 0.0f, 1.0f)
        << "\ninfinite_ammo=" << (infiniteAmmo ? 1 : 0)
        << "\nleaderboard_count=" << leaderboardCount_ << "\n";
    for (int i = 0; i < leaderboardCount_; ++i) {
        out << "lb_" << i << "=" << leaderboard_[i].score << "|" << leaderboard_[i].name << "\n";
    }
    return out.good();
}

bool RunHistory::LoadFromFile(const std::string& path, std::string& lastPlayerNameOut,
                              bool& musicMutedOut, bool& sfxEnabledOut, float* masterVolumeOut,
                              float* musicVolumeOut, float* sfxVolumeOut, bool* infiniteAmmoOut) {
    std::ifstream in(path.c_str());
    if (!in.is_open()) return false;
    leaderboardCount_ = 0;
    for (int i = 0; i < kLeaderboardSize; ++i) leaderboard_[i] = LeaderboardEntry();
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq), val = line.substr(eq + 1);
        int iv = 0; float fv = 0.0f;
        if (key == "personal_best" && ParseIntSafe(val, iv)) personalBestScore_ = (iv > 0) ? iv : 0;
        else if (key == "total_runs" && ParseIntSafe(val, iv)) totalRunsCompleted_ = (iv > 0) ? static_cast<unsigned long>(iv) : 0ul;
        else if (key == "count" && ParseIntSafe(val, iv)) count_ = ClampInt(iv, 0, kHistoryLength);
        else if (key == "scores") {
            int idx = 0;
            for (std::size_t s = 0; s <= val.size() && idx < kHistoryLength; ) {
                std::size_t c = val.find(',', s);
                std::string tok = (c == std::string::npos) ? val.substr(s) : val.substr(s, c - s);
                if (ParseIntSafe(tok, iv)) scores_[idx++] = (iv > 0) ? iv : 0;
                if (c == std::string::npos) break;
                s = c + 1;
            }
            count_ = idx;
        }
        else if (key == "player_name") lastPlayerNameOut = val.substr(0, static_cast<std::size_t>(kNameMaxLength));
        else if (key == "music_muted") musicMutedOut = (val == "1");
        else if (key == "sfx_enabled") sfxEnabledOut = (val != "0");
        else if (key == "master_volume" && masterVolumeOut && ParseFloatSafe(val, fv)) *masterVolumeOut = ClampFloat(fv, 0.0f, 1.0f);
        else if (key == "music_volume" && musicVolumeOut && ParseFloatSafe(val, fv)) *musicVolumeOut = ClampFloat(fv, 0.0f, 1.0f);
        else if (key == "sfx_volume" && sfxVolumeOut && ParseFloatSafe(val, fv)) *sfxVolumeOut = ClampFloat(fv, 0.0f, 1.0f);
        else if (key == "infinite_ammo" && infiniteAmmoOut) *infiniteAmmoOut = (val == "1");
        else if (key.size() >= 4 && key.compare(0, 3, "lb_") == 0) {
            std::size_t bar = val.find('|');
            if (bar != std::string::npos && ParseIntSafe(val.substr(0, bar), iv) && iv > 0) {
                RecordLeaderboardScore(val.substr(bar + 1), iv);
            }
        }
    }
    isNewBest_ = false;
    return true;
}

}  // namespace sr
