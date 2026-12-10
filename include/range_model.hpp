#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sr {

inline constexpr int kScreenWidth = 1280;
inline constexpr int kScreenHeight = 720;
inline constexpr int kTargetFps = 60;
inline constexpr int kTopBarHeight = 58;
inline constexpr int kBottomBarHeight = 40;

inline constexpr int kPassScore = 1000;
inline constexpr int kRapidPassScore = 400;
inline constexpr int kPrecisionPassScore = 700;

inline constexpr float kEvaluationSeconds = 60.0f;
inline constexpr float kRapidSeconds = 60.0f;
inline constexpr float kPrecisionSeconds = 90.0f;

inline constexpr float kHitDisplaySeconds = 0.8f;
inline constexpr float kBonusProbability = 0.20f;
inline constexpr int kBonusMultiplier = 3;
inline constexpr int kHeadshotMultiplier = 2;
inline constexpr int kStreakMilestoneStep = 5;
inline constexpr int kStreakMilestoneBonus = 5;

inline constexpr float kTargetHeadOffsetYRatio = -1.52f;
inline constexpr float kTargetHeadRadiusXRatio = 0.27f;
inline constexpr float kTargetHeadRadiusYRatio = 0.35f;

inline constexpr std::size_t kMaxTargets = 32;
inline constexpr std::size_t kGunCount = 6;
inline constexpr std::size_t kNameMaxLength = 24;
inline constexpr std::size_t kTermCount = 5;
inline constexpr std::size_t kHistoryLength = 5;

inline constexpr int kRankRecruit = 0;
inline constexpr int kRankMarksman = 600;
inline constexpr int kRankSharpshooter = 1100;
inline constexpr int kRankExpert = 1600;

inline constexpr float kLaneLeft = 36.0f;
inline constexpr float kLaneRight = 1244.0f;
inline constexpr float kLaneTop = 96.0f;
inline constexpr float kLaneBottom = 574.0f;

enum class GameState {
    MainMenu,
    HowToPlay,
    TermsAndName,
    GunVault,
    ShootingRange,
    EndClipboard,
    EndingScreen
};

enum class DrillMode {
    Evaluation,
    RapidDrill,
    PrecisionGauntlet,
    FreePractice
};

enum class FireMode {
    SemiAutomatic,
    Automatic
};

struct Gun {
    std::string_view name;
    std::string_view description;
    std::string_view wrappedDescription;
    std::string_view roleTag;
    FireMode fireMode;
    float scoreMultiplier;
    float range;
    int ammoCapacity;
    float accuracy;
    float fireRate;
    int pelletsPerShot;
    float reloadSeconds;
    float recoilPerShot;
    float recoilRecovery;
    float shakeIntensity;

    [[nodiscard]] constexpr bool IsAutomatic() const noexcept {
        return fireMode == FireMode::Automatic;
    }

    [[nodiscard]] constexpr std::string_view FireModeLabel() const noexcept {
        return IsAutomatic() ? "Automatic" : "Semi-automatic";
    }
};

struct Target {
    bool active = false;
    bool isBonus = false;
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float radius = 50.0f;
    float maxLifetime = 4.5f;
    float timeRemaining = 4.5f;
    float spawnProgress = 1.0f;
    bool isHit = false;
    bool isHeadshot = false;
    float hitDisplayTimer = 0.0f;
    int lastPointsEarned = 0;
    int lastRingScore = 0;
    float hitX = 0.0f;
    float hitY = 0.0f;
    float steeringTimer = 0.0f;
};

struct ShotRecord {
    float x = 0.0f;
    float y = 0.0f;
    float relX = 0.0f;
    float relY = 0.0f;
    bool isHit = false;
    int points = 0;
    float reactionTime = -1.0f;
    float referenceRadius = 0.0f;
    int ringScore = 0;
    bool isBonus = false;
    bool isHeadshot = false;
};

struct TriggerOutcome {
    bool fired = false;
    bool dryFired = false;
    bool reloadStarted = false;
    int hitsInShot = 0;
    int missesInShot = 0;
    int pointsEarned = 0;
    int highestRing = 0;
    bool hitBonus = false;
    bool hitBullseye = false;
    bool hitHeadshot = false;
    bool streakMilestone = false;
    int streakBonusAwarded = 0;
    float hitCenterX = 0.0f;
    float hitCenterY = 0.0f;
    std::vector<ShotRecord> pellets;
};

