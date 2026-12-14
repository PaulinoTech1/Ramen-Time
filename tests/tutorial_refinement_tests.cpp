#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"

using namespace ramen;
using Inputs = std::array<Input, 12>;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
 ++gChecks;
 if (!ok) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  std::exit(1);
 }
}
static bool has(const std::string& s, const char* sub) {
 return s.find(sub) != std::string::npos;
}
static Inputs idle() {
 Inputs in{};
 for (auto& x : in) x.connected = true;
 return in;
}

static void testCompanionIsolationInPracticeRoosterAndFieldManual() {
 auto storage = std::make_unique<Session>();
 Session& s = *storage;
 s.setCompleteGameMode(true);
 s.companions.crewEnabled = true;
 s.opening = MarketOpening::newGame();

 // Step once with solo human P1 (June) -> companions Theo (slot 1) & Wren (slot 2) join crew mask!
 s.step(idle(), 1u);
 require(s.companions.mask == 0x6u, "Theo and Wren occupy companion slots 1 and 2 in solo crew mode");

 // Companion Dodge edge on slot 1 must NEVER accept the tutorial offer!
 {
  Inputs compDodge = idle();
  compDodge[1].dodge = true;
  compDodge[2].dodge = true;
  s.step(compDodge, 1u);
  require(!s.tutorialBoss.active && s.tutorialOfferDue(), "companion inputs never accept the tutorial offer");
 }

 // Human P1 accepts the offer -> Practice Rooster warm-up starts
 {
  Inputs p1Dodge = idle();
  p1Dodge[0].dodge = true;
  s.step(p1Dodge, 1u);
  require(s.tutorial.active && s.tutorial.roosterAfterPractice,"P1 fresh Dodge starts practice including the Rooster");
  s.tutorial.lesson=TutorialLesson::Done;
  s.step(idle(),1u);
  auto confirm=idle(); confirm[0].interact=true;
  s.step(confirm,1u);
  require(s.tutorialBoss.active,"confirming the last lesson brings in the Rooster");
  s.tutorialBoss.start();
 }

 // Companions trying to move, throw, dodge, guard, or hold L1+L2 for 180 ticks must NEVER advance or skip!
 for (int t = 0; t < 180; ++t) {
  Inputs compBusy = idle();
  compBusy[1].x = 1.0f; compBusy[1].fire = true; compBusy[1].dodge = (t % 2 == 0);
  compBusy[1].guard = true; compBusy[1].aimHold = true;
  compBusy[2].z = -1.0f; compBusy[2].charge = true;
  compBusy[2].guard = true; compBusy[2].aimHold = true;
  s.step(compBusy, 1u);
 }
 require(s.tutorialBoss.active && s.tutorialBoss.step == TutorialStep::MoveAndFace,
         "companions cannot move, advance, or skip Practice Rooster steps");

 // Same isolation guarantee in the 20-Lesson Field Manual:
 s.startFieldManual(1u);
 require(s.tutorial.active && s.tutorial.lesson == TutorialLesson::Move, "Field Manual opens at Lesson 1");
 for (int t = 0; t < 180; ++t) {
  Inputs compBusy = idle();
  compBusy[1].x = 1.0f; compBusy[1].guard = true; compBusy[1].aimHold = true;
  compBusy[2].x = -1.0f; compBusy[2].interact = true;
  s.step(compBusy, 1u);
 }
 require(s.tutorial.active && s.tutorial.lesson == TutorialLesson::Move,
         "companions cannot advance or skip Field Manual lessons");
}

