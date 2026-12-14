// Opening hour re-verification (autonomous run 2026-12-09): a new
// player with no outside help, fresh save to first seal guidance.
// Every teach step is pinned to the surface that teaches it, before
// the game first requires it. Denominator: 12 teach steps (arrival
// confirm, tutorial offer, rooster move/collect+aim+throw/dodge/
// guard+revive/charge, entrance collect+charge, defeat lesson,
// recovery objective + scooter/map/pause tips, wrong-turn gate
// warning, first-seal guidance), plus two driven paths (warm-up
// accepted, warm-up declined into a passive first wipe).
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
 if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}
static bool has(const std::string& s, const char* sub) { return s.find(sub) != std::string::npos; }
static Inputs idle() { Inputs in{}; for (auto& x : in) x.connected = true; return in; }
static void press(Session& s, unsigned presence, int field) {
 Inputs in = idle();
 if (field == 0) in[0].interact = true; else if (field == 1) in[0].dodge = true;
 s.step(in, presence); s.step(idle(), presence);
}
static std::unique_ptr<Session> freshSession() {
 auto storage = std::make_unique<Session>();
 storage->setCompleteGameMode(true);
 storage->companions.crewEnabled = true;
 storage->opening = MarketOpening::newGame();
 return storage;
}

static void testTeachSurfaces() {
 // 1. Arrival confirm + 2. tutorial offer, on the arrival surface.
 auto storage = freshSession(); Session& s = *storage;
 const unsigned P = 1u;
 s.step(idle(), P);
 require(s.tutorialOfferDue(), "offer due on arrival");
 require(has(tutorialOfferLine(), "{Dodge}") && has(tutorialOfferLine(), "{Confirm}"),
         "offer names both answers");
 for (int t = 0; t < kArrivalReadTicks + 5; ++t) s.step(idle(), P);
 require(has(openingText(s.opening, P, s.companions.mask), "to continue"),
         "arrival footer teaches continue after the read gate");

 // 3-7. Practice Rooster steps teach move, collect, aim, throw,
 // dodge, guard, revive (multiplayer), and charge, in that order,
 // on both the HUD prompt and the spoken line.
 PracticeRoosterTutorial rooster; rooster.start();
 rooster.step = TutorialStep::MoveAndFace;
 require(has(rooster.promptText(1), "Left Stick"), "step 1 teaches movement");
 rooster.step = TutorialStep::CollectAndThrow;
 require(has(rooster.promptText(1), "{Collect}") && has(rooster.promptText(1), "{Throw}"),
         "step 2 teaches collect and throw");
 require(has(rooster.promptText(1), "right stick"), "step 2 teaches aim before the first required hit");
 rooster.step = TutorialStep::ReadTelegraph;
 require(has(rooster.promptText(1), "{Dodge}"), "step 3 teaches dodge");
 rooster.step = TutorialStep::HelpOrRecover;
 require(has(rooster.promptText(1), "{Guard}"), "step 4 teaches guard");
 require(has(rooster.promptText(2), "Hold {Confirm}") && has(rooster.promptText(2), "revive"),
         "step 4 multiplayer teaches revive before the first downed partner");
 rooster.step = TutorialStep::WinAndContinue;
 require(has(rooster.promptText(1), "{Charge}") && has(rooster.promptText(1), "release"),
         "step 5 teaches charge before the first real fight");
 // Spoken mirror carries the same three additions.
 s.companions.mask = 0;
 s.tutorialBoss.start();
 s.tutorialBoss.step = TutorialStep::CollectAndThrow;
 require(has(voicePracticeRoosterText(s, P), "right stick"), "spoken step 2 teaches aim");
 s.tutorialBoss.step = TutorialStep::HelpOrRecover;
 require(has(voicePracticeRoosterText(s, 0x3u), "revive"), "spoken step 4 teaches revive");
 s.tutorialBoss.step = TutorialStep::WinAndContinue;
 require(has(voicePracticeRoosterText(s, P), "{Charge}"), "spoken step 5 teaches charge");
 s.tutorialBoss.active = false;

 // 8. Entrance final beat (decline path): collect and charge are
 // named before the fight starts. Throw/dodge wording is PR #60.
 MarketOpening entrance;
 entrance.stage = OpeningStage::Entrance; entrance.entranceTicks = 200;
 entrance.line = kOpeningLineCount; entrance.ajitama = 4;
 entrance.firstChoice = 0; entrance.secondChoice = 0;
 const std::string beat = openingText(entrance);
 require(has(beat, "Square picks them up"), "entrance teaches collect");
 require(has(beat, "R2") && has(beat, "charge"), "entrance teaches charge on the decline path");
 require(has(voiceOpeningText(entrance, false), "R2") && has(voiceOpeningText(entrance, false), "charge"),
         "spoken entrance teaches charge too");
}

