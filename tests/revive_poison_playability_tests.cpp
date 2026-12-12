// Revive / poison playability (Boss 2026-12-10: "make sure the revive
// function is back, the poison removal").
//
// Gap 1: a poisoned helper could never finish a revive or a cure. The
// poison tick sets the damage event bit (32) every 30 ticks for the
// haptic, and the revive hold read that bit as "got hit", so the
// 90-tick channel reset at 29 forever. Golden phase 3 poisons the whole
// party, contagion spreads doses, and crew companions carry poison
// too, so revive was effectively gone exactly when it was needed. The
// hold now breaks on real hits only (health lost this tick beyond the
// poison tick); poison drain is not a hit.
// Gap 2: Guard + Confirm (the antidote the tutorial teaches) only ever
// touched the opening arena. In every regional fight (the fourteen
// seals, the pigs, the Golden rematch, Susano) it cured nothing, and the
// Confirm half of the press spent the party's daily Domain charge
// instead. The antidote now applies to the live regional arena, and a
// Guard-held Confirm never spends the Domain charge.
// Gap 3: the crew could not reach a downed player behind shop
// furniture or past the boss body. It steered straight at the target,
// so a player downed in a wall-table pocket, a queue-rail lane plugged
// by the boss, or behind a tank vessel stayed down while the rescuer
// pressed into the obstacle (balance seed 5: Truffle Tyrant wipe).
// The crew now picks a reachable stand point and paths round props
// and the boss body (companions.h steerAroundFurniture).
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/session.h"
namespace {
long checks = 0;
int failures = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { ++failures; std::cerr << "revive/poison playability assertion failed: " << what << "\n"; }
}
using namespace ramen;
using In = std::array<Input, 12>;
In idle(unsigned presence) {
  In in{};
  for (unsigned i = 0; i < 12; ++i) if ((presence & (1u << i)) != 0) in[i].connected = true;
  return in;
}
// Two players side by side; slot 1 is the target, slot 0 holds Confirm.
Arena pairArena(bool combat) {
  Arena a{combat};
  a.allowRevive = true;
  a.setPresence(3u);
  a.players[0].x = 0.f; a.players[0].z = 3.5f;
  a.players[1].x = .8f; a.players[1].z = 3.5f;
  return a;
}
int holdUntil(Arena& a, bool cure, int maxTicks) {
  In in = idle(3u); in[0].interact = true;
  for (int t = 1; t <= maxTicks; ++t) {
    a.clearEvents();
    a.players[0].reviveProtectionTicks = 1000; // isolate the channel from boss hits
    a.step(in);
    if (cure ? a.players[1].poisonDoses == 0 : a.players[1].health > 0) return t;
  }
  return -1;
}
void startRegional(Session& s, BossId id, unsigned presence) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena = makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
  s.meal.beginFight();
  s.progress.result = RunResult::Victory;
  s.world.enter(presence);
  require(s.startRegionalFight(id, presence), "the regional fight starts");
  s.step(idle(presence), presence); // the entrance cinematic begins
  for (int t = 0; t < 600 && s.cinematicDef != nullptr; ++t) {
    In in = idle(presence);
    for (unsigned i = 0; i < 12; ++i) if ((presence & (1u << i)) != 0) in[i].dodge = (t % 7) == 0;
    s.step(in, presence);
  }
  require(s.cinematicDef == nullptr && s.regional.has_value(), "the entrance resolves into a live fight");
}
}  // namespace

