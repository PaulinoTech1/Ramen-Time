#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include "arena.h"
#include "bosses/zone_shape.h"
#include "players.h"
#include "world.h"

namespace ramen {

// PLAY-SOLO-1 (Phase 3): Deterministic NPC companions ("the crew") drawn from
// unused player identities (Theo, Wren, ...), plus optional solo Second Wind.
//
// Hard invariants:
// - 100% transient: NEVER serialized into any save record, NEVER writes to
//   npc_memory.h or meal.diners.
// - When crewEnabled == false && secondWindEnabled == false, every method is a
//   zero-cost no-op so HOST_BENCH_CHECKSUM and existing replays stay bit-identical.
// - Deterministic: pure function of simulation state (no wall clock, no RNG).
// - Companions NEVER press menu/Circle outside combat, NEVER confirm dialogue,
//   gates, counters, or NPCs, and NEVER drive the exploration tether anchor.
// - Companion damage is capped to <= 35% of bossMaxHealth per fight so the
//   human player stays the protagonist (D-2).
inline constexpr int kCrewTargetPartySize = 3;
inline constexpr int kCrewMaxCompanions = 2;
// Shown after a second loss to the same boss with crew off (session.h
// regionalWipeRetryLine). Names the lobby path exactly as the menus do.
inline constexpr const char* kCrewHelpTip = "Crew companions can fight beside you: Pause, Return to Main Menu, tick Crew companions, then Continue.";
inline constexpr int kCrewDamageCapPercent = 35;
inline constexpr int kCrewReactionDelayTicks = 12;
inline constexpr int kCrewThrowIntervalTicks = 44;
inline constexpr int kSecondWindDownTicks = 180; // 3.0 s at 60 Hz

struct CompanionState {
 bool crewEnabled{false};
 bool secondWindEnabled{false};

 // Transient bitmask of slots currently occupied by NPC companions (disjoint from humanMask).
 unsigned mask{0u};
 unsigned lastHumanMask{0u};

 // Per-fight transient tracking (reset on fight start).
 int fightBossMaxHealth{0};
 int companionDamageDealt{0};
 std::array<int, 12> telegraphSeenTicks{};
 std::array<int, 12> throwCooldownTicks{};
 std::array<int, 12> selfAntidotes{};
 std::array<bool, 12> firePulse{};
 // Snapshot of companion eggs in flight at synthesis time (the tick
 // before they can land), so cap accounting can weight a landed egg
 // by its committed damage instead of counting hits. Transient.
 struct EggSnapshot { bool active{false}; int owner{-1}; int damage{0}; bool stacked{false}; };
 std::array<EggSnapshot, 64> eggSnapshot{};
 bool eggSnapshotValid{false};

 // Optional solo Second Wind (D-1): one self-revive at 50 HP after 3s downed.
 bool secondWindUsed{false};
 int secondWindTimer{0};

 // Crew callouts: character-distinct party voice lines on the beats a
 // player trusts companions for (fight start, human down, revive,
 // victory, new district). Transient, deterministic, rate-limited so
 // the crew never spams: one line per kCrewCalloutCooldownTicks, and
 // the session only shows a pending line when the ambient banner is
 // free, so callouts never clobber objective or victory text.
 enum class CrewCallout { None, FightStart, HumanDown, HumanRevived, Victory, NewDistrict };
 static constexpr int kCrewCalloutCooldownTicks = 600; // 10 s at 60 Hz
 CrewCallout pendingCallout{CrewCallout::None};
 int calloutCooldownTicks{0};
 int calloutCount{0};
 bool calloutWasInFight{false};
 std::array<bool, 12> calloutHumanWasDown{};

 void noteCallout(CrewCallout ev) {
  // Depth 6: a corrupt enum queued at routine priority and spoke a
  // NewDistrict line; only the five authored beats queue.
  if (ev != CrewCallout::FightStart && ev != CrewCallout::HumanDown &&
      ev != CrewCallout::HumanRevived && ev != CrewCallout::Victory &&
      ev != CrewCallout::NewDistrict) return;
  if (!crewEnabled || (mask & 4095u) == 0u) return;
  // Queue priority: urgent beats (down/revived/victory) replace
  // anything, a fight start replaces district routine, and a routine
  // line never replaces a queued beat. Equal priority: latest wins.
  const auto priority = [](CrewCallout e) {
   switch (e) {
    case CrewCallout::HumanDown:
    case CrewCallout::HumanRevived:
    case CrewCallout::Victory: return 3;
    case CrewCallout::FightStart: return 2;
    case CrewCallout::NewDistrict: return 1;
    default: return 0;
   }
  };
  if (priority(ev) >= priority(pendingCallout)) pendingCallout = ev;
 }

 // Observe fight beats once per session step. Pure edge detection on
 // arena state; crew-off is a zero-cost no-op.
 void observeCallouts(const Arena& arena, unsigned humanMask, bool inFight) {
  if (calloutCooldownTicks > 0) --calloutCooldownTicks;
  if (!crewEnabled || (mask & 4095u) == 0u) { pendingCallout = CrewCallout::None; return; }
  if (inFight && !calloutWasInFight) noteCallout(CrewCallout::FightStart);
  calloutWasInFight = inFight;
  // Stale beats expire: fight beats queued behind a busy banner do
  // not surface after the fight ends, and district routine does not
  // surface mid-fight. Victory stays valid after the fight.
  if (!inFight && (pendingCallout == CrewCallout::FightStart ||
                   pendingCallout == CrewCallout::HumanDown ||
                   pendingCallout == CrewCallout::HumanRevived))
   pendingCallout = CrewCallout::None;
  if (inFight && pendingCallout == CrewCallout::NewDistrict)
   pendingCallout = CrewCallout::None;
  if (!inFight) { calloutHumanWasDown.fill(false); return; }
  for (int i = 0; i < 12; ++i) {
   if ((humanMask & (1u << static_cast<unsigned>(i))) == 0) {
    // Presence churn is not a revive: a human who leaves downed and
    // rejoins fresh must not edge HumanRevived on the stale flag.
    calloutHumanWasDown[static_cast<std::size_t>(i)] = false;
    continue;
   }
   const bool down = arena.players[static_cast<std::size_t>(i)].health <= 0;
   if (down && !calloutHumanWasDown[static_cast<std::size_t>(i)])
    noteCallout(CrewCallout::HumanDown);
   if (!down && calloutHumanWasDown[static_cast<std::size_t>(i)])
    noteCallout(CrewCallout::HumanRevived);
   calloutHumanWasDown[static_cast<std::size_t>(i)] = down;
  }
 }

