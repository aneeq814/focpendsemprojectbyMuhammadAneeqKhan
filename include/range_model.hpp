// ============================================================================
// range_model.hpp — Core Shooting Range Rules, Data Structures, and Save Data
// ============================================================================
// This header defines the "brain" of the game with ZERO graphics or audio code.
// It contains:
//   1. Game constants (screen size, timers, scoring multipliers, lane bounds)
//   2. Enums (which screen is active, which drill mode, which target type)
//   3. Structs (Gun, Target, ShotRecord, TriggerOutcome, UpdateEvents, etc.)
//   4. Helper functions (clamping, 2x2 rotation matrix, hit/score math)
//   5. Class Session (runs one complete shooting round)
//   6. Class RunHistory (stores recent scores, leaderboard, and save file)
// ============================================================================

#pragma once
#include<iostream>
#include <string>

namespace sr {

// ----------------------------------------------------------------------------
// Screen & Frame Rate Settings
// ----------------------------------------------------------------------------
const int kScreenWidth = 1280;
const int kScreenHeight = 720;
const int kTargetFps = 60;
const int kTopBarHeight = 58;
const int kBottomBarHeight = 40;

// ----------------------------------------------------------------------------
// Pass Scores & Drill Timers
// ----------------------------------------------------------------------------
const int kPassScore = 500;
const int kRapidPassScore = 250;
const int kPrecisionPassScore = 400;
const int kGunGamePassScore = 550;
const int kSurvivalPassScore = 450;

const float kEvaluationSeconds = 60.0f;
const float kRapidSeconds = 60.0f;
const float kPrecisionSeconds = 90.0f;
const float kGunGameSeconds = 75.0f;
const float kSurvivalStartSeconds = 20.0f;
const float kSurvivalMaxSeconds = 30.0f;

// ----------------------------------------------------------------------------
// Scoring, Target Effects, and Special Mechanics
// ----------------------------------------------------------------------------
const float kHitDisplaySeconds = 0.8f;      // How long a hit target stays visible
const float kBonusProbability = 0.20f;      // Base chance (20%) to spawn a gold bonus target
const int kBonusMultiplier = 3;             // Gold bonus target = 3x points
const int kHeadshotMultiplier = 2;          // Headshot = 2x points
const float kArmoredKillMultiplier = 1.5f;  // Breaking armor = 1.5x points
const float kNightOpsScoreMultiplier = 1.15f; // Night Ops darkness bonus = +15%

const float kExplosiveBlastRadius = 420.0f; // Radius of TNT canister explosion (pixels)
const int kExplosiveBasePoints = 20;        // Base points for shooting a TNT canister
const int kChronoBasePoints = 25;           // Base points for shooting a Chrono slow-mo orb
const float kBulletTimeDuration = 3.5f;     // Seconds of slow-motion after hitting Chrono orb
const float kBulletTimeScale = 0.35f;       // Targets move at 35% speed during slow-motion

const int kJuggernautKillBonus = 150;       // Bonus points for defeating the Boss target
const int kJuggernautHeadshotDamage = 3;    // Headshots deal 3 damage to Boss (body deals 1)
const float kJuggernautTimeBonus = 5.0f;    // Extra seconds awarded for defeating Boss
const int kHostagePenalty = 40;             // Points lost when shooting a blue NO-SHOOT target

// ----------------------------------------------------------------------------
// Streaks, Active Reload, Gun Game, and Survival Rules
// ----------------------------------------------------------------------------
const int kStreakMilestoneStep = 5;         // Award streak bonus every 5 consecutive hits
const int kStreakMilestoneBonus = 5;        // Extra points per streak milestone
const float kComboWindowSeconds = 3.2f;     // Seconds before an active combo streak expires

const float kActiveReloadMin = 0.48f;       // Start of the gold Active Reload window (48%)
const float kActiveReloadMax = 0.68f;       // End of the gold Active Reload window (68%)
const float kActiveReloadGuard = 0.12f;     // Ignore early reload presses before 12% progress
const float kActiveReloadJamPenalty = 0.50f; // Extra reload time if player misses the window
const float kActiveReloadBuffDuration = 3.0f; // Seconds of Steady Hands (+20% score) buff
const float kActiveReloadScoreBoost = 1.20f;  // +20% score multiplier while buff is active

const int kGunGameKillsPerTier = 4;         // Eliminations needed to upgrade to the next gun
const int kGunGameTierBonus = 25;           // Bonus points for upgrading a gun tier
const int kGunGameMasterBonus = 100;        // Bonus points for cycling through all 6 guns

const int kSurvivalStartLives = 3;          // Starting lives in Survival mode
const int kSurvivalKillsPerWave = 8;        // Eliminations needed to advance a wave
const int kSurvivalWaveBonus = 50;          // Bonus points for clearing a Survival wave

// Weapon Mastery & Cosmetic Unlock Thresholds
const int kMasteryTier1Kills = 10;          // Unlocks Carbon finish + Precision Dot reticle
const int kMasteryTier2Kills = 25;          // Unlocks Red Laser Sight + Holo Circle-Dot reticle
const int kMasteryTier3Headshots = 15;      // Unlocks Gold finish + Tactical Chevron reticle
const float kLaserSpreadScale = 0.88f;      // -12% hip-fire spread when Red Laser Sight is equipped

// ----------------------------------------------------------------------------
// Target Headshot Ellipse Ratios (relative to target torso radius)
// ----------------------------------------------------------------------------
const float kTargetHeadOffsetYRatio = -1.52f;
const float kTargetHeadRadiusXRatio = 0.27f;
const float kTargetHeadRadiusYRatio = 0.35f;

// ----------------------------------------------------------------------------
// Array Capacities, Rank Thresholds, and Firing Lane Boundaries
// ----------------------------------------------------------------------------
const int kMaxTargets = 32;
const int kGunCount = 6;
const int kNameMaxLength = 24;
const int kTermCount = 5;
const int kHistoryLength = 5;
const int kLeaderboardSize = 10;
const int kMaxPelletsPerShot = 8;

const int kRankMarksman = 200;
const int kRankSharpshooter = 400;
const int kRankExpert = 600;

const float kLaneLeft = 36.0f;
const float kLaneRight = 1244.0f;
const float kLaneTop = 96.0f;
const float kLaneBottom = 574.0f;

// ----------------------------------------------------------------------------
// Enums (Named integer constants that make state checks easy to read)
// ----------------------------------------------------------------------------

// Which screen the application is currently showing
enum GameState {
    STATE_MAIN_MENU = 0,
    STATE_HOW_TO_PLAY,
    STATE_TERMS_AND_NAME,
    STATE_GUN_VAULT,
    STATE_SHOOTING_RANGE,
    STATE_END_CLIPBOARD,
    STATE_ENDING_SCREEN
};

// Which shooting challenge mode the player selected
enum DrillMode {
    DRILL_EVALUATION = 0,
    DRILL_RAPID,
    DRILL_PRECISION,
    DRILL_GUN_GAME,
    DRILL_SURVIVAL,
    DRILL_FREE_PRACTICE,
    DRILL_COUNT
};

// Whether holding the mouse button keeps firing or requires separate clicks
enum FireMode {
    FIRE_SEMI_AUTO = 0,
    FIRE_AUTOMATIC
};

// Every kind of target that can appear downrange
enum TargetKind {
    TARGET_STANDARD = 0,
    TARGET_BONUS,
    TARGET_ARMORED,
    TARGET_HOSTAGE,
    TARGET_EXPLOSIVE,
    TARGET_CHRONO,
    TARGET_JUGGERNAUT
};

// Current status of the Active Reload mini-game during a reload
enum ActiveReloadState {
    RELOAD_NONE = 0,
    RELOAD_READY,
    RELOAD_PERFECT,
    RELOAD_JAMMED
};

// Immediate result returned when the player presses R during a reload
enum ActiveReloadResult {
    ACTIVE_RELOAD_IGNORED = 0,
    ACTIVE_RELOAD_PERFECT,
    ACTIVE_RELOAD_JAMMED
};

// Unlockable visual weapon finishes earned through per-gun mastery
enum GunFinish {
    FINISH_STANDARD = 0,
    FINISH_CARBON,
    FINISH_GOLD,
    FINISH_COUNT
};

// Unlockable custom aiming reticle styles
enum ReticleStyle {
    RETICLE_CLASSIC = 0,
    RETICLE_DOT,
    RETICLE_HOLO,
    RETICLE_CHEVRON,
    RETICLE_COUNT
};

// Per-weapon lifetime mastery stats and equipped cosmetics (persisted in save file)
struct WeaponMastery {
    int kills = 0;
    int headshots = 0;
    GunFinish finish = FINISH_STANDARD;
    bool laserEnabled = false;
};

// Summary of newly earned unlocks after recording a completed run's stats
struct MasteryUnlockReport {
    bool unlockedCarbon = false;
    bool unlockedLaser = false;
    bool unlockedGold = false;
    bool unlockedDotReticle = false;
    bool unlockedHoloReticle = false;
    bool unlockedChevronReticle = false;
    int unlockedGunIndex = -1;

