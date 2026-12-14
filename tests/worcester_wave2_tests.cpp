#include "gameplay/session.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
  ++gChecks;
  if (!ok) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    std::exit(1);
  }
}

static void exploreIn(Session& s, AreaId area, unsigned presence = 1u) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena = makeOpeningFight();
  s.applyBuilds();
  s.arena.setPresence(presence);
  s.meal.beginFight();
  s.progress.result = RunResult::Victory;
  s.progress.openingVictory = true;
  s.world.enter(presence);
  s.world.area = area;
  s.world.visited |= (1u << static_cast<unsigned>(area));
  s.world.visits[static_cast<std::size_t>(area)] = std::max(1, s.world.visits[static_cast<std::size_t>(area)]);
  s.world.gateCooldown = 0;
  s.world.confirmHeld.fill(false);
}

int main() {
  // 1. Larger Worcester world (12 areas) + save/load round-trip
  require(kWorldAreas == 12, "world expanded to 12 Worcester areas");
  require(validWorldDefinitions(), "all 12 area definitions and gates are valid & bidirectional");
  {
    const auto r1 = mapRoute(AreaId::QuinsigamondLake, AreaId::ShrewsburyStreet);
    require(r1.path.size() == 2, "Quinsigamond Lake connects directly to Shrewsbury Street");
    const auto r2 = mapRoute(AreaId::WorcesterCommon, AreaId::ElmPark);
    require(r2.path.size() == 3 && r2.path[1] == AreaId::NorwichStreet, "RT-13 grid: Worcester Common reaches Elm Park via Norwich Street (Foster Street, then west)");
    DistrictWorld w;
    w.enter(1u);
    w.area = AreaId::ElmPark;
    w.visited |= (1u << static_cast<unsigned>(AreaId::ElmPark));
    w.visits[static_cast<std::size_t>(AreaId::ElmPark)] = 1;
    const std::string saved = saveWorld(w);
    DistrictWorld loaded;
    require(loadWorld(saved, loaded), "RTWORLD 8 save round-trips cleanly");
    require(loaded.area == AreaId::ElmPark && loaded.visits[static_cast<std::size_t>(AreaId::ElmPark)] == 1, "loaded world preserves ElmPark state");
  }
  {
    std::ostringstream payload;
    payload << "1 9 513 1 0 0 0 0 0 0 0 0 2"; // Version 7: Lake visit and ten counters.
    for (int i = 0; i < 12; ++i) payload << " 0 0";
    for (int i = 0; i < 12; ++i) payload << " 1";
    const std::string old = payload.str();
    DistrictWorld loaded;
    require(loadWorld("RTWORLD 7 " + std::to_string(mealHash(old)) + "\n" + old, loaded), "RTWORLD 7 saves still load");
    require(loaded.area == AreaId::QuinsigamondLake && loaded.visits[9] == 2 && loaded.visits[10] == 0 && loaded.visits[11] == 0, "migration preserves old visits and initializes the new districts");
  }

  // 2. Intuitive navigation & easier quests
  require(kWayfindingArrowSealLimit == kSealCount, "wayfinding arrow stays active through all 14 seals");
  // Playable path (2026-12-08): Wave 2 halved the branch clock without
  // moving the beats, so choices appeared before their own story (q8's at
  // visit 7, its beats at 10-12). Every choice now opens the visit after
  // its last beat; faster pacing has to move the beats with it.
  for (int q = 0; q < kQuestCount; ++q) {
   const QuestRecord* rec = questRecord(q);
   if (rec == nullptr || rec->kind != QuestKind::Story) continue;
   int lastBeat = 0;
   for (int st = 0; st < rec->stageCount; ++st) {
    const QuestStageDef* def = questStage(*rec, st);
    if (def != nullptr && def->advanceKind == StageAdvance::Visit) lastBeat = std::max(lastBeat, def->advanceParam);
   }
   require(storyBranchClock(q) == lastBeat + 1, "story quests: every beat is seen before the choice opens");
  }

  // 3. Boss intros AND outros for all 19 bosses
  for (int b = 0; b < kBossCount; ++b) {
    const auto id = static_cast<BossId>(b);
    const char* intro = bossIntroLine(id);
    const char* outro = bossOutroLine(id);
    require(intro != nullptr && std::strlen(intro) > 15 && std::strchr(intro, ':') != nullptr, "every boss has a voiced speaker-prefixed intro");
    require(outro != nullptr && std::strlen(outro) > 15 && std::strchr(outro, ':') != nullptr, "every boss has a voiced speaker-prefixed outro");
  }
  {
    Session s;
    exploreIn(s, AreaId::Canal);
    require(s.startRegionalFight(BossId::KettleWarden, 1u), "Kettle Warden fight starts");
    require(s.ambientText.find("The Kettle Warden:") == 0, "startRegionalFight sets boss intro line");
  }

  // 4. Ramen shops are real visitable Worcester counters (always open in new districts + liberated venues)
  {
    Session s;
    exploreIn(s, AreaId::ShrewsburyStreet);
    s.world.walkers[0] = {0.f, -2.5f}; // Restaurant Row Tasting Hall
    s.arena.players[0].health = 40;
    const int xpBefore = s.levels[0].xp;
    std::array<Input, 12> in{};
    in[0].connected = true;
    in[0].interact = true;
    s.step(in, 1u);
    require(s.arena.players[0].health > 40, "ordering at Shrewsbury Street Tasting Hall restores HP");
    require(s.levels[0].xp > xpBefore, "ordering at district ramen shop grants XP treat");
    require(s.ambientText.find("Chef Nino:") == 0, "ramen shop plays chef's character-voiced line");
  }
  {
    Session s;
    exploreIn(s, AreaId::Canal);
    s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
    s.world.walkers[0] = {5.f, -2.f}; // Liberated Pressure House -> Harding Street Pressure Kettle
    s.arena.players[0].health = 50;
    std::array<Input, 12> in{};
    in[0].connected = true;
    in[0].interact = true;
    s.step(in, 1u);
    require(s.arena.players[0].health > 50, "liberated Canal ramen shop serves bowls and heals party");
    require(s.ambientText.find("Chef Marco:") == 0, "liberated Canal shop plays Chef Marco's line");
  }

  // 5. Walking cats & dogs with non-blocking petting animation
  {
    Session s;
    exploreIn(s, AreaId::ElmPark);
    std::array<Input, 12> idle{};
    idle[0].connected = true;
    // Step 120 ticks so pets spawn and walk around
    for (int t = 0; t < 120; ++t) s.step(idle, 1u);
    require(s.streetPets.count == 3, "Elm Park spawns 3 neighborhood cats and dogs");
    const auto& pet0 = s.streetPets.pets[0];
    // Move player next to pet0 (away from gates & shops) and press Confirm to pet
    s.world.walkers[0] = {pet0.x + 0.5f, pet0.z};
    s.world.confirmHeld.fill(false);
    std::array<Input, 12> petPress = idle;
    petPress[0].interact = true;
    s.step(petPress, 1u);
    require(s.streetPets.pets[0].petAnimTicks == kPetAnimDurationTicks, "petting triggers 90-tick petting animation");
    require(s.streetPets.playerIsPetting(0), "playerIsPetting reports active petting animation");
    require(s.ambientText.find("You pet ") == 0, "petting shows affectionate ambient line");
    // Verify petting does NOT freeze player movement (non-disruptive!)
    const float startX = s.world.walkers[0].x;
    std::array<Input, 12> walkRight = idle;
    walkRight[0].x = 1.f;
    s.step(walkRight, 1u);
    require(s.world.walkers[0].x > startX, "player can walk away freely during petting animation (zero flow disruption)");
  }

  std::printf("worcester_wave2_tests: %d checks passed\n", gChecks);
  return 0;
}
