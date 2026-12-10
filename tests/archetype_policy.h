// Shared emulated-controller archetype policies for host balance suites.
// Extracted from player_archetypes_tests.cpp (balance depth 2,
// 2026-12-09) so measurement suites drive the exact same policies the
// archetype suite pins; unioned at merge with the evolved zone-reading,
// charge-throwing, revive-channeling policy from main (PR #59/#66
// instrument). Policies only produce Input frames, decide at a human
// reaction cadence (fresh decision every 5 ticks), and read only
// visible state, including the visibleZones() shapes the renderer
// draws. No builds or level progression.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include "gameplay/session.h"
namespace archetype_test {
using namespace ramen;
using Inputs = std::array<Input, 12>;
enum class Archetype { Aggressive, Passive, Support, Defensive, Stochastic };

// Zone reading: a human sees the telegraph shape and steps out. The
// policies read the same visibleZones() the renderer draws and flee
// at archetype skill: defensive/support react during the telegraph,
// aggressive greedily waits for Execute, passive often notices late,
// stochastic notices half the time. Safe zones invert: get inside.
bool shapeContains(const ZoneShape& s, float px, float pz, float& escX, float& escZ) {
  const float dx = px - s.x, dz = pz - s.z;
  switch (s.kind) {
    case ZoneKind::Circle: {
      const float d = std::hypot(dx, dz);
      if (d > s.radius) return false;
      escX = d > 0.01f ? dx / d : 1.f; escZ = d > 0.01f ? dz / d : 0.f;
      return true;
    }
    case ZoneKind::BarX:
      if (std::abs(dx) > s.radius) return false;
      escX = dx >= 0 ? 1.f : -1.f; escZ = 0.f; return true;
    case ZoneKind::BarZ:
      if (std::abs(dz) > s.radius) return false;
      escX = 0.f; escZ = dz >= 0 ? 1.f : -1.f; return true;
    case ZoneKind::Segment: {
      const float vx = s.x2 - s.x, vz = s.z2 - s.z;
      const float len2 = vx * vx + vz * vz;
      float t = len2 > 0.0001f ? (dx * vx + dz * vz) / len2 : 0.f;
      t = std::clamp(t, 0.f, 1.f);
      const float cx = s.x + vx * t, cz = s.z + vz * t;
      const float ox = px - cx, oz = pz - cz;
      const float d = std::hypot(ox, oz);
      if (d > s.radius) return false;
      escX = d > 0.01f ? ox / d : -vz; escZ = d > 0.01f ? oz / d : vx;
      const float el = std::hypot(escX, escZ);
      if (el > 0.01f) { escX /= el; escZ /= el; }
      return true;
    }
    case ZoneKind::Cone:
    case ZoneKind::Wedge: {
      const float d = std::hypot(dx, dz);
      if (d > s.radius || d < 0.01f) return false;
      const float dot = (dx * s.x2 + dz * s.z2) / d;
      const bool inside = s.kind == ZoneKind::Cone
          ? (dot > 0.f && dot * dot >= s.param)
          : (dot >= s.param);
      if (!inside) return false;
      escX = -s.z2; escZ = s.x2;  // step sideways out of the wedge
      if (dx * escX + dz * escZ < 0.f) { escX = -escX; escZ = -escZ; }
      return true;
    }
  }
  return false;
}
// True when the player stands in danger (or outside every safe zone);
// esc is the unit direction a human would step.
bool dangerEscape(const VisibleZones& zones, float px, float pz,
                  float& escX, float& escZ) {
  bool anySafe = false, inSafe = false;
  float safeX = 0, safeZ = 0, safeD = 1e9f;
  for (int k = 0; k < zones.count; ++k) {
    const auto& s = zones.shapes[static_cast<std::size_t>(k)];
    float ex = 0, ez = 0;
    if (s.safe) {
      anySafe = true;
      if (shapeContains(s, px, pz, ex, ez)) inSafe = true;
      const float cx = s.kind == ZoneKind::Segment ? (s.x + s.x2) / 2
                       : s.x + s.x2 * s.radius * 0.5f;
      const float cz = s.kind == ZoneKind::Segment ? (s.z + s.z2) / 2
                       : s.z + s.z2 * s.radius * 0.5f;
      const float d = std::hypot(cx - px, cz - pz);
      if (d < safeD) { safeD = d; safeX = cx; safeZ = cz; }
    } else if (shapeContains(s, px, pz, ex, ez)) {
      escX = ex; escZ = ez;
      return true;
    }
  }
  if (anySafe && !inSafe && safeD > 0.01f) {
    escX = (safeX - px) / safeD; escZ = (safeZ - pz) / safeD;
    return true;
  }
  return false;
}

struct Policy {
  Archetype kind;
  std::mt19937 rng;
  Input held{};
  int decisionTick{-100};
  int chargeHeldTicks{0};  // decisions spent holding charge (5 ticks each)
  explicit Policy(Archetype k, std::uint32_t seed = 20261209u)
      : kind(k), rng(seed) {}

