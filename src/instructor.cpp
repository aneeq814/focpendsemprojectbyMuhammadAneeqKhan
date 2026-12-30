// ============================================================================
// instructor.cpp — Live Range Coach (Instructor Aneeq) Implementation
// ============================================================================
// This file implements InstructorCoach, the range coach who talks to the
// trainee throughout the entire experience:
//   - Gives safety instructions on the Terms screen
//   - Shares weapon and drill tips in the Armory
//   - Reacts live during shooting drills (headshots, streaks, armor shatters,
//     boss spawns, low ammo, timer milestones, reloads, and friendly-fire alerts)
//   - Writes a tailored debrief note on the final Evaluation Clipboard
//
// Each spoken line animates onto the screen with a typewriter effect and has
// a hold timer so less-important remarks do not immediately overwrite urgent
// callouts.
// ============================================================================

#include "instructor.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace sr {

// ============================================================================
// Internal Helper Functions
// ============================================================================

namespace {

// Returns the trainee's trimmed name, or "Trainee" if the input is blank.
std::string DisplayTrainee(const std::string& name) {
    std::string trimmedName = TrimWhitespace(name);
    if (trimmedName.empty()) {
        return "Trainee";
    }
    return trimmedName;
}

}  // namespace

// ============================================================================
// Session Startup & Core Dialogue Controls
// ============================================================================

// Resets every coach timer, cooldown, and one-time announcement flag for a
// brand-new drill, then greets the trainee with mode-specific advice.
void InstructorCoach::ResetForSession(const std::string& traineeName, DrillMode mode, const Gun& gun) {
    holdTimer_ = 0.0f;
    typingProgress_ = 0.0f;
    speakGlowTimer_ = 0.0f;
    bonusCooldown_ = 0.0f;
    lowAmmoCooldown_ = 0.0f;
    armorCooldown_ = 0.0f;

    pendingCueSound_ = false;
    announcedFirstHit_ = false;
    announcedPass_ = false;
    announcedHalfway_ = false;
    announcedFifteenSec_ = false;
    announcedFiveSec_ = false;

    consecutiveMisses_ = 0;
    prevActiveBonuses_ = 0;
    bullseyeLineIdx_ = 0;
    headshotLineIdx_ = 0;

    std::string name = DisplayTrainee(traineeName);
    DrillConfig config = GetDrillConfig(mode);
    std::string introMessage;

    if (mode == DRILL_EVALUATION) {
        introMessage = "Eyes downrange, " + name + "! 60s with " + gun.name +
                       ". Watch for steel ARMOR (headshot shatters!) and blue NO-SHOOT targets!";
    } else if (mode == DRILL_RAPID) {
        introMessage = "Rapid Drill live, " + name +
                       "! Chain hits fast to build Combo x2.5 and hit the gold Active Reload zone!";
    } else if (mode == DRILL_PRECISION) {
        introMessage = "Precision Gauntlet, " + name +
                       "! Compact armored & bonus targets - go for clean headshots and spare blue friendlies.";
    } else if (mode == DRILL_GUN_GAME) {
        introMessage = "Gun Game Escalation, " + name +
                       "! Every 4 eliminations upgrades your weapon across all 6 guns - clear " +
                       std::to_string(config.passScore) + " pts!";
    } else if (mode == DRILL_SURVIVAL) {
        introMessage = "Endless Survival, " + name +
                       "! 3 lives and 20s on the clock - eliminations add time, escaped targets cost a life!";
    } else {
        introMessage = "Open range, " + name +
                       "! Press 1-6 to swap weapons, R in the gold zone for Active Reload, and Enter when done.";
    }

    Say(introMessage, MOOD_ENCOURAGING, 4.2f, true);
}

