#include "instructor.hpp"

#include <cmath>
#include <cstring>

namespace sr {

namespace {
std::string DisplayTrainee(const std::string& name) {
    std::string t = TrimWhitespace(name);
    return t.empty() ? "Trainee" : t;
}
}  // namespace

void InstructorCoach::ResetForSession(const std::string& traineeName, DrillMode mode, const Gun& gun) {
    holdTimer_ = typingProgress_ = speakGlowTimer_ = bonusCooldown_ = lowAmmoCooldown_ = 0.0f;
    pendingCueSound_ = announcedFirstHit_ = announcedPass_ = announcedHalfway_ = false;
    announcedFifteenSec_ = announcedFiveSec_ = false;
    consecutiveMisses_ = prevActiveBonuses_ = bullseyeLineIdx_ = headshotLineIdx_ = 0;

    std::string name = DisplayTrainee(traineeName);
    DrillConfig cfg = GetDrillConfig(mode);
    std::string intro;
    if (mode == DRILL_EVALUATION)
        intro = "Eyes downrange, " + name + "! You have 60s with the " + gun.name + ". Reach " + std::to_string(cfg.passScore) + " pts to pass - aim for the red center!";
    else if (mode == DRILL_RAPID)
        intro = "Rapid Drill live, " + name + "! Targets cycle fast - stay rhythmic with the " + gun.name + " and clear " + std::to_string(cfg.passScore) + " pts.";
    else if (mode == DRILL_PRECISION)
        intro = "Precision Gauntlet, " + name + "! Smaller targets - control your breathing, watch recoil bloom, and hit " + std::to_string(cfg.passScore) + " pts.";
    else
        intro = "Open range, " + name + "! Press 1-6 anytime to swap weapons, R to reload, and Enter when you want my review.";
    Say(intro, MOOD_ENCOURAGING, 4.2f, true);
}

void InstructorCoach::Say(const std::string& message, InstructorMood mood, float minHoldSeconds, bool force) {
    if (!force && holdTimer_ > 0.0f) return;
    message_ = message; mood_ = mood; holdTimer_ = minHoldSeconds;
    typingProgress_ = 0.0f; speakGlowTimer_ = 2.2f; pendingCueSound_ = true;
}

std::string InstructorCoach::VisibleMessage() const {
    if (typingProgress_ >= 1.0f || message_.empty()) return message_;
    int len = static_cast<int>(message_.size());
    int count = ClampInt(static_cast<int>(std::ceil(len * typingProgress_)), 0, len);
    return message_.substr(0, static_cast<std::size_t>(count));
}

bool InstructorCoach::ConsumeCueSound() {
    bool v = pendingCueSound_;
    pendingCueSound_ = false;
    return v;
}

void InstructorCoach::Update(float dt, const Session& session, const Gun& gun, const std::string& traineeName) {
    if (dt <= 0.0f) return;
    holdTimer_ = ClampFloat(holdTimer_ - dt, 0.0f, 10.0f);
    speakGlowTimer_ = ClampFloat(speakGlowTimer_ - dt, 0.0f, 10.0f);
    bonusCooldown_ = ClampFloat(bonusCooldown_ - dt, 0.0f, 20.0f);
    lowAmmoCooldown_ = ClampFloat(lowAmmoCooldown_ - dt, 0.0f, 20.0f);

    if (typingProgress_ < 1.0f && !message_.empty()) {
        float dur = ClampFloat(static_cast<float>(message_.size()) / 78.0f, 0.25f, 10.0f);
        typingProgress_ = ClampFloat(typingProgress_ + dt / dur, 0.0f, 1.0f);
    }

    std::string name = DisplayTrainee(traineeName);
    int activeBonuses = 0;
    const Target* targets = session.Targets();
    for (int i = 0; i < kMaxTargets; ++i) {
        if (targets[i].active && !targets[i].isHit && targets[i].isBonus) ++activeBonuses;
    }
    if (activeBonuses > prevActiveBonuses_ && bonusCooldown_ <= 0.0f) {
        Say("Heads up, " + name + "! Gold BONUS x3 target moving - track its bounce and lead your shot!", MOOD_ALERT, 2.8f, false);
        bonusCooldown_ = 11.0f;
    }
    prevActiveBonuses_ = activeBonuses;

    if (!session.IsFreePractice()) {
        DrillConfig cfg = GetDrillConfig(session.Mode());
        if (!announcedPass_ && session.IsPassed()) {
            announcedPass_ = true;
            Say("Qualification score cleared, " + name + "! Don't let up - push for Sharpshooter or Expert!", MOOD_PROUD, 3.4f, true);
        } else if (!announcedFiveSec_ && session.TimeLeft() <= 5.0f && session.TimeLeft() > 0.1f) {
            announcedFiveSec_ = true;
            Say("5 seconds left, " + name + "! Make every round count!", MOOD_ALERT, 3.0f, true);
        } else if (!announcedFifteenSec_ && session.TimeLeft() <= 15.0f && session.TimeLeft() > 5.0f) {
            announcedFifteenSec_ = true;
            int rem = cfg.passScore - session.TotalPoints();
            if (rem > 0) Say("15 seconds left! Need " + std::to_string(rem) + " more pts to qualify - prioritize bullseyes and gold targets!", MOOD_ALERT, 3.2f, true);
            else Say("15 seconds left, " + name + "! You're already past the threshold - run up that score!", MOOD_ENCOURAGING, 3.0f, true);
        } else if (!announcedHalfway_ && session.Elapsed() >= cfg.durationSeconds * 0.5f && session.TimeLeft() > 18.0f && session.ShotsFired() >= 4) {
            announcedHalfway_ = true;
            if (session.Accuracy() >= 80.0f) Say("Halfway mark - clean " + std::to_string(static_cast<int>(session.Accuracy())) + "% accuracy! Keep that steady tempo.", MOOD_PROUD, 2.8f, false);
            else Say("Halfway there, " + name + "! Keep your crosshair tight on center ring before firing.", MOOD_ENCOURAGING, 2.8f, false);
        }
    }

    if (!session.InfiniteAmmo() && !session.IsReloading() && lowAmmoCooldown_ <= 0.0f) {
        int lowThresh = (gun.ammoCapacity <= 8) ? 1 : 2;
        if (session.AmmoInMag() > 0 && session.AmmoInMag() <= lowThresh) {
            Say("Magazine's almost dry (" + std::to_string(session.AmmoInMag()) + " left) - press R or Right-Click to reload on a pause.", MOOD_ALERT, 2.4f, false);
            lowAmmoCooldown_ = 9.0f;
        }
    }
}

void InstructorCoach::OnShotFired(const TriggerOutcome& out, const Session& session, const Gun& gun, const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);
    if (out.hitsInShot > 0) {
        consecutiveMisses_ = 0;
        if (out.streakMilestone) {
            Say(std::to_string(session.CurrentStreak()) + " hits in a row, " + name + "! +" + std::to_string(out.streakBonusAwarded) + " streak bonus - textbook rhythm!", MOOD_EXCITED, 2.8f, true);
        } else if (out.hitHeadshot) {
            static const char* const kHeadLines[3] = {
                "Clean headshot! Double bullseye points!",
                "Right on the head marker - clinical marksmanship!",
                "Headshot confirmed! Keep that sight picture locked."
            };
            Say(std::string(kHeadLines[headshotLineIdx_++ % 3]) + " (+" + std::to_string(out.pointsEarned) + " pts)", MOOD_EXCITED, 2.5f, false);
        } else if (out.hitBonus) {
            Say("Sharp tracking on that gold BONUS target! +" + std::to_string(out.pointsEarned) + " pts on the board!", MOOD_EXCITED, 2.6f, false);
        } else if (!announcedFirstHit_) {
            announcedFirstHit_ = true;
            Say("Good contact, " + name + "! Center red ring scores 5 - keep chaining hits for +5 streak bonuses.", MOOD_ENCOURAGING, 2.8f, false);
        } else if (out.hitBullseye) {
            static const char* const kBullLines[4] = {
                "Dead center! Clean bullseye.", "Right through the X-ring! Keep that trigger discipline.",
                "Spot-on placement - 5-ring bullseye!", "Surgical shot! That's how you qualify."
            };
            Say(kBullLines[bullseyeLineIdx_++ % 4], MOOD_PROUD, 2.2f, false);
        }
    } else if (out.missesInShot > 0) {
        ++consecutiveMisses_;
        if (consecutiveMisses_ == 3) {
            Say(gun.IsAutomatic()
                ? "Easy on the trigger, " + name + " - short controlled bursts keep " + gun.name + " recoil tight."
                : "Take a breath, " + name + " - wait for the reticle to settle on target before clicking.",
                MOOD_ENCOURAGING, 3.0f, true);
        } else if (consecutiveMisses_ == 6) {
            Say("Don't rush it! Wait until the crosshair turns green on the target, then squeeze.", MOOD_ALERT, 3.0f, true);
            consecutiveMisses_ = 0;
        }
    }
}