static void testPracticeRoosterPacingSpokenStepsAndMultiCharacterAttribution() {
 auto storage = std::make_unique<Session>();
 Session& s = *storage;
 s.setCompleteGameMode(true);
 s.opening = MarketOpening::newGame();

 // 3 human players present: P1 (June), P2 (Theo), P3 (Wren)
 constexpr unsigned kParty3 = 0x7u;
 s.step(idle(), kParty3);
 {
  Inputs acc = idle();
  acc[0].dodge = true;
  s.step(acc, kParty3);
  s.tutorial.lesson=TutorialLesson::Done;
  s.step(idle(),kParty3);
  acc[0].dodge=false; acc[0].interact=true;
  s.step(acc,kParty3);
  require(s.tutorialBoss.active, "3-player Practice Rooster warm-up active");
  s.tutorialBoss.start();
 }

 auto acknowledge=[&]() {
  if(!s.tutorialBoss.awaitingConfirm) std::fprintf(stderr,"Rooster still on step %d\n",static_cast<int>(s.tutorialBoss.step));
  require(s.tutorialBoss.awaitingConfirm,"completed Rooster action waits for Confirm");
  s.step(idle(),kParty3);
  auto confirm=idle(); confirm[0].interact=true;
  s.step(confirm,kParty3);
 };
 // Initial spoken step 1:
 const std::string sp1 = speakableText(s, kParty3);
 require(has(sp1, "Practice Rooster:") && has(sp1, "Step 1 of 5"), "Step 1 is spoken out loud");
 s.voice.announce(sp1);
 const auto seqStep1 = s.voice.sequence;
 // Steady-state frames do not re-announce TTS:
 for (int t = 0; t < 10; ++t) {
  s.step(idle(), kParty3);
  s.voice.announce(speakableText(s, kParty3));
 }
 require(s.voice.sequence == seqStep1, "Step 1 TTS does not chatter across idle ticks");

 // Step 1 completed by P1 (June):
 for (int t = 0; t < 45 && s.tutorialBoss.step == TutorialStep::MoveAndFace; ++t) {
  Inputs walk = idle();
  walk[0].x = 1.0f;
  s.step(walk, kParty3);
 }
 acknowledge();
 require(s.tutorialBoss.step == TutorialStep::CollectAndThrow, "June completes Step 1");
 const std::string sp2 = speakableText(s, kParty3);
 require(has(sp2, "June (P1) completed Step 1: Move and Face!") && has(sp2, "Step 2 of 5"),
         "Step 2 TTS speaks June's Step 1 attribution + Step 2 instruction");
 require(has(s.tutorialBoss.promptText(3), "June (P1) completed Step 1"),
         "Step 2 HUD displays June's Step 1 attribution");

 // O2 fix: air-ball R1 throws never complete Step 2, and holding R2 Charge never skips!
 for (int t = 0; t < 95; ++t) {
  Inputs missAndCharge = idle();
  missAndCharge[1].fire = (t == 0);
  missAndCharge[0].charge = true;
  s.step(missAndCharge, kParty3);
 }
 require(s.tutorialBoss.active && s.tutorialBoss.step == TutorialStep::CollectAndThrow,
         "missed R1 throws and full R2 charges never advance or skip Step 2");

 // Step 2 completed by P2 (Theo) landing an actual egg hit:
 s.arena.eggs[0] = {s.tutorialBoss.bossX, s.tutorialBoss.bossZ + 0.3f, 0.f, -14.f, 0.f, 1, true, 12, 0.9f, 0.5f, false, false};
 s.step(idle(), kParty3);
 acknowledge();
 require(s.tutorialBoss.step == TutorialStep::ReadTelegraph, "Theo's real egg hit completes Step 2");
 const std::string sp3 = speakableText(s, kParty3);
 require(has(sp3, "Theo (P2) completed Step 2: Grab and Throw!") && has(sp3, "Step 3 of 5"),
         "Step 3 TTS attributes Theo for Step 2");

 // O1 fix: waiting out the entire telegraph + recovery window WITHOUT dodging NEVER auto-completes Step 3!
 for (int t = 0; t < 160; ++t) s.step(idle(), kParty3);
 require(s.tutorialBoss.step == TutorialStep::ReadTelegraph,
         "O1 fix: Step 3 never auto-completes when the rattle telegraph expires without a dodge");

 // Wait until the Rooster rattles again, then P3 (Wren) dodges!
 for (int t = 0; t < 90 && s.tutorialBoss.telegraphTicks == 0; ++t) s.step(idle(), kParty3);
 require(s.tutorialBoss.telegraphTicks > 0, "Rooster re-triggers rattle telegraph for player practice");
 {
  Inputs wrenDodge = idle();
  wrenDodge[2].dodge = true;
  s.step(wrenDodge, kParty3);
 }
 acknowledge();
 require(s.tutorialBoss.step == TutorialStep::HelpOrRecover, "Wren's dodge during rattle completes Step 3");
 const std::string sp4 = speakableText(s, kParty3);
 require(has(sp4, "Wren (P3) completed Step 3: Dodge the Rattle!") && has(sp4, "Step 4 of 5"),
         "Step 4 TTS attributes Wren for Step 3");

 // Step 4: carried Dodge does not chain; P2 (Theo) holds Guard (L1) to complete Step 4!
 for (int t = 0; t < 26 && s.tutorialBoss.step == TutorialStep::HelpOrRecover; ++t) {
  Inputs theoGuard = idle();
  theoGuard[1].guard = true;
  s.step(theoGuard, kParty3);
 }
 acknowledge();
 require(s.tutorialBoss.step == TutorialStep::WinAndContinue, "Theo's Guard hold completes Step 4");
 const std::string sp5 = speakableText(s, kParty3);
 require(has(sp5, "Theo (P2) completed Step 4: Brace, Revive and Cure!") && has(sp5, "Step 5 of 5"),
         "Step 5 TTS attributes Theo for Step 4");

 // Step 5: P1 (June) finishes the Practice Rooster with real hits -> spoken outro credits June!
 for (int hit = 0; hit < 5 && s.tutorialBoss.active && !s.tutorialBoss.awaitingConfirm; ++hit) {
  s.arena.eggs[0] = {s.tutorialBoss.bossX, s.tutorialBoss.bossZ + 0.3f, 0.f, -14.f, 0.f, 0, true, 25, 0.9f, 0.5f, true, false};
  s.step(idle(), kParty3);
 }
 acknowledge();
 require(!s.tutorialBoss.active && s.tutorialBoss.completed, "June defeats Practice Rooster");
 const std::string outroSpoken = speakableText(s, kParty3);
 require(has(outroSpoken, "Practice Rooster: Rattled and roasted by June (P1)!"),
         "Completion outro speaks June's final blow attribution out loud");
}

