#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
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

 // Optional solo Second Wind (D-1): one self-revive at 50 HP after 3s downed.
 bool secondWindUsed{false};
 int secondWindTimer{0};

 void resetForFight(int bossMaxHp) {
  fightBossMaxHealth = std::max(0, bossMaxHp);
  companionDamageDealt = 0;
  telegraphSeenTicks.fill(0);
  throwCooldownTicks.fill(18);
  selfAntidotes.fill(1);
  firePulse.fill(false);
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
  return (humanMask & 4095u) | (mask & ~(humanMask & 4095u));
 }

 int maxAllowedDamage() const {
  return (fightBossMaxHealth * kCrewDamageCapPercent) / 100;
 }

 bool damageCapReached() const {
  return fightBossMaxHealth > 0 && companionDamageDealt >= maxAllowedDamage();
 }

 // Damage already committed: dealt plus companion eggs still in flight
 // (stacked eggs counted at their 1.5x hit-time value). The cap gate
 // uses this projection; counting dealt alone overshot the 35% cap in
 // 13/14 measured regional fights because eggs in flight and same-tick
 // double fire landed after the gate had already passed.
 int projectedDamage(const Arena& arena) const {
  int total = companionDamageDealt;
  for (const auto& e : arena.eggs)
   if (e.active && isCompanion(e.owner))
    total += e.stacked ? (e.damage * 3 + 1) / 2 : e.damage;
  return total;
 }

 // May the crew commit `amount` more damage this tick, given damage
 // already reserved by an earlier companion in the same synthesis?
 bool canDeal(const Arena& arena, int amount, int reservedThisTick) const {
  if (fightBossMaxHealth <= 0) return true;
  return projectedDamage(arena) + reservedThisTick + amount <= maxAllowedDamage();
 }

 // Signed safety margin at a point against the drawn telegraph zones:
 // positive is safe ground, negative is inside danger (or outside a
 // safe-zone complement). Circle/bar/segment margins are exact;
 // cone/wedge use an angular approximation. Overstating danger is
 // fair; the crew reads the same zones the renderer draws.
 static float zoneMargin(const VisibleZones& vz, float x, float z) {
  float margin = 1e9f;
  for (int i = 0; i < vz.count; ++i) {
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
   margin = std::min(margin, m);
  }
  return margin;
 }

 // Observe companion egg hits from arena events (called after Arena/Encounter step).
 // Estimates damage conservatively from actual boss HP drop attributed to companion hits.
 void observeBossDamage(const Arena& arena, int bossHpBefore, int bossHpAfter) {
  if (mask == 0u || bossHpBefore <= bossHpAfter) return;
  int compHits = 0, totalHits = 0;
  for (int i = 0; i < 12; ++i) {
   if ((arena.players[static_cast<std::size_t>(i)].events & 4u) != 0) {
    ++totalHits;
    if (isCompanion(i)) ++compHits;
   }
  }
  if (compHits > 0 && totalHits > 0) {
   const int delta = bossHpBefore - bossHpAfter;
   companionDamageDealt += (delta * compHits + totalHits - 1) / totalHits;
  }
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
  if (mask == 0u) return;
  humanMask &= 4095u;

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
  // piling onto the first. A leftover companion still joins the first
  // downed human (single-downed behavior unchanged).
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
   if (downedCount > 0 &&
       (humanMask & (1u << static_cast<unsigned>(downed[0]))) != 0)
    for (int c = 0; c < 12; ++c)
     if (isCompanion(c) && !claimed[static_cast<std::size_t>(c)] &&
         arena.players[static_cast<std::size_t>(c)].health > 0)
      reviveAssignment[static_cast<std::size_t>(c)] = downed[0];
   // Cure triage mirrors revive: distinct poisoned humans, nearest crew.
   std::array<bool, 12> cureClaimed{};
   cureClaimed.fill(false);
   for (int i = 0; i < 12; ++i) {
    if ((humanMask & (1u << static_cast<unsigned>(i))) == 0) continue;
    const auto& hp = arena.players[static_cast<std::size_t>(i)];
    if (hp.health <= 0 || hp.poisonDoses <= 0) continue;
    int best = -1;
    float bestDist = 1e18f;
    for (int c = 0; c < 12; ++c) {
     if (!isCompanion(c) || cureClaimed[static_cast<std::size_t>(c)]) continue;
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
   if (me.health <= 0) {
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Self-antidote if poisoned (uses companion's transient 1-per-fight supply).
   if (me.poisonDoses > 0 && selfAntidotes[static_cast<std::size_t>(c)] > 0) {
    in.guard = true;
   }

   const float dxB = bx - me.x;
   const float dzB = bz - me.z;
   const float distB = std::sqrt(dxB * dxB + dzB * dzB);
   const float dirBx = distB > 0.01f ? dxB / distB : 0.f;
   const float dirBz = distB > 0.01f ? dzB / distB : -1.f;
   in.aimX = dirBx;
   in.aimZ = dirBz;

   // Track telegraph reaction delay.
   if (bstate == BossState::Telegraph || bstate == BossState::Execute) {
    ++telegraphSeenTicks[static_cast<std::size_t>(c)];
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
      const float m = zoneMargin(*zones, me.x + ex * 1.2f, me.z + ez * 1.2f);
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
    const float dx = dh.x - me.x;
    const float dz = dh.z - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    if (envDodge && me.dodgeCooldown <= 0.f && me.dodgeTime <= 0.f) {
     in.x = envX; in.z = envZ; in.dodge = true;
     inputs[static_cast<std::size_t>(c)] = in;
     continue;
    }
    if (zoneThreat && bstate == BossState::Execute && d > 1.25f) {
     in.x = zoneEscapeX; in.z = zoneEscapeZ;
     if (myZoneMargin < -0.8f && me.dodgeCooldown <= 0.f && me.dodgeTime <= 0.f)
      in.dodge = true;
     inputs[static_cast<std::size_t>(c)] = in;
     continue;
    }
    if (d > 1.25f) {
     in.x = dx / d;
     in.z = dz / d;
    } else {
     // Stand completely still and hold Confirm (interact) for 90 ticks.
     in.x = 0.f;
     in.z = 0.f;
     in.interact = true;
    }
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
   // immediate threat is active.
   if (reviveTarget >= 0) {
    const auto& dc = arena.players[static_cast<std::size_t>(reviveTarget)];
    const float dx = dc.x - me.x;
    const float dz = dc.z - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    if (d > 1.25f) {
     in.x = dx / d;
     in.z = dz / d;
    } else {
     in.x = 0.f;
     in.z = 0.f;
     in.interact = true;
    }
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 3: Cure an assigned poisoned human (unless blocked in
   // Golden Phase 3).
   const int cureTarget = cureAssignment[static_cast<std::size_t>(c)];
   if (cureTarget >= 0 && allowCure && !(isCombatArena && arena.boss.phase == 3)) {
    const auto& ph = arena.players[static_cast<std::size_t>(cureTarget)];
    const float dx = ph.x - me.x;
    const float dz = ph.z - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    if (d > 1.25f) {
     in.x = dx / d;
     in.z = dz / d;
    } else {
     in.x = 0.f;
     in.z = 0.f;
     in.interact = true;
    }
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 4: Join a nearby human's charge stack, but only if the
   // stack can still form: members must be touching and start within
   // kChargeStackStartWindowTicks of the seed. Chasing a closed
   // window clusters the crew for area damage and wastes the throw.
   // A low-HP companion does not cluster either.
   if (chargingHuman >= 0 && !lowHp && (me.inventory > 0 || arena.domainActive) &&
       canDeal(arena, 30, reservedDamage)) {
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
     if (d > 0.95f) {
      in.x = dx / d;
      in.z = dz / d;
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
   // release reserves the stacked worst case against it.
   if (arena.domainActive && !lowHp && bstate != BossState::Transition &&
       distB < 8.f && canDeal(arena, 45, reservedDamage)) {
    if (me.charging && me.chargeTicks >= 60) {
     in.charge = false;  // release the full charge
     reservedDamage += 45;
    } else {
     in.x = 0.f;
     in.z = 0.f;
     in.charge = true;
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
     const float db = std::sqrt((sx - bx) * (sx - bx) + (sz - bz) * (sz - bz));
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
   float desiredX = bx + (-dirBz * flankSign * flankLat - dirBx * flankBack);
   float desiredZ = bz + (dirBx * flankSign * flankLat - dirBz * flankBack);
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
   if (me.charging && arena.domainActive) in.charge = true;

   if (throwCooldownTicks[static_cast<std::size_t>(c)] > 0) --throwCooldownTicks[static_cast<std::size_t>(c)];
   if (canDeal(arena, 10, reservedDamage) && (me.inventory > 0 || arena.domainActive) &&
       me.throwCooldown <= 0.f && !me.charging &&
       throwCooldownTicks[static_cast<std::size_t>(c)] <= 0 &&
       bstate != BossState::Transition && distB < 8.f) {
    in.fire = true;
    reservedDamage += 10;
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
  if (mask == 0u || !world.exploring) return;
  int lead = -1;
  for (int i = 0; i < 12; ++i) if ((humanMask & (1u << static_cast<unsigned>(i))) != 0) { lead = i; break; }
  if (lead < 0) return;
  const auto& lw = world.walkers[static_cast<std::size_t>(lead)];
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
   if (d > 4.5f) {
    // Snap after gate travel or Market retreat.
    cw.x = tx; cw.z = tz;
    world.walkCycles[static_cast<std::size_t>(c)].step(0.f, 0.f, true, kWalkSpeedPerTick);
   } else if (d > 0.12f) {
    const float spd = std::min(d, kWalkSpeedPerTick * 1.15f);
    const float stepX = (dx / d) * spd;
    const float stepZ = (dz / d) * spd;
    cw.x += stepX; cw.z += stepZ;
    world.walkCycles[static_cast<std::size_t>(c)].step(stepX, stepZ, true, kWalkSpeedPerTick);
   } else {
    world.walkCycles[static_cast<std::size_t>(c)].step(0.f, 0.f, true, kWalkSpeedPerTick);
   }
   // Companions never participate in tether anchoring.
   world.tetherParticipated[static_cast<std::size_t>(c)] = false;
   ++ord;
  }
 }

 // Opening walk-in formation (OutsideMarket / InsideMarket): companions walk
 // cleanly beside the human so they're visibly present from minute 0.
 void stepOpeningFormation(MarketOpening& opening, unsigned humanMask) {
  if (mask == 0u || !opening.walking()) return;
  int lead = -1;
  for (int i = 0; i < 12; ++i) if ((humanMask & (1u << static_cast<unsigned>(i))) != 0) { lead = i; break; }
  if (lead < 0) return;
  const auto& lw = opening.walkers[static_cast<std::size_t>(lead)];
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
   if (d > 4.f) { cw.x = tx; cw.z = tz; }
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
