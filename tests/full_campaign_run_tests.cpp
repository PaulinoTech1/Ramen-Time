// FULL-RUN-1 (Batch A): Uninterrupted end-to-end full-campaign probe & gate.
// Plays a single human + Crew companions from New Game through:
//   Opening -> Defeat -> Recovery (Miss Ramen) -> Opening Rematch ->
//   ALL 14 Seals (Kettle Warden .. Lantern Fowl) ->
//   Golden Chicken Final Rematch (1200 HP) ->
//   Ramen Convergence (7 bowls) ->
//   Domain Charge Golden Rematch ->
//   Susano Secret Gate ->
//   Susano Chicken (2000 HP, 5 stages) ->
//   ObjectivePhase::Complete + THE FIFTH BOWL ending!
//
// Also audits all 3 optional Pigs (Chashu Emperor, Tonkotsu Titan, Truffle Tyrant).
// Scripted bot policy (NOT human playtest).
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"

using namespace ramen;

namespace {

using Inputs = std::array<Input, 12>;

Inputs makeIdle(unsigned presence = 1u) {
 Inputs in{};
 for (unsigned i = 0; i < 12; ++i)
  if ((presence & (1u << i)) != 0) in[i].connected = true;
 return in;
}

void pressConfirm(Session& s, int& totalTicks, unsigned presence = 1u) {
 s.step(makeIdle(presence), presence); ++totalTicks;
 Inputs p = makeIdle(presence); p[0].interact = true;
 s.step(p, presence); ++totalTicks;
 s.step(makeIdle(presence), presence); ++totalTicks;
}

// Boss fights start on a deliberate two-press challenge (d564ca8): the first
// Confirm arms it ("Challenge the X? Press Confirm again..."), the second
// starts the fight. Press once more only when the prompt is armed, as a
// person reading it would.
void challengeBoss(Session& s, int& totalTicks, unsigned presence = 1u) {
 pressConfirm(s, totalTicks, presence);
 if (!s.regional.has_value() && s.pendingBossChallenge.has_value()) pressConfirm(s, totalTicks, presence);
}

void pressDodge(Session& s, int& totalTicks, unsigned presence = 1u) {
 s.step(makeIdle(presence), presence); ++totalTicks;
 Inputs p = makeIdle(presence); p[0].dodge = true;
 s.step(p, presence); ++totalTicks;
 s.step(makeIdle(presence), presence); ++totalTicks;
}

void pressCollect(Session& s, int& totalTicks, unsigned presence = 1u) {
 s.step(makeIdle(presence), presence); ++totalTicks;
 Inputs p = makeIdle(presence); p[0].collect = true;
 s.step(p, presence); ++totalTicks;
 s.step(makeIdle(presence), presence); ++totalTicks;
}

// Competent solo human combat policy (aims, dodges telegraphs, answers QTEs,
// refills eggs, uses Domain charge when requested, throws steady eggs).
struct CampaignCombatBot {
 int ticks{};
 bool firePulse{};
 bool qteTap{};
 bool domainPressed{};

