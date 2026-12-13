#pragma once

#include <string>

namespace sr {

const int kScreenWidth = 1280, kScreenHeight = 720, kTargetFps = 60;
const int kTopBarHeight = 58, kBottomBarHeight = 40;
const int kPassScore = 1000, kRapidPassScore = 400, kPrecisionPassScore = 700;
const float kEvaluationSeconds = 60.0f, kRapidSeconds = 60.0f, kPrecisionSeconds = 90.0f;
const float kHitDisplaySeconds = 0.8f, kBonusProbability = 0.20f;
const int kBonusMultiplier = 3, kHeadshotMultiplier = 2;
const int kStreakMilestoneStep = 5, kStreakMilestoneBonus = 5;
const float kTargetHeadOffsetYRatio = -1.52f, kTargetHeadRadiusXRatio = 0.27f, kTargetHeadRadiusYRatio = 0.35f;

const int kMaxTargets = 32, kGunCount = 6, kNameMaxLength = 24;
const int kTermCount = 5, kHistoryLength = 5, kLeaderboardSize = 10, kMaxPelletsPerShot = 8;
const int kRankMarksman = 600, kRankSharpshooter = 1100, kRankExpert = 1600;
const float kLaneLeft = 36.0f, kLaneRight = 1244.0f, kLaneTop = 96.0f, kLaneBottom = 574.0f;

enum GameState {
    STATE_MAIN_MENU = 0, STATE_HOW_TO_PLAY, STATE_TERMS_AND_NAME,
    STATE_GUN_VAULT, STATE_SHOOTING_RANGE, STATE_END_CLIPBOARD, STATE_ENDING_SCREEN
};
enum DrillMode { DRILL_EVALUATION = 0, DRILL_RAPID, DRILL_PRECISION, DRILL_FREE_PRACTICE };
enum FireMode { FIRE_SEMI_AUTO = 0, FIRE_AUTOMATIC };

struct Gun {
    const char* name;
    const char* wrappedDescription;
    const char* roleTag;
    FireMode fireMode;
    float scoreMultiplier, range;
    int ammoCapacity;
    float accuracy, fireRate;
    int pelletsPerShot;
    float reloadSeconds, recoilPerShot, recoilRecovery, shakeIntensity;
    bool IsAutomatic() const { return fireMode == FIRE_AUTOMATIC; }
    const char* FireModeLabel() const { return IsAutomatic() ? "Automatic" : "Semi-automatic"; }
};

struct Target {
    bool active = false, isBonus = false, isHit = false, isHeadshot = false;
    float x = 0.0f, y = 0.0f, vx = 0.0f, vy = 0.0f;
    float radius = 50.0f, maxLifetime = 4.5f, timeRemaining = 4.5f, spawnProgress = 1.0f;
    float hitDisplayTimer = 0.0f, hitX = 0.0f, hitY = 0.0f, steeringTimer = 0.0f;
};

struct ShotRecord {
    float x = 0.0f, y = 0.0f, relX = 0.0f, relY = 0.0f;
    float reactionTime = -1.0f, referenceRadius = 0.0f;
    int points = 0, ringScore = 0;
    bool isHit = false, isBonus = false, isHeadshot = false;
};

struct TriggerOutcome {
    bool fired = false, dryFired = false, reloadStarted = false;
    bool hitBonus = false, hitBullseye = false, hitHeadshot = false, streakMilestone = false;
    int hitsInShot = 0, missesInShot = 0, pointsEarned = 0, streakBonusAwarded = 0, pelletCount = 0;
    float hitCenterX = 0.0f, hitCenterY = 0.0f;
    ShotRecord pellets[kMaxPelletsPerShot];
};

struct UpdateEvents {
    bool reloadCompleted = false, sessionEnded = false;
    int countdownTickSecond = -1;
};

struct DrillConfig {
    DrillMode mode;
    const char* label;
    const char* shortLabel;
    const char* subtitle;
    float durationSeconds;
    int passScore;
    float minRadius, maxRadius, spawnMin, spawnMax, bonusProbability, bonusSpeedScale;
    bool untimed;
};

extern const Gun kGuns[kGunCount];
extern const char* const kTermsTitles[kTermCount];
extern const char* const kTermsText[kTermCount];

float ClampFloat(float value, float low, float high);
int ClampInt(int value, int low, int high);

// 2D Matrix Algebra (Lectures 31-32)
void BuildRotationMatrix2D(float angleDeg, float matrix[2][2]);
void MultiplyMatrix2x2Vec(const float matrix[2][2], float x, float y, float& outX, float& outY);

DrillConfig GetDrillConfig(DrillMode mode);
bool IsInsideFiringArea(float x, float y);
bool IsInsideHeadshotZone(const Target& target, float x, float y);
bool IsInsideTargetHitbox(const Target& target, float x, float y);
int CalculateRingScore(float distance, float radius);
int CalculatePoints(int ringScore, bool bonus, float multiplier, bool headshot = false);
const char* DetermineRank(int score, int passScore = kPassScore);
bool HasPlayerName(const std::string& name);
std::string TrimWhitespace(const std::string& text);
bool AllTermsChecked(const bool checked[kTermCount]);
bool AllTermsCheckedRecursive(const bool checked[kTermCount], int index);

class Session {
public:
    Session() { Dispose(); }
    ~Session() { Dispose(); }

