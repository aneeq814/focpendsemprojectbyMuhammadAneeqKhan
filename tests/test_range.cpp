#include "range_model.hpp"

#include <cmath>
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
        hs.Start(DrillMode::Evaluation, kGuns[0], 7u);  // P9 Sidearm (1.0x)
        Target& t = hs.TargetsMut()[0];
        t = Target{};
        t.active = true;
        t.isBonus = false;
        t.x = 640.0f;
        t.y = 360.0f;
        t.radius = 50.0f;
        t.maxLifetime = 4.5f;
        t.timeRemaining = 4.0f;
        const float headRedDotY = t.y - 1.578f * t.radius;
        CHECK(IsInsideHeadshotZone(t, t.x, headRedDotY));
        CHECK(IsInsideTargetHitbox(t, t.x, headRedDotY));
        CHECK(!IsInsideHeadshotZone(t, t.x + 25.0f, headRedDotY));
        CHECK(!IsInsideHeadshotZone(t, t.x, t.y));
        CHECK(hs.RecordImpact(kGuns[0], t.x, headRedDotY));
        CHECK(hs.Hits() == 1);
        CHECK(hs.Headshots() == 1);
        CHECK(hs.TotalPoints() == 10);
        CHECK(!hs.Shots().empty() && hs.Shots().back().isHeadshot);
    }

    // 2. Magazine, reload, and recoil
    Session s;
    s.Start(DrillMode::Evaluation, kGuns[5], 42u);  // JF-40 Revolver (6 rounds)
    CHECK(s.TimeLeft() == 60.0f);
    CHECK(s.AmmoInMag() == 6);
    for (int i = 0; i < 6; ++i) {
        s.SetFireCooldownForTest(0.0f);
        auto out = s.Trigger(kGuns[5], 640.0f, 360.0f, true, true);
        CHECK(out.fired);
    }
    CHECK(s.AmmoInMag() == 0);
    CHECK(s.IsReloading());
    s.Update(2.0f, kGuns[5]);
    CHECK(!s.IsReloading());
    CHECK(s.AmmoInMag() == 6);

    // 3. Deadline-first rule
    s.Start(DrillMode::RapidDrill, kGuns[0], 99u);
    s.SetTimeLeftForTest(0.01f);
    auto ev = s.Update(0.02f, kGuns[0]);
    CHECK(ev.sessionEnded);
    CHECK(s.IsFinished());
    CHECK(s.TimeLeft() == 0.0f);

    // 4. History & ranks
    RunHistory h;
    h.Append(500);
    h.Append(1200);
    CHECK(h.Count() == 2);
    CHECK(h.PersonalBestScore() == 1200);
    CHECK(h.IsNewBest());
    CHECK(DetermineRank(1600) == "Expert");

    // 5. Save / Load persistence roundtrip
    CHECK(h.SaveToFile("/tmp/test_save.cfg", "Aneeq", true, false));
    RunHistory h2;
    std::string loadedName;
    bool loadedMuted = false;
    bool loadedSfx = true;
    CHECK(h2.LoadFromFile("/tmp/test_save.cfg", loadedName, loadedMuted, loadedSfx));
    CHECK(h2.PersonalBestScore() == 1200);
    CHECK(h2.Count() == 2);
    CHECK(loadedName == "Aneeq");
    CHECK(loadedMuted == true);
    CHECK(loadedSfx == false);

    std::cout << "C++20 range_tests: " << gAssertions << " assertions, " << gFailures << " failures\n";
    return gFailures ? 1 : 0;
}