 // Take the pending callout line if the cooldown allows. Speaker
 // rotates across companion slots so Theo and Wren both talk; each
 // identity has its own phrasing per beat (night-shift kid vs student).
 std::string takeCallout() {
  if (pendingCallout != CrewCallout::FightStart &&
      pendingCallout != CrewCallout::HumanDown &&
      pendingCallout != CrewCallout::HumanRevived &&
      pendingCallout != CrewCallout::Victory &&
      pendingCallout != CrewCallout::NewDistrict) {
   pendingCallout = CrewCallout::None; // corrupt beat speaks nothing
   return {};
  }
  if (calloutCooldownTicks > 0) return {};
  int speaker = -1, seen = 0;
  for (int c = 0; c < 12; ++c) if (isCompanion(c)) ++seen;
  if (seen == 0) { pendingCallout = CrewCallout::None; return {}; }
  // Text depth 4: a corrupt negative count picked speaker -1 and
  // indexed the line table out of bounds; the rotation wraps.
  int pick = ((calloutCount % seen) + seen) % seen;
  for (int c = 0; c < 12; ++c) if (isCompanion(c) && pick-- == 0) { speaker = c; break; }
  const CrewCallout ev = pendingCallout;
  pendingCallout = CrewCallout::None;
  calloutCooldownTicks = kCrewCalloutCooldownTicks;
  if (calloutCount < 100000) ++calloutCount; else calloutCount = 0;
  const std::string name = playerName(static_cast<unsigned>(speaker));
  // One line per identity per beat: the crew fills whichever slots
  // the humans left free, so no companion speaks another person's
  // voice under their own name (crew_voice.h holds the same rule for
  // victory/wipe/arrival/counter moments).
  static constexpr std::array<std::array<const char*, 5>, 12> kLines{{
   {{"Order is in. First bowl of the day, make it count.",
     "Down! Stay with me, I am right here.",
     "Back up. Morning is not over yet.",
     "Shop is ours. Same time tomorrow.",
     "New street. I know where the regulars sit."}},
   {{"Order's in. Watch the wings, I have your flank.",
     "Down! Hold on, I am coming to you.",
     "Back up. Eat first, heroics second.",
     "Shop's ours. Checkpoint earned, bowl's on the house.",
     "New streets. I know a counter near here, probably."}},
   {{"Bowl's ordered, thesis defended. Stay in my sight line.",
     "You are down. Do not move, I am already moving.",
     "Revived. For the record, that was statistically close.",
     "Seal taken. I am citing this fight in my next paper.",
     "New district. Noting every ramen shop we pass."}},
   {{"Still awake. Point me at the boss, I will handle the rest.",
     "Down? Not on my watch. Coming.",
     "Up again. The night is still young.",
     "Won. Now somebody owes me a 2 AM bowl.",
     "Quiet streets. My favorite kind of new."}},
   {{"Delivery route ends here. Bowl first, boss second. Actually boss first.",
     "Down! Fastest route to you, already on it.",
     "Back up. No tip required.",
     "Delivered: one victory, still hot.",
     "New district. I can find any address here by steam."}},
   {{"Measured the arena twice. Throw when I call it.",
     "Down. Calculating the shortest path to you.",
     "Revived. Tolerances held, barely.",
     "Victory within spec. The numbers never lied.",
     "New district. Mapping broth density as we walk."}},
   {{"This fight has composition. Let us make it art.",
     "Down! Hold that pose, I am coming.",
     "Back up. The piece is not finished.",
     "Gallery-worthy. Preferably with noodles.",
     "New corner, new light. And probably ramen."}},
   {{"Inspecting the boss. Standards apply, even here.",
     "Down. Unacceptable. I am fixing it.",
     "Revived. Do not make me grade that again.",
     "Acceptable performance. High praise, from me.",
     "New district. The standards travel with me."}},
   {{"Notebook open. I have seen this pattern before.",
     "Down! I marked your position, coming now.",
     "Back up. Writing down what hit you.",
     "Noted and underlined. Twice.",
     "New page. Sketching the landmarks as we go."}},
   {{"Five-star potential here. Do not embarrass the review.",
     "Down! One star for that hit. Coming to fix it.",
     "Revived. The review continues.",
     "Five stars. Pending only the bowl itself.",
     "New neighborhood. Reviewing it before the menu."}},
   {{"Same stool energy, new boss. Let us eat.",
     "Down? Same crew, same rescue. Coming.",
     "Back up. Yesterday's ending was worse.",
     "Better ending than yesterday. Again tomorrow.",
     "Unfamiliar stool territory. Proceeding with respect."}},
   {{"Hypothesis: we win. Let us test it.",
     "Down! Variables changed. Adjusting, coming to you.",
     "Revived. Experiment continues.",
     "Hypothesis confirmed. Broth remains undefeated.",
     "Fresh variables. Excellent. Observe the broth."}},
  }};
  const int beat = ev == CrewCallout::FightStart ? 0
      : ev == CrewCallout::HumanDown ? 1
      : ev == CrewCallout::HumanRevived ? 2
      : ev == CrewCallout::Victory ? 3 : 4;
  return name + ": " + kLines[static_cast<std::size_t>(speaker)]
                             [static_cast<std::size_t>(beat)];
 }

 void resetForFight(int bossMaxHp) {
  fightBossMaxHealth = std::max(0, bossMaxHp);
  companionDamageDealt = 0;
  telegraphSeenTicks.fill(0);
  throwCooldownTicks.fill(18);
  selfAntidotes.fill(1);
  firePulse.fill(false);
  eggSnapshotValid = false;
  secondWindUsed = false;
  secondWindTimer = 0;
 }

 bool isCompanion(int slot) const {
  return slot >= 0 && slot < 12 && (mask & (1u << static_cast<unsigned>(slot))) != 0;
 }

 static int countBits(unsigned m) {
  int n = 0;
  for (unsigned i = 0; i < 12; ++i) if ((m & (1u << i)) != 0) ++n;
  return n;
 }

 static int desiredCount(unsigned humanMask, bool enabled) {
  if (!enabled) return 0;
  const int h = countBits(humanMask & 4095u);
  if (h <= 0) return 0;
  return std::clamp(kCrewTargetPartySize - h, 0, kCrewMaxCompanions);
 }

 // Reconcile companion slots with live human presence.
 // - A human joining a slot occupied by a companion immediately displaces that
 //   companion (never two bodies in one slot).
 // - Outside a fight, adds/removes companions to match desiredCount().
 // - Mid-fight, only vacates slots claimed by a newly joined human; other
 //   departures wait for the next safe beat.
 void syncSlots(unsigned humanMask, bool inFight) {
  humanMask &= 4095u;
  mask &= 4095u; // depth 6: bits past slot 11 are not party members
  lastHumanMask = humanMask;
  if (!crewEnabled) {
   mask = 0u;
   return;
  }
  // Immediate collision resolution: human always owns their slot.
  mask &= ~humanMask;
  if (inFight) return;

  const int target = desiredCount(humanMask, crewEnabled);
  int current = countBits(mask);

  // Drop excess companions from highest slot downward.
  for (int i = 11; i >= 0 && current > target; --i) {
   const unsigned bit = 1u << static_cast<unsigned>(i);
   if ((mask & bit) != 0) {
    mask &= ~bit;
    --current;
   }
  }
  // Fill missing companions from lowest free slot upward (Theo, Wren, ...).
  for (int i = 0; i < 12 && current < target; ++i) {
   const unsigned bit = 1u << static_cast<unsigned>(i);
   if ((humanMask & bit) == 0 && (mask & bit) == 0) {
    mask |= bit;
    ++current;
   }
  }
 }

 unsigned effectivePresence(unsigned humanMask) const {
  return (humanMask & 4095u) | ((mask & 4095u) & ~(humanMask & 4095u));
 }

 int maxAllowedDamage() const {
  // Depth 6: 64-bit, saturating. A corrupt huge boss HP overflowed
  // the 35% cap in int and wrapped it near zero.
  const long long cap = static_cast<long long>(std::max(0, fightBossMaxHealth)) *
                        kCrewDamageCapPercent / 100;
  return static_cast<int>(std::min<long long>(
      cap, std::numeric_limits<int>::max()));
 }

 bool damageCapReached() const {
  return fightBossMaxHealth > 0 &&
         std::max(0, companionDamageDealt) >= maxAllowedDamage();
 }

 // Damage already committed: dealt plus companion eggs still in flight
 // (stacked eggs counted at their 1.5x hit-time value). The cap gate
 // uses this projection; counting dealt alone overshot the 35% cap in
 // 13/14 measured regional fights because eggs in flight and same-tick
 // double fire landed after the gate had already passed.
 int projectedDamage(const Arena& arena) const {
  // Depth 6: saturating 64-bit. Negative dealt bought cap headroom
  // and a corrupt stacked egg wrapped the projection back under it.
  long long total = std::max(0, companionDamageDealt);
  for (const auto& e : arena.eggs)
   if (e.active && isCompanion(e.owner)) {
    const long long dmg = std::max(0, e.damage);
    total += e.stacked ? (dmg * 3 + 1) / 2 : dmg;
   }
  return static_cast<int>(std::min<long long>(
      total, std::numeric_limits<int>::max()));
 }

 // May the crew commit `amount` more damage this tick, given damage
 // already reserved by an earlier companion in the same synthesis?
 bool canDeal(const Arena& arena, int amount, int reservedThisTick) const {
  if (fightBossMaxHealth <= 0) return true;
  return static_cast<long long>(projectedDamage(arena)) +
             std::max(0, reservedThisTick) + std::max(0, amount) <=
         maxAllowedDamage();
 }

 // Worst-case damage one companion egg can commit, mirroring the
 // arena's egg construction (soy, build percent, full-charge
 // multipliers) plus impact flats and the stacked 1.5x. The cap gate
 // reserves this, not the nominal 10/30: a build-scaled or stacked
 // egg committed past the gate overshoots the 35% protagonist cap
 // before observeBossDamage ever sees it land.
 static int worstEggDamage(const Arena& arena, int slot, bool fullCharge,
                           bool stacked) {
  // Depth 6: a corrupt slot indexed the build table out of bounds;
  // it reserves more than any cap so the gate refuses.
  if (slot < 0 || slot >= 12) return std::numeric_limits<int>::max() / 2;
  const auto& b = arena.build[static_cast<std::size_t>(slot)];
  long long dmg = static_cast<long long>(
                      eggDamage(arena.soy[static_cast<std::size_t>(slot)],
                                fullCharge ? 30 : 10)) *
                  b.eggDamagePercent / 100;
  if (fullCharge) {
   if (b.tareReduction) dmg = dmg * 125 / 100;
   if (b.masteryChargedDamage > 0) dmg = dmg * (100 + b.masteryChargedDamage) / 100;
   if (b.darkTare) dmg = dmg * (100 + b.synergyBonus(15)) / 100;
   if (b.grandEmulsion) dmg = dmg * (100 + b.synergyBonus(25)) / 100;
   if (b.heavyNoodle) dmg = dmg * 115 / 100;
   if (b.heavyMiso) dmg = dmg * (100 + b.synergyBonus(15)) / 100;
   if (b.pressureDouble) dmg *= 2;
   if (b.thunderingShoyu) dmg += b.synergyBonus(5);
   if (b.garlicMark) dmg += 3;
  }
  if (b.spicyMiso) dmg += b.synergyBonus(5);
  if (stacked) dmg = (dmg * 3 + 1) / 2;
  return static_cast<int>(std::clamp<long long>(
      dmg, 0, std::numeric_limits<int>::max() / 2));
 }

