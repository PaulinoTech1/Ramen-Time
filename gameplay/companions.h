#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "arena.h"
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
 bool calloutBossWasDefeated{false};
 std::array<bool, 12> calloutHumanWasDown{};

 void noteCallout(CrewCallout ev) {
  if (!crewEnabled || mask == 0u || ev == CrewCallout::None) return;
  // Urgent beats replace a queued routine line; routine never replaces.
  const bool urgent = ev == CrewCallout::HumanDown || ev == CrewCallout::HumanRevived;
  if (pendingCallout == CrewCallout::None || urgent) pendingCallout = ev;
 }

 // Observe fight beats once per session step. Pure edge detection on
 // arena state; crew-off is a zero-cost no-op.
 void observeCallouts(const Arena& arena, unsigned humanMask, bool inFight) {
  if (calloutCooldownTicks > 0) --calloutCooldownTicks;
  if (!crewEnabled || mask == 0u) { pendingCallout = CrewCallout::None; return; }
  if (inFight && !calloutWasInFight) noteCallout(CrewCallout::FightStart);
  calloutWasInFight = inFight;
  const bool defeated = arena.boss.state == BossState::Defeated;
  if (inFight && defeated && !calloutBossWasDefeated) noteCallout(CrewCallout::Victory);
  calloutBossWasDefeated = defeated;
  if (!inFight) { calloutHumanWasDown.fill(false); return; }
  for (int i = 0; i < 12; ++i) {
   if ((humanMask & (1u << static_cast<unsigned>(i))) == 0) continue;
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
  if (pendingCallout == CrewCallout::None || calloutCooldownTicks > 0) return {};
  int speaker = -1, seen = 0;
  for (int c = 0; c < 12; ++c) if (isCompanion(c)) ++seen;
  if (seen == 0) { pendingCallout = CrewCallout::None; return {}; }
  int pick = calloutCount % seen;
  for (int c = 0; c < 12; ++c) if (isCompanion(c) && pick-- == 0) { speaker = c; break; }
  const CrewCallout ev = pendingCallout;
  pendingCallout = CrewCallout::None;
  calloutCooldownTicks = kCrewCalloutCooldownTicks;
  ++calloutCount;
  const std::string name = playerName(static_cast<unsigned>(speaker));
  const bool theo = speaker == 1;
  switch (ev) {
   case CrewCallout::FightStart:
    return name + (theo ? ": Order's in. Watch the wings, I have your flank."
                        : ": Bowl's ordered, thesis defended. Stay in my sight line.");
   case CrewCallout::HumanDown:
    return name + (theo ? ": Down! Hold on, I am coming to you."
                        : ": You are down. Do not move, I am already moving.");
   case CrewCallout::HumanRevived:
    return name + (theo ? ": Back up. Eat first, heroics second."
                        : ": Revived. For the record, that was statistically close.");
   case CrewCallout::Victory:
    return name + (theo ? ": Shop's ours. Checkpoint earned, bowl's on the house."
                        : ": Seal taken. I am citing this fight in my next paper.");
   case CrewCallout::NewDistrict:
    return name + (theo ? ": New streets. I know a counter near here, probably."
                        : ": New district. Noting every ramen shop we pass.");
   default: return {};
  }
 }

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

 // Nearest living companion to a point: the one crew member assigned to
 // a revive/cure channel. The other companion covers (evade, cure,
 // charge, throw priorities) instead of duplicating the same channel,
 // so a downed human gets one rescuer and one covering thrower.
 int assignedHelper(const Arena& arena, float tx, float tz) const {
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

 // Stand point for a revive/cure channel: within interact range of the
 // target but outside any active hazard pool, so the rescuer does not
 // stand in poison/ash to channel. Tries the approach side first, then
 // rotates around the target; falls back to the approach point when the
 // pool covers every candidate (channel from the least-bad spot).
 bool channelStandPoint(const Arena& arena, bool isCombatArena,
                        float tx, float tz, float fromX, float fromZ,
                        float& outX, float& outZ) const {
  float ax = fromX - tx, az = fromZ - tz;
  const float ad = std::sqrt(ax * ax + az * az);
  if (ad > 0.01f) { ax /= ad; az /= ad; } else { ax = 0.f; az = 1.f; }
  outX = tx + ax * 1.05f;
  outZ = tz + az * 1.05f;
  if (!isCombatArena) return false;
  auto inPool = [&](float px, float pz) {
   for (int h = 0; h < 4; ++h) {
    if (!arena.boss.hazardActive[h]) continue;
    const float hx = px - arena.boss.hazardX[h];
    const float hz = pz - arena.boss.hazardZ[h];
    if (hx * hx + hz * hz < 1.55f * 1.55f) return true;
   }
   return false;
  };
  if (!inPool(outX, outZ)) return false;
  // Revive range is 1.75 and pool danger radius is 1.55, so a stand
  // point at 1.65 from a target lying in a pool centre channels from
  // dry ground. Try rotated approach points, then the wider ring.
  for (float ring : {1.05f, 1.65f}) {
   for (int k = 0; k < 8; ++k) {
    const float ang = static_cast<float>(k) * 0.78539816f; // 45-degree steps
    const float ca = std::cos(ang), sa = std::sin(ang);
    const float rx = ax * ca - az * sa, rz = ax * sa + az * ca;
    const float px = tx + rx * ring, pz = tz + rz * ring;
    if (!inPool(px, pz)) { outX = px; outZ = pz; return true; }
   }
  }
  return true; // pool covers every candidate: least-bad approach point
 }

 // Deterministic combat AI policy for all active companions.
 // Writes ordinary Input structs into companion slots (never touches human slots).
 void synthesizeCombatInputs(std::array<Input, 12>& inputs, const Arena& arena,
                             unsigned humanMask, float bx, float bz, BossState bstate,
                             bool isCombatArena, bool allowCure = true) {
  if (mask == 0u) return;
  humanMask &= 4095u;

  // Locate nearest living human anchor + any downed/poisoned/charging human + downed crew.
  int downedHuman = -1;
  int poisonedHuman = -1;
  int chargingHuman = -1;
  int leadHuman = -1;
  int downedCompanion = -1;
  for (int i = 0; i < 12; ++i) {
   const auto& hp = arena.players[static_cast<std::size_t>(i)];
   if ((humanMask & (1u << static_cast<unsigned>(i))) != 0) {
    if (leadHuman < 0) leadHuman = i;
    if (hp.health <= 0 && downedHuman < 0) downedHuman = i;
    if (hp.health > 0 && hp.poisonDoses > 0 && poisonedHuman < 0) poisonedHuman = i;
    if (hp.health > 0 && hp.charging && chargingHuman < 0) chargingHuman = i;
   } else if (isCompanion(i) && hp.health <= 0 && downedCompanion < 0) {
    downedCompanion = i;
   }
  }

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

   // Priority 1a: Revive a downed human FIRST! (Step out of lethal fireball/flame if needed so revive succeeds.)
   // Only the assigned (nearest) companion channels; the other covers.
   if (downedHuman >= 0 &&
       assignedHelper(arena, arena.players[static_cast<std::size_t>(downedHuman)].x,
                      arena.players[static_cast<std::size_t>(downedHuman)].z) == c) {
    if (envDodge && me.dodgeCooldown <= 0.f && me.dodgeTime <= 0.f) {
     in.x = envX; in.z = envZ; in.dodge = true;
     inputs[static_cast<std::size_t>(c)] = in;
     continue;
    }
    const auto& dh = arena.players[static_cast<std::size_t>(downedHuman)];
    float sx, sz;
    const bool rerouted = channelStandPoint(arena, isCombatArena, dh.x, dh.z, me.x, me.z, sx, sz);
    const float dx = sx - me.x;
    const float dz = sz - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    const float targetD = std::sqrt((me.x - dh.x) * (me.x - dh.x) + (me.z - dh.z) * (me.z - dh.z));
    if (d > 0.08f && (rerouted || targetD > 1.25f)) {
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

   // Priority 2: Evade immediate environmental hazards (fireballs, flame, black hole, pools) or boss telegraph/execute.
   const bool bossCloseThreat =
    (bstate == BossState::Telegraph && telegraphSeenTicks[static_cast<std::size_t>(c)] >= kCrewReactionDelayTicks && distB < 4.8f) ||
    (bstate == BossState::Execute && distB < 3.8f);
   if (envDanger || bossCloseThreat) {
    const float side = (myOrd % 2 == 0) ? 1.f : -1.f;
    float mx = envDanger ? envX : (-dirBz * side * 0.8f - dirBx * 0.6f);
    float mz = envDanger ? envZ : (dirBx * side * 0.8f - dirBz * 0.6f);
    const float hw = arena.playerHalfWidth() - 1.f;
    if (me.x > hw && mx > 0) mx = -mx;
    if (me.x < -hw && mx < 0) mx = -mx;
    if (me.z > 4.f && mz > 0) mz = -mz;
    if (me.z < -3.5f && mz < 0) mz = -mz;
    in.x = mx;
    in.z = mz;
    if ((bossCloseThreat || envDodge) && me.dodgeCooldown <= 0.f && me.dodgeTime <= 0.f) in.dodge = true;
    inputs[static_cast<std::size_t>(c)] = in;
    continue;
   }

   // Priority 1b: Revive a downed crew member when humans are safe and no immediate threat is active.
   if (downedCompanion >= 0 && downedCompanion != c &&
       assignedHelper(arena, arena.players[static_cast<std::size_t>(downedCompanion)].x,
                      arena.players[static_cast<std::size_t>(downedCompanion)].z) == c) {
    const auto& dc = arena.players[static_cast<std::size_t>(downedCompanion)];
    float sx, sz;
    const bool rerouted = channelStandPoint(arena, isCombatArena, dc.x, dc.z, me.x, me.z, sx, sz);
    const float dx = sx - me.x;
    const float dz = sz - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    const float targetD = std::sqrt((me.x - dc.x) * (me.x - dc.x) + (me.z - dc.z) * (me.z - dc.z));
    if (d > 0.08f && (rerouted || targetD > 1.25f)) {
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

   // Priority 3: Cure a poisoned human (unless blocked in Golden Phase 3).
   if (poisonedHuman >= 0 && allowCure && !(isCombatArena && arena.boss.phase == 3) &&
       assignedHelper(arena, arena.players[static_cast<std::size_t>(poisonedHuman)].x,
                      arena.players[static_cast<std::size_t>(poisonedHuman)].z) == c) {
    const auto& ph = arena.players[static_cast<std::size_t>(poisonedHuman)];
    float sx, sz;
    const bool rerouted = channelStandPoint(arena, isCombatArena, ph.x, ph.z, me.x, me.z, sx, sz);
    const float dx = sx - me.x;
    const float dz = sz - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    const float targetD = std::sqrt((me.x - ph.x) * (me.x - ph.x) + (me.z - ph.z) * (me.z - ph.z));
    if (d > 0.08f && (rerouted || targetD > 1.25f)) {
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

   // Priority 4: Join a nearby human's charge stack (within 2.6 units).
   if (chargingHuman >= 0 && (me.inventory > 0 || arena.domainActive) && !damageCapReached()) {
    const auto& ch = arena.players[static_cast<std::size_t>(chargingHuman)];
    const float dx = ch.x - me.x;
    const float dz = ch.z - me.z;
    const float d = std::sqrt(dx * dx + dz * dz);
    if (d <= 2.6f) {
     if (d > 0.82f) {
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

   // Priority 6: Hold 2.8-4.2u spacing from boss + flank human, bounded throwing.
   const float flankSign = (myOrd % 2 == 0) ? 1.f : -1.f;
   float desiredX = bx + (-dirBz * flankSign * 2.4f - dirBx * 3.2f);
   float desiredZ = bz + (dirBx * flankSign * 2.4f - dirBz * 3.2f);
   if (leadHuman >= 0) {
    const auto& lh = arena.players[static_cast<std::size_t>(leadHuman)];
    // Blend gently toward flanking the human so crew feels coordinated.
    desiredX = desiredX * 0.65f + (lh.x + flankSign * 1.8f) * 0.35f;
    desiredZ = desiredZ * 0.65f + (lh.z + 0.4f) * 0.35f;
   }
   const float hw = arena.playerHalfWidth() - 0.8f;
   desiredX = std::clamp(desiredX, -hw, hw);
   desiredZ = std::clamp(desiredZ, -3.7f, 4.2f);
   const float mx = desiredX - me.x;
   const float mz = desiredZ - me.z;
   const float md = std::sqrt(mx * mx + mz * mz);
   if (md > 0.5f) { in.x = mx / md; in.z = mz / md; }

   if (throwCooldownTicks[static_cast<std::size_t>(c)] > 0) --throwCooldownTicks[static_cast<std::size_t>(c)];
   if (!damageCapReached() && (me.inventory > 0 || arena.domainActive) && me.throwCooldown <= 0.f &&
       throwCooldownTicks[static_cast<std::size_t>(c)] <= 0 &&
       bstate != BossState::Transition && distB < 8.f) {
    in.fire = true;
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
   if (d > 8.f) {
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