    bool AnyUnlocked() const {
        return unlockedCarbon || unlockedLaser || unlockedGold ||
               unlockedDotReticle || unlockedHoloReticle || unlockedChevronReticle;
    }
};

// ----------------------------------------------------------------------------
// Data Structs
// ----------------------------------------------------------------------------

// Describes the fixed stats of one of the 6 weapons in the Gun Vault
struct Gun {
    const char* name;
    const char* wrappedDescription;
    const char* roleTag;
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

    bool IsAutomatic() const {
        return fireMode == FIRE_AUTOMATIC;
    }

    const char* FireModeLabel() const {
        if (IsAutomatic()) {
            return "Automatic";
        }
        return "Semi-automatic";
    }
};

// Represents one live (or recently hit) target on the shooting lane
struct Target {
    bool active = false;
    bool isBonus = false;
    bool isHit = false;
    bool isHeadshot = false;
    TargetKind kind = TARGET_STANDARD;

    int armorHp = 0;
    int maxArmorHp = 0;
    float armorFlashTimer = 0.0f;

    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;

    float radius = 50.0f;
    float maxLifetime = 4.5f;
    float timeRemaining = 4.5f;
    float spawnProgress = 1.0f;

    float hitDisplayTimer = 0.0f;
    float hitX = 0.0f;
    float hitY = 0.0f;
    float steeringTimer = 0.0f;