// Displays a new dialogue line from the instructor.
// Unless `force` is true, a new line will be ignored while the current line's
// minimum hold time (`holdTimer_`) is still counting down.
void InstructorCoach::Say(const std::string& message,
                          InstructorMood mood,
                          float minHoldSeconds,
                          bool force) {
    if (!force && holdTimer_ > 0.0f) {
        return;
    }

    message_ = message;
    mood_ = mood;
    holdTimer_ = minHoldSeconds;
    typingProgress_ = 0.0f;
    speakGlowTimer_ = 2.2f;
    pendingCueSound_ = true;
}

// Returns the portion of `message_` that has finished typing out so far.
std::string InstructorCoach::VisibleMessage() const {
    if (typingProgress_ >= 1.0f || message_.empty()) {
        return message_;
    }

    int totalLength = static_cast<int>(message_.size());
    float revealedCharacters = static_cast<float>(totalLength) * typingProgress_;
    int visibleCount = ClampInt(static_cast<int>(std::ceil(revealedCharacters)), 0, totalLength);
    return message_.substr(0, static_cast<std::size_t>(visibleCount));
}

// Returns true once whenever a new line begins so the audio system can play
// the instructor's radio chirp, then resets the flag.
bool InstructorCoach::ConsumeCueSound() {
    bool shouldPlayCue = pendingCueSound_;
    pendingCueSound_ = false;
    return shouldPlayCue;
}

// ============================================================================
// Per-Frame Coach Monitoring (Timer Alerts, Bonus Targets, Low Ammo)
// ============================================================================

// Updates typewriter progress and checks ongoing range conditions every frame.
void InstructorCoach::Update(float deltaSeconds,
                             const Session& session,
                             const Gun& gun,
                             const std::string& traineeName) {
    if (deltaSeconds <= 0.0f) {
        return;
    }

    // Count down all active dialogue hold timers and callout cooldowns.
    holdTimer_ = ClampFloat(holdTimer_ - deltaSeconds, 0.0f, 10.0f);
    speakGlowTimer_ = ClampFloat(speakGlowTimer_ - deltaSeconds, 0.0f, 10.0f);
    bonusCooldown_ = ClampFloat(bonusCooldown_ - deltaSeconds, 0.0f, 20.0f);
    lowAmmoCooldown_ = ClampFloat(lowAmmoCooldown_ - deltaSeconds, 0.0f, 20.0f);
    armorCooldown_ = ClampFloat(armorCooldown_ - deltaSeconds, 0.0f, 20.0f);

    // Advance the typewriter animation at ~78 characters per second.
    if (typingProgress_ < 1.0f && !message_.empty()) {
        float typeDuration = ClampFloat(static_cast<float>(message_.size()) / 78.0f, 0.25f, 10.0f);
        typingProgress_ = ClampFloat(typingProgress_ + deltaSeconds / typeDuration, 0.0f, 1.0f);
    }

    std::string name = DisplayTrainee(traineeName);

    // Count how many unhit gold bonus targets are currently on the range.
    int activeBonuses = 0;
    const Target* targets = session.Targets();
    for (int index = 0; index < kMaxTargets; ++index) {
        if (targets[index].active && !targets[index].isHit && targets[index].IsBonusTarget()) {
            ++activeBonuses;
        }
    }

    // Call out when a new gold bonus target appears (with an 11-second cooldown).
    if (activeBonuses > prevActiveBonuses_ && bonusCooldown_ <= 0.0f) {
        Say("Heads up, " + name + "! Gold BONUS x3 target moving - track its bounce and lead your shot!",
            MOOD_ALERT,
            2.8f,
            false);
        bonusCooldown_ = 11.0f;
    }
    prevActiveBonuses_ = activeBonuses;

    // Timed drills get milestone announcements: passing score, 5s, 15s, and halfway.
    if (!session.IsFreePractice()) {
        DrillConfig config = GetDrillConfig(session.Mode());

        if (!announcedPass_ && session.IsPassed()) {
            announcedPass_ = true;
            Say("Qualification score cleared, " + name + "! Don't let up - push for Expert!",
                MOOD_PROUD,
                3.4f,
                true);
        } else if (!announcedFiveSec_ && session.TimeLeft() <= 5.0f && session.TimeLeft() > 0.1f) {
            announcedFiveSec_ = true;
            Say("5 seconds left, " + name + "! Make every round count!",
                MOOD_ALERT,
                3.0f,
                true);
        } else if (!announcedFifteenSec_ && session.TimeLeft() <= 15.0f && session.TimeLeft() > 5.0f) {
            announcedFifteenSec_ = true;
            int pointsRemaining = config.passScore - session.TotalPoints();
            if (pointsRemaining > 0) {
                Say("15 seconds left! Need " + std::to_string(pointsRemaining) +
                        " more pts to qualify - prioritize bullseyes and gold targets!",
                    MOOD_ALERT,
                    3.2f,
                    true);
            } else {
                Say("15 seconds left, " + name + "! You're already past the threshold - run up that score!",
                    MOOD_ENCOURAGING,
                    3.0f,
                    true);
            }
        } else if (!announcedHalfway_ &&
                   !session.IsSurvival() &&
                   session.Elapsed() >= config.durationSeconds * 0.5f &&
                   session.TimeLeft() > 18.0f &&
                   session.ShotsFired() >= 4) {
            announcedHalfway_ = true;
            if (session.Accuracy() >= 80.0f) {
                int roundedAccuracy = static_cast<int>(session.Accuracy());
                Say("Halfway mark - clean " + std::to_string(roundedAccuracy) +
                        "% accuracy! Keep that steady tempo.",
                    MOOD_PROUD,
                    2.8f,
                    false);
            } else {
                Say("Halfway there, " + name + "! Keep your crosshair tight on center ring before firing.",
                    MOOD_ENCOURAGING,
                    2.8f,
                    false);
            }
        }
    }

    // Warn the player when their magazine is nearly empty.
    if (!session.InfiniteAmmo() && !session.IsReloading() && lowAmmoCooldown_ <= 0.0f) {
        int lowAmmoThreshold = 2;
        if (gun.ammoCapacity <= 8) {
            lowAmmoThreshold = 1;
        }

        if (session.AmmoInMag() > 0 && session.AmmoInMag() <= lowAmmoThreshold) {
            Say("Magazine's almost dry (" + std::to_string(session.AmmoInMag()) +
                    " left) - press R or Right-Click to reload on a pause.",
                MOOD_ALERT,
                2.4f,
                false);
            lowAmmoCooldown_ = 9.0f;
        }
    }
}

