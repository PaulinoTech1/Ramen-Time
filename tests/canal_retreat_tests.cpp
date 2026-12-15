// F1 (G-059/G-060/G-061): Canal Collect retreat -> Market must not softlock.
//
// Repro on main fb41be82: after a retreat the Market-visit bump activates
// a pending Market story branch (quest 13, The Restaurant at 2:13 AM,
// activates on the first Market visit and re-presents on every visit
// until its chain completes). The branch consumes the whole exploration
// frame before npcs.step, world.step and the ambientText decay, so the
// return banner sticks at 240 ticks, NPCs freeze, and movement input is
// ignored - and the branch has no display branch in the world view, so
// the player sees only a frozen world and a stuck banner. The trapped
// state persists in the save (RTQUEST stages/choices + RTWORLD visits),
// so Main Menu + Continue and force-stop + relaunch do not clear it.
//
// Fix (story_quests.h + session.h + native.cpp worldText):
//  - the pending Market story branch renders in the world view, with its
//    options and prompt, so the player can see what the game is waiting for;
//  - a Market story branch with no input progress for 1200 ticks (20 s)
//    defers to the next visit (the quest stays pending; nothing is skipped
//    or resolved), so a broken Confirm path can never trap the player.
// Fix-round (challenger hole): the 1200-tick idle counter resets on ANY
// nav edge (generic path) or ANY selection/stage change (late-night
// path), so sustained nav waggle starved the escape hatch forever.
// A second counter (marketOpenTicks) counts every tick the branch is
// open and is never reset by input; past 3600 ticks (60 s) the branch
// defers regardless of nav activity. The Counter trigger path never
// defers. Block 5 is a real save round-trip (saveQuests/saveWorld ->
// fresh Session -> loadQuests/restoreWorldState), not hand-built state.
// The fortune encounter is unchanged (mandatory by design, needs spaced
// confirms) and is pinned as such below.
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
// One fresh Confirm press on the given slot (press one tick, release one).
static void pressX(Session& s,unsigned presence,int slot) {
 auto pr=idle(); pr[static_cast<std::size_t>(slot)].interact=true; s.step(pr,presence);
 s.step(idle(),presence);
}
static bool retreats(Session& s,unsigned presence) {
 s.step(idle(),presence);
 auto sq=idle(); sq[0].collect=true; s.step(sq,presence);
 s.step(idle(),presence);
 return s.world.area==AreaId::Market;
}
static bool walksRight(Session& s,unsigned presence) {
 const float x0=s.world.walkers[0].x;
 auto walk=idle(); walk[0].x=1.0f;
 for(int t=0;t<60;t++) s.step(walk,presence);
 return s.world.walkers[0].x>x0+0.1f;
}
// Stick waggle: z=+1, 0, -1, 0, ... -> a nav edge every 2 ticks.
// A trapped player mashing the D-pad/stick produces exactly this.
static Inputs waggleGen(int t) { auto w=idle(); const int ph=t%4; w[0].z=(ph==0)?1.0f:(ph==2)?-1.0f:0.0f; return w; }
// First tick (1-based) at which the Market modal is gone; -1 if still open after n.
static int deferTick(Session& s,unsigned presence,int n,Inputs (*gen)(int)) {
 for(int t=0;t<n;t++) {
  Inputs in=gen?gen(t):idle();
  s.step(in,presence);
  if(!s.marketStoryModalOpen()) return t+1;
 }
 return -1;
}
// Quest 12 (the Alleyway Chairman) reaches its branch on Market visit 3
// and comes first in story order. It is a walking event that never opens
// a branch, so a check of the generic quest 13 branch across visits
// settles it the way a player would.
static void settleChairman(Session& s) {
 s.quests.discover(12); s.quests.activate(12);
 chairmanRecord(s.quests,true,0,false);
 storyChoose(s.quests,s.progress,12,0,3,false);
}
int main() {
 // --- 1. Retreat opens the quest-13 branch visibly; X dismisses it. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  require(retreats(s,3),"retreat reaches the Market");
  require(!s.ambientText.empty() && s.ambientTextTicks>=239 && s.ambientTextTicks<=240,"return banner set on arrival (the per-tick dwell may already have counted the arrival tick)");
  s.step(idle(),3); // first Market tick: the branch opens
  require(s.marketStoryModalOpen(),"quest-13 branch owns the frame after arrival");
  require(s.choiceModalActive(),"the open Market branch is a choice modal: Java routes the D-pad hat to its choices (0.1.51 finding 1)");
  require(!s.marketStoryModalText().empty(),"branch text renders in the world view");
  require(s.marketStoryModalText().find("2:13")!=std::string::npos,"branch text names the 2:13 AM shop");
  pressX(s,3,0); // Rumor: first effective Confirm notes the wrong hour
  pressX(s,3,0); // second Confirm defers to the next visit
  require(!s.marketStoryModalOpen(),"two Confirms dismiss the branch");
  require(!s.choiceModalActive(),"a dismissed branch hands the vertical axis back to walking");
  require(s.marketStoryModalText().empty(),"no branch text once deferred");
  require(s.quests.choices[13]==0 && s.quests.stages[13]==2,"dismissal defers; the quest stays pending");
  require(walksRight(s,3),"P1 walks after the branch is dismissed");
 }
 // --- 2. F1 repro: no input at all, the banner clears and movement returns. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  require(retreats(s,3),"repro: retreat reaches the Market");
  for(int t=0;t<300;t++) s.step(idle(),3);
  require(s.ambientTextTicks<240,"repro: the banner dwell counts down while the branch waits (soak depth 2 removed the freeze)");
  // Pure idle: the walker must not have moved while the branch waits.
  require(s.world.walkers[0].x==-1.8f,"repro: P1 does not move while the branch waits");
  for(int t=0;t<1200;t++) s.step(idle(),3); // past the 1200-tick idle limit
  require(s.ambientText.empty() && s.ambientTextTicks==0,"no-input: return banner clears after the branch defers");
  require(!s.marketStoryModalOpen(),"no-input: branch auto-defers after 1200 idle ticks");
  require(s.quests.choices[13]==0 && s.quests.stages[13]==2,"no-input: the quest stays pending after auto-defer");
  require(walksRight(s,3),"no-input: P1 walks after auto-defer");
 }
 // --- 3. Quest 12 (the Alleyway Chairman) is a walking event: after a
 // retreat it never takes the frame, P1 walks at once, and the Market
 // line says where the regulars' crate is. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  // Quest 12's branch clock is 3: pre-seed visits so it is pending on
  // the first Market visit (as the probe did).
  s.world.visits[0]=10; s.storyQuests.lastMarketVisit=10;
  require(s.quests.discover(12),"quest 12 discovered");
  require(s.quests.activate(12),"quest 12 activated");
  require(retreats(s,3),"quest 12: retreat reaches the Market");
  s.step(idle(),3);
  require(!s.marketStoryModalOpen(),"quest 12: the Chairman never takes the frame on arrival");
  require(s.marketSignalLine().find("crate")!=std::string::npos,"quest 12: the Market line points at the regulars' crate");
  require(walksRight(s,3),"quest 12: P1 walks straight after the retreat");
  require(s.quests.choices[12]==0 && s.quests.stages[12]==2,"quest 12: nothing is chosen by arriving");
 }
 // --- 4. Generic branch (quest 13) auto-defers with no input; re-opens next visit. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  require(retreats(s,3),"quest 13b: retreat reaches the Market");
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"quest 13b: the branch owns the frame after arrival");
  for(int t=0;t<1500;t++) s.step(idle(),3);
  require(!s.marketStoryModalOpen(),"quest 13b: branch auto-defers with no input");
  require(s.quests.choices[13]==0 && s.quests.stages[13]==2,"quest 13b: the quest stays pending after auto-defer");
  require(walksRight(s,3),"quest 13b: P1 walks after auto-defer");
  // Quest 12 comes up on visit 2 and is first in story order; settle it
  // as a player would so the generic branch is what this checks.
  settleChairman(s);
  s.world.visits[0]++; // a new Market visit
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"quest 13b: the branch re-opens on the next visit");
 }
 // --- 5. Trapped-save repair: REAL round-trip (save -> fresh Session -> load). ---
 // Trap a session, serialize RTQUEST + RTWORLD, restore into a FRESH
 // session the way the game does (loadQuests is the restoreQuests JNI
 // call; restoreWorldState the restore JNI call), then step out. The
 // earlier version of this block hand-built the state; this one proves
 // the real save/repair path.
 {
  std::string qtxt, wtxt;
  {
   HEAP_SESSION(s); exploreIn(s,AreaId::Market,3);
   s.world.visits[0]=40; s.storyQuests.lastMarketVisit=40;
   require(s.quests.discover(13),"repair: quest 13 discovered");
   require(s.quests.activate(13),"repair: quest 13 activated");
   // Quest 12 is first in story order and is a walking event now; a save
   // at visit 40 has long since settled it, so the reopen below is quest 13's.
   settleChairman(s);
   s.step(idle(),3);
   require(s.marketStoryModalOpen(),"repair: trapped state has the branch open");
   qtxt=saveQuests(s.quests); wtxt=saveWorld(s.world);
  }
  {
   HEAP_SESSION(t); exploreIn(t,AreaId::Market,3); // fresh session, live defaults
   require(loadQuests(qtxt,t.quests),"repair: loadQuests accepts the trapped RTQUEST");
   require(t.restoreWorldState(wtxt),"repair: restoreWorldState accepts the trapped RTWORLD");
   t.storyQuests.lastMarketVisit=t.world.visits[0];
   require(t.quests.stages[13]==2 && t.quests.choices[13]==0,"repair: restored quest 13 still pending at branch");
   require(t.world.visits[0]==40 && t.world.area==AreaId::Market,"repair: restored visits/area");
   require(t.storyQuests.marketDeferredQuest==-1,"repair: no defer state survives the round-trip (transient)");
   t.step(idle(),3);
   require(t.marketStoryModalOpen(),"repair: the branch is open on the first tick after load");
   const int d=deferTick(t,3,2000,nullptr);
   require(d>0 && d<=1300,"repair: the branch auto-defers after load");
   require(t.quests.choices[13]==0 && t.quests.stages[13]==2,"repair: the quest stays pending; no progress is lost");
   require(walksRight(t,3),"repair: the trapped save walks again after auto-defer");
   t.world.visits[0]++; t.step(idle(),3);
   require(t.marketStoryModalOpen(),"repair: the branch re-opens on the next visit");
  }
 }
 // --- 6. Fortune unchanged: mandatory, needs spaced confirms, no auto-free. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  s.fortune=FortuneEncounter::mainStory(); s.fortune.page=0;
  s.progress.genoGreeted=true;
  s.world.visited|=(1u<<0)|(1u<<1)|(1u<<4);
  require(retreats(s,3),"fortune: retreat reaches the Market");
  for(int t=0;t<1500;t++) s.step(idle(),3);
  require(s.fortune.page==0 && s.fortuneBlocking(),"fortune: no input for 1500 ticks does not skip the mandatory encounter");
  require(s.ambientTextTicks<240,"fortune: the banner dwell counts down with the clock while the encounter waits (soak depth 2)");
  for(int k=0;k<3;k++) { // three spaced Confirms, 30 idle ticks apart
   for(int t=0;t<30;t++) s.step(idle(),3);
   pressX(s,3,0);
  }
  require(s.fortune.page==3 && !s.fortuneBlocking(),"fortune: three spaced Confirms complete the encounter");
 }
 // --- 7. Fix-round: quest-12 branch + nav waggle still defers (open cap). ---
 // A nav edge every 2 ticks resets the 1200-tick idle counter forever,
 // so without the absolute cap this branch would never defer. The cap
 // must fire at 3600 open ticks regardless of waggle.
 {
  // Quest 12 is a walking event now and the only visit-gated Market
  // quests (12, 21) never open a branch, so there is no generic branch
  // to starve. Waggling past the old cap never opens one or holds P1.
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  s.world.visits[0]=10; s.storyQuests.lastMarketVisit=10;
  require(s.quests.discover(12),"waggle12 discovered");
  require(s.quests.activate(12),"waggle12 activated");
  require(retreats(s,3),"waggle12: retreat reaches the Market");
  bool everOpen=false;
  for(int t=0;t<4000;t++) { s.step(waggleGen(t),3); everOpen=everOpen || s.marketStoryModalOpen(); }
  require(!everOpen,"waggle12: the Chairman never opens a branch on its own, waggle or not");
  require(s.quests.choices[12]==0 && s.quests.stages[12]==2,"waggle12: the quest stays pending");
  require(walksRight(s,3),"waggle12: P1 walks");
 }
 // --- 8. Fix-round: quest-13 late-night branch + nav waggle still defers. ---
 // Same starvation in the late-night path: any selection/stage change
 // resets the idle counter, so waggle must still hit the open cap.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  require(retreats(s,3),"waggle13: retreat reaches the Market");
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"waggle13: branch owns the frame after arrival");
  for(int t=0;t<3000;t++) s.step(waggleGen(t),3);
  require(s.marketStoryModalOpen(),"waggle13: nav waggle holds the branch open past the idle limit (cap not yet fired)");
  const int d=deferTick(s,3,1000,waggleGen);
  require(d>0 && d<=1000,"waggle13: branch defers under continued waggle (absolute open cap)");
  require(s.quests.choices[13]==0 && s.quests.stages[13]==2,"waggle13: the quest stays pending after cap defer");
  require(walksRight(s,3),"waggle13: P1 walks after cap defer");
  settleChairman(s);
  s.world.visits[0]++; s.step(idle(),3);
  require(s.marketStoryModalOpen(),"waggle13: the branch re-opens on the next visit");
 }
 // --- 9. Fix-round: non-host-slot waggle still defers (cap), never resolves. ---
 // Quest 13 is the one Market quest that still opens a branch (12 and 21
 // are walking events). Direct storyStep with hostSlot=0: slot 1 waggles every 2 ticks and
 // Confirms every 30 ticks. Slot-1 nav resets the idle counter and
 // slot-1 Confirm must never resolve the choice; the cap must fire.
 {
  StoryQuestRuntime rt; QuestLog log; CampaignProgress prog;
  require(log.discover(13),"hostwaggle discovered");
  require(log.activate(13),"hostwaggle activated");
  const int clock=1; // quest 13 is always at its branch; quest 12 (a walking event, branch clock 3) is not yet
  require(storyPendingQuest(log,clock,StoryTrigger::Market)==13,"hostwaggle: pending quest is 13");
  int open=0; bool deferred=false;
  for(int t=0;t<4000;t++) {
   auto in=idle();
   const int ph=t%4; in[1].z=(ph==0)?1.0f:(ph==2)?-1.0f:0.0f;
   if(t%30==15) in[1].interact=true;
   if(!storyStep(rt,in,3,log,prog,clock,StoryTrigger::Market,true,480,0)) { deferred=true; break; }
   open=t+1;
  }
  require(open>=3000,"hostwaggle: non-host waggle holds the branch open past the idle limit");
  require(deferred,"hostwaggle: the branch defers under non-host waggle (absolute open cap)");
  require(log.choices[13]==0,"hostwaggle: non-host Confirm never resolves the choice");
 }
 // --- 10. Fix-round: Counter trigger never defers (cap is Market-only). ---
 // Quest 6's debate branch under the Counter trigger must stay open
 // indefinitely: the idle limit and the open cap both live in the
 // Market path only.
 {
  StoryQuestRuntime rt; QuestLog log; CampaignProgress prog;
  require(log.discover(6),"counter discovered");
  require(log.activate(6),"counter activated");
  const int clock=10; // >= storyBranchClock(6)
  require(storyPendingQuest(log,clock,StoryTrigger::Counter)==6,"counter: pending quest is 6");
  int held=0;
  for(int t=0;t<1500;t++) { if(storyStep(rt,idle(),3,log,prog,clock,StoryTrigger::Counter,true,480,-1)) held++; }
  require(held==1500,"counter: branch never defers under 1500 idle ticks");
  require(log.choices[6]==0 && log.stages[6]==2,"counter: the quest stays pending");
 }
 // --- 11. Miss Ramen ordering is a choice modal (0.1.53 hardware finding). ---
 // The order menu reads nav from Input::z like the story choices, but
 // choiceModalActive() did not include missInterior.ordering, so Java
 // never folded the D-pad hat into z while ordering: the stick moved
 // the cursor, the D-pad did not. Pin the gate and the folded-hat
 // values (MenuControls.vertical maps hat to exactly +-1, pinned in
 // MenuControlsChecks) driving the cursor through Session::step.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1);
  require(!s.choiceModalActive(),"miss: no choice modal before ordering");
  require(s.missInterior.beginOrder(0),"miss: ordering opens");
  require(s.choiceModalActive(),"miss: the open order menu is a choice modal: Java routes the D-pad hat to its cursor (0.1.53 finding)");
  s.step(idle(),1); // clear the require-release nav hold
  auto hatDown=idle(); hatDown[0].z=1.0f; // folded D-pad down
  s.step(hatDown,1);
  require(s.missInterior.orderCursor==1,"miss: D-pad down moves the order cursor");
  s.step(idle(),1);
  auto hatUp=idle(); hatUp[0].z=-1.0f; // folded D-pad up
  s.step(hatUp,1);
  require(s.missInterior.orderCursor==0,"miss: D-pad up moves the order cursor back");
  s.step(idle(),1);
  s.step(hatUp,1);
  require(s.missInterior.orderCursor==MissRamenInterior::missLeaveAction(),"miss: D-pad up wraps to Leave");
  s.missInterior.closeOrder();
  require(!s.choiceModalActive(),"miss: closing the menu hands the vertical axis back to walking");
 }
 std::cout<<"canal_retreat checks="<<checks<<" OK\n";
 return 0;
}