  // One pad frame for slot i, decided from visible state only.
  Input frame(const Session& s, int i, int tick) {
    if (tick - decisionTick < 5) return held;  // human reaction cadence
    decisionTick = tick;
    Input in{};
    in.connected = true;
    const bool inFight = s.regional.has_value();
    float px = 0, pz = 0, bx = 0, bz = 0;
    int hp = 100, maxHp = 100, inventory = 0;
    bool telegraph = false, executing = false;
    if (inFight) {
      const auto& a = s.regional->arena();
      const auto& p = a.players[static_cast<std::size_t>(i)];
      px = p.x; pz = p.z; hp = p.health; inventory = p.inventory;
      bx = s.regional->bossX(); bz = s.regional->bossZ();
      const auto state = static_cast<BossState>(s.regional->bossState());
      telegraph = state == BossState::Telegraph || state == BossState::Execute;
      executing = state == BossState::Execute;
    } else {
      px = s.world.walkers[static_cast<std::size_t>(i)].x;
      pz = s.world.walkers[static_cast<std::size_t>(i)].z;
      bx = 6.f; bz = 0.f;  // exploration: drift east, toward the gate
    }
    const float dx = bx - px, dz = bz - pz;
    const float dist = std::hypot(dx, dz);
    const float ux = dist > 0.01f ? dx / dist : 1.f;
    const float uz = dist > 0.01f ? dz / dist : 0.f;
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
      if (!inFight || inventory > 0) return false;
      const auto& a = s.regional->arena();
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
    // Charge throw state machine: hold charge for targetTicks, then
    // release. Returns true while the charge owns the hands.
    auto chargeThrow = [&](int targetTicks) {
      if (!inFight || inventory == 0) { chargeHeldTicks = 0; return false; }
      if (chargeHeldTicks * 5 >= targetTicks) {
        chargeHeldTicks = 0;
        in.charge = false;  // release: the egg leaves charged
        return true;
      }
      ++chargeHeldTicks;
      in.charge = true;
      return true;
    };

    // Zone flight overrides positioning at archetype skill.
    float escX = 0, escZ = 0;
    bool flee = false;
    const bool inDanger = inFight && dangerEscape(s.regional->visibleZones(), px, pz, escX, escZ);
    if (inDanger) {
      switch (kind) {
        case Archetype::Aggressive: flee = executing; break;
        case Archetype::Passive: flee = (rng() % 4u) == 0; break;
        case Archetype::Support:
        case Archetype::Defensive: flee = true; break;
        case Archetype::Stochastic: flee = (rng() % 2u) == 0; break;
      }
    }
    if (flee) {
      in.x = escX; in.z = escZ;
      aimAtBoss(0.1f);
      if (chargeHeldTicks > 0) in.charge = true;  // keep the charge while stepping out
      if (kind == Archetype::Defensive && executing && (rng() % 2u) == 0) in.dodge = true;
      held = in;
      return held;
    }

    switch (kind) {
      case Archetype::Aggressive:
        if (!collectIfEmpty()) {
          if (dist > 2.6f) moveToward(bx, bz, 1.f);
          else { in.x = -uz * 0.4f; in.z = ux * 0.4f; }  // strafe in the pocket
          aimAtBoss(0.06f);
          if (inFight && inventory > 0) chargeThrow(40);
          // Shop solidity (#65) can hold the pocket at counter
          // range; dodge a telegraph whose drawn zone covers the
          // player, as a human at the counter would.
          if (telegraph && (dist < 2.f || inDanger) && (rng() % 3u) == 0) in.dodge = true;
        }
        break;
      case Archetype::Passive:
        // Hangs back at range, rare half-hearted throws, no dodging.
        if (dist < 6.f) moveToward(px - ux * 3.f, pz - uz * 3.f, 0.6f);
        aimAtBoss(0.15f);
        if (inFight && inventory > 0 && (rng() % 6u) == 0) in.fire = true;
        if (inFight && inventory == 0 && (rng() % 4u) == 0) collectIfEmpty();
        break;
      case Archetype::Support: {
        // Revive first: a downed ally outranks everything. Hold
        // interact standing still within reach, like a human would.
        bool reviving = false;
        if (inFight) {
          const auto& a = s.regional->arena();
          for (int j = 0; j < 12; ++j) {
            if (j == i) continue;
            const auto& q = a.players[static_cast<std::size_t>(j)];
            if (!q.present || q.health > 0) continue;
            if (std::hypot(q.x - px, q.z - pz) > 1.2f) moveToward(q.x, q.z, 1.f);
            else { in.x = 0; in.z = 0; in.interact = true; }
            reviving = true;
            break;
          }
        }
        if (reviving) break;
        // Anchor on the weakest living ally; cover with throws.
        float ax = px, az = pz; int worst = 100000;
        if (inFight) {
          const auto& a = s.regional->arena();
          for (int j = 0; j < 12; ++j) {
            if (j == i) continue;
            const auto& q = a.players[static_cast<std::size_t>(j)];
            if (!q.present || q.health <= 0) continue;
            if (q.health < worst) { worst = q.health; ax = q.x; az = q.z; }
          }
        }
        if (!collectIfEmpty()) {
          if (std::hypot(ax - px, az - pz) > 1.6f) moveToward(ax, az, 0.9f);
          aimAtBoss(0.08f);
          if (inFight && inventory > 0 && dist < 8.f) in.fire = (tick % 15 == 0);
          if (telegraph && dist < 3.f) in.guard = true;
        }
        break;
      }
      case Archetype::Defensive:
        if (hp < maxHp * 35 / 100 && dist < 7.f) {
          moveToward(px - ux * 4.f, pz - uz * 4.f, 1.f);  // retreat at low HP
          if (telegraph) in.dodge = true;
        } else if (telegraph && dist < 4.5f) {
          if (chargeHeldTicks > 0) {  // loose the egg before bracing
            chargeHeldTicks = 0;
            in.charge = false;
            aimAtBoss(0.05f);
          } else {
            in.guard = true;
            if ((rng() % 2u) == 0) { in.dodge = true; in.x = -uz; in.z = ux; }
          }
        } else if (!collectIfEmpty()) {
          if (dist > 4.5f) moveToward(bx, bz, 0.8f);
          else if (dist < 3.2f) moveToward(px - ux * 2.f, pz - uz * 2.f, 0.8f);
          aimAtBoss(0.05f);
          if (inFight && inventory > 0 && !telegraph) chargeThrow(35);
        }
        break;
      case Archetype::Stochastic: {
        // Seeded human-like noise: mostly sensible, sometimes not.
        std::uniform_real_distribution<float> u(0.f, 1.f);
        const float roll = u(rng);
        if (roll < 0.55f) {  // sensible approach
          if (!collectIfEmpty() && dist > 3.4f) moveToward(bx, bz, 0.9f);
        } else if (roll < 0.75f) {  // wander
          std::uniform_real_distribution<float> a(-1.f, 1.f);
          in.x = a(rng); in.z = a(rng);
        }  // else idle a beat, like a human checking the HUD
        aimAtBoss(0.12f);
        if (inFight && inventory > 0) {
          if (chargeHeldTicks > 0 || u(rng) < 0.3f) chargeThrow(30);
          else if (u(rng) < 0.35f) in.fire = true;
        }
        if (telegraph && u(rng) < 0.4f) in.dodge = true;
        if (u(rng) < 0.08f) in.guard = true;
        if (u(rng) < 0.05f) in.collect = true;
        break;
      }
    }
    held = in;
    return held;
  }
};

void skipToExploring(Session& s, unsigned presence) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.openingVictory = true;
  s.progress.result = RunResult::Victory;
  s.world.enter(presence);
}
}  // namespace archetype_test