static void testFieldManualAttributionScoreboardAndNonAccidentalSkip() {
 auto storage = std::make_unique<Session>();
 Session& s = *storage;
 s.setCompleteGameMode(true);
 constexpr unsigned kParty2 = 0x3u; // P1 June + P2 Theo
 s.startFieldManual(kParty2);
 require(s.tutorial.active && s.tutorial.lesson == TutorialLesson::Move, "Field Manual starts at Walk");

 // P2 (Theo) walks to complete Lesson 1 -> Lesson 2 speaks Theo's attribution!
 for (int t = 0; t < 60 && s.tutorial.lesson == TutorialLesson::Move; ++t) {
  Inputs walk = idle();
  walk[1].x = 1.0f;
  s.step(walk, kParty2);
 }
 require(s.tutorial.awaitingConfirm && s.tutorial.lesson==TutorialLesson::Move,"walking waits for confirmation");
 s.step(idle(),kParty2); auto confirmMove=idle(); confirmMove[1].interact=true; s.step(confirmMove,kParty2);
 require(s.tutorial.lesson == TutorialLesson::Pickup, "Theo walking advances to Pickup");
 require(has(speakableText(s, kParty2), "Theo (P2) completed Lesson 1: Walk!"),
         "Field Manual TTS credits Theo for Lesson 1");
 require(has(s.fieldManualHudText(kParty2), "Theo (P2) completed Lesson 1: Walk!"),
         "Field Manual HUD credits Theo for Lesson 1");

 // Deliberate L1+L2 skip by P1 (June) on Pickup -> Lesson 3 credits June's skip, carried hold never chain-skips Aim!
 s.step(idle(), kParty2);
 Inputs dualHold = idle();
 dualHold[0].guard = true;
 dualHold[0].aimHold = true;
 for (int t = 0; t < kTutorialSkipHoldTicks; ++t) s.step(dualHold, kParty2);
 require(s.tutorial.lesson == TutorialLesson::Aim, "fresh L1+L2 hold skips Pickup");
 for (int t = 0; t < 180; ++t) s.step(dualHold, kParty2);
 require(s.tutorial.lesson == TutorialLesson::Aim, "carried L1+L2 hold never chain-skips Aim");

 // D4 fix: target hits in Field Manual surface both the character hit banner AND persistent scoreboard!
 s.arena.eggs[0] = {s.arena.targetX, s.arena.targetZ + 0.35f, 0.f, -15.f, 0.f, 1, true, 20, 0.9f, 0.5f, true, false};
 s.step(idle(), kParty2);
 const std::string hudAfterTheoHit = s.fieldManualHudText(kParty2);
 require(has(hudAfterTheoHit, "P2 (Theo) HIT THE TARGET! (CHARGED!)"), "D4 fix: HUD shows attributed target-hit banner");
 require(has(hudAfterTheoHit, "Target Scoreboard: P2 (Theo)=1"), "D4 fix: HUD shows Target Scoreboard");

 // Trailing R1 (`fire`) on a card lesson NEVER skips the card!
 s.tutorial.lesson = TutorialLesson::TeamPlay;
 s.tutorial.enterLesson(s.arena, kParty2);
 s.step(idle(), kParty2);
 {
  Inputs r1Only = idle();
  r1Only[0].fire = true;
  s.step(r1Only, kParty2);
  require(s.tutorial.lesson == TutorialLesson::TeamPlay, "R1 throw never accidentally skips a card lesson");
  Inputs confirmPress = idle();
  confirmPress[0].interact = true;
  s.step(confirmPress, kParty2);
  require(s.tutorial.lesson == TutorialLesson::BossReading, "Confirm advances a card lesson cleanly");
 }

 // D7 fix: completeGameMode exploration HUD is a compact actionable card, not a 25-line encyclopedia wall!
 s.tutorial.finish(s.arena);
 s.progress.openingVictory = true;
 s.world.enter(1u);
 const std::string compactGuide = s.explorationGuideText(1u);
 int newlines = 0;
 for (char ch : compactGuide) if (ch == '\n') ++newlines;
 require(newlines <= 8, "D7 fix: completeGameMode exploration HUD stays compact (<= 9 lines)");
}

