// ============================================================================
// instructor.hpp — Live Range Coach (Instructor Aneeq) Dialogue System
// ============================================================================
// This header declares InstructorCoach, which chooses helpful, encouraging, or
// warning lines based on what the player is doing (shots, reloads, low ammo,
// timer warnings, streaks, and end-of-session debrief notes).
// ============================================================================

#pragma once

#include "range_model.hpp"
#include <string>

namespace sr {

// Controls the border highlight color on the instructor's dialogue box
enum InstructorMood {
    MOOD_NEUTRAL = 0,
    MOOD_ENCOURAGING,
    MOOD_EXCITED,
    MOOD_ALERT,
    MOOD_PROUD
};

class InstructorCoach {
public:
    void ResetForSession(const std::string& traineeName, DrillMode mode, const Gun& gun);
    void Update(float deltaSeconds, const Session& session, const Gun& gun, const std::string& traineeName);
    void Say(const std::string& message, InstructorMood mood, float minHoldSeconds = 2.6f, bool force = false);

    // Event reactions called by App during the Shooting Range screen
    void OnShotFired(const TriggerOutcome& outcome,
                     const Session& session,
                     const Gun& gun,
                     const std::string& traineeName);
    void OnReloadStarted(const Session& session, const std::string& traineeName);
    void OnReloadCompleted(const std::string& traineeName);
    void OnActiveReload(ActiveReloadResult result, const std::string& traineeName);
    void OnSurvivalLifeLost(int livesLeft, const std::string& traineeName);
    void OnRecordBroken(bool isLeaderboardTop, const std::string& traineeName);
    void OnDryFire();
    void OnWeaponSwitched(const Gun& gun, const std::string& traineeName);

    // Static guidance messages for the Terms, Gun Vault, and Clipboard screens
    static std::string TermsGuidance(int acceptedCount, bool hasName, const std::string& traineeName);
    static std::string ArmoryGuidance(int gunIndex, DrillMode mode, bool infiniteAmmo, const std::string& traineeName);
    static std::string DebriefNote(const Session& session, const std::string& traineeName);

    // Read current text and animation state
    std::string VisibleMessage() const;
    InstructorMood Mood() const { return mood_; }

    bool IsSpeaking() const {
        return typingProgress_ < 1.0f || speakGlowTimer_ > 0.0f;
    }

    bool ConsumeCueSound();

private:
    std::string message_;
    InstructorMood mood_ = MOOD_NEUTRAL;

    float holdTimer_ = 0.0f;
    float typingProgress_ = 1.0f;
    float speakGlowTimer_ = 0.0f;
    float bonusCooldown_ = 0.0f;
    float lowAmmoCooldown_ = 0.0f;
    float armorCooldown_ = 0.0f;

    bool pendingCueSound_ = false;
    int consecutiveMisses_ = 0;
    int prevActiveBonuses_ = 0;
    int bullseyeLineIdx_ = 0;
    int headshotLineIdx_ = 0;

    bool announcedFirstHit_ = false;
    bool announcedPass_ = false;
    bool announcedHalfway_ = false;
    bool announcedFifteenSec_ = false;
    bool announcedFiveSec_ = false;
};

}  // namespace sr
