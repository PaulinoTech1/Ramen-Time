// Shared emulated-controller archetype policies for host balance suites.
// Extracted verbatim from player_archetypes_tests.cpp (balance depth 2,
// 2026-12-09) so measurement suites drive the exact same policies the
// archetype suite pins. Policies only produce Input frames, decide at a
// human reaction cadence (fresh decision every 5 ticks), and read only
// visible state. Instrument limits, recorded in
// docs/balance-depth2-2026-12-09.md: no telegraph-zone avoidance, no
// charge throws, no revive channeling, no builds or level progression.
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

struct Policy {
  Archetype kind;
  std::mt19937 rng;
  Input held{};
  int decisionTick{-100};
  float aimError{0.f};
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
    bool telegraph = false;
    if (inFight) {
      const auto& a = s.regional->arena();
      const auto& p = a.players[static_cast<std::size_t>(i)];
      px = p.x; pz = p.z; hp = p.health; inventory = p.inventory;
      bx = a.boss.x; bz = a.boss.z;
      telegraph = a.boss.state == BossState::Telegraph ||
                  a.boss.state == BossState::Execute;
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

    switch (kind) {
      case Archetype::Aggressive:
        if (!collectIfEmpty()) {
          if (dist > 2.6f) moveToward(bx, bz, 1.f);
          else { in.x = -uz * 0.4f; in.z = ux * 0.4f; }  // strafe in the pocket
          aimAtBoss(0.06f);
          if (inFight && inventory > 0) in.fire = (tick % 10 == 0);
          if (telegraph && dist < 2.f && (rng() % 3u) == 0) in.dodge = true;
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
          in.guard = true;
          if ((rng() % 2u) == 0) { in.dodge = true; in.x = -uz; in.z = ux; }
        } else if (!collectIfEmpty()) {
          if (dist > 4.5f) moveToward(bx, bz, 0.8f);
          else if (dist < 3.2f) moveToward(px - ux * 2.f, pz - uz * 2.f, 0.8f);
          aimAtBoss(0.05f);
          if (inFight && inventory > 0 && !telegraph) in.fire = (tick % 10 == 0);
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
        if (inFight && inventory > 0 && u(rng) < 0.35f) in.fire = true;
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
