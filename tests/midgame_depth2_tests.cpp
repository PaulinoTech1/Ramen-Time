// Midgame depth pass 2 (autonomous run 2026-12-09): seals 4-10 as a
// journey. Measures the guard-aware route hops and walk time between
// consecutive seal venues, the boss-only level curve (opening 500 XP +
// bossVictoryXp per seal, progression V2 as production enables it), and
// open heal-shop coverage on every leg; drives archetype parties
// (aggressive solo, mixed 4P) through each midgame fight at the level a
// boss-only campaign arrives with, points unspent (the worst case).
// Gaps pinned here: level titles had zero production consumers, district
// shop / pet / tutorial heals capped at a flat 100 HP ignoring build
// maxHealth, the low-HP shop waypoint used an absolute 50 HP instead of
// the documented 50%, and unspent attribute points were named only in a
// 320-tick victory banner, never again.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "midgame_depth2 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
using Inputs = std::array<Input, 12>;

void skipToExploring(Session& s, unsigned presence) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.openingVictory = true;
  s.progress.result = RunResult::Victory;
  s.world.enter(presence);
}

// Compact archetype policy: same shapes as player_archetypes_tests
// (human cadence, aim error, seeded stochastic), fight frames only.
enum class Archetype { Aggressive, Support, Defensive, Stochastic };
struct Policy {
  Archetype kind;
  std::mt19937 rng;
  Input held{};
  int decisionTick{-100};
  Policy(Archetype k, std::uint32_t seed) : kind(k), rng(seed) {}
  Input frame(const Session& s, int i, int tick) {
    if (tick - decisionTick < 5) return held;
    decisionTick = tick;
    Input in{};
    in.connected = true;
    if (!s.regional.has_value()) { held = in; return held; }
    const auto& a = s.regional->arena();
    const auto& p = a.players[static_cast<std::size_t>(i)];
    const float px = p.x, pz = p.z, bx = a.boss.x, bz = a.boss.z;
    const float dx = bx - px, dz = bz - pz;
    const float dist = std::hypot(dx, dz);
    const float ux = dist > 0.01f ? dx / dist : 1.f;
    const float uz = dist > 0.01f ? dz / dist : 0.f;
    const bool telegraph = a.boss.state == BossState::Telegraph ||
                           a.boss.state == BossState::Execute;
    auto moveToward = [&](float tx, float tz, float speed) {
      const float ddx = tx - px, ddz = tz - pz;
      const float d = std::hypot(ddx, ddz);
      if (d > 0.3f) { in.x = ddx / d * speed; in.z = ddz / d * speed; }
    };
    auto aimAtBoss = [&](float errScale) {
      std::uniform_real_distribution<float> err(-errScale, errScale);
      const float e = err(rng);
      in.aimX = ux - uz * e;
      in.aimZ = uz + ux * e;
    };
    auto collectIfEmpty = [&]() {
      if (p.inventory > 0) return false;
      int best = -1; float bestD = 1e9f;
      const int piles = a.wideArena ? Arena::kSupplyCount : 8;
      for (int k = 0; k < piles; ++k) {
        const float d = std::hypot(Arena::supplyX(k) - px, Arena::supplyZ(k) - pz);
        if (d < bestD) { bestD = d; best = k; }
      }
      if (best >= 0) moveToward(Arena::supplyX(best), Arena::supplyZ(best), 1.f);
      if (a.nearSupply(px, pz)) in.collect = true;
      return true;
    };
    switch (kind) {
      case Archetype::Aggressive:
        if (!collectIfEmpty()) {
          if (dist > 2.6f) moveToward(bx, bz, 1.f);
          else { in.x = -uz * 0.4f; in.z = ux * 0.4f; }
          aimAtBoss(0.06f);
          if (p.inventory > 0) in.fire = (tick % 10 == 0);
          if (telegraph && dist < 2.f && (rng() % 3u) == 0) in.dodge = true;
        }
        break;
      case Archetype::Support: {
        float ax = px, az = pz; int worst = 100000;
        for (int j = 0; j < 12; ++j) {
          if (j == i) continue;
          const auto& q = a.players[static_cast<std::size_t>(j)];
          if (!q.present || q.health <= 0) continue;
          if (q.health < worst) { worst = q.health; ax = q.x; az = q.z; }
        }
        if (!collectIfEmpty()) {
          if (std::hypot(ax - px, az - pz) > 1.6f) moveToward(ax, az, 0.9f);
          aimAtBoss(0.08f);
          if (p.inventory > 0 && dist < 8.f) in.fire = (tick % 15 == 0);
          if (telegraph && dist < 3.f) in.guard = true;
        }
        break;
      }
      case Archetype::Defensive:
        if (p.health < 35 && dist < 7.f) {
          moveToward(px - ux * 4.f, pz - uz * 4.f, 1.f);
          if (telegraph) in.dodge = true;
        } else if (telegraph && dist < 4.5f) {
          in.guard = true;
          if ((rng() % 2u) == 0) { in.dodge = true; in.x = -uz; in.z = ux; }
        } else if (!collectIfEmpty()) {
          if (dist > 4.5f) moveToward(bx, bz, 0.8f);
          aimAtBoss(0.05f);
          if (p.inventory > 0 && !telegraph) in.fire = (tick % 10 == 0);
        }
        break;
      case Archetype::Stochastic: {
        std::uniform_real_distribution<float> u(0.f, 1.f);
        const float roll = u(rng);
        if (roll < 0.55f) {
          if (!collectIfEmpty() && dist > 3.4f) moveToward(bx, bz, 0.9f);
        } else if (roll < 0.75f) {
          std::uniform_real_distribution<float> a2(-1.f, 1.f);
          in.x = a2(rng); in.z = a2(rng);
        }
        aimAtBoss(0.12f);
        if (p.inventory > 0 && u(rng) < 0.35f) in.fire = true;
        if (telegraph && u(rng) < 0.4f) in.dodge = true;
        if (u(rng) < 0.08f) in.guard = true;
        break;
      }
    }
    held = in;
    return held;
  }
};

