#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "arena.h"
#include "boss_arenas.h"
namespace ramen {
// AAA Slices 2.2 & 5.1: Reusable deterministic interactive arena mechanics
// across all 19 BossArenaSpec venues (flagship tuning for KettleWarden,
// BlizzardBroody, and RailConductor; lane/current/sector/alcove primitives
// for all remaining 16 venues). Zero save impact; gated behind
// arena.combatJuiceEnabled so HOST_BENCH_CHECKSUM=3329 stays bit-identical.
enum class ArenaHazardPhase : int { Idle = 0, Telegraph = 1, Active = 2 };

struct ArenaHazardZone {
 float x{}, z{}, hx{}, hz{};
 ArenaHazardPhase phase{ArenaHazardPhase::Idle};
 float r{0.96f}, g{0.62f}, b{0.20f};
};

struct ArenaMechanicState {
 std::array<ArenaHazardZone, 4> zones{};
 int zoneCount{0};
 bool icePatchActive{false};
 float windPushX{0.f};
};

// RT-10 (Grok Bot, 2026-12-13): signature arena hazards. Each boss whose
// name suggests a floor pattern gets its own (named in boss_signatures.h):
// same 240-tick cycle as the shared primitives (50-tick Telegraph, then a
// 45-tick Active window, then Idle), so every zone is outlined before it
// can chip, the dodge window matches the existing fair window, and the RT-9
// cover rule (arenaCoverShelters) still protects anyone hugging a structure.
// Moving hazards (Express Train, Rolling Pork Log) telegraph their whole
// lane and then sweep a segment along it. Kettle, Blizzard, Brine and
// Golden keep their existing patterns (already name-themed). Pure function
// of (id, ticks): deterministic and replayable.
inline bool signatureArenaHazard(BossId id, std::uint64_t ticks, ArenaMechanicState& st) {
 const auto& spec = bossArenaSpec(id);
 const int cycle = static_cast<int>(ticks % 240u);
 const int k = static_cast<int>((ticks / 240u) % 6u);
 const ArenaHazardPhase ph = (cycle >= 145 && cycle < 195) ? ArenaHazardPhase::Telegraph
                           : (cycle >= 195) ? ArenaHazardPhase::Active : ArenaHazardPhase::Idle;
 const float sweep = ph == ArenaHazardPhase::Active ? static_cast<float>(cycle - 195) / 44.f : 0.f; // 0..1 across Active
 auto add = [&](float x, float z, float hx, float hz) {
  if (st.zoneCount < 4) st.zones[static_cast<std::size_t>(st.zoneCount++)] = {x, z, hx, hz, ph, spec.hazardR, spec.hazardG, spec.hazardB};
 };
 switch (id) {
  case BossId::CensusHen: add(0.f, -2.6f + 2.6f * static_cast<float>(k % 3), 7.2f, 0.85f); return true; // Roll Call: one row stamped
  case BossId::Glassbeak: if (k % 2 == 0) add(0.f, 0.6f, 7.2f, 0.5f); else add(0.f, 0.25f, 0.5f, 4.75f); return true; // Prism Beam
  case BossId::RailConductor: { // Express Train
   if (ph != ArenaHazardPhase::Active) { add(0.f, 0.f, 7.2f, 1.35f); return true; }
   const float dir = (k % 2 == 0) ? 1.f : -1.f;
   add(dir * (-6.f + 12.f * sweep), 0.f, 1.6f, 1.35f); return true;
  }
  case BossId::ChalkComb: { // Chalk Lines: three parallel lines, the set shifts each cycle
   static constexpr float lx[2][3]{{-4.5f, 0.f, 4.5f}, {-5.6f, -2.25f, 2.25f}};
   for (int i = 0; i < 3; ++i) add(lx[k % 2][i], 0.25f, 0.35f, 4.75f);
   return true;
  }
  case BossId::LatticeBantam: { const bool a = k % 2 == 0; add(a ? -4.4f : -1.3f, 3.0f, 1.0f, 1.2f); add(a ? 1.3f : 4.4f, 3.0f, 1.0f, 1.2f); return true; } // Gantry Drop
  case BossId::OrchardHen: { // Falling Fruit: 4 of 8 spots
   static constexpr float sx[8]{-5.f, -2.f, 1.f, 4.f, -4.f, -1.f, 2.f, 5.f};
   static constexpr float sz[8]{-3.2f, -3.2f, -3.2f, -3.2f, 0.4f, 0.4f, 0.4f, 0.4f};
   for (int i = 0; i < 4; ++i) { const int s = (i * 2 + k) % 8; add(sx[s], sz[s], 0.7f, 0.7f); }
   return true;
  }
  case BossId::ChimneyRooster: add(-2.4f, 0.25f, 0.8f, 4.75f); add(2.4f, 0.25f, 0.8f, 4.75f); return true; // Soot Columns
  case BossId::Bellringer: { // Toll Ring: square ring, wider each toll
   const float r = 1.6f + 1.1f * static_cast<float>(k % 3); // 1.6, 2.7, 3.8: the widest ring stays clear of the north counter
   add(0.f, -r, r + 0.3f, 0.3f); add(0.f, r, r + 0.3f, 0.3f); add(-r, 0.f, 0.3f, r); add(r, 0.f, 0.3f, r);
   return true;
  }
  case BossId::ArchivistChick: add(0.f, 0.f, 2.6f, 2.2f); return true; // Quiet Please: the reading room
  case BossId::BrothBroker: if (k % 2 == 0) add(0.f, 0.f, 3.0f, 2.3f); else { add(-5.4f, 0.25f, 1.4f, 3.0f); add(5.4f, 0.25f, 1.4f, 3.0f); } return true; // Market Crash
  case BossId::LanternFowl: if (k % 2 == 0) add(0.f, 0.25f, 2.6f, 4.0f); else { add(-5.4f, 0.25f, 1.4f, 4.0f); add(5.4f, 0.25f, 1.4f, 4.0f); } return true; // Flare
  case BossId::ChashuEmperor: { // Rolling Pork Log
   if (ph != ArenaHazardPhase::Active) { add(0.f, (k % 2 == 0) ? -1.6f : 1.9f, 7.2f, 1.0f); return true; }
   const float dir = (k % 2 == 0) ? 1.f : -1.f;
   add(dir * (-6.f + 12.f * sweep), (k % 2 == 0) ? -1.6f : 1.9f, 1.2f, 1.0f); return true;
  }
  case BossId::TonkotsuTitan: { const bool a = k % 2 == 0; add(a ? -3.f : 3.f, -1.6f, 1.0f, 1.0f); add(a ? 3.f : -3.f, 2.2f, 1.0f, 1.0f); return true; } // Broth Geyser
  case BossId::TruffleTyrant: if (k % 2 == 0) add(0.f, 0.25f, 1.6f, 4.0f); else { add(-4.6f, 0.25f, 1.6f, 4.0f); add(4.6f, 0.25f, 1.6f, 4.0f); } return true; // Spore Cloud
  case BossId::SusanoChicken: { const int j = k % 3; add(0.f, -2.f + 2.f * static_cast<float>(j), 7.2f, 0.45f); add(-3.f + 3.f * static_cast<float>(j), 0.25f, 0.45f, 4.75f); return true; } // Storm Cross
  default: return false;
 }
}

inline ArenaMechanicState evaluateArenaMechanics(BossId id, std::uint64_t ticks) {
 ArenaMechanicState st{};
 if (signatureArenaHazard(id, ticks, st)) return st;
 const auto& spec = bossArenaSpec(id);
 const int cycle = static_cast<int>(ticks % 240u);

 switch (spec.shape) {
  case ArenaShape::SplitLanes: {
   // Flagship 1: Kettle Warden (Canal Pressure House) — staggered floor steam vents
   // Alternating west/east pairs: 45-tick amber telegraph -> 40-tick steam burst
   const bool eastPair = ((ticks / 180u) % 2u) == 1u;
   const int phaseTick = static_cast<int>(ticks % 180u);
   const ArenaHazardPhase ph = (phaseTick >= 95 && phaseTick < 140) ? ArenaHazardPhase::Telegraph
                             : (phaseTick >= 140) ? ArenaHazardPhase::Active : ArenaHazardPhase::Idle;
   st.zoneCount = 2;
   st.zones[0] = {eastPair ? 4.5f : -4.5f, -2.2f, 1.05f, 1.55f, ph, spec.hazardR, spec.hazardG, spec.hazardB};
   st.zones[1] = {eastPair ? 4.5f : -4.5f,  2.2f, 1.05f, 1.55f, ph, spec.hazardR, spec.hazardG, spec.hazardB};
   break;
  }
  case ArenaShape::ShelteredSnowfield: {
   // Flagship 2: Blizzard Broody (Elm Park Snowfield) — central low-friction ice + periodic wind gusts
   st.icePatchActive = true;
   const int phaseTick = static_cast<int>(ticks % 240u);
   const ArenaHazardPhase ph = (phaseTick >= 140 && phaseTick < 185) ? ArenaHazardPhase::Telegraph
                             : (phaseTick >= 185) ? ArenaHazardPhase::Active : ArenaHazardPhase::Idle;
   st.zoneCount = 1;
   st.zones[0] = {0.f, 0.f, 2.6f, 2.0f, ph, 0.62f, 0.88f, 0.98f};
   if (ph == ArenaHazardPhase::Active) {
    st.windPushX = ((ticks / 240u) % 2u == 0u) ? 0.035f : -0.035f;
   }
   break;
  }
  case ArenaShape::ParallelPlatforms: {
   // Flagship 3: Rail Conductor (Union Station Platforms) — 60-tick flashing amber track warning -> 35-tick center track sweep
   const int phaseTick = static_cast<int>(ticks % 210u);
   const ArenaHazardPhase ph = (phaseTick >= 115 && phaseTick < 175) ? ArenaHazardPhase::Telegraph
                             : (phaseTick >= 175) ? ArenaHazardPhase::Active : ArenaHazardPhase::Idle;
   st.zoneCount = 1;
   st.zones[0] = {0.f, 0.f, 7.2f, 1.35f, ph, spec.hazardR, spec.hazardG, spec.hazardB};
   break;
  }
  case ArenaShape::IslandCourse:
  case ArenaShape::ChimneyFlues: {
   // Directional current / flue draft across alternating north/south channel
   const bool northBand = ((ticks / 240u) % 2u) == 0u;
   const ArenaHazardPhase ph = (cycle >= 135 && cycle < 185) ? ArenaHazardPhase::Telegraph
                             : (cycle >= 185) ? ArenaHazardPhase::Active : ArenaHazardPhase::Idle;
   st.zoneCount = 1;
   st.zones[0] = {0.f, northBand ? -2.4f : 2.4f, 6.2f, 1.25f, ph, spec.hazardR, spec.hazardG, spec.hazardB};
   if (ph == ArenaHazardPhase::Active) st.windPushX = northBand ? 0.028f : -0.028f;
   break;
  }
  case ArenaShape::QueueHall:
  case ArenaShape::StackMaze:
  case ArenaShape::TastingCorridors:
  case ArenaShape::OrchardRows: {
   // Alternating left/right corridor sweep
   const bool rightLane = ((ticks / 240u) % 2u) == 1u;
   const ArenaHazardPhase ph = (cycle >= 140 && cycle < 190) ? ArenaHazardPhase::Telegraph
                             : (cycle >= 190) ? ArenaHazardPhase::Active : ArenaHazardPhase::Idle;
   st.zoneCount = 1;
   st.zones[0] = {rightLane ? 3.2f : -3.2f, 0.f, 1.6f, 4.0f, ph, spec.hazardR, spec.hazardG, spec.hazardB};
   break;
  }
  default: {
   // Expanding/pulsing sector or alcove hazard (Prism, Geometry, Gantry, Bell, Trading, Lantern, Pigs, Golden, Susano)
   const int quadrant = static_cast<int>((ticks / 240u) % 4u);
   const float qx = (quadrant % 2 == 0) ? -3.0f : 3.0f;
   const float qz = (quadrant < 2) ? -2.0f : 2.0f;
   const ArenaHazardPhase ph = (cycle >= 145 && cycle < 195) ? ArenaHazardPhase::Telegraph
                             : (cycle >= 195) ? ArenaHazardPhase::Active : ArenaHazardPhase::Idle;
   st.zoneCount = 1;
   st.zones[0] = {qx, qz, 2.2f, 1.8f, ph, spec.hazardR, spec.hazardG, spec.hazardB};
   break;
  }
 }
 return st;
}

// RT-9 (Grok Bot, 2026-12-13): cover. A player hugging a solid venue
// structure (within 0.55 of its footprint) is in its lee: wind and
// currents do not push them and active hazard zones do not chip them.
// Every arena's layout therefore matters to its hazard pattern, and
// each shelter fits only a few players, so a 12-player party still has
// to move. Deterministic: geometry only, no RNG.
inline constexpr float kArenaCoverLee=0.55f;
inline bool arenaCoverShelters(BossId id,float x,float z) {
 const auto& spec=bossArenaSpec(id);
 for(int s=0;s<spec.structureCount && s<4;s++) {
  const auto& st=spec.structures[static_cast<std::size_t>(s)];
  if(!(st.y-st.hy<=0.12f && st.y+st.hy>=0.35f)) continue;
  if(std::abs(x-st.x)<=st.hx+kArenaCoverLee && std::abs(z-st.z)<=st.hz+kArenaCoverLee) return true;
 }
 return false;
}
inline void stepArenaMechanics(BossId id, Arena& arena, unsigned effectivePresence) {
 if (!arena.combatJuiceEnabled) return;
 const auto st = evaluateArenaMechanics(id, arena.ticks);
 const bool damageTick = (arena.ticks % 20u) == 0u;
 for (unsigned i = 0; i < 12; ++i) {
  if ((effectivePresence & (1u << i)) == 0) continue;
  auto& p = arena.players[i];
  if (!p.connected || p.health <= 0) continue;
  if (!std::isfinite(p.x) || !std::isfinite(p.z)) clampPlayer(p.x, p.z, arena.playerHalfWidth()); // arena depth 5
  const float prevX = p.x, prevZ = p.z;
  // Wind / current push (blocked behind Elm Park windbreak shelters at |x|>4.2 && |z|<1.5)
  if (st.windPushX != 0.f && !p.evading) {
   const bool sheltered = (id == BossId::BlizzardBroody && std::abs(p.x) > 4.2f && std::abs(p.z) < 1.5f) || arenaCoverShelters(id, p.x, p.z);
   if (!sheltered) {
    p.x = std::clamp(p.x + st.windPushX, -arena.playerHalfWidth(), arena.playerHalfWidth());
   }
  }
  // Gentle ice slide momentum on central Elm Park ice patch
  if (st.icePatchActive && std::abs(p.x) < 2.6f && std::abs(p.z) < 2.0f && !p.evading) {
   p.x = std::clamp(p.x + p.vx * 0.012f, -arena.playerHalfWidth(), arena.playerHalfWidth());
   p.z = std::clamp(p.z + p.vz * 0.012f, -4.5f, 5.f);
  }
  // Arena depth 4: wind/ice displacement runs after Arena::step's
  // shop resolve, so block furniture entry here too; otherwise
  // the push embeds the player and the started-inside rule lets
  // them stay inside the prop.
  if (arena.shopCollisionEnabled && (p.x != prevX || p.z != prevZ)) {
   resolveBossShopCollision(id, prevX, prevZ, p.x, p.z, 0.32f, false, i);
   clampPlayer(p.x, p.z, arena.playerHalfWidth());
  }
  // Active hazard zone chip damage (respects dodge i-frames, guard, and revive cover)
  if (damageTick && !p.evading && p.reviveProtectionTicks == 0 && !arenaCoverShelters(id, p.x, p.z)) {
   for (int zi = 0; zi < st.zoneCount; ++zi) {
    const auto& z = st.zones[static_cast<std::size_t>(zi)];
    if (z.phase != ArenaHazardPhase::Active) continue;
    if (std::abs(p.x - z.x) <= z.hx && std::abs(p.z - z.z) <= z.hz) {
     int dmg = std::max(0, 6 * arena.kaedamaDamagePercent / 100); // arena depth 5: corrupt negative percent healed past max
     if (p.guarding) { dmg = std::max(1, dmg / 2); p.events |= kEventGuardBlock; }
     if (arena.reviveCoverActive[i]) dmg = std::max(1, dmg / 2);
     p.health = std::max(0, p.health - dmg);
     p.events |= 32;
     break;
    }
   }
  }
 }
}
} // namespace ramen
