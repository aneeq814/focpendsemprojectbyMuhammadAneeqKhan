// ============================================================================
// test_range.cpp — Automated Unit Tests for the Shooting Range Game Rules
// ============================================================================
//
// WHAT IS UNIT TESTING?
//   Unit testing means writing a small program that automatically checks the
//   rules of our main program ("units" like scoring math, reloading, timers,
//   leaderboards, and boss fights) WITHOUT needing a human to open the game
//   window and click around by hand.
//
//   Each test sets up a known situation, calls the game logic from
//   `range_model.hpp`, and uses CHECK(...) to verify the expected answer.
//   If every CHECK passes, this program prints 0 failures and exits with 0.
//   If any CHECK fails, it prints the exact line number and exits with 1.
//
// WHAT THIS TEST SUITE VERIFIES:
//    1. Ring scoring and point multipliers (bonus, headshot, weapon)
//    2. Headshot hitbox geometry and headshot impact scoring
//    3. Magazine capacity, firing, automatic reload, and refill
//    4. Session timer deadline rule (time hitting 0 ends the round)
//    5. Run history storage, descending sort, and rank titles
//    6. Recursive terms check and 2D rotation matrix math
//    7. Top-10 leaderboard ranking, deduplication, save/load, and clear
//    8. Save file and load file roundtrip for player settings and scores
//    9. Armored targets (2 body hits to shatter vs. 1 headshot to shatter)
//   10. No-shoot hostage targets (point penalty, floor at 0, streak reset)
//   11. Combo multiplier tiers, reload pause, combo decay, and shotgun streak
//   12. Active Reload mini-game (early-tap guard, sweet-spot buff, jam)
//   13. Gun Game mode (starts on P9, promotes every 4 kills, loops mastery)
//   14. Endless Survival mode (time bonus, wave upgrades, lives, game over)
//   15. Spawn safety regression checks and armored chip vs. Gun Game kill
//   16. Explosive Canister blast radius (clears hostiles, spares hostages)
//   17. Bullet-Time Chrono Orb (slows world clock, keeps reload at full speed)
//   18. Juggernaut Boss in Survival (Wave 3 spawn, headshot damage, rewards)
//   19. Night Ops +15% score bonus and save/load persistence
//   20. Weapon Mastery per-gun kills/headshots, unlocks, laser perk & save/load
// ============================================================================

#include "range_model.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

// `sr` stands for Shooting Range (the namespace defined in range_model.hpp).
// Bringing it into scope here lets us write `Session` instead of `sr::Session`.
using namespace sr;

