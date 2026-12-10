#include "instructor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace sr {

namespace {
std::string DisplayTrainee(const std::string& traineeName) {
    const std::string trimmed = TrimWhitespace(traineeName);
    return trimmed.empty() ? "Trainee" : trimmed;
}
}  // namespace

void InstructorCoach::ResetForSession(const std::string& traineeName, DrillMode mode, const Gun& gun) {
    holdTimer_ = 0.0f;
    typingProgress_ = 0.0f;
    speakGlowTimer_ = 0.0f;
    bonusCooldown_ = 0.0f;
    lowAmmoCooldown_ = 0.0f;
    pendingCueSound_ = false;

    consecutiveMisses_ = 0;
    prevActiveBonuses_ = 0;
    bullseyeLineIdx_ = 0;
    headshotLineIdx_ = 0;
    announcedFirstHit_ = false;
    announcedPass_ = false;
    announcedHalfway_ = false;
    announcedFifteenSec_ = false;
    announcedFiveSec_ = false;

    const std::string name = DisplayTrainee(traineeName);
    const DrillConfig cfg = GetDrillConfig(mode);
    std::string intro;

    switch (mode) {
        case DrillMode::Evaluation:
            intro = "Eyes downrange, " + name + "! You have 60s with the " + std::string(gun.name) +
                    ". Reach " + std::to_string(cfg.passScore) + " pts to pass - aim for the red center!";
            break;
        case DrillMode::RapidDrill:
            intro = "Rapid Drill live, " + name + "! Targets cycle fast - stay rhythmic with the " +
                    std::string(gun.name) + " and clear " + std::to_string(cfg.passScore) + " pts.";
            break;
        case DrillMode::PrecisionGauntlet:
            intro = "Precision Gauntlet, " + name + "! Smaller targets - control your breathing, watch recoil bloom, and hit " +
                    std::to_string(cfg.passScore) + " pts.";
            break;
        case DrillMode::FreePractice:
            intro = "Open range, " + name + "! Press 1-6 anytime to swap weapons, R to reload, and Enter when you want my review.";
            break;
    }

    Say(std::move(intro), InstructorMood::Encouraging, 4.2f, true);
}

void InstructorCoach::Say(std::string message, InstructorMood mood, float minHoldSeconds, bool force) {
    if (!force && holdTimer_ > 0.0f) return;
    message_ = std::move(message);
    mood_ = mood;
    holdTimer_ = minHoldSeconds;
    typingProgress_ = 0.0f;
    speakGlowTimer_ = 2.2f;
    pendingCueSound_ = true;
}

std::string InstructorCoach::VisibleMessage() const {
    if (typingProgress_ >= 1.0f || message_.empty()) return message_;
    const std::size_t count = std::min(
        message_.size(),
        static_cast<std::size_t>(std::ceil(static_cast<float>(message_.size()) * typingProgress_)));
    return message_.substr(0, count);
}

bool InstructorCoach::ConsumeCueSound() noexcept {
    const bool value = pendingCueSound_;
    pendingCueSound_ = false;
    return value;
}

void InstructorCoach::Update(float dt, const Session& session, const Gun& gun,
                             const std::string& traineeName) {
    if (dt <= 0.0f) return;
    holdTimer_ = std::max(0.0f, holdTimer_ - dt);
    speakGlowTimer_ = std::max(0.0f, speakGlowTimer_ - dt);
    bonusCooldown_ = std::max(0.0f, bonusCooldown_ - dt);
    lowAmmoCooldown_ = std::max(0.0f, lowAmmoCooldown_ - dt);

    if (typingProgress_ < 1.0f && !message_.empty()) {
        const float charsPerSec = 78.0f;
        const float duration = std::max(0.25f, static_cast<float>(message_.size()) / charsPerSec);
        typingProgress_ = std::min(1.0f, typingProgress_ + dt / duration);
    }

    const std::string name = DisplayTrainee(traineeName);

    // Count live moving bonus targets
    int activeBonuses = 0;
    for (const Target& t : session.Targets()) {
        if (t.active && !t.isHit && t.isBonus) ++activeBonuses;
    }
    if (activeBonuses > prevActiveBonuses_ && bonusCooldown_ <= 0.0f) {
        Say("Heads up, " + name + "! Gold BONUS x3 target moving - track its bounce and lead your shot!",
            InstructorMood::Alert, 2.8f, false);
        bonusCooldown_ = 11.0f;
    }
    prevActiveBonuses_ = activeBonuses;

    if (!session.IsFreePractice()) {
        const DrillConfig cfg = GetDrillConfig(session.Mode());
        if (!announcedPass_ && session.IsPassed()) {
            announcedPass_ = true;
            Say("Qualification score cleared, " + name + "! Don't let up - push for Sharpshooter or Expert!",
                InstructorMood::Proud, 3.4f, true);
        } else if (!announcedFiveSec_ && session.TimeLeft() <= 5.0f && session.TimeLeft() > 0.1f) {
            announcedFiveSec_ = true;
            Say("5 seconds left, " + name + "! Make every round count!",
                InstructorMood::Alert, 3.0f, true);
        } else if (!announcedFifteenSec_ && session.TimeLeft() <= 15.0f && session.TimeLeft() > 5.0f) {
            announcedFifteenSec_ = true;
            const int remaining = std::max(0, cfg.passScore - session.TotalPoints());
            if (remaining > 0) {
                Say("15 seconds left! Need " + std::to_string(remaining) +
                    " more pts to qualify - prioritize bullseyes and gold targets!",
                    InstructorMood::Alert, 3.2f, true);
            } else {
                Say("15 seconds left, " + name + "! You're already past the threshold - run up that score!",
                    InstructorMood::Encouraging, 3.0f, true);
            }
        } else if (!announcedHalfway_ && session.Elapsed() >= cfg.durationSeconds * 0.5f &&
                   session.TimeLeft() > 18.0f) {
            announcedHalfway_ = true;
            if (session.ShotsFired() >= 4 && session.Accuracy() >= 80.0f) {
                Say("Halfway mark - clean " + std::to_string(static_cast<int>(session.Accuracy())) +
                    "% accuracy! Keep that steady tempo.",
                    InstructorMood::Proud, 2.8f, false);
            } else if (session.ShotsFired() >= 4) {
                Say("Halfway there, " + name + "! Keep your crosshair tight on center ring before firing.",
                    InstructorMood::Encouraging, 2.8f, false);
            }
        }
    }

    // Low ammo reminder
    if (!session.InfiniteAmmo() && !session.IsReloading() && lowAmmoCooldown_ <= 0.0f) {
        const int lowThreshold = gun.ammoCapacity <= 8 ? 1 : 2;
        if (session.AmmoInMag() > 0 && session.AmmoInMag() <= lowThreshold) {
            Say("Magazine's almost dry (" + std::to_string(session.AmmoInMag()) +
                " left) - press R or Right-Click to reload on a pause.",
                InstructorMood::Alert, 2.4f, false);
            lowAmmoCooldown_ = 9.0f;
        }
    }
}