    bool IsBonusTarget() const {
        return isBonus || kind == TARGET_BONUS;
    }

    bool IsArmored() const {
        return kind == TARGET_ARMORED;
    }

    bool IsHostage() const {
        return kind == TARGET_HOSTAGE;
    }

    bool IsExplosive() const {
        return kind == TARGET_EXPLOSIVE;
    }

    bool IsChrono() const {
        return kind == TARGET_CHRONO;
    }

    bool IsJuggernaut() const {
        return kind == TARGET_JUGGERNAUT;
    }

    bool IsUtility() const {
        return kind == TARGET_EXPLOSIVE || kind == TARGET_CHRONO;
    }
};

// Stores the history of a single pellet/bullet fired during a session
// (used on the End Clipboard to replay every bullet hole on the paper target)
struct ShotRecord {
    float x = 0.0f;
    float y = 0.0f;
    float relX = 0.0f;
    float relY = 0.0f;
    float reactionTime = -1.0f;
    float referenceRadius = 0.0f;
    int points = 0;
    int ringScore = 0;
    bool isHit = false;
    bool isBonus = false;
    bool isHeadshot = false;
    bool isArmored = false;
    bool isArmorChip = false;
    bool isHostageHit = false;
};

// Summary returned by Session::Trigger() so App knows which sounds/VFX to play
struct TriggerOutcome {
    bool fired = false;
    bool dryFired = false;
    bool reloadStarted = false;