// ============================================================================
// Live Shot & Range Event Reactions
// ============================================================================

// Reacts to the result of a single trigger pull, checking the highest-priority
// events first (hostage penalty, boss events, special targets, streaks, hits, misses).
void InstructorCoach::OnShotFired(const TriggerOutcome& outcome,
                                  const Session& session,
                                  const Gun& gun,
                                  const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);

    // 1. Friendly-fire warning takes top priority.
    if (outcome.hitHostage) {
        consecutiveMisses_ = 0;

        std::string survivalExtra;
        if (session.IsSurvival()) {
            survivalExtra = " & -1 LIFE";
        }

        Say("CHECK YOUR FIRE, " + name + "! Blue silhouettes are NO-SHOOT friendlies (-" +
                std::to_string(outcome.hostagePenalty) + " pts" + survivalExtra + ", combo reset)!",
            MOOD_ALERT,
            3.0f,
            true);
        return;
    }

    // 2. Juggernaut Boss arrival warning.
    if (outcome.bossSpawned) {
        consecutiveMisses_ = 0;
        Say("WARNING, " + name +
                "! JUGGERNAUT BOSS ON THE LANE - aim for the head for 3x damage before it escapes!",
            MOOD_ALERT,
            3.4f,
            true);
        return;
    }

    // 3. Juggernaut Boss defeat celebration.
    if (outcome.hitBossDefeated) {
        consecutiveMisses_ = 0;

        std::string rewardExtra;
        if (outcome.bossLifeRestored) {
            rewardExtra = " +5.0s & +1 LIFE RESTORED!";
        } else {
            rewardExtra = " +5.0s TIME JACKPOT!";
        }

        Say("JUGGERNAUT BOSS DOWN, " + name + "! Massive +" +
                std::to_string(outcome.pointsEarned) + " pts!" + rewardExtra,
            MOOD_PROUD,
            3.4f,
            true);
        return;
    }

    // 4. Explosive canister detonation callout.
    if (outcome.hitExplosive) {
        consecutiveMisses_ = 0;

        if (outcome.explosiveKills > 0) {
            std::string pluralSuffix = "s";
            if (outcome.explosiveKills == 1) {
                pluralSuffix = "";
            }

            Say("BOOM, " + name + "! Shockwave cleared " +
                    std::to_string(outcome.explosiveKills) + " hostile" + pluralSuffix +
                    " (+" + std::to_string(outcome.pointsEarned) + " pts) - friendlies untouched!",
                MOOD_EXCITED,
                2.8f,
                true);
        } else {
            Say("Canister detonated! Next time wait for more hostiles inside the blast zone!",
                MOOD_ENCOURAGING,
                2.2f,
                false);
        }
        return;
    }

    // 5. Chrono slow-motion activation.
    if (outcome.hitChrono) {
        consecutiveMisses_ = 0;
        Say("BULLET TIME ENGAGED, " + name + "! World slowed to 35% - chain effortless headshots!",
            MOOD_EXCITED,
            3.0f,
            true);
        return;
    }

    // 6. Gun Game weapon promotion or full-arsenal mastery.
    if (outcome.gunGamePromoted) {
        consecutiveMisses_ = 0;

        if (outcome.gunGameMastered) {
            Say("ARSENAL MASTERED, " + name + "! +" + std::to_string(kGunGameMasterBonus) +
                    " pts! Looping back to " + kGuns[outcome.promotedGunIndex].name +
                    " - keep dominating!",
                MOOD_PROUD,
                3.2f,
                true);
        } else {
            Say("TIER UP, " + name + "! Promoted to " + kGuns[outcome.promotedGunIndex].name +
                    " (+" + std::to_string(kGunGameTierBonus) + " pts) - adapt your recoil!",
                MOOD_EXCITED,
                2.8f,
                true);
        }
        return;
    }

    // 7. Endless Survival wave completion.
    if (outcome.survivalWaveUp) {
        consecutiveMisses_ = 0;

        std::string waveReward;
        if (outcome.survivalLifeRestored) {
            waveReward = " +1 LIFE RESTORED!";
        } else {
            waveReward = " +3.0s on the clock!";
        }

        Say("WAVE " + std::to_string(outcome.newWave) + " CLEAR, " + name + "! +" +
                std::to_string(kSurvivalWaveBonus) + " pts!" + waveReward,
            MOOD_PROUD,
            3.0f,
            true);
        return;
    }

    // 8. Standard hits: check big streaks first, then armor, headshots, bonus, and bullseyes.
    if (outcome.hitsInShot > 0) {
        consecutiveMisses_ = 0;

        if (session.CurrentStreak() == 15) {
            Say("OVERDRIVE x2.5, " + name + "! Unstoppable rhythm - every shot is pure gold!",
                MOOD_PROUD,
                2.8f,
                true);
        } else if (session.CurrentStreak() == 10) {
            Say("ON FIRE x2.0, " + name + "! Ten straight hits - keep that combo meter alive!",
                MOOD_EXCITED,
                2.6f,
                true);
        } else if (outcome.streakMilestone) {
            char multiplierBuffer[16];
            std::snprintf(multiplierBuffer, sizeof(multiplierBuffer), "x%.2g", session.ComboMultiplier());

            Say(std::to_string(session.CurrentStreak()) + " hits in a row, " + name + "! Combo " +
                    multiplierBuffer + " active (+" + std::to_string(outcome.streakBonusAwarded) +
                    " bonus) - textbook rhythm!",
                MOOD_EXCITED,
                2.6f,
                true);
        } else if (outcome.hitArmorBreak && outcome.hitHeadshot) {
            Say("Clean headshot pierced straight through steel armor! 1-tap shatter (+" +
                    std::to_string(outcome.pointsEarned) + " pts)!",
                MOOD_EXCITED,
                2.6f,
                false);
        } else if (outcome.hitArmorBreak) {
            Say("Steel armor shattered, " + name + "! +" +
                    std::to_string(outcome.pointsEarned) + " pts on the board!",
                MOOD_PROUD,
                2.4f,
                false);
        } else if (outcome.hitArmorChip && armorCooldown_ <= 0.0f) {
            Say("Armored plate cracked! Follow up fast or aim for the head for an instant shatter!",
                MOOD_ENCOURAGING,
                2.4f,
                false);
            armorCooldown_ = 9.0f;
        } else if (outcome.hitHeadshot) {
            static const char* const kHeadshotLines[3] = {
                "Clean headshot! Double bullseye points!",
                "Right on the head marker - clinical marksmanship!",
                "Headshot confirmed! Keep that sight picture locked."
            };
            int lineIndex = headshotLineIdx_ % 3;
            ++headshotLineIdx_;

            Say(std::string(kHeadshotLines[lineIndex]) + " (+" +
                    std::to_string(outcome.pointsEarned) + " pts)",
                MOOD_EXCITED,
                2.5f,
                false);
        } else if (outcome.hitBonus) {
            Say("Sharp tracking on that gold BONUS target! +" +
                    std::to_string(outcome.pointsEarned) + " pts on the board!",
                MOOD_EXCITED,
                2.6f,
                false);
        } else if (!announcedFirstHit_) {
            announcedFirstHit_ = true;
            Say("Good contact, " + name + "! Chain fast hits to climb up to 2.5x Combo Multiplier.",
                MOOD_ENCOURAGING,
                2.8f,
                false);
        } else if (outcome.hitBullseye) {
            static const char* const kBullseyeLines[4] = {
                "Dead center! Clean bullseye.",
                "Right through the X-ring! Keep that trigger discipline.",
                "Spot-on placement - 5-ring bullseye!",
                "Surgical shot! That's how you qualify."
            };
            int lineIndex = bullseyeLineIdx_ % 4;
            ++bullseyeLineIdx_;

            Say(kBullseyeLines[lineIndex], MOOD_PROUD, 2.2f, false);
        }
    } else if (outcome.missesInShot > 0) {
        // 9. Coaching tips after consecutive misses.
        ++consecutiveMisses_;

        if (consecutiveMisses_ == 3) {
            std::string coachingTip;
            if (gun.IsAutomatic()) {
                coachingTip = "Easy on the trigger, " + name +
                              " - short controlled bursts keep " + gun.name + " recoil tight.";
            } else {
                coachingTip = "Take a breath, " + name +
                              " - wait for the reticle to settle on target before clicking.";
            }
            Say(coachingTip, MOOD_ENCOURAGING, 3.0f, true);
        } else if (consecutiveMisses_ == 6) {
            Say("Don't rush it! Wait until the crosshair turns green on the target, then squeeze.",
                MOOD_ALERT,
                3.0f,
                true);
            consecutiveMisses_ = 0;
        }
    }
}