void InstructorCoach::OnShotFired(const TriggerOutcome& outcome, const Session& session, const Gun& gun,
                                  const std::string& traineeName) {
    const std::string name = DisplayTrainee(traineeName);

    if (outcome.hitsInShot > 0) {
        consecutiveMisses_ = 0;

        if (outcome.streakMilestone) {
            Say(std::to_string(session.CurrentStreak()) + " hits in a row, " + name +
                "! +" + std::to_string(outcome.streakBonusAwarded) + " streak bonus - textbook rhythm!",
                InstructorMood::Excited, 2.8f, true);
            return;
        }
        if (outcome.hitHeadshot) {
            static constexpr const char* kHeadshotLines[3] = {
                "Clean headshot! Double bullseye points!",
                "Right on the head marker - clinical marksmanship!",
                "Headshot confirmed! Keep that sight picture locked."
            };
            const char* line = kHeadshotLines[headshotLineIdx_ % 3];
            ++headshotLineIdx_;
            Say(std::string(line) + " (+" + std::to_string(outcome.pointsEarned) + " pts)",
                InstructorMood::Excited, 2.5f, false);
            return;
        }
        if (outcome.hitBonus) {
            Say("Sharp tracking on that gold BONUS target! +" + std::to_string(outcome.pointsEarned) +
                " pts on the board!",
                InstructorMood::Excited, 2.6f, false);
            return;
        }
        if (!announcedFirstHit_) {
            announcedFirstHit_ = true;
            Say("Good contact, " + name + "! Center red ring scores 5 - keep chaining hits for +5 streak bonuses.",
                InstructorMood::Encouraging, 2.8f, false);
            return;
        }
        if (outcome.hitBullseye) {
            static constexpr const char* kBullseyeLines[4] = {
                "Dead center! Clean bullseye.",
                "Right through the X-ring! Keep that trigger discipline.",
                "Spot-on placement - 5-ring bullseye!",
                "Surgical shot! That's how you qualify."
            };
            const char* line = kBullseyeLines[bullseyeLineIdx_ % 4];
            ++bullseyeLineIdx_;
            Say(line, InstructorMood::Proud, 2.2f, false);
        }
    } else if (outcome.missesInShot > 0) {
        ++consecutiveMisses_;
        if (consecutiveMisses_ == 3) {
            if (gun.IsAutomatic()) {
                Say("Easy on the trigger, " + name + " - short controlled bursts keep " +
                    std::string(gun.name) + " recoil tight.",
                    InstructorMood::Encouraging, 3.0f, true);
            } else {
                Say("Take a breath, " + name + " - wait for the reticle to settle on target before clicking.",
                    InstructorMood::Encouraging, 3.0f, true);
            }
        } else if (consecutiveMisses_ == 6) {
            Say("Don't rush it! Wait until the crosshair turns green on the target, then squeeze.",
                InstructorMood::Alert, 3.0f, true);
            consecutiveMisses_ = 0;
        }
    }
}

void InstructorCoach::OnReloadStarted(const Session& session, const std::string& traineeName) {
    if (session.AmmoInMag() == 0) {
        Say("Fresh mag going in, " + DisplayTrainee(traineeName) +
            " - track your next target while the ring fills.",
            InstructorMood::Neutral, 2.0f, false);
    }
}