namespace {

// ============================================================================
// Test Harness (Tracks How Many Checks Ran and How Many Failed)
// ============================================================================

int gTotalChecks = 0;
int gFailedChecks = 0;

// Evaluates one test condition. If it is false, prints the line number and
// the exact C++ expression that failed so we can find the bug immediately.
void VerifyCondition(bool condition, const char* expressionText, int lineNumber) {
    gTotalChecks = gTotalChecks + 1;
    if (!condition) {
        std::cerr << "FAIL line " << lineNumber << ": " << expressionText << "\n";
        gFailedChecks = gFailedChecks + 1;
    }
}

// Helper macro: `#condition` converts the code into a text string, and
// `__LINE__` automatically inserts the current line number in this file.
#define CHECK(condition) VerifyCondition((condition), #condition, __LINE__)

// ============================================================================
// Test 1: Ring Scoring & Point Calculation
// ============================================================================
// Verifies that hits closer to the center of a target earn higher ring scores
// (5 down to 1, and 0 outside the radius), and that CalculatePoints properly
// applies the 3x bonus multiplier, 2x headshot multiplier, and weapon scaling.
void TestRingScoringAndPoints() {
    const float targetRadius = 50.0f;

    // Exact center (distance 0) and inner bullseye edge (distance 10) score 5.
    CHECK(CalculateRingScore(0.0f, targetRadius) == 5);
    CHECK(CalculateRingScore(10.0f, targetRadius) == 5);

    // Just outside the bullseye ring drops to 4 points.
    CHECK(CalculateRingScore(10.01f, targetRadius) == 4);

    // Outer edge of the target scores 1 point; anything beyond misses (0).
    CHECK(CalculateRingScore(50.0f, targetRadius) == 1);
    CHECK(CalculateRingScore(50.01f, targetRadius) == 0);

    // Bonus target (3x) with 2.5x multiplier: 5 * 3 * 2.5 = 37.5 -> rounds to 38.
    CHECK(CalculatePoints(5, true, 2.5f) == 38);

    // Standard headshot (2x) with 1.0x multiplier: 5 * 2 * 1.0 = 10.
    CHECK(CalculatePoints(5, false, 1.0f, true) == 10);

    // Bonus headshot (3x * 2x) with 2.5x multiplier: 5 * 3 * 2 * 2.5 = 75.
    CHECK(CalculatePoints(5, true, 2.5f, true) == 75);
}

// ============================================================================
// Test 2: Headshot Zone Geometry & Impact Scoring
// ============================================================================
// Verifies that the oval headshot region sits above the torso center, rejects
// shots off to the side or on the chest, and awards 10 points (5 * 2x) when hit.
void TestHeadshotZoneAndImpact() {
    const Gun& sidearm = kGuns[0];  // P9 Sidearm (1.0x score multiplier)

    Session session;
    session.Start(DRILL_EVALUATION, sidearm, 7u);

    // Place one stationary standard target in the middle of the lane.
    Target& target = session.TargetsMut()[0];
    target = Target();
    target.active = true;
    target.isBonus = false;
    target.x = 640.0f;
    target.y = 360.0f;
    target.radius = 50.0f;
    target.maxLifetime = 4.5f;
    target.timeRemaining = 4.0f;

    // Compute a point right on the target's head dot above its torso center.
    float headRedDotY = target.y - 1.578f * target.radius;

    // The head dot must count as both a headshot and a valid target hit.
    CHECK(IsInsideHeadshotZone(target, target.x, headRedDotY));
    CHECK(IsInsideTargetHitbox(target, target.x, headRedDotY));

    // A point 25 pixels to the right of the head, or on the torso center,
    // must NOT count as a headshot.
    CHECK(!IsInsideHeadshotZone(target, target.x + 25.0f, headRedDotY));
    CHECK(!IsInsideHeadshotZone(target, target.x, target.y));

    // Record a direct impact on the head dot and check all headshot stats.
    bool didHit = session.RecordImpact(sidearm, target.x, headRedDotY);
    CHECK(didHit);
    CHECK(session.Hits() == 1);
    CHECK(session.Headshots() == 1);
    CHECK(session.TotalPoints() == 10);
    CHECK(session.ShotCount() == 1);
    if (session.ShotCount() >= 1) {
        CHECK(session.Shots()[0].isHeadshot);
    }
}

// ============================================================================
// Test 3: Magazine Capacity, Firing, and Automatic Reload
// ============================================================================
// Verifies that emptying a 6-round revolver triggers an automatic reload, and
// that advancing time by 2.0 seconds completes the reload and refills all 6.
void TestMagazineAndReload() {
    const Gun& revolver = kGuns[5];  // JF-40 Revolver (6-round capacity)

    Session session;
    session.Start(DRILL_EVALUATION, revolver, 42u);

    CHECK(session.TimeLeft() == 60.0f);
    CHECK(session.AmmoInMag() == 6);

    // Fire all 6 rounds one by one (clearing the fire cooldown between shots).
    for (int shotIndex = 0; shotIndex < 6; ++shotIndex) {
        session.SetFireCooldownForTest(0.0f);
        TriggerOutcome outcome = session.Trigger(revolver, 640.0f, 360.0f, true, true);
        CHECK(outcome.fired);
    }

    // After the 6th shot, the cylinder is empty and reloading starts automatically.
    CHECK(session.AmmoInMag() == 0);
    CHECK(session.IsReloading());

    // Advance the clock by 2.0 seconds so the reload finishes.
    session.Update(2.0f, revolver);
    CHECK(!session.IsReloading());
    CHECK(session.AmmoInMag() == 6);
}

// ============================================================================
// Test 4: Session Deadline-First Timer Rule
// ============================================================================
// Verifies that when the remaining round time drops to zero during Update(),
// the session immediately ends and clamps TimeLeft() cleanly to 0.0.
void TestSessionDeadlineRule() {
    const Gun& sidearm = kGuns[0];

    Session session;
    session.Start(DRILL_RAPID, sidearm, 99u);
    session.SetTimeLeftForTest(0.01f);

    // Stepping forward by 0.02 seconds crosses past the 0.01-second deadline.
    UpdateEvents events = session.Update(0.02f, sidearm);
    CHECK(events.sessionEnded);
    CHECK(session.IsFinished());
    CHECK(session.TimeLeft() == 0.0f);
}

// ============================================================================
// Test 5: Run History, Selection Sort, and Rank Thresholds
// ============================================================================
// Verifies that RunHistory tracks personal bests, sorts past scores from
// highest to lowest, and that DetermineRank returns the right rank titles
// for default, Rapid, and Precision pass thresholds.
void TestHistorySortingAndRanks() {
    RunHistory history;
    history.Append(500);
    history.Append(1200);
    history.Append(850);

    // 1200 is the highest score, and the most recent run (850) was not a new best.
    CHECK(history.Count() == 3);
    CHECK(history.PersonalBestScore() == 1200);
    CHECK(!history.IsNewBest());

    // Fetch scores sorted from highest to lowest.
    int sortedScores[kHistoryLength] = {};
    int sortedCount = history.GetSortedScoresDescending(sortedScores);
    CHECK(sortedCount == 3);
    CHECK(sortedScores[0] == 1200);
    CHECK(sortedScores[1] == 850);
    CHECK(sortedScores[2] == 500);

    // Check standard rank boundaries (Recruit < 200, Marksman >= 200,
    // Sharpshooter >= 400, Expert >= 600).
    CHECK(std::strcmp(DetermineRank(199), "Recruit") == 0);
    CHECK(std::strcmp(DetermineRank(200), "Marksman") == 0);
    CHECK(std::strcmp(DetermineRank(400), "Sharpshooter") == 0);
    CHECK(std::strcmp(DetermineRank(600), "Expert") == 0);

    // Check Expert rank scaling when a drill has a different pass score.
    CHECK(std::strcmp(DetermineRank(300, kRapidPassScore), "Expert") == 0);
    CHECK(std::strcmp(DetermineRank(480, kPrecisionPassScore), "Expert") == 0);
}

// ============================================================================
// Test 6: Recursion (AllTermsChecked) & 2x2 Matrix Rotation
// ============================================================================
// Verifies that the recursive safety-terms checker requires all 5 checkboxes,
// and that rotating the 2D vector (10, 0) by 90 degrees produces (0, 10).
void TestRecursionAndMatrixRotation() {
    bool allChecked[kTermCount] = {true, true, true, true, true};
    bool oneUnchecked[kTermCount] = {true, true, false, true, true};

    CHECK(AllTermsChecked(allChecked));
    CHECK(!AllTermsChecked(oneUnchecked));

    // Build a 90-degree 2D rotation matrix and multiply it by vector (10, 0).
    float rotation90[2][2] = {};
    BuildRotationMatrix2D(90.0f, rotation90);

    float rotatedX = 0.0f;
    float rotatedY = 0.0f;
    MultiplyMatrix2x2Vec(rotation90, 10.0f, 0.0f, rotatedX, rotatedY);

    // Allow a tiny floating-point tolerance (0.001) around (0.0, 10.0).
    CHECK(std::fabs(rotatedX) < 0.001f);
    CHECK(std::fabs(rotatedY - 10.0f) < 0.001f);
}

// ============================================================================
// Test 7: Leaderboard Top-10 Ranking, Deduplication, and File Roundtrip
// ============================================================================
// Verifies that the leaderboard rejects blank names and non-positive scores,
// keeps only the top 10 in descending order, deduplicates player names without
// case sensitivity, handles delimiter characters in names, saves/loads cleanly,
// and clears properly.
void TestLeaderboardRankingAndPersistence() {
    RunHistory leaderboard;

    // Invalid entries (blank name, zero score, negative score) must be rejected.
    CHECK(!leaderboard.RecordLeaderboardScore("   ", 500));
    CHECK(!leaderboard.RecordLeaderboardScore("ZeroScore", 0));
    CHECK(!leaderboard.RecordLeaderboardScore("NegScore", -50));

    // Insert 12 players with different scores.
    const char* playerNames[12] = {
        "Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot",
        "Golf", "Hotel", "India", "Juliet", "Kilo", "Lima"
    };
    const int playerScores[12] = {
        500, 1200, 850, 1450, 900, 1100,
        700, 1600, 950, 600, 1350, 400
    };

    for (int index = 0; index < 12; ++index) {
        leaderboard.RecordLeaderboardScore(playerNames[index], playerScores[index]);
    }

    // Only the top 10 remain in descending order; Lima (400) and Alpha (500) drop off.
    CHECK(leaderboard.LeaderboardCount() == kLeaderboardSize);
    CHECK(leaderboard.Leaderboard()[0].name == "Hotel");
    CHECK(leaderboard.Leaderboard()[0].score == 1600);
    CHECK(leaderboard.Leaderboard()[1].name == "Delta");
    CHECK(leaderboard.Leaderboard()[1].score == 1450);
    CHECK(leaderboard.Leaderboard()[2].name == "Kilo");
    CHECK(leaderboard.Leaderboard()[2].score == 1350);
    CHECK(leaderboard.Leaderboard()[9].name == "Juliet");
    CHECK(leaderboard.Leaderboard()[9].score == 600);

    // Case-insensitive duplicate check: a lower score for "hotel" is ignored.
    CHECK(!leaderboard.RecordLeaderboardScore("hotel", 1000));
    CHECK(leaderboard.Leaderboard()[0].score == 1600);

    // A higher score for "juliet" updates her entry and moves her to #1.
    CHECK(leaderboard.RecordLeaderboardScore("juliet", 1750));
    CHECK(leaderboard.Leaderboard()[0].name == "juliet");
    CHECK(leaderboard.Leaderboard()[0].score == 1750);
    CHECK(leaderboard.Leaderboard()[1].name == "Hotel");
    CHECK(leaderboard.Leaderboard()[1].score == 1600);

    // Names containing config delimiter characters ('|', '=', ',') must survive save/load.
    CHECK(leaderboard.RecordLeaderboardScore("Aneeq | A=1,2", 1800));
    CHECK(leaderboard.Leaderboard()[0].name == "Aneeq | A=1,2");
    CHECK(leaderboard.Leaderboard()[0].score == 1800);

    // Save to a temporary config file and reload into a fresh RunHistory object.
    const char* configPath = "test_leaderboard_roundtrip.cfg";
    CHECK(leaderboard.SaveToFile(configPath, "Aneeq", false, true));

    RunHistory loadedLeaderboard;
    std::string loadedPlayerName;
    bool loadedMuted = true;
    bool loadedSfx = false;
    CHECK(loadedLeaderboard.LoadFromFile(configPath, loadedPlayerName, loadedMuted, loadedSfx));
    CHECK(loadedLeaderboard.LeaderboardCount() == kLeaderboardSize);
    CHECK(loadedLeaderboard.Leaderboard()[0].name == "Aneeq | A=1,2");
    CHECK(loadedLeaderboard.Leaderboard()[0].score == 1800);
    CHECK(loadedLeaderboard.Leaderboard()[1].name == "juliet");
    CHECK(loadedLeaderboard.Leaderboard()[1].score == 1750);
    CHECK(loadedLeaderboard.Leaderboard()[2].name == "Hotel");
    CHECK(loadedLeaderboard.Leaderboard()[2].score == 1600);

    // Erasing the leaderboard clears every entry and stays empty after save/load.
    loadedLeaderboard.ClearLeaderboard();
    CHECK(loadedLeaderboard.LeaderboardCount() == 0);
    CHECK(loadedLeaderboard.SaveToFile(configPath, "Aneeq", false, true));

    RunHistory afterEraseLeaderboard;
    CHECK(afterEraseLeaderboard.LoadFromFile(configPath, loadedPlayerName, loadedMuted, loadedSfx));
    CHECK(afterEraseLeaderboard.LeaderboardCount() == 0);

    // Clean up the temporary test file from disk.
    std::remove(configPath);
}

// ============================================================================
// Test 8: Save / Load Persistence Roundtrip
// ============================================================================
// Verifies that saving a RunHistory (scores, personal best, player name, and
// audio toggles) to a file and loading it back restores every field accurately.
void TestSaveAndLoadRoundtrip() {
    RunHistory originalHistory;
    originalHistory.Append(500);
    originalHistory.Append(1200);
    originalHistory.Append(850);

    const char* configPath = "test_save_roundtrip.cfg";
    CHECK(originalHistory.SaveToFile(configPath, "Aneeq", true, false));

    RunHistory loadedHistory;
    std::string loadedName;
    bool loadedMuted = false;
    bool loadedSfx = true;

    CHECK(loadedHistory.LoadFromFile(configPath, loadedName, loadedMuted, loadedSfx));
    CHECK(loadedHistory.PersonalBestScore() == 1200);
    CHECK(loadedHistory.Count() == 3);
    CHECK(loadedName == "Aneeq");
    CHECK(loadedMuted == true);
    CHECK(loadedSfx == false);

    // Clean up the temporary test file from disk.
    std::remove(configPath);
}

// ============================================================================
// Test 9: Armored Targets (2-Hit Body Shatter vs. 1-Tap Headshot Shatter)
// ============================================================================
// Verifies that an armored target with 2 HP survives its first body hit (cracking
// armor to 1 HP), shatters on the second body hit with the 1.5x armored bonus,
// and shatters immediately on a single clean headshot.
void TestArmoredTargets() {
    const Gun& sidearm = kGuns[0];

    Session session;
    session.Start(DRILL_EVALUATION, sidearm, 123u);

    // Set up the first armored target with 2 armor HP.
    Target& bodyTarget = session.TargetsMut()[0];
    bodyTarget = Target();
    bodyTarget.active = true;
    bodyTarget.kind = TARGET_ARMORED;
    bodyTarget.armorHp = 2;
    bodyTarget.maxArmorHp = 2;
    bodyTarget.x = 640.0f;
    bodyTarget.y = 360.0f;
    bodyTarget.radius = 50.0f;
    bodyTarget.maxLifetime = 4.5f;
    bodyTarget.timeRemaining = 4.5f;

    // First body shot cracks the armor (2 -> 1 HP) without eliminating the target.
    CHECK(session.RecordImpact(sidearm, bodyTarget.x, bodyTarget.y));
    CHECK(bodyTarget.active);
    CHECK(!bodyTarget.isHit);
    CHECK(bodyTarget.armorHp == 1);
    CHECK(session.Hits() == 1);
    CHECK(session.ArmoredDefeated() == 0);
    CHECK(session.TotalPoints() > 0);
    CHECK(session.CurrentStreak() == 1);

    // Second body shot breaks the armor (1 -> 0 HP) and awards the 1.5x kill bonus.
    int pointsBeforeKill = session.TotalPoints();
    CHECK(session.RecordImpact(sidearm, bodyTarget.x, bodyTarget.y));
    CHECK(bodyTarget.isHit);
    CHECK(bodyTarget.armorHp == 0);
    CHECK(session.ArmoredDefeated() == 1);

    int expectedKillPoints = CalculatePoints(5, false, 1.0f * kArmoredKillMultiplier, false);
    CHECK(session.TotalPoints() - pointsBeforeKill == expectedKillPoints);

    // Set up a second fresh armored target to verify a 1-shot headshot shatter.
    Target& headshotTarget = session.TargetsMut()[1];
    headshotTarget = Target();
    headshotTarget.active = true;
    headshotTarget.kind = TARGET_ARMORED;
    headshotTarget.armorHp = 2;
    headshotTarget.maxArmorHp = 2;
    headshotTarget.x = 400.0f;
    headshotTarget.y = 360.0f;
    headshotTarget.radius = 50.0f;
    headshotTarget.maxLifetime = 4.5f;
    headshotTarget.timeRemaining = 4.5f;

    float headY = headshotTarget.y + headshotTarget.radius * kTargetHeadOffsetYRatio;
    CHECK(session.RecordImpact(sidearm, headshotTarget.x, headY));
    CHECK(headshotTarget.isHit);
    CHECK(headshotTarget.armorHp == 0);
    CHECK(session.Headshots() == 1);
    CHECK(session.ArmoredDefeated() == 2);
}

// ============================================================================
// Test 10: No-Shoot (Hostage) Targets
// ============================================================================
// Verifies that hitting a blue NO-SHOOT hostage target deducts points (clamped
// so total score never goes below 0), resets the combo streak to 0, increments
// HostageHits and Misses, and does not count as a positive hit.
void TestHostageTargetPenalty() {
    const Gun& sidearm = kGuns[0];

    Session session;
    session.Start(DRILL_EVALUATION, sidearm, 321u);

    // First hit a normal target to earn 5 points and start a 1-hit streak.
    Target& standardTarget = session.TargetsMut()[0];
    standardTarget = Target();
    standardTarget.active = true;
    standardTarget.x = 300.0f;
    standardTarget.y = 360.0f;
    standardTarget.radius = 50.0f;

    CHECK(session.RecordImpact(sidearm, standardTarget.x, standardTarget.y));
    CHECK(session.TotalPoints() == 5);
    CHECK(session.CurrentStreak() == 1);
    CHECK(session.Hits() == 1);

    // Now accidentally shoot a hostage target.
    Target& hostageTarget = session.TargetsMut()[1];
    hostageTarget = Target();
    hostageTarget.active = true;
    hostageTarget.kind = TARGET_HOSTAGE;
    hostageTarget.x = 640.0f;
    hostageTarget.y = 360.0f;
    hostageTarget.radius = 50.0f;

    CHECK(session.RecordImpact(sidearm, hostageTarget.x, hostageTarget.y));
    CHECK(hostageTarget.isHit);
    CHECK(session.TotalPoints() == 0);  // Clamped at 0, never negative
    CHECK(session.CurrentStreak() == 0);
    CHECK(session.HostageHits() == 1);
    CHECK(session.Hits() == 1);
    CHECK(session.Misses() == 1);
}

// ============================================================================
// Test 11: Combo Multiplier Tiers, Reload Pause, Decay & Shotgun Streak
// ============================================================================
// Verifies the combo multiplier step table, proves that reloading pauses combo
// decay so players aren't punished for reloading, checks that the combo resets
// once the window expires after reload, and verifies that the SG-12 shotgun
// keeps a streak alive as long as at least one pellet hits a target.
void TestComboMultiplierAndReloadPause() {
    const Gun& sidearm = kGuns[0];
    const Gun& shotgun = kGuns[3];  // SG-12 Shotgun (multiple pellets per shot)

    // Verify each combo multiplier tier boundary.
    CHECK(ComboMultiplierForStreak(0) == 1.0f);
    CHECK(ComboMultiplierForStreak(2) == 1.0f);
    CHECK(ComboMultiplierForStreak(3) == 1.25f);
    CHECK(ComboMultiplierForStreak(6) == 1.5f);
    CHECK(ComboMultiplierForStreak(10) == 2.0f);
    CHECK(ComboMultiplierForStreak(15) == 2.5f);

    // Hit 6 targets in a row to reach the 1.5x combo multiplier tier.
    Session comboSession;
    comboSession.Start(DRILL_EVALUATION, sidearm, 555u);
    for (int index = 0; index < 6; ++index) {
        Target& target = comboSession.TargetsMut()[index];
        target = Target();
        target.active = true;
        target.x = 200.0f + static_cast<float>(index) * 120.0f;
        target.y = 360.0f;
        target.radius = 50.0f;
        CHECK(comboSession.RecordImpact(sidearm, target.x, target.y));
    }
    CHECK(comboSession.CurrentStreak() == 6);
    CHECK(comboSession.ComboMultiplier() == 1.5f);

    // Fire one off-target shot, then restart cleanly to test reload pause.
    comboSession.SetFireCooldownForTest(0.0f);
    comboSession.Trigger(sidearm, 100.0f, 120.0f, true, true);

    comboSession.Start(DRILL_EVALUATION, sidearm, 556u);
    for (int index = 0; index < 3; ++index) {
        Target& target = comboSession.TargetsMut()[index];
        target = Target();
        target.active = true;
        target.x = 250.0f + static_cast<float>(index) * 150.0f;
        target.y = 360.0f;
        target.radius = 50.0f;
        comboSession.SetFireCooldownForTest(0.0f);
        comboSession.Trigger(sidearm, target.x, target.y, true, true);
    }

    // Guarantee we have at least 1 hit in the streak before testing reload pause.
    if (comboSession.CurrentStreak() == 0) {
        Target& fallbackTarget = comboSession.TargetsMut()[10];
        fallbackTarget = Target();
        fallbackTarget.active = true;
        fallbackTarget.x = 640.0f;
        fallbackTarget.y = 360.0f;
        fallbackTarget.radius = 50.0f;
        comboSession.RecordImpact(sidearm, fallbackTarget.x, fallbackTarget.y);
    }

    int streakBeforeReload = comboSession.CurrentStreak();
    CHECK(streakBeforeReload > 0);
    CHECK(comboSession.StartReload(sidearm));

    // Mid-reload: combo streak must stay frozen instead of expiring.
    comboSession.Update(0.5f, sidearm);
    CHECK(comboSession.CurrentStreak() == streakBeforeReload);

    // Finish the reload, then let the combo window expire completely.
    comboSession.Update(1.0f, sidearm);
    CHECK(!comboSession.IsReloading());
    comboSession.Update(kComboWindowSeconds + 0.2f, sidearm);
    CHECK(comboSession.CurrentStreak() == 0);

    // Shotgun test: landing at least 1 pellet on a target preserves/starts a streak
    // even if other spread pellets miss.
    Session shotgunSession;
    shotgunSession.Start(DRILL_EVALUATION, shotgun, 777u);
    Target& bigTarget = shotgunSession.TargetsMut()[0];
    bigTarget = Target();
    bigTarget.active = true;
    bigTarget.x = 640.0f;
    bigTarget.y = 360.0f;
    bigTarget.radius = 120.0f;

    TriggerOutcome shotgunOutcome = shotgunSession.Trigger(shotgun, 640.0f, 360.0f, true, true);
    CHECK(shotgunOutcome.fired);
    CHECK(shotgunOutcome.hitsInShot >= 1);
    CHECK(shotgunSession.CurrentStreak() >= 1);
}

// ============================================================================
// Test 12: Active Reload Mini-Game (Guard, Sweet-Spot Buff, and Jam Penalty)
// ============================================================================
// Verifies all three outcomes of pressing Reload (R) mid-reload:
//   1. Too early (< 12% progress): safely ignored so double-taps don't jam.
//   2. Inside sweet spot (48%..68%): instant refill + Steady Hands spread buff.
//   3. Outside sweet spot after guard: weapon jams and takes longer to reload.
void TestActiveReloadMechanics() {
    const Gun& sidearm = kGuns[0];  // Reload time = 1.15 seconds

    Session session;
    session.Start(DRILL_EVALUATION, sidearm, 888u);

    // Spend 1 round so the magazine is no longer full, then start reloading.
    session.SetFireCooldownForTest(0.0f);
    session.Trigger(sidearm, 640.0f, 360.0f, true, true);
    CHECK(session.StartReload(sidearm));

    // Early tap (< kActiveReloadGuard) must be safely ignored.
    session.Update(0.05f, sidearm);
    CHECK(session.TryActiveReload(sidearm) == ACTIVE_RELOAD_IGNORED);
    CHECK(session.IsReloading());
    CHECK(session.ReloadState() == RELOAD_READY);

    // Advance into the gold sweet spot [0.48, 0.68]: 0.05 + 0.61 = 0.66s (~57%).
    session.Update(0.61f, sidearm);
    float normalSpreadPx = session.CurrentSpreadPx(sidearm);
    CHECK(session.TryActiveReload(sidearm) == ACTIVE_RELOAD_PERFECT);
    CHECK(!session.IsReloading());
    CHECK(session.AmmoInMag() == sidearm.ammoCapacity);
    CHECK(session.HasActiveReloadBuff());
    CHECK(session.PerfectReloads() == 1);
    CHECK(session.CurrentSpreadPx(sidearm) < normalSpreadPx);

    // Jam test: fire 1 round, start reload, and press R too early (~26% progress).
    session.SetFireCooldownForTest(0.0f);
    session.Trigger(sidearm, 640.0f, 360.0f, true, true);
    CHECK(session.StartReload(sidearm));

    session.Update(0.30f, sidearm);
    CHECK(session.TryActiveReload(sidearm) == ACTIVE_RELOAD_JAMMED);
    CHECK(session.IsReloading());
    CHECK(session.ReloadState() == RELOAD_JAMMED);

    // Pressing R a second time while already jammed is ignored.
    CHECK(session.TryActiveReload(sidearm) == ACTIVE_RELOAD_IGNORED);

    // A jammed reload must take longer than the normal 1.15s duration.
    // After 0.30 + 0.95 = 1.25s total, it must still be clearing the jam.
    session.Update(0.95f, sidearm);
    CHECK(session.IsReloading());

    // After another 0.60s, the jammed reload finishes and refills the magazine.
    session.Update(0.60f, sidearm);
    CHECK(!session.IsReloading());
    CHECK(session.AmmoInMag() == sidearm.ammoCapacity);
}

// ============================================================================
// Test 13: Gun Game Escalation & Arsenal Mastery Loop
// ============================================================================
// Verifies that Gun Game always starts on weapon 0 (P9 Sidearm), upgrades to
// the next weapon every 4 eliminations, and loops back to weapon 0 with a
// Mastery point after cycling through all 6 weapons.
void TestGunGameEscalation() {
    const Gun& revolver = kGuns[5];

    Session session;
    // Even though the Revolver is passed in, Gun Game must start on P9 (index 0).
    session.Start(DRILL_GUN_GAME, revolver, 901u);
    CHECK(session.IsGunGame());
    CHECK(session.GunGameGunIndex() == 0);
    CHECK(session.AmmoInMag() == kGuns[0].ammoCapacity);

    // Score 4 kills to promote from weapon 0 (P9) to weapon 1 (SMG-9).
    for (int killIndex = 0; killIndex < kGunGameKillsPerTier; ++killIndex) {
        Target& target = session.TargetsMut()[killIndex];
        target = Target();
        target.active = true;
        target.x = 300.0f + static_cast<float>(killIndex) * 140.0f;
        target.y = 360.0f;
        target.radius = 50.0f;

        const Gun& currentGun = kGuns[session.GunGameGunIndex()];
        CHECK(session.RecordImpact(currentGun, target.x, target.y));
    }

    CHECK(session.GunGameGunIndex() == 1);
    CHECK(session.AmmoInMag() == kGuns[1].ammoCapacity);
    CHECK(session.GunGameKillsInTier() == 0);

    // Score 20 more kills (4 kills x 5 remaining weapons) to complete a full
    // Arsenal Mastery loop back to weapon 0.
    int remainingKillsForMastery = kGunGameKillsPerTier * 5;
    for (int killIndex = 0; killIndex < remainingKillsForMastery; ++killIndex) {
        int slotIndex = killIndex % kMaxTargets;
        Target& target = session.TargetsMut()[slotIndex];
        target = Target();
        target.active = true;
        target.x = 640.0f;
        target.y = 360.0f;
        target.radius = 50.0f;

        const Gun& currentGun = kGuns[session.GunGameGunIndex()];
        CHECK(session.RecordImpact(currentGun, target.x, target.y));
    }

    CHECK(session.GunGameMasteries() == 1);
    CHECK(session.GunGameGunIndex() == 0);
}

// ============================================================================
// Test 14: Endless Survival Mode (Time Bonus, Waves, Lives, and Game Over)
// ============================================================================
// Verifies Survival mode rules:
//   - Standard kills add +1.2 seconds to the clock.
//   - Letting a hostage expire untouched does NOT cost a life.
//   - Letting a hostile target expire untouched DOES cost 1 life.
//   - Every 8 kills advances the wave, and Wave 3 restores 1 lost life.
//   - Losing all 3 lives ends the session immediately.
void TestEndlessSurvivalMode() {
    const Gun& sidearm = kGuns[0];

    Session session;
    session.Start(DRILL_SURVIVAL, sidearm, 902u);

    CHECK(session.IsSurvival());
    CHECK(session.SurvivalLives() == kSurvivalStartLives);
    CHECK(session.SurvivalWave() == 1);

    session.SetTimeLeftForTest(15.0f);

    // Kill #1: standard hostile adds +1.2 seconds (15.0 -> 16.2).
    Target& firstHostile = session.TargetsMut()[0];
    firstHostile = Target();
    firstHostile.active = true;
    firstHostile.x = 640.0f;
    firstHostile.y = 360.0f;
    firstHostile.radius = 50.0f;
    CHECK(session.RecordImpact(sidearm, firstHostile.x, firstHostile.y));
    CHECK(std::fabs(session.TimeLeft() - 16.2f) < 0.01f);

    // A hostage expiring untouched must NOT take away a life.
    Target& expiringHostage = session.TargetsMut()[1];
    expiringHostage = Target();
    expiringHostage.active = true;
    expiringHostage.kind = TARGET_HOSTAGE;
    expiringHostage.x = 300.0f;
    expiringHostage.y = 360.0f;
    expiringHostage.radius = 50.0f;
    expiringHostage.maxLifetime = 3.0f;
    expiringHostage.timeRemaining = 0.05f;

    UpdateEvents hostageEvents = session.Update(0.10f, sidearm);
    CHECK(hostageEvents.survivalLivesLost == 0);
    CHECK(session.SurvivalLives() == 3);

    // A hostile target expiring untouched MUST cost 1 life (3 -> 2).
    Target& escapingHostile = session.TargetsMut()[2];
    escapingHostile = Target();
    escapingHostile.active = true;
    escapingHostile.kind = TARGET_STANDARD;
    escapingHostile.x = 400.0f;
    escapingHostile.y = 360.0f;
    escapingHostile.radius = 50.0f;
    escapingHostile.maxLifetime = 3.0f;
    escapingHostile.timeRemaining = 0.05f;

    UpdateEvents hostileEvents = session.Update(0.10f, sidearm);
    CHECK(hostileEvents.survivalLivesLost == 1);
    CHECK(session.SurvivalLives() == 2);

    // 7 more kills (total 8 kills) advances from Wave 1 to Wave 2.
    for (int index = 0; index < 7; ++index) {
        Target& waveTarget = session.TargetsMut()[10 + index];
        waveTarget = Target();
        waveTarget.active = true;
        waveTarget.x = 640.0f;
        waveTarget.y = 360.0f;
        waveTarget.radius = 50.0f;
        CHECK(session.RecordImpact(sidearm, waveTarget.x, waveTarget.y));
    }
    CHECK(session.SurvivalWave() == 2);

    // 8 more kills advances to Wave 3 and restores 1 lost life (2 -> 3).
    for (int index = 0; index < 8; ++index) {
        Target& waveTarget = session.TargetsMut()[10 + index];
        waveTarget = Target();
        waveTarget.active = true;
        waveTarget.x = 640.0f;
        waveTarget.y = 360.0f;
        waveTarget.radius = 50.0f;
        CHECK(session.RecordImpact(sidearm, waveTarget.x, waveTarget.y));
    }
    CHECK(session.SurvivalWave() == 3);
    CHECK(session.SurvivalLives() == 3);

    // Shooting 3 hostages loses all 3 lives and ends the Survival run immediately.
    for (int lifeIndex = 0; lifeIndex < 3; ++lifeIndex) {
        Target& penaltyHostage = session.TargetsMut()[20 + lifeIndex];
        penaltyHostage = Target();
        penaltyHostage.active = true;
        penaltyHostage.kind = TARGET_HOSTAGE;
        penaltyHostage.x = 640.0f;
        penaltyHostage.y = 360.0f;
        penaltyHostage.radius = 50.0f;
        session.RecordImpact(sidearm, penaltyHostage.x, penaltyHostage.y);
    }
    CHECK(session.SurvivalLives() == 0);
    CHECK(session.IsFinished());
}

// ============================================================================
// Test 15: Spawn Safety & Armored Chip Regression Checks
// ============================================================================
// Verifies important bug-prevention rules:
//   - Spawned targets stay below the top HUD bar.
//   - Hostages never spawn directly under the player's crosshair and at most 2
//     hostages exist on screen at once.
//   - All special target types (Armored, Hostage, Bonus) actually appear.
//   - Cracking armor in Gun Game does NOT count as a kill; shattering it DOES.
void TestSpawnSafetyAndArmorRegression() {
    const Gun& sidearm = kGuns[0];

    Session spawnSession;
    spawnSession.Start(DRILL_EVALUATION, sidearm, 1337u);

    const float cursorX = 640.0f;
    const float cursorY = 360.0f;
    spawnSession.SetAimPosition(cursorX, cursorY);

    int totalArmoredSeen = 0;
    int totalHostagesSeen = 0;
    int totalBonusSeen = 0;

    for (int step = 0; step < 80; ++step) {
        spawnSession.SpawnTarget();

        int activeHostageCount = 0;
        for (int slotIndex = 0; slotIndex < kMaxTargets; ++slotIndex) {
            const Target& target = spawnSession.Targets()[slotIndex];
            if (!target.active) {
                continue;
            }

            // Target head/top label must stay below the top HUD bar boundary.
            CHECK(target.y - target.radius * 1.55f >= kLaneTop);

            if (target.IsHostage()) {
                activeHostageCount = activeHostageCount + 1;
                totalHostagesSeen = totalHostagesSeen + 1;

                // Hostages must keep a safe distance away from the player's cursor.
                float distanceToCursor = std::hypot(target.x - cursorX, target.y - cursorY);
                CHECK(distanceToCursor >= target.radius + 71.0f);
            } else if (target.IsArmored()) {
                totalArmoredSeen = totalArmoredSeen + 1;
                CHECK(target.armorHp == 2);
                CHECK(target.maxArmorHp == 2);
            } else if (target.IsBonusTarget()) {
                totalBonusSeen = totalBonusSeen + 1;
            }
        }

        // Never allow more than 2 hostages on the range at the same time.
        CHECK(activeHostageCount <= 2);

        // Clear the lane every 4 steps so fresh random targets keep spawning.
        if (step % 4 == 3) {
            for (int slotIndex = 0; slotIndex < kMaxTargets; ++slotIndex) {
                spawnSession.TargetsMut()[slotIndex].active = false;
            }
        }
    }

    // Over 80 spawns, we should have seen at least one of each special type.
    CHECK(totalArmoredSeen > 0);
    CHECK(totalHostagesSeen > 0);
    CHECK(totalBonusSeen > 0);

    // Regression check: chipping armor must NOT increment Gun Game kills,
    // while the finishing shot that shatters armor MUST increment by 1.
    Session gunGameSession;
    gunGameSession.Start(DRILL_GUN_GAME, sidearm, 2026u);

    Target& armoredTarget = gunGameSession.TargetsMut()[0];
    armoredTarget = Target();
    armoredTarget.active = true;
    armoredTarget.kind = TARGET_ARMORED;
    armoredTarget.armorHp = 2;
    armoredTarget.maxArmorHp = 2;
    armoredTarget.x = 640.0f;
    armoredTarget.y = 360.0f;
    armoredTarget.radius = 50.0f;

    CHECK(gunGameSession.RecordImpact(sidearm, armoredTarget.x, armoredTarget.y));
    CHECK(gunGameSession.GunGameKillsInTier() == 0);  // Armor chip only

    CHECK(gunGameSession.RecordImpact(sidearm, armoredTarget.x, armoredTarget.y));
    CHECK(gunGameSession.GunGameKillsInTier() == 1);  // Armor shattered -> 1 kill
}

// ============================================================================
// Test 16: Explosive Canister Blast Radius & Safe Utility Expiry
// ============================================================================
// Verifies that detonating a TNT canister destroys nearby standard and armored
// targets, spares nearby hostages and Chrono orbs, leaves far-away targets
// untouched, keeps accuracy within (0%, 100%], and does not cost Survival lives
// if utility targets expire untouched.
void TestExplosiveCanisterBlast() {
    const Gun& sidearm = kGuns[0];

    Session session;
    session.Start(DRILL_SURVIVAL, sidearm, 3001u);

    // Slot 0: TNT explosive canister in the center of the lane.
    Target& canister = session.TargetsMut()[0];
    canister = Target();
    canister.active = true;
    canister.kind = TARGET_EXPLOSIVE;
    canister.x = 640.0f;
    canister.y = 360.0f;
    canister.radius = 34.0f;
    canister.maxLifetime = 4.2f;
    canister.timeRemaining = 4.2f;

    // Utility targets (like canisters) must NOT have phantom headshot zones.
    float phantomHeadY = canister.y + canister.radius * kTargetHeadOffsetYRatio;
    CHECK(!IsInsideHeadshotZone(canister, canister.x, phantomHeadY));

    // Slot 1: Nearby standard hostile (120px away -> inside blast radius).
    Target& nearbyStandard = session.TargetsMut()[1];
    nearbyStandard = Target();
    nearbyStandard.active = true;
    nearbyStandard.kind = TARGET_STANDARD;
    nearbyStandard.x = 760.0f;
    nearbyStandard.y = 360.0f;
    nearbyStandard.radius = 46.0f;

    // Slot 2: Nearby armored hostile (120px away -> inside blast radius).
    Target& nearbyArmored = session.TargetsMut()[2];
    nearbyArmored = Target();
    nearbyArmored.active = true;
    nearbyArmored.kind = TARGET_ARMORED;
    nearbyArmored.armorHp = 2;
    nearbyArmored.maxArmorHp = 2;
    nearbyArmored.x = 520.0f;
    nearbyArmored.y = 360.0f;
    nearbyArmored.radius = 48.0f;

    // Slot 3: Nearby hostage (100px away -> MUST be spared by explosion).
    Target& nearbyHostage = session.TargetsMut()[3];
    nearbyHostage = Target();
    nearbyHostage.active = true;
    nearbyHostage.kind = TARGET_HOSTAGE;
    nearbyHostage.x = 640.0f;
    nearbyHostage.y = 260.0f;
    nearbyHostage.radius = 46.0f;

    // Slot 4: Nearby Chrono orb (100px away -> MUST be spared by explosion).
    Target& nearbyChrono = session.TargetsMut()[4];
    nearbyChrono = Target();
    nearbyChrono.active = true;
    nearbyChrono.kind = TARGET_CHRONO;
    nearbyChrono.x = 640.0f;
    nearbyChrono.y = 460.0f;
    nearbyChrono.radius = 32.0f;

    // Slot 5: Far standard hostile (560px away -> outside blast radius).
    Target& farStandard = session.TargetsMut()[5];
    farStandard = Target();
    farStandard.active = true;
    farStandard.kind = TARGET_STANDARD;
    farStandard.x = 1200.0f;
    farStandard.y = 360.0f;
    farStandard.radius = 46.0f;

    // Save copies of the initial target setup in case random spread misses center.
    Target savedCanister = canister;
    Target savedNearbyStandard = nearbyStandard;
    Target savedNearbyArmored = nearbyArmored;
    Target savedNearbyHostage = nearbyHostage;
    Target savedNearbyChrono = nearbyChrono;
    Target savedFarStandard = farStandard;

    session.SetFireCooldownForTest(0.0f);
    TriggerOutcome blastOutcome = session.Trigger(sidearm, savedCanister.x, savedCanister.y, true, true);

    // If bullet spread missed the canister, reset and trigger a direct impact.
    if (!blastOutcome.hitExplosive) {
        session.Start(DRILL_SURVIVAL, sidearm, 3001u);
        session.TargetsMut()[0] = savedCanister;
        session.TargetsMut()[1] = savedNearbyStandard;
        session.TargetsMut()[2] = savedNearbyArmored;
        session.TargetsMut()[3] = savedNearbyHostage;
        session.TargetsMut()[4] = savedNearbyChrono;
        session.TargetsMut()[5] = savedFarStandard;
        CHECK(session.RecordImpact(sidearm, savedCanister.x, savedCanister.y));
    }

    // Verify which targets were eliminated and which were spared.
    CHECK(session.Targets()[0].isHit);      // Canister detonated
    CHECK(session.Targets()[1].isHit);      // Nearby standard eliminated
    CHECK(session.Targets()[2].isHit);      // Nearby armored eliminated
    CHECK(!session.Targets()[3].isHit);     // Hostage SPARED
    CHECK(!session.Targets()[4].isHit);     // Chrono orb SPARED
    CHECK(!session.Targets()[5].isHit);     // Far standard untouched
    CHECK(session.HostageHits() == 0);
    CHECK(session.SurvivalLives() == kSurvivalStartLives);
    CHECK(session.ExplosiveKillsTotal() == 2);
    CHECK(session.Hits() <= session.ShotsFired());
    CHECK(session.Accuracy() <= 100.0f);
    CHECK(session.Accuracy() > 0.0f);

    // Letting utility targets (Explosive or Chrono) expire untouched must NOT cost lives.
    Target& expiringCanister = session.TargetsMut()[10];
    expiringCanister = Target();
    expiringCanister.active = true;
    expiringCanister.kind = TARGET_EXPLOSIVE;
    expiringCanister.x = 300.0f;
    expiringCanister.y = 360.0f;
    expiringCanister.radius = 34.0f;
    expiringCanister.maxLifetime = 4.2f;
    expiringCanister.timeRemaining = 0.05f;

    Target& expiringChrono = session.TargetsMut()[11];
    expiringChrono = Target();
    expiringChrono.active = true;
    expiringChrono.kind = TARGET_CHRONO;
    expiringChrono.x = 420.0f;
    expiringChrono.y = 360.0f;
    expiringChrono.radius = 32.0f;
    expiringChrono.maxLifetime = 4.2f;
    expiringChrono.timeRemaining = 0.05f;

    UpdateEvents expiryEvents = session.Update(0.10f, sidearm);
    CHECK(expiryEvents.survivalLivesLost == 0);
    CHECK(session.SurvivalLives() == kSurvivalStartLives);
}

// ============================================================================
// Test 17: Bullet-Time Chrono Orb (Slow World Clock, Full-Speed Reload)
// ============================================================================
// Verifies that shooting a Chrono orb activates Bullet Time: the round clock
// ticks down at 35% speed (kBulletTimeScale), while the player's weapon reload
// still runs at 100% real-time speed, and Bullet Time ends after 3.5 seconds.
void TestBulletTimeChronoOrb() {
    const Gun& sidearm = kGuns[0];  // Reload time = 1.15 seconds

    Session session;
    session.Start(DRILL_EVALUATION, sidearm, 3002u);

    Target& chronoOrb = session.TargetsMut()[0];
    chronoOrb = Target();
    chronoOrb.active = true;
    chronoOrb.kind = TARGET_CHRONO;
    chronoOrb.x = 640.0f;
    chronoOrb.y = 360.0f;
    chronoOrb.radius = 32.0f;
    chronoOrb.maxLifetime = 4.2f;
    chronoOrb.timeRemaining = 4.2f;

    // Utility targets must not have headshot zones.
    float phantomHeadY = chronoOrb.y + chronoOrb.radius * kTargetHeadOffsetYRatio;
    CHECK(!IsInsideHeadshotZone(chronoOrb, chronoOrb.x, phantomHeadY));

    // Shooting the Chrono orb activates Bullet Time at 100% remaining duration.
    CHECK(session.RecordImpact(sidearm, chronoOrb.x, chronoOrb.y));
    CHECK(session.IsBulletTimeActive());
    CHECK(std::fabs(session.BulletTimeRatio() - 1.0f) < 0.01f);

    // Fire 1 bullet and start reloading during Bullet Time.
    session.SetFireCooldownForTest(0.0f);
    session.Trigger(sidearm, 100.0f, 120.0f, true, true);
    CHECK(session.StartReload(sidearm));

    // Advance 1.20 real seconds.
    float timeBeforeUpdate = session.TimeLeft();
    session.Update(1.20f, sidearm);

    // World clock should only drop by 1.20 * 0.35 = 0.42 seconds.
    float actualClockDrop = timeBeforeUpdate - session.TimeLeft();
    float expectedClockDrop = 1.20f * kBulletTimeScale;
    CHECK(std::fabs(actualClockDrop - expectedClockDrop) < 0.02f);

    // Reload (1.15s) must already be finished at full real-time speed!
    CHECK(!session.IsReloading());
    CHECK(session.AmmoInMag() == sidearm.ammoCapacity);
    CHECK(session.IsBulletTimeActive());

    // After another 2.50 real seconds (3.70s total > 3.5s), Bullet Time ends.
    session.Update(2.50f, sidearm);
    CHECK(!session.IsBulletTimeActive());
}

// ============================================================================
// Test 18: Juggernaut Boss in Survival (Wave 3 Spawn, Headshots, Rewards)
// ============================================================================
// Verifies that reaching Wave 3 (16 kills) spawns the 5-HP Juggernaut Boss,
// each headshot deals 3 damage (5 -> 2 -> 0 HP), and defeating the Boss
// restores +1 lost life and awards a +5.0 second time bonus.
void TestJuggernautBossInSurvival() {
    const Gun& sidearm = kGuns[0];

    Session session;
    session.Start(DRILL_SURVIVAL, sidearm, 3003u);

    // Score 16 kills (2 waves x 8 kills) to reach Wave 3.
    int killsToReachWave3 = kSurvivalKillsPerWave * 2;
    for (int killIndex = 0; killIndex < killsToReachWave3; ++killIndex) {
        int slotIndex = killIndex % 10;
        Target& target = session.TargetsMut()[slotIndex];
        target = Target();
        target.active = true;
        target.kind = TARGET_STANDARD;
        target.x = 640.0f;
        target.y = 360.0f;
        target.radius = 50.0f;
        CHECK(session.RecordImpact(sidearm, target.x, target.y));
    }

    CHECK(session.SurvivalWave() == 3);

    // Verify the Juggernaut Boss spawned with 5 / 5 armor HP.
    const Target* boss = session.ActiveBoss();
    CHECK(boss != nullptr);
    if (boss != nullptr) {
        CHECK(boss->armorHp == 5);
        CHECK(boss->maxArmorHp == 5);
    }

    // Let one standard hostile escape to drop lives from 3 -> 2 so we can
    // confirm that defeating the Boss restores 1 life.
    Target& escapingHostile = session.TargetsMut()[25];
    escapingHostile = Target();
    escapingHostile.active = true;
    escapingHostile.kind = TARGET_STANDARD;
    escapingHostile.x = 200.0f;
    escapingHostile.y = 360.0f;
    escapingHostile.radius = 45.0f;
    escapingHostile.maxLifetime = 3.0f;
    escapingHostile.timeRemaining = 0.05f;

    session.Update(0.10f, sidearm);
    CHECK(session.SurvivalLives() == 2);

    // Set timer to 15.0s so we can verify the +5.0s reward brings it to 20.0s.
    session.SetTimeLeftForTest(15.0f);

    // 1st Headshot deals 3 damage (5 -> 2 HP).
    boss = session.ActiveBoss();
    CHECK(boss != nullptr);
    if (boss != nullptr) {
        float bossHeadY = boss->y + boss->radius * kTargetHeadOffsetYRatio;
        CHECK(session.RecordImpact(sidearm, boss->x, bossHeadY));
    }

    boss = session.ActiveBoss();
    CHECK(boss != nullptr);
    if (boss != nullptr) {
        CHECK(boss->armorHp == 2);
    }

    // 2nd Headshot deals 3 damage (2 -> 0 HP) and defeats the Boss!
    if (boss != nullptr) {
        float bossHeadY = boss->y + boss->radius * kTargetHeadOffsetYRatio;
        CHECK(session.RecordImpact(sidearm, boss->x, bossHeadY));
    }

    CHECK(session.ActiveBoss() == nullptr);
    CHECK(session.BossesDefeated() == 1);
    CHECK(session.SurvivalLives() == 3);                // +1 life restored
    CHECK(std::fabs(session.TimeLeft() - 20.0f) < 0.05f);  // +5.0s time bonus
}

// ============================================================================
// Test 19: Night Ops +15% Score Bonus & Save/Load Persistence
// ============================================================================
// Verifies that enabling Night Ops applies the +15% score multiplier on hits,
// and that both Infinite Ammo and Night Ops flags persist cleanly across
// SaveToFile() and LoadFromFile().
void TestNightOpsBonusAndPersistence() {
    const Gun& sidearm = kGuns[0];

    Session session;
    session.SetNightOps(true);
    session.Start(DRILL_EVALUATION, sidearm, 3004u);
    CHECK(session.NightOps());

    Target& target = session.TargetsMut()[0];
    target = Target();
    target.active = true;
    target.x = 640.0f;
    target.y = 360.0f;
    target.radius = 50.0f;

    // Headshot base 10 * 1.15 Night Ops multiplier = 11.5 -> rounds to 12 pts.
    float headY = target.y + target.radius * kTargetHeadOffsetYRatio;
    CHECK(session.RecordImpact(sidearm, target.x, headY));

    int expectedPoints = CalculatePoints(5, false, kNightOpsScoreMultiplier, true);
    CHECK(session.TotalPoints() == expectedPoints);

    // Save Night Ops and Infinite Ammo toggles to a temporary file and reload.
    RunHistory savedHistory;
    const char* configPath = "test_nightops_roundtrip.cfg";
    CHECK(savedHistory.SaveToFile(configPath, "Aneeq", false, true, 0.9f, 0.5f, 0.8f, true, true));

    RunHistory loadedHistory;
    std::string loadedName;
    bool loadedMuted = true;
    bool loadedSfx = false;
    bool loadedInfiniteAmmo = false;
    bool loadedNightOps = false;

    bool didLoad = loadedHistory.LoadFromFile(
        configPath,
        loadedName,
        loadedMuted,
        loadedSfx,
        nullptr,
        nullptr,
        nullptr,
        &loadedInfiniteAmmo,
        &loadedNightOps
    );
    CHECK(didLoad);
    CHECK(loadedInfiniteAmmo == true);
    CHECK(loadedNightOps == true);

    // Clean up the temporary test file from disk.
    std::remove(configPath);
}

// ============================================================================
// Test 20: Weapon Mastery, Per-Gun Tracking, Unlocks, Laser Spread & Save/Load
// ============================================================================
void TestWeaponMasteryAndUnlocks() {
    // Part A: Session tracks kills & headshots per gun accurately (even across switches)
    {
        Session sess;
        sess.Start(DRILL_FREE_PRACTICE, kGuns[0], 4001u);

        // 1 body kill + 1 headshot kill with P9 (gun 0)
        Target& t0 = sess.TargetsMut()[0];
        t0 = Target(); t0.active = true; t0.x = 640.0f; t0.y = 360.0f; t0.radius = 50.0f;
        CHECK(sess.RecordImpact(kGuns[0], t0.x, t0.y));

        Target& t1 = sess.TargetsMut()[1];
        t1 = Target(); t1.active = true; t1.x = 640.0f; t1.y = 360.0f; t1.radius = 50.0f;
        CHECK(sess.RecordImpact(kGuns[0], t1.x, t1.y + t1.radius * kTargetHeadOffsetYRatio));

        // Hostage hit must NOT count as a weapon kill
        Target& hos = sess.TargetsMut()[2];
        hos = Target(); hos.active = true; hos.kind = TARGET_HOSTAGE;
        hos.x = 300.0f; hos.y = 360.0f; hos.radius = 50.0f;
        CHECK(sess.RecordImpact(kGuns[0], hos.x, hos.y));

        // Switch to JF-40 Revolver (gun 5): armor chip must NOT count as kill, break DOES
        sess.SwitchWeapon(kGuns[5]);
        Target& arm = sess.TargetsMut()[3];
        arm = Target(); arm.active = true; arm.kind = TARGET_ARMORED; arm.armorHp = arm.maxArmorHp = 2;
        arm.x = 500.0f; arm.y = 360.0f; arm.radius = 50.0f;
        CHECK(sess.RecordImpact(kGuns[5], arm.x, arm.y));
        CHECK(sess.GunKills(5) == 0);
        CHECK(sess.RecordImpact(kGuns[5], arm.x, arm.y));
        CHECK(sess.GunKills(5) == 1);

        CHECK(sess.GunKills(0) == 2);
        CHECK(sess.GunHeadshots(0) == 1);
        CHECK(sess.GunKills(1) == 0);
    }

    // Part B: Laser sight spread perk (-12% hip-fire spread)
    {
        Session noLaser;
        noLaser.Start(DRILL_EVALUATION, kGuns[1], 4002u);
        float baseSpread = noLaser.CurrentSpreadPx(kGuns[1]);

        Session withLaser;
        withLaser.SetLaserSightActive(true);
        withLaser.Start(DRILL_EVALUATION, kGuns[1], 4002u);
        CHECK(withLaser.LaserSightActive());
        float laserSpread = withLaser.CurrentSpreadPx(kGuns[1]);
        CHECK(std::fabs(laserSpread - baseSpread * kLaserSpreadScale) < 0.01f);
    }

    // Part C: RunHistory unlock thresholds, locked guards, cycling, and save/load roundtrip
    {
        RunHistory hist;
        CHECK(hist.MasteryTier(0) == 0);
        CHECK(!hist.IsFinishUnlocked(0, FINISH_CARBON));
        CHECK(!hist.IsFinishUnlocked(0, FINISH_GOLD));
        CHECK(!hist.IsLaserUnlocked(0));
        CHECK(!hist.IsReticleUnlocked(RETICLE_DOT));

        // Locked cosmetics must reject equip attempts cleanly
        CHECK(!hist.SetGunFinish(0, FINISH_CARBON));
        CHECK(!hist.CycleGunFinish(0));
        CHECK(!hist.ToggleGunLaser(0));
        CHECK(!hist.SetReticleStyle(RETICLE_HOLO));
        CHECK(!hist.CycleReticleStyle());

        // Tier 1: 10 kills on P9 -> unlocks Carbon Finish & Dot Reticle
        MasteryUnlockReport r1 = hist.RecordWeaponStats(0, kMasteryTier1Kills, 4);
        CHECK(r1.unlockedCarbon && r1.unlockedDotReticle);
        CHECK(!r1.unlockedLaser && !r1.unlockedGold);
        CHECK(hist.MasteryTier(0) == 1);
        CHECK(hist.CycleGunFinish(0));
        CHECK(hist.GunMastery(0).finish == FINISH_CARBON);
        CHECK(hist.CycleReticleStyle());
        CHECK(hist.EquippedReticle() == RETICLE_DOT);

        // Tier 2: +15 kills (total 25) -> unlocks Red Laser & Holo Reticle
        MasteryUnlockReport r2 = hist.RecordWeaponStats(0, 15, 5);
        CHECK(!r2.unlockedCarbon && r2.unlockedLaser && r2.unlockedHoloReticle);
        CHECK(hist.MasteryTier(0) == 2);
        CHECK(hist.ToggleGunLaser(0));
        CHECK(hist.IsGunLaserEquipped(0));

        // Tier 3: +6 headshots (total 15) -> unlocks Gold Finish & Chevron Reticle
        MasteryUnlockReport r3 = hist.RecordWeaponStats(0, 6, 6);
        CHECK(r3.unlockedGold && r3.unlockedChevronReticle);
        CHECK(hist.MasteryTier(0) == 3);
        CHECK(hist.SetGunFinish(0, FINISH_GOLD));
        CHECK(hist.SetReticleStyle(RETICLE_CHEVRON));

        // Gun 1 is still locked for its own per-gun Carbon/Laser, while global reticles stay unlocked
        CHECK(!hist.IsFinishUnlocked(1, FINISH_CARBON));
        CHECK(!hist.IsLaserUnlocked(1));
        CHECK(hist.IsReticleUnlocked(RETICLE_CHEVRON));

        // Edge case: 15 pure headshots (15 kills < 25) unlocks Gold Finish, keeps Laser locked, and stays Tier 1 until 25 kills
        hist.RecordWeaponStats(2, 15, 15);
        CHECK(hist.IsFinishUnlocked(2, FINISH_GOLD));
        CHECK(!hist.IsLaserUnlocked(2));
        CHECK(hist.MasteryTier(2) == 1);
        hist.RecordWeaponStats(2, 10, 0);
        CHECK(hist.IsLaserUnlocked(2));
        CHECK(hist.MasteryTier(2) == 3);

        // Save / Load roundtrip preserves mastery & cosmetics
        const char* masteryCfg = "test_mastery_roundtrip.cfg";
        CHECK(hist.SaveToFile(masteryCfg, "Aneeq", false, true));
        RunHistory loaded;
        std::string tmpName;
        bool tmpM = true, tmpS = false;
        CHECK(loaded.LoadFromFile(masteryCfg, tmpName, tmpM, tmpS));
        CHECK(loaded.GunMastery(0).kills == 31);
        CHECK(loaded.GunMastery(0).headshots == 15);
        CHECK(loaded.GunMastery(0).finish == FINISH_GOLD);
        CHECK(loaded.IsGunLaserEquipped(0));
        CHECK(loaded.EquippedReticle() == RETICLE_CHEVRON);
        std::remove(masteryCfg);

        // Tampered save file with locked finish/laser/reticle is safely sanitized on load
        const char* tamperCfg = "test_mastery_tamper.cfg";
        {
            std::ofstream out(tamperCfg, std::ios::trunc);
            out << "reticle_style=3\nmastery_0=0,0,2,1\n";
        }
        RunHistory sanitized;
        CHECK(sanitized.LoadFromFile(tamperCfg, tmpName, tmpM, tmpS));
        CHECK(sanitized.GunMastery(0).finish == FINISH_STANDARD);
        CHECK(!sanitized.GunMastery(0).laserEnabled);
        CHECK(sanitized.EquippedReticle() == RETICLE_CLASSIC);
        std::remove(tamperCfg);
    }
}

}  // namespace

// ============================================================================
// Entry Point — Runs Every Unit Test in Order and Reports the Final Result
// ============================================================================
int main() {
    TestRingScoringAndPoints();
    TestHeadshotZoneAndImpact();
    TestMagazineAndReload();
    TestSessionDeadlineRule();
    TestHistorySortingAndRanks();
    TestRecursionAndMatrixRotation();
    TestLeaderboardRankingAndPersistence();
    TestSaveAndLoadRoundtrip();
    TestArmoredTargets();
    TestHostageTargetPenalty();
    TestComboMultiplierAndReloadPause();
    TestActiveReloadMechanics();
    TestGunGameEscalation();
    TestEndlessSurvivalMode();
    TestSpawnSafetyAndArmorRegression();
    TestExplosiveCanisterBlast();
    TestBulletTimeChronoOrb();
    TestJuggernautBossInSurvival();
    TestNightOpsBonusAndPersistence();
    TestWeaponMasteryAndUnlocks();

    std::cout << "C++ range_tests: " << gTotalChecks << " assertions, " << gFailedChecks << " failures\n";

    if (gFailedChecks > 0) {
        return 1;
    }
    return 0;
}
