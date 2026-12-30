// ============================================================================
// range_model.cpp — Core Shooting Range Simulation, Rules, and Save System
// ============================================================================
// This file implements all of the game's core logic with ZERO graphics or
// sound code. Everything here is pure C++ math, arrays, pointers, recursion,
// and file input/output.
//
// Major sections in this file:
//   1. Private File-Local Helpers
//        - Linear Search (FindFreeTargetSlot)
//        - Recursion (FindHitTargetRecursive)
//        - Safe text-to-number parsing and string cleaning
//   2. Read-Only Game Data Tables
//        - Weapon specifications (kGuns)
//        - Safety/Terms checklist text (kTermsTitles, kTermsText)
//   3. Standalone Utility, Math, and Scoring Functions
//        - Clamping, 2x2 Rotation Matrix, Drill configs, Hitbox checks,
//          Ring/Points/Combo/Rank formulas, Recursive checklist check
//   4. Class Session (One Complete Shooting Round)
//        - Resetting state, Dynamic heap array for shots (new[] / delete[])
//        - Random numbers, Target & Boss spawning
//        - Frame-by-frame simulation using pointer traversal (Target*)
//        - Reloading & Active Reload mini-game
//        - Gun Game & Survival progression
//        - Bullet impact resolution (Hostage, Explosive, Chrono, Boss,
//          Armored, Standard/Bonus, Miss)
//        - Firing the weapon and calculating spread / accuracy
//   5. Class RunHistory (Scores, Leaderboard, and Save/Load File I/O)
//        - Rolling recent-score history and Personal Best
//        - Top-10 Leaderboard (Insertion Sort)
//        - Selection Sort for descending recent scores
//        - Saving and loading player data via std::ofstream / std::ifstream
// ============================================================================

#include "range_model.hpp"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>

namespace sr {

// ============================================================================
// SECTION 1: Private File-Local Helper Functions
// ============================================================================
// Putting helpers inside an anonymous namespace makes them private to this
// .cpp file so other files cannot call them accidentally.
namespace {

// Multiplier to convert an angle in degrees into radians (pi / 180).
const float kDegreesToRadians = 3.14159265359f / 180.0f;

// ----------------------------------------------------------------------------
// Linear Search (FOCP Lecture 27):
// Scans the fixed 1D targets array from index 0 to kMaxTargets - 1 and
// returns the index of the first inactive (empty) slot.
// Returns -1 if all 32 target slots are currently occupied.
// ----------------------------------------------------------------------------
int FindFreeTargetSlot(const Target targets[kMaxTargets]) {
    for (int index = 0; index < kMaxTargets; ++index) {
        if (!targets[index].active) {
            return index;
        }
    }
    return -1;
}

// ----------------------------------------------------------------------------
// Recursion (FOCP Lectures 28-30):
// Scans the targets array from front-to-back (index 31 down to 0) to find
// the top-most live target hit by a bullet at (x, y).
//   - Base case 1: index < 0 means we checked every slot and found no hit.
//   - Base case 2: targets[index] is active, unhit, and hit by (x, y).
//   - Recursive step: check the next slot down (index - 1).
// ----------------------------------------------------------------------------
int FindHitTargetRecursive(const Target targets[kMaxTargets],
                           int index,
                           float x,
                           float y,
                           bool& isHeadshotOut,
                           int& ringScoreOut) {
    // Base case: we have moved past index 0 without finding a hit.
    if (index < 0) {
        return -1;
    }

    const Target& target = targets[index];

    if (target.active && !target.isHit) {
        // First check the smaller headshot ellipse above the torso.
        // A headshot always counts as a 5-point ring score.
        if (IsInsideHeadshotZone(target, x, y)) {
            isHeadshotOut = true;
            ringScoreOut = 5;
            return index;
        }

        // Otherwise check the circular torso hitbox using Euclidean distance.
        float deltaX = x - target.x;
        float deltaY = y - target.y;
        float distanceFromCenter = std::hypot(deltaX, deltaY);

        if (distanceFromCenter <= target.radius) {
            isHeadshotOut = false;
            ringScoreOut = CalculateRingScore(distanceFromCenter, target.radius);
            return index;
        }
    }

    // Recursive step: check the target behind this one.
    return FindHitTargetRecursive(targets, index - 1, x, y, isHeadshotOut, ringScoreOut);
}

// ----------------------------------------------------------------------------
// Safely converts a text string (like "420") into an integer.
// Returns true and writes outValue on success; returns false on invalid text.
// ----------------------------------------------------------------------------
bool ParseIntSafe(const std::string& text, int& outValue) {
    if (text.empty()) {
        return false;
    }

    char* endPointer = nullptr;
    long parsedLong = std::strtol(text.c_str(), &endPointer, 10);

    // If endPointer did not move past the start, no digits were parsed.
    if (endPointer == text.c_str()) {
        return false;
    }

    outValue = static_cast<int>(parsedLong);
    return true;
}

// ----------------------------------------------------------------------------
// Safely converts a text string (like "0.65") into a finite float.
// Returns true and writes outValue on success; returns false on invalid text.
// ----------------------------------------------------------------------------
bool ParseFloatSafe(const std::string& text, float& outValue) {
    if (text.empty()) {
        return false;
    }

    char* endPointer = nullptr;
    float parsedFloat = std::strtof(text.c_str(), &endPointer);

    // Reject if no number was read or if the result is NaN / infinity.
    if (endPointer == text.c_str() || !std::isfinite(parsedFloat)) {
        return false;
    }

    outValue = parsedFloat;
    return true;
}

// ----------------------------------------------------------------------------
// Compares two strings letter-by-letter while ignoring UPPER/lower case.
// Used so "Alice" and "alice" count as the same player on the leaderboard.
// ----------------------------------------------------------------------------
bool EqualsIgnoreCase(const std::string& first, const std::string& second) {
    if (first.size() != second.size()) {
        return false;
    }

    for (std::size_t index = 0; index < first.size(); ++index) {
        unsigned char firstChar = static_cast<unsigned char>(first[index]);
        unsigned char secondChar = static_cast<unsigned char>(second[index]);

        int lowerFirst = std::tolower(firstChar);
        int lowerSecond = std::tolower(secondChar);

        if (lowerFirst != lowerSecond) {
            return false;
        }
    }

    return true;
}

// ----------------------------------------------------------------------------
// Cleans a player name before storing it on the leaderboard:
//   1. Keeps only printable ASCII characters 32..125 (strips control chars
//      and '|' so the save-file delimiter cannot be broken).
//   2. Trims leading and trailing spaces.
//   3. Cuts the name down to kNameMaxLength if it is too long.
// ----------------------------------------------------------------------------
std::string SanitizeLeaderboardName(const std::string& rawName) {
    std::string cleaned;
    cleaned.reserve(rawName.size());

    for (std::size_t index = 0; index < rawName.size(); ++index) {
        unsigned char ch = static_cast<unsigned char>(rawName[index]);
        if (ch >= 32 && ch <= 125) {
            cleaned.push_back(static_cast<char>(ch));
        }
    }

    cleaned = TrimWhitespace(cleaned);

    if (static_cast<int>(cleaned.size()) > kNameMaxLength) {
        cleaned.resize(static_cast<std::size_t>(kNameMaxLength));
    }

    return cleaned;
}

}  // namespace

// ============================================================================
// SECTION 2: Read-Only Global Game Tables
// ============================================================================

// The 6 selectable firearms in the Gun Vault.
// Field order matches struct Gun in range_model.hpp:
//   name, wrappedDescription, roleTag, fireMode, scoreMultiplier, range,
//   ammoCapacity, accuracy, fireRate, pelletsPerShot, reloadSeconds,
//   recoilPerShot, recoilRecovery, shakeIntensity
const Gun kGuns[kGunCount] = {
    {
        "P9 Sidearm",
        "Calm semi-auto sidearm.\nForgiving and steady.",
        "BALANCED",
        FIRE_SEMI_AUTO,
        1.0f,   // scoreMultiplier
        0.55f,  // range
        15,     // ammoCapacity
        0.85f,  // accuracy
        0.65f,  // fireRate
        1,      // pelletsPerShot
        1.15f,  // reloadSeconds
        0.14f,  // recoilPerShot
        0.95f,  // recoilRecovery
        2.2f    // shakeIntensity
    },
    {
        "SMG-9",
        "Very fast automatic. Spray and\npray at close range.",
        "HIGH ROF",
        FIRE_AUTOMATIC,
        1.0f,   // scoreMultiplier
        0.40f,  // range
        32,     // ammoCapacity
        0.72f,  // accuracy
        0.90f,  // fireRate
        1,      // pelletsPerShot
        1.40f,  // reloadSeconds
        0.16f,  // recoilPerShot
        0.85f,  // recoilRecovery
        2.6f    // shakeIntensity
    },
    {
        "AR-7 Carbine",
        "Automatic carbine. Fast, but it\nclimbs as you spray.",
        "VERSATILE",
        FIRE_AUTOMATIC,
        1.1f,   // scoreMultiplier
        0.80f,  // range
        30,     // ammoCapacity
        0.78f,  // accuracy
        0.85f,  // fireRate
        1,      // pelletsPerShot
        1.55f,  // reloadSeconds
        0.22f,  // recoilPerShot
        0.80f,  // recoilRecovery
        3.4f    // shakeIntensity
    },
    {
        "SG-12 Scatter",
        "Pump scattergun. One pull\nthrows a wide pattern.",
        "SCATTER x5",
        FIRE_SEMI_AUTO,
        1.1f,   // scoreMultiplier
        0.35f,  // range
        8,      // ammoCapacity
        0.25f,  // accuracy
        0.25f,  // fireRate
        5,      // pelletsPerShot
        1.70f,  // reloadSeconds
        0.34f,  // recoilPerShot
        0.75f,  // recoilRecovery
        6.2f    // shakeIntensity
    },
    {
        "MK-2 DMR",
        "Slow, precise marksman rifle.\nHits count double.",
        "MARKSMAN 2x",
        FIRE_SEMI_AUTO,
        2.0f,   // scoreMultiplier
        0.95f,  // range
        10,     // ammoCapacity
        0.92f,  // accuracy
        0.35f,  // fireRate
        1,      // pelletsPerShot
        1.50f,  // reloadSeconds
        0.20f,  // recoilPerShot
        0.90f,  // recoilRecovery
        4.4f    // shakeIntensity
    },
    {
        "JF-40 Revolver",
        "Heavy hand cannon. Slow to\nfire, huge score per hit.",
        "MAGNUM 2.5x",
        FIRE_SEMI_AUTO,
        2.5f,   // scoreMultiplier
        0.75f,  // range
        6,      // ammoCapacity
        0.88f,  // accuracy
        0.28f,  // fireRate
        1,      // pelletsPerShot
        1.65f,  // reloadSeconds
        0.30f,  // recoilPerShot
        0.82f,  // recoilRecovery
        6.8f    // shakeIntensity
    }
};

// Short titles shown next to the 5 safety checkboxes on the Terms screen.
const char* const kTermsTitles[kTermCount] = {
    "Prototype & Non-Certification Notice",
    "Abstract Simulation Scope",
    "Boundary & Lane Discipline",
    "Session Timer Compliance",
    "Provisional Scoring Threshold"
};

// Full wording for each of the 5 safety checkboxes on the Terms screen.
const char* const kTermsText[kTermCount] = {
    "I understand this application is a preliminary software prototype and not a certified evaluation or licensing examination.",
    "I acknowledge that this simulation models abstract target-interaction mechanics only and does not represent real-world equipment handling or ballistics.",
    "I will keep cursor interactions confined to active target lanes and begin only after the session timer activates.",
    "I will cease clicking immediately once the countdown timer reaches 0.0s and the session concludes.",
    "I understand that all scores, accuracy metrics, and pass/review indicators are provisional and subject to external review."
};

// ============================================================================
// SECTION 3: Standalone Utility, Math, and Scoring Functions
// ============================================================================

// ----------------------------------------------------------------------------
// Forces a float value to stay inside the closed interval [low, high].
// ----------------------------------------------------------------------------
float ClampFloat(float value, float low, float high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

// ----------------------------------------------------------------------------
// Forces an int value to stay inside the closed interval [low, high].
// ----------------------------------------------------------------------------
int ClampInt(int value, int low, int high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

// ----------------------------------------------------------------------------
// 2D Array & Matrix Algebra (FOCP Lectures 31-32):
// Builds a standard 2x2 counterclockwise rotation matrix for angleDeg:
//     [ cos(theta)   -sin(theta) ]
//     [ sin(theta)    cos(theta) ]
// ----------------------------------------------------------------------------
void BuildRotationMatrix2D(float angleDeg, float matrix[2][2]) {
    float radians = angleDeg * kDegreesToRadians;
    float cosAngle = std::cos(radians);
    float sinAngle = std::sin(radians);

    matrix[0][0] = cosAngle;
    matrix[0][1] = -sinAngle;
    matrix[1][0] = sinAngle;
    matrix[1][1] = cosAngle;
}

// ----------------------------------------------------------------------------
// 2D Array & Matrix Algebra (FOCP Lectures 31-32):
// Multiplies a 2x2 matrix by a 2D column vector (x, y) and stores the rotated
// result in (outX, outY).
// ----------------------------------------------------------------------------
void MultiplyMatrix2x2Vec(const float matrix[2][2],
                          float x,
                          float y,
                          float& outX,
                          float& outY) {
    float row0Dot = matrix[0][0] * x + matrix[0][1] * y;
    float row1Dot = matrix[1][0] * x + matrix[1][1] * y;

    outX = row0Dot;
    outY = row1Dot;
}

// ----------------------------------------------------------------------------
// Looks up all rules, timers, pass scores, target sizes, and spawn chances
// for the requested DrillMode.
// ----------------------------------------------------------------------------
DrillConfig GetDrillConfig(DrillMode mode) {
    static const DrillConfig kDrills[DRILL_COUNT] = {
        {
            DRILL_EVALUATION,
            "STANDARD EVALUATION",
            "EVAL (60s)",
            "60s official qualification  |  Watch for Armor & No-Shoot  |  500 pts to pass",
            kEvaluationSeconds,
            kPassScore,
            46.0f,  // minRadius
            62.0f,  // maxRadius
            0.70f,  // spawnMin (seconds)
            1.30f,  // spawnMax (seconds)
            0.20f,  // bonusProbability
            1.0f,   // bonusSpeedScale
            0.14f,  // armoredProbability
            0.12f,  // hostageProbability
            false   // untimed
        },
        {
            DRILL_RAPID,
            "RAPID DRILL",
            "RAPID (60s)",
            "60s high-tempo sprint  |  Chain hits for Combo x2.5  |  250 pts to pass",
            kRapidSeconds,
            kRapidPassScore,
            44.0f,  // minRadius
            58.0f,  // maxRadius
            0.45f,  // spawnMin (seconds)
            0.85f,  // spawnMax (seconds)
            0.22f,  // bonusProbability
            1.15f,  // bonusSpeedScale
            0.16f,  // armoredProbability
            0.14f,  // hostageProbability
            false   // untimed
        },
        {
            DRILL_PRECISION,
            "PRECISION GAUNTLET",
            "PRECISION",
            "90s compact targets  |  Headshots shatter Armor  |  400 pts to pass",
            kPrecisionSeconds,
            kPrecisionPassScore,
            34.0f,  // minRadius
            48.0f,  // maxRadius
            0.58f,  // spawnMin (seconds)
            1.05f,  // spawnMax (seconds)
            0.24f,  // bonusProbability
            1.28f,  // bonusSpeedScale
            0.20f,  // armoredProbability
            0.16f,  // hostageProbability
            false   // untimed
        },
        {
            DRILL_GUN_GAME,
            "GUN GAME ESCALATION",
            "GUN GAME",
            "75s Armory Escalation  |  4 kills upgrades gun  |  550 pts to pass",
            kGunGameSeconds,
            kGunGamePassScore,
            42.0f,  // minRadius
            58.0f,  // maxRadius
            0.52f,  // spawnMin (seconds)
            0.98f,  // spawnMax (seconds)
            0.20f,  // bonusProbability
            1.12f,  // bonusSpeedScale
            0.18f,  // armoredProbability
            0.14f,  // hostageProbability
            false   // untimed
        },
        {
            DRILL_SURVIVAL,
            "ENDLESS SURVIVAL",
            "SURVIVAL",
            "3 Lives + Time Attack  |  Kills add time, escapes cost a life  |  450 pts",
            kSurvivalStartSeconds,
            kSurvivalPassScore,
            42.0f,  // minRadius
            58.0f,  // maxRadius
            0.58f,  // spawnMin (seconds)
            1.12f,  // spawnMax (seconds)
            0.18f,  // bonusProbability
            1.10f,  // bonusSpeedScale
            0.14f,  // armoredProbability
            0.12f,  // hostageProbability
            false   // untimed
        },
        {
            DRILL_FREE_PRACTICE,
            "FREE PRACTICE",
            "FREE PRACTICE",
            "Untimed open bay  |  1-6 switch weapons  |  Enter finishes",
            kEvaluationSeconds,
            kPassScore,
            46.0f,  // minRadius
            62.0f,  // maxRadius
            0.65f,  // spawnMin (seconds)
            1.20f,  // spawnMax (seconds)
            0.20f,  // bonusProbability
            1.0f,   // bonusSpeedScale
            0.15f,  // armoredProbability
            0.12f,  // hostageProbability
            true    // untimed
        }
    };

    int safeIndex = ClampInt(static_cast<int>(mode), 0, DRILL_COUNT - 1);
    return kDrills[safeIndex];
}

// ----------------------------------------------------------------------------
// Returns true if screen coordinate (x, y) is inside the active firing bay
// (between the top HUD bar and the bottom HUD bar).
// ----------------------------------------------------------------------------
bool IsInsideFiringArea(float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y)) {
        return false;
    }

    float maxX = static_cast<float>(kScreenWidth);
    float minY = static_cast<float>(kTopBarHeight);
    float maxY = static_cast<float>(kScreenHeight - kBottomBarHeight);

    bool insideHorizontal = (x >= 0.0f && x < maxX);
    bool insideVertical = (y > minY && y < maxY);

    return insideHorizontal && insideVertical;
}

// ----------------------------------------------------------------------------
// Returns true if point (x, y) lands inside a silhouette target's headshot
// ellipse. Utility targets (TNT canisters and Chrono orbs) have no head.
//
// Ellipse equation:  ((x - cx) / rx)^2 + ((y - cy) / ry)^2 <= 1
// ----------------------------------------------------------------------------
bool IsInsideHeadshotZone(const Target& target, float x, float y) {
    if (target.IsUtility()) {
        return false;
    }
    if (!std::isfinite(x) || !std::isfinite(y)) {
        return false;
    }
    if (target.radius <= 0.0f) {
        return false;
    }

    float headCenterX = target.x;
    float headCenterY = target.y + target.radius * kTargetHeadOffsetYRatio;
    float headRadiusX = target.radius * kTargetHeadRadiusXRatio;
    float headRadiusY = target.radius * kTargetHeadRadiusYRatio;

    float normalizedX = (x - headCenterX) / headRadiusX;
    float normalizedY = (y - headCenterY) / headRadiusY;
    float ellipseValue = normalizedX * normalizedX + normalizedY * normalizedY;

    return ellipseValue <= 1.0f;
}

// ----------------------------------------------------------------------------
// Returns true if point (x, y) hits either the target's headshot zone or its
// circular torso zone.
// ----------------------------------------------------------------------------
bool IsInsideTargetHitbox(const Target& target, float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y)) {
        return false;
    }
    if (target.radius <= 0.0f) {
        return false;
    }

    if (IsInsideHeadshotZone(target, x, y)) {
        return true;
    }

    float deltaX = x - target.x;
    float deltaY = y - target.y;
    float distanceFromCenter = std::hypot(deltaX, deltaY);

    return distanceFromCenter <= target.radius;
}