// Boss play-test 2026-12-13: the Practice Rooster never mentioned revives, curing poison, or
// charging together. Steps 4 and 5 now name all three, solo and co-op.
static void testPracticeRoosterTeachesReviveCureAndChargeTogether() {
 ramen::PracticeRoosterTutorial t; t.start();
 t.step = ramen::TutorialStep::HelpOrRecover;
 for (unsigned party : {1u, 3u}) {
  const std::string s4 = t.coreInstructionText(party);
  require(has(s4, "revive") || has(s4, "Revive"), "Step 4 names reviving");
  require(has(s4, "Cure") && has(s4, "{Guard} + {Confirm}"), "Step 4 names curing poison, self-cure included");
  require(has(s4, "hold Guard ({Guard})"), "Step 4 still completes on the Guard brace");
 }
 require(!has(t.coreInstructionText(1), "teammate"), "solo Step 4 uses partner wording");
 t.step = ramen::TutorialStep::WinAndContinue;
 for (unsigned party : {1u, 3u}) {
  const std::string s5 = t.coreInstructionText(party);
  require((has(s5, "harge together") || has(s5, "stack a charge")) && has(s5, "1.5 times"), "Step 5 names the cooperative charged attack");
 }
 require(!has(t.coreInstructionText(1), "teammate"), "solo Step 5 uses partner wording");
 require(std::string(ramen::PracticeRoosterTutorial::stepShortName(3)) == "Brace, Revive and Cure", "Step 4's credit name covers the new teaching");
}
int main() {
 testPracticeRoosterTeachesReviveCureAndChargeTogether();
 testCompanionIsolationInPracticeRoosterAndFieldManual();
 testPracticeRoosterPacingSpokenStepsAndMultiCharacterAttribution();
 testFieldManualAttributionScoreboardAndNonAccidentalSkip();
 std::printf("tutorial_refinement_tests: %d checks passed\n", gChecks);
 return 0;
}
