#include "range_model.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>

namespace {
int gAssertions = 0;
int gFailures = 0;

void Check(bool cond, const char* expr, int line) {
    ++gAssertions;
    if (!cond) {
        std::cerr << "FAIL line " << line << ": " << expr << "\n";
        ++gFailures;
    }
}
#define CHECK(c) Check((c), #c, __LINE__)
}  // namespace

int main() {
    using namespace sr;

    // 1. Ring scoring & point calculation
    CHECK(CalculateRingScore(0.0f, 50.0f) == 5);
    CHECK(CalculateRingScore(10.0f, 50.0f) == 5);
    CHECK(CalculateRingScore(10.01f, 50.0f) == 4);
    CHECK(CalculateRingScore(50.0f, 50.0f) == 1);
    CHECK(CalculateRingScore(50.01f, 50.0f) == 0);
    CHECK(CalculatePoints(5, true, 2.5f) == 38);
    CHECK(CalculatePoints(5, false, 1.0f, true) == 10);
    CHECK(CalculatePoints(5, true, 2.5f, true) == 75);

    // 1b. Headshot zone geometry & impact scoring
    {
        Session hs;
        hs.Start(DRILL_EVALUATION, kGuns[0], 7u);  // P9 Sidearm (1.0x)
        Target& t = hs.TargetsMut()[0];
        t = {};
        t.active = true;
        t.isBonus = false;
        t.x = 640.0f;
        t.y = 360.0f;
        t.radius = 50.0f;
        t.maxLifetime = 4.5f;
        t.timeRemaining = 4.0f;
        float headRedDotY = t.y - 1.578f * t.radius;
        CHECK(IsInsideHeadshotZone(t, t.x, headRedDotY));
        CHECK(IsInsideTargetHitbox(t, t.x, headRedDotY));
        CHECK(!IsInsideHeadshotZone(t, t.x + 25.0f, headRedDotY));
        CHECK(!IsInsideHeadshotZone(t, t.x, t.y));
        CHECK(hs.RecordImpact(kGuns[0], t.x, headRedDotY));
        CHECK(hs.Hits() == 1);
        CHECK(hs.Headshots() == 1);
        CHECK(hs.TotalPoints() == 10);
        CHECK(hs.ShotCount() == 1 && hs.Shots()[0].isHeadshot);
    }

    // 2. Magazine, reload, and recoil
    Session s;
    s.Start(DRILL_EVALUATION, kGuns[5], 42u);  // JF-40 Revolver (6 rounds)
    CHECK(s.TimeLeft() == 60.0f);
    CHECK(s.AmmoInMag() == 6);
    for (int i = 0; i < 6; ++i) {
        s.SetFireCooldownForTest(0.0f);
        TriggerOutcome out = s.Trigger(kGuns[5], 640.0f, 360.0f, true, true);
        CHECK(out.fired);
    }
    CHECK(s.AmmoInMag() == 0);
    CHECK(s.IsReloading());
    s.Update(2.0f, kGuns[5]);
    CHECK(!s.IsReloading());
    CHECK(s.AmmoInMag() == 6);

    // 3. Deadline-first rule
    s.Start(DRILL_RAPID, kGuns[0], 99u);
    s.SetTimeLeftForTest(0.01f);
    UpdateEvents ev = s.Update(0.02f, kGuns[0]);
    CHECK(ev.sessionEnded);
    CHECK(s.IsFinished());
    CHECK(s.TimeLeft() == 0.0f);

    // 4. History, Selection Sort & Ranks
    RunHistory h;
    h.Append(500);
    h.Append(1200);
    h.Append(850);
    CHECK(h.Count() == 3);
    CHECK(h.PersonalBestScore() == 1200);
    CHECK(!h.IsNewBest());
    int sorted[kHistoryLength];
    CHECK(h.GetSortedScoresDescending(sorted) == 3);
    CHECK(sorted[0] == 1200 && sorted[1] == 850 && sorted[2] == 500);
    CHECK(std::strcmp(DetermineRank(1600), "Expert") == 0);

    // 5. Recursion (AllTermsChecked) & 2x2 Matrix Rotation
    bool allTrue[kTermCount] = {true, true, true, true, true};
    bool oneFalse[kTermCount] = {true, true, false, true, true};
    CHECK(AllTermsChecked(allTrue));
    CHECK(!AllTermsChecked(oneFalse));

    float rot90[2][2];
    BuildRotationMatrix2D(90.0f, rot90);
    float rx = 0.0f, ry = 0.0f;
    MultiplyMatrix2x2Vec(rot90, 10.0f, 0.0f, rx, ry);
    CHECK(std::fabs(rx) < 0.001f && std::fabs(ry - 10.0f) < 0.001f);

    // 6. Leaderboard top-10 ranking, deduplication, and persistence roundtrip
    {
        RunHistory lb;
        CHECK(!lb.RecordLeaderboardScore("   ", 500));
        CHECK(!lb.RecordLeaderboardScore("ZeroScore", 0));
        CHECK(!lb.RecordLeaderboardScore("NegScore", -50));

        const char* names[12] = {
            "Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot",
            "Golf", "Hotel", "India", "Juliet", "Kilo", "Lima"
        };
        const int scores[12] = {
            500, 1200, 850, 1450, 900, 1100,
            700, 1600, 950, 600, 1350, 400
        };
        for (int i = 0; i < 12; ++i) lb.RecordLeaderboardScore(names[i], scores[i]);

        // Top 10 kept in descending order; Lima (400) and Alpha (500) dropped
        CHECK(lb.LeaderboardCount() == kLeaderboardSize);
        CHECK(lb.Leaderboard()[0].name == "Hotel" && lb.Leaderboard()[0].score == 1600);
        CHECK(lb.Leaderboard()[1].name == "Delta" && lb.Leaderboard()[1].score == 1450);
        CHECK(lb.Leaderboard()[2].name == "Kilo" && lb.Leaderboard()[2].score == 1350);
        CHECK(lb.Leaderboard()[9].name == "Juliet" && lb.Leaderboard()[9].score == 600);

        // Same player (case-insensitive): lower score ignored, higher score updates and re-ranks
        CHECK(!lb.RecordLeaderboardScore("hotel", 1000));
        CHECK(lb.Leaderboard()[0].score == 1600);
        CHECK(lb.RecordLeaderboardScore("juliet", 1750));
        CHECK(lb.Leaderboard()[0].name == "juliet" && lb.Leaderboard()[0].score == 1750);
        CHECK(lb.Leaderboard()[1].name == "Hotel" && lb.Leaderboard()[1].score == 1600);

        // Name with delimiter characters survives save/load roundtrip
        CHECK(lb.RecordLeaderboardScore("Aneeq | A=1,2", 1800));
        CHECK(lb.Leaderboard()[0].name == "Aneeq | A=1,2" && lb.Leaderboard()[0].score == 1800);

        const char* lbCfgPath = "test_leaderboard_roundtrip.cfg";
        CHECK(lb.SaveToFile(lbCfgPath, "Aneeq", false, true));
        RunHistory lbLoaded;
        std::string tmpName;
        bool tmpMuted = true, tmpSfx = false;
        CHECK(lbLoaded.LoadFromFile(lbCfgPath, tmpName, tmpMuted, tmpSfx));
        CHECK(lbLoaded.LeaderboardCount() == kLeaderboardSize);
        CHECK(lbLoaded.Leaderboard()[0].name == "Aneeq | A=1,2" && lbLoaded.Leaderboard()[0].score == 1800);
        CHECK(lbLoaded.Leaderboard()[1].name == "juliet" && lbLoaded.Leaderboard()[1].score == 1750);
        CHECK(lbLoaded.Leaderboard()[2].name == "Hotel" && lbLoaded.Leaderboard()[2].score == 1600);
        std::remove(lbCfgPath);
    }

    // 7. Save / Load persistence roundtrip (portable across Windows/Linux/macOS)
    const char* testCfgPath = "test_save_roundtrip.cfg";
    CHECK(h.SaveToFile(testCfgPath, "Aneeq", true, false));
    RunHistory h2;
    std::string loadedName;
    bool loadedMuted = false;
    bool loadedSfx = true;
    CHECK(h2.LoadFromFile(testCfgPath, loadedName, loadedMuted, loadedSfx));
    CHECK(h2.PersonalBestScore() == 1200);
    CHECK(h2.Count() == 3);
    CHECK(loadedName == "Aneeq");
    CHECK(loadedMuted == true);
    CHECK(loadedSfx == false);
    std::remove(testCfgPath);

    std::cout << "C++ range_tests: " << gAssertions << " assertions, " << gFailures << " failures\n";
    return gFailures ? 1 : 0;
}