// ----------------------------------------------------------------------------
// Converts a hit's distance from the bullseye center into a ring score (1..5).
//   - Innermost 1/5 of radius -> 5 points (Bullseye)
//   - Next ring (up to 2/5)   -> 4 points
//   - Middle ring (up to 3/5) -> 3 points
//   - Outer ring (up to 4/5)  -> 2 points
//   - Outermost ring (<= 5/5) -> 1 point
//   - Outside radius or bad input -> 0 points
// ----------------------------------------------------------------------------
int CalculateRingScore(float distance, float radius) {
    if (!std::isfinite(distance) || !std::isfinite(radius)) {
        return 0;
    }
    if (radius <= 0.0f || distance < 0.0f || distance > radius) {
        return 0;
    }

    for (int score = 5; score >= 1; --score) {
        int ringNumber = 6 - score;
        float ringOuterRadius = radius * static_cast<float>(ringNumber) / 5.0f;
        if (distance <= ringOuterRadius) {
            return score;
        }
    }

    return 1;
}

// ----------------------------------------------------------------------------
// Computes final integer points for a hit from its ring score and multipliers,
// rounding to the nearest whole number (floor(raw + 0.5)).
// ----------------------------------------------------------------------------
int CalculatePoints(int ringScore, bool bonus, float multiplier, bool headshot) {
    float bonusFactor = 1.0f;
    if (bonus) {
        bonusFactor = static_cast<float>(kBonusMultiplier);
    }

    float headshotFactor = 1.0f;
    if (headshot) {
        headshotFactor = static_cast<float>(kHeadshotMultiplier);
    }

    float rawPoints = static_cast<float>(ringScore) * bonusFactor * headshotFactor * multiplier;
    int roundedPoints = static_cast<int>(std::floor(rawPoints + 0.5f));

    return roundedPoints;
}

// ----------------------------------------------------------------------------
// Returns the score multiplier granted by the player's current hit streak.
// ----------------------------------------------------------------------------
float ComboMultiplierForStreak(int streak) {
    if (streak >= 15) {
        return 2.5f;
    }
    if (streak >= 10) {
        return 2.0f;
    }
    if (streak >= 6) {
        return 1.5f;
    }
    if (streak >= 3) {
        return 1.25f;
    }
    return 1.0f;
}

// ----------------------------------------------------------------------------
// Returns the HUD callout text for the player's current hit streak tier.
// ----------------------------------------------------------------------------
const char* ComboTierLabel(int streak) {
    if (streak >= 15) {
        return "OVERDRIVE!";
    }
    if (streak >= 10) {
        return "ON FIRE!";
    }
    if (streak >= 6) {
        return "LOCKED IN";
    }
    if (streak >= 3) {
        return "WARMING UP";
    }
    return "";
}

// ----------------------------------------------------------------------------
// Returns a short display label for a weapon cosmetic finish.
// ----------------------------------------------------------------------------
const char* GunFinishLabel(GunFinish finish) {
    if (finish == FINISH_CARBON) {
        return "CARBON";
    }
    if (finish == FINISH_GOLD) {
        return "GOLD";
    }
    return "STANDARD";
}

// ----------------------------------------------------------------------------
// Returns a short display label for an equipped aiming reticle style.
// ----------------------------------------------------------------------------
const char* ReticleStyleLabel(ReticleStyle style) {
    if (style == RETICLE_DOT) {
        return "DOT";
    }
    if (style == RETICLE_HOLO) {
        return "HOLO";
    }
    if (style == RETICLE_CHEVRON) {
        return "CHEVRON";
    }
    return "CROSS";
}

// ----------------------------------------------------------------------------
// Returns the weapon mastery tier title for a weapon's lifetime kills & headshots.
// ----------------------------------------------------------------------------
const char* MasteryTierLabel(int kills, int headshots) {
    if (kills >= kMasteryTier2Kills && headshots >= kMasteryTier3Headshots) {
        return "GOLD MASTER";
    }
    if (kills >= kMasteryTier2Kills) {
        return "SILVER";
    }
    if (kills >= kMasteryTier1Kills) {
        return "BRONZE";
    }
    return "RECRUIT";
}

namespace {
int FindGunIndex(const Gun& gun) {
    for (int index = 0; index < kGunCount; ++index) {
        if (&gun == &kGuns[index]) {
            return index;
        }
        if (gun.name != nullptr && kGuns[index].name != nullptr &&
            std::strcmp(gun.name, kGuns[index].name) == 0) {
            return index;
        }
    }
    return 0;
}
}  // namespace

// ----------------------------------------------------------------------------
// Assigns a qualification rank ("Expert", "Sharpshooter", "Marksman", or
// "Recruit") scaled proportionally to the drill mode's passing score.
// ----------------------------------------------------------------------------
const char* DetermineRank(int score, int passScore) {
    float scale = 1.0f;
    if (passScore > 0) {
        scale = static_cast<float>(passScore) / static_cast<float>(kPassScore);
    }

    int expertThreshold = static_cast<int>(std::lround(static_cast<float>(kRankExpert) * scale));
    int sharpshooterThreshold = static_cast<int>(std::lround(static_cast<float>(kRankSharpshooter) * scale));
    int marksmanThreshold = static_cast<int>(std::lround(static_cast<float>(kRankMarksman) * scale));

    if (score >= expertThreshold) {
        return "Expert";
    }
    if (score >= sharpshooterThreshold) {
        return "Sharpshooter";
    }
    if (score >= marksmanThreshold) {
        return "Marksman";
    }
    return "Recruit";
}

// ----------------------------------------------------------------------------
// Returns true if the player's name contains at least one non-space character.
// ----------------------------------------------------------------------------
bool HasPlayerName(const std::string& name) {
    int length = static_cast<int>(name.size());

    for (int index = 0; index < length; ++index) {
        unsigned char ch = static_cast<unsigned char>(name[static_cast<std::size_t>(index)]);
        if (!std::isspace(ch)) {
            return true;
        }
    }

    return false;
}

// ----------------------------------------------------------------------------
// Removes spaces, tabs, and newlines from the beginning and end of text.
// ----------------------------------------------------------------------------
std::string TrimWhitespace(const std::string& text) {
    int startIndex = 0;
    int endIndex = static_cast<int>(text.size());

    // Advance startIndex past any leading whitespace.
    while (startIndex < endIndex) {
        unsigned char ch = static_cast<unsigned char>(text[static_cast<std::size_t>(startIndex)]);
        if (!std::isspace(ch)) {
            break;
        }
        ++startIndex;
    }

    // Move endIndex backward past any trailing whitespace.
    while (endIndex > startIndex) {
        unsigned char ch = static_cast<unsigned char>(text[static_cast<std::size_t>(endIndex - 1)]);
        if (!std::isspace(ch)) {
            break;
        }
        --endIndex;
    }

    std::size_t substringStart = static_cast<std::size_t>(startIndex);
    std::size_t substringLength = static_cast<std::size_t>(endIndex - startIndex);

    return text.substr(substringStart, substringLength);
}

// ----------------------------------------------------------------------------
// Recursion (FOCP Lectures 28-30):
// Checks whether every safety-agreement checkbox from 'index' to the end is
// checked.
//   - Base case: index >= kTermCount means all checkboxes passed -> true.
//   - Recursive step: current checkbox must be true AND the rest must be true.
// ----------------------------------------------------------------------------
bool AllTermsCheckedRecursive(const bool checked[kTermCount], int index) {
    if (index >= kTermCount) {
        return true;
    }

    if (!checked[index]) {
        return false;
    }

    return AllTermsCheckedRecursive(checked, index + 1);
}

// ----------------------------------------------------------------------------
// Convenience wrapper that starts the recursive checkbox check at index 0.
// ----------------------------------------------------------------------------
bool AllTermsChecked(const bool checked[kTermCount]) {
    return AllTermsCheckedRecursive(checked, 0);
}