// Reminds the player about the gold Active Reload zone when reloading from empty.
void InstructorCoach::OnReloadStarted(const Session& session, const std::string& traineeName) {
    if (session.AmmoInMag() == 0) {
        std::string name = DisplayTrainee(traineeName);
        Say("Reloading, " + name +
                " - tap R / RMB inside the GOLD zone for an instant Steady Hands boost!",
            MOOD_NEUTRAL,
            2.2f,
            false);
    }
}

// Lets the player know their normal reload finished.
void InstructorCoach::OnReloadCompleted(const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);
    Say("Loaded and hot, " + name + " - back on target!", MOOD_ENCOURAGING, 1.8f, false);
}

// Celebrates a perfect Active Reload or calms the player after a magazine jam.
void InstructorCoach::OnActiveReload(ActiveReloadResult result, const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);

    if (result == ACTIVE_RELOAD_PERFECT) {
        Say("PERFECT ACTIVE RELOAD, " + name + "! Tighter spread + 20% score boost for 3s!",
            MOOD_EXCITED,
            2.5f,
            true);
    } else if (result == ACTIVE_RELOAD_JAMMED) {
        Say("Mag jammed, " + name + "! Don't panic - hit the gold sweet spot next reload.",
            MOOD_ALERT,
            2.4f,
            true);
    }
}