    bool hitBonus = false;
    bool hitBullseye = false;
    bool hitHeadshot = false;
    bool streakMilestone = false;

    bool hitArmorChip = false;
    bool hitArmorBreak = false;
    bool hitHostage = false;
    bool hitExplosive = false;
    bool hitChrono = false;

    bool hitBossChip = false;
    bool hitBossDefeated = false;
    bool bossSpawned = false;
    bool bossLifeRestored = false;

    bool gunGamePromoted = false;
    bool gunGameMastered = false;
    bool survivalWaveUp = false;
    bool survivalLifeRestored = false;

    int hitsInShot = 0;
    int missesInShot = 0;
    int pointsEarned = 0;
    int streakBonusAwarded = 0;
    int pelletCount = 0;
    int hostagePenalty = 0;
    int explosiveKills = 0;
    int bossDamageDealt = 0;
    int promotedGunIndex = -1;
    int newWave = 0;

    float timeBonusAdded = 0.0f;
    float hitCenterX = 0.0f;
    float hitCenterY = 0.0f;
    float blastCenterX = 0.0f;
    float blastCenterY = 0.0f;

    ShotRecord pellets[kMaxPelletsPerShot];
};

// Summary returned by Session::Update() for time-based events each frame
struct UpdateEvents {
    bool reloadCompleted = false;
    bool sessionEnded = false;
    int countdownTickSecond = -1;
    int survivalLivesLost = 0;
    float escapedX = 0.0f;
    float escapedY = 0.0f;
};

// Configuration values for each of the 6 drill modes
struct DrillConfig {
    DrillMode mode;
    const char* label;
    const char* shortLabel;
    const char* subtitle;
    float durationSeconds;
    int passScore;
    float minRadius;
    float maxRadius;
    float spawnMin;
    float spawnMax;
    float bonusProbability;
    float bonusSpeedScale;
    float armoredProbability;
    float hostageProbability;
    bool untimed;
};

// ----------------------------------------------------------------------------
// Global Read-Only Tables (defined in src/range_model.cpp)
// ----------------------------------------------------------------------------
extern const Gun kGuns[kGunCount];
extern const char* const kTermsTitles[kTermCount];
extern const char* const kTermsText[kTermCount];

// ----------------------------------------------------------------------------
// Standalone Utility & Math Functions
// ----------------------------------------------------------------------------
float ClampFloat(float value, float low, float high);
int ClampInt(int value, int low, int high);

// 2D Matrix Algebra: builds a 2x2 rotation matrix and rotates a 2D point
void BuildRotationMatrix2D(float angleDeg, float matrix[2][2]);
void MultiplyMatrix2x2Vec(const float matrix[2][2], float x, float y, float& outX, float& outY);

DrillConfig GetDrillConfig(DrillMode mode);
bool IsInsideFiringArea(float x, float y);
bool IsInsideHeadshotZone(const Target& target, float x, float y);
bool IsInsideTargetHitbox(const Target& target, float x, float y);
int CalculateRingScore(float distance, float radius);
int CalculatePoints(int ringScore, bool bonus, float multiplier, bool headshot = false);
float ComboMultiplierForStreak(int streak);
const char* ComboTierLabel(int streak);
const char* GunFinishLabel(GunFinish finish);
const char* ReticleStyleLabel(ReticleStyle style);
const char* MasteryTierLabel(int kills, int headshots);
const char* DetermineRank(int score, int passScore = kPassScore);
bool HasPlayerName(const std::string& name);
std::string TrimWhitespace(const std::string& text);
bool AllTermsChecked(const bool checked[kTermCount]);
bool AllTermsCheckedRecursive(const bool checked[kTermCount], int index);

// ----------------------------------------------------------------------------
// Class Session — Holds all state and rules for one active shooting round
// ----------------------------------------------------------------------------
class Session {
public:
    Session() {
        Dispose();
    }

