// Soak depth pass 4 (2026-12-10): tick counters that could pin or
// overflow over a long run.
//
// Depth 3 saturated the counters that accrue in states that persist
// indefinitely. This pass covers the countdown side and the remaining
// accrual sites:
//
//  - Fifteen landmark/choice dialogue steppers decremented
//    dialogueTicks unclamped (only Betty's interior and Miss Ramen's
//    interior clamped, the established pattern): a corrupt INT_MIN
//    overflowed on decrement (UBSan on base) and a corrupt huge value
//    pinned the dialogue active effectively forever. All clamp to
//    0..100000 before decrementing now; authored 240 is unchanged.
//  - BrothWalkers stageTicks is saved with no upper bound: a loaded
//    INT_MAX overflowed on the next increment before the >=600
//    transition check. Increment saturates and validBrothWalkers
//    caps at 100000 (legitimate play never stores above 599).
//  - StuggleBrother's four saved tick counters had no upper bound:
//    corrupt values pinned an activity/cooldown/encounter for years
//    of ticks, and cooldown INT_MIN overflowed on decrement. Step
//    clamps all four; validStuggle caps at 100000.
//  - PracticeRoosterTutorial ticks/stepTicks were int and accrue for
//    as long as the player idles in the tutorial. Widened to
//    uint64_t, matching arena/boss-encounter ticks; the phase and
//    modulo readers are unchanged.
//  - QTE stateTicks/ticksInPrompt/suspendTicks and TargetChallenge
//    ticksElapsed increments saturate at 100000 (every legitimate
//    transition fires far below that).
//  - Boss Suite attempt counters saturate at 100000 at all four
//    launch/restart sites instead of overflowing int.
//
// Plus soak invariants: a dialogue stepped from the clamp cap ends,
// broth/stuggle records at the cap round-trip, and the tutorial
// clock keeps counting past the old int range.
#include "gameplay/session.h"
#include <climits>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"soak_depth4 assertion failed: "<<why<<'\n'; std::exit(1); } }
template<typename T> void dialogueClamp(const char* name) {
 T m; m.active=true; m.dialogueTicks=INT_MIN; m.stepInteraction();
 require(!m.active,name);
 T n; n.active=true; n.dialogueTicks=INT_MAX; n.stepInteraction();
 require(n.active && n.dialogueTicks==99999,name);
 T o; o.active=true; o.dialogueTicks=240; o.stepInteraction();
 require(o.active && o.dialogueTicks==239,name);
}
} // namespace
int main() {
 // Fifteen dialogue steppers clamp corrupt ticks (two already did).
 dialogueClamp<AntiquarianSociety>("antiquarian dialogue clamps");
 dialogueClamp<BancroftTower>("bancroft dialogue clamps");
 dialogueClamp<BlackstoneCanal>("canal dialogue clamps");
 dialogueClamp<Convergence>("convergence dialogue clamps");
 dialogueClamp<GreenHillPark>("green hill dialogue clamps");
 dialogueClamp<HistoricalEasterEggs>("easter eggs dialogue clamps");
 dialogueClamp<HurricaneBettysExterior>("betty exterior dialogue clamps");
 dialogueClamp<HurricaneBettysInterior>("betty interior dialogue clamps");
 dialogueClamp<MechanicsHall>("mechanics dialogue clamps");
 dialogueClamp<MissRamenExterior>("miss exterior dialogue clamps");
 dialogueClamp<MissRamenInterior>("miss interior dialogue clamps");
 dialogueClamp<TotalityWall>("totality dialogue clamps");
 dialogueClamp<TurtleBoy>("turtle boy dialogue clamps");
 dialogueClamp<UnionStation>("union dialogue clamps");
 dialogueClamp<WorcesterCommon>("common dialogue clamps");
 {
  SusanoChoice c; c.active=true; c.dialogueTicks=INT_MIN; c.stepChoice();
  require(!c.active,"susano choice dialogue clamps");
  SusanoChoice d; d.active=true; d.dialogueTicks=INT_MAX; d.stepChoice();
  require(d.active && d.dialogueTicks==99999,"susano choice dialogue caps");
 }
 // A dialogue at the clamp cap ends within the cap, never pins.
 {
  AntiquarianSociety m; m.active=true; m.dialogueTicks=INT_MAX;
  for(int i=0;i<100001 && m.active;i++) m.stepInteraction();
  require(!m.active,"capped dialogue ends");
 }
 // Broth walker stage clock saturates and the record caps.
 {
  BrothWalkers b; b.stage=BrothWalkerStage::Shuffling; b.district=AreaId::NorwichStreet;
  b.stageTicks=INT_MAX; b.stepInteraction();
  require(b.stage==BrothWalkerStage::OffscreenResolution,"broth stage transitions past the cap");
  BrothWalkers c; c.stage=BrothWalkerStage::Shuffling; c.district=AreaId::NorwichStreet;
  c.stageTicks=100001;
  require(!validBrothWalkers(c),"broth stageTicks above the cap is invalid");
  c.stageTicks=100000;
  require(validBrothWalkers(c),"broth stageTicks at the cap is valid");
  BrothWalkers d; require(loadBrothWalkers(saveBrothWalkers(c),d),"broth record at cap loads");
  require(saveBrothWalkers(d)==saveBrothWalkers(c),"broth record at cap round-trips");
  BrothWalkers e; e.stage=BrothWalkerStage::PlayerInteraction; e.dialogueTicks=INT_MIN;
  e.stepInteraction();
  require(e.stage==BrothWalkerStage::Fed,"broth dialogue corrupt ticks resolve");
 }
 // Stuggle saved ticks clamp at step entry and cap in valid.
 {
  StuggleBrother s; s.cooldownTicks=INT_MIN; s.activityTicks=INT_MAX;
  s.encounterTicks=INT_MAX; s.dialogueTicks=INT_MAX;
  WorldClock clock; clock.minuteOfDay=900; StuggleContext ctx;
  s.step({},0,clock,ctx);
  require(s.cooldownTicks==0,"stuggle cooldown corrupt value clamps");
  require(s.activityTicks<=100000 && s.encounterTicks<=100000 && s.dialogueTicks<=100000,"stuggle ticks clamp at step entry");
  StuggleBrother t; t.cooldownTicks=100001;
  require(!validStuggle(t),"stuggle ticks above the cap are invalid");
  t.cooldownTicks=100000; t.activityTicks=100000; t.encounterTicks=100000; t.dialogueTicks=100000;
  require(validStuggle(t),"stuggle ticks at the cap are valid");
  StuggleBrother u; require(loadStuggle(saveStuggle(t),u),"stuggle record at cap loads");
  require(saveStuggle(u)==saveStuggle(t),"stuggle record at cap round-trips");
 }
 // Tutorial clock widens past the old int range.
 {
  PracticeRoosterTutorial t; t.active=true;
  t.ticks=static_cast<std::uint64_t>(INT_MAX); t.stepTicks=static_cast<std::uint64_t>(INT_MAX);
  std::array<Input,12> in{}; Arena a{};
  t.tick(in,1,a);
  require(t.ticks==static_cast<std::uint64_t>(INT_MAX)+1,"tutorial ticks count past int range");
  require(t.stepTicks==static_cast<std::uint64_t>(INT_MAX)+1,"tutorial step ticks count past int range");
 }
 // QTE and target-challenge clocks saturate on corrupt state.
 {
  QteSequence q; q.state=QteState::CinematicStart; q.stateTicks=INT_MAX;
  std::array<Input,12> in{}; q.step(in,1);
  require(q.state==QteState::CameraTransition && q.stateTicks==0,"qte state ticks saturate into transition");
  TargetChallenge tc; tc.active=true; tc.ticksElapsed=INT_MAX; tc.ticksRemaining=INT_MAX;
  Arena a{}; tc.step(a,1);
  require(tc.ticksElapsed==INT_MAX,"target challenge clock saturates");
 }
 // Suite attempt counters saturate at launch.
 {
  Session s; s.suite.active=true; s.suite.openingAttempts=100000;
  s.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]=100000;
  require(s.launchSuiteFight(SuiteFightKind::Opening,BossId::GoldenChicken,1),"suite opening launches at attempt cap");
  require(s.suite.openingAttempts==100000,"opening attempts saturate");
  Session s2; s2.suite.active=true;
  s2.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]=100000;
  require(s2.launchSuiteFight(SuiteFightKind::Encounter,BossId::KettleWarden,1),"suite encounter launches at attempt cap");
  require(s2.suite.attempts[static_cast<std::size_t>(BossId::KettleWarden)]==100000,"encounter attempts saturate");
 }
 std::cout<<"soak_depth4: "<<checks<<" checks passed\n";
 return 0;
}
