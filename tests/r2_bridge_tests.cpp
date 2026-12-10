// Batch C (R2): three-surface agreement between the guidance line, the
// map default, and the direction clause (B-cases), plus replay-hash
// neutrality, the visited gate, the map-text marker agreement, and the
// voice/screen agreement for the suppressed story line.
//
// Save-writer neutrality proof: the pick fields live only in Session
// and are read only by explorationGoal/mapDestinationEffective (and the
// guide/voice heads that call them). The grep that proves no save
// writer references them (run from the repo root, re-run at gate time):
//   grep -rn "activeQuestPick\|activeQuestDefeatsSeen" gameplay/ --include='*.h'
// Every hit in gameplay/ must be in session.h (fields + accessors);
// the only other code hits are in the test files, and native code
// reaches the pick only through Session methods; none may sit inside
// a save* writer. B-12 pins the observable consequence:
// replayStateHash is identical with the pick set, unset, or cleared.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/pause_menu.h"
#include "gameplay/world_map.h"
#include "gameplay/replay.h"
#include "gameplay/voice_text.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static int countOccurrences(const std::string& s,const char* frag) { int n=0; std::size_t pos=0; while((pos=s.find(frag,pos))!=std::string::npos) { ++n; pos+=std::string(frag).size(); } return n; }
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s) { for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") defeatRecord(s,def.id); }
static void grantGoldenDefeat(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
static void setLifecycle(Session& s,int quest,int lifecycle) {
 if(lifecycle>=1) require(s.quests.discover(quest),"fixture: discover");
 if(lifecycle>=2) require(s.quests.activate(quest),"fixture: activate");
 if(lifecycle>=3) require(s.quests.complete(quest,1),"fixture: complete");
}
static void visitAll(Session& s) { s.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u; }
static QuestDerivationInputs inputsOf(Session& s) { return QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world}; }
// Phase fixtures 0..7: None, Recovery, NextSeal, GoldenRematch,
// Convergence, DomainCharge, SusanoGate, Complete.
static std::unique_ptr<Session> phaseFixture(int phase) {
 auto h=std::make_unique<Session>();
 switch(phase) {
  case 1: h->progress.defeats=1; break;
  case 2: h->progress.openingVictory=true; h->progress.victories=1; break;
  case 3: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); break;
  case 4: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGoldenDefeat(*h); break;
  case 5: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGoldenDefeat(*h); unlockDomain(h->domain); break;
  case 6: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGoldenDefeat(*h); unlockDomain(h->domain); h->domain.domainActivatedOnFinalGolden=true; h->domain.domainLastSpentDay=1; break;
  case 7: h->progress.openingVictory=true; h->progress.victories=1; grantSeals(*h); grantGoldenDefeat(*h); unlockDomain(h->domain); h->domain.domainActivatedOnFinalGolden=true; h->domain.domainLastSpentDay=1; h->bossProgress.susanoDefeated=true; break;
  default: break;
 }
 return h;
}
int main() {
 // B-1..B-8: three-surface agreement per phase, representative quest
 // set (Market venue, Canal venue, Market npc, chain), two standings.
 // Recovery is the exception on all three surfaces: campaign line,
 // campaign area, campaign clause. Every other phase shows the quest.
 const int quests[4]={0,3,4,13};
 for(int phase=0;phase<8;phase++) for(int qi=0;qi<4;qi++) for(int standing=0;standing<2;standing++) {
  auto h=phaseFixture(phase); visitAll(*h); h->world.area=standing==0?AreaId::Market:AreaId::PortlandStreet;
  setLifecycle(*h,quests[qi],2);
  const std::string campaignLine=h->explorationGoal();
  const AreaId campaignArea=h->mapDestinationEffective();
  require(h->setActiveQuest(quests[qi]),"B: setter accepts");
  const auto res=resolveActiveQuest(quests[qi],inputsOf(*h),&h->bossProgress,true);
  const std::string line=h->explorationGoal();
  const AreaId effective=h->mapDestinationEffective();
  if(phase==1) {
   require(line==campaignLine,"B: Recovery guidance is the campaign line");
   require(effective==campaignArea,"B: Recovery map default is the campaign area");
  } else {
   require(has(line,"Next: "),"B: quest line head");
   require(has(line,res.view.record->title),"B: quest line carries the title");
   require(has(line,questObjectiveText(*res.view.record,res.view,res.resolved)),"B: quest line carries the resolved objective");
   require(effective==res.resolved.area,"B: map default is the resolved target area");
   const std::string clause=h->directionClause(res.resolved.area);
   if(res.resolved.area==h->world.area) require(clause.empty(),"B: no clause in the target area");
   else { require(!clause.empty(),"B: clause present for a remote target"); require(has(line,clause),"B: line carries the clause"); }
  }
 }
 // B-9: every-active-quest sweep, standing in Market, all visited.
 { for(int q=0;q<kQuestCount;q++) {
   auto h=phaseFixture(2); visitAll(*h); setLifecycle(*h,q,2);
   require(h->setActiveQuest(q),"B-9: set");
   const auto res=resolveActiveQuest(q,inputsOf(*h),&h->bossProgress,true);
   require(has(h->explorationGoal(),std::string("Next: ")+res.view.record->title),"B-9: line names the picked quest");
   require(h->mapDestinationEffective()==res.resolved.area,"B-9: map default is the resolved area");
   require(res.resolved.area==(q==3?AreaId::Canal:AreaId::Market),"B-9: shipped resolution is Market except quest 3 Canal");
 } }
 // B-10: no-pick sweep. The campaign line and campaign area are the
 // same for every quest state: quests never leak into the campaign
 // derivation.
 { std::string campaignLine; AreaId campaignArea=AreaId::Count; bool first=true;
   for(int q=0;q<kQuestCount;q++) {
    auto h=phaseFixture(2); visitAll(*h); setLifecycle(*h,q,2);
    require(h->validatedActiveQuest()==-1,"B-10: no pick");
    if(first) { campaignLine=h->explorationGoal(); campaignArea=h->mapDestinationEffective(); first=false; }
    require(h->explorationGoal()==campaignLine,"B-10: campaign line identical across quest states");
    require(h->mapDestinationEffective()==campaignArea,"B-10: campaign map default identical across quest states");
   }
   require(campaignLine=="Next: A seal holder waits in Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","B-10: campaign line literal");
   require(campaignArea==AreaId::Canal,"B-10: campaign map default is the first seal area");
 }
 // B-11: map text agreement plus [ACTIVE]. The JNI composes
 // questMapMarkers with the validated pick and passes the vector to
 // mapText; this pins that composition at the Session level.
 {
  auto h=phaseFixture(2); visitAll(*h); setLifecycle(*h,0,2); setLifecycle(*h,3,2); setLifecycle(*h,4,2);
  require(h->setActiveQuest(3),"B-11: set");
  const auto in=inputsOf(*h);
  const auto markers=questMapMarkers(in,&h->bossProgress,h->validatedActiveQuest());
  int activeLines=0; bool canalActive=false;
  for(const auto& m:markers) { if(has(m.line," [ACTIVE]")) { ++activeLines; if(m.area==AreaId::Canal) canalActive=true; } }
  require(activeLines==1,"B-11: exactly one marker line carries [ACTIVE]");
  require(canalActive,"B-11: the [ACTIVE] marker sits in the picked quest area");
  const std::string text=mapText(h->world,h->bossProgress,h->mapDestinationEffective(),nullptr,&markers);
  // The legend line carries the token once by design; exactly one
  // marker line carries it besides the legend.
  require(countOccurrences(text," [ACTIVE]")==2,"B-11: map text carries [ACTIVE] on the legend plus exactly one marker");
  require(has(text,"Route to Canal Ramen District"),"B-11: route block plots the picked area");
  const auto plain=questMapMarkers(in,&h->bossProgress);
  for(const auto& m:plain) require(lacks(m.line," [ACTIVE]"),"B-11: default markers carry no [ACTIVE]");
  const std::string plainText=mapText(h->world,h->bossProgress,h->mapDestinationEffective(),nullptr,&plain);
  require(countOccurrences(plainText," [ACTIVE]")==1,"B-11: default map text carries [ACTIVE] on the legend only");
  // Same-area destination: no route block.
  h->world.area=AreaId::Canal;
  const std::string inArea=mapText(h->world,h->bossProgress,h->mapDestinationEffective(),nullptr,&markers);
  require(lacks(inArea,"Route to "),"B-11: no route block when the destination is the current area");
  require(countOccurrences(inArea," [ACTIVE]")==2,"B-11: [ACTIVE] survives in-area (legend plus marker)");
 }
 // B-12: replay-hash neutrality across pick set / unset / cleared.
 {
  auto build=[]() { auto h=phaseFixture(2); visitAll(*h); setLifecycle(*h,4,2); setLifecycle(*h,0,2); return h; };
  auto a=build(); const std::uint32_t hashNone=replayStateHash(*a);
  auto b=build(); require(b->setActiveQuest(4),"B-12: set"); const std::uint32_t hashPick=replayStateHash(*b);
  auto c=build(); require(c->setActiveQuest(4),"B-12: set for clear leg"); c->clearActiveQuest(); const std::uint32_t hashCleared=replayStateHash(*c);
  require(hashNone==hashPick,"B-12: pick does not change the replay hash");
  require(hashNone==hashCleared,"B-12: cleared pick does not change the replay hash");
  auto d=build(); require(d->setActiveQuest(0),"B-12: set other quest"); require(replayStateHash(*d)==hashNone,"B-12: a different pick does not change the replay hash");
  auto e=build(); e->progress.defeats=1; require(replayStateHash(*e)!=hashNone,"B-12: the hash still moves with durable state");
 }
 // B-13: the visited gate lives in the effective-area function for the
 // pick fallback; a manual destination passes through ungated (the
 // gate for manual destinations lives at the native mapDestination
 // setter, not here).
 {
  auto h=phaseFixture(2); /* Market visited only */ setLifecycle(*h,3,2); require(h->setActiveQuest(3),"B-13: set");
  require(h->mapDestinationEffective()==AreaId::Market,"B-13: unvisited pick target folds to the current area");
  h->world.visited|=1u<<static_cast<unsigned>(AreaId::Canal);
  require(h->mapDestinationEffective()==AreaId::Canal,"B-13: visited pick target is the map default");
  h->world.visited=1u; h->map.destination=AreaId::KelleySquare;
  require(h->mapDestinationEffective()==AreaId::KelleySquare,"B-13: manual destination passes through ungated");
  const std::string unvisitedText=mapText(h->world,h->bossProgress,AreaId::KelleySquare);
  require(has(unvisitedText,"No route yet"),"B-13: map text reports no route for a directly passed unvisited destination");
 }
 // B-14: the plotted destination is the effective area (the gold
 // marker input). Remote: route block names the target area. In area:
 // no route block, marker on the current area.
 // Re-base note (e12ee6af): the live route format dropped the
 // "- Green / Harding link" suffix and appends travel times
 // (" | walk 5s | scooter 3s"); the pin asserts the route core only,
 // not the times. Production code is untouched.
 {
  auto h=phaseFixture(2); visitAll(*h); setLifecycle(*h,3,2); require(h->setActiveQuest(3),"B-14: set");
  require(h->mapDestinationEffective()==AreaId::Canal,"B-14: effective area is the picked target");
  const auto markers=questMapMarkers(inputsOf(*h),&h->bossProgress,h->validatedActiveQuest());
  const std::string text=mapText(h->world,h->bossProgress,h->mapDestinationEffective(),nullptr,&markers);
  require(has(text,"Route to Canal Ramen District: Worcester Public Ramen Market -> Canal Ramen District"),"B-14: route plots Market to Canal");
 }
 // B-15: Recovery dormancy markers (Finding 2 split). The pick is set
 // during Recovery, so the markers show the remembered pick while
 // guidance and the map default follow the campaign errand.
 {
  auto h=phaseFixture(1); setLifecycle(*h,3,2);
  h->world.visited|=1u<<static_cast<unsigned>(AreaId::Canal);
  require(h->setActiveQuest(3),"B-15: set during Recovery");
  require(h->validatedActiveQuest()==3,"B-15: pick validates during Recovery");
  const auto in=inputsOf(*h);
  QuestJournalContext ctx{in,&h->bossProgress,&h->progress,&h->loadouts};
  ctx.activeQuest=h->validatedActiveQuest();
  const std::string journal=questJournalText(ctx);
  require(countOccurrences(journal," [ACTIVE]")==1,"B-15: journal carries exactly one [ACTIVE]");
  const auto markers=questMapMarkers(in,&h->bossProgress,h->validatedActiveQuest());
  int activeLines=0; bool canalActive=false;
  for(const auto& m:markers) { if(has(m.line," [ACTIVE]")) { ++activeLines; if(m.area==AreaId::Canal) canalActive=true; } }
  require(activeLines==1,"B-15: exactly one marker line carries [ACTIVE]");
  require(canalActive,"B-15: the [ACTIVE] marker sits under Canal");
  require(h->explorationGoal()=="Next: The errand: finish the tour at Miss Ramen on Southbridge Street. Take the west gate.","B-15: guidance is the errand line during dormancy");
  require(h->mapDestinationEffective()==AreaId::SouthbridgeStreet,"B-15: map default is the campaign area during dormancy");
 }
 // Voice/screen agreement (DEV-4): the story line is suppressed in
 // voice exactly when it is suppressed on screen.
 {
  auto dueStory=[]() { auto h=phaseFixture(2); setLifecycle(*h,4,2); h->story.visits=4; setLifecycle(*h,0,2); return h; };
  { auto h=dueStory(); const std::string voice=voiceGuideText(*h,1); require(has(voice,"Story quest: The Topology of Rain"),"voice: story line spoken with no pick"); }
  { auto h=dueStory(); require(h->setActiveQuest(0),"voice: set"); const std::string voice=voiceGuideText(*h,1); require(has(voice,"Next: Solo Bowl."),"voice: quest line spoken with a pick"); require(lacks(voice,"Story quest:"),"voice: story line suppressed with a pick"); }
  { auto h=phaseFixture(1); setLifecycle(*h,4,2); h->story.visits=4; setLifecycle(*h,0,2); require(h->setActiveQuest(0),"voice: set during Recovery"); const std::string voice=voiceGuideText(*h,1); require(has(voice,"Story quest: The Topology of Rain"),"voice: story line spoken during Recovery dormancy"); require(has(voice,"The errand: finish the tour at Miss Ramen"),"voice: errand line spoken during dormancy"); }
 }
 std::cout<<"r2_bridge: "<<checks<<" checks passed\n";
 return 0;
}