    ~Session() {
        Dispose();
    }

    // Lifecycle & control
    void Start(DrillMode mode, const Gun& gun, unsigned int seed);
    void SwitchWeapon(const Gun& gun);
    void Dispose();

    void Abort() {
        Dispose();
    }

    // Per-frame update & player actions
    UpdateEvents Update(float deltaSeconds, const Gun& gun);

    void FinishPractice() {
        if (isFreePractice_) {
            finished_ = true;
        }
    }

    bool StartReload(const Gun& gun);
    ActiveReloadResult TryActiveReload(const Gun& gun);
    TriggerOutcome Trigger(const Gun& gun, float x, float y, bool pressed, bool held);
    bool RecordImpact(const Gun& gun, float x, float y);
    bool SpawnTarget();

    void SetAimPosition(float x, float y) {
        aimX_ = x;
        aimY_ = y;
    }

    // Computed stats & helper getters
    float Accuracy() const;
    float CurrentSpreadPx(const Gun& gun) const;
    float ReloadProgress() const;

    float ComboMultiplier() const {
        return ComboMultiplierForStreak(currentStreak_);
    }

    float ComboTimerRatio() const {
        if (currentStreak_ <= 0) {
            return 0.0f;
        }
        return ClampFloat(comboTimer_ / kComboWindowSeconds, 0.0f, 1.0f);
    }

    ActiveReloadState ReloadState() const {
        return activeReloadState_;
    }

    bool HasActiveReloadBuff() const {
        return activeReloadBuffTimer_ > 0.0f;
    }

    float ActiveReloadBuffRatio() const {
        return ClampFloat(activeReloadBuffTimer_ / kActiveReloadBuffDuration, 0.0f, 1.0f);
    }

    int PassScore() const {
        return GetDrillConfig(mode_).passScore;
    }

    bool IsPassed() const {
        return totalPoints_ >= PassScore();
    }

    // Mode & timer getters
    DrillMode Mode() const { return mode_; }
    bool IsFreePractice() const { return isFreePractice_; }
    bool IsGunGame() const { return mode_ == DRILL_GUN_GAME; }
    bool IsSurvival() const { return mode_ == DRILL_SURVIVAL; }
    bool IsFinished() const { return finished_; }
    float TimeLeft() const { return timeLeft_; }
    float Elapsed() const { return elapsed_; }

    // Ammo & modifiers
    int AmmoInMag() const { return ammoInMag_; }
    int MagCapacity() const { return magCapacity_; }
    bool IsReloading() const { return isReloading_; }
    bool InfiniteAmmo() const { return infiniteAmmo_; }
    void SetInfiniteAmmo(bool enabled) { infiniteAmmo_ = enabled; }
    bool NightOps() const { return nightOps_; }
    void SetNightOps(bool enabled) { nightOps_ = enabled; }
    bool LaserSightActive() const { return laserSightActive_; }
    void SetLaserSightActive(bool enabled) { laserSightActive_ = enabled; }
    int GunKills(int gunIndex) const;
    int GunHeadshots(int gunIndex) const;

    // Bullet-time & boss
    bool IsBulletTimeActive() const { return bulletTimeTimer_ > 0.0f; }
    float BulletTimeRatio() const { return ClampFloat(bulletTimeTimer_ / kBulletTimeDuration, 0.0f, 1.0f); }
    const Target* ActiveBoss() const;
    bool SpawnJuggernautBoss();

    // Target & shot arrays
    const Target* Targets() const { return targets_; }
    Target* TargetsMut() { return targets_; }
    const ShotRecord* Shots() const { return shots_; }
    int ShotCount() const { return shotCount_; }

