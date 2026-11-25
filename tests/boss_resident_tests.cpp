// Renderer R4 contract: the GPU-resident Golden Chicken (gameplay/boss_resident.h).
// For every rendered phase, wind-up and enrage state, and a sweep of ticks,
// heights, facings, hit flashes and cutscene offsets, the tagged canonical
// model posed by the CPU twin of the shader must reproduce the real per-frame
// build (buildTransitionChickenModel), part for part and vertex for vertex.
// This is the same check the renderer runs once per visual state before it
// trusts the resident model, swept here over the whole state space, so a
// change to the builders' part layout fails here first. Host CPU only.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "gameplay/boss_resident.h"
namespace {
int checks = 0;
void require(bool v, const char *what) {
  ++checks;
  if (!v) {
    std::printf("FAIL: %s\n", what);
    std::exit(1);
  }
}
} // namespace
int main() {
  using namespace ramen;
  // The boundaries the pose depends on: tick wrap (flap %120, flame bob %40,
  // sway %60), the flap amplitude switch at height .1, the leg lift at .22,
  // degenerate and non-finite facings, a clamped flash, the cutscene sink.
  // (A one-off wider sweep, 10 ticks x 7 heights x 6 facings x 4 flashes x 2
  // offsets, also matched; it takes ~17 s, too slow for the gate.)
  const int ticksList[] = {0, 7, 59, 600, 1237};
  const float heights[] = {0.f, .11f, .22f, 1.4f};
  const float dirs[][2] = {{0.f, 1.f}, {-.6f, -.8f}, {0.f, 0.f}, {NAN, 1.f}};
  const float flashes[] = {0.f, .4f, 2.f};
  const float offsets[] = {0.f, -1.25f};
  int states = 0, poses = 0;
  for (int phase = 1; phase <= 3; phase++)
    for (int stateIndex = 0; stateIndex < 3; stateIndex++)
      for (int enraged = 0; enraged < 2; enraged++)
        for (int raised = 0; raised < 2; raised++) {
          GoldenChicken boss;
          boss.phase = phase;
          boss.state = stateIndex == 0 ? BossState::Execute : stateIndex == 1 ? BossState::Telegraph : BossState::Approach;
          boss.enraged = enraged != 0;
          boss.x = 1.75f;
          boss.z = -2.5f;
          require(bossResidentEligible(boss, phase), "sculpted phases without stars are eligible");
          const auto key = bossResidentKey(boss, phase, raised != 0);
          require(key.index() >= 0 && key.index() < kBossResidentKeys, "key index in range");
          const Model canonical = bossCanonicalModel(boss, 400, 600, phase, raised != 0);
          require(canonical.parts.size() == bossResidentPartCount(phase, boss.enraged), "canonical model has the documented part layout");
          const Model tagged = bossTaggedModel(canonical, phase);
          ++states;
          for (int ticks : ticksList)
            for (float h : heights)
              for (const auto &d : dirs)
                for (float flash : flashes)
                  for (float yOff : offsets) {
                    GoldenChicken frame = boss;
                    frame.height = h;
                    frame.directionX = d[0];
                    frame.directionZ = d[1];
                    const Model real = buildTransitionChickenModel(frame, 400, ticks, flash, 600, phase, raised != 0, yOff);
                    const auto pose = bossResidentPose(frame, ticks, flash, yOff, phase);
                    require(bossResidentKey(frame, phase, raised != 0) == key, "pose-only changes keep the visual state");
                    require(bossResidentMatches(real, tagged, pose), "resident pose reproduces the real build");
                    ++poses;
                  }
        }
  // The decomposition is not blind: a wrong pose is rejected.
  {
    GoldenChicken boss;
    boss.phase = 2;
    boss.height = .5f;
    const Model tagged = bossTaggedModel(bossCanonicalModel(boss, 400, 600, 2, false), 2);
    const Model real = buildTransitionChickenModel(boss, 400, 33, .5f, 600, 2, false, 0.f);
    auto pose = bossResidentPose(boss, 33, .5f, 0.f, 2);
    require(bossResidentMatches(real, tagged, pose), "baseline pose matches");
    auto wrong = pose;
    wrong.b[1] += .01f; // outer-wing flap off by 1 cm
    require(!bossResidentMatches(real, tagged, wrong), "a wrong flap is rejected");
    wrong = pose;
    wrong.flame[4] += .01f; // one flame's bob off by 1 cm
    require(!bossResidentMatches(real, tagged, wrong), "a wrong flame bob is rejected");
    wrong = pose;
    wrong.b[3] = 0.f; // hit flash dropped
    require(!bossResidentMatches(real, tagged, wrong), "a dropped hit flash is rejected");
    require(!bossResidentMatches(real, bossTaggedModel(bossCanonicalModel(boss, 400, 600, 1, false), 1), pose), "another phase's layout is rejected");
  }
  // Out of scope: the self-stun stars orbit in world space, so they stay on the per-frame path.
  {
    GoldenChicken boss;
    boss.selfStunned = true;
    require(!bossResidentEligible(boss, 1), "self-stunned boss draws the per-frame way");
    require(!bossResidentEligible(GoldenChicken{}, 0) && !bossResidentEligible(GoldenChicken{}, 4), "unknown phases draw the per-frame way");
  }
  std::printf("boss_resident: %d visual states x %d poses matched, %d checks passed\n", states, poses / states, checks);
  return 0;
}
