// A6a: the first Collect press at the counter. The CounterVisit emit arms
// the Narrative release guard, so a Collect press that begins after entry
// must never be treated as held-from-before. The counter entry seeds the
// Collect guard from the live input level: a player whose Collect is up
// at entry gets a fresh edge on the first press, while the press that
// opened the counter stays guarded until release. The no-input entry
// (direct openCounter, the JNI path) keeps the safe requireRelease
// default and is pinned as the fallback, not the fixed path.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.world.enter(presence); s.world.area=area;
}
int main() {
 // --- A partner's fresh Collect on the first counter tick opens the scene. ---
 // Player 0 opens the counter with Collect; player 1's Collect is up at
 // entry, so player 1's first press after entry is fresh and must open
 // the Right Ramen scene at once, not on a second press.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,7);
  s.step(idle(),7);
  auto open=idle(); open[0].collect=true; s.step(open,7);
  require(s.meal.counterOpen && s.story.visits==1,"Collect opens the counter and records the visit");
  require(!s.story.talkHeld[1],"the seeded guard records player 1 Collect as up at entry");
  auto talk=idle(); talk[1].collect=true; s.step(talk,7);
  require(s.story.active,"the first fresh Collect after entry opens the story scene");
  for(int t=0;t<25;t++) s.step(idle(),7);
  auto confirm=idle(); confirm[0].interact=true; s.step(confirm,7);
  require(s.story.stage==1 && s.story.active && s.story.ready,"acknowledging opens the next beat in the same sitting");
 }
 // --- The press that opened the counter stays guarded until release. ---
 // Holding the opening Collect must not also open the scene: one press,
 // one action. Release and a fresh press then open it.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.step(idle(),1);
  auto held=idle(); held[0].collect=true; s.step(held,1);
  require(s.meal.counterOpen,"Collect opens the counter");
  for(int t=0;t<5;t++) { s.step(held,1); require(!s.story.active,"a held opening Collect never opens the scene"); }
  s.step(idle(),1);
  auto fresh=idle(); fresh[0].collect=true; s.step(fresh,1);
  require(s.story.active,"release plus a fresh Collect opens the scene");
 }
 // --- No-input entry keeps the safe default (fallback pin). ---
 // A direct openCounter with no input frame arms every guard, exactly
 // as before: the first Collect is swallowed and the second opens the
 // scene. This is the JNI/restore fallback, pinned so the seeded path
 // cannot silently change it.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory;
  s.world.enter(1); s.step(idle(),1);
  require(s.openCounter(),"direct openCounter opens the counter");
  require(s.story.talkHeld[0],"no-input entry arms the Collect guard");
  auto first=idle(); first[0].collect=true; s.step(first,1);
  require(!s.story.active,"no-input entry swallows the first Collect (safe default)");
  s.step(idle(),1);
  auto second=idle(); second[0].collect=true; s.step(second,1);
  require(s.story.active,"the second Collect opens the scene after a no-input entry");
 }
 // --- Seeded entry with Collect up: the first press opens at once. ---
 // The overload carries the live frame: Collect up at entry seeds the
 // guard false, so the very first Collect step opens the scene.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory;
  s.world.enter(1); s.step(idle(),1);
  auto entry=idle();
  require(s.openCounter(&entry,1),"seeded openCounter opens the counter");
  require(!s.story.talkHeld[0],"seeding records Collect as up at entry");
  auto first=idle(); first[0].collect=true; s.step(first,1);
  require(s.story.active,"the first Collect after a seeded entry opens the scene");
 }
 // --- Seeded entry with Collect down: the held level stays guarded. ---
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory;
  s.world.enter(1); s.step(idle(),1);
  auto entry=idle(); entry[0].collect=true;
  require(s.openCounter(&entry,1),"seeded openCounter opens the counter");
  require(s.story.talkHeld[0],"seeding records Collect as held at entry");
  auto held=idle(); held[0].collect=true; s.step(held,1);
  require(!s.story.active,"a Collect held from entry does not open the scene");
  s.step(idle(),1);
  auto fresh=idle(); fresh[0].collect=true; s.step(fresh,1);
  require(s.story.active,"release plus a fresh Collect opens the scene");
 }
 // --- Cancel-held entry seeds the guard: releasing Cancel while holding Collect opens nothing. ---
 // Player 0 enters with Cancel and Collect both held. Cancel
 // suppresses talk, so the held Collect is not a fresh press: the
 // seed must record the slot as guarded, and releasing Cancel while
 // still holding Collect must not open the scene. Release plus a
 // fresh press then opens it.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory;
  s.world.enter(1); s.step(idle(),1);
  auto entry=idle(); entry[0].cancel=true; entry[0].collect=true;
  require(s.openCounter(&entry,1),"seeded openCounter opens the counter");
  require(s.story.talkHeld[0],"Cancel-held entry seeds the Collect guard");
  auto held=idle(); held[0].collect=true; s.step(held,1);
  require(!s.story.active,"releasing Cancel while holding Collect does not open the scene");
  s.step(idle(),1);
  auto fresh=idle(); fresh[0].collect=true; s.step(fresh,1);
  require(s.story.active,"release plus a fresh Collect opens the scene");
 }
 // --- A late joiner holding Collect opens nothing without a fresh press. ---
 // Player 1 is absent at entry, so the seed reads no live level for
 // that slot: it must seed guarded. Joining with Collect held must
 // not open the scene; release plus a fresh press opens it.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory;
  s.world.enter(1); s.step(idle(),1);
  auto entry=idle();
  require(s.openCounter(&entry,1),"seeded openCounter opens the counter");
  require(s.story.talkHeld[1],"an absent slot seeds guarded");
  auto join=idle(); join[1].collect=true; s.step(join,3);
  require(!s.story.active,"a late joiner holding Collect does not open the scene");
  s.step(idle(),3);
  auto fresh=idle(); fresh[1].collect=true; s.step(fresh,3);
  require(s.story.active,"release plus a fresh Collect opens the scene");
 }
 // --- A reconnect holding Collect opens nothing without a fresh press. ---
 // Player 0 is disconnected at entry, so the seed reads no live level
 // for that slot: it must seed guarded. Reconnecting with Collect
 // held must not open the scene; release plus a fresh press opens it.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory;
  s.world.enter(1); s.step(idle(),1);
  auto entry=idle(); entry[0].connected=false; entry[0].collect=true;
  require(s.openCounter(&entry,1),"seeded openCounter opens the counter");
  require(s.story.talkHeld[0],"a disconnected slot seeds guarded");
  auto held=idle(); held[0].collect=true; s.step(held,1);
  require(!s.story.active,"a reconnect holding Collect does not open the scene");
  s.step(idle(),1);
  auto fresh=idle(); fresh[0].collect=true; s.step(fresh,1);
  require(s.story.active,"release plus a fresh Collect opens the scene");
 }
 std::cout<<"counter-collect-guard checks="<<checks<<" PASS\n"; return 0;
}