struct FightResult { int bossHpStart{}, bossHpEnd{}, partyHpEnd{}, ticks{}; bool resolved{}; };
FightResult runFight(BossId boss, const std::array<Archetype, 12>& kinds,
                     unsigned presence, int level, int budget, std::uint32_t seed) {
  auto s = std::make_unique<Session>();
  s->setSoloOptions(false, false);
  s->setProgressionV2(true);
  skipToExploring(*s, presence);
  for (int i = 0; i < 12; ++i) s->levels[static_cast<std::size_t>(i)].level = level;
  s->applyBuilds();
  require(s->startRegionalFight(boss, presence), "midgame archetype fight starts");
  s->regionalCinematicDoneThisFight = true;
  std::array<Policy, 12> policies = {
      Policy(kinds[0], seed), Policy(kinds[1], seed + 1), Policy(kinds[2], seed + 2),
      Policy(kinds[3], seed + 3), Policy(kinds[4], seed + 4), Policy(kinds[5], seed + 5),
      Policy(kinds[6], seed + 6), Policy(kinds[7], seed + 7), Policy(kinds[8], seed + 8),
      Policy(kinds[9], seed + 9), Policy(kinds[10], seed + 10), Policy(kinds[11], seed + 11)};
  FightResult r;
  r.bossHpStart = s->regional->bossHealth();
  r.bossHpEnd = r.bossHpStart;
  for (int t = 0; t < budget; ++t) {
    Inputs in{};
    for (int i = 0; i < 12; ++i)
      if ((presence & (1u << i)) != 0)
        in[static_cast<std::size_t>(i)] = policies[static_cast<std::size_t>(i)].frame(*s, i, t);
    s->step(in, presence);
    ++r.ticks;
    if (!s->regional.has_value()) { r.resolved = true; r.bossHpEnd = 0; break; }
    r.bossHpEnd = s->regional->bossHealth();
    r.partyHpEnd = 0;
    for (int i = 0; i < 12; ++i) {
      const auto& p = s->regional->arena().players[static_cast<std::size_t>(i)];
      require(std::isfinite(p.x) && std::isfinite(p.z), "midgame players stay finite");
      if ((presence & (1u << i)) != 0) r.partyHpEnd += std::max(0, p.health);
    }
  }
  return r;
}
}  // namespace