 // Signed safety margin at a point against the drawn telegraph zones:
 // positive is safe ground, negative is inside danger (or outside a
 // safe-zone complement). Circle/bar/segment margins are exact;
 // cone/wedge use an angular approximation. Overstating danger is
 // fair; the crew reads the same zones the renderer draws.
 static float zoneMargin(const VisibleZones& vz, float x, float z) {
  // Depth 6: corrupt count read past the 12 shape slots; a
  // non-finite point is danger, never safe ground.
  if (!std::isfinite(x) || !std::isfinite(z)) return -1e9f;
  float margin = 1e9f;
  const int count = std::clamp(vz.count, 0,
                               static_cast<int>(vz.shapes.size()));
  for (int i = 0; i < count; ++i) {
   const ZoneShape& s = vz.shapes[static_cast<std::size_t>(i)];
   float m = 0.f;
   switch (s.kind) {
    case ZoneKind::Circle: {
     const float d = std::sqrt((x - s.x) * (x - s.x) + (z - s.z) * (z - s.z));
     m = d - s.radius;
     break;
    }
    case ZoneKind::BarX: m = std::fabs(x - s.x) - s.radius; break;
    case ZoneKind::BarZ: m = std::fabs(z - s.z) - s.radius; break;
    case ZoneKind::Segment: {
     const float vx = s.x2 - s.x, vz2 = s.z2 - s.z;
     const float len2 = vx * vx + vz2 * vz2;
     float t = len2 > 0.f ? ((x - s.x) * vx + (z - s.z) * vz2) / len2 : 0.f;
     t = std::clamp(t, 0.f, 1.f);
     const float dx = x - (s.x + vx * t), dz = z - (s.z + vz2 * t);
     m = std::sqrt(dx * dx + dz * dz) - s.radius;
     break;
    }
    case ZoneKind::Cone:
    case ZoneKind::Wedge: {
     const float dx = x - s.x, dz = z - s.z;
     const float d = std::sqrt(dx * dx + dz * dz);
     if (d > s.radius) { m = d - s.radius; break; }
     if (d < 0.01f) { m = -s.radius; break; }
     const float cosang = (dx * s.x2 + dz * s.z2) / d;
     const float need = s.kind == ZoneKind::Cone
        ? std::sqrt(std::max(0.f, s.param)) : s.param;
     m = (need - cosang) * d;
     break;
    }
   }
   if (s.safe) m = -m;
   if (std::isfinite(m)) margin = std::min(margin, m);
  }
  return margin;
 }

 // Observe companion egg hits from arena events (called after Arena/Encounter step).
 // Estimates damage conservatively from actual boss HP drop attributed to companion hits.
 void observeBossDamage(const Arena& arena, int bossHpBefore, int bossHpAfter) {
  const bool hadSnapshot = eggSnapshotValid;
  eggSnapshotValid = false;
  if ((mask & 4095u) == 0u || bossHpBefore <= bossHpAfter) return;
  const long long delta = static_cast<long long>(bossHpBefore) - bossHpAfter;
  if (hadSnapshot) {
   // Weight by committed egg damage: snapshot eggs that left flight
   // while their owner registered an impact landed this tick.
   // Hit-count attribution leaked the cap when a companion's big
   // egg landed beside a human tap (counted half the drop) and
   // starved the crew in the mirror case.
   long long accounted = 0;
   for (std::size_t e = 0; e < arena.eggs.size(); ++e) {
    const auto& snap = eggSnapshot[e];
    if (!snap.active || !isCompanion(snap.owner)) continue;
    if (arena.eggs[e].active && arena.eggs[e].owner == snap.owner &&
        arena.eggs[e].damage == snap.damage) continue; // still flying
    if ((arena.players[static_cast<std::size_t>(snap.owner)].events & 4u) == 0)
     continue; // expired or blocked, no impact
    const long long snapDmg = std::max(0, snap.damage);
    accounted += snap.stacked ? snapDmg * 3 / 2 : snapDmg;
   }
   if (accounted > 0) {
    companionDamageDealt = static_cast<int>(std::min<long long>(
        static_cast<long long>(std::max(0, companionDamageDealt)) +
            std::min(accounted, delta),
        std::numeric_limits<int>::max()));
    return;
   }
  }
  int compHits = 0, totalHits = 0;
  for (int i = 0; i < 12; ++i) {
   if ((arena.players[static_cast<std::size_t>(i)].events & 4u) != 0) {
    ++totalHits;
    if (isCompanion(i)) ++compHits;
   }
  }
  if (compHits > 0 && totalHits > 0) {
   companionDamageDealt = static_cast<int>(std::min<long long>(
       static_cast<long long>(std::max(0, companionDamageDealt)) +
           (delta * compHits + totalHits - 1) / totalHits,
       std::numeric_limits<int>::max()));
  }
 }

 // Nearest living companion to a point: the one crew member assigned to
 // a revive/cure channel. The other companion covers (evade, cure,
 // charge, throw priorities) instead of duplicating the same channel,
 // so a downed human gets one rescuer and one covering thrower.
 int assignedHelper(const Arena& arena, float tx, float tz) const {
  if (!std::isfinite(tx) || !std::isfinite(tz)) return -1;
  int best = -1;
  float bestD = 1e9f;
  for (int c = 0; c < 12; ++c) {
   if (!isCompanion(c)) continue;
   const auto& p = arena.players[static_cast<std::size_t>(c)];
   if (p.health <= 0) continue;
   const float dx = p.x - tx, dz = p.z - tz;
   const float d = dx * dx + dz * dz;
   if (d < bestD) { bestD = d; best = c; }
  }
  return best;
 }

