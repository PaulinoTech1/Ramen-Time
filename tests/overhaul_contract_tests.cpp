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

    // Step 1: Move and face
    in[0].x = 0.8f;
    s.tutorialBoss.tick(in, 1u, s.arena);
    require(s.tutorialBoss.step == TutorialStep::CollectAndThrow, "moving advances tutorial to CollectAndThrow");

    // Step 2: Collect and throw
    in[0].x = 0.f; in[0].fire = true;
    s.tutorialBoss.tick(in, 1u, s.arena);
    require(s.tutorialBoss.step == TutorialStep::ReadTelegraph, "throwing advances tutorial to ReadTelegraph");

    // Step 3: Read telegraph (dodge)
    in[0].fire = false; in[0].dodge = true;
    s.tutorialBoss.tick(in, 1u, s.arena);
    require(s.tutorialBoss.step == TutorialStep::HelpOrRecover, "dodging advances tutorial to HelpOrRecover");

    // Step 4: Help or self-recover (guard in solo)
    in[0].dodge = false; in[0].guard = true;
    s.tutorialBoss.tick(in, 1u, s.arena);
    require(s.tutorialBoss.step == TutorialStep::WinAndContinue, "self-recover advances solo tutorial to WinAndContinue");

    // Step 5: Finish Practice Rooster
    in[0].guard = false; in[0].fire = true;
    bool finished = false;
    for (int t = 0; t < 20 && !finished; ++t) finished = s.tutorialBoss.tick(in, 1u, s.arena);
    require(finished && s.tutorialBoss.completed && !s.tutorialBoss.active, "defeating Practice Rooster completes tutorial");
    require(!s.progress.openingVictory && sealCount(s.bossProgress) == 0,
            "tutorial completion stays strictly separate from Golden Chicken victory and regional seals");

    // Quick retry & experienced-player skip
    s.tutorialBoss.retry();
    require(s.tutorialBoss.active && s.tutorialBoss.step == TutorialStep::MoveAndFace, "retry resets tutorial cleanly");
    std::array<Input, 12> skipIn{}; skipIn[0].connected = true; skipIn[0].charge = true;
    bool skipped = false;
    for (int t = 0; t < kPracticeRoosterSkipHoldTicks; ++t) skipped = s.tutorialBoss.tick(skipIn, 1u, s.arena);
    require(skipped && s.tutorialBoss.skipped && s.tutorialBoss.completed, "1s Charge hold skips tutorial for experienced players");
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