int main() {
  // --- Journey measurement: seals 1-14, pins on the midgame 4-10. ---
  // Expected hops (guard-aware route from the previous venue) and the
  // boss-only level on arrival, measured 2026-12-09 on main b5561e05.
  // RT-13 grid re-measure. Seal 2 grew from 3 to 5 hops: the Canal has
  // no south gate now and the Tonkotsu Titan holds its west gate, so the
  // leg to Portland runs Kelley - Shrewsbury - Lake - Market - Portland.
  const int kExpectedHops[14] = {1, 5, 3, 1, 2, 3, 1, 1, 3, 1, 2, 4, 1, 3};
  const int kExpectedLevel[14] = {3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 10, 10, 11};
  {
    Session s;
    s.setProgressionV2(true);
    s.progress.openingVictory = true;
    CharacterLevel c;
    addXp(c, bossVictoryXp(BossId::GoldenChicken, 0, true), false);  // opening 500
    AreaId cur = AreaId::Market;
    int seal = 0;
    for (const auto& def : kBossDefs) {
      if (std::string(def.tier) != "regional") continue;
      ++seal;
      const AreaId dest = bossMapArea(def.id);
      const auto route = objectiveRoute(cur, dest, s.bossProgress);
      require(route.path.size() >= 1, "every seal leg routes");
      const int hops = static_cast<int>(route.path.size()) - 1;
      require(hops == kExpectedHops[seal - 1], "seal leg hop count pinned");
      require(c.level == kExpectedLevel[seal - 1], "boss-only level on arrival pinned");
      require(!route.usesGuardedHop, "no seal leg forces a guarded hop");
      // Heal-stop coverage: an open district shop on the route (the
      // destination venue's own shop is shut until its boss falls, so
      // it only counts when its required boss is already beaten).
      bool healOnRoute = false;
      for (const AreaId a : route.path)
        for (const auto& sh : kDistrictRamenShops) {
          if (sh.area != a) continue;
          if (sh.requiredBoss == BossId::Count ||
              s.bossProgress.bosses[static_cast<std::size_t>(sh.requiredBoss)].defeated)
            healOnRoute = true;
        }
      if (seal >= 4 && seal <= 10)
        require(healOnRoute, "every midgame leg passes an open heal shop");
      // Guidance honesty: the objective names the destination district
      // and the seal count, and never a defeated boss as the target.
      s.world.area = cur;
      const std::string goal = s.explorationGoal();
      require(goal.find("Seals " + std::to_string(seal - 1) + "/14") != std::string::npos,
              "objective states the seal count");
      require(goal.find(def.district) != std::string::npos,
              "objective names the destination district");
      std::cout << "seal " << seal << " " << def.displayName << " hops " << hops
                << " walk_s " << route.walkSeconds << " level " << c.level << "\n";
      s.bossProgress.bosses[static_cast<std::size_t>(def.id)].defeated = true;
      s.bossProgress.bosses[static_cast<std::size_t>(def.id)].discovered = true;
      addXp(c, bossVictoryXp(def.id), false);
      cur = dest;
    }
    require(seal == 14, "fourteen seals measured");
    require(c.level == 12, "boss-only campaign ends the seals at level 12");
  }

  // --- Archetype fights, seals 4-10 at arrival level, points unspent. ---
  {
    const BossId kMid[7] = {BossId::RailConductor, BossId::BrineMatriarch,
                            BossId::ChalkComb, BossId::LatticeBantam,
                            BossId::BlizzardBroody, BossId::OrchardHen,
                            BossId::ChimneyRooster};
    std::array<Archetype, 12> solo{}; solo.fill(Archetype::Aggressive);
    std::array<Archetype, 12> mixed{};
    mixed.fill(Archetype::Aggressive);
    mixed[1] = Archetype::Support;
    mixed[2] = Archetype::Defensive;
    mixed[3] = Archetype::Stochastic;
    for (int k = 0; k < 7; ++k) {
      const int level = kExpectedLevel[3 + k];
      const auto r1 = runFight(kMid[k], solo, 1u, level, 10800, 4100u + k);
      const auto r4 = runFight(kMid[k], mixed, 15u, level, 10800, 4200u + k);
      std::cout << "seal " << (4 + k) << " level " << level
                << " soloAgg resolved " << r1.resolved << " ticks " << r1.ticks
                << " bossHp " << r1.bossHpEnd << "/" << r1.bossHpStart
                << " partyHp " << r1.partyHpEnd
                << " | 4P resolved " << r4.resolved << " ticks " << r4.ticks
                << " bossHp " << r4.bossHpEnd << "/" << r4.bossHpStart
                << " partyHp " << r4.partyHpEnd << "\n";
      require(r1.bossHpEnd < r1.bossHpStart, "solo aggressive damages every midgame boss");
      require(r4.bossHpEnd < r4.bossHpStart, "mixed 4P damages every midgame boss");
      require(r4.resolved || r4.bossHpEnd < r4.bossHpStart / 2,
              "mixed 4P makes fight-ending progress, no soft-lock");
    }
  }

  // --- Gap 1: level titles are named when a threshold is crossed. ---
  {
    Session s;
    s.setProgressionV2(true);
    s.levels[0].level = 4;
    s.levels[0].xp = xpForLevel(4) - 10;  // next boss win crosses to 5
    s.recordRegionalVictory(BossId::RailConductor, 1);
    require(s.levels[0].level == 5, "crossing setup reaches level 5");
    require(s.lastVictoryXpText.find("Beginning cook") != std::string::npos,
            "victory banner names the new level title");
    Session t;
    t.setProgressionV2(true);
    t.levels[0].level = 9;
    t.levels[0].xp = xpForLevel(9) - 10;
    t.recordRegionalVictory(BossId::Bellringer, 1);
    require(t.lastVictoryXpText.find("Competent ramen fighter") != std::string::npos,
            "level 10 title named in the banner");
    Session u;  // no threshold crossed: no title claim
    u.setProgressionV2(true);
    u.levels[0].level = 6;
    u.recordRegionalVictory(BossId::ChalkComb, 1);
    require(u.lastVictoryXpText.find("Beginning cook") == std::string::npos,
            "no title named when no threshold is crossed");
  }

  // --- Gap 2: heals respect build maxHealth, not a flat 100. ---
  {
    auto s = std::make_unique<Session>();
    s->setProgressionV2(true);
    skipToExploring(*s, 1u);
    s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
    s->levels[0].level = 11;
    s->levels[0].attributes[static_cast<std::size_t>(Attribute::Vitality)] = 10;
    s->applyBuilds();
    require(s->arena.build[0].maxHealth == 140, "vitality build maxHealth is 140");
    s->world.area = AreaId::Canal;
    s->world.walkers[0].x = 5.f;
    s->world.walkers[0].z = -2.f;  // Harding Street Pressure Kettle, heal 40
    s->arena.players[0].health = 120;
    Inputs idle{}; idle[0].connected = true;
    s->step(idle, 1u);
    Inputs press = idle; press[0].interact = true;
    s->step(press, 1u);
    require(s->arena.players[0].health == 140,
            "district shop heal caps at build maxHealth, not 100");
  }

  // --- Gap 3: low-HP shop waypoint is 50% of maxHealth, as documented. ---
  {
    auto s = std::make_unique<Session>();
    skipToExploring(*s, 1u);
    s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
    s->levels[0].level = 11;
    s->levels[0].attributes[static_cast<std::size_t>(Attribute::Vitality)] = 10;
    s->applyBuilds();  // maxHealth 140; 60 HP is 43%, below half
    s->world.area = AreaId::Canal;
    s->arena.players[0].health = 60;
    float x = 0, z = 0;
    Session::WaypointIntent intent = Session::WaypointIntent::MainObjective;
    require(s->wayfindingIntentWaypoint(1u, x, z, intent), "waypoint resolves at low HP");
    require(intent == Session::WaypointIntent::NearestShop,
            "below half of build maxHealth steers to the open shop");
    s->arena.players[0].health = 80;  // 57% of 140: above half
    require(s->wayfindingIntentWaypoint(1u, x, z, intent), "waypoint resolves above half");
    require(intent != Session::WaypointIntent::NearestShop,
            "above half of build maxHealth keeps the objective waypoint");
  }

  // --- Gap 4: unspent attribute points stay named in the guide. ---
  {
    auto s = std::make_unique<Session>();
    skipToExploring(*s, 1u);
    s->levels[0].level = 6;  // 5 points, none allocated
    const std::string guide = s->explorationGuideText(1u);
    require(guide.find("unspent attribute point") != std::string::npos,
            "guide names unspent attribute points");
    require(guide.find("Bowl Builder") != std::string::npos,
            "guide names where points are spent");
    s->levels[0].attributes[static_cast<std::size_t>(Attribute::Strength)] = 5;
    const std::string spent = s->explorationGuideText(1u);
    require(spent.find("unspent attribute point") == std::string::npos,
            "reminder clears once points are spent");
  }

  std::cout << "midgame_depth2 tests: " << checks << " checks passed\n";
  return 0;
}
