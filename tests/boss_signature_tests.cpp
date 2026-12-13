// RT-10 (Grok Bot, 2026-12-13): boss signature attacks, egg stacks, and
// the Boss Suite attack text.
#include "gameplay/arena_mechanics.h"
#include "gameplay/boss_encounter.h"
#include "gameplay/boss_signatures.h"
#include "gameplay/boss_suite.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <string>
using namespace ramen;
namespace {
int checks = 0;
void check(bool ok, const char* what, int line) {
  ++checks;
  if (!ok) { std::cerr << "boss_signature failure at line " << line << ": " << what << "\n"; std::exit(1); }
}
}  // namespace
#define REQUIRE(x) check((x), #x, __LINE__)

static bool inside(const ArenaHazardZone& z, float x, float y) { return std::fabs(x - z.x) <= z.hx && std::fabs(y - z.z) <= z.hz; }
static std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }

int main() {
  // 1. Table: every boss, three named attacks, a named hazard, words only.
  std::set<std::string> hazards;
  const char* colours[] = {"red", "green", "amber", "yellow", "blue", "orange", "purple", "pink", "colour", "color"};
  for (int i = 0; i < kBossCount; ++i) {
    const auto& s = bossSignature(static_cast<BossId>(i));
    REQUIRE(static_cast<int>(s.id) == i);
    REQUIRE(s.hazard && std::strlen(s.hazard) > 3);
    REQUIRE(std::strlen(s.hazardLine) > 10 && std::strlen(s.hazardLine) <= 110);
    hazards.insert(s.hazard);
    std::string all = std::string(s.hazard) + " " + s.hazardLine;
    for (int a = 0; a < 3; ++a) {
      REQUIRE(std::strlen(s.attacks[static_cast<std::size_t>(a)]) > 2);
      REQUIRE(std::strlen(s.lines[static_cast<std::size_t>(a)]) > 10 && std::strlen(s.lines[static_cast<std::size_t>(a)]) <= 110);
      all += std::string(" ") + s.lines[static_cast<std::size_t>(a)]; // descriptions only: "Red Tape" is a name, not a cue
    }
    const std::string l = " " + lower(all) + " ";
    for (const char* c : colours) REQUIRE(l.find(std::string(" ") + c + " ") == std::string::npos);
  }
  REQUIRE(static_cast<int>(hazards.size()) == kBossCount);

  // 2. Arena hazards: deterministic, telegraph before active, active zones
  // were telegraphed, always a large safe floor, and distinct per boss.
  std::set<std::string> fingerprints;
  for (int i = 0; i < kBossCount; ++i) {
    const BossId id = static_cast<BossId>(i);
    std::string fp;
    for (std::uint64_t cyc = 0; cyc < 6; ++cyc) {
      bool sawTele = false, sawActive = false;
      std::array<ArenaHazardZone, 4> tele{}; int teleN = 0;
      for (std::uint64_t t = cyc * 240; t < cyc * 240 + 240; ++t) {
        const auto a = evaluateArenaMechanics(id, t), b = evaluateArenaMechanics(id, t);
        REQUIRE(a.zoneCount == b.zoneCount);
        for (int z = 0; z < a.zoneCount; ++z) REQUIRE(a.zones[z].x == b.zones[z].x && a.zones[z].phase == b.zones[z].phase);
        bool active = false;
        for (int z = 0; z < a.zoneCount; ++z) {
          if (a.zones[z].phase == ArenaHazardPhase::Telegraph) { sawTele = true; if (!sawActive && teleN < 4 && t % 240 == 160) tele[teleN++] = a.zones[z]; }
          if (a.zones[z].phase == ArenaHazardPhase::Active) active = true;
        }
        if (active) {
          if (id != BossId::KettleWarden && id != BossId::RailConductor) REQUIRE(sawTele); // Kettle/Rail run 180/210-tick cycles; checked below
          sawActive = true;
          // Safe floor: at least 40% of the player box is outside every active zone.
          int free = 0, total = 0;
          for (float x = -6.75f; x <= 6.75f; x += .5f) for (float y = -4.25f; y <= 4.75f; y += .5f) {
            ++total; bool hit = false;
            for (int z = 0; z < a.zoneCount; ++z) if (a.zones[z].phase == ArenaHazardPhase::Active && inside(a.zones[z], x, y)) hit = true;
            if (!hit) ++free;
          }
          REQUIRE(free * 10 >= total * 4);
          // The active zone's centre lies in a telegraphed zone of this cycle (moving hazards stay in their lane).
          if (teleN > 0) for (int z = 0; z < a.zoneCount; ++z) {
            bool in = false; for (int q = 0; q < teleN; ++q) if (inside(tele[q], a.zones[z].x, a.zones[z].z)) in = true;
            REQUIRE(in);
          }
        }
      }
      if (id != BossId::KettleWarden && id != BossId::RailConductor) REQUIRE(sawTele && sawActive);
      const auto mid = evaluateArenaMechanics(id, cyc * 240 + 170);
      char buf[64];
      for (int z = 0; z < mid.zoneCount; ++z) { std::snprintf(buf, sizeof buf, "%.2f,%.2f,%.2f,%.2f;", mid.zones[z].x, mid.zones[z].z, mid.zones[z].hx, mid.zones[z].hz); fp += buf; }
      fp += "|";
    }
    fingerprints.insert(fp);
    // Telegraph lasts at least 45 ticks before any Active (fair dodge window), every cycle.
    int teleRun = 0; bool prevActive = false;
    for (std::uint64_t t = 0; t < 1440; ++t) {
      const auto s = evaluateArenaMechanics(id, t);
      bool tele = false, act = false;
      for (int z = 0; z < s.zoneCount; ++z) { tele |= s.zones[z].phase == ArenaHazardPhase::Telegraph; act |= s.zones[z].phase == ArenaHazardPhase::Active; }
      if (act && !prevActive) REQUIRE(teleRun >= 45);
      if (tele) ++teleRun; else if (!act) teleRun = 0;
      prevActive = act;
    }
  }
  REQUIRE(static_cast<int>(fingerprints.size()) == kBossCount);
  // Express Train and Rolling Pork Log actually move during Active.
  REQUIRE(evaluateArenaMechanics(BossId::RailConductor, 200).zones[0].x != evaluateArenaMechanics(BossId::RailConductor, 230).zones[0].x);
  REQUIRE(evaluateArenaMechanics(BossId::ChashuEmperor, 200).zones[0].x != evaluateArenaMechanics(BossId::ChashuEmperor, 230).zones[0].x);
  // Shelter: every boss has a spot hugging cover that its hazard cannot chip.
  for (int i = 0; i < kBossCount; ++i) {
    bool any = false;
    for (float x = -6.75f; x <= 6.75f && !any; x += .25f) for (float y = -4.25f; y <= 4.75f && !any; y += .25f) any = arenaCoverShelters(static_cast<BossId>(i), x, y);
    REQUIRE(any || static_cast<BossId>(i) == BossId::GoldenChicken);
  }

  // 3. Egg stacks: +5 per interaction with cap handling, every fight type.
  {
    Arena a(true); // the opening (and Boss Suite opening) combat arena
    a.setPresence(1);
    std::array<Input, 12> in{}; in[0].connected = true; in[0].collect = true;
    auto& p = a.players[0]; p.x = Arena::supplyX(0); p.z = Arena::supplyZ(0); p.inventory = 0; p.refillTicks = 0;
    a.step(in);
    REQUIRE(p.inventory == 5 && p.lastPickupDelta == 5);
    p.inventory = 21; p.refillTicks = 0; a.step(in);
    REQUIRE(p.inventory == 24 && p.lastPickupDelta == 3); // takes what fits; the rest stays in the stack
    p.refillTicks = 0; a.step(in);
    REQUIRE(p.inventory == 24); // full: nothing taken
  }
  {
    RegionalBossEncounter<KettleWarden> e(BossId::KettleWarden, 1); // regional fights and Boss Suite encounters
    e.boss.state = BossState::Recovery; e.boss.timer = 100000;
    std::array<Input, 12> in{}; in[0].connected = true;
    auto& p = e.arena.players[0]; p.x = Arena::supplyX(0); p.z = Arena::supplyZ(0); p.inventory = 0; p.pickupCooldown = 0;
    e.step(in);
    REQUIRE(p.inventory == 5 && p.lastPickupDelta == 5);
    p.inventory = 6; p.pickupCooldown = 0; e.step(in);
    REQUIRE(p.inventory == 8 && p.lastPickupDelta == 2);
  }

  // 4. Boss Suite text: the highlighted boss's attacks, and the loadout card's lines.
  {
    BossSuite s; s.lastHost = 0;
    for (int row = 0; row < kSuiteRowCount; ++row) {
      s.selection = row;
      const std::string t = s.selectText();
      const auto& sig = bossSignature(suiteRowBoss(row));
      REQUIRE(t.find(std::string("Attacks: ") + sig.attacks[0]) != std::string::npos);
      REQUIRE(t.find(std::string("Arena: ") + sig.hazard) != std::string::npos);
      REQUIRE(t.find("Attacks:") < t.find("> "));
    }
    s.pendingBoss = BossId::RailConductor; s.kitPresent = 1u; s.kitConnected = 1u;
    std::string card = s.loadoutText();
    REQUIRE(card.find("Watch for:") != std::string::npos);
    REQUIRE(card.find("- Departure Window: ") != std::string::npos);
    REQUIRE(card.find("- Arena, Express Train: ") != std::string::npos);
    s.kitPresent = 0xFFFu; s.kitConnected = 0xFFFu;
    card = s.loadoutText();
    REQUIRE(card.find("Watch for:") == std::string::npos);
    REQUIRE(card.find("Attacks: Departure Window | Platform Transfer | Missed Connection | Arena: Express Train") != std::string::npos);
  }
  std::printf("boss_signature: %d checks passed\n", checks);
  return 0;
}