struct UpdateEvents {
    bool reloadCompleted = false;
    bool sessionEnded = false;
    int countdownTickSecond = -1;
};

struct DrillConfig {
    DrillMode mode = DrillMode::Evaluation;
    std::string_view label;
    std::string_view shortLabel;
    std::string_view subtitle;
    float durationSeconds = kEvaluationSeconds;
    int passScore = kPassScore;
    float minRadius = 46.0f;
    float maxRadius = 62.0f;
    float spawnMin = 0.70f;
    float spawnMax = 1.30f;
    float bonusProbability = kBonusProbability;
    float bonusSpeedScale = 1.0f;
    bool untimed = false;
};

extern const std::array<Gun, kGunCount> kGuns;
extern const std::array<std::string_view, kTermCount> kTermsTitles;
extern const std::array<std::string_view, kTermCount> kTermsText;

[[nodiscard]] DrillConfig GetDrillConfig(DrillMode mode) noexcept;
[[nodiscard]] bool IsInsideFiringArea(float x, float y) noexcept;
[[nodiscard]] bool IsInsideHeadshotZone(const Target& target, float x, float y) noexcept;
[[nodiscard]] bool IsInsideTargetHitbox(const Target& target, float x, float y) noexcept;
[[nodiscard]] int CalculateRingScore(float distance, float radius) noexcept;
[[nodiscard]] int CalculatePoints(int ringScore, bool bonus, float multiplier, bool headshot = false) noexcept;
[[nodiscard]] std::string_view DetermineRank(int score, int passScore = kPassScore) noexcept;
[[nodiscard]] bool HasPlayerName(std::string_view name) noexcept;
[[nodiscard]] std::string TrimWhitespace(std::string_view text);
[[nodiscard]] bool AllTermsChecked(const std::array<bool, kTermCount>& checked) noexcept;

class Session {
public:
    Session();

    void Start(DrillMode mode, const Gun& gun, std::uint32_t seed);
    void Start(bool practice, const Gun& gun, std::uint32_t seed);
    void SwitchWeapon(const Gun& gun);
    void Dispose();
    void Abort();

    UpdateEvents Update(float dt, const Gun& gun);
    void FinishPractice();

    bool StartReload(const Gun& gun);
    TriggerOutcome Trigger(const Gun& gun, float x, float y, bool pressed, bool held);
    bool RecordImpact(const Gun& gun, float x, float y);
    bool SpawnTarget();

    [[nodiscard]] float Accuracy() const noexcept;
    [[nodiscard]] float AverageReactionTime() const noexcept;
    [[nodiscard]] float CurrentSpreadPx(const Gun& gun) const noexcept;
    [[nodiscard]] float ReloadProgress() const noexcept;
    [[nodiscard]] int PassScore() const noexcept;
    [[nodiscard]] bool IsPassed() const noexcept;

    [[nodiscard]] DrillMode Mode() const noexcept { return mode_; }
    [[nodiscard]] bool IsFreePractice() const noexcept { return isFreePractice_; }
    [[nodiscard]] bool IsFinished() const noexcept { return finished_; }
    [[nodiscard]] bool HasStorageError() const noexcept { return storageError_; }
    [[nodiscard]] float TimeLeft() const noexcept { return timeLeft_; }
    [[nodiscard]] float Elapsed() const noexcept { return elapsed_; }
    [[nodiscard]] float FireCooldown() const noexcept { return fireCooldown_; }
    [[nodiscard]] float SpawnTimer() const noexcept { return spawnTimer_; }
    [[nodiscard]] float RecoilBloom() const noexcept { return recoilBloom_; }

    [[nodiscard]] int AmmoInMag() const noexcept { return ammoInMag_; }
    [[nodiscard]] int MagCapacity() const noexcept { return magCapacity_; }
    [[nodiscard]] bool IsReloading() const noexcept { return isReloading_; }
    [[nodiscard]] bool InfiniteAmmo() const noexcept { return infiniteAmmo_; }
    void SetInfiniteAmmo(bool enabled) noexcept { infiniteAmmo_ = enabled; }

    [[nodiscard]] const std::array<Target, kMaxTargets>& Targets() const noexcept { return targets_; }
    [[nodiscard]] std::array<Target, kMaxTargets>& TargetsMut() noexcept { return targets_; }
    [[nodiscard]] const std::vector<ShotRecord>& Shots() const noexcept { return shots_; }