// ============================================================================
// SECTION 4: Class Session — Core Shooting Round Logic
// ============================================================================

// ----------------------------------------------------------------------------
// Resets every session timer, target slot, counter, and frees the dynamic
// shots_ heap array so the Session starts from a clean slate.
// Note: Settings toggles (infiniteAmmo_ and nightOps_) are left untouched.
// ----------------------------------------------------------------------------
void Session::Dispose() {
    // Mode and status flags
    mode_ = DRILL_EVALUATION;
    isFreePractice_ = false;
    finished_ = false;
    isReloading_ = false;
    activeReloadState_ = RELOAD_NONE;

    // Timers and weapon physics
    timeLeft_ = kEvaluationSeconds;
    elapsed_ = 0.0f;
    fireCooldown_ = 0.0f;
    recoilBloom_ = 0.0f;
    reloadTimer_ = 0.0f;
    comboTimer_ = 0.0f;
    activeReloadBuffTimer_ = 0.0f;
    bulletTimeTimer_ = 0.0f;

    // Aim position starts off-screen so no target is falsely blocked at start
    aimX_ = -1000.0f;
    aimY_ = -1000.0f;

    spawnTimer_ = 0.15f;
    reloadDuration_ = 1.2f;
    ammoInMag_ = 15;
    magCapacity_ = 15;
    rngState_ = 0x6d2b79f5u;

    // Clear all 32 slots in the fixed targets array
    for (int index = 0; index < kMaxTargets; ++index) {
        targets_[index] = Target();
    }

    // Free the dynamically allocated shot history array on the heap
    delete[] shots_;
    shots_ = nullptr;
    shotCount_ = 0;
    shotCapacity_ = 0;

    // Reset scoreboard statistics
    shotsFired_ = 0;
    hits_ = 0;
    misses_ = 0;
    bullseyes_ = 0;
    headshots_ = 0;
    armoredDefeated_ = 0;
    hostageHits_ = 0;
    perfectReloads_ = 0;
    bossesDefeated_ = 0;
    explosiveKillsTotal_ = 0;
    totalPoints_ = 0;
    currentStreak_ = 0;
    bestStreak_ = 0;
    bestShotIndex_ = -1;
    fastestHit_ = -1.0f;

    // Reset Gun Game and Survival progression counters
    gunGameGunIndex_ = 0;
    gunGameKillsInTier_ = 0;
    gunGameMasteries_ = 0;
    survivalLives_ = kSurvivalStartLives;
    survivalWave_ = 1;
    survivalKillsInWave_ = 0;
    laserSightActive_ = false;

    for (int gunIndex = 0; gunIndex < kGunCount; ++gunIndex) {
        sessionGunKills_[gunIndex] = 0;
        sessionGunHeadshots_[gunIndex] = 0;
    }
}

// ----------------------------------------------------------------------------
// Dynamic Heap Array Growth with new[] / delete[] (FOCP Lectures 39-40):
// Appends one ShotRecord to the end of shots_. When the heap array is full,
// we allocate a new array of double the capacity, copy existing records over,
// delete[] the old array, and switch shots_ to point to the new array.
// ----------------------------------------------------------------------------
void Session::AppendShot(const ShotRecord& record) {
    if (shotCount_ >= shotCapacity_) {
        int newCapacity = 256;
        if (shotCapacity_ != 0) {
            newCapacity = shotCapacity_ * 2;
        }

        // Allocate a larger array on the heap
        ShotRecord* resizedArray = new ShotRecord[newCapacity];

        // Copy all existing shot records into the larger array
        for (int index = 0; index < shotCount_; ++index) {
            resizedArray[index] = shots_[index];
        }

        // Release the old heap memory and update pointer + capacity
        delete[] shots_;
        shots_ = resizedArray;
        shotCapacity_ = newCapacity;
    }

    shots_[shotCount_] = record;
    ++shotCount_;
}

// ----------------------------------------------------------------------------
// Initializes a brand-new shooting session for the selected drill mode and gun.
// ----------------------------------------------------------------------------
void Session::Start(DrillMode mode, const Gun& gun, unsigned int seed) {
    // Remember the player's modifier switches across Dispose()
    bool keepInfiniteAmmo = infiniteAmmo_;
    bool keepNightOps = nightOps_;
    bool keepLaserSight = laserSightActive_;

    Dispose();

    infiniteAmmo_ = keepInfiniteAmmo;
    nightOps_ = keepNightOps;
    laserSightActive_ = keepLaserSight;

    mode_ = mode;
    DrillConfig config = GetDrillConfig(mode);
    isFreePractice_ = config.untimed;
    timeLeft_ = config.durationSeconds;

    // Use the caller's seed when non-zero; otherwise use our default seed
    if (seed != 0u) {
        rngState_ = seed;
    } else {
        rngState_ = 0x6d2b79f5u;
    }

    // Gun Game always begins with weapon 0 (P9 Sidearm)
    const Gun* activeGun = &gun;
    if (mode == DRILL_GUN_GAME) {
        activeGun = &kGuns[0];
    }

    gunGameGunIndex_ = 0;
    ammoInMag_ = activeGun->ammoCapacity;
    magCapacity_ = activeGun->ammoCapacity;
    reloadDuration_ = activeGun->reloadSeconds;

    // Pre-allocate space for 256 shots on the heap
    shotCapacity_ = 256;
    shots_ = new ShotRecord[shotCapacity_];
}

// ----------------------------------------------------------------------------
// Equips a different weapon mid-session (Free Practice hotkeys or Gun Game
// promotion), refilling the magazine and clearing active reload/recoil state.
// ----------------------------------------------------------------------------
void Session::SwitchWeapon(const Gun& gun) {
    ammoInMag_ = gun.ammoCapacity;
    magCapacity_ = gun.ammoCapacity;
    reloadDuration_ = gun.reloadSeconds;

    isReloading_ = false;
    activeReloadState_ = RELOAD_NONE;
    reloadTimer_ = 0.0f;
    fireCooldown_ = 0.0f;
    recoilBloom_ = 0.0f;
}

// ----------------------------------------------------------------------------
// Deterministic Xorshift32 pseudo-random number generator.
// Produces a float in the half-open range [0.0f, 1.0f).
// Using our own simple PRNG makes unit tests 100% reproducible on every OS.
// ----------------------------------------------------------------------------
float Session::RandomUnit() {
    std::uint32_t state = rngState_;
    state ^= (state << 13);
    state ^= (state >> 17);
    state ^= (state << 5);
    rngState_ = state;

    // Keep the top 24 bits (exact float mantissa precision) and divide by 2^24.
    std::uint32_t top24Bits = state >> 8;
    float unitValue = static_cast<float>(top24Bits) * (1.0f / 16777216.0f);

    return unitValue;
}

// ----------------------------------------------------------------------------
// Picks a fresh random direction and speed for a zippy gold Bonus target.
// ----------------------------------------------------------------------------
void Session::SteerBonus(Target& target) {
    const float kTwoPi = 6.28318530718f;
    DrillConfig config = GetDrillConfig(mode_);

    float angleRadians = RandomBetween(0.0f, kTwoPi);
    float baseSpeed = RandomBetween(170.0f, 285.0f);
    float scaledSpeed = baseSpeed * config.bonusSpeedScale;

    target.vx = std::cos(angleRadians) * scaledSpeed;
    target.vy = std::sin(angleRadians) * scaledSpeed;
    target.steeringTimer = RandomBetween(0.18f, 0.42f);
}

// ----------------------------------------------------------------------------
// Returns a pointer to the currently active Juggernaut Boss target, or nullptr
// if no live boss is on screen.
// ----------------------------------------------------------------------------
const Target* Session::ActiveBoss() const {
    for (int index = 0; index < kMaxTargets; ++index) {
        const Target& target = targets_[index];
        if (target.active && !target.isHit && target.IsJuggernaut()) {
            return &target;
        }
    }
    return nullptr;
}

// ----------------------------------------------------------------------------
// Spawns a heavily armored Juggernaut Boss target (used on every 3rd Survival
// wave). Only one boss can be alive at a time.
// ----------------------------------------------------------------------------
bool Session::SpawnJuggernautBoss() {
    if (finished_ || ActiveBoss() != nullptr) {
        return false;
    }

    int slot = FindFreeTargetSlot(targets_);

    // If all 32 slots are busy, overwrite the first non-boss slot so the boss
    // can still appear.
    if (slot < 0) {
        for (int index = 0; index < kMaxTargets; ++index) {
            if (!targets_[index].IsJuggernaut()) {
                slot = index;
                break;
            }
        }
    }

    if (slot < 0) {
        return false;
    }

    Target boss;
    boss.active = true;
    boss.kind = TARGET_JUGGERNAUT;

    // Boss strength scales across 3 tiers (Wave 3 = tier 1, Wave 6 = tier 2, Wave 9+ = tier 3)
    int bossTier = ClampInt(survivalWave_ / 3, 1, 3);
    int bossHp = 5 + (bossTier - 1) * 2;
    boss.maxArmorHp = bossHp;
    boss.armorHp = bossHp;

    boss.radius = 66.0f;
    boss.maxLifetime = 11.5f;
    boss.timeRemaining = 11.5f;
    boss.spawnProgress = 0.0f;

    boss.x = RandomBetween(280.0f, 1000.0f);
    boss.y = 330.0f;

    // Pick left (-1) or right (+1) patrol direction
    float horizontalDirection = 1.0f;
    if (RandomUnit() < 0.5f) {
        horizontalDirection = -1.0f;
    }

    float bossSpeed = 88.0f + static_cast<float>(bossTier - 1) * 18.0f;
    boss.vx = horizontalDirection * bossSpeed;
    boss.vy = 0.0f;

    targets_[slot] = boss;
    return true;
}

// ----------------------------------------------------------------------------
// Spawns one new target into an empty slot in targets_[32]:
//   1. Counts existing special targets so we do not flood the lane.
//   2. Rolls which TargetKind to spawn based on drill probabilities.
//   3. Sets its radius and lifetime.
//   4. Tries up to 24 random positions to find a non-overlapping spot.
//   5. Gives moving targets (Bonus and Chrono) their starting velocity.
// ----------------------------------------------------------------------------
bool Session::SpawnTarget() {
    if (finished_) {
        return false;
    }

    int slot = FindFreeTargetSlot(targets_);
    if (slot < 0) {
        return false;
    }

    DrillConfig config = GetDrillConfig(mode_);

    // Step 1: Count live special targets currently in the lane
    int activeHostages = 0;
    int activeExplosives = 0;
    int activeChronos = 0;

    for (int index = 0; index < kMaxTargets; ++index) {
        const Target& existing = targets_[index];
        if (!existing.active || existing.isHit) {
            continue;
        }
        if (existing.IsHostage()) {
            ++activeHostages;
        } else if (existing.IsExplosive()) {
            ++activeExplosives;
        } else if (existing.IsChrono()) {
            ++activeChronos;
        }
    }

    // Step 2: Determine spawn probabilities for each target type
    float bonusProbability = config.bonusProbability;
    float armoredProbability = config.armoredProbability;
    float hostageProbability = config.hostageProbability;

    float explosiveProbability = 0.0f;
    if (activeExplosives == 0) {
        explosiveProbability = 0.065f;
    }

    float chronoProbability = 0.0f;
    if (activeChronos == 0 && !IsBulletTimeActive()) {
        chronoProbability = 0.055f;
    }

    // In Survival mode, higher waves spawn more armored and hostage targets
    if (mode_ == DRILL_SURVIVAL) {
        float rawWaveScale = static_cast<float>(survivalWave_ - 1) * 0.025f;
        float waveScale = ClampFloat(rawWaveScale, 0.0f, 0.14f);
        armoredProbability = armoredProbability + waveScale;
        hostageProbability = hostageProbability + waveScale * 0.5f;
    }

    // Step 3: Roll a random number in [0, 1) and map it to a target kind
    Target candidate;
    candidate.active = true;

    float roll = RandomUnit();
    float bonusThreshold = bonusProbability;
    float armoredThreshold = bonusThreshold + armoredProbability;
    float hostageThreshold = armoredThreshold + hostageProbability;
    float explosiveThreshold = hostageThreshold + explosiveProbability;
    float chronoThreshold = explosiveThreshold + chronoProbability;

    if (roll < bonusThreshold) {
        candidate.kind = TARGET_BONUS;
        candidate.isBonus = true;
    } else if (roll < armoredThreshold) {
        candidate.kind = TARGET_ARMORED;
        candidate.armorHp = 2;
        candidate.maxArmorHp = 2;
    } else if (roll < hostageThreshold && activeHostages < 2) {
        candidate.kind = TARGET_HOSTAGE;
    } else if (roll < explosiveThreshold) {
        candidate.kind = TARGET_EXPLOSIVE;
    } else if (roll < chronoThreshold) {
        candidate.kind = TARGET_CHRONO;
    } else {
        candidate.kind = TARGET_STANDARD;
    }

    // Step 4: Choose radius based on target kind and drill mode
    if (candidate.IsBonusTarget()) {
        if (mode_ == DRILL_PRECISION) {
            candidate.radius = 34.0f;
        } else {
            candidate.radius = 40.0f;
        }
    } else if (candidate.IsExplosive()) {
        if (mode_ == DRILL_PRECISION) {
            candidate.radius = 28.0f;
        } else {
            candidate.radius = 34.0f;
        }
    } else if (candidate.IsChrono()) {
        if (mode_ == DRILL_PRECISION) {
            candidate.radius = 27.0f;
        } else {
            candidate.radius = 32.0f;
        }
    } else if (candidate.IsArmored()) {
        candidate.radius = RandomBetween(config.minRadius + 2.0f, config.maxRadius + 2.0f);
    } else {
        candidate.radius = RandomBetween(config.minRadius, config.maxRadius);
    }

    // Step 5: Choose how long the target stays up before disappearing
    float baseLifetime = 4.5f;
    if (mode_ == DRILL_PRECISION) {
        baseLifetime = 3.9f;
    }
    if (mode_ == DRILL_SURVIVAL) {
        float waveReducedLifetime = 4.5f - static_cast<float>(survivalWave_ - 1) * 0.24f;
        baseLifetime = ClampFloat(waveReducedLifetime, 2.6f, 4.5f);
    }

    if (candidate.IsHostage()) {
        if (baseLifetime > 3.6f) {
            baseLifetime = 3.6f;
        }
    } else if (candidate.IsUtility()) {
        baseLifetime = 4.2f;
    }

    candidate.maxLifetime = baseLifetime;
    candidate.timeRemaining = baseLifetime;
    candidate.spawnProgress = 0.0f;

    // Step 6: Try up to 24 random locations so targets do not overlap
    int attempt = 0;
    for (; attempt < 24; ++attempt) {
        bool overlapsExisting = false;
        float margin = candidate.radius + 12.0f;

        // Silhouette targets need extra headroom above their torso for the head
        float topMinY = kLaneTop + candidate.radius * 1.55f + 22.0f;
        if (candidate.IsUtility()) {
            topMinY = kLaneTop + candidate.radius + 26.0f;
        }

        float bottomMaxY = kLaneBottom - margin;
        if (topMinY > bottomMaxY) {
            topMinY = bottomMaxY;
        }

        candidate.x = RandomBetween(kLaneLeft + margin, kLaneRight - margin);
        candidate.y = RandomBetween(topMinY, bottomMaxY);

        // Fairness rule: never spawn a No-Shoot hostage directly under the player's crosshair
        if (candidate.IsHostage()) {
            float distanceToCrosshair = std::hypot(candidate.x - aimX_, candidate.y - aimY_);
            float safeAimRadius = candidate.radius + 72.0f;
            if (distanceToCrosshair < safeAimRadius) {
                continue;
            }
        }

        // Check spacing against every currently active target
        for (int index = 0; index < kMaxTargets; ++index) {
            if (!targets_[index].active) {
                continue;
            }
            float minSeparation = candidate.radius + targets_[index].radius + 24.0f;
            float distanceX = std::fabs(targets_[index].x - candidate.x);
            float distanceY = std::fabs(targets_[index].y - candidate.y);

            if (distanceX < minSeparation && distanceY < minSeparation) {
                overlapsExisting = true;
                break;
            }
        }

        if (!overlapsExisting) {
            break;
        }
    }

    // If all 24 placement attempts overlapped, skip spawning this tick
    if (attempt == 24) {
        return false;
    }

    // Step 7: Give moving target types their starting velocity
    if (candidate.IsBonusTarget()) {
        SteerBonus(candidate);
    } else if (candidate.IsChrono()) {
        float dirX = 1.0f;
        if (RandomUnit() < 0.5f) {
            dirX = -1.0f;
        }
        float speedX = RandomBetween(65.0f, 105.0f);
        candidate.vx = dirX * speedX;

        float dirY = 1.0f;
        if (RandomUnit() < 0.5f) {
            dirY = -1.0f;
        }
        float speedY = RandomBetween(35.0f, 65.0f);
        candidate.vy = dirY * speedY;
    }

    targets_[slot] = candidate;
    return true;
}