void InstructorCoach::OnReloadCompleted(const std::string& traineeName) {
    Say("Loaded and hot, " + DisplayTrainee(traineeName) + " - back on target!",
        InstructorMood::Encouraging, 1.8f, false);
}

void InstructorCoach::OnDryFire() {
    Say("Empty chamber! Wait for the reload ring to finish before pulling the trigger.",
        InstructorMood::Alert, 2.0f, true);
}

void InstructorCoach::OnWeaponSwitched(const Gun& gun, const std::string& traineeName) {
    Say("Switched to " + std::string(gun.name) + ", " + DisplayTrainee(traineeName) +
        " (" + std::string(gun.roleTag) + ") - feel out its spread and recoil.",
        InstructorMood::Neutral, 2.4f, true);
}

std::string InstructorCoach::TermsGuidance(int acceptedCount, bool hasName,
                                           const std::string& traineeName) {
    const int remaining = static_cast<int>(kTermCount) - acceptedCount;
    if (acceptedCount == 0 && !hasName) {
        return "Welcome! I'm Instructor Aneeq. Check all 5 safety acknowledgments and enter your name so I can open your evaluation sheet.";
    }
    if (remaining > 0) {
        return "Check the remaining " + std::to_string(remaining) +
               (remaining == 1 ? " acknowledgment" : " acknowledgments") +
               (hasName ? ", then hit Proceed to enter the Armory." : " and type your name below.");
    }
    if (!hasName) {
        return "All 5 safety terms accepted! Now click the Trainee Name box and type your name so I can sign you in.";
    }
    return "You're cleared for the Armory, " + DisplayTrainee(traineeName) +
           "! Click Proceed or press Enter to pick your weapon and drill.";
}

std::string InstructorCoach::ArmoryGuidance(int gunIndex, DrillMode mode, bool infiniteAmmo,
                                            const std::string& traineeName) {
    const std::string name = DisplayTrainee(traineeName);
    const char* gunTip = "";
    switch (gunIndex) {
        case 0:
            gunTip = "P9 Sidearm is calm and accurate - ideal if you want crisp bullseyes with forgiving recoil.";
            break;
        case 1:
            gunTip = "SMG-9 fires blazing fast - hold left-click in short bursts so spread stays inside the rings.";
            break;
        case 2:
            gunTip = "AR-7 Carbine balances speed and a 1.1x multiplier - watch recoil climb on sustained fire.";
            break;
        case 3:
            gunTip = "SG-12 Scatter fires 5 pellets per pull - center it on moving targets and reload early.";
            break;
        case 4:
            gunTip = "MK-2 DMR doubles every hit (2.0x) - slow down, aim for red bullseyes, and rack up points fast.";
            break;
        default:
            gunTip = "JF-40 Revolver hits for 2.5x points with 6 rounds - every precise bullseye pays off huge.";
            break;
    }

    std::string modeNote;
    switch (mode) {
        case DrillMode::Evaluation:
            modeNote = "Evaluation: 60s, 1,000 pts to pass.";
            break;
        case DrillMode::RapidDrill:
            modeNote = "Rapid Drill: 60s high tempo, 400 pts to pass.";
            break;
        case DrillMode::PrecisionGauntlet:
            modeNote = "Precision: 90s compact targets, 700 pts to pass.";
            break;
        case DrillMode::FreePractice:
            modeNote = "Free Practice: untimed warm-up, press 1-6 live.";
            break;
    }

    return name + ": " + std::string(gunTip) + "  |  " + modeNote +
           (infiniteAmmo ? " (Infinite Ammo)" : " (Press R / RMB to reload)");
}

std::string InstructorCoach::DebriefNote(const Session& session, const std::string& traineeName) {
    const std::string name = DisplayTrainee(traineeName);
    const std::string_view rank = DetermineRank(session.TotalPoints(), session.PassScore());
    if (session.ShotsFired() == 0) {
        return name + ", no shots were logged. Step back to the line and fire when targets drop.";
    }
    const float acc = session.Accuracy();
    if (session.IsPassed()) {
        if (rank == "Expert" && acc >= 75.0f) {
            return "Outstanding work, " + name + "! Expert-grade control - you owned that lane.";
        }
        if (acc >= 80.0f) {
            return "Passed with sharp " + std::to_string(static_cast<int>(acc)) +
                   "% accuracy, " + name + ". Now chase those gold bonus targets!";
        }
        return "Solid qualification, " + name + "! Tighten recoil timing to push accuracy even higher.";
    }
    if (acc < 55.0f) {
        return "Good effort, " + name + ". Slow down - wait for the green reticle before firing to boost hits.";
    }
    if (session.BestStreak() < 5) {
        return "Close run, " + name + "! Chain 5 hits for streak bonuses and try the MK-2 DMR or JF-40 for higher multipliers.";
    }
    return "Nice accuracy, " + name + "! Pick up your target-acquisition pace and hunt gold x3 targets to pass.";
}

}  // namespace sr
