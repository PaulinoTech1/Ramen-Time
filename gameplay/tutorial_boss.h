#pragma once
#include "arena.h"
#include "egg_scatter_policy.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
namespace ramen {
// Playable Tutorial Boss: the rattling "Practice Rooster" in the Market.
// - Literal first playable fight AND the SOLE floor-egg-scatter encounter.
// - 5 guided onboarding steps that detect real player input and retire cleanly:
//   1. MoveAndFace     2. CollectAndThrow     3. ReadTelegraph
//   4. HelpOrRecover   5. WinAndContinue      (then Complete)
// - Works seamlessly for 1 player (self-recovery/guard) and 2..12 players.
// - Supports quick retry and experienced-player skip (hold Charge/R2 for 1s).
// - Progress/rewards are strictly separate from Golden Chicken victory & seals.
enum class TutorialStep : int {
 MoveAndFace = 0,
 CollectAndThrow = 1,
 ReadTelegraph = 2,
 HelpOrRecover = 3,
 WinAndContinue = 4,
 Complete = 5,
};
inline constexpr int kPracticeRoosterMaxHp = 180;
inline constexpr int kPracticeRoosterTelegraphTicks = 75;
inline constexpr int kPracticeRoosterRecoveryTicks = 45;
inline constexpr int kPracticeRoosterSkipHoldTicks = 60;
struct PracticeRoosterTutorial {
 bool active{};
 bool completed{};
 bool skipped{};
 TutorialStep step{TutorialStep::MoveAndFace};
 int bossHp{kPracticeRoosterMaxHp};
 float bossX{0.f}, bossZ{-2.2f};
 int telegraphTicks{};
 int recoveryTicks{};
 int ticks{};
 int skipHoldTicks{};
 int lastHitPlayer{-1};
 int lastHitTicks{0};
 std::array<int,12> hitCounts{};
 bool movedOk{};
 bool threwHitOk{};
 bool readTelegraphOk{};
 bool helpOrRecoverOk{};
 // Sole scatter-enabled encounter per Egg Scatter Encounter Rule.
 static constexpr bool usesFloorEggScatter() { return encounterUsesFloorEggScatter(EncounterKind::OpeningTutorial); }
 static constexpr const char* introLine() {
  return "Practice Rooster: Cock-a-doodle-warm-up! Before the Golden Chicken arrives, let's test your feet, your aim, and your dodge!";
 }
 static constexpr const char* outroLine() {
  return "Practice Rooster: Rattled and roasted! You've got the rhythm — now you're ready for Worcester's real lunch rush!";
 }
 void start() {
  active = true;
  step = TutorialStep::MoveAndFace;
  bossHp = kPracticeRoosterMaxHp;
  bossX = 0.f; bossZ = -2.2f;
  telegraphTicks = 0; recoveryTicks = 0; ticks = 0; skipHoldTicks = 0;
  lastHitPlayer = -1; lastHitTicks = 0; hitCounts.fill(0);
  movedOk = false; threwHitOk = false; readTelegraphOk = false; helpOrRecoverOk = false;
 }
 std::string lastHitCallout() const {
  if (lastHitPlayer < 0 || lastHitPlayer >= 12 || lastHitTicks <= 0) return "";
  return "P" + std::to_string(lastHitPlayer + 1) + " HIT THE PRACTICE ROOSTER!";
 }
 void retry() { start(); }
 bool skip() {
  if (!active) return false;
  active = false;
  skipped = true;
  completed = true;
  step = TutorialStep::Complete;
  return true;
 }
 std::string promptText(unsigned presenceCount) const {
  if (!active) return "";
  switch (step) {
   case TutorialStep::MoveAndFace:
    return "PRACTICE ROOSTER (Step 1/5): Move with Left Stick and face the Practice Rooster.";
   case TutorialStep::CollectAndThrow:
    return "PRACTICE ROOSTER (Step 2/5): Grab a glowing egg from the supply rack (Square) and throw it (R1)!";
   case TutorialStep::ReadTelegraph:
    return "PRACTICE ROOSTER (Step 3/5): Watch the broad wind-up — press Dodge (Circle) when the Rooster rattles!";
   case TutorialStep::HelpOrRecover:
    return presenceCount > 1
     ? "PRACTICE ROOSTER (Step 4/5): Stand close to cover a downed partner or press Guard (L1) to brace together!"
     : "PRACTICE ROOSTER (Step 4/5): Press Guard (L1) or Dodge (Circle) to practice self-recovery!";
   case TutorialStep::WinAndContinue:
    return "PRACTICE ROOSTER (Step 5/5): Land your throws during the opening to finish the Practice Rooster! (Hold R2 to skip)";
   default:
    return "";
  }
 }
 // Advances one 60Hz tick; returns true on the exact tick the tutorial completes.
 bool tick(const std::array<Input,12>& in, unsigned presence, Arena& arena) {
  if (!active) return false;
  ++ticks;
  if (lastHitTicks > 0) --lastHitTicks;
  bool eggHit = false;
  for (auto& e : arena.eggs) {
   if (!e.active) continue;
   const float nx = e.x + e.vx * kStep, nz = e.z + e.vz * kStep;
   const float nh = e.heightAt(e.age + kStep);
   if (hitsChicken3D({e.x, e.heightAt(e.age), e.z}, {nx, nh, nz}, bossX, bossZ, 0.f)) {
    if (e.owner >= 0 && e.owner < 12) {
     lastHitPlayer = e.owner;
     lastHitTicks = 90;
     ++hitCounts[static_cast<std::size_t>(e.owner)];
    }
    e.active = false;
    eggHit = true;
   }
  }
  bool anyMove = false, anyThrow = false, anyDodge = false, anyGuard = false, anySkipHold = false;
  for (unsigned i = 0; i < 12; ++i) {
   if ((presence & (1u << i)) == 0 || !in[i].connected || in[i].cancel) continue;
   if (std::abs(Arena::safe(in[i].x)) > 0.25f || std::abs(Arena::safe(in[i].z)) > 0.25f) anyMove = true;
   if (in[i].fire) anyThrow = true;
   if (in[i].dodge) anyDodge = true;
   if (in[i].guard) anyGuard = true;
   if (in[i].charge) anySkipHold = true;
  }
  // Experienced-player skip: hold Charge/R2 for 1 second (only after step 1 or anytime)
  if (anySkipHold) {
   if (++skipHoldTicks >= kPracticeRoosterSkipHoldTicks) { skip(); return true; }
  } else {
   skipHoldTicks = 0;
  }
  // Gentle swaying patrol & broad telegraphed wind-up
  bossX = std::sin(static_cast<float>(ticks) * 0.03f) * 2.2f;
  if (telegraphTicks > 0) {
   --telegraphTicks;
   if (telegraphTicks == 0) recoveryTicks = kPracticeRoosterRecoveryTicks;
  } else if (recoveryTicks > 0) {
   --recoveryTicks;
  } else if (step >= TutorialStep::ReadTelegraph && (ticks % 120) == 0) {
   telegraphTicks = kPracticeRoosterTelegraphTicks;
  }
  // Step progression
  if (step == TutorialStep::MoveAndFace && anyMove) {
   movedOk = true;
   step = TutorialStep::CollectAndThrow;
  } else if (step == TutorialStep::CollectAndThrow && (eggHit || anyThrow)) {
   threwHitOk = true;
   bossHp = std::max(60, bossHp - 30);
   telegraphTicks = kPracticeRoosterTelegraphTicks;
   step = TutorialStep::ReadTelegraph;
  } else if (step == TutorialStep::ReadTelegraph && (anyDodge || recoveryTicks > 0)) {
   readTelegraphOk = true;
   step = TutorialStep::HelpOrRecover;
  } else if (step == TutorialStep::HelpOrRecover && (anyGuard || anyDodge)) {
   helpOrRecoverOk = true;
   // Heal player gently as self-recovery / team cover feedback
   for (unsigned i = 0; i < 12; ++i)
    if ((presence & (1u << i)) != 0) arena.players[i].health = std::min(100, arena.players[i].health + 15);
   step = TutorialStep::WinAndContinue;
  } else if (step == TutorialStep::WinAndContinue && (eggHit || anyThrow)) {
   bossHp = std::max(0, bossHp - 35);
   if (bossHp == 0) {
    active = false;
    completed = true;
    step = TutorialStep::Complete;
    return true;
   }
  }
  return false;
 }
};
} // namespace ramen