static void testRecoveryAndFirstSealGuidance() {
 const unsigned P = 1u;
 // 9-10. After the first wipe: Geno lesson header carries the full
 // title, the errand route is named, and the recovery guide carries
 // objective plus scooter, map, and pause/Field Manual tips.
 auto storage = freshSession(); Session& s = *storage;
 s.opening = MarketOpening::afterOrder();
 s.progress.defeats = 1; s.progress.result = RunResult::Defeat; s.progress.genoGreeted = true;
 s.world.enter(P); s.step(idle(), P);
 require(has(s.explorationGoal(), "Miss Ramen") && has(s.explorationGoal(), "west gate"),
         "recovery objective names errand and first gate");
 const std::string guide = s.explorationGuideText(P);
 require(has(guide, "Tip: Dodge mounts your scooter"), "scooter tip in recovery guide");
 require(has(guide, "Tip: Press Map"), "map tip in recovery guide");
 require(has(guide, "Field Manual"), "pause/Field Manual tip in recovery guide");
 // 11. Wrong turn east: gate prompt warns and names the retreat.
 for (int t = 0; t < 3000 && s.world.area == AreaId::Market && !s.world.nearGate(0); ++t) {
  Inputs in = idle(); in[0].x = 1.f; s.step(in, P);
 }
 require(s.world.nearGate(0), "reached east gate on the wrong turn");
 const std::string gateGuide = s.explorationGuideText(P);
 require(has(gateGuide, "A boss waits just inside"), "wrong-turn gate warns");
 require(has(gateGuide, "return to the Market"), "wrong-turn gate names the retreat");
 require(has(s.explorationGoal(), "west gate"), "objective still points west after the wrong turn");

 // 12. First seal guidance after the opening victory.
 auto storage2 = freshSession(); Session& s2 = *storage2;
 s2.opening = MarketOpening::afterOrder();
 s2.progress.openingVictory = true; s2.progress.result = RunResult::Victory;
 s2.world.enter(P); s2.step(idle(), P);
 const std::string goal = s2.explorationGoal();
 require(has(goal, "Seals 0/14") && has(goal, "east gate"), "first seal goal names count and gate");
 require(has(goal, "A boss waits just inside"), "first seal goal warns about the arrival boss");
 require(!has(s2.explorationGuideText(P), "Field Manual"),
         "pause tip clears once the opening is won");
}