 // Shop furniture awareness for the crew (revive/poison playability
 // 2026-12-10). Regional arenas impose solid shop props (tables flush
 // against the side walls, counters, cloche tables). The crew steered
 // straight at a rescue target, so a player downed in the pocket behind
 // a wall-flush table was never reached: the rescuer pressed into the
 // table's face for the rest of the fight and the party wiped (Truffle
 // Tyrant shop table at (-6.2,2.6), balance seed 5). Boxes are grown by
 // the 0.32 body radius, the same footprint the Arena resolves.
 // The grounded regional boss body is solid too (collision.h
 // separateBoss, 1.12 centre to centre): in Census Hen's queue-rail
 // lanes it plugs the lane, and a stand point inside it can never be
 // reached either.
 static constexpr float kCrewBodyRadius = 0.32f;
 static constexpr float kCrewBossBodyClear = 1.17f; // separateBoss radius 1.12 plus a margin
 static bool regionalBodyAt(const Arena& arena, float& bx, float& bz) {
  if (arena.combat || !arena.fightTargetValid || !std::isfinite(arena.fightTargetX) || !std::isfinite(arena.fightTargetZ)) return false;
  bx = arena.fightTargetX; bz = arena.fightTargetZ;
  return true;
 }
 static bool inShopFurniture(const Arena& arena, float x, float z) {
  if (!arena.shopCollisionEnabled) return false;
  float bx, bz;
  if (regionalBodyAt(arena, bx, bz) && (x - bx) * (x - bx) + (z - bz) * (z - bz) < kCrewBossBodyClear * kCrewBossBodyClear) return true;
  const auto colliders = bossShopColliders(arena.shopBossId);
  for (int i = 0; i < colliders.count; ++i)
   if (insideShopProp(colliders.props[static_cast<std::size_t>(i)], x, z, kCrewBodyRadius)) return true;
  return false;
 }
 // Entry parameter (0..1) of the segment into the open box, or 2 when
 // the segment never enters it. Starting on the face counts as outside,
 // so a walker pressed against a table can still slide along it.
 static float segmentEntersBox(float x0, float z0, float x1, float z1,
                               float minX, float maxX, float minZ, float maxZ) {
  const float eps = 1e-4f;
  float t0 = 0.f, t1 = 1.f;
  const float d[2] = {x1 - x0, z1 - z0}, p[2] = {x0, z0};
  const float lo[2] = {minX + eps, minZ + eps}, hi[2] = {maxX - eps, maxZ - eps};
  for (int a = 0; a < 2; ++a) {
   if (std::abs(d[a]) < 1e-7f) { if (p[a] <= lo[a] || p[a] >= hi[a]) return 2.f; continue; }
   float ta = (lo[a] - p[a]) / d[a], tb = (hi[a] - p[a]) / d[a];
   if (ta > tb) std::swap(ta, tb);
   t0 = std::max(t0, ta); t1 = std::min(t1, tb);
   if (t0 >= t1) return 2.f;
  }
  return t0;
 }
 // Unit direction from (fx,fz) toward (tx,tz). When a shop prop blocks
 // the straight line, a breadth-first search over a 0.25-unit grid of
 // the fight floor finds the way round (two props can overlap into one
 // barrier, as Truffle's wall table and cloche table do, leaving only
 // the corridor along the back wall). The walker aims at the farthest
 // path cell it can see in a straight line. Stateless, fixed arrays, no
 // allocation; runs only while the line is blocked. Returns false (and
 // the plain direction) when nothing blocks or no path exists.
 static constexpr float kCrewGrid = 0.25f;
 static constexpr int kCrewGridMaxX = 86, kCrewGridMaxZ = 39; // 10.5 half-width market floor, z -4.5..5
 static bool steerAroundFurniture(const Arena& arena, float fx, float fz, float tx, float tz,
                                  float& dirX, float& dirZ) {
  float dx = tx - fx, dz = tz - fz;
  float d = std::sqrt(dx * dx + dz * dz);
  dirX = d > 1e-6f ? dx / d : 0.f; dirZ = d > 1e-6f ? dz / d : 0.f;
  if (!arena.shopCollisionEnabled || d < 1e-4f || !std::isfinite(d)) return false;
  const auto colliders = bossShopColliders(arena.shopBossId);
  const float r = kCrewBodyRadius;
  float bodyX = 0.f, bodyZ = 0.f;
  const bool body = regionalBodyAt(arena, bodyX, bodyZ);
  auto lineBlocked = [&](float ax, float az, float bx, float bz) {
   if (body) { // segment passes through the boss body (a walker already touching it may leave)
    const float sx = bx - ax, sz = bz - az, len2 = sx * sx + sz * sz;
    const float u = len2 > 1e-8f ? std::clamp(((bodyX - ax) * sx + (bodyZ - az) * sz) / len2, 0.f, 1.f) : 0.f;
    const float qx = ax + sx * u - bodyX, qz = az + sz * u - bodyZ;
    const float startD2 = (ax - bodyX) * (ax - bodyX) + (az - bodyZ) * (az - bodyZ);
    if (qx * qx + qz * qz < 1.12f * 1.12f && startD2 >= 1.12f * 1.12f - 1e-3f && u > 0.f) return true;
   }
   for (int i = 0; i < colliders.count; ++i) {
    const auto& c = colliders.props[static_cast<std::size_t>(i)];
    if (segmentEntersBox(ax, az, bx, bz, c.x - c.hx - r, c.x + c.hx + r, c.z - c.hz - r, c.z + c.hz + r) <= 1.f) return true;
   }
   return false;
  };
  if (!lineBlocked(fx, fz, tx, tz)) return false;
  const float hw = arena.playerHalfWidth();
  const int nx = std::min(kCrewGridMaxX, static_cast<int>(2.f * hw / kCrewGrid) + 1);
  const int nz = kCrewGridMaxZ;
  const int n = nx * nz;
  auto cellX = [&](int c) { return -hw + static_cast<float>(c % nx) * kCrewGrid; };
  auto cellZ = [&](int c) { return -4.5f + static_cast<float>(c / nx) * kCrewGrid; };
  auto cellOf = [&](float x, float z) {
   const int ix = std::clamp(static_cast<int>(std::lround((x + hw) / kCrewGrid)), 0, nx - 1);
   const int iz = std::clamp(static_cast<int>(std::lround((z + 4.5f) / kCrewGrid)), 0, nz - 1);
   return iz * nx + ix;
  };
  std::array<std::uint8_t, kCrewGridMaxX * kCrewGridMaxZ> solid{};
  std::array<std::int16_t, kCrewGridMaxX * kCrewGridMaxZ> dist{};
  std::array<std::int16_t, kCrewGridMaxX * kCrewGridMaxZ> queue{};
  for (int c = 0; c < n; ++c) { solid[static_cast<std::size_t>(c)] = inShopFurniture(arena, cellX(c), cellZ(c)) ? 1 : 0; dist[static_cast<std::size_t>(c)] = -1; }
  // Snap an endpoint onto the nearest open cell (a target lying against
  // furniture, or a walker pressed onto a face).
  auto openCell = [&](float x, float z) {
   int best = -1; float bestD = 1e9f;
   const int c0 = cellOf(x, z);
   for (int oz = -3; oz <= 3; ++oz) for (int ox = -3; ox <= 3; ++ox) {
    const int ix = c0 % nx + ox, iz = c0 / nx + oz;
    if (ix < 0 || iz < 0 || ix >= nx || iz >= nz) continue;
    const int c = iz * nx + ix;
    if (solid[static_cast<std::size_t>(c)]) continue;
    const float ddx = cellX(c) - x, ddz = cellZ(c) - z, dd = ddx * ddx + ddz * ddz;
    if (dd < bestD) { bestD = dd; best = c; }
   }
   return best;
  };
  const int goal = openCell(tx, tz), start = openCell(fx, fz);
  if (goal < 0 || start < 0) return false;
  int head = 0, tail = 0;
  dist[static_cast<std::size_t>(goal)] = 0; queue[static_cast<std::size_t>(tail++)] = static_cast<std::int16_t>(goal);
  while (head < tail && dist[static_cast<std::size_t>(start)] < 0) {
   const int c = queue[static_cast<std::size_t>(head++)];
   const int ix = c % nx, iz = c / nx;
   for (int k = 0; k < 4; ++k) {
    const int jx = ix + (k == 0 ? 1 : k == 1 ? -1 : 0), jz = iz + (k == 2 ? 1 : k == 3 ? -1 : 0);
    if (jx < 0 || jz < 0 || jx >= nx || jz >= nz) continue;
    const int j = jz * nx + jx;
    if (solid[static_cast<std::size_t>(j)] || dist[static_cast<std::size_t>(j)] >= 0) continue;
    dist[static_cast<std::size_t>(j)] = static_cast<std::int16_t>(dist[static_cast<std::size_t>(c)] + 1);
    queue[static_cast<std::size_t>(tail++)] = static_cast<std::int16_t>(j);
   }
  }
  if (dist[static_cast<std::size_t>(start)] < 0) return false;
  // Walk the path downhill; aim at the farthest cell still in sight.
  int cur = start, aim = -1;
  for (int steps = 0; steps < n && dist[static_cast<std::size_t>(cur)] > 0; ++steps) {
   const int ix = cur % nx, iz = cur / nx; int next = -1;
   for (int k = 0; k < 4; ++k) {
    const int jx = ix + (k == 0 ? 1 : k == 1 ? -1 : 0), jz = iz + (k == 2 ? 1 : k == 3 ? -1 : 0);
    if (jx < 0 || jz < 0 || jx >= nx || jz >= nz) continue;
    const int j = jz * nx + jx;
    if (dist[static_cast<std::size_t>(j)] >= 0 && dist[static_cast<std::size_t>(j)] < dist[static_cast<std::size_t>(cur)]) { next = j; break; }
   }
   if (next < 0) break;
   cur = next;
   if (lineBlocked(fx, fz, cellX(cur), cellZ(cur))) break;
   aim = cur;
  }
  if (aim < 0) { // nothing beyond the first step is in sight: take the first step
   const int ix = start % nx, iz = start / nx;
   for (int k = 0; k < 4 && aim < 0; ++k) {
    const int jx = ix + (k == 0 ? 1 : k == 1 ? -1 : 0), jz = iz + (k == 2 ? 1 : k == 3 ? -1 : 0);
    if (jx < 0 || jz < 0 || jx >= nx || jz >= nz) continue;
    const int j = jz * nx + jx;
    if (dist[static_cast<std::size_t>(j)] >= 0 && dist[static_cast<std::size_t>(j)] < dist[static_cast<std::size_t>(start)]) aim = j;
   }
   if (aim < 0) aim = start;
  }
  dx = cellX(aim) - fx; dz = cellZ(aim) - fz; d = std::sqrt(dx * dx + dz * dz);
  if (d < 1e-4f) return false;
  dirX = dx / d; dirZ = dz / d;
  return true;
 }