int main() {
  // --- Gap 1: a poisoned helper revives and cures ---
  for (bool combat : {false, true}) {
    {
      Arena a = pairArena(combat);
      a.players[1].health = 0; a.cancelActions(1);
      a.players[0].poisonDoses = 1;
      const int t = holdUntil(a, false, 200);
      require(t > 0 && t <= 91, combat ? "a poisoned helper revives (combat arena)" : "a poisoned helper revives (regional arena)");
      require(a.players[0].poisonDoses == 1, "reviving does not cure the helper");
    }
    {
      Arena a = pairArena(combat);
      a.players[1].poisonDoses = 1;
      a.players[0].poisonDoses = 1;
      const int t = holdUntil(a, true, 200);
      require(t > 0 && t <= 91, combat ? "a poisoned helper cures a poisoned teammate (combat arena)" : "a poisoned helper cures a poisoned teammate (regional arena)");
    }
    {
      // Two doses drain 2 per tick-of-poison; the channel still completes.
      Arena a = pairArena(combat);
      a.players[1].health = 0; a.cancelActions(1);
      a.players[0].poisonDoses = 2;
      require(holdUntil(a, false, 200) > 0, "a double-dosed helper still revives");
    }
  }
  // Golden phase 3 (everyone poisoned): the revive still lands.
  {
    Arena a = pairArena(true);
    a.boss.phase = 3; a.props.ensureLayout(3);
    a.players[1].health = 0; a.cancelActions(1);
    a.players[0].poisonDoses = 2; a.players[1].poisonDoses = 2;
    require(holdUntil(a, false, 200) > 0, "a poisoned helper revives in the final phase");
  }
  // A real hit still breaks the hold (the rule the tutorial states), for
  // a poisoned helper too: the boss's Fire strike lands mid-channel.
  for (bool poisoned : {false, true}) {
    Arena a(true); a.setPresence(3u);
    a.boss.state = BossState::Recovery; a.boss.timer = 10000; a.boss.x = 5; a.boss.z = -3;
    a.players[0].x = 0; a.players[0].z = 0; a.players[1].x = 1; a.players[1].z = 0;
    a.players[1].health = 0; a.cancelActions(1);
    if (poisoned) a.players[0].poisonDoses = 1;
    In in = idle(3u); in[0].interact = true;
    for (int t = 0; t < 40; ++t) { a.clearEvents(); a.step(in); }
    require(a.players[0].reviveTicks == 40, poisoned ? "a poisoned helper's channel builds past a poison tick" : "the channel builds while unhurt");
    a.boss.state = BossState::Execute; a.boss.attack = BossAttack::Fire; a.boss.timer = 30; a.boss.x = 0; a.boss.z = -2;
    const int hp = a.players[0].health;
    a.clearEvents(); a.step(in);
    require(a.players[0].health < hp && a.players[0].reviveTicks == 0, poisoned ? "a real hit resets a poisoned helper's channel" : "a real hit resets the revive channel");
  }
  // A poisoned crew companion revives the downed human in a live fight.
  {
    Session s; s.setSoloOptions(true, false); s.setLiveCoopActions(true);
    startRegional(s, BossId::KettleWarden, 1u);
    auto& a = s.regional->arena();
    a.players[0].health = 0; a.cancelActions(0);
    for (int c = 1; c < 12; ++c) if (s.companions.isCompanion(c)) { a.players[c].poisonDoses = 1; s.companions.selfAntidotes[static_cast<std::size_t>(c)] = 0; }
    int revived = -1;
    for (int t = 0; t < 900 && s.regional.has_value(); ++t) {
      s.step(idle(1u), 1u);
      if (s.regional.has_value() && s.regional->arena().players[0].health > 0) { revived = t; break; }
    }
    require(revived >= 0, "a poisoned crew companion revives the downed human");
  }

  // --- Gap 3: the crew rounds shop furniture to reach a downed player ---
  // Truffle Tyrant's shop table sits flush against the west wall at
  // (-6.2, 2.6). A human downed in the corner pocket behind it was
  // never reached: the crew pressed into the table face at z=1.73.
  for (BossId id : {BossId::TruffleTyrant, BossId::TonkotsuTitan}) for (float side : {-1.f, 1.f}) {
    Session s; s.setSoloOptions(true, false); s.setLiveCoopActions(true);
    startRegional(s, id, 1u);
    auto& a = s.regional->arena();
    a.players[0].x = 6.24f * side; a.players[0].z = 5.f;
    a.players[0].health = 0; a.cancelActions(0);
    int rescuers = 0;
    for (int c = 1; c < 12; ++c) if (s.companions.isCompanion(c)) {
      if (rescuers++ == 0) { a.players[c].x = 6.2f * side; a.players[c].z = 1.6f; }
      else { a.players[c].health = 0; a.cancelActions(c); a.players[c].x = 0.f; a.players[c].z = -2.f; }
    }
    int revived = -1;
    for (int t = 0; t < 1200 && s.regional.has_value(); ++t) {
      s.step(idle(1u), 1u);
      if (s.regional.has_value() && s.regional->arena().players[0].health > 0) { revived = t; break; }
    }
    // Walking round the table is ~5 units (~85 ticks) plus the 90-tick
    // channel. Pressing into the face only escaped by the Arena's slow
    // slide nudge, which the boss's attack cycle keeps interrupting in
    // a real fight (seed 5: stuck 1200 ticks, party wiped).
    std::cout << "  furniture rescue " << bossShortName(id) << " side " << side << ": revived at tick " << revived << "\n";
    require(revived >= 0 && revived <= 400, side < 0 ? "the crew rounds the west wall table to revive the human" : "the crew rounds the east wall table to revive the human");
  }

  // Every standable spot in every regional arena (0.75 grid): a lone
  // rescuer starting mid-floor reaches the downed human and revives
  // them. The crew is protected from boss hits so only geometry and
  // steering are measured. Before: 69 of 3401 spots never revived
  // (Census Hen queue-rail lanes plugged by the boss body, Rail
  // Conductor, Blizzard Broody, Tonkotsu vessels), plus the
  // interrupted-slide wall-table pocket above.
  {
    int cases = 0, unrevived = 0;
    for (int b = 0; b < static_cast<int>(BossId::Count); ++b) {
      const BossId id = static_cast<BossId>(b);
      if (id == BossId::GoldenChicken || id == BossId::SusanoChicken) continue;
      Session base; base.setSoloOptions(true, false); base.setLiveCoopActions(true);
      startRegional(base, id, 1u);
      const auto colliders = bossShopColliders(id);
      for (float x = -6.75f; x <= 6.76f; x += 0.75f) for (float z = -4.25f; z <= 5.01f; z += 0.75f) {
        bool inside = false;
        for (int i = 0; i < colliders.count; ++i) if (insideShopProp(colliders.props[static_cast<std::size_t>(i)], x, z, 0.32f)) inside = true;
        if (inside) continue;
        Session s = base;
        auto& a = s.regional->arena();
        a.players[0].x = x; a.players[0].z = z; a.players[0].health = 0; a.cancelActions(0);
        int rescuers = 0;
        for (int c = 1; c < 12; ++c) if (s.companions.isCompanion(c)) {
          if (rescuers++ == 0) { a.players[c].x = 0.f; a.players[c].z = 0.f; }
          else { a.players[c].health = 0; a.cancelActions(c); a.players[c].x = 6.9f; a.players[c].z = -4.4f; }
        }
        ++cases;
        bool revived = false;
        for (int t = 0; t < 900 && s.regional.has_value() && !revived; ++t) {
          for (int c = 1; c < 12; ++c) { auto& p = s.regional->arena().players[static_cast<std::size_t>(c)]; p.reviveProtectionTicks = std::max(p.reviveProtectionTicks, 5); }
          s.step(idle(1u), 1u);
          revived = s.regional.has_value() && s.regional->arena().players[0].health > 0;
        }
        if (!revived) { ++unrevived; std::cerr << "  unrevived: " << bossShortName(id) << " (" << x << "," << z << ")\n"; }
      }
    }
    std::cout << "  crew rescue sweep: " << cases << " spots, " << unrevived << " unrevived\n";
    require(cases > 3000 && unrevived == 0, "the crew reaches and revives a downed human anywhere in every regional arena");
  }

  // --- Gap 2: the antidote works in regional fights and never spends Domain ---
  for (BossId id : {BossId::CensusHen, BossId::TruffleTyrant, BossId::KettleWarden}) {
    Session s; s.setSoloOptions(false, false); s.setLiveCoopActions(true);
    s.domain.domainUnlocked = true; s.domain.domainChargeAvailable = true;
    s.meal.diners[0].antidotes = 3;
    startRegional(s, id, 1u);
    s.regional->arena().players[0].poisonDoses = 1;
    s.step(idle(1u), 1u); // a beat of live fight before the press
    In press = idle(1u); press[0].guard = true; press[0].interact = true;
    s.step(press, 1u);
    s.step(press, 1u); // held: one antidote per press
    require(s.regional->arena().players[0].poisonDoses == 0, "Guard + Confirm cures poison in a regional fight");
    require(s.meal.diners[0].antidotes == 2, "the regional antidote spends exactly one");
    require(canUseDomain(s.domain) && !s.regional->arena().domainActive, "Guard + Confirm never spends the Domain charge");
    // Releasing Guard while Confirm is still held is not a fresh Domain press.
    In confirmOnly = idle(1u); confirmOnly[0].interact = true;
    s.step(confirmOnly, 1u);
    require(canUseDomain(s.domain), "dropping Guard mid-hold does not spend the Domain charge");
    // A fresh plain Confirm still spends it (Limitless Ajitama unchanged).
    s.step(idle(1u), 1u);
    s.step(confirmOnly, 1u);
    require(!canUseDomain(s.domain) && s.regional->arena().domainActive, "a plain Confirm still spends the Domain charge");
  }
  // No antidote left: nothing is spent and the dose stays.
  {
    Session s; s.setSoloOptions(false, false);
    s.meal.diners[0].antidotes = 0;
    startRegional(s, BossId::CensusHen, 1u);
    s.regional->arena().players[0].poisonDoses = 1;
    In press = idle(1u); press[0].guard = true; press[0].interact = true;
    s.step(press, 1u);
    require(s.regional->arena().players[0].poisonDoses == 1 && s.meal.diners[0].antidotes == 0, "no antidote, no cure");
  }

  // --- The tutorial teaches all three ---
  {
    MovesTutorial t;
    t.lesson = TutorialLesson::Revive; t.partnerSlot = 1;
    const std::string revive = tutorialText(t, 1u, false);
    require(revive.find("revive") != std::string::npos && revive.find("{Confirm}") != std::string::npos, "the tutorial teaches revive");
    t.lesson = TutorialLesson::Cure;
    const std::string cure = tutorialText(t, 1u, false);
    require(cure.find("cure") != std::string::npos, "the tutorial teaches the teammate cure");
    require(cure.find("even while you are poisoned") != std::string::npos, "the tutorial says a poisoned player can still revive and cure");
    t.lesson = TutorialLesson::Poison;
    const std::string poison = tutorialText(t, 1u, false);
    require(poison.find("{Guard} and {Confirm}") != std::string::npos && poison.find("antidote") != std::string::npos, "the tutorial teaches the antidote");
    require(poison.find("every fight") != std::string::npos, "the tutorial says the antidote works in every fight");
  }

  // --- Hardware test 2026-12-11 (D15): the crew revives a downed solo human in
  // the main-arena fight (opening Golden Chicken and its retry) when frames run
  // the way native.cpp drives them: prepareArenaFrame() every frame, then
  // 0..6 step() calls. prepareArenaFrame used to reset the arena presence to
  // the humans-only mask; with the lone human down, fightOver() then saw no
  // living present player, bossFightActive() went false, the crew presence was
  // never restored, arena.step() marked the crew disconnected, and
  // progress.observe() declared Defeat the frame the human went down. ---
  for (bool nativeFrames : {false, true}) {
    Session s; s.setSoloOptions(true, false); s.setLiveCoopActions(true);
    s.opening.stage = OpeningStage::Fight;
    s.progress.beginRun(RunKind::Opening);
    s.arena = makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1u);
    s.meal.beginFight();
    auto frame = [&](unsigned steps) {
      In in = idle(1u);
      if (nativeFrames) s.prepareArenaFrame(in, 1u);
      s.arena.clearEvents();  // native.cpp clears events every frame; a stale throw bit blocks the revive hold
      for (unsigned k = 0; k < steps; ++k) s.step(in, 1u);
    };
    for (int t = 0; t < 120; ++t) frame(1);  // the crew joins and the fight runs
    int crew = 0;
    for (int c = 1; c < 12; ++c) if (s.companions.isCompanion(c) && s.arena.players[c].present && s.arena.players[c].health > 0) ++crew;
    require(crew >= 1, "crew companions stand in the main-arena fight");
    require(s.progress.result == RunResult::Active && s.arena.targetHealth > 0, "the main-arena fight is live before the knockdown");
    s.arena.players[0].health = 0; s.arena.cancelActions(0);
    for (int c = 1; c < 12; ++c) if (s.companions.isCompanion(c)) s.arena.players[c].reviveProtectionTicks = 100000; // only the frame order is under test
    int revived = -1;
    for (int t = 0; t < 900; ++t) {
      frame((t % 3) == 0 ? 0u : (t % 3) == 1 ? 1u : 2u);  // vsync jitter: frames with 0, 1 and 2 ticks
      if (s.progress.result != RunResult::Active) break;
      if (s.arena.players[0].health > 0) { revived = t; break; }
    }
    require(s.progress.result == RunResult::Active, nativeFrames ? "a downed solo human with crew is not a defeat (native frame order)" : "a downed solo human with crew is not a defeat (step only)");
    require(revived >= 0, nativeFrames ? "the crew revives the downed human in the main-arena fight (native frame order)" : "the crew revives the downed human in the main-arena fight (step only)");
  }

  std::cout << "revive_poison_playability_tests: " << checks << " checks, " << failures << " failed\n";
  return failures == 0 ? 0 : 1;
}