static void testDrivenPaths() {
 const unsigned P = 1u;
 // The opening offers the full tutorial; the separate Rooster scenario still runs.
 {
  auto storage = freshSession(); Session& s = *storage;
  s.step(idle(), P);
  press(s, P, 1); // Dodge accepts the offer
  require(s.tutorial.active && !s.tutorialBoss.active, "Dodge starts the full tutorial");
  s.tutorial.lesson=TutorialLesson::Done;
  s.step(idle(),P);
  press(s,P,0);
  require(s.tutorialBoss.active && s.tutorialBoss.quickSparring && s.tutorialBoss.step==TutorialStep::WinAndContinue,
          "confirming the finished short tutorial starts the final spar directly");
  s.tutorialBoss.start(); // The full Rooster sequence remains available from the sparring mat.
  auto acknowledge=[&]() {
   require(s.tutorialBoss.awaitingConfirm,"the Rooster waits for acknowledgement");
   s.step(idle(),P);
   press(s,P,0);
  };
  for (int t = 0; t < 120 && s.tutorialBoss.step == TutorialStep::MoveAndFace; ++t) {
   Inputs in = idle(); in[0].x = 1.f; s.step(in, P);
  }
  acknowledge();
  require(s.tutorialBoss.step == TutorialStep::CollectAndThrow, "step 1 completable by walking");
  for (int t = 0; t < 900 && s.tutorialBoss.step == TutorialStep::CollectAndThrow; ++t) {
   Inputs in = idle(); auto& pl = s.arena.players[0];
   float dx = s.tutorialBoss.bossX - pl.x, dz = s.tutorialBoss.bossZ - pl.z;
   float l = std::sqrt(dx * dx + dz * dz); if (l < .01f) l = 1;
   in[0].aimX = dx / l; in[0].aimZ = dz / l; in[0].collect = true; in[0].fire = (t % 20 == 0);
   s.step(in, P);
  }
  acknowledge();
  require(s.tutorialBoss.step == TutorialStep::ReadTelegraph, "step 2 completable by collect/aim/throw");
  for (int t = 0; t < 900 && s.tutorialBoss.step == TutorialStep::ReadTelegraph; ++t) {
   Inputs in = idle(); if (s.tutorialBoss.telegraphTicks > 0 && (t % 2 == 0)) in[0].dodge = true;
   s.step(in, P);
  }
  acknowledge();
  require(s.tutorialBoss.step == TutorialStep::HelpOrRecover, "step 3 completable by dodging the rattle");
  for (int t = 0; t < 300 && s.tutorialBoss.step == TutorialStep::HelpOrRecover; ++t) {
   Inputs in = idle(); in[0].guard = true; s.step(in, P);
  }
  acknowledge();
  require(s.tutorialBoss.step == TutorialStep::WinAndContinue, "step 4 completable by guarding");
  for (int t = 0; t < 3000 && s.tutorialBoss.active && !s.tutorialBoss.awaitingConfirm; ++t) {
   Inputs in = idle(); auto& pl = s.arena.players[0];
   float dx = s.tutorialBoss.bossX - pl.x, dz = s.tutorialBoss.bossZ - pl.z;
   float l = std::sqrt(dx * dx + dz * dz); if (l < .01f) l = 1;
   in[0].aimX = dx / l; in[0].aimZ = dz / l; in[0].collect = true; in[0].fire = (t % 20 == 0);
   s.step(in, P);
  }
  acknowledge();
  require(!s.tutorialBoss.active && s.tutorialBoss.completed, "warm-up completable end to end");
  require(s.opening.arrivalActive(), "warm-up returns to the arrival story");
 }
 // Warm-up declined: confirm through arrival, walk in, order four
 // ajitama, passive first fight ends in the Geno lesson, and the
 // guide objective recovers the player.
 {
  auto storage = freshSession(); Session& s = *storage;
  s.step(idle(), P);
  for (int page = 0; page < 6 && s.opening.arrivalActive(); ++page) {
   for (int t = 0; t < 200; ++t) s.step(idle(), P);
   press(s, P, 0);
  }
  require(s.opening.stage == OpeningStage::OutsideMarket, "arrival completes on Confirm alone");
  for (int t = 0; t < 900 && s.opening.stage == OpeningStage::OutsideMarket; ++t) {
   Inputs in = idle(); float dx = -s.opening.walkers[0].x;
   in[0].x = dx > 0.1f ? 1.f : (dx < -0.1f ? -1.f : 0.f); in[0].z = -1.f; s.step(in, P);
  }
  require(s.opening.stage == OpeningStage::InsideMarket, "doorway walk enters the Market");
  for (int t = 0; t < 900 && !s.opening.nearCounter(0); ++t) {
   Inputs in = idle(); float dx = -s.opening.walkers[0].x;
   in[0].x = dx > 0.1f ? 1.f : (dx < -0.1f ? -1.f : 0.f); in[0].z = -1.f; s.step(in, P);
  }
  require(s.opening.nearCounter(0), "counter reachable by walking north");
  press(s, P, 0);
  for (int i = 0; i < 12 && s.opening.stage == OpeningStage::Dialogue; ++i) {
   for (int t = 0; t < 30; ++t) s.step(idle(), P);
   press(s, P, 0);
  }
  require(s.opening.stage == OpeningStage::Entrance && s.opening.ajitama == 4,
          "order locks at four ajitama");
  for (int t = 0; t < 3000 && !s.opening.fightReady(); ++t) s.step(idle(), P);
  require(s.opening.fightReady() && s.arena.combat, "entrance hands off to the Golden fight");
  for (int t = 0; t < 60 * 300 && !s.genoScene.active && s.progress.result == RunResult::Active; ++t) {
   Inputs in = idle(); in[0].collect = (t % 120 < 30); s.step(in, P);
  }
  require(s.progress.result == RunResult::Defeat && s.progress.defeats == 1,
          "passive first fight is the scripted lesson loss");
  require(has(s.ambientText, "Tenka Manmen no Hasha"), "Geno lesson carries the full title");
  require(has(s.ambientText, "Southbridge Street"), "Geno lesson names the errand destination");
  for (int t = 0; t < 900 && s.genoScene.active && !s.genoScene.armed; ++t) s.step(idle(), P);
  require(s.genoScene.armed, "Geno lesson arms for dismissal");
  press(s, P, 0);
  require(s.world.exploring && has(s.explorationGoal(), "west gate"),
          "guide objective recovers the player after the lesson");
 }
}

int main() {
 testTeachSurfaces();
 testRecoveryAndFirstSealGuidance();
 testDrivenPaths();
 std::printf("opening_hour_tests: %d checks passed\n", gChecks);
 return 0;
}