// ----------------------------------------------------------------------------
// Advances the shooting range simulation by deltaSeconds (called once per frame).
// Updates clocks, weapon recovery, combo decay, reload progress, every target
// (using pointer traversal), and spawns new targets when the timer expires.
// ----------------------------------------------------------------------------
UpdateEvents Session::Update(float deltaSeconds, const Gun& gun) {
    UpdateEvents events;

    if (finished_ || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f) {
        return events;
    }

    // During Bullet Time, targets and the round clock run at 35% speed (worldDeltaSeconds)
    bool bulletTimeActive = (bulletTimeTimer_ > 0.0f);
    float worldDeltaSeconds = deltaSeconds;
    if (bulletTimeActive) {
        worldDeltaSeconds = deltaSeconds * kBulletTimeScale;
    }

    bulletTimeTimer_ = ClampFloat(bulletTimeTimer_ - deltaSeconds, 0.0f, kBulletTimeDuration);

    // Check if the round clock runs out on this frame
    if (!isFreePractice_ && worldDeltaSeconds >= timeLeft_) {
        elapsed_ = elapsed_ + timeLeft_;
        timeLeft_ = 0.0f;
        finished_ = true;
        events.sessionEnded = true;
        return events;
    }

    // Track whole-second transitions during the final 10-second countdown
    int previousWholeSecond = static_cast<int>(std::ceil(timeLeft_));
    elapsed_ = elapsed_ + deltaSeconds;

    if (!isFreePractice_) {
        timeLeft_ = timeLeft_ - worldDeltaSeconds;
        int currentWholeSecond = static_cast<int>(std::ceil(timeLeft_));
        if (currentWholeSecond < previousWholeSecond &&
            currentWholeSecond >= 1 &&
            currentWholeSecond <= 10) {
            events.countdownTickSecond = currentWholeSecond;
        }
    }

    // Player weapon handling always stays at full real-time speed during Bullet Time
    fireCooldown_ = ClampFloat(fireCooldown_ - deltaSeconds, 0.0f, 10.0f);
    recoilBloom_ = ClampFloat(recoilBloom_ - gun.recoilRecovery * deltaSeconds, 0.0f, 1.0f);
    activeReloadBuffTimer_ = ClampFloat(activeReloadBuffTimer_ - deltaSeconds,
                                        0.0f,
                                        kActiveReloadBuffDuration);

    // Decay the combo streak timer:
    //   - Normal shooting: decays at 1.0x speed
    //   - Clean reload:    paused (0.0x) so reloading doesn't punish your streak
    //   - Jammed reload:   decays at 0.5x speed as a mild penalty
    if (currentStreak_ > 0) {
        float decayRate = 1.0f;
        if (isReloading_) {
            if (activeReloadState_ == RELOAD_JAMMED) {
                decayRate = 0.5f;
            } else {
                decayRate = 0.0f;
            }
        }

        comboTimer_ = comboTimer_ - worldDeltaSeconds * decayRate;
        if (comboTimer_ <= 0.0f) {
            comboTimer_ = 0.0f;
            currentStreak_ = 0;
        }
    }

    // Advance magazine reload timer
    if (isReloading_) {
        reloadTimer_ = reloadTimer_ - deltaSeconds;
        if (reloadTimer_ <= 0.0f) {
            isReloading_ = false;
            activeReloadState_ = RELOAD_NONE;
            reloadTimer_ = 0.0f;
            ammoInMag_ = magCapacity_;
            events.reloadCompleted = true;
        }
    }

    // Pointer Arithmetic Traversal over targets_[32] (FOCP Lectures 38 & 40):
    // Walks a Target* pointer from the first element to one-past-the-last element.
    Target* targetsEnd = targets_ + kMaxTargets;
    for (Target* target = targets_; target < targetsEnd; ++target) {
        if (!target->active) {
            continue;
        }

        // Pop-up animation (0.16s) and armor hit flash decay
        target->spawnProgress = ClampFloat(target->spawnProgress + deltaSeconds / 0.16f, 0.0f, 1.0f);
        target->armorFlashTimer = ClampFloat(target->armorFlashTimer - deltaSeconds, 0.0f, 1.0f);

        // Already-hit targets stay briefly visible to show the bullet hole, then disappear
        if (target->isHit) {
            target->hitDisplayTimer = target->hitDisplayTimer - deltaSeconds;
            if (target->hitDisplayTimer <= 0.000001f) {
                target->active = false;
            }
            continue;
        }

        // Count down how long this live target remains on screen
        target->timeRemaining = target->timeRemaining - worldDeltaSeconds;
        if (target->timeRemaining <= 0.0f) {
            bool isHostile = (!target->IsHostage() && !target->IsUtility());
            bool escapedHostileInSurvival = (mode_ == DRILL_SURVIVAL && isHostile);
            float escapedX = target->x;
            float escapedY = target->y;

            target->active = false;

            // In Survival mode, letting a hostile target escape costs 1 life
            if (escapedHostileInSurvival && !finished_) {
                --survivalLives_;
                ++events.survivalLivesLost;
                events.escapedX = escapedX;
                events.escapedY = escapedY;
                currentStreak_ = 0;
                comboTimer_ = 0.0f;

                if (survivalLives_ <= 0) {
                    survivalLives_ = 0;
                    finished_ = true;
                    events.sessionEnded = true;
                }
            }
            continue;
        }

        // Update movement for mobile target types
        if (target->IsBonusTarget()) {
            // Bonus target steers randomly, shrinks slowly, and bounces off lane walls
            target->steeringTimer = target->steeringTimer - worldDeltaSeconds;
            if (target->steeringTimer <= 0.0f) {
                SteerBonus(*target);
            }

            target->x = target->x + target->vx * worldDeltaSeconds;
            target->y = target->y + target->vy * worldDeltaSeconds;
            target->radius = ClampFloat(target->radius - 4.0f * worldDeltaSeconds, 22.0f, 64.0f);

            float margin = target->radius + 12.0f;
            float leftBound = kLaneLeft + margin;
            float rightBound = kLaneRight - margin;
            float topBound = kLaneTop + target->radius * 1.45f + 18.0f;
            float bottomBound = kLaneBottom - margin;

            if (target->x < leftBound || target->x > rightBound) {
                target->vx = -target->vx;
            }
            if (target->y < topBound || target->y > bottomBound) {
                target->vy = -target->vy;
            }

            target->x = ClampFloat(target->x, leftBound, rightBound);
            target->y = ClampFloat(target->y, topBound, bottomBound);
        } else if (target->IsChrono()) {
            // Chrono orb drifts steadily and bounces off lane walls
            target->x = target->x + target->vx * worldDeltaSeconds;
            target->y = target->y + target->vy * worldDeltaSeconds;

            float margin = target->radius + 14.0f;
            float leftBound = kLaneLeft + margin;
            float rightBound = kLaneRight - margin;
            float topBound = kLaneTop + target->radius + 26.0f;
            float bottomBound = kLaneBottom - margin;

            if (target->x < leftBound || target->x > rightBound) {
                target->vx = -target->vx;
            }
            if (target->y < topBound || target->y > bottomBound) {
                target->vy = -target->vy;
            }

            target->x = ClampFloat(target->x, leftBound, rightBound);
            target->y = ClampFloat(target->y, topBound, bottomBound);
        } else if (target->IsJuggernaut()) {
            // Juggernaut Boss patrols horizontally across the lane
            target->x = target->x + target->vx * worldDeltaSeconds;

            float margin = target->radius + 24.0f;
            float leftBound = kLaneLeft + margin;
            float rightBound = kLaneRight - margin;

            if (target->x < leftBound || target->x > rightBound) {
                target->vx = -target->vx;
            }

            target->x = ClampFloat(target->x, leftBound, rightBound);
        }
    }

    if (finished_) {
        return events;
    }

    // Spawn a new target whenever spawnTimer_ reaches 0
    DrillConfig config = GetDrillConfig(mode_);
    spawnTimer_ = spawnTimer_ - worldDeltaSeconds;

    if (spawnTimer_ <= 0.0f) {
        SpawnTarget();

        // In Survival mode, higher waves shorten the delay between spawns
        float waveFactor = 1.0f;
        if (mode_ == DRILL_SURVIVAL) {
            float rawFactor = 1.0f - static_cast<float>(survivalWave_ - 1) * 0.07f;
            waveFactor = ClampFloat(rawFactor, 0.52f, 1.0f);
        }

        float nextSpawnMin = config.spawnMin * waveFactor;
        float nextSpawnMax = config.spawnMax * waveFactor;
        spawnTimer_ = RandomBetween(nextSpawnMin, nextSpawnMax);
    }

    return events;
}

// ----------------------------------------------------------------------------
// Begins reloading the current weapon if reloading is allowed and needed.
// Returns true if a reload actually started.
// ----------------------------------------------------------------------------
bool Session::StartReload(const Gun& gun) {
    if (finished_ || infiniteAmmo_ || isReloading_ || ammoInMag_ >= magCapacity_) {
        return false;
    }

    isReloading_ = true;
    activeReloadState_ = RELOAD_READY;
    reloadDuration_ = gun.reloadSeconds;
    reloadTimer_ = gun.reloadSeconds;
    return true;
}

// ----------------------------------------------------------------------------
// Handles pressing 'R' mid-reload for the Active Reload mini-game:
//   - Before kActiveReloadGuard (12%): ignored so accidental double-taps are safe.
//   - Inside [48%, 68%]: PERFECT reload! Instant full mag + Steady Hands buff.
//   - Outside that window: JAMMED! Adds kActiveReloadJamPenalty extra seconds.
// ----------------------------------------------------------------------------
ActiveReloadResult Session::TryActiveReload(const Gun& gun) {
    // Parameter kept to match the public signature in range_model.hpp
    (void)gun;

    if (finished_ || !isReloading_ || activeReloadState_ != RELOAD_READY) {
        return ACTIVE_RELOAD_IGNORED;
    }

    float progress = ReloadProgress();
    if (progress < kActiveReloadGuard) {
        return ACTIVE_RELOAD_IGNORED;
    }

    if (progress >= kActiveReloadMin && progress <= kActiveReloadMax) {
        isReloading_ = false;
        reloadTimer_ = 0.0f;
        ammoInMag_ = magCapacity_;
        recoilBloom_ = 0.0f;
        activeReloadState_ = RELOAD_PERFECT;
        activeReloadBuffTimer_ = kActiveReloadBuffDuration;
        ++perfectReloads_;
        return ACTIVE_RELOAD_PERFECT;
    }

    activeReloadState_ = RELOAD_JAMMED;
    reloadTimer_ = reloadTimer_ + kActiveReloadJamPenalty;
    reloadDuration_ = reloadDuration_ + kActiveReloadJamPenalty;
    return ACTIVE_RELOAD_JAMMED;
}

