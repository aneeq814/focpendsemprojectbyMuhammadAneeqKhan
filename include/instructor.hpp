#pragma once

#include "range_model.hpp"
#include <string>

namespace sr {

enum InstructorMood { MOOD_NEUTRAL = 0, MOOD_ENCOURAGING, MOOD_EXCITED, MOOD_ALERT, MOOD_PROUD };

class InstructorCoach {
public:
    void ResetForSession(const std::string& traineeName, DrillMode mode, const Gun& gun);
    void Update(float dt, const Session& session, const Gun& gun, const std::string& traineeName);
    void Say(const std::string& message, InstructorMood mood, float minHoldSeconds = 2.6f, bool force = false);

    void OnShotFired(const TriggerOutcome& outcome, const Session& session, const Gun& gun,
                     const std::string& traineeName);
    void OnReloadStarted(const Session& session, const std::string& traineeName);
    void OnReloadCompleted(const std::string& traineeName);
    void OnDryFire();
    void OnWeaponSwitched(const Gun& gun, const std::string& traineeName);

    static std::string TermsGuidance(int acceptedCount, bool hasName, const std::string& traineeName);
    static std::string ArmoryGuidance(int gunIndex, DrillMode mode, bool infiniteAmmo, const std::string& traineeName);
    static std::string DebriefNote(const Session& session, const std::string& traineeName);

    std::string VisibleMessage() const;
    InstructorMood Mood() const { return mood_; }
    bool IsSpeaking() const { return typingProgress_ < 1.0f || speakGlowTimer_ > 0.0f; }
    bool ConsumeCueSound();

private:
    std::string message_;
    InstructorMood mood_ = MOOD_NEUTRAL;
    float holdTimer_ = 0.0f, typingProgress_ = 1.0f, speakGlowTimer_ = 0.0f;
    float bonusCooldown_ = 0.0f, lowAmmoCooldown_ = 0.0f;
    bool pendingCueSound_ = false;
    int consecutiveMisses_ = 0, prevActiveBonuses_ = 0, bullseyeLineIdx_ = 0, headshotLineIdx_ = 0;
    bool announcedFirstHit_ = false, announcedPass_ = false, announcedHalfway_ = false;
    bool announcedFifteenSec_ = false, announcedFiveSec_ = false;
};

}  // namespace sr
