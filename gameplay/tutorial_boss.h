#pragma once
#include "arena.h"
#include "egg_scatter_policy.h"
#include "players.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
namespace ramen {
// Playable Tutorial Boss: the rattling "Practice Rooster" in the Market.
// - Literal first playable fight AND the SOLE floor-egg-scatter encounter.
// - 5 guided onboarding steps that detect real human player actions (never companions)
//   with minimum dwell + fresh-release gates and per-character attribution:
//   1. MoveAndFace     2. CollectAndThrow     3. ReadTelegraph
//   4. HelpOrRecover   5. WinAndContinue      (then Complete)
// - Works seamlessly for 1 player (self-recovery/guard) and 2..12 players.
// - Deliberate non-accidental skip: hold Guard (L1) + Explore/Aim (L2) together for 1.5s
//   (never Charge/R2, so charging eggs never accidentally skips the tutorial).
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
inline constexpr int kPracticeRoosterQuickExitTicks = 30;
inline constexpr int kPracticeRoosterSkipHoldTicks = 90; // 1.5s deliberate L1 + L2 hold
inline constexpr int kPracticeRoosterMinStepTicks = 35;  // anti-chain dwell gate between steps
struct PracticeRoosterTutorial {
 bool active{};
 bool awaitingConfirm{}, quickSparring{};
 TutorialStep pendingStep{TutorialStep::MoveAndFace};
 std::array<bool,12> confirmHeld{};
 bool completed{};
 bool skipped{};
 TutorialStep step{TutorialStep::MoveAndFace};
 int bossHp{kPracticeRoosterMaxHp};
 float bossX{0.f}, bossZ{-2.2f};
 int telegraphTicks{};
 int recoveryTicks{};
 std::uint64_t ticks{}; // soak depth 4: an idle tutorial accrues forever; widen like arena ticks
 std::uint64_t stepTicks{};
 int skipHoldTicks{};
 bool skipFresh{};
 int lastHitPlayer{-1};
 int lastHitTicks{0};
 int lastCompletedStep{-1};
 int lastStepActor{-1};
 int lastStepCreditTicks{0};
 std::array<int,12> hitCounts{};
 std::array<float,12> walkDist{};
 std::array<float,12> prevX{}, prevZ{};
 std::array<bool,12> posSeeded{};
 std::array<bool,12> dodgeHeld{}, guardHeld{}, skipComboHeld{};
 std::array<int,12> guardHoldTicks{};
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
  return "Practice Rooster: Rattled and roasted! You've got the rhythm, now you're ready for Worcester's real lunch rush!";
 }
 static std::string outroLineFor(int actorSlot) {
  if (actorSlot >= 0 && actorSlot < 12) {
   return std::string("Practice Rooster: Rattled and roasted by ") + playerName(static_cast<unsigned>(actorSlot)) +
          " (P" + std::to_string(actorSlot + 1) + ")! You've got the rhythm, now you're ready for Worcester's real lunch rush!";
  }
  return outroLine();
 }
 static const char* stepShortName(int s) {
  switch (static_cast<TutorialStep>(s)) {
   case TutorialStep::MoveAndFace:     return "Move and Face";
   case TutorialStep::CollectAndThrow: return "Grab and Throw";
   case TutorialStep::ReadTelegraph:   return "Dodge the Rattle";
   case TutorialStep::HelpOrRecover:   return "Brace, Revive and Cure";
   case TutorialStep::WinAndContinue:  return "Final Hits";
   default: return "Step";
  }
 }
 void requireStepRelease(const std::array<Input,12>* currentIn = nullptr) {
  if (currentIn != nullptr) {
   for (std::size_t i = 0; i < 12; ++i) {
    dodgeHeld[i] = (*currentIn)[i].dodge;
    guardHeld[i] = (*currentIn)[i].guard;
   }
  } else {
   dodgeHeld.fill(true);
   guardHeld.fill(true);
  }
  guardHoldTicks.fill(0);
 }
 void start() {
  active = true;
  awaitingConfirm=false; quickSparring=false; confirmHeld.fill(true);
  completed = false;
  skipped = false;
  step = TutorialStep::MoveAndFace;
  bossHp = kPracticeRoosterMaxHp;
  bossX = 0.f; bossZ = -2.2f;
  telegraphTicks = 0; recoveryTicks = 0; ticks = 0; stepTicks = 0;
  skipHoldTicks = 0; skipFresh = false;
  lastHitPlayer = -1; lastHitTicks = 0;
  lastCompletedStep = -1; lastStepActor = -1; lastStepCreditTicks = 0;
  hitCounts.fill(0);
  walkDist.fill(0.f); prevX.fill(0.f); prevZ.fill(0.f); posSeeded.fill(false);
  skipComboHeld.fill(true);
  requireStepRelease();
  movedOk = false; threwHitOk = false; readTelegraphOk = false; helpOrRecoverOk = false;
 }
 std::string lastHitCallout() const {
  if (lastHitPlayer < 0 || lastHitPlayer >= 12 || lastHitTicks <= 0) return "";
  return "P" + std::to_string(lastHitPlayer + 1) + " HIT THE PRACTICE ROOSTER!";
 }
 std::string stepAttributionLine() const {
  if (lastCompletedStep < 0 || lastStepActor < 0 || lastStepActor >= 12) return "";
  const unsigned slot = static_cast<unsigned>(lastStepActor);
  return std::string(playerName(slot)) + " (P" + std::to_string(slot + 1) + ") completed Step " +
         std::to_string(lastCompletedStep + 1) + ": " + stepShortName(lastCompletedStep) + "!";
 }
 std::string scoreboardLine() const {
  int scorers = 0;
  for (int c : hitCounts) if (c > 0) ++scorers;
  if (scorers <= 0) return "";
  std::string out = "Rooster Hits:";
  for (unsigned i = 0; i < 12; ++i) {
   if (hitCounts[i] > 0) {
    out += " " + playerLabel(i) + "=" + std::to_string(hitCounts[i]);
   }
  }
  return out;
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
 std::string coreInstructionText(unsigned presenceCount) const {
  if (!active) return "";
  switch (step) {
   case TutorialStep::MoveAndFace:
    return "PRACTICE ROOSTER (Step 1/5): Move with Left Stick and face the Practice Rooster.";
   case TutorialStep::CollectAndThrow:
    return "PRACTICE ROOSTER (Step 2/5): Grab a glowing egg ({Collect}), aim with the right stick, and hit the Practice Rooster ({Throw})!";
   case TutorialStep::ReadTelegraph:
    return "PRACTICE ROOSTER (Step 3/5): Watch the broad wind-up, press Dodge ({Dodge}) while the Rooster rattles!";
   case TutorialStep::HelpOrRecover:
    // Boss play-test 2026-12-13: the warm-up never mentioned revives or curing poison.
    return presenceCount > 1
     ? "PRACTICE ROOSTER (Step 4/5): Teamwork! Hold {Confirm} beside a downed teammate to revive them. Cure a poisoned teammate the same way, or cure yourself with {Guard} + {Confirm} (spends an antidote). Now hold Guard ({Guard}) to brace!"
     : "PRACTICE ROOSTER (Step 4/5): Recovery! Cure your own poison with {Guard} + {Confirm} (spends an antidote). In co-op, hold {Confirm} beside a downed or poisoned partner to revive or cure them. Now hold Guard ({Guard}) to brace!";
   case TutorialStep::WinAndContinue:
    // Boss play-test 2026-12-13: the warm-up never mentioned the cooperative charged attack.
    return presenceCount > 1
     ? "PRACTICE ROOSTER (Step 5/5): Land your throws on the Practice Rooster to finish the warm-up! Hold {Charge} to charge an egg, release to throw it harder! Charge together: stand touching a teammate and start charging within half a second of them; each stacked egg hits 1.5 times as hard."
     : "PRACTICE ROOSTER (Step 5/5): Land your throws on the Practice Rooster to finish the warm-up! Hold {Charge} to charge an egg, release to throw it harder! In co-op, a partner can stack a charge with yours (touching, starting within half a second): each stacked egg hits 1.5 times as hard.";
   default:
    return "";
  }
 }
 std::string promptText(unsigned presenceCount) const {
  if (!active) return "";
  if(awaitingConfirm) return std::string(stepShortName(lastCompletedStep))+" complete. Press {Confirm} to continue.";
  if(quickSparring) return "PRACTICE ROOSTER - Final spar\nWatch the rattle, dodge the marked area, and land your throws. Hold {Charge}, then release for a harder shot.\nHold {Guard} + {Explore} to skip the tutorial.";
  std::string out;
  if (lastStepCreditTicks > 0) {
   const std::string credit = stepAttributionLine();
   if (!credit.empty()) out += credit + "\n";
  }
  out += coreInstructionText(presenceCount);
  const std::string sb = scoreboardLine();
  if (!sb.empty()) out += "\n" + sb;
  if (skipHoldTicks > 10) {
   out += "\nSkipping warm-up... keep holding {Guard} + {Explore}";
  } else {
   out += "\nHold {Guard} + {Explore} to skip warm-up";
  }
  return out;
 }
 void recordStepCompletion(TutorialStep completedStep, int actorSlot, TutorialStep nextStep, const std::array<Input,12>& currentIn) {
  lastCompletedStep = static_cast<int>(completedStep);
  lastStepActor = (actorSlot >= 0 && actorSlot < 12) ? actorSlot : 0;
  lastStepCreditTicks = 210;
  pendingStep=nextStep;
  awaitingConfirm=true;
  for(unsigned i=0;i<12;i++) confirmHeld[i]=currentIn[i].interact;
 }
 // Advances one 60Hz tick; `presence` must be human players only (never NPC companions).
 // Returns true on the exact tick the tutorial completes or is deliberately skipped.
 bool tick(const std::array<Input,12>& in, unsigned presence, Arena& arena) {
  if (!active) return false;
  presence &= 4095u;
  bool skipComboEdge=false,skipComboAny=false;
  for(unsigned i=0;i<12;i++) {
   const bool down=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel && in[i].guard && in[i].aimHold;
   skipComboEdge|=down && !skipComboHeld[i];
   skipComboAny|=down;
   skipComboHeld[i]=down;
  }
  if(skipComboEdge) { skipFresh=true; skipHoldTicks=0; }
  if(!skipComboAny) { skipFresh=false; skipHoldTicks=0; }
  if(skipFresh && skipComboAny && ++skipHoldTicks>=(quickSparring?kPracticeRoosterQuickExitTicks:kPracticeRoosterSkipHoldTicks)) {
   skip();
   return true;
  }
  if(awaitingConfirm) {
   bool acknowledge=false;
   for(unsigned i=0;i<12;i++) {
    if((presence&(1u<<i))==0 || !in[i].connected || in[i].cancel) { confirmHeld[i]=true; continue; }
    acknowledge|=in[i].interact && !confirmHeld[i];
    confirmHeld[i]=in[i].interact;
   }
   if(!acknowledge) return false;
   awaitingConfirm=false;
   step=pendingStep;
   stepTicks=0;
   requireStepRelease(&in);
   if(step==TutorialStep::Complete) {
    active=false;
    completed=true;
    return true;
   }
   return false;
  }
  ++ticks;
  ++stepTicks;
  if (lastHitTicks > 0) --lastHitTicks;
  if (lastStepCreditTicks > 0) --lastStepCreditTicks;

  int firstPresent = -1;
  for (unsigned i = 0; i < 12; ++i) {
   if ((presence & (1u << i)) != 0) {
    if (firstPresent < 0) firstPresent = static_cast<int>(i);
    // Never strand a player at 0 eggs during Practice Rooster warm-up.
    if (step >= TutorialStep::CollectAndThrow && arena.players[i].inventory <= 0) {
     arena.players[i].inventory = 4;
    }
   }
  }

  bool eggHit = false;
  bool eggHitCharged = false;
  int eggHitOwner = -1;
  for (auto& e : arena.eggs) {
   if (!e.active) continue;
   const float nx = e.x + e.vx * kStep, nz = e.z + e.vz * kStep;
   const float nh = e.heightAt(e.age + kStep);
   if (hitsChicken3D({e.x, e.heightAt(e.age), e.z}, {nx, nh, nz}, bossX, bossZ, 0.f)) {
    const bool humanOwner = (e.owner >= 0 && e.owner < 12) &&
     ((presence == 0u) || ((presence & (1u << static_cast<unsigned>(e.owner))) != 0));
    if (humanOwner) {
     lastHitPlayer = e.owner;
     lastHitTicks = 90;
     ++hitCounts[static_cast<std::size_t>(e.owner)];
     eggHit = true;
     eggHitOwner = e.owner;
     eggHitCharged = eggHitCharged || e.fullCharge;
    }
    e.active = false;
   }
  }

  int moveActor = -1;
  int dodgeEdgeActor = -1;
  int guardReadyActor = -1;


  for (unsigned i = 0; i < 12; ++i) {
   const bool activePlayer = (presence & (1u << i)) != 0 && in[i].connected && !in[i].cancel;
   if (!activePlayer) {
    dodgeHeld[i] = false;
    guardHeld[i] = false;
    guardHoldTicks[i] = 0;
    skipComboHeld[i] = false;
    continue;
   }
   const auto& p = arena.players[i];
   if (!posSeeded[i]) {
    prevX[i] = p.x; prevZ[i] = p.z; posSeeded[i] = true;
   }
   const float sx = Arena::safe(in[i].x), sz = Arena::safe(in[i].z);
   const float dx = p.x - prevX[i], dz = p.z - prevZ[i];
   prevX[i] = p.x; prevZ[i] = p.z;
   const float stepDisp = std::sqrt(dx * dx + dz * dz);
   if (!p.evading && (std::abs(sx) > 0.22f || std::abs(sz) > 0.22f)) {
    // Accumulate real arena displacement when arena.step() ran, or stick travel in direct unit fixtures.
    walkDist[i] += (stepDisp > 0.0005f) ? stepDisp : (std::sqrt(sx * sx + sz * sz) * 0.045f);
   }
   if (walkDist[i] >= 0.65f && moveActor < 0) moveActor = static_cast<int>(i);

   const bool dDown = in[i].dodge || ((p.events & 8u) != 0);
   if (dDown && !dodgeHeld[i] && dodgeEdgeActor < 0) dodgeEdgeActor = static_cast<int>(i);
   dodgeHeld[i] = in[i].dodge;

   const bool gDown = in[i].guard && !in[i].aimHold;
   if (!gDown) {
    guardHeld[i] = false;
    guardHoldTicks[i] = 0;
   } else if (!guardHeld[i]) {
    if (++guardHoldTicks[i] >= 20 && guardReadyActor < 0) guardReadyActor = static_cast<int>(i);
   }


  }

  // Gentle swaying patrol & broad telegraphed rattle wind-up
  bossX = std::sin(static_cast<float>(ticks) * 0.03f) * 2.2f;
  const bool wasRattling = (telegraphTicks > 0);
  if (telegraphTicks > 0) {
   --telegraphTicks;
   if (telegraphTicks == 0) recoveryTicks = kPracticeRoosterRecoveryTicks;
  } else if (recoveryTicks > 0) {
   --recoveryTicks;
  } else if (step == TutorialStep::ReadTelegraph && (stepTicks % 45) == 0) {
   telegraphTicks = kPracticeRoosterTelegraphTicks;
  } else if (step > TutorialStep::ReadTelegraph && (ticks % 120) == 0) {
   telegraphTicks = kPracticeRoosterTelegraphTicks;
  }

  // Step progression (gated by anti-chain dwell so steps never flash past in 1 frame)
  if (step == TutorialStep::MoveAndFace) {
   if (stepTicks >= kPracticeRoosterMinStepTicks && moveActor >= 0) {
    movedOk = true;
    recordStepCompletion(TutorialStep::MoveAndFace, moveActor, TutorialStep::CollectAndThrow, in);
   }
  } else if (step == TutorialStep::CollectAndThrow) {
   if (eggHit) {
    threwHitOk = true;
    bossHp = std::max(90, bossHp - (eggHitCharged ? 55 : 40));
    telegraphTicks = kPracticeRoosterTelegraphTicks;
    recoveryTicks = 0;
    recordStepCompletion(TutorialStep::CollectAndThrow, eggHitOwner >= 0 ? eggHitOwner : firstPresent, TutorialStep::ReadTelegraph, in);
   }
  } else if (step == TutorialStep::ReadTelegraph) {
   // Requires an actual dodge during the Rooster's rattle wind-up (never auto-completes on timeout!).
   const bool rattleWindow = wasRattling || telegraphTicks > 0 || recoveryTicks > (kPracticeRoosterRecoveryTicks - 12);
   if (stepTicks >= 15 && dodgeEdgeActor >= 0 && rattleWindow) {
    readTelegraphOk = true;
    recordStepCompletion(TutorialStep::ReadTelegraph, dodgeEdgeActor, TutorialStep::HelpOrRecover, in);
   }
  } else if (step == TutorialStep::HelpOrRecover) {
   int reviveActor = -1;
   for (unsigned i = 0; i < 12; ++i) {
    if ((presence & (1u << i)) != 0 && arena.players[i].reviveTicks >= 20) {
     reviveActor = static_cast<int>(i);
     break;
    }
   }
   const int actor = guardReadyActor >= 0 ? guardReadyActor : reviveActor;
   if (stepTicks >= 20 && actor >= 0) {
    helpOrRecoverOk = true;
    for (unsigned i = 0; i < 12; ++i)
     if ((presence & (1u << i)) != 0) arena.players[i].health = std::min(arena.build[i].maxHealth, arena.players[i].health + 15);
    recordStepCompletion(TutorialStep::HelpOrRecover, actor, TutorialStep::WinAndContinue, in);
   }
  } else if (step == TutorialStep::WinAndContinue) {
   if (eggHit) {
    bossHp = std::max(0, bossHp - (eggHitCharged ? 75 : 45));
    if (bossHp == 0) {
     recordStepCompletion(TutorialStep::WinAndContinue,eggHitOwner>=0?eggHitOwner:firstPresent,TutorialStep::Complete,in);
    }
   }
  }
  return false;
 }
};
} // namespace ramen
