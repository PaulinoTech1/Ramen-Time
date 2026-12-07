#pragma once
#include "arena.h"
#include "world.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
namespace ramen {
// Social, Useful Co-op Actions (1..12 players; never blocks solo play):
// 1. Help Up & Cover: deterministic nearest downed target + 90-tick protective cover window.
// 2. Share a Supply: deliberate Guard + Interact near a teammate with 0 eggs hands over 1 egg.
// 3. Set Up a Teammate: dodging a boss strike opens a 90-tick TEAM OPENING (+25% teammate damage).
// 4. Town Regroup: low-friction regroup pulls separated teammates smoothly onto the leader's formation.
inline constexpr int kCoopReviveCoverTicks = 90;
inline constexpr int kCoopSetupWindowTicks = 90;
inline constexpr float kCoopShareReach = 2.2f;
inline constexpr float kCoopReviveReach = 2.4f;
inline constexpr int kCoopSetupBonusPercent = 25;
struct CoopActionState {
 std::array<int,12> reviveCoverTicks{}; // halves damage while covering a revive
 int setupWindowTicks{};                // >0 while a teammate created a boss opening
 int setupCreator{-1};                  // player who created the opening (other players get bonus)
 std::array<bool,12> shareLatch{};      // prevents accidental repeated egg shares
 int totalShares{};
 int totalSetups{};
 int totalRegroups{};
 // AAA Wave 2 Slice 7: Party Broth Flow meter (filled by shares, setups, and revive cover -> 480-tick flow)
 int brothFlowMeter{0};
 int brothFlowTicks{0};
 bool brothFlowActive() const { return brothFlowTicks > 0; }
 void addBrothFlow(int amount) {
  if (amount <= 0 || brothFlowTicks > 0) return;
  brothFlowMeter += amount;
  if (brothFlowMeter >= 100) {
   brothFlowMeter = 0;
   brothFlowTicks = 480;
  }
 }
 void resetForFight() {
  reviveCoverTicks.fill(0);
  setupWindowTicks = 0;
  setupCreator = -1;
  shareLatch.fill(false);
  brothFlowMeter = 0;
  brothFlowTicks = 0;
 }
 void tickTimers() {
  for (auto& t : reviveCoverTicks) if (t > 0) --t;
  if (setupWindowTicks > 0) { --setupWindowTicks; if (setupWindowTicks == 0) setupCreator = -1; }
  if (brothFlowTicks > 0) --brothFlowTicks;
 }
 // 1. Help Up & Cover: deterministic nearest downed teammate (ties break by lowest slot).
 int nearestDownedTeammate(const Arena& arena, unsigned presence, int helper) const {
  if (helper < 0 || helper >= 12) return -1;
  const auto& h = arena.players[static_cast<std::size_t>(helper)];
  if (h.health <= 0) return -1;
  int best = -1;
  float bestD2 = kCoopReviveReach * kCoopReviveReach;
  for (int i = 0; i < 12; ++i) {
   if (i == helper || (presence & (1u << static_cast<unsigned>(i))) == 0) continue;
   const auto& p = arena.players[static_cast<std::size_t>(i)];
   if (p.health > 0) continue;
   const float dx = p.x - h.x, dz = p.z - h.z, d2 = dx * dx + dz * dz;
   if (d2 <= bestD2) { bestD2 = d2; best = i; }
  }
  return best;
 }
 bool applyReviveCover(Arena& arena, unsigned presence, int helper) {
  const int target = nearestDownedTeammate(arena, presence, helper);
  if (target < 0) return false;
  reviveCoverTicks[static_cast<std::size_t>(helper)] = kCoopReviveCoverTicks;
  reviveCoverTicks[static_cast<std::size_t>(target)] = kCoopReviveCoverTicks;
  addBrothFlow(25);
  return true;
 }
 bool hasReviveCover(int player) const {
  return player >= 0 && player < 12 && reviveCoverTicks[static_cast<std::size_t>(player)] > 0;
 }
 // 2. Share a Supply: deliberate Guard + Interact transfers 1 egg to nearest needy teammate.
 int tryShareEgg(Arena& arena, unsigned presence, int giver, bool guardDown, bool interactDown) {
  if (giver < 0 || giver >= 12) return -1;
  const bool trigger = guardDown && interactDown;
  const bool edge = trigger && !shareLatch[static_cast<std::size_t>(giver)];
  shareLatch[static_cast<std::size_t>(giver)] = trigger;
  if (!edge) return -1;
  auto& g = arena.players[static_cast<std::size_t>(giver)];
  if (g.health <= 0 || g.inventory <= 0) return -1;
  int best = -1;
  float bestD2 = kCoopShareReach * kCoopShareReach;
  for (int i = 0; i < 12; ++i) {
   if (i == giver || (presence & (1u << static_cast<unsigned>(i))) == 0) continue;
   const auto& p = arena.players[static_cast<std::size_t>(i)];
   if (p.health <= 0 || p.inventory > 0) continue;
   const float dx = p.x - g.x, dz = p.z - g.z, d2 = dx * dx + dz * dz;
   if (d2 <= bestD2) { bestD2 = d2; best = i; }
  }
  if (best < 0) return -1;
  --g.inventory;
  ++arena.players[static_cast<std::size_t>(best)].inventory;
  ++totalShares;
  addBrothFlow(35);
  return best;
 }
 // 3. Set Up a Teammate: dodging a telegraphed strike creates a team opening.
 void triggerSetupOpening(int creator) {
  if (creator < 0 || creator >= 12) return;
  setupCreator = creator;
  setupWindowTicks = kCoopSetupWindowTicks;
  ++totalSetups;
  addBrothFlow(40);
 }
 int applySetupBonusDamage(int attacker, int baseDamage) {
  if (setupWindowTicks <= 0 || attacker < 0 || attacker >= 12 || attacker == setupCreator) return baseDamage;
  setupWindowTicks = 0;
  setupCreator = -1;
  return baseDamage + (baseDamage * kCoopSetupBonusPercent) / 100;
 }
 // 4. Town Regroup: smoothly brings separated party members onto the leader's open formation.
 bool regroupPartyToLeader(DistrictWorld& world, unsigned presence, int leader) {
  if (!world.exploring || leader < 0 || leader >= 12 || (presence & (1u << static_cast<unsigned>(leader))) == 0) return false;
  const float lx = world.walkers[static_cast<std::size_t>(leader)].x;
  const float lz = world.walkers[static_cast<std::size_t>(leader)].z;
  int moved = 0;
  int slot = 0;
  for (int i = 0; i < 12; ++i) {
   if (i == leader || (presence & (1u << static_cast<unsigned>(i))) == 0) continue;
   const float ox = ((slot % 3) - 1) * 0.85f;
   const float oz = ((slot / 3) + 1) * 0.75f;
   world.walkers[static_cast<std::size_t>(i)].x = std::clamp(lx + ox, -6.8f, 6.8f);
   world.walkers[static_cast<std::size_t>(i)].z = std::clamp(lz + oz, -8.8f, 8.8f);
   ++slot;
   ++moved;
  }
  if (moved > 0) {
   world.resetTetherParticipation();
   ++totalRegroups;
   return true;
  }
  return false;
 }
};
} // namespace ramen