 // Stand point for a revive/cure channel: within interact range of the
 // target but outside any active hazard pool, so the rescuer does not
 // stand in poison/ash to channel. Tries the approach side first, then
 // rotates around the target; falls back to the approach point when the
 // pool covers every candidate (channel from the least-bad spot).
 bool channelStandPoint(const Arena& arena, bool isCombatArena,
                        float tx, float tz, float fromX, float fromZ,
                        float& outX, float& outZ) const {
  if (!std::isfinite(tx) || !std::isfinite(tz) ||
      !std::isfinite(fromX) || !std::isfinite(fromZ)) {
   outX = 0.f; outZ = 0.f; return false; // depth 6: fail closed
  }
  float ax = fromX - tx, az = fromZ - tz;
  const float ad = std::sqrt(ax * ax + az * az);
  if (ad > 0.01f) { ax /= ad; az /= ad; } else { ax = 0.f; az = 1.f; }
  outX = tx + ax * 1.05f;
  outZ = tz + az * 1.05f;
  const float halfWidth = arena.playerHalfWidth();
  const auto reachable = [halfWidth](float x, float z) {
   return std::abs(x) <= halfWidth && z >= -4.5f && z <= 5.f;
  };
  // Revive/poison playability (2026-12-10): a stand point inside shop
  // furniture can never be reached, so the rescuer pressed into the
  // table forever. Regional arenas rotate off furniture the same way
  // the combat arena rotates off hazard pools.
  if (!isCombatArena) {
   if (!inShopFurniture(arena, outX, outZ)) return false;
   // The open candidate nearest the rescuer, on a fixed world-axis
   // ring: rotating from the approach angle flipped the pick from one
   // side of a prop to the other as the rescuer moved, and it dithered
   // in place (Tonkotsu centre tank vessel). Nearest is self-reinforcing.
   float bestD2 = 1e18f; bool found = false;
   for (float ring : {1.05f, 1.65f})
    for (int k = 0; k < 16; ++k) {
     const float ang = static_cast<float>(k) * 0.39269908f; // 22.5-degree steps
     const float px = tx + std::cos(ang) * ring, pz = tz + std::sin(ang) * ring;
     if (!reachable(px, pz) || inShopFurniture(arena, px, pz)) continue;
     const float d2 = (px - fromX) * (px - fromX) + (pz - fromZ) * (pz - fromZ);
     if (d2 < bestD2) { bestD2 = d2; outX = px; outZ = pz; found = true; }
    }
   return found;
  }
  auto inPool = [&](float px, float pz) {
   for (int h = 0; h < 4; ++h) {
    if (!arena.boss.hazardActive[h]) continue;
    const float hx = px - arena.boss.hazardX[h];
    const float hz = pz - arena.boss.hazardZ[h];
    if (hx * hx + hz * hz < 1.55f * 1.55f) return true;
   }
   return false;
  };
  if (reachable(outX, outZ) && !inPool(outX, outZ)) return false;
  outX = std::clamp(outX, -halfWidth, halfWidth);
  outZ = std::clamp(outZ, -4.5f, 5.f);
  // Revive range is 1.75 and pool danger radius is 1.55, so a stand
  // point at 1.65 from a target lying in a pool centre channels from
  // dry ground. Try rotated approach points, then the wider ring.
  for (float ring : {1.05f, 1.65f}) {
   for (int k = 0; k < 8; ++k) {
    const float ang = static_cast<float>(k) * 0.78539816f; // 45-degree steps
    const float ca = std::cos(ang), sa = std::sin(ang);
    const float rx = ax * ca - az * sa, rz = ax * sa + az * ca;
    const float px = tx + rx * ring, pz = tz + rz * ring;
    if (reachable(px, pz) && !inPool(px, pz)) { outX = px; outZ = pz; return true; }
   }
  }
  return true; // pool covers every candidate: least-bad approach point
 }