 Input decide(const Arena& arena, float bx, float bz, BossState bstate,
              int antidotes, bool isOpeningArena, const QteSequence* qte,
              bool wantDomainCharge) {
  ++ticks;
  Input in{};
  in.connected = true;
  const auto& p = arena.players[0];

  if (qte != nullptr && qte->active() && !qte->finished && qte->current >= 0 && qte->current < qte->promptCount) {
   if (qte->state == QteState::AwaitingInput) {
    const auto& pr = qte->prompts[static_cast<std::size_t>(qte->current)];
    if (pr.action == QteAction::HoldRelease) {
     if (qte->ticksInPrompt >= 2 && qte->ticksInPrompt <= pr.holdTicks + 4) in.charge = true;
    } else if (pr.action == QteAction::Mash) {
     if ((qte->ticksInPrompt % 2) == 1) in.dodge = true;
    } else if (qte->ticksInPrompt >= 4 && (qte->ticksInPrompt % 4) < 2) {
     switch (pr.action) {
      case QteAction::Dodge: in.dodge = true; break;
      case QteAction::Confirm: in.interact = true; break;
      case QteAction::DirectionLeft: in.x = -1.f; break;
      case QteAction::DirectionRight: in.x = 1.f; break;
      default: break;
     }
    }
   }
   return in;
  }

  if (p.health <= 0) return in;

  if (wantDomainCharge && !arena.domainActive && arena.ticks > 10 && (arena.ticks % 20) == 12) {
   in.interact = true;
   return in;
  }

  const float dxB = bx - p.x;
  const float dzB = bz - p.z;
  const float distB = std::sqrt(dxB * dxB + dzB * dzB);
  const float dirBx = distB > 0.01f ? dxB / distB : 0.f;
  const float dirBz = distB > 0.01f ? dzB / distB : -1.f;
  in.aimX = dirBx;
  in.aimZ = dirBz;

  if (p.poisonDoses > 0 && antidotes > 0 && isOpeningArena) {
   in.guard = true;
   in.interact = true;
   return in;
  }

  // Check incoming fireballs & hazard pools (Golden Chicken arena).
  bool fireballDanger = false;
  float fbAvoidX = 0.f, fbAvoidZ = 0.f;
  bool inHazard = false;
  float hazOutX = 0.f, hazOutZ = 0.f;
  if (isOpeningArena) {
   for (const auto& f : arena.boss.fireballs) {
    if (!f.active) continue;
    const float fx = p.x - f.x, fz = p.z - f.z;
    if (std::hypot(fx, fz) < 2.2f) {
     fireballDanger = true;
     const float fspd = std::hypot(f.vx, f.vz);
     if (fspd > 0.01f) { fbAvoidX = -f.vz / fspd; fbAvoidZ = f.vx / fspd; }
     break;
    }
   }
   for (int h = 0; h < 4; ++h) {
    if (!arena.boss.hazardActive[h]) continue;
    const float hx = p.x - arena.boss.hazardX[h], hz = p.z - arena.boss.hazardZ[h];
    const float hd = std::hypot(hx, hz);
    if (hd < 1.5f) {
     inHazard = true;
     hazOutX = hd > 0.01f ? hx / hd : 1.f;
     hazOutZ = hd > 0.01f ? hz / hd : 0.f;
     break;
    }
   }
  }

  const bool threatening = (bstate == BossState::Telegraph || bstate == BossState::Execute) && distB < 4.8f;
  if ((threatening || fireballDanger) && p.dodgeCooldown <= 0.f && p.dodgeTime <= 0.f) {
   float mx = fireballDanger ? fbAvoidX : (-dirBz * 0.85f - dirBx * 0.52f);
   float mz = fireballDanger ? fbAvoidZ : (dirBx * 0.85f - dirBz * 0.52f);
   const float hw = arena.playerHalfWidth() - 1.f;
   if (p.x > hw && mx > 0) mx = -mx;
   if (p.x < -hw && mx < 0) mx = -mx;
   if (p.z > 4.f && mz > 0) mz = -mz;
   if (p.z < -3.5f && mz < 0) mz = -mz;
   in.x = mx; in.z = mz;
   in.dodge = true;
   return in;
  }
  if (inHazard) {
   in.x = hazOutX; in.z = hazOutZ;
   return in;
  }

  if (p.inventory == 0 && !arena.domainActive) {
   int bestIdx = -1;
   float bestScore = 1e9f;
   const int pileCount = arena.wideArena ? Arena::kSupplyCount : 8;
   for (int s = 0; s < pileCount; ++s) {
    const float sx = Arena::supplyX(s), sz = Arena::supplyZ(s);
    const float dp = std::hypot(sx - p.x, sz - p.z);
    const float db = std::hypot(sx - bx, sz - bz);
    const float score = dp + (db < 2.5f ? 8.f : 0.f);
    if (score < bestScore) { bestScore = score; bestIdx = s; }
   }
   const float tx = bestIdx >= 0 ? Arena::supplyX(bestIdx) : Arena::pad(0);
   const float tz = bestIdx >= 0 ? Arena::supplyZ(bestIdx) : Arena::padZ(0);
   const float dtx = tx - p.x, dtz = tz - p.z;
   const float dt = std::hypot(dtx, dtz);
   if (dt > 0.6f) { in.x = dtx / dt; in.z = dtz / dt; }
   if (arena.nearSupply(p.x, p.z)) in.collect = true;
   return in;
  }

  if (distB < 3.6f) {
   in.x = -dirBx * 0.7f - dirBz * 0.5f;
   in.z = -dirBz * 0.7f + dirBx * 0.5f;
  } else if (distB > 5.8f) {
   in.x = dirBx;
   in.z = dirBz;
  } else {
   const float side = ((ticks / 120) % 2 == 0) ? 1.f : -1.f;
   in.x = -dirBz * 0.35f * side;
   in.z = dirBx * 0.35f * side;
  }

  const float hw = arena.playerHalfWidth() - 0.8f;
  if (p.x > hw && in.x > 0) in.x = -0.5f;
  if (p.x < -hw && in.x < 0) in.x = 0.5f;
  if (p.z > 4.2f && in.z > 0) in.z = -0.5f;
  if (p.z < -3.7f && in.z < 0) in.z = 0.5f;

  if ((p.inventory > 0 || arena.domainActive) && p.throwCooldown <= 0.f && distB < 8.8f) {
   firePulse = !firePulse;
   in.fire = firePulse;
  }
  return in;
 }
};

void clearBlockingModals(Session& s, int& totalTicks) {
 if (s.epilogue.active) {
  for (int et = 0; et < 30 && s.epilogue.active; ++et) {
   Inputs ein = makeIdle(1u);
   if (et == 5) ein[0].dodge = true;
   s.step(ein, 1u); ++totalTicks;
  }
 }
 if (s.fortuneBlocking()) {
  for (int ft = 0; ft < 600 && s.fortuneBlocking(); ++ft) {
   Inputs fin = makeIdle(1u);
   if ((ft % 40) == 20) fin[0].interact = true;
   s.step(fin, 1u); ++totalTicks;
  }
 }
 if (s.domainShowScene.active) {
  for (int dt = 0; dt < 900 && s.domainShowScene.active; ++dt) {
   Inputs din = makeIdle(1u);
   if (s.domainShowScene.armed && (dt % 10 == 0)) din[0].interact = true;
   s.step(din, 1u); ++totalTicks;
  }
 }
 if (s.genoScene.active) {
  for (int gt = 0; gt < 900 && s.genoScene.active; ++gt) {
   Inputs gin = makeIdle(1u);
   if (s.genoScene.armed && (gt % 10 == 0)) gin[0].interact = true;
   s.step(gin, 1u); ++totalTicks;
  }
 }
 if (s.world.exploring && s.world.area == AreaId::Market) {
  const std::string modal = storyModalText(s.quests, s.story.visits, StoryTrigger::Market,
                                           &s.storyQuests.debate, &s.storyQuests.restaurant,
                                           &s.storyQuests.competition, &s.storyQuests.lateNight,
                                           s.clock.minuteOfDay, s.storyQuests.selection);
  if (!modal.empty()) {
   for (int st = 0; st < 180; ++st) {
    const std::string m2 = storyModalText(s.quests, s.story.visits, StoryTrigger::Market,
                                          &s.storyQuests.debate, &s.storyQuests.restaurant,
                                          &s.storyQuests.competition, &s.storyQuests.lateNight,
                                          s.clock.minuteOfDay, s.storyQuests.selection);
    if (m2.empty()) break;
    Inputs sin = makeIdle(1u);
    if ((st % 20) == 10) sin[0].dodge = true;
    s.step(sin, 1u); ++totalTicks;
   }
  }
 }
}

bool walkWorldTo(Session& s, float tx, float tz, float radius, int maxTicks, int& totalTicks) {
 for (int t = 0; t < maxTicks; ++t) {
  clearBlockingModals(s, totalTicks);
  if (!s.world.exploring || s.regional.has_value()) return false;
  const auto& w = s.world.walkers[0];
  const float dx = tx - w.x, dz = tz - w.z;
  const float d = std::hypot(dx, dz);
  if (d <= radius) return true;
  Inputs in = makeIdle(1u);
  in[0].x = dx / d;
  in[0].z = dz / d;
  s.step(in, 1u); ++totalTicks;
 }
 return false;
}

bool fightRegionalActive(Session& s, int& totalTicks, bool wantDomainCharge, int& fightTicks, int& revives, int& crewDmg) {
 CampaignCombatBot bot;
 fightTicks = 0;
 revives = 0;
 bool wasDown = false;
 const BossId bid = s.regional->id();
 for (int t = 0; t < 24000 && s.regional.has_value(); ++t) {
  Inputs in = makeIdle(1u);
  const QteSequence* qte = s.cinematicActive() ? &s.cinematic : nullptr;
  in[0] = bot.decide(s.regional->arena(), s.regional->bossX(), s.regional->bossZ(),
                     static_cast<BossState>(s.regional->bossState()),
                     s.meal.diners[0].antidotes, false, qte, wantDomainCharge);
  s.step(in, 1u);
  ++totalTicks;
  ++fightTicks;
  if (!s.regional.has_value()) break;
  if (s.regional->arena().players[0].health <= 0) wasDown = true;
  else if (wasDown) { ++revives; wasDown = false; }
 }
 crewDmg = s.companions.companionDamageDealt;
 if (bid == BossId::SusanoChicken) return s.bossProgress.susanoDefeated;
 return s.bossProgress.bosses[static_cast<std::size_t>(bid)].defeated;
}

bool navigateToArea(Session& s, AreaId target, int& totalTicks, std::vector<std::string>& issues) {
 for (int hop = 0; hop < 14 && s.world.area != target; ++hop) {
  clearBlockingModals(s, totalTicks);
  for (int c = 0; c < 40 && s.world.gateCooldown > 0; ++c) { s.step(makeIdle(1u), 1u); ++totalTicks; }
  const auto route = objectiveRoute(s.world.area, target, s.bossProgress);
  if (route.path.size() < 2) {
   // Try Collect retreat to Market if trapped in a guarded pocket!
   if (s.world.area != AreaId::Market && !s.world.inTechnocopia()) {
    pressCollect(s, totalTicks);
    if (s.world.area == AreaId::Market) continue;
   }
   issues.push_back("NO ROUTE from " + areaShortName(s.world.area) + " to " + areaShortName(target));
   return false;
  }
  const AreaId next = route.path[1];
  const int side = mapHopSide(s.world.area, next);
  if (side == 0) {
   issues.push_back("NON-GATE HOP from " + areaShortName(s.world.area) + " to " + areaShortName(next));
   return false;
  }

  // If this hop is guarded by a living boss (e.g. a Pig or Seal guard), defeat it cleanly!
  const BossId guard = livingGateGuard(s.world.area, side, s.bossProgress);
  if (guard != BossId::Count) {
   float gx = 0.f, gz = 0.f;
   if (bossSpotPosition(guard, gx, gz)) {
    walkWorldTo(s, gx, gz, 0.7f, 600, totalTicks);
    pressConfirm(s, totalTicks);
    if (s.regional.has_value()) {
     int ft = 0, rv = 0, cd = 0;
     const bool won = fightRegionalActive(s, totalTicks, false, ft, rv, cd);
     std::cout << "  [Gate Guard] " << bossShortName(guard) << " -> " << (won ? "WIN" : "WIPE")
               << " (" << std::fixed << std::setprecision(1) << (ft / 60.0) << "s, revives=" << rv << ")\n";
     if (!won) {
      issues.push_back("WIPED on gate guard " + bossShortName(guard));
      return false;
     }
     continue;
    }
   }
  }

  const auto& def = kAreas[static_cast<std::size_t>(s.world.area)];
  float gx = 0.f, gz = 0.f;
  if (side == -1) { gx = def.westGateX; gz = 0.f; }
  else if (side == 1) { gx = def.eastGateX; gz = 0.f; }
  else if (side == -2) { gx = 0.f; gz = def.southGateZ; }
  else if (side == 2) { gx = 0.f; gz = def.northGateZ; }

  walkWorldTo(s, gx, gz, 0.7f, 600, totalTicks);
  const AreaId before = s.world.area;
  pressConfirm(s, totalTicks);

  // D-4: If an open-gate ambush offer appeared, decline cleanly with Dodge and confirm through!
  if (s.pendingGateAmbush.has_value()) {
   pressDodge(s, totalTicks);
   for (int c = 0; c < 40 && s.world.gateCooldown > 0; ++c) { s.step(makeIdle(1u), 1u); ++totalTicks; }
  }
  if (s.regional.has_value()) {
   issues.push_back("UNPROMPTED AMBUSH crossing " + areaShortName(before) + " -> " + areaShortName(next) +
                    " (" + bossShortName(s.regional->id()) + ")");
   int ft = 0, rv = 0, cd = 0;
   fightRegionalActive(s, totalTicks, false, ft, rv, cd);
  }
  if (s.world.area == before) {
   // If still at gate after declining or cooldown, walk to gate again and press Confirm
   for (int c = 0; c < 40 && s.world.gateCooldown > 0; ++c) { s.step(makeIdle(1u), 1u); ++totalTicks; }
   walkWorldTo(s, gx, gz, 0.7f, 200, totalTicks);
   pressConfirm(s, totalTicks);
   if (s.world.area == before) {
    // Pocket escape via Collect if needed
    if (s.world.area != AreaId::Market && !s.world.inTechnocopia()) {
     pressCollect(s, totalTicks);
     if (s.world.area == AreaId::Market) continue;
    }
    issues.push_back("STUCK at gate " + areaShortName(before) + " side=" + std::to_string(side) +
                     " target=" + areaShortName(next) + " guide=\"" + s.explorationGoal() + "\"");
    return false;
   }
  }
 }
 return s.world.area == target;
}

} // namespace