    // Scoreboard counters
    int ShotsFired() const { return shotsFired_; }
    int Hits() const { return hits_; }
    int Misses() const { return misses_; }
    int Bullseyes() const { return bullseyes_; }
    int Headshots() const { return headshots_; }
    int ArmoredDefeated() const { return armoredDefeated_; }
    int HostageHits() const { return hostageHits_; }
    int PerfectReloads() const { return perfectReloads_; }
    int BossesDefeated() const { return bossesDefeated_; }
    int ExplosiveKillsTotal() const { return explosiveKillsTotal_; }
    int TotalPoints() const { return totalPoints_; }
    int CurrentStreak() const { return currentStreak_; }
    int BestStreak() const { return bestStreak_; }
    float FastestHit() const { return fastestHit_; }
    int BestShotIndex() const { return bestShotIndex_; }

    // Gun Game & Survival progression getters
    int GunGameGunIndex() const { return gunGameGunIndex_; }
    int GunGameKillsInTier() const { return gunGameKillsInTier_; }
    int GunGameMasteries() const { return gunGameMasteries_; }
    int SurvivalLives() const { return survivalLives_; }
    int SurvivalWave() const { return survivalWave_; }
    int SurvivalKillsInWave() const { return survivalKillsInWave_; }

    // Helpers used exclusively by unit tests
    void SetTimeLeftForTest(float timeLeft) { timeLeft_ = timeLeft; }
    void SetFireCooldownForTest(float cooldownSeconds) { fireCooldown_ = cooldownSeconds; }

private:
    float RandomUnit();

    float RandomBetween(float low, float high) {
        return low + (high - low) * RandomUnit();
    }

    void SteerBonus(Target& target);
    void AppendShot(const ShotRecord& record);
    ShotRecord ResolveImpact(const Gun& gun, float x, float y, TriggerOutcome* outcome, bool resetStreakOnMiss);
    void HandleEliminationProgression(const Target& target, bool isHeadshot, TriggerOutcome* outcome);

    // Mode & flags
    DrillMode mode_ = DRILL_EVALUATION;
    bool isFreePractice_ = false;
    bool finished_ = false;
    bool infiniteAmmo_ = false;
    bool nightOps_ = false;
    bool laserSightActive_ = false;
    bool isReloading_ = false;
    ActiveReloadState activeReloadState_ = RELOAD_NONE;

    // Timers & weapon physics
    float timeLeft_ = kEvaluationSeconds;
    float elapsed_ = 0.0f;
    float spawnTimer_ = 0.15f;
    float fireCooldown_ = 0.0f;
    float recoilBloom_ = 0.0f;
    float reloadTimer_ = 0.0f;
    float reloadDuration_ = 1.2f;
    float comboTimer_ = 0.0f;
    float activeReloadBuffTimer_ = 0.0f;
    float bulletTimeTimer_ = 0.0f;

    // Aim & ammo
    float aimX_ = -1000.0f;
    float aimY_ = -1000.0f;
    int ammoInMag_ = 15;
    int magCapacity_ = 15;
    unsigned int rngState_ = 0x6d2b79f5u;

    // Targets (fixed 1D array) and Shot Log (dynamic heap array using new[] / delete[])
    Target targets_[kMaxTargets];
    ShotRecord* shots_ = nullptr;
    int shotCount_ = 0;
    int shotCapacity_ = 0;

    // Session statistics
    int shotsFired_ = 0;
    int hits_ = 0;
    int misses_ = 0;
    int bullseyes_ = 0;
    int headshots_ = 0;
    int armoredDefeated_ = 0;
    int hostageHits_ = 0;
    int perfectReloads_ = 0;
    int bossesDefeated_ = 0;
    int explosiveKillsTotal_ = 0;
    int totalPoints_ = 0;
    int currentStreak_ = 0;
    int bestStreak_ = 0;
    int bestShotIndex_ = -1;
    float fastestHit_ = -1.0f;