 // Deterministic combat AI policy for all active companions.
 // Writes ordinary Input structs into companion slots (never touches human slots).
 // `zones` is the regional boss's drawn telegraph zones (nullptr in the
 // main arena, whose environmental threats are read from the boss
 // directly). The crew avoids the same ground the player is warned off.
 void synthesizeCombatInputs(std::array<Input, 12>& inputs, const Arena& arena,
                             unsigned humanMask, float bx, float bz, BossState bstate,
                             bool isCombatArena, bool allowCure = true,
                             const VisibleZones* zones = nullptr) {
  if ((mask & 4095u) == 0u) return;
  humanMask &= 4095u;
  for (std::size_t e = 0; e < arena.eggs.size(); ++e) {
   const auto& egg = arena.eggs[e];
   eggSnapshot[e] = {egg.active, egg.owner, egg.damage, egg.stacked};
  }
  eggSnapshotValid = true;

  // Locate the lead human anchor and any charging human.
  int chargingHuman = -1;
  int leadHuman = -1;
  for (int i = 0; i < 12; ++i) {
   const auto& hp = arena.players[static_cast<std::size_t>(i)];
   if ((humanMask & (1u << static_cast<unsigned>(i))) != 0) {
    if (leadHuman < 0) leadHuman = i;
    if (hp.health > 0 && hp.charging && chargingHuman < 0) chargingHuman = i;
   }
  }

  // Revive/cure triage assignment: each downed teammate (humans first,
  // then crew) claims the nearest unassigned living companion, so two
  // downed teammates are worked in parallel instead of both companions
  // piling onto the first.
  std::array<int, 12> reviveAssignment{};
  std::array<int, 12> cureAssignment{};
  reviveAssignment.fill(-1);
  cureAssignment.fill(-1);
  {
   std::array<int, 12> downed{};
   int downedCount = 0;
   for (int pass = 0; pass < 2; ++pass)
    for (int i = 0; i < 12; ++i) {
     const bool human = (humanMask & (1u << static_cast<unsigned>(i))) != 0;
     if ((pass == 0) != human) continue;
     if (!human && !isCompanion(i)) continue;
     if (arena.players[static_cast<std::size_t>(i)].health <= 0)
      downed[static_cast<std::size_t>(downedCount++)] = i;
    }
   std::array<bool, 12> claimed{};
   claimed.fill(false);
   for (int d = 0; d < downedCount; ++d) {
    const int target = downed[static_cast<std::size_t>(d)];
    const auto& tp = arena.players[static_cast<std::size_t>(target)];
    int best = -1;
    float bestDist = 1e18f;
    for (int c = 0; c < 12; ++c) {
     if (!isCompanion(c) || claimed[static_cast<std::size_t>(c)]) continue;
     const auto& cp = arena.players[static_cast<std::size_t>(c)];
     if (cp.health <= 0) continue;
     const float dx = tp.x - cp.x, dz = tp.z - cp.z;
     const float dist = dx * dx + dz * dz;
     if (dist < bestDist) { bestDist = dist; best = c; }
    }
    if (best >= 0) {
     reviveAssignment[static_cast<std::size_t>(best)] = target;
     claimed[static_cast<std::size_t>(best)] = true;
    }
   }
   // Union with companion refinement: a leftover companion covers
   // instead of piling onto the single downed human; only the
   // assigned (nearest) companion channels.
   // Cure triage mirrors revive: distinct poisoned humans, nearest
   // crew. The revive-assigned companion is excluded: it channels
   // the revive first, so assigning it the cure too left the other
   // companion idle and the poisoned human uncured.
   std::array<bool, 12> cureClaimed{};
   cureClaimed.fill(false);
   // Humans first, then crew: a poisoned companion whose own
   // antidote is spent is cured by the other companion instead of
   // ticking down while the crew throws. A companion still holding
   // its antidote self-cures, so no channel is wasted on it.
   for (int pass = 0; pass < 2; ++pass)
   for (int i = 0; i < 12; ++i) {
    const bool human = (humanMask & (1u << static_cast<unsigned>(i))) != 0;
    if ((pass == 0) != human) continue;
    if (!human && (!isCompanion(i) ||
                   selfAntidotes[static_cast<std::size_t>(i)] > 0)) continue;
    const auto& hp = arena.players[static_cast<std::size_t>(i)];
    if (hp.health <= 0 || hp.poisonDoses <= 0) continue;
    int best = -1;
    float bestDist = 1e18f;
    for (int c = 0; c < 12; ++c) {
     if (c == i || !isCompanion(c) || cureClaimed[static_cast<std::size_t>(c)] ||
         claimed[static_cast<std::size_t>(c)]) continue;
     const auto& cp = arena.players[static_cast<std::size_t>(c)];
     if (cp.health <= 0) continue;
     const float dx = hp.x - cp.x, dz = hp.z - cp.z;
     const float dist = dx * dx + dz * dz;
     if (dist < bestDist) { bestDist = dist; best = c; }
    }
    if (best >= 0) {
     cureAssignment[static_cast<std::size_t>(best)] = i;
     cureClaimed[static_cast<std::size_t>(best)] = true;
    }
   }
  }
  int reservedDamage = 0;

  int compOrd = 0;
  for (int c = 0; c < 12; ++c) {
   if (!isCompanion(c)) continue;
   const int myOrd = compOrd++;
   Input in{};
   in.connected = true;
   in.cancel = false;

   const auto& me = arena.players[static_cast<std::size_t>(c)];
   if (me.health <= 0 || !std::isfinite(me.x) || !std::isfinite(me.z)) {
    // Depth 6: a non-finite companion emits neutral input, never
    // NaN movement/aim into the arena step that follows.
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Self-antidote if poisoned (uses companion's transient 1-per-fight supply).
   if (me.poisonDoses > 0 && selfAntidotes[static_cast<std::size_t>(c)] > 0) {
    in.guard = true;
   }

   const float safeBx = std::isfinite(bx) ? bx : me.x;
   const float safeBz = std::isfinite(bz) ? bz : me.z - 1.f;
   const float dxB = safeBx - me.x;
   const float dzB = safeBz - me.z;
   const float distB = std::sqrt(dxB * dxB + dzB * dzB);
   const float dirBx = distB > 0.01f ? dxB / distB : 0.f;
   const float dirBz = distB > 0.01f ? dzB / distB : -1.f;
   in.aimX = dirBx;
   in.aimZ = dirBz;

   // Track telegraph reaction delay.
   if (bstate == BossState::Telegraph || bstate == BossState::Execute) {
    if (telegraphSeenTicks[static_cast<std::size_t>(c)] < 100000) ++telegraphSeenTicks[static_cast<std::size_t>(c)]; // saturate: a fight stuck in Telegraph accrues forever otherwise
   } else {
    telegraphSeenTicks[static_cast<std::size_t>(c)] = 0;
   }

   // Combat-arena environmental threats (Golden Chicken fireballs, BlackHole, ash/poison pools, Amaterasu flame).
   bool envDanger = false;
   bool envDodge = false;
   float envX = 0.f, envZ = 0.f;
   if (isCombatArena) {
    if (arena.boss.blackHoleActive) {
     const float bhx = me.x - arena.boss.blackHoleX;
     const float bhz = me.z - arena.boss.blackHoleZ;
     const float bhd = std::sqrt(bhx * bhx + bhz * bhz);
     if (bhd < 4.5f) {
      envDanger = true;
      envDodge = (bhd < 2.6f);
      envX = bhd > 0.01f ? bhx / bhd : ((myOrd % 2 == 0) ? 1.f : -1.f);
      envZ = bhd > 0.01f ? bhz / bhd : 0.5f;
     }
    }
    if (!envDanger) {
     for (const auto& fb : arena.boss.fireballs) {
      if (!fb.active) continue;
      const float fx = me.x - fb.x, fz = me.z - fb.z;
      if (std::sqrt(fx * fx + fz * fz) < 2.3f) {
       const float fspd = std::sqrt(fb.vx * fb.vx + fb.vz * fb.vz);
       envDanger = true;
       envDodge = true;
       if (fspd > 0.01f) { envX = -fb.vz / fspd; envZ = fb.vx / fspd; }
       else { envX = (myOrd % 2 == 0) ? 1.f : -1.f; envZ = 0.f; }
       break;
      }
     }
    }
    if (!envDanger) {
     for (int h = 0; h < 4; ++h) {
      if (!arena.boss.hazardActive[h]) continue;
      const float hx = me.x - arena.boss.hazardX[h];
      const float hz = me.z - arena.boss.hazardZ[h];
      const float hd = std::sqrt(hx * hx + hz * hz);
      if (hd < 1.55f) {
       envDanger = true;
       envX = hd > 0.01f ? hx / hd : ((myOrd % 2 == 0) ? 1.f : -1.f);
       envZ = hd > 0.01f ? hz / hd : 0.5f;
       break;
      }
     }
    }
    if (!envDanger && arena.boss.flameContact(me.x, me.z, arena.ticks)) {
     envDanger = true;
     envDodge = true;
     envX = (myOrd % 2 == 0) ? 1.f : -1.f;
     envZ = 0.6f;
    }
   }

   // Drawn-zone danger (regional fights): the crew reads the same
   // telegraph ground the player is warned off. Escape direction is
   // the sampled heading with the best safety margin 1.2u ahead.
   const bool lowHp = me.health <= 30;
   float myZoneMargin = 1e9f;
   float zoneEscapeX = 0.f, zoneEscapeZ = 0.f;
   bool zoneThreat = false;
   if (zones != nullptr && zones->count > 0) {
    myZoneMargin = zoneMargin(*zones, me.x, me.z);
    if (myZoneMargin < 0.f &&
        (bstate == BossState::Execute ||
         (bstate == BossState::Telegraph &&
          telegraphSeenTicks[static_cast<std::size_t>(c)] >= kCrewReactionDelayTicks))) {
     zoneThreat = true;
     float bestMargin = -1e18f;
     for (int k = 0; k < 16; ++k) {
      const float ang = static_cast<float>(k + myOrd * 8) * 0.3926991f;
      const float ex = std::cos(ang), ez = std::sin(ang);
      const float px = me.x + ex * 1.2f, pz = me.z + ez * 1.2f;
      // A heading through the arena wall gains no ground: the clamp
      // holds the companion in the zone it was escaping.
      const bool reachable = std::abs(px) <= arena.playerHalfWidth() &&
                             pz >= -4.5f && pz <= 5.f;
      const float m = reachable ? zoneMargin(*zones, px, pz) : -1e17f;
      if (m > bestMargin) { bestMargin = m; zoneEscapeX = ex; zoneEscapeZ = ez; }
     }
    }
   }
   const int reviveTarget = reviveAssignment[static_cast<std::size_t>(c)];
   const bool reviveIsHuman = reviveTarget >= 0 &&
    (humanMask & (1u << static_cast<unsigned>(reviveTarget))) != 0;

   // Priority 1a: Revive an assigned downed human FIRST! (Step out of
   // lethal fireball/flame, or out of an executing zone while still
   // travelling to them, so the revive succeeds; a channel already in
   // reach is held.)
   if (reviveIsHuman) {
    const auto& dh = arena.players[static_cast<std::size_t>(reviveTarget)];
    if (envDodge && me.dodgeCooldown <= 0.f && me.dodgeTime <= 0.f) {
     in.x = envX; in.z = envZ; in.dodge = true;
     inputs[static_cast<std::size_t>(c)] = in;
     continue;
    }
    float sx, sz;
    const bool rerouted = channelStandPoint(arena, isCombatArena, dh.x, dh.z, me.x, me.z, sx, sz);
    const float dx = sx - me.x;
    const float dz = sz - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    const float targetD = std::sqrt((me.x - dh.x) * (me.x - dh.x) + (me.z - dh.z) * (me.z - dh.z));
    if (zoneThreat && bstate == BossState::Execute && targetD > 1.25f) {
     in.x = zoneEscapeX; in.z = zoneEscapeZ;
     if (myZoneMargin < -0.8f && me.dodgeCooldown <= 0.f && me.dodgeTime <= 0.f)
      in.dodge = true;
     inputs[static_cast<std::size_t>(c)] = in;
     continue;
    }
    if (d > 0.08f && (rerouted || targetD > 1.25f) && !(rerouted && !isCombatArena && targetD < 1.65f)) { // a rerouted regional rescuer already in reach channels where it stands (the stand point can orbit a target inside the boss body)
     steerAroundFurniture(arena, me.x, me.z, sx, sz, in.x, in.z); // rounds shop props instead of pressing into them
    } else {
     // Stand completely still and hold Confirm (interact) for 90 ticks.
     in.x = 0.f;
     in.z = 0.f;
     in.interact = true;
    }
    // A held charge diverted to this channel: guard defers its
    // release (the arena never lets an egg leave a guarding hand)
    // instead of firing it unreserved while channeling.
    if (me.charging) in.guard = true;
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 2: Evade environmental hazards, drawn telegraph zones, or
   // a close boss telegraph/execute. A low-HP companion that cannot
   // dodge guards instead of eating the hit at flank spacing.
   const bool bossCloseThreat =
    (bstate == BossState::Telegraph && telegraphSeenTicks[static_cast<std::size_t>(c)] >= kCrewReactionDelayTicks && distB < 4.8f) ||
    (bstate == BossState::Execute && distB < 3.8f);
   if (envDanger || bossCloseThreat || zoneThreat) {
    const float side = (myOrd % 2 == 0) ? 1.f : -1.f;
    float mx = envDanger ? envX
        : zoneThreat ? zoneEscapeX
        : (-dirBz * side * 0.8f - dirBx * 0.6f);
    float mz = envDanger ? envZ
        : zoneThreat ? zoneEscapeZ
        : (dirBx * side * 0.8f - dirBz * 0.6f);
    if (lowHp && !envDanger && !zoneThreat) { mx = -dirBx; mz = -dirBz; }
    const float hw = arena.playerHalfWidth() - 1.f;
    if (me.x > hw && mx > 0) mx = -mx;
    if (me.x < -hw && mx < 0) mx = -mx;
    if (me.z > 4.f && mz > 0) mz = -mz;
    if (me.z < -3.5f && mz < 0) mz = -mz;
    in.x = mx;
    in.z = mz;
    if (me.charging) in.charge = true;  // evading keeps a held charge
    if ((bossCloseThreat || envDodge ||
         (zoneThreat && bstate == BossState::Execute && myZoneMargin < -0.8f)) &&
        me.dodgeCooldown <= 0.f && me.dodgeTime <= 0.f) in.dodge = true;
    else if (lowHp && (bstate == BossState::Telegraph || bstate == BossState::Execute))
     in.guard = true;
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 1b: Revive an assigned downed crew member when no
   // immediate threat is active. Channel stand point keeps the
   // channel at the hazard edge (companion refinement).
   if (reviveTarget >= 0) {
    const auto& dc = arena.players[static_cast<std::size_t>(reviveTarget)];
    float sx, sz;
    const bool rerouted = channelStandPoint(arena, isCombatArena, dc.x, dc.z, me.x, me.z, sx, sz);
    const float dx = sx - me.x;
    const float dz = sz - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    const float targetD = std::sqrt((me.x - dc.x) * (me.x - dc.x) + (me.z - dc.z) * (me.z - dc.z));
    if (d > 0.08f && (rerouted || targetD > 1.25f) && !(rerouted && !isCombatArena && targetD < 1.65f)) { // a rerouted regional rescuer already in reach channels where it stands (the stand point can orbit a target inside the boss body)
     steerAroundFurniture(arena, me.x, me.z, sx, sz, in.x, in.z); // rounds shop props instead of pressing into them
    } else {
     in.x = 0.f;
     in.z = 0.f;
     in.interact = true;
    }
    if (me.charging) in.guard = true; // defer held charge, see Priority 1a
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 3: Cure an assigned poisoned human (unless blocked in
   // Golden Phase 3). Channel stand point as in Priority 1b.
   const int cureTarget = cureAssignment[static_cast<std::size_t>(c)];
   if (cureTarget >= 0 && allowCure && !(isCombatArena && arena.boss.phase == 3)) {
    const auto& ph = arena.players[static_cast<std::size_t>(cureTarget)];
    float sx, sz;
    const bool rerouted = channelStandPoint(arena, isCombatArena, ph.x, ph.z, me.x, me.z, sx, sz);
    const float dx = sx - me.x;
    const float dz = sz - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    const float targetD = std::sqrt((me.x - ph.x) * (me.x - ph.x) + (me.z - ph.z) * (me.z - ph.z));
    if (d > 0.08f && (rerouted || targetD > 1.25f) && !(rerouted && !isCombatArena && targetD < 1.65f)) { // a rerouted regional rescuer already in reach channels where it stands (the stand point can orbit a target inside the boss body)
     steerAroundFurniture(arena, me.x, me.z, sx, sz, in.x, in.z); // rounds shop props instead of pressing into them
    } else {
     in.x = 0.f;
     in.z = 0.f;
     in.interact = true;
    }
    if (me.charging) in.guard = true; // defer held charge, see Priority 1a
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 4: Join a nearby human's charge stack, but only if the
   // stack can still form: members must be touching and start within
   // kChargeStackStartWindowTicks of the seed. Chasing a closed
   // window clusters the crew for area damage and wastes the throw.
   // A low-HP companion does not cluster either. Starting a charge
   // reserves its stacked worst case against the cap, so both
   // companions joining the same stack cannot each pass the gate
   // alone and overshoot together; a charge already held is kept
   // (and reserved) rather than released early by a failed gate.
   const int stackWorst = worstEggDamage(arena, c, true, true);
   if (chargingHuman >= 0 && !lowHp && (me.inventory > 0 || arena.domainActive) &&
       (me.charging || canDeal(arena, stackWorst, reservedDamage))) {
    const auto& ch = arena.players[static_cast<std::size_t>(chargingHuman)];
    const float dx = ch.x - me.x;
    const float dz = ch.z - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    const std::uint64_t seedTick = arena.chargeStartTick[static_cast<std::size_t>(chargingHuman)];
    const int chargeAge = seedTick == 0 || arena.ticks < seedTick
        ? 0 : static_cast<int>(arena.ticks - seedTick);
    const int arrivalTicks = static_cast<int>(
        std::ceil(std::max(0.f, d - 0.95f) / (4.f / 60.f)));
    if (d <= 2.6f &&
        (me.charging || chargeAge + arrivalTicks <= kChargeStackStartWindowTicks)) {
     reservedDamage += stackWorst;
     if (d > 0.95f) {
      in.x = dx / d;
      in.z = dz / d;
      // Walking to the stack with a held charge: guard defers the
      // release instead of letting the egg go solo mid-approach.
      if (me.charging) in.guard = true;
     } else {
      in.x = 0.f;
      in.z = 0.f;
      in.charge = true;
     }
     inputs[static_cast<std::size_t>(c)] = in;
     continue;
    }
   }

   // Priority 4b: Domain (unlimited eggs) is spent on full charges,
   // not uncharged taps. The 35% cap still bounds the crew share;
   // release reserves the stacked worst case against it. A held
   // charge the cap cannot pay for stays held, never released past
   // the cap by falling through to the flank branch.
   if (arena.domainActive && !lowHp && bstate != BossState::Transition &&
       distB < 8.f &&
       (me.charging || canDeal(arena, stackWorst, reservedDamage))) {
    if (me.charging && me.chargeTicks >= 60 &&
        canDeal(arena, stackWorst, reservedDamage)) {
     in.charge = false;  // release the full charge
     reservedDamage += stackWorst;
    } else {
     in.x = 0.f;
     in.z = 0.f;
     in.charge = true;
     if (me.charging) reservedDamage += stackWorst;
    }
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 5: Refill eggs when empty.
   if (me.inventory == 0 && !arena.domainActive) {
    int bestPile = -1;
    float bestScore = 1e9f;
    const int pileCount = arena.wideArena ? Arena::kSupplyCount : 8;
    for (int s = 0; s < pileCount; ++s) {
     const float sx = Arena::supplyX(s), sz = Arena::supplyZ(s);
     const float dp = std::sqrt((sx - me.x) * (sx - me.x) + (sz - me.z) * (sz - me.z));
     const float db = std::sqrt((sx - safeBx) * (sx - safeBx) + (sz - safeBz) * (sz - safeBz));
     const float score = dp + (db < 2.2f ? 6.f : 0.f);
     if (score < bestScore) { bestScore = score; bestPile = s; }
    }
    const float tx = bestPile >= 0 ? Arena::supplyX(bestPile) : Arena::pad(c);
    const float tz = bestPile >= 0 ? Arena::supplyZ(bestPile) : Arena::padZ(c);
    const float dtx = tx - me.x, dtz = tz - me.z;
    const float dt = std::sqrt(dtx * dtx + dtz * dtz);
    if (dt > 0.6f) { in.x = dtx / dt; in.z = dtz / dt; }
    if (arena.nearSupply(me.x, me.z)) in.collect = true;
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 6: Hold flank spacing from the boss (wider when hurt),
   // bounded throwing. Never walk into drawn danger to reach a flank
   // point, and never commit damage past the cap projection.
   const float flankSign = (myOrd % 2 == 0) ? 1.f : -1.f;
   const float flankLat = lowHp ? 3.0f : 2.4f;
   const float flankBack = lowHp ? 4.6f : 3.2f;
   float desiredX = safeBx + (-dirBz * flankSign * flankLat - dirBx * flankBack);
   float desiredZ = safeBz + (dirBx * flankSign * flankLat - dirBz * flankBack);
   if (leadHuman >= 0) {
    const auto& lh = arena.players[static_cast<std::size_t>(leadHuman)];
    // Blend gently toward flanking the human so crew feels coordinated.
    desiredX = desiredX * 0.65f + (lh.x + flankSign * 1.8f) * 0.35f;
    desiredZ = desiredZ * 0.65f + (lh.z + 0.4f) * 0.35f;
   }
   const float hw = arena.playerHalfWidth() - 0.8f;
   desiredX = std::clamp(desiredX, -hw, hw);
   desiredZ = std::clamp(desiredZ, -3.7f, 4.2f);
   if (zones != nullptr && zones->count > 0 &&
       (bstate == BossState::Telegraph || bstate == BossState::Execute) &&
       zoneMargin(*zones, desiredX, desiredZ) < 0.f) {
    desiredX = me.x;
    desiredZ = me.z;
   }
   const float mx = desiredX - me.x;
   const float mz = desiredZ - me.z;
   const float md = std::sqrt(mx * mx + mz * mz);
   if (md > 0.5f) { in.x = mx / md; in.z = mz / md; }
   // A held charge reaching the flank branch releases only if the
   // cap can pay its stacked worst case (reserved for companions
   // synthesized later this tick); otherwise it stays held instead
   // of releasing past the cap by default input.
   if (me.charging) {
    if (canDeal(arena, stackWorst, reservedDamage)) {
     in.charge = false;
     reservedDamage += stackWorst;
    } else {
     in.charge = true;
     reservedDamage += stackWorst;
    }
   }

   if (throwCooldownTicks[static_cast<std::size_t>(c)] > 0) --throwCooldownTicks[static_cast<std::size_t>(c)];
   const int tapWorst = worstEggDamage(arena, c, false, false);
   if (canDeal(arena, tapWorst, reservedDamage) && (me.inventory > 0 || arena.domainActive) &&
       me.throwCooldown <= 0.f && !me.charging &&
       throwCooldownTicks[static_cast<std::size_t>(c)] <= 0 &&
       bstate != BossState::Transition && distB < 8.f) {
    in.fire = true;
    reservedDamage += tapWorst;
    throwCooldownTicks[static_cast<std::size_t>(c)] = kCrewThrowIntervalTicks + (myOrd * 11);
   }
   inputs[static_cast<std::size_t>(c)] = in;
  }
 }

 // Self-cure for companions (consumes their transient 1-per-fight antidote,
 // never touching meal.diners).
 void stepSelfCure(Arena& arena) {
  if (mask == 0u) return;
  for (int c = 0; c < 12; ++c) {
   if (!isCompanion(c)) continue;
   auto& p = arena.players[static_cast<std::size_t>(c)];
   if (p.health > 0 && p.poisonDoses > 0 && selfAntidotes[static_cast<std::size_t>(c)] > 0) {
    p.poisonDoses = 0;
    p.poisonTicks = 0;
    p.events |= 16384u;
    --selfAntidotes[static_cast<std::size_t>(c)];
   }
  }
 }

 // Optional solo Second Wind (D-1): when enabled, solo (no companions), and
 // the lone human is downed for the first time, holds off defeat for 3s then
 // revives them at 50 HP with brief invulnerability.
 bool secondWindPending(const Arena& arena, unsigned humanMask) const {
  if (!secondWindEnabled || secondWindUsed || mask != 0u) return false;
  if (countBits(humanMask & 4095u) != 1) return false;
  if (arena.combat && arena.targetHealth == 0) return false;
  for (int i = 0; i < 12; ++i) {
   if ((humanMask & (1u << static_cast<unsigned>(i))) != 0)
    return arena.players[static_cast<std::size_t>(i)].health <= 0;
  }
  return false;
 }

 // Returns true while Second Wind is actively holding off defeat.
 bool stepSecondWind(Arena& arena, unsigned humanMask) {
  if (!secondWindEnabled || secondWindUsed || mask != 0u) return false;
  if (countBits(humanMask & 4095u) != 1) return false;
  int soloSlot = -1;
  for (int i = 0; i < 12; ++i) if ((humanMask & (1u << static_cast<unsigned>(i))) != 0) { soloSlot = i; break; }
  if (soloSlot < 0) return false;
  auto& p = arena.players[static_cast<std::size_t>(soloSlot)];
  if (p.health > 0) { secondWindTimer = 0; return false; }
  // Depth 6: a corrupt INT_MAX timer overflowed negative on ++ and
  // the solo human never revived; clamp into the countdown range.
  secondWindTimer = std::clamp(secondWindTimer, 0, kSecondWindDownTicks - 1);
  if (++secondWindTimer >= kSecondWindDownTicks) {
   p.health = 50;
   p.connected = true;
   p.poisonDoses = 0;
   p.poisonTicks = 0;
   p.inventory = std::max(6, p.inventory);
   arena.cancelActions(soloSlot);
   p.reviveProtectionTicks = 60;
   p.events |= 128u;
   secondWindUsed = true;
   secondWindTimer = 0;
  }
  return true;
 }

 // Exploration formation: companions smoothly trail the lead human, never
 // drive the tether anchor, and never trigger gates or NPCs.
 void stepExplorationFormation(DistrictWorld& world, unsigned humanMask) {
  if ((mask & 4095u) == 0u || !world.exploring) return;
  int lead = -1;
  for (int i = 0; i < 12; ++i) if ((humanMask & (1u << static_cast<unsigned>(i))) != 0) { lead = i; break; }
  if (lead < 0) return;
  const auto& lw = world.walkers[static_cast<std::size_t>(lead)];
  if (!std::isfinite(lw.x) || !std::isfinite(lw.z)) return;
  int ord = 0;
  for (int c = 0; c < 12; ++c) {
   if (!isCompanion(c)) continue;
   const float ox = (ord % 2 == 0) ? -0.95f : 0.95f;
   const float oz = 0.85f + 0.5f * static_cast<float>(ord / 2);
   const float tx = std::clamp(lw.x + ox, -6.8f, 6.8f);
   const float tz = std::clamp(lw.z + oz, -8.8f, 8.8f);
   auto& cw = world.walkers[static_cast<std::size_t>(c)];
   const float dx = tx - cw.x, dz = tz - cw.z;
   const float d = std::sqrt(dx * dx + dz * dz);
   if (!std::isfinite(cw.x) || !std::isfinite(cw.z)) {
    // Depth 6: NaN distance never passed the snap test, so a corrupt
    // companion walker stayed lost for the session.
    cw.x = tx; cw.z = tz;
    world.walkCycles[static_cast<std::size_t>(c)].step(0.f, 0.f, true, kWalkSpeedPerTick);
   } else if (d > 8.f) {
    // Snap only after gate travel or Market retreat (area-scale jump).
    // A scooter lead (2x walk speed) must never trigger this: catch-up
    // speed below closes a scooter gap without a visible teleport.
    cw.x = tx; cw.z = tz;
    world.walkCycles[static_cast<std::size_t>(c)].step(0.f, 0.f, true, kWalkSpeedPerTick);
   } else if (d > 0.12f) {
    // Catch-up: companions hustle when the lead rides a scooter or the
    // party regroups, easing back to a trail pace near the formation
    // slot so they never orbit the lead at full speed.
    const float pace = d > 1.8f ? 2.3f : (d > 1.0f ? 1.6f : 1.15f);
    const float spd = std::min(d, kWalkSpeedPerTick * pace);
    const float stepX = (dx / d) * spd;
    const float stepZ = (dz / d) * spd;
    cw.x += stepX; cw.z += stepZ;
    world.walkCycles[static_cast<std::size_t>(c)].step(stepX, stepZ, true, kWalkSpeedPerTick);
   } else {
    world.walkCycles[static_cast<std::size_t>(c)].step(0.f, 0.f, true, kWalkSpeedPerTick);
   }
   // Companions are physically present: the same solid props that stop
   // the player stop the crew. Formation targets can sit inside a prop
   // footprint (lead beside the fountain); resolve out with slide
   // assist instead of standing inside the scenery.
   resolvePropCollision(world.area, cw.x, cw.z, static_cast<unsigned>(c), dx, dz);
   // Companions never participate in tether anchoring.
   world.tetherParticipated[static_cast<std::size_t>(c)] = false;
   ++ord;
  }
 }

 // Opening walk-in formation (OutsideMarket / InsideMarket): companions walk
 // cleanly beside the human so they're visibly present from minute 0.
 void stepOpeningFormation(MarketOpening& opening, unsigned humanMask) {
  if ((mask & 4095u) == 0u || !opening.walking()) return;
  int lead = -1;
  for (int i = 0; i < 12; ++i) if ((humanMask & (1u << static_cast<unsigned>(i))) != 0) { lead = i; break; }
  if (lead < 0) return;
  const auto& lw = opening.walkers[static_cast<std::size_t>(lead)];
  if (!std::isfinite(lw.x) || !std::isfinite(lw.z)) return;
  int ord = 0;
  for (int c = 0; c < 12; ++c) {
   if (!isCompanion(c)) continue;
   const float ox = (ord % 2 == 0) ? -0.95f : 0.95f;
   const float oz = 0.75f;
   const float halfW = opening.stage == OpeningStage::InsideMarket ? kMarketPlayerHalfWidth : 6.4f;
   const float tx = std::clamp(lw.x + ox, -halfW, halfW);
   const float tz = std::clamp(lw.z + oz, -4.2f, 4.3f);
   auto& cw = opening.walkers[static_cast<std::size_t>(c)];
   const float dx = tx - cw.x, dz = tz - cw.z;
   const float d = std::sqrt(dx * dx + dz * dz);
   if (!std::isfinite(cw.x) || !std::isfinite(cw.z) || d > 4.f) { cw.x = tx; cw.z = tz; }
   else if (d > 0.12f) {
    const float spd = std::min(d, 0.055f);
    opening.moveWalker(static_cast<unsigned>(c), (dx / d) * spd, (dz / d) * spd);
    opening.walkCycles[static_cast<std::size_t>(c)].step((dx / d) * spd, (dz / d) * spd, true, 0.05f);
   } else {
    opening.walkCycles[static_cast<std::size_t>(c)].step(0.f, 0.f, true, 0.05f);
   }
   ++ord;
  }
 }
};

} // namespace ramen