// ----------------------------------------------------------------------------
// Applies mode-specific progression whenever a non-utility target is eliminated:
//   - Gun Game: Every 4 kills upgrades to the next firearm (cycles all 6).
//   - Survival: Adds bonus seconds per kill, restores lives / spawns bosses
//               on milestone waves, and advances waves every 8 kills.
// ----------------------------------------------------------------------------
void Session::HandleEliminationProgression(const Target& target,
                                           bool isHeadshot,
                                           TriggerOutcome* outcome) {
    if (mode_ == DRILL_GUN_GAME) {
        if (target.IsUtility()) {
            return;
        }

        ++gunGameKillsInTier_;

        if (gunGameKillsInTier_ >= kGunGameKillsPerTier) {
            gunGameKillsInTier_ = 0;

            // Check if the player just completed the final weapon in the 6-gun cycle
            bool completedFullCycle = (gunGameGunIndex_ + 1 >= kGunCount);
            gunGameGunIndex_ = (gunGameGunIndex_ + 1) % kGunCount;

            int promotionBonus = kGunGameTierBonus;
            if (completedFullCycle) {
                ++gunGameMasteries_;
                promotionBonus = kGunGameMasterBonus;
            }

            totalPoints_ = totalPoints_ + promotionBonus;
            SwitchWeapon(kGuns[gunGameGunIndex_]);

            if (outcome != nullptr) {
                outcome->gunGamePromoted = true;
                outcome->gunGameMastered = completedFullCycle;
                outcome->promotedGunIndex = gunGameGunIndex_;
                outcome->pointsEarned = outcome->pointsEarned + promotionBonus;
            }
        }
    } else if (mode_ == DRILL_SURVIVAL) {
        if (target.IsUtility()) {
            return;
        }

        // Determine how many extra seconds this kill adds to the Survival clock
        float addedSeconds = 1.2f;
        if (target.IsJuggernaut()) {
            addedSeconds = kJuggernautTimeBonus;
        } else if (target.IsBonusTarget()) {
            addedSeconds = 2.5f;
        } else if (target.IsArmored()) {
            addedSeconds = 2.0f;
        }

        if (isHeadshot && !target.IsJuggernaut()) {
            addedSeconds = addedSeconds + 0.8f;
        }

        float previousTimeLeft = timeLeft_;
        timeLeft_ = ClampFloat(timeLeft_ + addedSeconds, 0.0f, kSurvivalMaxSeconds);
        float actualTimeAdded = timeLeft_ - previousTimeLeft;

        if (outcome != nullptr) {
            outcome->timeBonusAdded = outcome->timeBonusAdded + actualTimeAdded;
        }

        // Defeating a Juggernaut Boss restores 1 lost life (if below max) and ends here
        if (target.IsJuggernaut()) {
            if (survivalLives_ < kSurvivalStartLives) {
                ++survivalLives_;
                if (outcome != nullptr) {
                    outcome->bossLifeRestored = true;
                }
            }
            return;
        }

        // Regular Survival kill advances the wave progress counter
        ++survivalKillsInWave_;

        if (survivalKillsInWave_ >= kSurvivalKillsPerWave) {
            survivalKillsInWave_ = 0;
            ++survivalWave_;
            totalPoints_ = totalPoints_ + kSurvivalWaveBonus;
            timeLeft_ = ClampFloat(timeLeft_ + 3.0f, 0.0f, kSurvivalMaxSeconds);

            // Odd waves (3, 5, 7, ...) restore 1 lost life if the player is missing any
            bool restoredLife = false;
            if ((survivalWave_ % 2 == 1) && survivalLives_ < kSurvivalStartLives) {
                ++survivalLives_;
                restoredLife = true;
            }

            // Every 3rd wave (3, 6, 9, ...) spawns a Juggernaut Boss
            bool spawnedBoss = false;
            if (survivalWave_ % 3 == 0) {
                spawnedBoss = SpawnJuggernautBoss();
            }

            if (outcome != nullptr) {
                outcome->survivalWaveUp = true;
                outcome->newWave = survivalWave_;
                outcome->survivalLifeRestored = restoredLife;
                if (spawnedBoss) {
                    outcome->bossSpawned = true;
                }
                outcome->pointsEarned = outcome->pointsEarned + kSurvivalWaveBonus;
            }
        }
    }
}