int main() {
 std::cout << "=== FULL-RUN-1 (Batch A): UNINTERRUPTED FULL CAMPAIGN AUDIT (New Game -> 14 Seals -> Susano) ===\n";
 auto s = std::make_unique<Session>();
 s->setSoloOptions(true, false); // Default solo mode: June + Theo & Wren
 s->opening = MarketOpening::newGame();
 int totalTicks = 0;
 std::vector<std::string> issues;

 // -------------------------------------------------------------------------
 // 1. Opening -> Golden Chicken Opening Fight (WIN with Crew ON)
 // -------------------------------------------------------------------------
 for (int t = 0; t < 600 && s->opening.arrivalActive(); ++t) {
  Inputs in = makeIdle(1u);
  if (s->opening.arrivalTicks >= kArrivalReadTicks) in[0].interact = true;
  s->step(in, 1u); ++totalTicks;
 }
 for (int t = 0; t < 600 && s->opening.stage == OpeningStage::OutsideMarket; ++t) {
  Inputs in = makeIdle(1u);
  const auto& w = s->opening.walkers[0];
  if (std::abs(w.x) > 0.35f) in[0].x = w.x < 0 ? 1.f : -1.f;
  else in[0].z = -1.f;
  s->step(in, 1u); ++totalTicks;
 }
 for (int t = 0; t < 600 && s->opening.stage == OpeningStage::InsideMarket; ++t) {
  Inputs in = makeIdle(1u);
  const auto& w = s->opening.walkers[0];
  if (!s->opening.nearCounter(0)) {
   const float dx = 0.f - w.x, dz = -3.f - w.z;
   const float d = std::hypot(dx, dz);
   if (d > 0.05f) { in[0].x = dx / d; in[0].z = dz / d; }
  } else in[0].interact = (t % 4 == 0);
  s->step(in, 1u); ++totalTicks;
 }
 for (int t = 0; t < 800 && s->opening.stage == OpeningStage::Dialogue; ++t) {
  Inputs in = makeIdle(1u);
  if (s->opening.lineTicks >= kOpeningMinLineTicks && (t % 3 == 0)) in[0].interact = true;
  s->step(in, 1u); ++totalTicks;
 }
 {
  CampaignCombatBot bot;
  for (int t = 0; t < 1200 && !s->opening.fightReady(); ++t) {
   Inputs in = makeIdle(1u);
   if (s->cinematicActive()) in[0] = bot.decide(s->arena, 0, 0, BossState::Approach, 0, true, &s->cinematic, false);
   s->step(in, 1u); ++totalTicks;
  }
 }
 {
  CampaignCombatBot bot;
  int ft = 0, revives = 0;
  bool wasDown = false;
  for (; ft < 18000 && s->progress.result == RunResult::Active && !s->domainShowScene.active && !s->world.exploring; ++ft) {
   Inputs in = makeIdle(1u);
   const QteSequence* qte = s->cinematicActive() ? &s->cinematic : nullptr;
   in[0] = bot.decide(s->arena, s->arena.boss.x, s->arena.boss.z, s->arena.boss.state,
                      s->meal.diners[0].antidotes, true, qte, false);
   s->arena.clearEvents();
   s->step(in, 1u); ++totalTicks;
   if (s->arena.players[0].health <= 0) wasDown = true;
   else if (wasDown) { ++revives; wasDown = false; }
  }
  std::cout << "[Opening] result=" << (s->progress.openingVictory ? "WIN" : "DEFEAT")
            << " ticks=" << ft << " (" << std::fixed << std::setprecision(1) << (ft / 60.0) << "s)"
            << " phase=" << s->arena.boss.phase << " bossHP=" << s->arena.targetHealth
            << " p0=" << s->arena.players[0].health << " p1=" << s->arena.players[1].health << " p2=" << s->arena.players[2].health
            << " revives=" << revives << " crewDmg=" << s->companions.companionDamageDealt
            << " domainUnlocked=" << s->domain.domainUnlocked << "\n";
  if (!s->progress.openingVictory) {
   // Intended D-7 path: defeat -> Geno -> Miss Ramen Recovery errand -> Market rematch!
   clearBlockingModals(*s, totalTicks);
   if (navigateToArea(*s, AreaId::SouthbridgeStreet, totalTicks, issues)) {
    for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
    walkWorldTo(*s, kMissRamenX, kMissRamenZ, 0.8f, 600, totalTicks);
    for (int k = 0; k < 15 && !s->missRamen.sequenceComplete; ++k) {
     pressConfirm(*s, totalTicks);
     for (int wt = 0; wt < 10; ++wt) { s->step(makeIdle(1u), 1u); ++totalTicks; }
    }
    pressConfirm(*s, totalTicks); // enter interior
    for (int k = 0; k < 20 && !s->missInterior.sequenceComplete; ++k) {
     pressConfirm(*s, totalTicks);
     for (int wt = 0; wt < 10; ++wt) { s->step(makeIdle(1u), 1u); ++totalTicks; }
    }
    std::cout << "[Recovery] Miss Ramen complete=" << s->missInterior.sequenceComplete
              << " level=" << s->levels[0].level << "\n";
    pressCollect(*s, totalTicks); // return to Market
   }
   // Rematch Golden Chicken from Market!
   s->startHungryFight(1u);
   CampaignCombatBot bot2;
   int ft2 = 0, rv2 = 0;
   bool wd2 = false;
   for (; ft2 < 18000 && s->progress.result == RunResult::Active && !s->domainShowScene.active && !s->world.exploring; ++ft2) {
    Inputs in = makeIdle(1u);
    const QteSequence* qte = s->cinematicActive() ? &s->cinematic : nullptr;
    in[0] = bot2.decide(s->arena, s->arena.boss.x, s->arena.boss.z, s->arena.boss.state,
                        s->meal.diners[0].antidotes, true, qte, false);
    s->arena.clearEvents();
    s->step(in, 1u); ++totalTicks;
    if (s->arena.players[0].health <= 0) wd2 = true;
    else if (wd2) { ++rv2; wd2 = false; }
   }
   std::cout << "[Opening Rematch] result=" << (s->progress.openingVictory ? "WIN" : "DEFEAT")
             << " ticks=" << ft2 << " (" << std::fixed << std::setprecision(1) << (ft2 / 60.0) << "s)"
             << " phase=" << s->arena.boss.phase << " bossHP=" << s->arena.targetHealth
             << " p0=" << s->arena.players[0].health << " p1=" << s->arena.players[1].health << " p2=" << s->arena.players[2].health
             << " revives=" << rv2 << " crewDmg=" << s->companions.companionDamageDealt << "\n";
   if (!s->progress.openingVictory) {
    issues.push_back("Opening Rematch was not won with Crew ON");
    // Continue probe into Seals 1..14 + Endgame so we audit the entire campaign in one run.
    s->progress.openingVictory = true;
    s->progress.result = RunResult::Victory;
    s->world.enter(1u);
   }
  }
 }

 // Clear domain show if active and enter world exploration
 clearBlockingModals(*s, totalTicks);
 if (!s->world.exploring) {
  s->world.enter(1u);
 }

 // -------------------------------------------------------------------------
 // 2. All 14 Regional Seals in Campaign Order
 // -------------------------------------------------------------------------
 int sealsWon = 0;
 std::cout << "\n## Seals 1..14 Full Walk & Fight\n";
 for (int sealIdx = 1; sealIdx <= 14; ++sealIdx) {
  clearBlockingModals(*s, totalTicks);
  const auto obj = s->objectiveState();
  if (obj.phase != Session::ObjectivePhase::NextSeal) {
   issues.push_back("Expected NextSeal at seal " + std::to_string(sealIdx) + " got phase=" + std::to_string(static_cast<int>(obj.phase)));
   break;
  }
  const BossId bid = obj.seal;
  const AreaId dest = obj.area;
  std::cout << "Seal " << std::setw(2) << sealIdx << "/14: " << std::left << std::setw(18) << bossShortName(bid)
            << " @ " << std::setw(22) << areaShortName(dest)
            << " (Lv" << s->levels[0].level << ") ... ";
  const bool arrived = navigateToArea(*s, dest, totalTicks, issues);
  if (!arrived) {
   std::cout << "UNREACHABLE!\n";
   break;
  }
  if (s->bossProgress.bosses[static_cast<std::size_t>(bid)].defeated) {
   std::cout << "ALREADY DEFEATED (as gate guard)\n";
   ++sealsWon;
   continue;
  }
  float bx = 0.f, bz = 0.f;
  if (!bossSpotPosition(bid, bx, bz)) {
   issues.push_back("No bossSpotPosition for " + bossShortName(bid));
   std::cout << "NO SPOT!\n";
   break;
  }
  for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
  walkWorldTo(*s, bx, bz, 0.7f, 600, totalTicks);
  challengeBoss(*s, totalTicks);
  if (!s->regional.has_value()) {
   issues.push_back("Confirm at (" + std::to_string(bx) + "," + std::to_string(bz) + ") in " +
                    areaShortName(s->world.area) + " did NOT start " + bossShortName(bid) +
                    " (bossSpotAt=" + bossShortName(s->bossSpotAt(0)) + ")");
   std::cout << "FAILED TO START! (spot=" << bossShortName(s->bossSpotAt(0)) << ")\n";
   break;
  }
  const int maxHp = s->regional->bossMaxHealth();
  int ft = 0, rv = 0, cd = 0;
  const bool won = fightRegionalActive(*s, totalTicks, false, ft, rv, cd);
  std::cout << (won ? "WIN" : "WIPE") << " HP=" << maxHp
            << " time=" << std::fixed << std::setprecision(1) << (ft / 60.0) << "s"
            << " revives=" << rv << " crewDmg=" << cd << "\n";
  if (won) ++sealsWon;
  else {
   issues.push_back("WIPED on Seal " + std::to_string(sealIdx) + " " + bossShortName(bid) +
                    " (HP=" + std::to_string(maxHp) + ", Lv" + std::to_string(s->levels[0].level) + ")");
   break;
  }
 }

 // -------------------------------------------------------------------------
 // 3. Final Golden Chicken Rematch (1200 HP) -> Convergence -> Domain Charge
 // -------------------------------------------------------------------------
 std::cout << "\n## Endgame Spine (Golden Rematch -> Convergence -> Domain Charge -> Susano)\n";
 {
  const auto obj = s->objectiveState();
  std::cout << "Post-14-seals phase=" << static_cast<int>(obj.phase)
            << " seals=" << sealCount(s->bossProgress)
            << " domainUnlocked=" << s->domain.domainUnlocked
            << " chargeAvail=" << s->domain.domainChargeAvailable
            << " guide=\"" << s->explorationGoal() << "\"\n";
 }

 // Navigate to Market for Golden Rematch (1200 HP) — if Domain is already unlocked & available,
 // spend the Domain charge on this rematch directly; otherwise fight rematch, do Convergence, then Domain rematch!
 if (sealsWon == 14) {
  if (!navigateToArea(*s, AreaId::Market, totalTicks, issues)) {
   issues.push_back("Could not reach Market for Golden Rematch");
  } else {
   float gx = 0.f, gz = 0.f;
   bossSpotPosition(BossId::GoldenChicken, gx, gz);
   for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
   walkWorldTo(*s, gx, gz, 0.7f, 600, totalTicks);
   // A pending Market story choice shows on screen in the Market and takes
   // Confirm first, as it does for a human: answer it (default option),
   // then the next Confirm starts the rematch.
   int marketChoices = 0;
   while (marketChoices < 4 && !s->regional.has_value() &&
          storyPendingQuest(s->quests, s->world.visits[0], StoryTrigger::Market) != -1) {
    const int quest = storyPendingQuest(s->quests, s->world.visits[0], StoryTrigger::Market);
    pressConfirm(*s, totalTicks);
    ++marketChoices;
    std::cout << "Market story choice answered before the rematch: quest " << quest << "\n";
   }
   if (s->regional.has_value() && s->regional->id() != BossId::GoldenChicken) {
    issues.push_back("A Market story choice started a fight at the Golden Rematch spot");
   }
   // The story modal holds the world while it is open, so the walk above
   // may not have moved the party. Walk to the spot now that the choices
   // are answered or deferred (the late-night chain defers itself outside
   // 2:13 AM on the second Confirm), as a human would.
   walkWorldTo(*s, gx, gz, 0.7f, 600, totalTicks);
   challengeBoss(*s, totalTicks);
   if (!s->regional.has_value() || s->regional->id() != BossId::GoldenChicken) {
    issues.push_back("Confirm at Golden Rematch spot did not start Golden Rematch");
   } else {
    const bool spendDomainNow = canUseDomain(s->domain);
    const int maxHp = s->regional->bossMaxHealth();
    int ft = 0, rv = 0, cd = 0;
    const bool won = fightRegionalActive(*s, totalTicks, spendDomainNow, ft, rv, cd);
    std::cout << "[Golden Rematch] HP=" << maxHp << " domainSpent=" << spendDomainNow
              << " -> " << (won ? "WIN" : "WIPE") << " (" << std::fixed << std::setprecision(1) << (ft / 60.0)
              << "s, revives=" << rv << ", crewDmg=" << cd << ")\n";
    if (!won) issues.push_back("WIPED on Final Golden Chicken Rematch (1200 HP)");
   }
  }

  // Test Convergence ritual on Worcester Common (7 bowls) — runnable even if Domain woke early!
  if (convergenceEarned(s->bossProgress)) {
   if (!navigateToArea(*s, AreaId::WorcesterCommon, totalTicks, issues)) {
    issues.push_back("Could not reach Worcester Common for Convergence");
   } else {
    for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
    walkWorldTo(*s, kConvergenceX, kConvergenceZ, 0.8f, 600, totalTicks);
    // Walk through all 7 Convergence bowls (if Domain was not yet unlocked, bowl 7 unlocks it)
    if (!s->domain.domainUnlocked) {
     for (int b = 0; b < 7 && !s->convergence.complete; ++b) {
      pressConfirm(*s, totalTicks);
      for (int wt = 0; wt < 250 && s->convergence.active; ++wt) { s->step(makeIdle(1u), 1u); ++totalTicks; }
     }
     std::cout << "[Convergence] complete=" << s->convergence.complete
               << " domainUnlocked=" << s->domain.domainUnlocked << "\n";
     if (!s->domain.domainUnlocked) issues.push_back("Convergence did not unlock Domain");
    }
   }
  }

  // If Susano gate is not open yet (e.g. Domain unlocked after first rematch), run Domain Charge rematch!
  if (!susanoGateOpen(s->bossProgress, s->domain)) {
   if (!s->domain.domainChargeAvailable) s->restUntilMorning();
   if (navigateToArea(*s, AreaId::Market, totalTicks, issues)) {
    float gx = 0.f, gz = 0.f;
    bossSpotPosition(BossId::GoldenChicken, gx, gz);
    for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
    walkWorldTo(*s, gx, gz, 0.7f, 600, totalTicks);
    challengeBoss(*s, totalTicks);
    if (s->regional.has_value()) {
     int ft = 0, rv = 0, cd = 0;
     const bool won = fightRegionalActive(*s, totalTicks, true, ft, rv, cd);
     std::cout << "[Domain Charge Rematch] -> " << (won ? "WIN" : "WIPE")
               << " (" << std::fixed << std::setprecision(1) << (ft / 60.0) << "s)\n";
     if (!won) issues.push_back("WIPED on Domain Charge Golden Rematch");
    }
   }
  }

  // -------------------------------------------------------------------------
  // 4. Secret Susano Gate -> Susano Chicken (2000 HP, 5 stages) -> Complete!
  // -------------------------------------------------------------------------
  std::cout << "[Susano Gate] open=" << susanoGateOpen(s->bossProgress, s->domain)
            << " phase=" << static_cast<int>(s->objectiveState().phase)
            << " guide=\"" << s->explorationGoal() << "\"\n";
  if (!susanoGateOpen(s->bossProgress, s->domain)) {
   issues.push_back("Susano gate failed to open after 14 seals + Domain Golden Rematch");
  } else {
   if (navigateToArea(*s, AreaId::WorcesterCommon, totalTicks, issues)) {
    for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
    walkWorldTo(*s, kConvergenceX, kConvergenceZ, 0.8f, 600, totalTicks);
    // Two Confirm presses: first offers Susano choice, second enters hidden arena!
    pressConfirm(*s, totalTicks);
    if (!s->susanoChoice.active) {
     issues.push_back("First Confirm at open Susano gate did not offer SusanoChoice");
    } else {
     pressConfirm(*s, totalTicks);
     if (!s->regional.has_value() || s->regional->id() != BossId::SusanoChicken) {
      issues.push_back("Second Confirm at SusanoChoice did not start SusanoChicken fight");
     } else {
      const int maxHp = s->regional->bossMaxHealth();
      int ft = 0, rv = 0, cd = 0;
      const bool won = fightRegionalActive(*s, totalTicks, canUseDomain(s->domain), ft, rv, cd);
      std::cout << "[SUSANO CHICKEN] HP=" << maxHp << " -> " << (won ? "WIN" : "WIPE")
                << " (" << std::fixed << std::setprecision(1) << (ft / 60.0)
                << "s, revives=" << rv << ", crewDmg=" << cd
                << ", bestStage=" << s->bossProgress.susanoBestStage << ")\n";
      std::cout << "[Post-Susano] phase=" << static_cast<int>(s->objectiveState().phase)
                << " ambientText=\"" << s->ambientText << "\"\n";
      if (!won) issues.push_back("WIPED on Susano Chicken (stage " + std::to_string(s->bossProgress.susanoBestStage) + "/5)");
      if (won && s->ambientText.find("THE FIFTH BOWL") == std::string::npos) {
       issues.push_back("BUG: Susano victory ambientText clobbered THE FIFTH BOWL banner!");
      }
      if (won && s->objectiveState().phase != Session::ObjectivePhase::Complete) {
       issues.push_back("Post-Susano objective phase is not ObjectivePhase::Complete");
      }
      if (won) {
       const std::string summary = s->campaignCompleteSummary(1u);
       std::cout << "\n--- Campaign Complete Summary ---\n" << summary << "\n---------------------------------\n";
       if (summary.find("THE FIFTH BOWL - CAMPAIGN COMPLETE") == std::string::npos ||
           summary.find("Seals: 14/14") == std::string::npos) {
        issues.push_back("CampaignCompleteSummary missing expected content");
       }
      }
     }
    }
   }
  }

  // -------------------------------------------------------------------------
  // 5. Optional Pigs Audit (Chashu Emperor, Tonkotsu Titan, Truffle Tyrant)
  // -------------------------------------------------------------------------
  std::cout << "\n## Optional Pigs Audit (All 3 Pigs Reachable & Winnable)\n";
  const std::array<BossId, 3> pigs{BossId::ChashuEmperor, BossId::TonkotsuTitan, BossId::TruffleTyrant};
  for (BossId pid : pigs) {
   const AreaId parea = bossMapArea(pid);
   std::cout << "Pig: " << std::left << std::setw(18) << bossShortName(pid)
             << " @ " << std::setw(22) << areaShortName(parea) << " ... ";
   if (!navigateToArea(*s, parea, totalTicks, issues)) {
    std::cout << "UNREACHABLE!\n";
    continue;
   }
   if (s->bossProgress.bosses[static_cast<std::size_t>(pid)].defeated) {
    std::cout << "ALREADY DEFEATED\n";
    continue;
   }
   float px = 0.f, pz = 0.f;
   bossSpotPosition(pid, px, pz);
   for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
   walkWorldTo(*s, px, pz, 0.7f, 600, totalTicks);
   challengeBoss(*s, totalTicks);
   if (!s->regional.has_value() || s->regional->id() != pid) {
    issues.push_back("Failed to start optional Pig " + bossShortName(pid));
    std::cout << "FAILED TO START!\n";
    continue;
   }
   const int maxHp = s->regional->bossMaxHealth();
   int ft = 0, rv = 0, cd = 0;
   const bool won = fightRegionalActive(*s, totalTicks, false, ft, rv, cd);
   std::cout << (won ? "WIN" : "WIPE") << " HP=" << maxHp
             << " time=" << std::fixed << std::setprecision(1) << (ft / 60.0) << "s"
             << " revives=" << rv << " crewDmg=" << cd << "\n";
   if (!won) issues.push_back("WIPED on optional Pig " + bossShortName(pid));
  }

  // 6. Technocopia Lobby & Research Audit (12/12 districts reachable)
  if (navigateToArea(*s, AreaId::PortlandStreet, totalTicks, issues)) {
   for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
   walkWorldTo(*s, kTechnocopiaEntranceX, kTechnocopiaEntranceZ, 1.0f, 600, totalTicks);
   pressConfirm(*s, totalTicks);
   if (s->world.area == AreaId::TechnocopiaLobby) {
    for (int c = 0; c < 40 && s->world.gateCooldown > 0; ++c) { s->step(makeIdle(1u), 1u); ++totalTicks; }
    walkWorldTo(*s, kTechnocopiaElevatorX, kTechnocopiaElevatorZ, 0.7f, 600, totalTicks);
    pressConfirm(*s, totalTicks);
   }
   const std::string fullSummary = s->campaignCompleteSummary(1u);
   if (fullSummary.find("Districts: 12/12") == std::string::npos) {
    issues.push_back("Expected 12/12 districts after visiting Technocopia Lobby & Research");
   }
  }
 }

 std::cout << "\n=== SUMMARY: seals=" << sealsWon << "/14, totalSimTime="
           << std::fixed << std::setprecision(1) << (totalTicks / 60.0)
           << "s, level=" << s->levels[0].level << ", issues=" << issues.size() << " ===\n";
 for (const auto& iss : issues) std::cout << "  ISSUE: " << iss << "\n";
 return issues.empty() ? 0 : 1;
}
