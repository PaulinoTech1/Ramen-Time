#include "gameplay/session.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
  ++gChecks;
  if (!ok) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    std::exit(1);
  }
}

int main() {
  // 1. Lake east gate / Brine Matriarch overlap resolved
  {
    const auto& lake = kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)];
    const float dx = kLakeShallowsX - lake.eastGateX;
    const float dz = kLakeShallowsZ - 0.f;
    const float d2 = dx * dx + dz * dz;
    const float clearance = 2.f + kGateTriggerRadius;
    require(d2 > clearance * clearance, "Brine Matriarch interaction circle clears the Lake east gate");
    require(validWorldDefinitions(), "world definitions remain valid after Lake gate fix");
  }

  // 2. Explicit Egg Scatter Encounter Rule: ONLY OpeningTutorial uses floor scatter
  {
    require(encounterUsesFloorEggScatter(EncounterKind::OpeningTutorial), "OpeningTutorial is the sole floor-egg-scatter encounter");
    require(!encounterUsesFloorEggScatter(EncounterKind::CampaignGolden), "CampaignGolden uses themed supply racks, not floor scatter");
    require(!encounterUsesFloorEggScatter(EncounterKind::GoldenRematch), "GoldenRematch has no floor scatter");
    require(!encounterUsesFloorEggScatter(EncounterKind::RegionalBoss), "RegionalBoss venues have no floor scatter");
    require(!encounterUsesFloorEggScatter(EncounterKind::SusanoBoss), "SusanoBoss arena has no floor scatter");
    require(!encounterUsesFloorEggScatter(EncounterKind::BossSuitePreview), "BossSuitePreview has no floor scatter");
    for (int b = 0; b < kBossCount; ++b) {
      const char* theme = encounterSupplyTheme(static_cast<BossId>(b));
      require(theme != nullptr && std::strlen(theme) > 8, "every boss has a themed egg supply label");
    }
  }

  // 3. All 19 Boss Arenas have unique shapes, architectural structures, audio cues & 1/4/12-player scaling
  {
    std::set<int> shapes;
    std::set<std::string> cues;
    for (int b = 0; b < kBossCount; ++b) {
      const auto id = static_cast<BossId>(b);
      const auto& spec = bossArenaSpec(id);
      require(spec.id == id, "BossArenaSpec id matches BossId");
      require(spec.venueTitle != nullptr && std::strlen(spec.venueTitle) > 5, "boss arena has a venue title");
      require(spec.structureCount == 4, "boss arena has 4 authored architectural landmarks/lanes");
      shapes.insert(static_cast<int>(spec.shape));
      cues.insert(spec.signatureCueId);
    }
    require(shapes.size() == static_cast<std::size_t>(kBossCount), "all 19 bosses have distinct ArenaShapes");
    require(cues.size() == static_cast<std::size_t>(kBossCount), "all 19 bosses have unique learnable audio cue IDs");
    require(arenaSafeLaneScale(1) == 1.00f && arenaSafeLaneScale(4) > 1.0f && arenaSafeLaneScale(12) > arenaSafeLaneScale(4),
            "safe-lane scaling adapts cleanly across 1, 4, and 12 players");
  }

  // 4. Practice Rooster playable 5-step tutorial boss (solo + co-op + retry + skip + separate from Golden/seals)
  {
    Session s;
    s.tutorialBoss.start();
    require(s.tutorialBoss.active && s.tutorialBoss.step == TutorialStep::MoveAndFace, "tutorial starts at MoveAndFace");
    require(PracticeRoosterTutorial::usesFloorEggScatter(), "Practice Rooster uses floor egg scatter");
    std::array<Input, 12> in{};
    in[0].connected = true;

    auto acknowledge=[&]() {
      require(s.tutorialBoss.awaitingConfirm,"completed Rooster action waits for Confirm");
      std::array<Input,12> confirm{};
      confirm[0].connected=true;
      s.tutorialBoss.tick(confirm,1u,s.arena);
      confirm[0].interact=true;
      return s.tutorialBoss.tick(confirm,1u,s.arena);
    };

    // Step 1: Move and face (requires real movement distance + dwell gate, never 1-tick drift)
    in[0].x = 0.9f;
    s.tutorialBoss.tick(in, 1u, s.arena);
    require(s.tutorialBoss.step == TutorialStep::MoveAndFace, "1 tick of stick tilt never skips MoveAndFace");
    for (int t = 0; t < 40 && s.tutorialBoss.step == TutorialStep::MoveAndFace; ++t) {
      s.tutorialBoss.tick(in, 1u, s.arena);
    }
    acknowledge();
    require(s.tutorialBoss.step == TutorialStep::CollectAndThrow, "sustained walking advances tutorial to CollectAndThrow");
    require(s.tutorialBoss.lastStepActor == 0, "Step 1 attributes P1 (June)");

    // Step 2: Collect and throw (requires real egg hit, never advances on empty air-ball R1 press)
    in[0].x = 0.f; in[0].fire = true;
    s.tutorialBoss.tick(in, 1u, s.arena);
    require(s.tutorialBoss.step == TutorialStep::CollectAndThrow, "missed R1 press never advances CollectAndThrow");
    in[0].fire = false;
    s.arena.eggs[0] = {s.tutorialBoss.bossX, s.tutorialBoss.bossZ + 0.35f, 0.f, -12.f, 0.f, 0, true, 10, 0.9f, 0.5f, false, false};
    s.tutorialBoss.tick(in, 1u, s.arena);
    acknowledge();
    require(s.tutorialBoss.step == TutorialStep::ReadTelegraph, "landing an egg hit advances tutorial to ReadTelegraph");

    // Step 3: Read telegraph (requires real dodge during rattle window, never auto-completes on timeout)
    for (int t = 0; t < 16; ++t) s.tutorialBoss.tick(in, 1u, s.arena);
    in[0].dodge = true;
    s.tutorialBoss.tick(in, 1u, s.arena);
    acknowledge();
    require(s.tutorialBoss.step == TutorialStep::HelpOrRecover, "dodging rattle telegraph advances tutorial to HelpOrRecover");

    // Step 4: Help or self-recover (hold Guard in solo)
    in[0].dodge = false;
    s.tutorialBoss.tick(in, 1u, s.arena); // release
    in[0].guard = true;
    for (int t = 0; t < 25 && s.tutorialBoss.step == TutorialStep::HelpOrRecover; ++t) {
      s.tutorialBoss.tick(in, 1u, s.arena);
    }
    acknowledge();
    require(s.tutorialBoss.step == TutorialStep::WinAndContinue, "holding Guard advances solo tutorial to WinAndContinue");

    // Step 5: Finish Practice Rooster with real egg hits (missed R1 presses deal 0 damage)
    in[0].guard = false;
    const int hpBeforeMiss = s.tutorialBoss.bossHp;
    in[0].fire = true;
    s.tutorialBoss.tick(in, 1u, s.arena);
    require(s.tutorialBoss.bossHp == hpBeforeMiss, "missed throws subtract zero HP in WinAndContinue");
    in[0].fire = false;
    bool finished = false;
    for (int hit = 0; hit < 6 && !s.tutorialBoss.awaitingConfirm; ++hit) {
      s.arena.eggs[0] = {s.tutorialBoss.bossX, s.tutorialBoss.bossZ + 0.35f, 0.f, -12.f, 0.f, 0, true, 20, 0.9f, 0.5f, true, false};
      finished = s.tutorialBoss.tick(in, 1u, s.arena);
    }
    finished=acknowledge();
    require(finished && s.tutorialBoss.completed && !s.tutorialBoss.active, "defeating Practice Rooster completes tutorial");
    require(!s.progress.openingVictory && sealCount(s.bossProgress) == 0,
            "tutorial completion stays strictly separate from Golden Chicken victory and regional seals");

    // Quick retry & deliberate non-accidental skip (L1 + L2, never Charge/R2!)
    s.tutorialBoss.retry();
    require(s.tutorialBoss.active && s.tutorialBoss.step == TutorialStep::MoveAndFace, "retry resets tutorial cleanly");
    std::array<Input, 12> chargeIn{}; chargeIn[0].connected = true; chargeIn[0].charge = true;
    for (int t = 0; t < 120; ++t) s.tutorialBoss.tick(chargeIn, 1u, s.arena);
    require(s.tutorialBoss.active && !s.tutorialBoss.skipped, "holding Charge (R2) never accidentally skips tutorial");

    std::array<Input, 12> idleIn{}; idleIn[0].connected = true;
    s.tutorialBoss.tick(idleIn, 1u, s.arena);
    std::array<Input, 12> skipIn{}; skipIn[0].connected = true; skipIn[0].guard = true; skipIn[0].aimHold = true;
    bool skipped = false;
    for (int t = 0; t < kPracticeRoosterSkipHoldTicks; ++t) skipped = s.tutorialBoss.tick(skipIn, 1u, s.arena);
    require(skipped && s.tutorialBoss.skipped && s.tutorialBoss.completed, "deliberate L1+L2 hold skips tutorial");
  }

  // 5. Social Co-op Actions: Help Up & Cover, Share a Supply, Set Up a Teammate, and Town Regroup (1..12 players)
  {
    CoopActionState coop;
    Arena a = makeOpeningFight();
    const unsigned p12 = (1u << 12) - 1u;
    a.setPresence(p12);
    // Help Up & Cover
    a.players[0].x = 0.f; a.players[0].z = 0.f; a.players[0].health = 100;
    a.players[1].x = 1.2f; a.players[1].z = 0.f; a.players[1].health = 0;
    a.players[2].x = 1.8f; a.players[2].z = 0.f; a.players[2].health = 0;
    require(coop.nearestDownedTeammate(a, p12, 0) == 1, "Help Up deterministically picks nearest downed teammate");
    require(coop.applyReviveCover(a, p12, 0) && coop.hasReviveCover(0) && coop.hasReviveCover(1),
            "Help Up grants protective cover window to helper and target");

    // Share a Supply (deliberate Guard + Interact)
    a.players[0].inventory = 2;
    a.players[3].x = 1.0f; a.players[3].z = 0.5f; a.players[3].health = 100; a.players[3].inventory = 0;
    require(coop.tryShareEgg(a, p12, 0, false, true) == -1, "normal Interact alone never accidentally shares an egg");
    require(coop.tryShareEgg(a, p12, 0, true, true) == 3, "deliberate Guard+Interact shares egg to needy teammate");
    require(a.players[0].inventory == 1 && a.players[3].inventory == 1, "egg inventory updates cleanly on both sides");

    // Set Up a Teammate
    coop.triggerSetupOpening(0);
    require(coop.applySetupBonusDamage(0, 40) == 40, "creator does not consume own team setup opening");
    require(coop.applySetupBonusDamage(3, 40) == 50, "teammate gets +25% bonus damage from setup opening");

    // Town Regroup at 12 players
    DistrictWorld w;
    w.enter(p12);
    w.walkers[0] = {4.f, 4.f};
    w.walkers[11] = {-6.f, -7.f};
    require(coop.regroupPartyToLeader(w, p12, 0), "town regroup gathers separated 12-player party to leader");
    require(std::abs(w.walkers[11].x - 4.f) <= 2.5f && std::abs(w.walkers[11].z - 4.f) <= 4.0f,
            "straggler at slot 11 regroups cleanly near leader");
  }

  std::printf("overhaul_contract_tests: %d checks passed\n", gChecks);
  return 0;
}