// ----------------------------------------------------------------------------
// Resolves one single bullet or shotgun pellet landing at screen point (x, y).
// Handles all 7 possible impact outcomes:
//   1. Hit a Hostage (penalty + streak reset + Survival life loss)
//   2. Hit an Explosive TNT Canister (blast damages/destroys nearby hostiles)
//   3. Hit a Chrono Orb (activates Bullet Time slow-motion)
//   4. Hit a Juggernaut Boss (armor chip or Boss defeat)
//   5. Body-shot an Armored target with >1 HP left (armor chip)
//   6. Standard / Bonus / Headshot / Armor-break elimination
//   7. Miss (records distance relative to nearest target for End Clipboard)
// ----------------------------------------------------------------------------
ShotRecord Session::ResolveImpact(const Gun& gun,
                                  float x,
                                  float y,
                                  TriggerOutcome* outcome,
                                  bool resetStreakOnMiss) {
    ShotRecord record;
    record.x = x;
    record.y = y;

    // Step 1: Find the nearest active target so misses still know where they
    // landed relative to a target on the End Clipboard diagram.
    Target* nearestTarget = nullptr;
    float bestDistance = std::numeric_limits<float>::max();

    for (int index = kMaxTargets - 1; index >= 0; --index) {
        if (!targets_[index].active) {
            continue;
        }

        float torsoDistance = std::hypot(x - targets_[index].x, y - targets_[index].y);
        float closestDistance = torsoDistance;

        if (!targets_[index].IsUtility()) {
            float headCenterY = targets_[index].y + targets_[index].radius * kTargetHeadOffsetYRatio;
            float headDistance = std::hypot(x - targets_[index].x, y - headCenterY);
            if (headDistance < closestDistance) {
                closestDistance = headDistance;
            }
        }

        if (closestDistance < bestDistance) {
            nearestTarget = &targets_[index];
            bestDistance = closestDistance;
        }
    }

    // Step 2: Use our recursive search to see if the shot hit any live target
    bool isHeadshot = false;
    int ringScore = 0;
    int hitIndex = FindHitTargetRecursive(targets_, kMaxTargets - 1, x, y, isHeadshot, ringScore);

    Target* hitTarget = nullptr;
    if (hitIndex >= 0) {
        hitTarget = &targets_[hitIndex];
    }

    // Step 3: Compute the combined environmental score multiplier
    // (Night Ops +15% and Active Reload Steady Hands +20%)
    float nightOpsMultiplier = 1.0f;
    if (nightOps_) {
        nightOpsMultiplier = kNightOpsScoreMultiplier;
    }

    float reloadBuffMultiplier = 1.0f;
    if (HasActiveReloadBuff()) {
        reloadBuffMultiplier = kActiveReloadScoreBoost;
    }

    float environmentMultiplier = nightOpsMultiplier * reloadBuffMultiplier;

    // ------------------------------------------------------------------------
    // CASE 1: Hit a blue NO-SHOOT Hostage target
    // ------------------------------------------------------------------------
    if (hitTarget != nullptr && hitTarget->IsHostage()) {
        record.isHit = false;
        record.isHostageHit = true;
        record.points = -kHostagePenalty;
        record.relX = x - hitTarget->x;
        record.relY = y - hitTarget->y;
        record.referenceRadius = hitTarget->radius;

        hitTarget->isHit = true;
        hitTarget->hitDisplayTimer = kHitDisplaySeconds;
        hitTarget->hitX = x;
        hitTarget->hitY = y;

        ++misses_;
        ++hostageHits_;
        currentStreak_ = 0;
        comboTimer_ = 0.0f;

        if (totalPoints_ > kHostagePenalty) {
            totalPoints_ = totalPoints_ - kHostagePenalty;
        } else {
            totalPoints_ = 0;
        }

        if (mode_ == DRILL_SURVIVAL) {
            --survivalLives_;
            if (survivalLives_ <= 0) {
                survivalLives_ = 0;
                finished_ = true;
            }
        }

        if (outcome != nullptr) {
            ++outcome->missesInShot;
            outcome->hitHostage = true;
            outcome->hostagePenalty = outcome->hostagePenalty + kHostagePenalty;
            outcome->hitCenterX = x;
            outcome->hitCenterY = y;
        }
    }
    // ------------------------------------------------------------------------
    // CASE 2: Hit an Explosive TNT Canister
    // ------------------------------------------------------------------------
    else if (hitTarget != nullptr && hitTarget->IsExplosive()) {
        float blastCenterX = hitTarget->x;
        float blastCenterY = hitTarget->y;

        hitTarget->isHit = true;
        hitTarget->hitDisplayTimer = kHitDisplaySeconds;
        hitTarget->hitX = x;
        hitTarget->hitY = y;

        ++hits_;
        ++currentStreak_;
        if (currentStreak_ > bestStreak_) {
            bestStreak_ = currentStreak_;
        }
        comboTimer_ = kComboWindowSeconds;

        float rawBasePoints = static_cast<float>(kExplosiveBasePoints) *
                              ComboMultiplier() *
                              environmentMultiplier;
        int basePoints = static_cast<int>(std::floor(rawBasePoints + 0.5f));
        int blastPoints = 0;

        // Snapshot which targets are inside the blast radius BEFORE wave
        // progression can spawn any new boss targets.
        bool inBlastRadius[kMaxTargets] = {};
        for (int index = 0; index < kMaxTargets; ++index) {
            if (index == hitIndex || !targets_[index].active || targets_[index].isHit) {
                continue;
            }
            if (targets_[index].IsHostage() || targets_[index].IsUtility()) {
                continue;
            }

            float distanceToBlast = std::hypot(targets_[index].x - blastCenterX,
                                               targets_[index].y - blastCenterY);
            if (distanceToBlast <= kExplosiveBlastRadius) {
                inBlastRadius[index] = true;
            }
        }

        // Apply explosion damage to every hostile caught in the blast radius
        for (int index = 0; index < kMaxTargets; ++index) {
            if (!inBlastRadius[index] || !targets_[index].active || targets_[index].isHit) {
                continue;
            }

            Target& blastTarget = targets_[index];

            if (blastTarget.IsJuggernaut()) {
                blastTarget.armorHp = blastTarget.armorHp - 2;
                blastTarget.armorFlashTimer = 0.28f;
                blastTarget.hitX = blastTarget.x;
                blastTarget.hitY = blastTarget.y;

                if (blastTarget.armorHp <= 0) {
                    blastTarget.armorHp = 0;
                    blastTarget.isHit = true;
                    blastTarget.hitDisplayTimer = kHitDisplaySeconds;
                    ++bossesDefeated_;
                    ++armoredDefeated_;
                    ++explosiveKillsTotal_;
                    ++sessionGunKills_[FindGunIndex(gun)];

                    float rawBossPoints = static_cast<float>(kJuggernautKillBonus) *
                                          ComboMultiplier() *
                                          environmentMultiplier;
                    int bossPoints = static_cast<int>(std::floor(rawBossPoints + 0.5f));
                    blastPoints = blastPoints + bossPoints;

                    if (outcome != nullptr) {
                        ++outcome->explosiveKills;
                        outcome->hitBossDefeated = true;
                        outcome->bossDamageDealt = outcome->bossDamageDealt + 2;
                    }

                    HandleEliminationProgression(blastTarget, false, outcome);
                } else {
                    float rawChipPoints = 16.0f * ComboMultiplier() * environmentMultiplier;
                    int chipPoints = static_cast<int>(std::floor(rawChipPoints + 0.5f));
                    blastPoints = blastPoints + chipPoints;

                    if (outcome != nullptr) {
                        outcome->hitBossChip = true;
                        outcome->bossDamageDealt = outcome->bossDamageDealt + 2;
                    }
                }
            } else {
                bool wasBonus = blastTarget.IsBonusTarget();
                bool wasArmored = blastTarget.IsArmored();

                blastTarget.armorHp = 0;
                blastTarget.isHit = true;
                blastTarget.hitDisplayTimer = kHitDisplaySeconds;
                blastTarget.hitX = blastTarget.x;
                blastTarget.hitY = blastTarget.y;

                if (wasArmored) {
                    ++armoredDefeated_;
                }
                ++explosiveKillsTotal_;
                ++sessionGunKills_[FindGunIndex(gun)];

                float armorFactor = 1.0f;
                if (wasArmored) {
                    armorFactor = kArmoredKillMultiplier;
                }

                float blastMultiplier = gun.scoreMultiplier *
                                        ComboMultiplier() *
                                        armorFactor *
                                        environmentMultiplier;

                // Targets destroyed by TNT award points equivalent to ring score 4
                int targetBlastPoints = CalculatePoints(4, wasBonus, blastMultiplier, false);
                blastPoints = blastPoints + targetBlastPoints;

                if (outcome != nullptr) {
                    ++outcome->explosiveKills;
                }

                HandleEliminationProgression(blastTarget, false, outcome);
            }
        }

        record.isHit = true;
        record.ringScore = 5;
        record.points = basePoints + blastPoints;
        record.reactionTime = ClampFloat(hitTarget->maxLifetime - hitTarget->timeRemaining, 0.0f, 99.0f);
        record.relX = x - hitTarget->x;
        record.relY = y - hitTarget->y;
        record.referenceRadius = hitTarget->radius;

        if (fastestHit_ < 0.0f || record.reactionTime < fastestHit_) {
            fastestHit_ = record.reactionTime;
        }

        totalPoints_ = totalPoints_ + record.points;

        if (bestShotIndex_ < 0 || record.points > shots_[bestShotIndex_].points) {
            bestShotIndex_ = shotCount_;
        }

        if (outcome != nullptr) {
            ++outcome->hitsInShot;
            outcome->pointsEarned = outcome->pointsEarned + record.points;
            outcome->hitExplosive = true;
            outcome->hitCenterX = x;
            outcome->hitCenterY = y;
            outcome->blastCenterX = blastCenterX;
            outcome->blastCenterY = blastCenterY;
        }
    }
    // ------------------------------------------------------------------------
    // CASE 3: Hit a Chrono Slow-Motion Orb
    // ------------------------------------------------------------------------
    else if (hitTarget != nullptr && hitTarget->IsChrono()) {
        hitTarget->isHit = true;
        hitTarget->hitDisplayTimer = kHitDisplaySeconds;
        hitTarget->hitX = x;
        hitTarget->hitY = y;

        ++hits_;
        ++currentStreak_;
        if (currentStreak_ > bestStreak_) {
            bestStreak_ = currentStreak_;
        }
        comboTimer_ = kComboWindowSeconds;
        bulletTimeTimer_ = kBulletTimeDuration;

        float rawPoints = static_cast<float>(kChronoBasePoints) *
                          ComboMultiplier() *
                          environmentMultiplier;
        int earnedPoints = static_cast<int>(std::floor(rawPoints + 0.5f));

        record.isHit = true;
        record.ringScore = 5;
        record.points = earnedPoints;
        record.reactionTime = ClampFloat(hitTarget->maxLifetime - hitTarget->timeRemaining, 0.0f, 99.0f);
        record.relX = x - hitTarget->x;
        record.relY = y - hitTarget->y;
        record.referenceRadius = hitTarget->radius;

        if (fastestHit_ < 0.0f || record.reactionTime < fastestHit_) {
            fastestHit_ = record.reactionTime;
        }

        totalPoints_ = totalPoints_ + earnedPoints;

        if (currentStreak_ % kStreakMilestoneStep == 0) {
            totalPoints_ = totalPoints_ + kStreakMilestoneBonus;
            if (outcome != nullptr) {
                outcome->streakMilestone = true;
                outcome->streakBonusAwarded = outcome->streakBonusAwarded + kStreakMilestoneBonus;
                outcome->pointsEarned = outcome->pointsEarned + kStreakMilestoneBonus;
            }
        }

        if (bestShotIndex_ < 0 || record.points > shots_[bestShotIndex_].points) {
            bestShotIndex_ = shotCount_;
        }

        if (outcome != nullptr) {
            ++outcome->hitsInShot;
            outcome->pointsEarned = outcome->pointsEarned + earnedPoints;
            outcome->hitChrono = true;
            outcome->hitCenterX = x;
            outcome->hitCenterY = y;
        }
    }
    // ------------------------------------------------------------------------
    // CASE 4: Hit the Juggernaut Boss target
    // ------------------------------------------------------------------------
    else if (hitTarget != nullptr && hitTarget->IsJuggernaut()) {
        int damage = 1;
        if (isHeadshot) {
            damage = kJuggernautHeadshotDamage;
        }

        hitTarget->armorHp = hitTarget->armorHp - damage;
        hitTarget->armorFlashTimer = 0.25f;
        hitTarget->hitX = x;
        hitTarget->hitY = y;

        ++hits_;
        if (isHeadshot) {
            ++headshots_;
            ++sessionGunHeadshots_[FindGunIndex(gun)];
        }
        if (ringScore == 5) {
            ++bullseyes_;
        }

        ++currentStreak_;
        if (currentStreak_ > bestStreak_) {
            bestStreak_ = currentStreak_;
        }
        comboTimer_ = kComboWindowSeconds;

        bool bossDefeated = (hitTarget->armorHp <= 0);
        int earnedPoints = 0;

        if (bossDefeated) {
            hitTarget->armorHp = 0;
            hitTarget->isHit = true;
            hitTarget->isHeadshot = isHeadshot;
            hitTarget->hitDisplayTimer = kHitDisplaySeconds;
            ++bossesDefeated_;
            ++armoredDefeated_;
            ++sessionGunKills_[FindGunIndex(gun)];

            float rawKillPoints = static_cast<float>(kJuggernautKillBonus) *
                                  ComboMultiplier() *
                                  environmentMultiplier;
            earnedPoints = static_cast<int>(std::floor(rawKillPoints + 0.5f));
        } else {
            float baseChipPoints = 8.0f;
            if (isHeadshot) {
                baseChipPoints = 20.0f;
            }

            float rawChipPoints = baseChipPoints *
                                  gun.scoreMultiplier *
                                  ComboMultiplier() *
                                  environmentMultiplier;
            int roundedChipPoints = static_cast<int>(std::floor(rawChipPoints + 0.5f));
            earnedPoints = ClampInt(roundedChipPoints, 1, 999);
        }

        record.isHit = true;
        record.isHeadshot = isHeadshot;
        record.isArmored = true;
        record.isArmorChip = !bossDefeated;
        record.ringScore = ringScore;
        record.points = earnedPoints;
        record.reactionTime = ClampFloat(hitTarget->maxLifetime - hitTarget->timeRemaining, 0.0f, 99.0f);
        record.relX = x - hitTarget->x;
        record.relY = y - hitTarget->y;
        record.referenceRadius = hitTarget->radius;

        if (fastestHit_ < 0.0f || record.reactionTime < fastestHit_) {
            fastestHit_ = record.reactionTime;
        }

        totalPoints_ = totalPoints_ + earnedPoints;

        if (currentStreak_ % kStreakMilestoneStep == 0) {
            totalPoints_ = totalPoints_ + kStreakMilestoneBonus;
            if (outcome != nullptr) {
                outcome->streakMilestone = true;
                outcome->streakBonusAwarded = outcome->streakBonusAwarded + kStreakMilestoneBonus;
                outcome->pointsEarned = outcome->pointsEarned + kStreakMilestoneBonus;
            }
        }

        if (bestShotIndex_ < 0 || record.points > shots_[bestShotIndex_].points) {
            bestShotIndex_ = shotCount_;
        }

        if (outcome != nullptr) {
            ++outcome->hitsInShot;
            outcome->pointsEarned = outcome->pointsEarned + earnedPoints;
            if (isHeadshot) {
                outcome->hitHeadshot = true;
            }
            if (ringScore == 5) {
                outcome->hitBullseye = true;
            }
            outcome->bossDamageDealt = outcome->bossDamageDealt + damage;
            if (bossDefeated) {
                outcome->hitBossDefeated = true;
            } else {
                outcome->hitBossChip = true;
            }
            outcome->hitCenterX = x;
            outcome->hitCenterY = y;
        }

        if (bossDefeated) {
            HandleEliminationProgression(*hitTarget, isHeadshot, outcome);
        }
    }
    // ------------------------------------------------------------------------
    // CASE 5: Body-shot on an Armored target whose armor is still intact (HP > 1)
    // (Note: A headshot bypasses this branch and shatters armor in one shot!)
    // ------------------------------------------------------------------------
    else if (hitTarget != nullptr && hitTarget->IsArmored() && !isHeadshot && hitTarget->armorHp > 1) {
        hitTarget->armorHp = hitTarget->armorHp - 1;
        hitTarget->armorFlashTimer = 0.24f;
        hitTarget->hitX = x;
        hitTarget->hitY = y;

        ++hits_;
        ++currentStreak_;
        if (currentStreak_ > bestStreak_) {
            bestStreak_ = currentStreak_;
        }
        comboTimer_ = kComboWindowSeconds;

        float totalMultiplier = gun.scoreMultiplier * ComboMultiplier() * environmentMultiplier;
        float rawChipPoints = static_cast<float>(ringScore) * 0.5f * totalMultiplier;
        int roundedChipPoints = static_cast<int>(std::floor(rawChipPoints + 0.5f));
        int chipPoints = ClampInt(roundedChipPoints, 1, 999);

        record.isHit = true;
        record.isArmored = true;
        record.isArmorChip = true;
        record.ringScore = ringScore;
        record.points = chipPoints;
        record.reactionTime = ClampFloat(hitTarget->maxLifetime - hitTarget->timeRemaining, 0.0f, 99.0f);
        record.relX = x - hitTarget->x;
        record.relY = y - hitTarget->y;
        record.referenceRadius = hitTarget->radius;

        if (fastestHit_ < 0.0f || record.reactionTime < fastestHit_) {
            fastestHit_ = record.reactionTime;
        }

        totalPoints_ = totalPoints_ + chipPoints;

        if (currentStreak_ % kStreakMilestoneStep == 0) {
            totalPoints_ = totalPoints_ + kStreakMilestoneBonus;
            if (outcome != nullptr) {
                outcome->streakMilestone = true;
                outcome->streakBonusAwarded = outcome->streakBonusAwarded + kStreakMilestoneBonus;
                outcome->pointsEarned = outcome->pointsEarned + kStreakMilestoneBonus;
            }
        }

        // Update best shot (tie-broken by faster reaction time)
        bool isNewBestShot = false;
        if (bestShotIndex_ < 0) {
            isNewBestShot = true;
        } else if (record.points > shots_[bestShotIndex_].points) {
            isNewBestShot = true;
        } else if (record.points == shots_[bestShotIndex_].points &&
                   record.reactionTime < shots_[bestShotIndex_].reactionTime) {
            isNewBestShot = true;
        }

        if (isNewBestShot) {
            bestShotIndex_ = shotCount_;
        }

        if (outcome != nullptr) {
            ++outcome->hitsInShot;
            outcome->pointsEarned = outcome->pointsEarned + chipPoints;
            outcome->hitArmorChip = true;
            outcome->hitCenterX = x;
            outcome->hitCenterY = y;
        }
    }
    // ------------------------------------------------------------------------
    // CASE 6: Standard hit, Bonus target hit, or Armored target elimination
    // ------------------------------------------------------------------------
    else if (hitTarget != nullptr) {
        bool isBonus = hitTarget->IsBonusTarget();
        bool wasArmored = hitTarget->IsArmored();

        ++hits_;
        int gunIdx = FindGunIndex(gun);
        ++sessionGunKills_[gunIdx];
        if (ringScore == 5) {
            ++bullseyes_;
        }
        if (isHeadshot) {
            ++headshots_;
            ++sessionGunHeadshots_[gunIdx];
        }
        if (wasArmored) {
            ++armoredDefeated_;
        }

        ++currentStreak_;
        if (currentStreak_ > bestStreak_) {
            bestStreak_ = currentStreak_;
        }
        comboTimer_ = kComboWindowSeconds;

        float armorFactor = 1.0f;
        if (wasArmored) {
            armorFactor = kArmoredKillMultiplier;
        }

        float totalMultiplier = gun.scoreMultiplier *
                                ComboMultiplier() *
                                armorFactor *
                                environmentMultiplier;

        record.isHit = true;
        record.isHeadshot = isHeadshot;
        record.ringScore = ringScore;
        record.isBonus = isBonus;
        record.isArmored = wasArmored;
        record.points = CalculatePoints(ringScore, isBonus, totalMultiplier, isHeadshot);
        record.reactionTime = ClampFloat(hitTarget->maxLifetime - hitTarget->timeRemaining, 0.0f, 99.0f);
        record.relX = x - hitTarget->x;
        record.relY = y - hitTarget->y;
        record.referenceRadius = hitTarget->radius;

        hitTarget->armorHp = 0;
        hitTarget->isHit = true;
        hitTarget->isHeadshot = isHeadshot;
        hitTarget->hitDisplayTimer = kHitDisplaySeconds;
        hitTarget->hitX = x;
        hitTarget->hitY = y;

        if (fastestHit_ < 0.0f || record.reactionTime < fastestHit_) {
            fastestHit_ = record.reactionTime;
        }

        totalPoints_ = totalPoints_ + record.points;

        if (currentStreak_ % kStreakMilestoneStep == 0) {
            totalPoints_ = totalPoints_ + kStreakMilestoneBonus;
            if (outcome != nullptr) {
                outcome->streakMilestone = true;
                outcome->streakBonusAwarded = outcome->streakBonusAwarded + kStreakMilestoneBonus;
                outcome->pointsEarned = outcome->pointsEarned + kStreakMilestoneBonus;
            }
        }

        // Update best shot (tie-broken by faster reaction time)
        bool isNewBestShot = false;
        if (bestShotIndex_ < 0) {
            isNewBestShot = true;
        } else if (record.points > shots_[bestShotIndex_].points) {
            isNewBestShot = true;
        } else if (record.points == shots_[bestShotIndex_].points &&
                   record.reactionTime < shots_[bestShotIndex_].reactionTime) {
            isNewBestShot = true;
        }

        if (isNewBestShot) {
            bestShotIndex_ = shotCount_;
        }

        if (outcome != nullptr) {
            ++outcome->hitsInShot;
            outcome->pointsEarned = outcome->pointsEarned + record.points;
            if (record.isBonus) {
                outcome->hitBonus = true;
            }
            if (ringScore == 5) {
                outcome->hitBullseye = true;
            }
            if (isHeadshot) {
                outcome->hitHeadshot = true;
            }
            if (wasArmored) {
                outcome->hitArmorBreak = true;
            }
            outcome->hitCenterX = x;
            outcome->hitCenterY = y;
        }

        HandleEliminationProgression(*hitTarget, isHeadshot, outcome);
    }
    // ------------------------------------------------------------------------
    // CASE 7: Miss (bullet did not touch any active target)
    // ------------------------------------------------------------------------
    else {
        ++misses_;

        if (resetStreakOnMiss) {
            currentStreak_ = 0;
            comboTimer_ = 0.0f;
        }

        if (nearestTarget != nullptr) {
            record.relX = x - nearestTarget->x;
            record.relY = y - nearestTarget->y;
            record.referenceRadius = nearestTarget->radius;
        } else {
            float laneCenterX = static_cast<float>(kScreenWidth) * 0.5f;
            float laneCenterY = static_cast<float>(kTopBarHeight + kScreenHeight - kBottomBarHeight) * 0.5f;
            record.relX = x - laneCenterX;
            record.relY = y - laneCenterY;
            record.referenceRadius = 200.0f;
        }

        if (outcome != nullptr) {
            ++outcome->missesInShot;
        }
    }

    ++shotsFired_;
    AppendShot(record);
    return record;
}

