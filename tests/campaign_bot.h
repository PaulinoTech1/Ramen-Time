// Shared campaign bot for the host campaign probes (full_campaign_run,
// human_path_audit): input helpers and a competent human-like combat
// policy. Scripted bot policy, not a human playtest.
#pragma once
#include <array>
#include <cmath>
#include "gameplay/session.h"

namespace ramen::campaign_bot {

using Inputs = std::array<Input, 12>;

inline Inputs makeIdle(unsigned presence = 1u) {
 Inputs in{};
 for (unsigned i = 0; i < 12; ++i)
  if ((presence & (1u << i)) != 0) in[i].connected = true;
 return in;
}

// Competent human combat policy for one slot (default player 0): aims, dodges telegraphs, answers QTEs,
// refills eggs, uses Domain charge when requested, throws steady eggs).
struct CampaignCombatBot {
 int ticks{};
 bool firePulse{};
 bool qteTap{};
 bool domainPressed{};
 // Supply-run stuck swing: straight-lining at a pile can pin the bot
 // on shop furniture (Orchard Hen phone mode: crate footprint on the
 // z=-3 supply lane, boss at 45 HP, eggs 0, no progress for 30000
 // ticks). A person holding the stick at the pile sees they are
 // stopped and swings around the obstacle; the bot does the same.
 int supplyTarget{-1};
 float supplyBest{1e9f};
 int supplyProgressTick{};
 int swingUntilTick{};
 int swingSide{1};

 Input decide(const Arena& arena, float bx, float bz, BossState bstate,
              int antidotes, bool isOpeningArena, const QteSequence* qte,
              bool wantDomainCharge, int slot = 0) {
  ++ticks;
  Input in{};
  in.connected = true;
  const auto& p = arena.players[static_cast<std::size_t>(slot)];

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
  if (p.inventory > 0) supplyTarget = -1;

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
   if (bestIdx != supplyTarget) { supplyTarget = bestIdx; supplyBest = dt; supplyProgressTick = ticks; }
   if (dt < supplyBest - 0.1f) { supplyBest = dt; supplyProgressTick = ticks; }
   if (ticks - supplyProgressTick > 180 && ticks >= swingUntilTick) {
    swingUntilTick = ticks + 45; swingSide = -swingSide;
    supplyProgressTick = ticks; supplyBest = dt;
   }
   if (dt > 0.6f) {
    const float ux = dtx / dt, uz = dtz / dt;
    if (ticks < swingUntilTick) { in.x = ux * 0.3f - uz * static_cast<float>(swingSide); in.z = uz * 0.3f + ux * static_cast<float>(swingSide); }
    else { in.x = ux; in.z = uz; }
   }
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

} // namespace ramen::campaign_bot