    void Start(DrillMode mode, const Gun& gun, unsigned int seed);
    void SwitchWeapon(const Gun& gun);
    void Dispose();
    void Abort() { Dispose(); }

    UpdateEvents Update(float dt, const Gun& gun);
    void FinishPractice() { if (isFreePractice_) finished_ = true; }
    bool StartReload(const Gun& gun);
    TriggerOutcome Trigger(const Gun& gun, float x, float y, bool pressed, bool held);
    bool RecordImpact(const Gun& gun, float x, float y);
    bool SpawnTarget();

    float Accuracy() const;
    float CurrentSpreadPx(const Gun& gun) const;
    float ReloadProgress() const;
    int PassScore() const { return GetDrillConfig(mode_).passScore; }
    bool IsPassed() const { return totalPoints_ >= PassScore(); }

    DrillMode Mode() const { return mode_; }
    bool IsFreePractice() const { return isFreePractice_; }
    bool IsFinished() const { return finished_; }
    float TimeLeft() const { return timeLeft_; }
    float Elapsed() const { return elapsed_; }
    int AmmoInMag() const { return ammoInMag_; }
    int MagCapacity() const { return magCapacity_; }
    bool IsReloading() const { return isReloading_; }
    bool InfiniteAmmo() const { return infiniteAmmo_; }
    void SetInfiniteAmmo(bool enabled) { infiniteAmmo_ = enabled; }

    const Target* Targets() const { return targets_; }
    Target* TargetsMut() { return targets_; }
    const ShotRecord* Shots() const { return shots_; }
    int ShotCount() const { return shotCount_; }

    int ShotsFired() const { return shotsFired_; }
    int Hits() const { return hits_; }
    int Misses() const { return misses_; }
    int Bullseyes() const { return bullseyes_; }
    int Headshots() const { return headshots_; }
    int TotalPoints() const { return totalPoints_; }
    int CurrentStreak() const { return currentStreak_; }
    int BestStreak() const { return bestStreak_; }
    float FastestHit() const { return fastestHit_; }
    int BestShotIndex() const { return bestShotIndex_; }

    void SetTimeLeftForTest(float timeLeft) { timeLeft_ = timeLeft; }
    void SetFireCooldownForTest(float cd) { fireCooldown_ = cd; }

private:
    float RandomUnit();
    float RandomBetween(float low, float high) { return low + (high - low) * RandomUnit(); }
    void SteerBonus(Target& target);
    void AppendShot(const ShotRecord& record);
    ShotRecord ResolveImpact(const Gun& gun, float x, float y, TriggerOutcome* outcome);

    DrillMode mode_ = DRILL_EVALUATION;
    bool isFreePractice_ = false, finished_ = false, infiniteAmmo_ = false, isReloading_ = false;
    float timeLeft_ = kEvaluationSeconds, elapsed_ = 0.0f, spawnTimer_ = 0.15f;
    float fireCooldown_ = 0.0f, recoilBloom_ = 0.0f, reloadTimer_ = 0.0f, reloadDuration_ = 1.2f;
    int ammoInMag_ = 15, magCapacity_ = 15;
    unsigned int rngState_ = 0x6d2b79f5u;

    Target targets_[kMaxTargets];           // Fixed 1D array (Stack/member)
    ShotRecord* shots_ = nullptr;           // Dynamic Heap array (new[] / delete[])
    int shotCount_ = 0, shotCapacity_ = 0;

    int shotsFired_ = 0, hits_ = 0, misses_ = 0, bullseyes_ = 0, headshots_ = 0;
    int totalPoints_ = 0, currentStreak_ = 0, bestStreak_ = 0, bestShotIndex_ = -1;
    float fastestHit_ = -1.0f;
};

struct LeaderboardEntry {
    std::string name;
    int score = 0;
};

class RunHistory {
public:
    void Append(int score);
    bool RecordLeaderboardScore(const std::string& playerName, int score);
    int GetSortedScoresDescending(int outScores[kHistoryLength]) const;
    bool SaveToFile(const std::string& path, const std::string& lastPlayerName,
                    bool musicMuted, bool sfxEnabled, float masterVolume = 1.0f,
                    float musicVolume = 0.65f, float sfxVolume = 1.0f, bool infiniteAmmo = false) const;
    bool LoadFromFile(const std::string& path, std::string& lastPlayerNameOut,
                      bool& musicMutedOut, bool& sfxEnabledOut, float* masterVolumeOut = nullptr,
                      float* musicVolumeOut = nullptr, float* sfxVolumeOut = nullptr,
                      bool* infiniteAmmoOut = nullptr);

    const int* Scores() const { return scores_; }
    int Count() const { return count_; }
    const LeaderboardEntry* Leaderboard() const { return leaderboard_; }
    int LeaderboardCount() const { return leaderboardCount_; }
    unsigned long TotalRunsCompleted() const { return totalRunsCompleted_; }
    int PersonalBestScore() const { return personalBestScore_; }
    bool IsNewBest() const { return isNewBest_; }

private:
    void SortLeaderboardDescending();

    int scores_[kHistoryLength] = {};
    int count_ = 0, personalBestScore_ = 0;
    LeaderboardEntry leaderboard_[kLeaderboardSize];
    int leaderboardCount_ = 0;
    unsigned long totalRunsCompleted_ = 0;
    bool isNewBest_ = false;
};

}  // namespace sr