// ----------------------------------------------------------------------------
// Direct impact helper used by tests to place an exact hit at (x, y) without
// weapon spread or ammo checks.
// ----------------------------------------------------------------------------
bool Session::RecordImpact(const Gun& gun, float x, float y) {
    if (finished_ || !std::isfinite(x) || !std::isfinite(y)) {
        return false;
    }

    ResolveImpact(gun, x, y, nullptr, true);
    return true;
}

int Session::GunKills(int gunIndex) const {
    if (gunIndex < 0 || gunIndex >= kGunCount) {
        return 0;
    }
    return sessionGunKills_[gunIndex];
}

int Session::GunHeadshots(int gunIndex) const {
    if (gunIndex < 0 || gunIndex >= kGunCount) {
        return 0;
    }
    return sessionGunHeadshots_[gunIndex];
}

// ----------------------------------------------------------------------------
// Computes the current bullet spread radius (in pixels) from gun accuracy and
// accumulated recoil bloom. Red Laser reduces spread by 12%; Steady Hands cuts
// spread in half.
// ----------------------------------------------------------------------------
float Session::CurrentSpreadPx(const Gun& gun) const {
    float inaccuracySpread = (1.0f - gun.accuracy) * 45.0f;
    float recoilSpread = recoilBloom_ * 22.0f;
    float totalSpread = inaccuracySpread + recoilSpread;

    if (laserSightActive_) {
        totalSpread = totalSpread * kLaserSpreadScale;
    }
    if (HasActiveReloadBuff()) {
        totalSpread = totalSpread * 0.5f;
    }
    return totalSpread;
}

// ----------------------------------------------------------------------------
// Returns how far the current reload has progressed, from 0.0 (just started)
// to 1.0 (finished). Returns 0.0 when not reloading.
// ----------------------------------------------------------------------------
float Session::ReloadProgress() const {
    if (!isReloading_ || reloadDuration_ <= 0.0f) {
        return 0.0f;
    }

    float rawProgress = 1.0f - (reloadTimer_ / reloadDuration_);
    return ClampFloat(rawProgress, 0.0f, 1.0f);
}

// ----------------------------------------------------------------------------
// Processes a trigger pull (mouse click or hold) at cursor position (x, y).
// Checks fire mode, cooldown, firing area, reload/ammo state, then resolves
// each pellet in the shot and updates recoil + auto-reload.
// ----------------------------------------------------------------------------
TriggerOutcome Session::Trigger(const Gun& gun, float x, float y, bool pressed, bool held) {
    TriggerOutcome outcome;

    // Automatic weapons fire while held; semi-auto weapons require a fresh press
    bool wantsToFire = pressed;
    if (gun.IsAutomatic()) {
        wantsToFire = held;
    }

    if (finished_ || fireCooldown_ > 0.0f || !wantsToFire || !IsInsideFiringArea(x, y)) {
        return outcome;
    }

    // Clicking while reloading produces a dry-fire click sound
    if (isReloading_) {
        if (pressed) {
            outcome.dryFired = true;
        }
        return outcome;
    }

    // Pulling the trigger on an empty magazine dry-fires and begins a reload
    if (!infiniteAmmo_ && ammoInMag_ <= 0) {
        outcome.dryFired = true;
        outcome.reloadStarted = StartReload(gun);
        return outcome;
    }

    // Fire the weapon
    outcome.fired = true;
    fireCooldown_ = 1.0f / (gun.fireRate * 8.0f);
    if (!infiniteAmmo_) {
        --ammoInMag_;
    }

    float spreadPixels = CurrentSpreadPx(gun);
    int pelletCount = ClampInt(gun.pelletsPerShot, 1, kMaxPelletsPerShot);

    // Single-bullet guns reset streak immediately on a miss; multi-pellet
    // shotguns only reset streak if ALL pellets miss.
    bool resetStreakPerPellet = (pelletCount == 1);

    for (int pelletIndex = 0; pelletIndex < pelletCount; ++pelletIndex) {
        float impactX = x + RandomBetween(-spreadPixels, spreadPixels);
        float impactY = y + RandomBetween(-spreadPixels, spreadPixels);

        ShotRecord pelletRecord = ResolveImpact(gun, impactX, impactY, &outcome, resetStreakPerPellet);
        outcome.pellets[outcome.pelletCount] = pelletRecord;
        ++outcome.pelletCount;

        if (finished_ || outcome.gunGamePromoted) {
            break;
        }
    }

    // For multi-pellet shots (like the shotgun), reset the streak only if zero
    // pellets landed on a target.
    if (!resetStreakPerPellet && outcome.hitsInShot == 0 && outcome.missesInShot > 0) {
        currentStreak_ = 0;
        comboTimer_ = 0.0f;
    }

    // Apply recoil bloom and auto-reload when the last round is spent
    // (skipped if Gun Game just switched us to a fresh weapon).
    if (!outcome.gunGamePromoted) {
        float recoilGain = gun.recoilPerShot;
        if (HasActiveReloadBuff()) {
            recoilGain = gun.recoilPerShot * 0.5f;
        }

        recoilBloom_ = ClampFloat(recoilBloom_ + recoilGain, 0.0f, 1.0f);

        if (!finished_ && !infiniteAmmo_ && ammoInMag_ == 0) {
            outcome.reloadStarted = StartReload(gun);
        }
    }

    return outcome;
}

// ----------------------------------------------------------------------------
// Returns hit accuracy as a percentage from 0.0 to 100.0, or -1.0 if no shots
// have been fired yet.
// ----------------------------------------------------------------------------
float Session::Accuracy() const {
    if (shotsFired_ <= 0) {
        return -1.0f;
    }

    float rawPercent = static_cast<float>(hits_) * 100.0f / static_cast<float>(shotsFired_);
    return ClampFloat(rawPercent, 0.0f, 100.0f);
}

// ============================================================================
// SECTION 5: Class RunHistory — Recent Runs, Leaderboard, and File I/O
// ============================================================================

// ----------------------------------------------------------------------------
// Adds a completed run's score to the rolling 5-run history, updates the
// Personal Best flag/score, and increments the lifetime run counter.
// ----------------------------------------------------------------------------
void RunHistory::Append(int score) {
    isNewBest_ = (score > personalBestScore_);
    if (isNewBest_) {
        personalBestScore_ = score;
    }

    if (count_ < kHistoryLength) {
        scores_[count_] = score;
        ++count_;
    } else {
        // History is full: shift older scores one slot left to drop the oldest
        for (int index = 0; index + 1 < kHistoryLength; ++index) {
            scores_[index] = scores_[index + 1];
        }
        scores_[kHistoryLength - 1] = score;
    }

    ++totalRunsCompleted_;
}

// ----------------------------------------------------------------------------
// Insertion Sort (descending by score):
// Keeps leaderboard_[0 .. leaderboardCount_ - 1] ordered from highest score
// down to lowest score.
// ----------------------------------------------------------------------------
void RunHistory::SortLeaderboardDescending() {
    for (int index = 1; index < leaderboardCount_; ++index) {
        LeaderboardEntry keyEntry = leaderboard_[index];
        int scanIndex = index - 1;

        while (scanIndex >= 0 && leaderboard_[scanIndex].score < keyEntry.score) {
            leaderboard_[scanIndex + 1] = leaderboard_[scanIndex];
            --scanIndex;
        }

        leaderboard_[scanIndex + 1] = keyEntry;
    }
}

// ----------------------------------------------------------------------------
// Attempts to insert or improve a player's score on the Top-10 leaderboard.
// Returns true if the leaderboard changed, or false if the score did not make
// the board / did not beat the player's existing personal high on the board.
// ----------------------------------------------------------------------------
bool RunHistory::RecordLeaderboardScore(const std::string& playerName, int score) {
    if (score <= 0) {
        return false;
    }

    std::string cleanName = SanitizeLeaderboardName(playerName);
    if (cleanName.empty()) {
        return false;
    }

    // Check whether this player already has an entry on the leaderboard
    for (int index = 0; index < leaderboardCount_; ++index) {
        if (EqualsIgnoreCase(leaderboard_[index].name, cleanName)) {
            if (score > leaderboard_[index].score) {
                leaderboard_[index].name = cleanName;
                leaderboard_[index].score = score;
                SortLeaderboardDescending();
                return true;
            }
            return false;
        }
    }

    // If the leaderboard still has open slots, add the player directly
    if (leaderboardCount_ < kLeaderboardSize) {
        LeaderboardEntry newEntry;
        newEntry.name = cleanName;
        newEntry.score = score;
        leaderboard_[leaderboardCount_] = newEntry;
        ++leaderboardCount_;
        SortLeaderboardDescending();
        return true;
    }

    // Otherwise replace the lowest (10th-place) entry if the new score beats it
    int lastSlot = kLeaderboardSize - 1;
    if (score > leaderboard_[lastSlot].score) {
        LeaderboardEntry newEntry;
        newEntry.name = cleanName;
        newEntry.score = score;
        leaderboard_[lastSlot] = newEntry;
        SortLeaderboardDescending();
        return true;
    }

    return false;
}

// ----------------------------------------------------------------------------
// Erases all entries from the Top-10 leaderboard.
// ----------------------------------------------------------------------------
void RunHistory::ClearLeaderboard() {
    leaderboardCount_ = 0;
    for (int index = 0; index < kLeaderboardSize; ++index) {
        leaderboard_[index] = LeaderboardEntry();
    }
}

// ----------------------------------------------------------------------------
// Selection Sort (FOCP Lecture 27):
// Copies the recent scores into outScores and sorts them from highest to
// lowest by repeatedly finding the largest remaining element and swapping it
// into place. Returns the number of scores copied.
// ----------------------------------------------------------------------------
int RunHistory::GetSortedScoresDescending(int outScores[kHistoryLength]) const {
    for (int index = 0; index < count_; ++index) {
        outScores[index] = scores_[index];
    }

    for (int currentIndex = 0; currentIndex < count_ - 1; ++currentIndex) {
        int maxIndex = currentIndex;

        for (int scanIndex = currentIndex + 1; scanIndex < count_; ++scanIndex) {
            if (outScores[scanIndex] > outScores[maxIndex]) {
                maxIndex = scanIndex;
            }
        }

        int tempScore = outScores[currentIndex];
        outScores[currentIndex] = outScores[maxIndex];
        outScores[maxIndex] = tempScore;
    }

    return count_;
}

// ----------------------------------------------------------------------------
// File Output with std::ofstream:
// Saves player settings, recent scores, Personal Best, and Top-10 leaderboard
// to a plain-text "key=value" file. Returns true if writing succeeded.
// ----------------------------------------------------------------------------
bool RunHistory::SaveToFile(const std::string& path,
                            const std::string& lastPlayerName,
                            bool musicMuted,
                            bool sfxEnabled,
                            float masterVolume,
                            float musicVolume,
                            float sfxVolume,
                            bool infiniteAmmo,
                            bool nightOps) const {
    std::ofstream outputFile(path.c_str(), std::ios::trunc);
    if (!outputFile.is_open()) {
        return false;
    }

    // Convert booleans to 1 or 0 so the save file stays simple and readable
    int musicMutedFlag = 0;
    if (musicMuted) {
        musicMutedFlag = 1;
    }

    int sfxEnabledFlag = 0;
    if (sfxEnabled) {
        sfxEnabledFlag = 1;
    }

    int infiniteAmmoFlag = 0;
    if (infiniteAmmo) {
        infiniteAmmoFlag = 1;
    }

    int nightOpsFlag = 0;
    if (nightOps) {
        nightOpsFlag = 1;
    }

    float safeMasterVolume = ClampFloat(masterVolume, 0.0f, 1.0f);
    float safeMusicVolume = ClampFloat(musicVolume, 0.0f, 1.0f);
    float safeSfxVolume = ClampFloat(sfxVolume, 0.0f, 1.0f);

    // Write run history counters and comma-separated recent scores
    outputFile << "personal_best=" << personalBestScore_ << "\n";
    outputFile << "total_runs=" << totalRunsCompleted_ << "\n";
    outputFile << "count=" << count_ << "\n";
    outputFile << "scores=";

    for (int index = 0; index < count_; ++index) {
        if (index > 0) {
            outputFile << ",";
        }
        outputFile << scores_[index];
    }

    outputFile << "\n";

    // Write player name, audio settings, and gameplay toggles
    outputFile << "player_name=" << lastPlayerName << "\n";
    outputFile << "music_muted=" << musicMutedFlag << "\n";
    outputFile << "sfx_enabled=" << sfxEnabledFlag << "\n";
    outputFile << "master_volume=" << safeMasterVolume << "\n";
    outputFile << "music_volume=" << safeMusicVolume << "\n";
    outputFile << "sfx_volume=" << safeSfxVolume << "\n";
    outputFile << "infinite_ammo=" << infiniteAmmoFlag << "\n";
    outputFile << "night_ops=" << nightOpsFlag << "\n";

    // Write leaderboard count followed by one "lb_<i>=<score>|<name>" line per entry
    outputFile << "leaderboard_count=" << leaderboardCount_ << "\n";

    for (int index = 0; index < leaderboardCount_; ++index) {
        outputFile << "lb_" << index << "="
                   << leaderboard_[index].score << "|"
                   << leaderboard_[index].name << "\n";
    }

    // Write equipped reticle style and per-weapon mastery rows
    outputFile << "reticle_style=" << static_cast<int>(reticleStyle_) << "\n";
    for (int gunIndex = 0; gunIndex < kGunCount; ++gunIndex) {
        const WeaponMastery& wm = mastery_[gunIndex];
        outputFile << "mastery_" << gunIndex << "="
                   << wm.kills << ","
                   << wm.headshots << ","
                   << static_cast<int>(wm.finish) << ","
                   << (wm.laserEnabled ? 1 : 0) << "\n";
    }

    return outputFile.good();
}