// Alerts the player when an unhit target escapes in Endless Survival mode.
void InstructorCoach::OnSurvivalLifeLost(int livesLeft, const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);

    if (livesLeft == 1) {
        Say("TARGET ESCAPED! Last life, " + name + " - lock in and clear every hostile!",
            MOOD_ALERT,
            3.0f,
            true);
    } else if (livesLeft > 1) {
        Say("Target got away, " + name + "! " + std::to_string(livesLeft) +
                " lives remaining - stay sharp!",
            MOOD_ALERT,
            2.6f,
            true);
    }
}

// Congratulates the trainee when they beat either their personal best or #1 overall.
void InstructorCoach::OnRecordBroken(bool isLeaderboardTop, const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);

    if (isLeaderboardTop) {
        Say("NEW #1 LEADERBOARD RECORD, " + name + "! You're on top of the club - keep pushing!",
            MOOD_PROUD,
            3.2f,
            true);
    } else {
        Say("NEW PERSONAL BEST, " + name + "! You just shattered your old record!",
            MOOD_PROUD,
            3.0f,
            true);
    }
}

// Reminds the player to finish reloading when they pull the trigger on an empty gun.
void InstructorCoach::OnDryFire() {
    Say("Empty chamber! Wait for the reload ring to finish before pulling the trigger.",
        MOOD_ALERT,
        2.0f,
        true);
}