    [[nodiscard]] int ShotsFired() const noexcept { return shotsFired_; }
    [[nodiscard]] int Hits() const noexcept { return hits_; }
    [[nodiscard]] int Misses() const noexcept { return misses_; }
    [[nodiscard]] int Bullseyes() const noexcept { return bullseyes_; }
    [[nodiscard]] int Headshots() const noexcept { return headshots_; }
    [[nodiscard]] int BonusHits() const noexcept { return bonusHits_; }
    [[nodiscard]] int ExpiredTargets() const noexcept { return expiredTargets_; }
    [[nodiscard]] int TotalPoints() const noexcept { return totalPoints_; }
    [[nodiscard]] int CurrentStreak() const noexcept { return currentStreak_; }
    [[nodiscard]] int BestStreak() const noexcept { return bestStreak_; }
    [[nodiscard]] float FastestHit() const noexcept { return fastestHit_; }
    [[nodiscard]] std::optional<std::size_t> BestShotIndex() const noexcept { return bestShotIndex_; }
    [[nodiscard]] std::uint32_t RngState() const noexcept { return rngState_; }

    void SetSpawnTimerForTest(float timer) noexcept { spawnTimer_ = timer; }
    void SetTimeLeftForTest(float timeLeft) noexcept { timeLeft_ = timeLeft; }
    void SetFireCooldownForTest(float cd) noexcept { fireCooldown_ = cd; }
    void SetTotalPointsForTest(int pts) noexcept { totalPoints_ = pts; }

private:
    float RandomUnit();
    float RandomBetween(float low, float high);
    void SteerBonus(Target& target);
    ShotRecord ResolveImpact(const Gun& gun, float x, float y, TriggerOutcome* outcome);

    DrillMode mode_ = DrillMode::Evaluation;
    bool isFreePractice_ = false;
    bool finished_ = false;
    bool storageError_ = false;
    bool infiniteAmmo_ = false;

    float timeLeft_ = kEvaluationSeconds;
    float elapsed_ = 0.0f;
    float spawnTimer_ = 0.15f;
    float fireCooldown_ = 0.0f;
    float recoilBloom_ = 0.0f;

    int ammoInMag_ = 15;
    int magCapacity_ = 15;
    bool isReloading_ = false;
    float reloadTimer_ = 0.0f;
    float reloadDuration_ = 1.2f;

    std::uint32_t rngState_ = 0x6d2b79f5u;
    std::array<Target, kMaxTargets> targets_{};
    std::vector<ShotRecord> shots_{};

    int shotsFired_ = 0;
    int hits_ = 0;
    int misses_ = 0;
    int bullseyes_ = 0;
    int headshots_ = 0;
    int bonusHits_ = 0;
    int expiredTargets_ = 0;
    int totalPoints_ = 0;
    int currentStreak_ = 0;
    int bestStreak_ = 0;
    float fastestHit_ = -1.0f;
    double reactionTimeSum_ = 0.0;
    int reactionTimeSamples_ = 0;
    std::optional<std::size_t> bestShotIndex_{};
};

class RunHistory {
public:
    void Append(int score);
    bool SaveToFile(const std::string& path, std::string_view lastPlayerName,
                    bool musicMuted, bool sfxEnabled,
                    float masterVolume = 1.0f, float musicVolume = 0.65f, float sfxVolume = 1.0f,
                    bool infiniteAmmo = false) const;
    bool LoadFromFile(const std::string& path, std::string& lastPlayerNameOut,
                      bool& musicMutedOut, bool& sfxEnabledOut,
                      float* masterVolumeOut = nullptr, float* musicVolumeOut = nullptr,
                      float* sfxVolumeOut = nullptr, bool* infiniteAmmoOut = nullptr);

    [[nodiscard]] const std::array<int, kHistoryLength>& Scores() const noexcept { return scores_; }
    [[nodiscard]] int Count() const noexcept { return count_; }
    [[nodiscard]] unsigned long TotalRunsCompleted() const noexcept { return totalRunsCompleted_; }
    [[nodiscard]] int PersonalBestScore() const noexcept { return personalBestScore_; }
    [[nodiscard]] bool IsNewBest() const noexcept { return isNewBest_; }

private:
    std::array<int, kHistoryLength> scores_{};
    int count_ = 0;
    unsigned long totalRunsCompleted_ = 0;
    int personalBestScore_ = 0;
    bool isNewBest_ = false;
};

}  // namespace sr
