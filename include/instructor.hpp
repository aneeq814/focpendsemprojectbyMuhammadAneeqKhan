#pragma once

#include "range_model.hpp"

#include <string>

namespace sr {

enum class InstructorMood {
    Neutral,
    Encouraging,
    Excited,
    Alert,
    Proud
};

class InstructorCoach {
public:
    void ResetForSession(const std::string& traineeName, DrillMode mode, const Gun& gun);
    void Update(float dt, const Session& session, const Gun& gun, const std::string& traineeName);
    void Say(std::string message, InstructorMood mood, float minHoldSeconds = 2.6f, bool force = false);

    void OnShotFired(const TriggerOutcome& outcome, const Session& session, const Gun& gun,
                     const std::string& traineeName);
    void OnReloadStarted(const Session& session, const std::string& traineeName);
    void OnReloadCompleted(const std::string& traineeName);
    void OnDryFire();
    void OnWeaponSwitched(const Gun& gun, const std::string& traineeName);

    [[nodiscard]] static std::string TermsGuidance(int acceptedCount, bool hasName,
                                                   const std::string& traineeName);
    [[nodiscard]] static std::string ArmoryGuidance(int gunIndex, DrillMode mode, bool infiniteAmmo,
                                                    const std::string& traineeName);
    [[nodiscard]] static std::string DebriefNote(const Session& session,
                                                 const std::string& traineeName);

    [[nodiscard]] const std::string& Message() const noexcept { return message_; }
    [[nodiscard]] std::string VisibleMessage() const;
    [[nodiscard]] InstructorMood Mood() const noexcept { return mood_; }
    [[nodiscard]] bool IsSpeaking() const noexcept { return typingProgress_ < 1.0f || speakGlowTimer_ > 0.0f; }
    [[nodiscard]] bool ConsumeCueSound() noexcept;

private:
    std::string message_;
    InstructorMood mood_ = InstructorMood::Neutral;
    float holdTimer_ = 0.0f;
    float typingProgress_ = 1.0f;
    float speakGlowTimer_ = 0.0f;
    float bonusCooldown_ = 0.0f;
    float lowAmmoCooldown_ = 0.0f;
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