// ----------------------------------------------------------------------------
// File Input with std::ifstream:
// Reads a plain-text "key=value" save file line by line and restores player
// settings, recent scores, Personal Best, Top-10 leaderboard, and weapon mastery.
// Returns true if the file was opened and read.
// ----------------------------------------------------------------------------
bool RunHistory::LoadFromFile(const std::string& path,
                              std::string& lastPlayerNameOut,
                              bool& musicMutedOut,
                              bool& sfxEnabledOut,
                              float* masterVolumeOut,
                              float* musicVolumeOut,
                              float* sfxVolumeOut,
                              bool* infiniteAmmoOut,
                              bool* nightOpsOut) {
    std::ifstream inputFile(path.c_str());
    if (!inputFile.is_open()) {
        return false;
    }

    // Clear any old leaderboard rows and mastery before reading saved state
    leaderboardCount_ = 0;
    for (int index = 0; index < kLeaderboardSize; ++index) {
        leaderboard_[index] = LeaderboardEntry();
    }
    ResetMastery();

    std::string line;
    while (std::getline(inputFile, line)) {
        // Strip Windows carriage return ('\r') if present at the end of the line
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        // Split "key=value" at the first '=' character
        std::size_t equalsPosition = line.find('=');
        if (equalsPosition == std::string::npos) {
            continue;
        }

        std::string key = line.substr(0, equalsPosition);
        std::string value = line.substr(equalsPosition + 1);

        int parsedInt = 0;
        float parsedFloat = 0.0f;

        if (key == "personal_best" && ParseIntSafe(value, parsedInt)) {
            if (parsedInt > 0) {
                personalBestScore_ = parsedInt;
            } else {
                personalBestScore_ = 0;
            }
        } else if (key == "total_runs" && ParseIntSafe(value, parsedInt)) {
            if (parsedInt > 0) {
                totalRunsCompleted_ = static_cast<unsigned long>(parsedInt);
            } else {
                totalRunsCompleted_ = 0ul;
            }
        } else if (key == "count" && ParseIntSafe(value, parsedInt)) {
            count_ = ClampInt(parsedInt, 0, kHistoryLength);
        } else if (key == "scores") {
            // Parse comma-separated recent scores (for example "320,480,515")
            int scoreIndex = 0;
            std::size_t tokenStart = 0;

            while (tokenStart <= value.size() && scoreIndex < kHistoryLength) {
                std::size_t commaPosition = value.find(',', tokenStart);

                std::string token;
                if (commaPosition == std::string::npos) {
                    token = value.substr(tokenStart);
                } else {
                    token = value.substr(tokenStart, commaPosition - tokenStart);
                }

                if (ParseIntSafe(token, parsedInt)) {
                    if (parsedInt > 0) {
                        scores_[scoreIndex] = parsedInt;
                    } else {
                        scores_[scoreIndex] = 0;
                    }
                    ++scoreIndex;
                }

                if (commaPosition == std::string::npos) {
                    break;
                }

                tokenStart = commaPosition + 1;
            }

            count_ = scoreIndex;
        } else if (key == "player_name") {
            lastPlayerNameOut = value.substr(0, static_cast<std::size_t>(kNameMaxLength));
        } else if (key == "music_muted") {
            musicMutedOut = (value == "1");
        } else if (key == "sfx_enabled") {
            sfxEnabledOut = (value != "0");
        } else if (key == "master_volume" &&
                   masterVolumeOut != nullptr &&
                   ParseFloatSafe(value, parsedFloat)) {
            *masterVolumeOut = ClampFloat(parsedFloat, 0.0f, 1.0f);
        } else if (key == "music_volume" &&
                   musicVolumeOut != nullptr &&
                   ParseFloatSafe(value, parsedFloat)) {
            *musicVolumeOut = ClampFloat(parsedFloat, 0.0f, 1.0f);
        } else if (key == "sfx_volume" &&
                   sfxVolumeOut != nullptr &&
                   ParseFloatSafe(value, parsedFloat)) {
            *sfxVolumeOut = ClampFloat(parsedFloat, 0.0f, 1.0f);
        } else if (key == "infinite_ammo" && infiniteAmmoOut != nullptr) {
            *infiniteAmmoOut = (value == "1");
        } else if (key == "night_ops" && nightOpsOut != nullptr) {
            *nightOpsOut = (value == "1");
        } else if (key == "reticle_style" && ParseIntSafe(value, parsedInt)) {
            int safeStyle = ClampInt(parsedInt, 0, static_cast<int>(RETICLE_COUNT) - 1);
            reticleStyle_ = static_cast<ReticleStyle>(safeStyle);
        } else if (key.size() >= 9 && key.compare(0, 8, "mastery_") == 0) {
            int gunIndex = -1;
            if (ParseIntSafe(key.substr(8), gunIndex) && gunIndex >= 0 && gunIndex < kGunCount) {
                int fields[4] = {0, 0, 0, 0};
                int fieldCount = 0;
                std::size_t tokenStart = 0;
                while (tokenStart <= value.size() && fieldCount < 4) {
                    std::size_t commaPos = value.find(',', tokenStart);
                    std::string tok = (commaPos == std::string::npos)
                        ? value.substr(tokenStart)
                        : value.substr(tokenStart, commaPos - tokenStart);
                    int fieldVal = 0;
                    if (ParseIntSafe(tok, fieldVal)) {
                        fields[fieldCount] = fieldVal;
                    }
                    ++fieldCount;
                    if (commaPos == std::string::npos) {
                        break;
                    }
                    tokenStart = commaPos + 1;
                }
                WeaponMastery& wm = mastery_[gunIndex];
                wm.kills = (fields[0] > 0) ? fields[0] : 0;
                wm.headshots = (fields[1] > 0) ? fields[1] : 0;
                int finishIdx = ClampInt(fields[2], 0, static_cast<int>(FINISH_COUNT) - 1);
                wm.finish = static_cast<GunFinish>(finishIdx);
                wm.laserEnabled = (fields[3] != 0);
            }
        } else if (key.size() >= 4 && key.compare(0, 3, "lb_") == 0) {
            // Leaderboard entry formatted as "<score>|<playerName>"
            std::size_t barPosition = value.find('|');
            if (barPosition != std::string::npos) {
                std::string scoreText = value.substr(0, barPosition);
                std::string entryName = value.substr(barPosition + 1);

                if (ParseIntSafe(scoreText, parsedInt) && parsedInt > 0) {
                    RecordLeaderboardScore(entryName, parsedInt);
                }
            }
        }
    }

    SanitizeMastery();
    isNewBest_ = false;
    return true;
}

// ============================================================================
// Weapon Mastery & Cosmetic Unlock Methods (RunHistory)
// ============================================================================

const WeaponMastery& RunHistory::GunMastery(int gunIndex) const {
    int safeIdx = ClampInt(gunIndex, 0, kGunCount - 1);
    return mastery_[safeIdx];
}

int RunHistory::MasteryTier(int gunIndex) const {
    const WeaponMastery& wm = GunMastery(gunIndex);
    if (wm.kills >= kMasteryTier2Kills && wm.headshots >= kMasteryTier3Headshots) {
        return 3;
    }
    if (wm.kills >= kMasteryTier2Kills) {
        return 2;
    }
    if (wm.kills >= kMasteryTier1Kills) {
        return 1;
    }
    return 0;
}

bool RunHistory::IsFinishUnlocked(int gunIndex, GunFinish finish) const {
    const WeaponMastery& wm = GunMastery(gunIndex);
    if (finish == FINISH_STANDARD) {
        return true;
    }
    if (finish == FINISH_CARBON) {
        return wm.kills >= kMasteryTier1Kills;
    }
    if (finish == FINISH_GOLD) {
        return wm.headshots >= kMasteryTier3Headshots;
    }
    return false;
}

bool RunHistory::IsLaserUnlocked(int gunIndex) const {
    return GunMastery(gunIndex).kills >= kMasteryTier2Kills;
}

bool RunHistory::IsGunLaserEquipped(int gunIndex) const {
    const WeaponMastery& wm = GunMastery(gunIndex);
    return wm.laserEnabled && IsLaserUnlocked(gunIndex);
}

bool RunHistory::IsReticleUnlocked(ReticleStyle style) const {
    if (style == RETICLE_CLASSIC) {
        return true;
    }
    for (int gunIndex = 0; gunIndex < kGunCount; ++gunIndex) {
        if (style == RETICLE_DOT && mastery_[gunIndex].kills >= kMasteryTier1Kills) {
            return true;
        }
        if (style == RETICLE_HOLO && mastery_[gunIndex].kills >= kMasteryTier2Kills) {
            return true;
        }
        if (style == RETICLE_CHEVRON && mastery_[gunIndex].headshots >= kMasteryTier3Headshots) {
            return true;
        }
    }
    return false;
}

MasteryUnlockReport RunHistory::RecordWeaponStats(int gunIndex, int addedKills, int addedHeadshots) {
    MasteryUnlockReport report;
    if (gunIndex < 0 || gunIndex >= kGunCount || (addedKills <= 0 && addedHeadshots <= 0)) {
        return report;
    }

    bool hadCarbon = IsFinishUnlocked(gunIndex, FINISH_CARBON);
    bool hadLaser = IsLaserUnlocked(gunIndex);
    bool hadGold = IsFinishUnlocked(gunIndex, FINISH_GOLD);
    bool hadDot = IsReticleUnlocked(RETICLE_DOT);
    bool hadHolo = IsReticleUnlocked(RETICLE_HOLO);
    bool hadChevron = IsReticleUnlocked(RETICLE_CHEVRON);

    if (addedKills > 0) {
        mastery_[gunIndex].kills += addedKills;
    }
    if (addedHeadshots > 0) {
        mastery_[gunIndex].headshots += addedHeadshots;
    }

    report.unlockedCarbon = (!hadCarbon && IsFinishUnlocked(gunIndex, FINISH_CARBON));
    report.unlockedLaser = (!hadLaser && IsLaserUnlocked(gunIndex));
    report.unlockedGold = (!hadGold && IsFinishUnlocked(gunIndex, FINISH_GOLD));
    report.unlockedDotReticle = (!hadDot && IsReticleUnlocked(RETICLE_DOT));
    report.unlockedHoloReticle = (!hadHolo && IsReticleUnlocked(RETICLE_HOLO));
    report.unlockedChevronReticle = (!hadChevron && IsReticleUnlocked(RETICLE_CHEVRON));

    if (report.AnyUnlocked()) {
        report.unlockedGunIndex = gunIndex;
    }

    return report;
}

bool RunHistory::SetGunFinish(int gunIndex, GunFinish finish) {
    if (gunIndex < 0 || gunIndex >= kGunCount || !IsFinishUnlocked(gunIndex, finish)) {
        return false;
    }
    mastery_[gunIndex].finish = finish;
    return true;
}

bool RunHistory::CycleGunFinish(int gunIndex) {
    if (gunIndex < 0 || gunIndex >= kGunCount) {
        return false;
    }
    int current = static_cast<int>(mastery_[gunIndex].finish);
    for (int step = 1; step < static_cast<int>(FINISH_COUNT); ++step) {
        GunFinish candidate = static_cast<GunFinish>((current + step) % static_cast<int>(FINISH_COUNT));
        if (IsFinishUnlocked(gunIndex, candidate)) {
            mastery_[gunIndex].finish = candidate;
            return true;
        }
    }
    return false;
}

bool RunHistory::SetGunLaser(int gunIndex, bool enabled) {
    if (gunIndex < 0 || gunIndex >= kGunCount) {
        return false;
    }
    if (enabled && !IsLaserUnlocked(gunIndex)) {
        return false;
    }
    mastery_[gunIndex].laserEnabled = enabled;
    return true;
}

bool RunHistory::ToggleGunLaser(int gunIndex) {
    if (gunIndex < 0 || gunIndex >= kGunCount || !IsLaserUnlocked(gunIndex)) {
        return false;
    }
    mastery_[gunIndex].laserEnabled = !mastery_[gunIndex].laserEnabled;
    return true;
}

bool RunHistory::SetReticleStyle(ReticleStyle style) {
    if (!IsReticleUnlocked(style)) {
        return false;
    }
    reticleStyle_ = style;
    return true;
}

bool RunHistory::CycleReticleStyle() {
    int current = static_cast<int>(reticleStyle_);
    for (int step = 1; step < static_cast<int>(RETICLE_COUNT); ++step) {
        ReticleStyle candidate = static_cast<ReticleStyle>((current + step) % static_cast<int>(RETICLE_COUNT));
        if (IsReticleUnlocked(candidate)) {
            reticleStyle_ = candidate;
            return true;
        }
    }
    return false;
}

void RunHistory::ResetMastery() {
    for (int gunIndex = 0; gunIndex < kGunCount; ++gunIndex) {
        mastery_[gunIndex] = WeaponMastery();
    }
    reticleStyle_ = RETICLE_CLASSIC;
}

void RunHistory::SanitizeMastery() {
    for (int gunIndex = 0; gunIndex < kGunCount; ++gunIndex) {
        if (!IsFinishUnlocked(gunIndex, mastery_[gunIndex].finish)) {
            mastery_[gunIndex].finish = FINISH_STANDARD;
        }
        if (!IsLaserUnlocked(gunIndex)) {
            mastery_[gunIndex].laserEnabled = false;
        }
    }
    if (!IsReticleUnlocked(reticleStyle_)) {
        reticleStyle_ = RETICLE_CLASSIC;
    }
}

}  // namespace sr