// Announces the new weapon when the player switches guns live in Free Practice.
void InstructorCoach::OnWeaponSwitched(const Gun& gun, const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);
    Say("Switched to " + std::string(gun.name) + ", " + name + " (" + gun.roleTag +
            ") - feel out its spread and recoil.",
        MOOD_NEUTRAL,
        2.4f,
        true);
}

// ============================================================================
// Static Screen Guidance (Terms Screen, Armory, Evaluation Clipboard)
// ============================================================================

// Returns step-by-step guidance for the Safety Terms & Sign-In screen.
std::string InstructorCoach::TermsGuidance(int acceptedCount,
                                           bool hasName,
                                           const std::string& traineeName) {
    int remainingTerms = kTermCount - acceptedCount;

    if (acceptedCount == 0 && !hasName) {
        return "Welcome! I'm Instructor Aneeq. Check all 5 safety acknowledgments and enter your name so I can open your evaluation sheet.";
    }

    if (remainingTerms > 0) {
        std::string termWord = " acknowledgments";
        if (remainingTerms == 1) {
            termWord = " acknowledgment";
        }

        std::string nextStep = " and type your name below.";
        if (hasName) {
            nextStep = ", then hit Proceed to enter the Armory.";
        }

        return "Check the remaining " + std::to_string(remainingTerms) + termWord + nextStep;
    }

    if (!hasName) {
        return "All 5 safety terms accepted! Now click the Trainee Name box and type your name so I can sign you in.";
    }

    return "You're cleared for the Armory, " + DisplayTrainee(traineeName) +
           "! Click Proceed or press Enter to pick your weapon and drill.";
}

