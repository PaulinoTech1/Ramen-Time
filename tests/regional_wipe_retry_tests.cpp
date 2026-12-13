// Regional wipe retry (Batch P2, A8): the same two-press confirm the
// opening fight offers after a defeat (A28), on the regional wipe
// return instead of the post-fight screen. The first Confirm edge at
// the wiped boss's trigger arms the offer, the second rebuilds the
// same encounter through the same constructors the A7 restart
// uses (guards mirror restartRegionalFight); leaving the return
// disarms (walking away) or clears the offer (travel, counter,
// exploration restart, any fight start). No progress is lost on a
// wipe, and the retry keeps that: bossProgress is byte-identical
// across the retry, including the Susano attempt count.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static long checks=0;
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static bool lacks(const std::string& text,const char* needle) { return text.find(needle)==std::string::npos; }
static bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
// Defeat every regional chicken (all fourteen seals). A defeated record
// needs encountered + bestPhase>=1 to stay valid.
static void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
 }
}
static void openSusanoGate(Session& s) {
 grantSeals(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
 require(susanoGateOpen(s.bossProgress,s.domain),"the Susano gate opens with seals, unlock, activation, and a spent charge");
}
// Resolve the regional entrance cinematic the way a player would, when
// the boss has one. Susano has no intro def: the fight steps directly.
static void skipIntro(Session& s,unsigned presence) {
 int t=0;
 for(;t<60 && s.cinematicDef==nullptr;++t) s.step(idle(),presence);
 if(s.cinematicDef==nullptr) return;
 t=0; for(;t<1500 && s.cinematic.state!=QteState::AwaitingInput;++t) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 t=0; for(;t<1000 && s.cinematicDef!=nullptr;++t) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// The construction-visible state of an active encounter, for
// fresh-construction equality.
struct EncounterSnapshot {
 BossId id=BossId::Count; int maxHealth=0,health=0,ticks=0,state=0,stage=0;
 float bossX=0,bossZ=0;
 std::array<float,12> px{},pz={};
 std::array<int,12> php{};
};
static EncounterSnapshot snap(const Session& s,unsigned presence) {
 EncounterSnapshot e;
 require(s.regionalActive(),"the encounter is active for the snapshot");
 e.id=s.regional->id(); e.maxHealth=s.regional->bossMaxHealth(); e.health=s.regional->bossHealth();
 e.ticks=static_cast<int>(s.regional->arena().ticks); e.state=s.regional->bossState(); e.stage=s.regional->susanoStage();
 e.bossX=s.regional->bossX(); e.bossZ=s.regional->bossZ();
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { const auto& p=s.regional->arena().players[i]; e.px[i]=p.x; e.pz[i]=p.z; e.php[i]=p.health; }
 return e;
}
static void requireSameEncounter(const EncounterSnapshot& a,const EncounterSnapshot& b,unsigned presence,const char* what) {
 require(a.id==b.id,what);
 require(a.maxHealth==b.maxHealth && a.health==b.health,what);
 require(a.ticks==b.ticks,what);
 require(a.state==b.state && a.stage==b.stage,what);
 require(near(a.bossX,b.bossX) && near(a.bossZ,b.bossZ),what);
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) require(near(a.px[i],b.px[i]) && near(a.pz[i],b.pz[i]) && a.php[i]==b.php[i],what);
}
static void placeAt(Session& s,unsigned player,float x,float z) { s.world.walkers[player].x=x; s.world.walkers[player].z=z; }
static void placeAtTrigger(Session& s,unsigned player,BossId id) {
 float x=0,z=0;
 require(bossSpotPosition(id,x,z),"the boss has a trigger spot");
 placeAt(s,player,x,z);
}
// Drive a live regional fight to a wipe: all present players down, one
// step. The wipe tail must set the retry offer for the wiped boss.
static void wipeFight(Session& s,unsigned presence,BossId id) {
 skipIntro(s,presence);
 for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) s.regional->arena().players[i].health=0;
 s.step(idle(),presence);
 require(!s.regionalActive(),"the wipe ends the fight");
 require(s.regionalWipeRetry.has_value() && *s.regionalWipeRetry==id,"the wipe offers the retry for the wiped boss");
 require(!s.regionalWipeRetryArmed,"a fresh wipe offer is unarmed");
}
static void pressInteract(Session& s,unsigned player,unsigned presence) {
 auto in=idle(); in[player].interact=true; s.step(in,presence);
}
static void releaseTick(Session& s,unsigned presence) { s.step(idle(),presence); }
// Arm then fire the retry with the release tick between the presses,
// the way a player presses twice.
static void retryByPresses(Session& s,unsigned presence) {
 pressInteract(s,0,presence);
 require(s.regionalWipeRetryArmed,"the first Confirm edge arms the retry");
 releaseTick(s,presence);
 pressInteract(s,0,presence);
 require(s.regionalActive(),"the second Confirm edge rebuilds the encounter");
 require(!s.regionalWipeRetry.has_value(),"the fired retry clears the offer");
}
int main() {
 // --- A seal wipe offers the retry: guide line first, prompt suppressed ---
 {
  HEAP_SESSION(s); const unsigned presence=3;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden); placeAtTrigger(s,1,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  // Boss roster depth 2: the wipe records the defeat (defeatCount was
  // never incremented anywhere) so the boss remembers the attempt;
  // nothing else is lost or granted.
  const auto& kettleRec=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  require(kettleRec.defeatCount==1 && !kettleRec.defeated && kettleRec.victoryCount==0,"the wipe records the defeat and loses no boss progress");
  require(s.ambientText.empty(),"the wipe clears the stale fight-start announcement so the guide shows");
  const std::string guide=s.explorationGuideText(presence);
  require(guide.rfind("The party fell to The Kettle Warden. No progress was lost. Press Confirm to retry the fight.",0)==0,"the retry line reads first in the guide, naming the boss and the cost");
  require(lacks(guide,"challenge the Kettle Warden"),"the wiped boss's single-press prompt is suppressed while the offer is live");
  releaseTick(s,presence); // the wipe tail's requireRelease seeds confirmHeld; one release tick arms edge detection
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"the first press arms");
  require(!s.regionalActive(),"arming does not restart the fight");
  const std::string armedGuide=s.explorationGuideText(presence);
  require(armedGuide.rfind("Press Confirm again to retry the fight against The Kettle Warden. No progress was lost.",0)==0,"the armed retry line names the boss, the cost, and the second press");
 }
 // --- The rebuilt encounter equals fresh construction, stepped and unstepped ---
 {
  HEAP_SESSION(s); const unsigned presence=3;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden); placeAtTrigger(s,1,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  const std::string bossAfterWipe=saveBossProgress(s.bossProgress);
  releaseTick(s,presence);
  retryByPresses(s,presence);
  require(saveBossProgress(s.bossProgress)==bossAfterWipe,"RTBOSS is byte-identical across the retry");
  HEAP_SESSION(fresh);
  require(fresh.startRegionalFight(BossId::KettleWarden,presence),"the fresh comparison fight starts");
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the retried encounter equals fresh construction");
  skipIntro(s,presence); for(int t=0;t<30;++t) s.step(idle(),presence);
  skipIntro(fresh,presence); for(int t=0;t<30;++t) fresh.step(idle(),presence);
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the retried encounter steps like fresh construction");
 }
 // --- First press arms, hold does not restart, second press restarts ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::PortlandStreet;
  placeAtTrigger(s,0,BossId::CensusHen);
  require(s.startRegionalFight(BossId::CensusHen,presence),"the Census Hen fight starts");
  wipeFight(s,presence,BossId::CensusHen);
  releaseTick(s,presence);
  auto in=idle(); in[0].interact=true;
  s.step(in,presence);
  require(s.regionalWipeRetryArmed,"the first Confirm edge arms the retry");
  require(!s.regionalActive(),"arming does not restart the fight");
  s.step(in,presence);
  require(!s.regionalActive(),"holding Confirm does not restart the fight");
  releaseTick(s,presence);
  require(s.regionalWipeRetryArmed,"releasing Confirm keeps the arm");
  s.step(in,presence);
  require(s.regionalActive() && s.regional->id()==BossId::CensusHen,"the second Confirm edge restarts the fight");
  require(!s.regionalWipeRetry.has_value(),"a new fight starts with no offer");
 }
 // --- Any player may confirm: the arm is party-visible, not owned ---
 {
  HEAP_SESSION(s); const unsigned presence=3;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::PortlandStreet;
  placeAtTrigger(s,0,BossId::CensusHen); placeAtTrigger(s,1,BossId::CensusHen);
  require(s.startRegionalFight(BossId::CensusHen,presence),"the Census Hen fight starts");
  wipeFight(s,presence,BossId::CensusHen);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"player 1 arms the retry");
  releaseTick(s,presence);
  pressInteract(s,1,presence);
  require(s.regionalActive(),"a different player may confirm the armed retry");
 }
 // --- A disconnect of the arming player strands nobody ---
 {
  HEAP_SESSION(s); const unsigned presence=3;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::PortlandStreet;
  placeAtTrigger(s,0,BossId::CensusHen); placeAtTrigger(s,1,BossId::CensusHen);
  require(s.startRegionalFight(BossId::CensusHen,presence),"the Census Hen fight starts");
  wipeFight(s,presence,BossId::CensusHen);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"player 1 arms the retry");
  auto in=idle(); in[0].connected=false; s.step(in,presence);
  require(s.regionalWipeRetryArmed,"the arm survives the arming player's disconnect");
  releaseTick(s,presence);
  pressInteract(s,1,presence);
  require(s.regionalActive(),"another player confirms after the disconnect");
 }
 // --- A Confirm held across the wipe never arms ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  skipIntro(s,presence);
  s.regional->arena().players[0].health=0;
  auto held=idle(); held[0].interact=true;
  s.step(held,presence); // the wipe step, with Confirm held throughout
  require(!s.regionalActive(),"the held wipe ends the fight");
  require(s.regionalWipeRetry.has_value(),"the held wipe still offers the retry");
  for(int t=0;t<5;++t) s.step(held,presence);
  require(!s.regionalWipeRetryArmed,"holding Confirm across the wipe never arms");
  require(!s.regionalActive(),"holding Confirm never restarts the fight");
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"a fresh press after the release arms");
 }
 // --- Leaving the trigger zone disarms; the offer stays, re-armable ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"the first press arms");
  placeAt(s,0,0.f,0.f); // in bounds (world.step clamps to x in [-7,7]) and outside both Canal triggers
  require(s.bossChallengeAt(0)==BossId::Count,"the walk-away spot challenges no boss");
  releaseTick(s,presence);
  require(!s.regionalWipeRetryArmed,"leaving the trigger zone disarms");
  require(s.regionalWipeRetry.has_value(),"leaving the zone keeps the offer");
  placeAtTrigger(s,0,BossId::KettleWarden);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"returning to the trigger re-arms");
 }
 // --- A press away from every trigger routes normally and keeps the offer ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  placeAt(s,0,0.f,0.f); // in bounds (world.step clamps to x in [-7,7]) and outside both Canal triggers
  require(s.bossChallengeAt(0)==BossId::Count,"the neutral spot challenges no boss");
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(!s.regionalWipeRetryArmed,"a press away from the trigger does not arm");
  require(!s.regionalActive(),"a press away from the trigger starts no fight");
  require(s.regionalWipeRetry.has_value(),"a press away from the trigger keeps the offer");
 }
 // --- Another boss's trigger routes normally and ends the wipe return ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  placeAtTrigger(s,0,BossId::TonkotsuTitan);
  require(s.bossChallengeAt(0)==BossId::TonkotsuTitan,"the broth lab press would challenge the Tonkotsu Titan");
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  // Normal routing is the deliberate two-press challenge (c651c69): the
  // first press arms the Titan, not the wiped Warden's retry.
  require(!s.regionalActive() && !s.regionalWipeRetryArmed && s.shopVisit.active && s.shopVisit.boss==BossId::TonkotsuTitan,"the first press at another trigger steps inside that boss's shop");
  for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++){auto w=idle();w[0].z=-1.f;w[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f);s.step(w,presence);}
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalActive() && s.regional->id()==BossId::TonkotsuTitan,"ordering at another trigger's counter challenges that boss");
  require(!s.regionalWipeRetry.has_value(),"a fight starting ends the wipe return");
 }
 // --- Travel clears the offer ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  s.world.area=AreaId::Market; // a street-gate travel lands in a new area
  releaseTick(s,presence);
  require(!s.regionalWipeRetry.has_value(),"travel clears the offer");
 }
 // --- The counter clears the offer (Collect in the Market) ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Market;
  s.progress.result=RunResult::Victory; // the campaign is past the opening run, so the counter is allowed (encounterEnded reads the ended main-arena run)
  grantSeals(s);
  placeAtTrigger(s,0,BossId::GoldenChicken);
  require(s.startGoldenRematch(presence),"the Golden rematch starts");
  wipeFight(s,presence,BossId::GoldenChicken);
  releaseTick(s,presence);
  auto in=idle(); in[0].collect=true; s.step(in,presence);
  require(s.meal.counterOpen,"Collect in the Market opens the counter");
  require(!s.regionalWipeRetry.has_value(),"opening the counter ends the wipe return");
 }
 // --- Exploration restart clears the offer ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder();
  s.progress.result=RunResult::Victory; // the campaign is past the opening run, so the counter is allowed
  require(s.openCounter(nullptr,presence),"the counter opens");
  s.regionalWipeRetry=BossId::KettleWarden; s.regionalWipeRetryArmed=true; s.regionalWipeRetryArea=AreaId::Canal;
  require(s.beginExploration(presence),"leaving the counter for exploration succeeds");
  require(!s.regionalWipeRetry.has_value(),"leaving the counter for exploration ends the wipe return");
 }
 // --- The offer has no tick decay: it survives a long still return ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"the first press arms");
  for(int t=0;t<600;++t) releaseTick(s,presence);
  require(s.regionalWipeRetry.has_value() && s.regionalWipeRetryArmed,"the armed offer survives six hundred still ticks");
  pressInteract(s,0,presence);
  require(s.regionalActive(),"the retry still fires after the long still return");
 }
 // --- Fail closed: a defeated boss clears the offer and starts no fight ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  r.defeated=true; r.encountered=true;
  releaseTick(s,presence);
  require(!s.regionalWipeRetry.has_value(),"an impossible retry clears the offer");
  pressInteract(s,0,presence);
  require(!s.regionalActive(),"a press at a defeated boss's trigger starts no fight");
  s.regionalWipeRetry=BossId::KettleWarden; s.regionalWipeRetryArmed=true; s.regionalWipeRetryArea=AreaId::Canal;
  require(!s.retryRegionalWipeFight(presence),"the retry refuses a defeated boss");
  require(!s.regionalActive(),"the refused retry starts no fight");
  require(!s.regionalWipeRetry.has_value(),"the refused retry clears the offer");
 }
 // --- A pig wipe retries the same encounter ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::WorcesterCommon;
  placeAtTrigger(s,0,BossId::TruffleTyrant);
  require(s.startRegionalFight(BossId::TruffleTyrant,presence),"the Truffle Tyrant fight starts");
  wipeFight(s,presence,BossId::TruffleTyrant);
  const std::string bossAfterWipe=saveBossProgress(s.bossProgress);
  releaseTick(s,presence);
  retryByPresses(s,presence);
  require(saveBossProgress(s.bossProgress)==bossAfterWipe,"RTBOSS is byte-identical across a pig retry");
  HEAP_SESSION(fresh);
  require(fresh.startRegionalFight(BossId::TruffleTyrant,presence),"the fresh pig comparison fight starts");
  requireSameEncounter(snap(s,presence),snap(fresh,presence),presence,"the retried pig encounter equals fresh construction");
 }
 // --- A Golden rematch wipe retries, and the rematch stays open ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Market;
  grantSeals(s);
  placeAtTrigger(s,0,BossId::GoldenChicken);
  require(s.startGoldenRematch(presence),"the Golden rematch starts");
  wipeFight(s,presence,BossId::GoldenChicken);
  const std::string bossAfterWipe=saveBossProgress(s.bossProgress);
  releaseTick(s,presence);
  retryByPresses(s,presence);
  require(s.regional->id()==BossId::GoldenChicken,"the retried fight is the Golden rematch");
  require(saveBossProgress(s.bossProgress)==bossAfterWipe,"RTBOSS is byte-identical across a rematch retry");
  require(goldenRematchAvailable(s.bossProgress),"the rematch stays available after the retry");
 }
 // --- A Susano wipe retries at stage 1 without counting a new attempt ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::WorcesterCommon;
  openSusanoGate(s);
  placeAt(s,0,kConvergenceX,kConvergenceZ);
  require(s.startSusanoFight(presence),"the Susano fight starts");
  const int attemptsBefore=s.bossProgress.susanoAttemptCount;
  require(attemptsBefore==1,"the first Susano fight counts one attempt");
  wipeFight(s,presence,BossId::SusanoChicken);
  require(s.bossProgress.susanoBestStage>=1,"the wipe records the best stage reached");
  const std::string bossAfterWipe=saveBossProgress(s.bossProgress);
  const std::string guide=s.explorationGuideText(presence);
  require(has(guide,"You fell to The Susano Chicken"),"the Susano retry line names the boss");
  require(lacks(guide,"face the choice"),"the choice prompt is suppressed while the Susano retry is live");
  require(has(guide,"Convergence circle (east): the secret gate stands open where no gate was."),"the circle body line keeps its landmark description while the retry is live");
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"the first press at the circle arms the Susano retry");
  require(!s.susanoChoice.active,"arming the retry does not re-offer the choice");
  require(!s.regionalActive(),"arming does not start the fight");
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalActive() && s.regional->id()==BossId::SusanoChicken,"the second press restarts the Susano fight");
  require(s.regional->susanoStage()==1,"the retried Susano fight restarts at stage 1");
  require(s.bossProgress.susanoAttemptCount==attemptsBefore,"the retry does not count a new Susano attempt");
  require(saveBossProgress(s.bossProgress)==bossAfterWipe,"RTBOSS is byte-identical across a Susano retry");
 }
 // --- Walking away disarms but keeps the offer; travel clears it and the choice line returns ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::WorcesterCommon;
  openSusanoGate(s);
  placeAt(s,0,kConvergenceX,kConvergenceZ);
  require(s.startSusanoFight(presence),"the Susano fight starts");
  wipeFight(s,presence,BossId::SusanoChicken);
  require(lacks(s.explorationGuideText(presence),"face the choice"),"the choice line is suppressed while the retry is live");
  placeAt(s,0,0.f,0.f);
  releaseTick(s,presence);
  require(s.regionalWipeRetry.has_value(),"walking away keeps the Susano retry offer");
  require(!s.regionalWipeRetryArmed,"walking away disarms the Susano retry offer");
  require(lacks(s.explorationGuideText(presence),"face the choice"),"the choice line stays suppressed while the offer lives");
  s.world.area=AreaId::Market; // a street-gate travel lands in a new area
  releaseTick(s,presence);
  require(!s.regionalWipeRetry.has_value(),"travel clears the Susano retry offer");
  s.world.area=AreaId::WorcesterCommon;
  releaseTick(s,presence);
  require(has(s.explorationGuideText(presence),"Press Confirm to face the choice"),"the choice line returns once the retry clears");
 }
 // --- A second wipe re-offers the retry ---
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::Canal;
  placeAtTrigger(s,0,BossId::KettleWarden);
  require(s.startRegionalFight(BossId::KettleWarden,presence),"the Kettle Warden fight starts");
  wipeFight(s,presence,BossId::KettleWarden);
  releaseTick(s,presence);
  retryByPresses(s,presence);
  wipeFight(s,presence,BossId::KettleWarden);
  require(s.regionalWipeRetry.has_value() && *s.regionalWipeRetry==BossId::KettleWarden,"the second wipe re-offers the retry");
  releaseTick(s,presence);
  retryByPresses(s,presence);
  require(s.regional->id()==BossId::KettleWarden,"the second retry rebuilds the same encounter");
 }
 // --- No overlap: the bell tower no longer covers the truffle house ---
 // The walking-space layout pushed the bell tower to (-4,9.98), 8.04 from
 // the truffle house (-5,2), so the two radius-2 discs no longer overlap.
 // The wipe retry still works at the truffle house alone, and the bell
 // tower itself stays reachable from the south walk edge.
 {
  HEAP_SESSION(s); const unsigned presence=1;
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::WorcesterCommon;
  auto& bell=s.bossProgress.bosses[static_cast<std::size_t>(BossId::Bellringer)];
  bell.discovered=true; bell.encountered=true; bell.defeated=true; bell.bestPhase=1;
  const float bdx=kBellTowerX-kTruffleHouseX,bdz=kBellTowerZ-kTruffleHouseZ;
  require(bdx*bdx+bdz*bdz>16.f,"the bell tower and truffle house discs no longer overlap");
  placeAt(s,0,-4.f,9.28f); // 0.7 from the bell tower centre, inside its radius-2 disc
  require(s.bossSpotAt(0)==BossId::Bellringer,"the bell tower is reachable from the south walk edge");
  placeAt(s,0,-5.f,2.f); // the truffle house alone; the bell disc no longer reaches here
  require(s.bossSpotAt(0)==BossId::TruffleTyrant,"bossSpotAt names the truffle house when the walker stands in its disc only");
  require(s.bossChallengeAt(0)==BossId::TruffleTyrant,"the press challenges the live Truffle Tyrant at its own trigger");
  require(s.startRegionalFight(BossId::TruffleTyrant,presence),"the Truffle Tyrant fight starts");
  wipeFight(s,presence,BossId::TruffleTyrant);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"a press at the truffle house arms the Truffle retry");
  require(!s.regionalActive(),"the truffle press does not single-trigger the fight");
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalActive() && s.regional->id()==BossId::TruffleTyrant,"the second truffle press rebuilds the Truffle fight");
 }
 // --- Overlap: the convergence circle touches the glass garden ---
 {
  // The live-Glass case is helper-only: the Susano gate needs all
  // fourteen seals, so a live Glassbeak and a Susano wipe cannot
  // coexist in real play. The helper still resolves the overlap
  // the way routing would: the live boss wins the press.
  HEAP_SESSION(helper); const unsigned presence=1;
  helper.opening=MarketOpening::afterOrder(); helper.world.exploring=true; helper.world.area=AreaId::WorcesterCommon;
  openSusanoGate(helper);
  helper.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].defeated=false;
  placeAt(helper,0,5.f,0.f); // the touch point of the circle and the glass garden
  require(helper.bossChallengeAt(0)==BossId::Glassbeak,"a live Glassbeak wins the press at the touch point");
  // The drivable case: Glassbeak defeated, the gate open, a Susano
  // wipe. A press at the touch point arms the Susano retry.
  HEAP_SESSION(s);
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true; s.world.area=AreaId::WorcesterCommon;
  openSusanoGate(s);
  placeAt(s,0,5.f,0.f);
  require(s.bossChallengeAt(0)==BossId::SusanoChicken,"a defeated Glassbeak yields the touch point to the Susano choice");
  require(s.startSusanoFight(presence),"the Susano fight starts");
  wipeFight(s,presence,BossId::SusanoChicken);
  releaseTick(s,presence);
  pressInteract(s,0,presence);
  require(s.regionalWipeRetryArmed,"a press at the touch point arms the Susano retry");
 }
 // --- Every boss's trigger maps through the guarded walk ---
 {
  const std::pair<BossId,AreaId> spots[]={
   {BossId::KettleWarden,AreaId::Canal},{BossId::CensusHen,AreaId::PortlandStreet},
   {BossId::RailConductor,AreaId::PortlandStreet},{BossId::BrineMatriarch,AreaId::QuinsigamondLake},
   {BossId::ChalkComb,AreaId::WorcesterCommon},{BossId::LatticeBantam,AreaId::NorwichStreet},
   {BossId::BlizzardBroody,AreaId::ElmPark},{BossId::OrchardHen,AreaId::QuinsigamondLake},
   {BossId::ChimneyRooster,AreaId::SouthbridgeStreet},{BossId::Bellringer,AreaId::WorcesterCommon},
   {BossId::ArchivistChick,AreaId::KelleySquare},{BossId::BrothBroker,AreaId::ShrewsburyStreet},
   {BossId::LanternFowl,AreaId::PortlandStreet},{BossId::Glassbeak,AreaId::WorcesterCommon},
   {BossId::ChashuEmperor,AreaId::KelleySquare},{BossId::TonkotsuTitan,AreaId::Canal},
   {BossId::TruffleTyrant,AreaId::WorcesterCommon},
  };
  HEAP_SESSION(s);
  s.opening=MarketOpening::afterOrder(); s.world.exploring=true;
  for(const auto& [id,area]:spots) {
   s.world.area=area;
   placeAtTrigger(s,0,id);
   require(s.bossChallengeAt(0)==id,"the guarded walk maps the trigger to its boss");
   require(s.bossSpotAt(0)==id,"bossSpotAt agrees at the trigger center");
  }
  HEAP_SESSION(rematch);
  rematch.opening=MarketOpening::afterOrder(); rematch.world.exploring=true; rematch.world.area=AreaId::Market;
  grantSeals(rematch);
  placeAtTrigger(rematch,0,BossId::GoldenChicken);
  require(rematch.bossChallengeAt(0)==BossId::GoldenChicken,"the guarded walk maps the rematch trigger");
  HEAP_SESSION(susano);
  susano.opening=MarketOpening::afterOrder(); susano.world.exploring=true; susano.world.area=AreaId::WorcesterCommon;
  openSusanoGate(susano);
  placeAt(susano,0,kConvergenceX,kConvergenceZ);
  require(susano.bossSpotAt(0)==BossId::Count,"bossSpotAt never names the convergence circle");
  require(susano.bossChallengeAt(0)==BossId::SusanoChicken,"the guarded walk maps the circle to the Susano choice");
 }
 // --- The opening defeat guidance is untouched: no regional offer, Geno's errand ---
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  for(int i=0;i<4;i++) if(s.arena.players[i].present) s.arena.players[i].health=0;
  auto in=idle();
  for(int t=0;t<15 && !s.genoScene.active;t++) s.step(in,1);
  for(int t=0;t<390;t++) s.step(in,1);
  auto confirm=in; confirm[0].interact=true; s.step(confirm,1); s.step(in,1);
  require(s.progress.result==RunResult::Defeat,"the opening fight is lost");
  require(s.world.exploring,"losing the opening fight forces the player outside");
  require(!s.regionalWipeRetry.has_value(),"the opening defeat sets no regional retry offer");
  require(s.ambientText.starts_with("You're cooked\n"),"the opening defeat guidance still leads with the defeat message");
  require(has(s.ambientText,"Southbridge Street"),"the opening defeat guidance still sends the errand");
 }
 std::cout<<"regional wipe retry: "<<checks<<" checks passed\n";
 return 0;
}
