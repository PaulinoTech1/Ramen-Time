// Batch E (R3): first-missions handoff chain, guidance-only, Arc B.
// The opening arc, step by step, written before build (reframe plan
// section 5, Batch E precondition). Teach order per the first-hours
// skill: move, interact, fight, bowls and cooking, quests, map and
// journal. One new thing per mission; every step names its "what
// next" and "where do I go" from the game alone.
//
// Step 1, arrival. Three pages, 90-tick read gates, naming Kuru Kuru
// and the fourteen-seal campaign on page 3. Teaches: reading plus
// Confirm to continue (one new thing). What next: the page footer.
// Where: page 3 says to go inside and find the counter. Guidance:
// the None arrival line. Verdict: PASS (host logic; feel is device
// owed to Boss).
// Step 2, tutorial offer. Arrival page 0 only, fresh Dodge edge
// accepts the 12-lesson moves tutorial; Confirm past page 0 loses
// the offer for the session (one-shot, documented Batch E decision;
// the re-offer question stays open for Boss). Teaches: the moves,
// one per lesson, in a practice arena with the real QTE. What next:
// the offer line names Dodge and Confirm. Where: the practice
// arena. Verdict: content PASS, offer durability BLOCKED (known
// B15; Batch E documents one-shot and builds no re-offer).
// Step 3, walk. Outside the Market, through the lit center doorway,
// inside to the north ramen counter. Teaches: move and enter (one
// new thing). What next: the doorway and counter lines plus the
// None walk lines. Where: the north ramen counter. Verdict: PASS.
// Step 4, order. Nine scripted lines forcing four ajitama, with two
// choices. Teaches: ordering dialogue (one new thing). What next:
// the script plus the order status plus the None order line. Where:
// already at the counter. Verdict: PASS.
// Step 5, Golden fight. Three phases, the Fourth Egg prompt, the
// Phoenix prompts, the black-hole mash. Teaches: fight verbs under
// fire unless the tutorial was taken (M3 teaching gap STANDS;
// Batch E corrects only the false QTE lesson, R6.6.3). What next:
// the fight HUD plus the None fight line. Where: the Market arena.
// Verdict: teaching BLOCKED (M3/B1 stand; no tuning change here),
// guidance PASS.
// Step 6, fortune encounter. Three pages blocking further progress
// until acknowledged. Fires only once established (lesson greeted
// plus three districts plus exploring in the Market, or a page
// already shown). Defeat path: after the errand. Pure victory path:
// the establishment predicate is never satisfied without a defeat
// on current code, so reachability there is FLAGGED, not fixed
// (fortune-gate changes are excluded from Batch E). What next: the
// continue footer. Where: the Market. Verdict: PASS on the defeat
// path, FLAGGED on the pure victory path.
// Step 7, first counter visit. Counter unlocks only after the fight
// ends. Teaches ordering, eating, hunger, tickets, cooking, the
// festival, and talking to Mabel, all in one menu: a one-new-thing
// VIOLATION that stands (structure scope is excluded). What next:
// the counter menu plus the victory handoff (victory path) or the
// Recovery line (defeat path) plus the counter quest handoff lines.
// Where: the Market counter. Verdict: PASS with the violation
// flagged.
// Step 8, first story beat at the counter. Solo Bowl observations
// on the visit clock and The Right Ramen scene 0 (observe plus
// acknowledge). Teaches: quests advance by returning (one new
// thing). What next: the counter quest handoff lines, derived from
// the R1 record stage. Where: the Kuru Kuru counter, the resolved
// target. Verdict: PASS (the double-Collect first-press quirk B9
// stands as a separate batch).
// Step 9, first exploration step. Leave the Market through a gate
// to an adjacent area. Teaches: gates and travel (one new thing).
// What next: the NextSeal line, the victory handoff, and the gate
// prompts. Where: the first hop named by the route. Verdict: PASS.
// Step 10, first map and journal use. Map key plus pause journal.
// Teaches: two read surfaces over one derivation (map default
// destination, journal stage text). What next: the map destination
// and the journal entries. Where: the map plots the objective area.
// Verdict: M8a PASS, M8b BLOCKED (no journal-to-map bridge; Batch C
// not landed, excluded from Batch E).
// Branches after step 5. Defeat: the lesson plus the Recovery line
// name Miss Ramen and the west then south route, the five plus five
// tour, and the counter retry; text and trigger byte-identical,
// PASS. Victory: the domain show, then the results screen plus the
// victory handoff naming the counter and then the first seal venue
// in NextSeal terms; the seal trigger prompt fires only inside its
// radius and venting stays untaught (M5 BLOCKED stands).
//
// Fresh-save playthrough plan (first-hours skill): the beta harness
// modes (opening, opening-tutorial, defeat, victory, retry,
// guidance) rebuilt against this tree drive the arc end to end
// through Session::step; this suite pins the derivations,
// boundaries, and adversarial cases the harness cannot see
// (Continue restores, disconnects, fortune ordering, the page-0
// boundary, torn driver/log pairs). Host verification proves the
// logic path exists; feel claims need device evidence or Boss's own
// playtest, and this suite makes none.
//
// Scope: guidance-only. No save-format change, no JNI change, no
// tuning change, no new subsystem, no canon edit, no structure
// scope (S-a/S-b/S-c), no index 7 naming, no fortune-gate change,
// no defeat-lesson change, no map progress memory, no bridge
// reference. The tutorial re-offer rule is DOCUMENTED one-shot;
// the re-offer question stays open in the Batch E report.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/cinematic.h"
#include "gameplay/pause_menu.h"
#include "gameplay/quest_markers.h"
#include "gameplay/quest_records.h"
#include "gameplay/quest_views.h"
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks=0;
static void require(bool ok,const std::string& what) { if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } checks++; }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
static bool has(const std::string& s,const std::string& sub) { return s.find(sub)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& sub) { return s.find(sub)==std::string::npos; }
static bool hasEmDash(const std::string& s) { return s.find("\xE2\x80\x94")!=std::string::npos; }
static std::vector<std::string> linesOf(const std::string& text) {
 std::vector<std::string> out; std::size_t at=0;
 while(at<text.size()) { const auto nl=text.find('\n',at); if(nl==std::string::npos) { out.push_back(text.substr(at)); break; } out.push_back(text.substr(at,nl-at)); at=nl+1; }
 return out;
}
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantVictory(Session& s) { s.progress.openingVictory=true; s.progress.victories=1; }
// One Confirm edge (press tick plus release tick) through Session::step.
static void pressConfirm(Session& s,unsigned presence=1) {
 auto in=idle(); in[0].interact=true; s.step(in,presence); s.step(idle(),presence);
}
// Turn one arrival page: release, queue a Confirm, wait out the read gate.
// newGame requires release, so a press on the very first tick is swallowed.
static void turnArrivalPage(Session& s) {
 s.step(idle(),1);
 auto in=idle(); in[0].interact=true; s.step(in,1);
 for(int i=0;i<95;i++) s.step(idle(),1);
}
// Drive a fresh opening to the fight through Session::step: arrival,
// walk, order, entrance. The stage assertions are the drive's own.
static void driveOpeningToFight(Session& s) {
 turnArrivalPage(s); turnArrivalPage(s); turnArrivalPage(s);
 auto east=idle(); east[0].x=1.0f;
 for(int i=0;i<40;i++) s.step(east,1);
 auto walk=idle(); walk[0].z=-1.0f;
 int ticks=0; for(;ticks<400 && s.opening.stage==OpeningStage::OutsideMarket;ticks++) s.step(walk,1);
 require(s.opening.stage==OpeningStage::InsideMarket,"drive: reaches the interior");
 auto north=idle(); north[0].z=-1.0f;
 ticks=0; for(;ticks<300 && !s.opening.nearCounter(0);ticks++) s.step(north,1);
 require(s.opening.nearCounter(0),"drive: reaches the counter");
 pressConfirm(s);
 for(int line=0;line<kOpeningLineCount;line++) { for(int i=0;i<25;i++) s.step(idle(),1); pressConfirm(s); }
 require(s.opening.stage==OpeningStage::Entrance,"drive: reaches the entrance");
 ticks=0; for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(idle(),1);
 require(s.opening.fightReady(),"drive: reaches the fight");
}
int main() {
 // --- None phase: one line per opening step, all three surfaces agree. ---
 {
  HEAP_SESSION(s); s.opening=MarketOpening::newGame();
  require(s.objectiveState().phase==Session::ObjectivePhase::None,"none: fresh game phase is None");
  require(s.explorationGoal()=="Next: Press Confirm (X) to finish the arrival story, then go inside and find the counter.","none: arrival line names the step");
  require(s.objectiveArea()==AreaId::Market,"none: objective area is the Market");
  require(s.mapDestinationEffective()==AreaId::Market,"none: map plots the Market by default");
  s.map.destination=AreaId::Canal;
  require(s.mapDestinationEffective()==AreaId::Canal,"none: a manual destination still wins over the default");
  s.map.destination=AreaId::Count;
  // Pages 1 and 2 keep the arrival line: the step has not changed.
  // H-FH-1: the tutorial offer is re-offered on pages 1 and 2 while
  // undecided; it ends only when answered or the fight starts.
  turnArrivalPage(s);
  require(s.opening.arrivalPage==1,"none: first page turn lands on page 1");
  require(s.explorationGoal()=="Next: Press Confirm (X) to finish the arrival story, then go inside and find the counter.","none: arrival line holds on page 1");
  require(s.tutorialOfferDue(),"H-FH-1: the tutorial offer is re-offered on page 1");
  turnArrivalPage(s);
  require(s.opening.arrivalPage==2,"none: second page turn lands on page 2");
  require(s.explorationGoal()=="Next: Press Confirm (X) to finish the arrival story, then go inside and find the counter.","none: arrival line holds on page 2");
  require(s.tutorialOfferDue(),"H-FH-1: the tutorial offer is re-offered on page 2");
  turnArrivalPage(s);
  require(s.opening.arrivalPage==kArrivalPages && !s.opening.arrivalActive(),"none: third page turn ends the arrival");
  require(s.explorationGoal()=="Next: Walk through the lit center doorway into the Market.","none: outside line names the doorway");
  // Drive the walk: center on the doorway first (a diagonal would
  // beach the walker on the wall outside), then north through it.
  auto east=idle(); east[0].x=1.0f;
  for(int i=0;i<40;i++) s.step(east,1);
  auto walk=idle(); walk[0].z=-1.0f;
  int ticks=0; for(;ticks<400 && s.opening.stage==OpeningStage::OutsideMarket;ticks++) s.step(walk,1);
  require(s.opening.stage==OpeningStage::InsideMarket,"none: the driven walk reaches the Market interior");
  require(s.explorationGoal()=="Next: Walk to the ramen counter at the far end and press Confirm (X) to order.","none: inside line names the counter");
  auto north=idle(); north[0].z=-1.0f;
  ticks=0; for(;ticks<300 && !s.opening.nearCounter(0);ticks++) s.step(north,1);
  require(s.opening.nearCounter(0),"none: the driven walk reaches the counter");
  pressConfirm(s);
  require(s.opening.stage==OpeningStage::Dialogue,"none: Confirm at the counter opens the order");
  require(s.explorationGoal()=="Next: Order at the counter. Press Confirm (X) to continue.","none: order line names the order");
  // Drive the order: nine lines, one Confirm edge each with the min-tick gap.
  for(int line=0;line<kOpeningLineCount;line++) {
   for(int i=0;i<25;i++) s.step(idle(),1);
   pressConfirm(s);
  }
  require(s.opening.stage==OpeningStage::Entrance,"none: the driven order reaches the entrance");
  require(s.explorationGoal()=="Next: Square picks up eggs, R1 throws, Circle dodges, hold R2 to charge, L1 guards. Then fight.","none: entrance line names the prompt and the fight");
  ticks=0; for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(idle(),1);
  require(s.opening.fightReady(),"none: the driven entrance reaches the fight");
  require(s.explorationGoal()=="Next: Fight.","none: fight line names the fight");
  require(s.objectiveState().phase==Session::ObjectivePhase::None,"none: phase stays None through the whole opening");
 }
 // --- None phase: constructed stages, including the default session shape. ---
 {
  HEAP_SESSION(d); // Default session: Dialogue stage, line 0 (the M0 freeze shape).
  require(d.explorationGoal()=="Next: Order at the counter. Press Confirm (X) to continue.","none: default session reads as mid-order");
  HEAP_SESSION(e); e.opening.stage=OpeningStage::Entrance; e.opening.entranceTicks=100;
  require(e.explorationGoal()=="Next: Square picks up eggs, R1 throws, Circle dodges, hold R2 to charge, L1 guards. Then fight.","none: mid-entrance reads the entrance line");
  HEAP_SESSION(f); f.opening=MarketOpening::afterOrder();
  require(f.explorationGoal()=="Next: Fight.","none: legacy fight checkpoint reads the fight line");
 }
 // --- None phase: no boss name, no undiscovered place, no em dash, no Geno mention. ---
 {
  const char* lines[]={"Next: Press Confirm (X) to finish the arrival story, then go inside and find the counter.","Next: Walk through the lit center doorway into the Market.","Next: Walk to the ramen counter at the far end and press Confirm (X) to order.","Next: Order at the counter. Press Confirm (X) to continue.","Next: Square picks up eggs, R1 throws, Circle dodges, hold R2 to charge, L1 guards. Then fight.","Next: Fight."};
  for(const char* line:lines) {
   for(int b=0;b<static_cast<int>(BossId::Count);b++) require(lacks(line,bossShortName(static_cast<BossId>(b))),"none: no boss name in the opening lines");
   require(lacks(line,"???"),"none: no suppressed place marker in the opening lines");
   require(!hasEmDash(line),"none: no em dash in the opening lines");
   require(lacks(line,"Geno"),"none: no chef mention in the opening lines");
  }
  HEAP_SESSION(s); s.opening=MarketOpening::newGame();
  for(int b=0;b<static_cast<int>(BossId::Count);b++) require(lacks(s.explorationGoal(),bossShortName(static_cast<BossId>(b))),"none: live arrival line names no boss");
 }
 // --- None phase: the guide head carries the line while exploring (constructed). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); // None phase, Fight stage, exploring: synthetic, labels the guide agreement.
  require(s.objectiveState().phase==Session::ObjectivePhase::None,"guide: constructed exploring state is None phase");
  const auto guide=s.explorationGuideText(1);
  require(linesOf(guide)[0]=="Next: Fight.","guide: the opening line heads the guide");
  require(s.objectiveArea()==AreaId::Market && s.mapDestinationEffective()==AreaId::Market,"guide: map default agrees with the line");
 }
 // --- None phase: Continue mid-arc restores the identical line from durable state alone. ---
 {
  HEAP_SESSION(s); s.opening=MarketOpening::newGame(); turnArrivalPage(s); turnArrivalPage(s);
  const auto goal=s.explorationGoal(); const auto area=s.objectiveArea();
  const auto openRec=saveOpeningState(s.opening); const auto progRec=saveProgress(s.progress); const auto worldRec=saveWorld(s.world);
  HEAP_SESSION(r);
  require(loadOpeningState(openRec,r.opening),"continue: opening record restores");
  require(loadProgress(progRec,r.progress),"continue: progress record restores");
  require(loadWorld(worldRec,r.world),"continue: world record restores");
  require(r.explorationGoal()==goal,"continue: restored session shows the identical opening line");
  require(r.objectiveArea()==area,"continue: restored session plots the identical area");
  // Mid-order restore: the Dialogue stage survives with its line.
  HEAP_SESSION(o); o.opening.stage=OpeningStage::Dialogue; o.opening.line=2; o.opening.selection=0; o.opening.ajitama=0;
  const auto oRec=saveOpeningState(o.opening);
  HEAP_SESSION(o2); require(loadOpeningState(oRec,o2.opening),"continue: mid-order opening restores");
  require(o2.explorationGoal()=="Next: Order at the counter. Left stick up/down to choose, press Confirm (X) to answer.","continue: mid-order restore keeps the order line");
 }
 // --- None phase: the line ignores transient and presence state. ---
 {
  HEAP_SESSION(a); a.opening=MarketOpening::newGame();
  HEAP_SESSION(b); b.opening=MarketOpening::newGame(); b.tutorial.active=true; b.tutorial.lesson=TutorialLesson::Qte;
  require(a.explorationGoal()==b.explorationGoal(),"transient: an active tutorial does not move the opening line");
  require(lacks(b.explorationGoal(),"practice"),"transient: the durable line never names the transient offer");
  HEAP_SESSION(c); c.opening=MarketOpening::newGame(); c.fortune=FortuneEncounter::mainStory(); c.fortune.page=2;
  require(c.explorationGoal()==a.explorationGoal(),"transient: fortune pages do not move the opening line");
  HEAP_SESSION(d); d.opening=MarketOpening::newGame();
  auto disc=idle(); disc[1].connected=false;
  for(int i=0;i<10;i++) d.step(disc,3);
  require(d.explorationGoal()==a.explorationGoal(),"disconnect: a dropped controller does not move the opening line");
 }
 // --- None phase: defeat and victory leave it behind (phase handoff). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1; s.progress.result=RunResult::Defeat;
  require(s.objectiveState().phase==Session::ObjectivePhase::Recovery,"handoff: a defeat leaves the None phase");
  require(has(s.explorationGoal(),"Miss Ramen"),"handoff: the Recovery line names the errand");
  HEAP_SESSION(v); exploreIn(v,AreaId::Market,1); grantVictory(v);
  require(v.objectiveState().phase==Session::ObjectivePhase::NextSeal,"handoff: a victory leaves the None phase");
  require(has(v.explorationGoal(),"Seals 0/14"),"handoff: the NextSeal line names the campaign");
 }
 // --- Victory handoff: counter first, then the first seal venue, in NextSeal terms. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantVictory(s);
  require(s.story.visits==0,"victory: the first-try winner has no counter visit yet");
  require(s.victoryHandoffText()=="First, visit the ramen counter. Then go to Canal District. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.\nWalk to the pressure house, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","victory: Market line names the counter then the first seal district (wayfinding re-pin: the east hop warns of the pocket)");
  require(has(s.explorationGoal(),"A seal holder waits in Canal District"),"victory: the objective above names the same district");
  const auto guideLines=linesOf(s.explorationGuideText(1));
  // Text depth 2 split the goal one sentence per line and text
  // depth 3 drops handoff sentences the goal head already states,
  // so the guide head is the goal sentences, then the kept handoff
  // sentences. victoryHandoffText itself is unchanged above.
  require(guideLines.size()>=2 && guideLines[0]=="Next: A seal holder waits in Canal District.","victory: the objective head stays the first guide line");
  require(has(s.explorationGuideText(1),"First, visit the ramen counter. Then go to Canal District."),"victory: the kept handoff sentences ride after the objective");
  require(s.explorationGuideText(1).find("Take the east gate.")==s.explorationGuideText(1).rfind("Take the east gate."),"victory: the gate direction is stated once in the guide");
  for(int b=0;b<static_cast<int>(BossId::Count);b++) require(lacks(s.victoryHandoffText(),bossShortName(static_cast<BossId>(b))),"victory: the handoff names no holder");
  require(!hasEmDash(s.victoryHandoffText()),"victory: no em dash in the handoff");
  require(lacks(s.victoryHandoffText(),"Geno"),"victory: no chef mention in the handoff");
 }
 // --- Victory handoff: discovered holders change the objective, never the handoff. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantVictory(s);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  require(has(s.explorationGoal(),"The Kettle Warden holds a seal"),"victory: the objective names a discovered holder");
  require(s.victoryHandoffText()=="First, visit the ramen counter. Then go to Canal District. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.\nWalk to the pressure house, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","victory: the handoff keeps place-only terms when the holder is known (wayfinding re-pin: the east hop warns of the pocket)");
 }
 // --- Victory handoff: after the first seal, the next seal's terms. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantVictory(s); defeatRecord(s,BossId::KettleWarden);
  require(s.victoryHandoffText()=="First, visit the ramen counter. Then go to Downtown Worcester, on Portland Street. Take the west gate. A boss waits just inside. Press Square to return to the Market if you need to leave.\nWalk to the ledger office, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","victory: second seal uses the district plus area phrase");
  require(has(s.explorationGoal(),"Downtown Worcester, on Portland Street"),"victory: the objective uses the same district plus area phrase");
 }
 // --- Victory handoff: standing in the seal area names the venue. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); grantVictory(s);
  require(s.victoryHandoffText()=="First, return to the Market and visit the ramen counter. Then walk to the pressure house, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","victory: in-area line names the venue");
  require(has(s.explorationGoal(),"at the pressure house"),"victory: the objective uses the same venue");
 }
 // --- Victory handoff: the thirteenth seal, in its area and from the
 // Market. The open-world gates (4607abd) moved the Broth Broker's
 // trading floor from the Market to Shrewsbury Street, so no seal
 // holder lives in the Market any more: the in-area form always
 // carries the return prefix, and from the Market the handoff names
 // the district and the first gate. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ShrewsburyStreet,1); grantVictory(s);
  for(int b=0;b<12;b++) defeatRecord(s,static_cast<BossId>(b));
  require(s.story.visits==0,"victory: the twelve-seal winner has no counter visit yet");
  require(s.objectiveState().phase==Session::ObjectivePhase::NextSeal,"victory: twelve seals stay in the NextSeal phase");
  require(s.objectiveState().seal==BossId::BrothBroker,"victory: the thirteenth seal is the Broth Broker");
  require(s.objectiveState().area==AreaId::ShrewsburyStreet,"victory: the thirteenth seal area is Shrewsbury Street");
  require(s.victoryHandoffText()=="First, return to the Market and visit the ramen counter. Then walk to the trading floor, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","victory: in-area line names the venue after the return prefix");
  require(lacks(s.victoryHandoffText(),"Then go to "),"victory: the district-only form never appears when the seal area is the current area");
  require(has(s.explorationGoal(),"at the trading floor"),"victory: the objective uses the same venue");
  const auto o=s.objectiveState();
  const QuestTargetContext ctx{&s.world,&s.bossProgress,AreaId::Count,true};
  const ResolvedTarget seal=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(o.seal),0,nullptr},ctx);
  require(seal.hasVenue && has(s.victoryHandoffText(),seal.venue),"victory: the in-area handoff carries the resolver venue verbatim");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantVictory(s);
  for(int b=0;b<12;b++) defeatRecord(s,static_cast<BossId>(b));
  require(s.victoryHandoffText()=="First, visit the ramen counter. Then go to Shrewsbury Street. Take the south gate via Shrewsbury Street.\nWalk to the trading floor, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","victory: from the Market the thirteenth seal names the district and the south gate");
  require(lacks(s.victoryHandoffText(),"return to the Market"),"victory: the Market line names no return");
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") require(bossMapArea(def.id)!=AreaId::Market,"victory: no seal holder lives in the Market");
 }
 // --- Victory handoff: away from the Market and the seal area, no direction is invented. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); grantVictory(s);
  require(s.victoryHandoffText()=="First, return to the Market and visit the ramen counter. Then go to Canal District.\nWalk to the pressure house, step inside its ramen shop, and press Confirm (X) to step inside, walk to the counter, and order.","victory: remote line names the return and the district, no stale direction");
 }
 // --- Victory handoff: the same resolver terms, checked structurally. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantVictory(s);
  const auto o=s.objectiveState();
  const QuestTargetContext ctx{&s.world,&s.bossProgress,AreaId::Count,true};
  const ResolvedTarget seal=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(o.seal),0,nullptr},ctx);
  require(seal.resolved && !seal.district.empty(),"victory: the seal target resolves");
  require(has(s.victoryHandoffText(),seal.district),"victory: the handoff carries the resolver district verbatim");
  HEAP_SESSION(c); exploreIn(c,AreaId::Canal,1); grantVictory(c);
  const QuestTargetContext cctx{&c.world,&c.bossProgress,AreaId::Count,true};
  const ResolvedTarget cseal=resolveQuestTarget(QuestTarget{TargetKind::BossGate,0,static_cast<int>(c.objectiveState().seal),0,nullptr},cctx);
  require(cseal.hasVenue && has(c.victoryHandoffText(),cseal.venue),"victory: the in-area handoff carries the resolver venue verbatim");
 }
 // --- Victory handoff: only in NextSeal before the first counter visit. ---
 {
  HEAP_SESSION(n); exploreIn(n,AreaId::Market,1);
  require(n.victoryHandoffText().empty(),"victory: no handoff before any victory");
  HEAP_SESSION(r); exploreIn(r,AreaId::Market,1); r.progress.defeats=1; r.progress.result=RunResult::Defeat;
  require(r.victoryHandoffText().empty(),"victory: no handoff on the defeat path");
  HEAP_SESSION(v); exploreIn(v,AreaId::Market,1); grantVictory(v); v.story.visits=1;
  require(v.victoryHandoffText().empty(),"victory: no handoff once the counter is known");
  HEAP_SESSION(g); exploreIn(g,AreaId::Market,1); grantVictory(g);
  for(int b=0;b<14;b++) defeatRecord(g,static_cast<BossId>(b));
  require(g.objectiveState().phase==Session::ObjectivePhase::GoldenRematch,"victory: fourteen seals reach the rematch phase");
  require(g.victoryHandoffText().empty(),"victory: no handoff past the seal campaign");
  // The gate, driven through the real counter API: one visit ends the handoff.
  HEAP_SESSION(d); d.opening.stage=OpeningStage::Fight; d.progress.result=RunResult::Victory; grantVictory(d);
  require(!d.victoryHandoffText().empty(),"victory: handoff shows before the driven counter visit");
  require(d.openCounter(),"victory: the counter opens after the fight");
  require(d.story.visits==1,"victory: the driven visit counts");
  require(d.victoryHandoffText().empty(),"victory: the driven visit ends the handoff");
 }
 // --- Victory handoff: Continue restores it; disconnects never move it; progressText stays pure. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); grantVictory(s);
  const auto handoff=s.victoryHandoffText();
  const auto progRec=saveProgress(s.progress); const auto storyRec=saveNarrative(s.story); const auto bossRec=saveBossProgress(s.bossProgress); const auto worldRec=saveWorld(s.world);
  HEAP_SESSION(r);
  require(loadProgress(progRec,r.progress) && loadNarrative(storyRec,r.story) && loadBossProgress(bossRec,r.bossProgress) && loadWorld(worldRec,r.world),"victory: Continue records restore");
  require(r.victoryHandoffText()==handoff,"victory: Continue restores the identical handoff");
  const auto guide1=s.explorationGuideText(1); const auto guide15=s.explorationGuideText(15);
  require(has(guide1,"First, visit the ramen counter. Then go to Canal District.") && has(guide15,"First, visit the ramen counter. Then go to Canal District."),"victory: the kept handoff sentences show at every presence (text depth 3 dedupe)");
  require(lacks(progressText(s.progress,s.meal,1),"First, visit"),"victory: progressText itself carries no handoff (the JNI appends it)");
  // Voice: the victory result speaks the handoff; defeat never does.
  HEAP_SESSION(f); f.opening.stage=OpeningStage::Fight; grantVictory(f); f.progress.result=RunResult::Victory; f.arena.targetHealth=0;
  require(has(voiceFightText(f,1),handoff),"victory: the fight speakable carries the handoff on victory");
  HEAP_SESSION(fd); fd.opening.stage=OpeningStage::Fight; grantVictory(fd); fd.progress.result=RunResult::Defeat; fd.arena.targetHealth=300;
  require(lacks(voiceFightText(fd,1),"First, visit"),"victory: the fight speakable carries no handoff on defeat");
 }
 // --- Counter handoff: driven visits, mirrors, and the advancing lines. ---
 {
  HEAP_SESSION(s); s.opening.stage=OpeningStage::Fight; s.progress.result=RunResult::Victory; grantVictory(s);
  require(s.counterQuestHandoffText().empty(),"counter: no lines before the first visit");
  require(s.openCounter(),"counter: first visit opens");
  require(s.story.visits==1 && s.quests.stages[0]==1 && s.quests.stages[1]==1,"counter: visit 1 discovers both arc quests");
  require(s.counterQuestHandoffText().empty(),"counter: discovered-only quests name no next step");
  // Acknowledge scene 0 through the real Narrative machine: release,
  // Collect to talk, wait out the min ticks, Confirm to acknowledge.
  s.story.step(idle(),1);
  auto collect=idle(); collect[0].collect=true; s.story.step(collect,1);
  require(s.story.active,"counter: Collect opens the first scene");
  for(int i=0;i<25;i++) s.story.step(idle(),1);
  auto confirm=idle(); confirm[0].interact=true; s.story.step(confirm,1);
  require(s.story.stage==1,"counter: the acknowledge advances the narrative");
  s.syncHandBuiltQuestMirrors();
  require(s.quests.stages[1]==2,"counter: the mirror activates The Right Ramen");
  require(s.counterQuestHandoffText()=="The Right Ramen: Kuru Kuru counter is where the customer compares portions. Keep coming back and watch the cat find its place.","counter: visit 1 names the Right Ramen next step");
  s.meal.counterOpen=false;
  require(s.openCounter(),"counter: second visit opens");
  require(s.story.visits==2 && s.hospital.observations==2,"counter: visit 2 advances both clocks");
  require(has(s.counterQuestHandoffText(),"The Right Ramen:"),"counter: visit 2 keeps the Right Ramen line");
  require(lacks(s.counterQuestHandoffText(),"Solo Bowl:"),"counter: visit 2 has no Solo Bowl line yet");
  s.meal.counterOpen=false;
  require(s.openCounter(),"counter: third visit opens");
  require(s.hospital.stage==HospitalStage::Routine && s.quests.stages[0]==2,"counter: visit 3 activates Solo Bowl");
  require(s.counterQuestHandoffText()=="Solo Bowl: Kuru Kuru counter is where the two-bowl order repeats. Keep coming back and watch what changes.\nThe Right Ramen: Kuru Kuru counter is where the customer compares portions. Keep coming back and watch the cat find its place.","counter: visit 3 names both next steps in registry order");
  s.meal.counterOpen=false;
  require(s.openCounter(),"counter: fourth visit opens");
  require(s.hospital.stage==HospitalStage::Changed && s.quests.stages[0]==3,"counter: visit 4 completes Solo Bowl");
  require(lacks(s.counterQuestHandoffText(),"Solo Bowl:"),"counter: a completed quest names no next step");
  require(has(s.counterQuestHandoffText(),"The Right Ramen:"),"counter: visit 4 keeps the Right Ramen line");
 }
 // --- Counter handoff: derived from the record stage, never hand-written. ---
 {
  HEAP_SESSION(s); s.quests.stages[0]=2; s.hospital.stage=HospitalStage::Routine; s.hospital.observations=3;
  s.quests.stages[1]=2; s.story.stage=2; s.story.visits=3; s.story.events=3; s.story.flags=kAskedSpecials;
  const QuestDerivationInputs in{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
  for(int q=0;q<=1;q++) {
   const QuestStageView view=questStageView(q,in);
   const QuestTargetContext ctx{&s.world,&s.bossProgress,questTriggerArea(*view.record),false};
   const ResolvedTarget resolved=resolveQuestTarget(questViewTarget(*view.record,view),ctx);
   require(resolved.resolved && !resolved.gated,"counter: the arc target resolves ungated at the Market");
   const std::string expected=std::string(view.record->title)+": "+questObjectiveText(*view.record,view,resolved);
   require(has(s.counterQuestHandoffText(),expected),"counter: the line equals the record derivation verbatim");
   require(has(expected,resolved.name),"counter: the place rides the resolved target name");
  }
  require(!hasEmDash(s.counterQuestHandoffText()),"counter: no em dash in the handoff lines");
  require(lacks(s.counterQuestHandoffText(),"Geno"),"counter: no chef mention in the handoff lines");
  // Journal agreement: the same stage label and the same target name.
  const QuestJournalContext ctx{in,&s.bossProgress,nullptr,nullptr};
  const std::string journal=questJournalText(ctx);
  require(has(journal,"Routine"),"counter: the journal shows the same Solo Bowl stage label");
  require(has(journal,"Kuru Kuru counter"),"counter: the journal names the same counter target");
 }
 // --- Counter handoff: terminal drivers show no line; torn pairs stay safe. ---
 {
  HEAP_SESSION(done); done.quests.stages[1]=2; done.story.stage=kCustomerScenes; done.story.visits=6; done.story.events=63; done.story.flags=kAskedSpecials;
  require(done.story.complete(),"counter: the narrative is complete");
  require(done.counterQuestHandoffText().empty(),"counter: no line once no scene remains");
  HEAP_SESSION(epi); epi.quests.stages[0]=2; epi.hospital.stage=HospitalStage::Epilogue; epi.hospital.observations=3; epi.hospital.visitsSinceChange=2;
  require(epi.counterQuestHandoffText().empty(),"counter: TORN epilogue-plus-active shows no line");
  HEAP_SESSION(chg); chg.quests.stages[0]=2; chg.hospital.stage=HospitalStage::Changed; chg.hospital.observations=3;
  require(lacks(chg.counterQuestHandoffText(),"Solo Bowl:"),"counter: TORN changed-plus-active shows no Solo Bowl line");
  require(chg.counterQuestHandoffText().empty(),"counter: TORN changed-plus-active shows no line");
  HEAP_SESSION(und); und.quests.stages[0]=0; und.quests.stages[1]=0;
  require(und.counterQuestHandoffText().empty(),"counter: undiscovered quests show no line");
  HEAP_SESSION(comp); comp.quests.stages[0]=3; comp.quests.endings[0]=3; comp.hospital.stage=HospitalStage::Changed; comp.hospital.observations=3;
  require(comp.counterQuestHandoffText().empty(),"counter: completed Solo Bowl shows no line");
 }
 // --- Counter handoff: Continue restores it; voice speaks it; the view stays in bounds. ---
 {
  HEAP_SESSION(s); s.quests.stages[0]=2; s.hospital.stage=HospitalStage::Routine; s.hospital.observations=3;
  s.quests.stages[1]=2; s.story.stage=1; s.story.visits=2; s.story.events=1; s.story.flags=kAskedSpecials;
  const auto lines=s.counterQuestHandoffText();
  const auto storyRec=saveNarrative(s.story); const auto soloRec=saveHospital(s.hospital); const auto questRec=saveQuests(s.quests); const auto worldRec=saveWorld(s.world);
  HEAP_SESSION(r);
  require(loadNarrative(storyRec,r.story) && loadHospital(soloRec,r.hospital) && loadQuests(questRec,r.quests) && loadWorld(worldRec,r.world),"counter: Continue records restore");
  require(r.counterQuestHandoffText()==lines,"counter: Continue restores the identical lines");
  s.meal.counterOpen=true;
  require(has(voiceCounterText(s,15),lines),"counter: the counter speakable carries the lines");
  // Default-view bounds with both lines (the text-focus caps).
  std::size_t ml=0,mc=0,mll=0;
  const std::string view=restaurantText(s.meal,15,s.progress.openingVictory)+"\n"+narrativeText(s.story)+"\n"+catText(s.cat,s.story,15,s.catWeather())+"\n"+hospitalText(s.hospital)+storyText(s.quests,s.story.visits,StoryTrigger::Counter,s.weather.raining(),s.storyQuests.selection,&s.storyQuests.debate,&s.storyQuests.restaurant,&s.storyQuests.competition,&s.storyQuests.lateNight,s.clock.minuteOfDay)+"\n"+lines;
  const auto ls=linesOf(view); ml=ls.size(); mc=view.size(); for(const auto& l:ls) mll=std::max(mll,l.size());
  require(ml<=50,"counter: the default view with handoff lines stays within 50 lines");
  require(mc<=4600,"counter: the default view with handoff lines stays within 4600 chars");
  require(mll<=280,"counter: no default-view line exceeds 280 chars");
 }
 // --- Tutorial: the R6.6.3 correction states only code-verified consequences. ---
 {
  MovesTutorial q; q.lesson=TutorialLesson::Qte;
  const std::string lesson=tutorialText(q);
  require(lesson=="MOVES PRACTICE\nLesson 21 of 21: Quick prompts\nWatch for the big prompt and the big button picture above the practice target. Press the button it names before time runs out.\nThis one is practice: missing here costs nothing. In a real fight, a missed prompt costs health: the opening prompt costs 20, and a missed phase prompt can defeat a hurt player.","tutorial: the corrected QTE lesson states the verified consequences");
  require(lacks(lesson,"nothing happens"),"tutorial: the false rule is gone");
  require(!hasEmDash(lesson),"tutorial: no em dash in the corrected lesson");
  const auto ls=linesOf(lesson); std::size_t mll=0; for(const auto& l:ls) mll=std::max(mll,l.size());
  require(ls.size()<=6,"tutorial: the corrected lesson stays within 6 lines");
  require(lesson.size()<=400,"tutorial: the corrected lesson stays within 400 chars");
  require(mll<=230,"tutorial: no corrected-lesson line exceeds 230 chars");
  // The Done card already corrected the rule after the fact; it is unchanged.
  MovesTutorial missed; missed.lesson=TutorialLesson::Done; missed.qteRan=true; missed.qteSucceeded=false;
  require(has(tutorialText(missed),"a missed prompt means a hit"),"tutorial: the Done card keeps its correction");
  MovesTutorial clean; clean.lesson=TutorialLesson::Done; clean.qteRan=true; clean.qteSucceeded=true;
  require(has(tutorialText(clean),"Practice prompts: clean."),"tutorial: the Done card keeps its clean line");
  // The soy-case lesson is teach-batch territory (H-FH-2): reworded to
  // drop the counter reference and the cook promise; byte-identical here.
  MovesTutorial soy; soy.lesson=TutorialLesson::SoyCard;
  require(tutorialText(soy)=="MOVES PRACTICE\nLesson 19 of 21: Soy sauces\nSoy sauces change how you fight. They are not part of this first fight. After it, you will find the soy case: buy sauces with noodle tickets, or earn rarer ones from quests. Each sauce does one thing: read it before you equip it. Light makes you walk faster, Aged makes your eggs hit harder, and Antivenom keeps poison to one dose.\nNo soy case stands in this practice space. Press {Confirm} to continue.","tutorial: the reworded soy lesson states the exclusion and the buy-vs-earn split");
 }
 // --- Tutorial: the verifying behavior behind the corrected words. ---
 {
  // The Fourth Egg def is non-lethal; the phase defs are lethal-on-failure.
  const auto* fourth=cinematicDefById("fourth_egg");
  require(fourth!=nullptr && !fourth->lethalOnFailure,"qte: the Fourth Egg def is non-lethal");
  const auto* phoenix=cinematicDefById("phoenix_awakening");
  require(phoenix!=nullptr && phoenix->lethalOnFailure,"qte: the Phoenix def is lethal-on-failure");
  const auto* polt=cinematicDefById("poltriumph");
  require(polt!=nullptr && polt->lethalOnFailure,"qte: the Poltriumph def is lethal-on-failure");
  // Driven: an unanswered Fourth Egg costs exactly 20, floored above zero.
  HEAP_SESSION(s); s.opening.stage=OpeningStage::Entrance; s.opening.entranceTicks=0;
  int qt=0; for(;qt<1000 && !s.cinematic.finished;qt++) s.step(idle(),1);
  require(s.cinematic.failed(),"qte: an unanswered Fourth Egg fails");
  int ticks=0; for(;ticks<2000 && !s.opening.fightReady();ticks++) s.step(idle(),1);
  require(s.opening.fightReady(),"qte: the entrance reaches the fight after the failed prompt");
  require(s.arena.players[0].health==80,"qte: the failed Fourth Egg costs exactly 20");
  require(s.arena.players[0].health>0,"qte: the Fourth Egg failure is never lethal");
  // A fair Phoenix failure leaves the player exposed to the ring (the
  // mask is the dodge); a clean sequence dodges it. The ring damage
  // itself is pinned by phase_cinematic_tests (30 base, floored at 0).
  HEAP_SESSION(fail); fail.cinematicDef=phoenix; fail.cinematic.everFairFailed[0]=true;
  fail.applyPhaseCinematicOutcome(1);
  require(fail.arena.boss.ringDodgeMask==0u,"qte: a failed phase prompt earns no ring dodge");
  HEAP_SESSION(dodge); dodge.cinematicDef=phoenix;
  dodge.applyPhaseCinematicOutcome(1);
  require(dodge.arena.boss.ringDodgeMask==1u,"qte: a clean phase sequence dodges the ring");
  // Practice misses cost nothing: drive the tutorial QTE to failure
  // with idle inputs and watch health stay full.
  HEAP_SESSION(p); p.tutorial.begin(1,p.arena);
  p.tutorial.lesson=TutorialLesson::Qte; p.tutorial.enterLesson(p.arena,1);
  int qt2=0; for(;qt2<2000 && !p.tutorial.awaitingConfirm;qt2++) p.tutorial.step(idle(),1,p.arena);
  p.tutorial.step(idle(),1,p.arena);
  auto confirmTutorial=idle(); confirmTutorial[0].interact=true;
  p.tutorial.step(confirmTutorial,1,p.arena);
  require(p.tutorial.qteRan && !p.tutorial.qteSucceeded,"qte: idle practice misses every prompt");
  require(p.arena.players[0].health==100,"qte: practice misses cost nothing");
 }
 // --- Tutorial offer: re-offered on every arrival page while undecided
 // (H-FH-1); it ends when answered or the opening fight starts.
 // Continue re-arms (the decided flag is transient, never saved). ---
 {
  HEAP_SESSION(s); s.opening=MarketOpening::newGame();
  require(s.tutorialOfferDue(),"offer: due on arrival page 0");
  s.opening.arrivalPage=1;
  require(s.tutorialOfferDue(),"H-FH-1: the offer is re-offered on page 1");
  s.opening.arrivalPage=2;
  require(s.tutorialOfferDue(),"H-FH-1: the offer is re-offered on page 2");
  s.opening.arrivalPage=kArrivalPages;
  require(s.tutorialOfferDue(),"offer: still due while walking to the counter (opening depth 2)");
  s.opening.stage=OpeningStage::Dialogue;
  require(!s.tutorialOfferDue(),"offer: ends when the counter dialogue starts");
  // Decided (accepted or finished) ends the offer on page 0 itself.
  HEAP_SESSION(a); a.opening=MarketOpening::newGame();
  a.tutorial.begin(1,a.arena);
  require(!a.tutorialOfferDue(),"offer: not due while the tutorial runs");
  a.tutorial.finish(a.arena);
  require(!a.tutorialOfferDue(),"offer: not due after the tutorial finishes");
  // Driven: Confirm past page 0 re-offers within the session (H-FH-1).
  HEAP_SESSION(d); d.opening=MarketOpening::newGame();
  require(d.tutorialOfferDue(),"offer: driven session starts with the offer due");
  turnArrivalPage(d);
  require(d.tutorialOfferDue(),"H-FH-1: driven session keeps the offer past page 0");
  for(int i=0;i<500;i++) d.step(idle(),1);
  require(d.tutorialOfferDue(),"H-FH-1: the offer stays due within the session until answered or the fight starts");
  // Continue re-arms: the decided flag is transient, never saved.
  HEAP_SESSION(c); c.opening=MarketOpening::newGame();
  const auto openRec=saveOpeningState(c.opening);
  HEAP_SESSION(r); require(loadOpeningState(openRec,r.opening),"offer: page-0 opening restores");
  require(r.tutorialOfferDue(),"offer: Continue re-arms the offer at page 0 (transient decided flag)");
  // The offer watch ignores disconnected slots and needs a release first.
  MovesTutorial t;
  auto in=idle(); in[0].connected=false; in[0].dodge=true; in[1].dodge=false;
  require(!t.offerStep(in,3),"offer: a Dodge on a disconnected slot does not accept");
  auto rel=idle();
  require(!t.offerStep(rel,3),"offer: the release tick does not accept");
  auto go=idle(); go[1].dodge=true;
  require(t.offerStep(go,3),"offer: a fresh Dodge edge on a connected slot accepts");
 }
 // --- Fortune gate ordering: never during the opening; established only; guidance untouched. ---
 {
  HEAP_SESSION(n); n.opening=MarketOpening::newGame(); n.beginFortuneRestore();
  require(!n.fortuneBlocking(),"fortune: never blocks on arrival page 0");
  n.opening.arrivalPage=kArrivalPages;
  require(!n.fortuneBlocking(),"fortune: never blocks outside after the arrival");
  n.opening.stage=OpeningStage::InsideMarket;
  require(!n.fortuneBlocking(),"fortune: never blocks inside the Market");
  n.opening.stage=OpeningStage::Dialogue;
  require(!n.fortuneBlocking(),"fortune: never blocks during the order");
  n.opening.stage=OpeningStage::Entrance;
  require(!n.fortuneBlocking(),"fortune: never blocks during the entrance");
  n.opening=MarketOpening::afterOrder();
  require(!n.fortuneBlocking(),"fortune: never blocks during the fight");
  // Once a page has shown, the encounter follows the player: characterization.
  HEAP_SESSION(p); p.opening.stage=OpeningStage::Dialogue; p.beginFortuneRestore(); p.fortune.page=1;
  require(p.fortuneBlocking(),"fortune: a started encounter keeps blocking (characterization)");
  // Victory path without a defeat: the establishment predicate never holds.
  HEAP_SESSION(v); v.beginFortuneRestore(); grantVictory(v); v.world.enter(1); v.world.visited=7;
  require(!v.progress.genoGreeted,"fortune: the pure victory path never greets the lesson");
  require(!v.fortuneBlocking(),"fortune: FLAGGED, unestablished on the pure victory path (no fix here)");
  // Defeat path, established: the gate blocks, pages advance on Confirm, guidance is untouched.
  HEAP_SESSION(e); e.beginFortuneRestore(); e.opening.stage=OpeningStage::Fight;
  e.progress.defeats=1; e.progress.result=RunResult::Defeat; e.progress.genoGreeted=true;
  e.world.enter(1); e.world.visited=7;
  require(e.fortuneBlocking(),"fortune: established defeat-path state blocks");
  require(!e.openCounter(),"fortune: the counter refuses while the encounter blocks");
  const auto goalBefore=e.explorationGoal();
  for(int page=0;page<3;page++) {
   for(int i=0;i<25;i++) e.step(idle(),1);
   pressConfirm(e);
  }
  require(e.fortune.page==3 && e.fortune.complete(),"fortune: three Confirms acknowledge the encounter");
  require(!e.fortuneBlocking(),"fortune: the gate clears once acknowledged");
  require(e.explorationGoal()==goalBefore,"fortune: guidance is identical before and after the encounter");
  require(e.openCounter(),"fortune: the counter opens once the encounter clears");
 }
 // --- Defeat path: lesson text and trigger untouched; both paths end named. ---
 {
  HEAP_SESSION(s); s.progress.defeats=1;
  s.openingDefeatGuidance();
  require(has(s.ambientText,"Tenka Manmen no Hasha"),"defeat: the lesson header carries the full title");
  require(has(s.ambientText,"Take the west gate to Portland Street, then the south gate to Southbridge Street."),"defeat: the lesson names the route");
  require(has(s.ambientText,"Miss Ramen") && has(s.ambientText,"#812"),"defeat: the lesson names Miss Ramen and the house bowl");
  require(has(s.ambientText,"Cook the #812 with June, eat well"),"defeat: the lesson names the tour path");
  require(s.genoScene.active,"defeat: the lesson scene starts");
  HEAP_SESSION(done); done.progress.defeats=2; done.missInterior.sequenceComplete=true;
  done.openingDefeatGuidance();
  require(has(done.ambientText,"The errand is done."),"defeat: the errand-done variant names the done errand");
  require(lacks(done.ambientText,"Miss Ramen"),"defeat: the errand-done variant does not re-send the party");
  // Driven: idle to defeat, dismiss the lesson, read the Recovery line.
  HEAP_SESSION(f); f.opening=MarketOpening::newGame();
  driveOpeningToFight(f);
  int ticks=0; for(;ticks<60000 && f.progress.result!=RunResult::Defeat;ticks++) f.step(idle(),1);
  require(f.progress.result==RunResult::Defeat,"defeat: idling loses the fight");
  require(f.genoScene.active && f.world.exploring,"defeat: the loss fires the lesson and enters the world");
  require(has(f.ambientText,"Miss Ramen"),"defeat: the driven lesson names Miss Ramen");
  for(int i=0;i<390;i++) f.step(idle(),1);
  pressConfirm(f);
  require(!f.genoScene.active && f.progress.genoGreeted,"defeat: the lesson dismisses on Confirm");
  require(f.objectiveState().phase==Session::ObjectivePhase::Recovery,"defeat: the driven loss lands in Recovery");
  require(has(f.explorationGoal(),"Miss Ramen"),"defeat: the driven Recovery line names the errand");
  require(f.objectiveArea()==AreaId::SouthbridgeStreet,"defeat: the driven Recovery line plots Southbridge Street");
  // Symmetry: the victory path ends with a named next step too.
  HEAP_SESSION(v); exploreIn(v,AreaId::Market,1); grantVictory(v);
  require(has(v.victoryHandoffText(),"ramen counter") && has(v.victoryHandoffText(),"Canal District"),"symmetry: the victory handoff names the counter and the venue");
  require(has(v.explorationGoal(),"Canal District"),"symmetry: the victory objective names the same district");
 }
 // --- Purity: the derivations change no save record and repeat identically. ---
 {
  HEAP_SESSION(s); s.opening=MarketOpening::newGame(); grantVictory(s); s.progress.result=RunResult::Victory;
  s.quests.stages[0]=2; s.hospital.stage=HospitalStage::Routine; s.hospital.observations=3;
  s.world.enter(1);
  const auto beforeOpen=saveOpeningState(s.opening); const auto beforeProg=saveProgress(s.progress);
  const auto beforeQuest=saveQuests(s.quests); const auto beforeStory=saveNarrative(s.story);
  const auto beforeSolo=saveHospital(s.hospital); const auto beforeWorld=saveWorld(s.world);
  const auto beforeBoss=saveBossProgress(s.bossProgress);
  const auto g1=s.explorationGoal(); const auto h1=s.victoryHandoffText(); const auto c1=s.counterQuestHandoffText();
  const auto guide1=s.explorationGuideText(15);
  const auto g2=s.explorationGoal(); const auto h2=s.victoryHandoffText(); const auto c2=s.counterQuestHandoffText();
  const auto guide2=s.explorationGuideText(15);
  require(g1==g2 && h1==h2 && c1==c2 && guide1==guide2,"purity: the derivations repeat identically");
  require(saveOpeningState(s.opening)==beforeOpen,"purity: reading guidance writes no opening record");
  require(saveProgress(s.progress)==beforeProg,"purity: reading guidance writes no progress record");
  require(saveQuests(s.quests)==beforeQuest,"purity: reading guidance writes no quest record");
  require(saveNarrative(s.story)==beforeStory,"purity: reading guidance writes no story record");
  require(saveHospital(s.hospital)==beforeSolo,"purity: reading guidance writes no solo record");
  require(saveWorld(s.world)==beforeWorld,"purity: reading guidance writes no world record");
  require(saveBossProgress(s.bossProgress)==beforeBoss,"purity: reading guidance writes no boss record");
  require(!s.victoryHandoffText().empty(),"purity: the fixture exercises the victory handoff");
  require(!s.counterQuestHandoffText().empty(),"purity: the fixture exercises the counter handoff");
 }
 std::cout<<"r3_handoff: "<<checks<<" checks passed\n";
 return 0;
}