// Returns a combined weapon tip + drill summary for the Armory / Gun Vault screen.
std::string InstructorCoach::ArmoryGuidance(int gunIndex,
                                            DrillMode mode,
                                            bool infiniteAmmo,
                                            const std::string& traineeName) {
    static const char* const kGunTips[kGunCount] = {
        "P9 Sidearm is calm and accurate - ideal if you want crisp bullseyes with forgiving recoil.",
        "SMG-9 fires blazing fast - hold left-click in short bursts so spread stays inside the rings.",
        "AR-7 Carbine balances speed and a 1.1x multiplier - watch recoil climb on sustained fire.",
        "SG-12 Scatter fires 5 pellets per pull - center it on moving targets and reload early.",
        "MK-2 DMR doubles every hit (2.0x) - slow down, aim for red bullseyes, and rack up points fast.",
        "JF-40 Revolver hits for 2.5x points with 6 rounds - every precise bullseye pays off huge."
    };

    static const char* const kModeNotes[DRILL_COUNT] = {
        "Evaluation: 60s, 500 pts to pass.",
        "Rapid Drill: 60s high tempo, 250 pts to pass.",
        "Precision: 90s compact targets, 400 pts to pass.",
        "Gun Game: 75s, starts P9 & auto-upgrades every 4 kills!",
        "Survival: 3 lives, kills add time, escapes cost a life!",
        "Free Practice: untimed warm-up, press 1-6 live."
    };

    int safeGunIndex = ClampInt(gunIndex, 0, kGunCount - 1);
    int safeModeIndex = ClampInt(static_cast<int>(mode), 0, DRILL_COUNT - 1);

    std::string ammoSuffix = " (R / RMB: Active Reload)";
    if (infiniteAmmo) {
        ammoSuffix = " (Infinite Ammo)";
    }

    return DisplayTrainee(traineeName) + ": " + kGunTips[safeGunIndex] + "  |  " +
           kModeNotes[safeModeIndex] + ammoSuffix;
}

// Writes a personalized end-of-session coaching note for the Evaluation Clipboard.
std::string InstructorCoach::DebriefNote(const Session& session, const std::string& traineeName) {
    std::string name = DisplayTrainee(traineeName);

    if (session.ShotsFired() == 0) {
        return name + ", no shots were logged. Step back to the line and fire when targets drop.";
    }

    const char* rank = DetermineRank(session.TotalPoints(), session.PassScore());
    float accuracy = session.Accuracy();

    // Check standout special situations first.
    if (session.HostageHits() >= 2 && !session.IsPassed()) {
        return "Watch target ID, " + name + " - " + std::to_string(session.HostageHits()) +
               " NO-SHOOT penalties cost you points and combo.";
    }

    if (session.IsGunGame() && session.GunGameMasteries() > 0) {
        return "Mastered the full 6-gun arsenal " + std::to_string(session.GunGameMasteries()) +
               "x, " + name + "! Elite weapon adaptability.";
    }

    if (session.IsSurvival() && session.SurvivalWave() >= 3 && session.IsPassed()) {
        return "Survived to Wave " + std::to_string(session.SurvivalWave()) + ", " + name +
               "! Clutch nerves under time pressure.";
    }

    // Passing debriefs highlight the trainee's strongest area.
    if (session.IsPassed()) {
        if (std::strcmp(rank, "Expert") == 0 && accuracy >= 75.0f) {
            return "Outstanding work, " + name + "! Expert-grade control - you owned that lane.";
        }

        if (session.PerfectReloads() >= 2) {
            return "Sharp qualification, " + name + "! Those " +
                   std::to_string(session.PerfectReloads()) +
                   " perfect reloads kept your tempo blazing.";
        }

        if (accuracy >= 80.0f) {
            int roundedAccuracy = static_cast<int>(accuracy);
            return "Passed with sharp " + std::to_string(roundedAccuracy) + "% accuracy, " +
                   name + ". Now chase those gold bonus targets!";
        }

        return "Solid qualification, " + name + "! Tighten recoil timing to push accuracy even higher.";
    }

    // Non-passing debriefs give one clear tip for the next attempt.
    if (accuracy < 55.0f) {
        return "Good effort, " + name + ". Slow down - wait for the green reticle before firing to boost hits.";
    }

    if (session.BestStreak() < 5) {
        return "Close run, " + name + "! Chain hits for Combo x2.5 and use headshots to 1-tap armored targets.";
    }

    return "Nice accuracy, " + name + "! Use Active Reloads and hunt armored/gold targets to clear the score.";
}

}  // namespace sr