void InstructorCoach::OnReloadStarted(const Session& session, const std::string& traineeName) {
    if (session.AmmoInMag() == 0)
        Say("Fresh mag going in, " + DisplayTrainee(traineeName) + " - track your next target while the ring fills.", MOOD_NEUTRAL, 2.0f, false);
}

void InstructorCoach::OnReloadCompleted(const std::string& traineeName) {
    Say("Loaded and hot, " + DisplayTrainee(traineeName) + " - back on target!", MOOD_ENCOURAGING, 1.8f, false);
}

void InstructorCoach::OnDryFire() {
    Say("Empty chamber! Wait for the reload ring to finish before pulling the trigger.", MOOD_ALERT, 2.0f, true);
}

void InstructorCoach::OnWeaponSwitched(const Gun& gun, const std::string& traineeName) {
    Say("Switched to " + std::string(gun.name) + ", " + DisplayTrainee(traineeName) + " (" + gun.roleTag + ") - feel out its spread and recoil.", MOOD_NEUTRAL, 2.4f, true);
}

std::string InstructorCoach::TermsGuidance(int acceptedCount, bool hasName, const std::string& traineeName) {
    int rem = kTermCount - acceptedCount;
    if (acceptedCount == 0 && !hasName)
        return "Welcome! I'm Instructor Aneeq. Check all 5 safety acknowledgments and enter your name so I can open your evaluation sheet.";
    if (rem > 0)
        return "Check the remaining " + std::to_string(rem) + (rem == 1 ? " acknowledgment" : " acknowledgments") +
               (hasName ? ", then hit Proceed to enter the Armory." : " and type your name below.");
    if (!hasName)
        return "All 5 safety terms accepted! Now click the Trainee Name box and type your name so I can sign you in.";
    return "You're cleared for the Armory, " + DisplayTrainee(traineeName) + "! Click Proceed or press Enter to pick your weapon and drill.";
}