    // Mode-specific progression counters
    int gunGameGunIndex_ = 0;
    int gunGameKillsInTier_ = 0;
    int gunGameMasteries_ = 0;
    int survivalLives_ = kSurvivalStartLives;
    int survivalWave_ = 1;
    int survivalKillsInWave_ = 0;

    // Per-gun elimination and headshot tallies recorded during this session
    int sessionGunKills_[kGunCount] = {};
    int sessionGunHeadshots_[kGunCount] = {};
};

// ----------------------------------------------------------------------------
// Leaderboard & Persistent Save History
// ----------------------------------------------------------------------------

// One row in the Top-10 leaderboard
struct LeaderboardEntry {
    std::string name;
    int score = 0;
};

// Stores recent run scores, Personal Best, Top-10 leaderboard, and handles Save/Load
class RunHistory {
public:
    void Append(int score);
    bool RecordLeaderboardScore(const std::string& playerName, int score);
    void ClearLeaderboard();
    int GetSortedScoresDescending(int outScores[kHistoryLength]) const;

    bool SaveToFile(const std::string& path,
                    const std::string& lastPlayerName,
                    bool musicMuted,
                    bool sfxEnabled,
                    float masterVolume = 1.0f,
                    float musicVolume = 0.65f,
                    float sfxVolume = 1.0f,
                    bool infiniteAmmo = false,
                    bool nightOps = false) const;

    bool LoadFromFile(const std::string& path,
                      std::string& lastPlayerNameOut,
                      bool& musicMutedOut,
                      bool& sfxEnabledOut,
                      float* masterVolumeOut = nullptr,
                      float* musicVolumeOut = nullptr,
                      float* sfxVolumeOut = nullptr,
                      bool* infiniteAmmoOut = nullptr,
                      bool* nightOpsOut = nullptr);

    const int* Scores() const { return scores_; }
    int Count() const { return count_; }
    const LeaderboardEntry* Leaderboard() const { return leaderboard_; }
    int LeaderboardCount() const { return leaderboardCount_; }
    unsigned long TotalRunsCompleted() const { return totalRunsCompleted_; }
    int PersonalBestScore() const { return personalBestScore_; }
    bool IsNewBest() const { return isNewBest_; }

    // Weapon Mastery & Cosmetic Unlock API
    const WeaponMastery& GunMastery(int gunIndex) const;
    int MasteryTier(int gunIndex) const;
    bool IsFinishUnlocked(int gunIndex, GunFinish finish) const;
    bool IsLaserUnlocked(int gunIndex) const;
    bool IsGunLaserEquipped(int gunIndex) const;
    bool IsReticleUnlocked(ReticleStyle style) const;
    ReticleStyle EquippedReticle() const { return reticleStyle_; }

    MasteryUnlockReport RecordWeaponStats(int gunIndex, int addedKills, int addedHeadshots);
    bool CycleGunFinish(int gunIndex);
    bool SetGunFinish(int gunIndex, GunFinish finish);
    bool ToggleGunLaser(int gunIndex);
    bool SetGunLaser(int gunIndex, bool enabled);
    bool CycleReticleStyle();
    bool SetReticleStyle(ReticleStyle style);
    void ResetMastery();

private:
    void SortLeaderboardDescending();
    void SanitizeMastery();

    int scores_[kHistoryLength] = {};
    int count_ = 0;
    int personalBestScore_ = 0;
    LeaderboardEntry leaderboard_[kLeaderboardSize];
    int leaderboardCount_ = 0;
    unsigned long totalRunsCompleted_ = 0;
    bool isNewBest_ = false;
    WeaponMastery mastery_[kGunCount] = {};
    ReticleStyle reticleStyle_ = RETICLE_CLASSIC;
};

}  // namespace sr