std::string InstructorCoach::ArmoryGuidance(int gunIndex, DrillMode mode, bool infiniteAmmo, const std::string& traineeName) {
    static const char* const kGunTips[kGunCount] = {
        "P9 Sidearm is calm and accurate - ideal if you want crisp bullseyes with forgiving recoil.",
        "SMG-9 fires blazing fast - hold left-click in short bursts so spread stays inside the rings.",
        "AR-7 Carbine balances speed and a 1.1x multiplier - watch recoil climb on sustained fire.",
        "SG-12 Scatter fires 5 pellets per pull - center it on moving targets and reload early.",
        "MK-2 DMR doubles every hit (2.0x) - slow down, aim for red bullseyes, and rack up points fast.",
        "JF-40 Revolver hits for 2.5x points with 6 rounds - every precise bullseye pays off huge."
    };
    static const char* const kModeNotes[4] = {
        "Evaluation: 60s, 1,000 pts to pass.",
        "Rapid Drill: 60s high tempo, 400 pts to pass.",
        "Precision: 90s compact targets, 700 pts to pass.",
        "Free Practice: untimed warm-up, press 1-6 live."
    };
    int gi = ClampInt(gunIndex, 0, kGunCount - 1);
    int mi = ClampInt(static_cast<int>(mode), 0, 3);
    return DisplayTrainee(traineeName) + ": " + kGunTips[gi] + "  |  " + kModeNotes[mi] +
           (infiniteAmmo ? " (Infinite Ammo)" : " (Press R / RMB to reload)");
}

std::string InstructorCoach::DebriefNote(const Session& session, const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);
    if (session.ShotsFired() == 0) return name + ", no shots were logged. Step back to the line and fire when targets drop.";
    const char* rank = DetermineRank(session.TotalPoints(), session.PassScore());
    float acc = session.Accuracy();
    if (session.IsPassed()) {
        if (std::strcmp(rank, "Expert") == 0 && acc >= 75.0f) return "Outstanding work, " + name + "! Expert-grade control - you owned that lane.";
        if (acc >= 80.0f) return "Passed with sharp " + std::to_string(static_cast<int>(acc)) + "% accuracy, " + name + ". Now chase those gold bonus targets!";
        return "Solid qualification, " + name + "! Tighten recoil timing to push accuracy even higher.";
    }
    if (acc < 55.0f) return "Good effort, " + name + ". Slow down - wait for the green reticle before firing to boost hits.";
    if (session.BestStreak() < 5) return "Close run, " + name + "! Chain 5 hits for streak bonuses and try the MK-2 DMR or JF-40 for higher multipliers.";
    return "Nice accuracy, " + name + "! Pick up your target-acquisition pace and hunt gold x3 targets to pass.";
}

}  // namespace sr
