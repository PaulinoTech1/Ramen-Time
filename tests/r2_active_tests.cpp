// Batch C (R2): the player-picked active quest. D-cases from the
// reframe design: setter lifecycle rules, lazy completion invalidation,
// defeats-generation invalidation, Recovery dormancy, manual-destination
// precedence, unvisited targets, the no-area fallback at the derivation
// layer, chain-quest steps, story-line suppression, setter ordering, and
// the G-1 Confirm-toggle (D-14).
// No-pick behavior is pinned byte-identical to the campaign derivation
// (the literals below are the R1 M0 campaign pins, repeated here as
// identity pins for the no-pick path; they must never be re-baselined).
// Re-base note (e12ee6af): the None literal follows Batch E (None yields
// the opening line, pinned by r1_guidance_map), and the NextSeal / quest-3
// literals follow the wayfinding guard-aware re-pin (pinned by
// r1_guidance_map and guidance_fixes). Production code is untouched; only
// these new-suite expectations were updated to the live-head strings.
//
// The no-area fallback (D-10) is pinned at the quest_active.h derivation
// layer, not via a shipped Session state: all 24 shipped records resolve
// with an area (23 Market, 1 Canal), so no production pick can reach the
// Count-area branch today. The sweep in D-10 pins that fact; a future
// record authoring a Count-area target would trip the sweep first.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/quest_active.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s) {
 for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") defeatRecord(s,def.id);
}
static void grantGoldenDefeat(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
// Lifecycle via the QuestLog API (forward-only): 1 discover, 2 discover
// + activate, 3 discover + activate + complete(ending 1).
static void setLifecycle(Session& s,int quest,int lifecycle) {
 if(lifecycle>=1) require(s.quests.discover(quest),"fixture: discover");
 if(lifecycle>=2) require(s.quests.activate(quest),"fixture: activate");
 if(lifecycle>=3) require(s.quests.complete(quest,1),"fixture: complete");
}
static void visitAll(Session& s) { s.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u; }
static std::unique_ptr<Session> nextSeal() {
 auto h=std::make_unique<Session>(); h->progress.openingVictory=true; h->progress.victories=1; return h;
}
static QuestDerivationInputs inputsOf(Session& s) { return QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world}; }
int main() {
 // V7: same-area direction is empty, for every area.
 { auto h=nextSeal(); for(int a=0;a<static_cast<int>(AreaId::Count);a++) { h->world.area=static_cast<AreaId>(a); require(h->firstGateDirection(static_cast<AreaId>(a)).empty(),"V7: firstGateDirection same area is empty"); require(h->directionClause(static_cast<AreaId>(a)).empty(),"V7: directionClause same area is empty"); } }
 // D-1: no-pick identity across all 8 phases. Each phase is built twice:
 // once untouched, once with a pick set and then cleared. Both must
 // read the campaign derivation byte for byte.
 {
  const char* names[8]={"None","Recovery","NextSeal","GoldenRematch","Convergence","DomainCharge","SusanoGate","Complete"};
  for(int phase=0;phase<8;phase++) {
   auto build=[&]() {
    auto h=std::make_unique<Session>();
    if(phase>=1 && phase<=6) { /* Recovery handled below */ }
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
   };
   auto a=build(); auto b=build();
   setLifecycle(*b,4,2); require(b->setActiveQuest(4),"D-1: set for the set-then-clear leg"); b->clearActiveQuest();
   require(a->explorationGoal()==b->explorationGoal(),names[phase]);
   require(a->mapDestinationEffective()==b->mapDestinationEffective(),names[phase]);
   require(a->objectiveState().phase==b->objectiveState().phase,names[phase]);
   require(b->validatedActiveQuest()==-1,"D-1: cleared pick validates to -1");
  }
  // Campaign literals, no pick (R1 M0 pins, repeated as identity pins).
  { auto h=std::make_unique<Session>(); require(h->explorationGoal()=="Next: Order at the counter. Press Confirm (X) to continue.","D-1: None line is the opening line (Batch E: None yields the opening line)"); }
  { auto h=std::make_unique<Session>(); h->progress.defeats=1; require(h->explorationGoal()=="Next: The errand: cook the #812 at Miss Ramen on Southbridge Street. Take the west gate.","D-1: Recovery line"); }
  { auto h=nextSeal(); require(h->explorationGoal()=="Next: A seal holder waits in the Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","D-1: NextSeal line"); }
  { auto h=nextSeal(); grantSeals(*h); require(h->explorationGoal()=="Next: All fourteen seals are collected. The final Golden Chicken rematch waits here in the Market. Press Confirm (X) at the door of the Kuru Kuru Ramen Counter to step inside, then walk to the counter and order The Four-Ajitama Bowl again.","D-1: GoldenRematch line"); }
  { auto h=nextSeal(); grantSeals(*h); grantGoldenDefeat(*h); require(h->explorationGoal()=="Next: Begin the Ramen Convergence at Worcester Common to wake the Domain. Seven bowls at the seven seats of the convergence disc on the east side. Take the west gate.","D-1: Convergence line"); }
  { auto h=nextSeal(); grantSeals(*h); grantGoldenDefeat(*h); unlockDomain(h->domain); require(h->explorationGoal()=="Next: The Domain is awake. Order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter here in the Market, and press Confirm during the fight to spend the Domain charge. Winning with the charge spent opens the secret gate. The Domain already woke at your first victory, so the Convergence ritual is not needed to open the gate.","D-1: DomainCharge line"); }
  { auto h=nextSeal(); grantSeals(*h); grantGoldenDefeat(*h); unlockDomain(h->domain); h->domain.domainActivatedOnFinalGolden=true; h->domain.domainLastSpentDay=1; require(h->explorationGoal()=="Next: The secret gate stands open at Worcester Common. Press Confirm at the convergence circle on the east side to face what waits beyond it. Take the west gate.","D-1: SusanoGate line"); }
  { auto h=nextSeal(); grantSeals(*h); grantGoldenDefeat(*h); unlockDomain(h->domain); h->domain.domainActivatedOnFinalGolden=true; h->domain.domainLastSpentDay=1; h->bossProgress.susanoDefeated=true; require(h->explorationGoal()=="The crownless bowl is claimed. Fourteen seals, every gate open. Worcester is yours. Post-game: hold Guard + Confirm at any liberated venue for a sparring rematch (R3 arms a Chef's Special), rematch the Golden Chicken at the Market counter, challenge the optional pigs, or order Kaedama at the Kuru Kuru counter for a second helping.","D-1: Complete line"); require(h->mapDestinationEffective()==AreaId::Count,"D-1: Complete map default is Count"); }
 }
 // D-2: pick valid for every quest at lifecycles 1 and 2, standing in
 // Market and in Canal. The line carries the title and the resolved
 // objective; the direction clause is present exactly when the target
 // area differs from the current area.
 for(int lifecycle=1;lifecycle<=2;lifecycle++) for(int standing=0;standing<2;standing++) for(int q=0;q<kQuestCount;q++) {
  auto h=nextSeal(); visitAll(*h); h->world.area=standing==0?AreaId::Market:AreaId::Canal;
  setLifecycle(*h,q,lifecycle);
  require(h->setActiveQuest(q),"D-2: setter accepts lifecycle 1/2");
  require(h->validatedActiveQuest()==q,"D-2: validated pick");
  require(h->activeQuestGuidanceActive(),"D-2: guidance active");
  const auto in=inputsOf(*h);
  const auto res=resolveActiveQuest(q,in,&h->bossProgress,true);
  require(res.view.record!=nullptr,"D-2: view resolves");
  const std::string line=h->explorationGoal();
  require(has(line,"Next: "),"D-2: line head");
  require(has(line,res.view.record->title),"D-2: line carries the title");
  require(has(line,questObjectiveText(*res.view.record,res.view,res.resolved)),"D-2: line carries the resolved objective");
  const std::string clause=h->directionClause(res.resolved.area);
  if(res.resolved.area==h->world.area) require(clause.empty(),"D-2: no clause in the target area");
  else { require(!clause.empty(),"D-2: clause present for a remote target"); require(has(line,clause),"D-2: line carries the clause"); }
  require(lacks(line,"???"),"D-2: directed naming, no suppression, all areas visited");
 }
 // D-2 exact literals, derived by hand from the composition rule
 // (title + resolved objective + direction clause).
 { auto h=nextSeal(); visitAll(*h); setLifecycle(*h,0,2); require(h->setActiveQuest(0),"D-2 literal: set quest 0");
   require(h->explorationGoal()=="Next: Solo Bowl. Kuru Kuru counter is where he orders. Square plays his scene through at the counter.","D-2 literal: quest 0 in area"); }
 { auto h=nextSeal(); visitAll(*h); setLifecycle(*h,3,2); require(h->setActiveQuest(3),"D-2 literal: set quest 3");
   require(h->explorationGoal()=="Next: Two Bowls in Winter. Copper Spoon Ramen table is where the story unfolds across the seasons. Keep returning and follow the moments as they come. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","D-2 literal: quest 3 remote visited"); }
 { auto h=nextSeal(); visitAll(*h); setLifecycle(*h,4,2); require(h->setActiveQuest(4),"D-2 literal: set quest 4");
   require(h->explorationGoal()=="Next: The Topology of Rain. The mathematician predicts rain. Hear the model, check the log, and decide what to say.","D-2 literal: quest 4 in area"); }
 // D-3: setter rejects lifecycle 0 and lifecycle 3.
 { auto h=nextSeal(); require(!h->setActiveQuest(5),"D-3: undiscovered rejected"); require(h->validatedActiveQuest()==-1,"D-3: no pick after undiscovered reject"); }
 { auto h=nextSeal(); setLifecycle(*h,4,3); require(!h->setActiveQuest(4),"D-3: completed rejected"); require(h->validatedActiveQuest()==-1,"D-3: no pick after completed reject"); require(h->explorationGoal()=="Next: A seal holder waits in the Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","D-3: campaign line after completed reject"); }
 // D-4: setter rejects out-of-range values.
 { auto h=nextSeal(); setLifecycle(*h,4,2); for(int bad:{-1,24,100}) { require(!h->setActiveQuest(bad),"D-4: out-of-range rejected"); require(h->validatedActiveQuest()==-1,"D-4: no pick after out-of-range reject"); } }
 // D-5: completion invalidates the pick lazily; no clear is called.
 { auto h=nextSeal(); visitAll(*h); setLifecycle(*h,4,2); require(h->setActiveQuest(4),"D-5: set");
   require(h->explorationGoal()=="Next: The Topology of Rain. The mathematician predicts rain. Hear the model, check the log, and decide what to say.","D-5: quest line before completion");
   require(h->quests.complete(4,1),"D-5: complete");
   require(h->validatedActiveQuest()==-1,"D-5: completion invalidates");
   require(h->explorationGoal()=="Next: A seal holder waits in the Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","D-5: campaign line after completion");
   require(h->mapDestinationEffective()==AreaId::Canal,"D-5: campaign map default after completion"); }
 // D-6: a defeat after the pick invalidates it (defeats generation).
 { auto h=nextSeal(); h->progress.defeats=0; setLifecycle(*h,4,2); require(h->setActiveQuest(4),"D-6: set");
   require(h->validatedActiveQuest()==4,"D-6: valid at the same generation");
   h->progress.defeats=1; require(h->validatedActiveQuest()==-1,"D-6: defeat invalidates");
   require(h->explorationGoal()=="Next: A seal holder waits in the Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","D-6: campaign line after defeat"); }
 // D-7: Recovery dormancy, then reactivation on phase change, then
 // defeat invalidation.
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; setLifecycle(*h,4,2);
   require(h->setActiveQuest(4),"D-7: setter accepts during Recovery");
   require(h->validatedActiveQuest()==4,"D-7: pick stays valid during dormancy");
   require(!h->activeQuestGuidanceActive(),"D-7: guidance dormant in Recovery");
   require(h->explorationGoal()=="Next: The errand: cook the #812 at Miss Ramen on Southbridge Street. Take the west gate.","D-7: errand line during dormancy");
   require(h->mapDestinationEffective()==AreaId::SouthbridgeStreet,"D-7: campaign map default during dormancy");
   h->progress.openingVictory=true; h->progress.victories=1;
   require(h->activeQuestGuidanceActive(),"D-7: reactivated after the phase change");
   require(has(h->explorationGoal(),"Next: The Topology of Rain."),"D-7: quest line after reactivation");
   h->progress.defeats=2; require(h->validatedActiveQuest()==-1,"D-7: later defeat invalidates"); }
 // D-8: a manual map destination wins over the pick for the map only;
 // the guidance line still shows the quest.
 { auto h=nextSeal(); visitAll(*h); setLifecycle(*h,3,2); require(h->setActiveQuest(3),"D-8: set");
   h->map.destination=AreaId::PortlandStreet;
   require(h->mapDestinationEffective()==AreaId::PortlandStreet,"D-8: manual destination wins for the map");
   require(has(h->explorationGoal(),"Next: Two Bowls in Winter."),"D-8: guidance still shows the quest");
   h->map.destination=AreaId::Count;
   require(h->mapDestinationEffective()==AreaId::Canal,"D-8: pick fallback once the manual destination clears"); }
 // D-9: unvisited target. The map stays on the current area; the quest
 // line is directed (venue named, first-hop direction, no suppression)
 // and identical whether or not the target area is visited.
 { auto h=nextSeal(); /* default visited: Market only */ setLifecycle(*h,3,2); require(h->setActiveQuest(3),"D-9: set");
   require(h->mapDestinationEffective()==AreaId::Market,"D-9: map on the current area while the target is unvisited");
   const std::string unvisitedLine=h->explorationGoal();
   require(has(unvisitedLine,"Copper Spoon Ramen table"),"D-9: directed line names the venue while unvisited");
   // The Canal is no longer a sealed pocket (Foster Street opens north
   // to Norwich, 4607abd), so the east hop reads plain.
   require(has(unvisitedLine,"Take the east gate") && has(unvisitedLine,"waits just inside"),"D-9: directed line carries the first-hop direction and arrival warning");
   require(lacks(unvisitedLine,"???"),"D-9: directed line is not suppressed");
   h->world.visited|=1u<<static_cast<unsigned>(AreaId::Canal);
   require(h->mapDestinationEffective()==AreaId::Canal,"D-9: map moves to the target once visited");
   require(h->explorationGoal()==unvisitedLine,"D-9: directed line is identical visited or not"); }
 // D-10: no-area fallback at the derivation layer, plus the sweep
 // proving no shipped quest reaches it.
 {
  require(activeEffectiveMapDestination(AreaId::Count,true,AreaId::Count,false,AreaId::Market,AreaId::Canal)==AreaId::Canal,"D-10: no-area pick falls back to the campaign area");
  require(activeEffectiveMapDestination(AreaId::Count,true,AreaId::Count,false,AreaId::Market,AreaId::Count)==AreaId::Count,"D-10: no-area pick with no campaign area is Count");
  require(activeEffectiveMapDestination(AreaId::PortlandStreet,true,AreaId::Canal,true,AreaId::Market,AreaId::Canal)==AreaId::PortlandStreet,"D-10: manual wins at the derivation layer");
  require(activeEffectiveMapDestination(AreaId::Count,false,AreaId::Canal,true,AreaId::Market,AreaId::Canal)==AreaId::Canal,"D-10: ineffective pick falls back to the campaign area");
  require(activeEffectiveMapDestination(AreaId::Count,true,AreaId::Canal,false,AreaId::Market,AreaId::Canal)==AreaId::Market,"D-10: unvisited target falls back to the current area");
  require(composeActiveQuestLine("Solo Bowl","Kuru Kuru counter waits.","")=="Next: Solo Bowl. Kuru Kuru counter waits.","D-10: no-area line carries no direction clause");
  require(composeActiveQuestLine("Solo Bowl","","")=="Next: Solo Bowl.","D-10: empty objective composes cleanly");
  require(composeActiveQuestLine("Solo Bowl","Kuru Kuru counter waits","")=="Next: Solo Bowl. Kuru Kuru counter waits.","D-10: missing sentence end is added");
  require(composeActiveQuestLine("Solo Bowl","Kuru Kuru counter waits!","Take the east gate.")=="Next: Solo Bowl. Kuru Kuru counter waits! Take the east gate.","D-10: exclamation is not doubled");
  auto h=nextSeal(); visitAll(*h);
  for(int q=0;q<kQuestCount;q++) { setLifecycle(*h,q,2); const auto res=resolveActiveQuest(q,inputsOf(*h),&h->bossProgress,false); require(res.resolved.resolved && res.resolved.area!=AreaId::Count,"D-10: every shipped quest resolves with an area"); }
  const auto oor=resolveActiveQuest(24,inputsOf(*h),&h->bossProgress,false);
  require(oor.view.record==nullptr && !oor.resolved.resolved && !oor.areaVisited,"D-10: out-of-range resolution is unresolved");
  require(validateActivePick(ActiveQuestPick{4,0},0,inputsOf(*h))==4,"D-10: validator accepts a valid pick");
  require(validateActivePick(ActiveQuestPick{-1,0},0,inputsOf(*h))==-1,"D-10: validator rejects -1");
  require(validateActivePick(ActiveQuestPick{24,0},0,inputsOf(*h))==-1,"D-10: validator rejects 24");
  require(validateActivePick(ActiveQuestPick{4,0},1,inputsOf(*h))==-1,"D-10: validator rejects a stale generation");
 }
 // D-11: chain quests resolve to Market at every chain step, with the
 // fine stage moving; all 114 stage targets are kNoTarget (the
 // per-stage authoring deferral is pinned, not assumed).
 {
  for(int i=0;i<kQuestStageCount;i++) require(kQuestStages[static_cast<std::size_t>(i)].target.kind==TargetKind::None,"D-11: every stage target is kNoTarget");
  const int chains[3]={13,15,23}; const int branches[3]={2,3,4};
  for(int c=0;c<3;c++) for(int step=0;step<=2;step++) {
   auto h=nextSeal(); visitAll(*h); setLifecycle(*h,chains[c],2);
   h->quests.marks[static_cast<std::size_t>(chains[c])]=static_cast<std::uint8_t>(step);
   h->quests.choices[static_cast<std::size_t>(chains[c])]=0;
   const auto in=inputsOf(*h);
   const auto view=questStageView(chains[c],in);
   const int expectedFine=step>=2?branches[c]:step;
   require(view.fine==expectedFine,"D-11: fine stage moves with the chain step");
   const auto target=questViewTarget(*view.record,view);
   require(target.kind==view.record->defaultTarget.kind && target.table==view.record->defaultTarget.table && target.ref==view.record->defaultTarget.ref && target.side==view.record->defaultTarget.side && std::string(target.key==nullptr?"":target.key)==std::string(view.record->defaultTarget.key==nullptr?"":view.record->defaultTarget.key),"D-11: chain target is the record default at every step");
   const auto res=resolveActiveQuest(chains[c],in,&h->bossProgress,false);
   require(res.resolved.area==AreaId::Market,"D-11: chain resolves to Market at every step");
   require(h->setActiveQuest(chains[c]),"D-11: set chain pick");
   require(h->mapDestinationEffective()==AreaId::Market,"D-11: chain map default is Market at every step");
  }
  // Chain setters drive the same marks the resolver reads. The
  // setters and step readers are free functions in late_night.h,
  // restaurant_quest.h, and competition.h (not QuestLog members).
  { auto h=nextSeal(); setLifecycle(*h,13,2); lateNightSetSawLight(h->quests); require(lateNightChainStep(h->quests)==1,"D-11: late-night setter step 1"); lateNightSetCooked(h->quests); require(lateNightChainStep(h->quests)==2,"D-11: late-night setter step 2"); }
  { auto h=nextSeal(); setLifecycle(*h,15,2); restaurantSetTasted(h->quests); require(restaurantChainStep(h->quests)==1,"D-11: restaurant setter step 1"); restaurantSetEntered(h->quests,false); require(restaurantChainStep(h->quests)==2,"D-11: restaurant setter step 2"); restaurantSetEntered(h->quests,true); require(restaurantChainStep(h->quests)==2,"D-11: restaurant flag bit leaves the step at 2"); require(restaurantEntrySolid(h->quests),"D-11: restaurant solid flag set"); }
  { auto h=nextSeal(); setLifecycle(*h,23,2); competitionSetRegistered(h->quests); require(competitionChainStep(h->quests)==1,"D-11: competition setter step 1"); competitionSetJudged(h->quests,false); require(competitionChainStep(h->quests)==2,"D-11: competition setter step 2"); competitionSetJudged(h->quests,true); require(competitionChainStep(h->quests)==2,"D-11: competition flag bit leaves the step at 2"); require(competitionEarnedPraise(h->quests),"D-11: competition praise flag set"); }
 }
 // D-12: with a pick, the guide head shows the quest line and the
 // story line is suppressed; without a pick the due story line shows.
 // During Recovery dormancy the story line stays (the campaign path
 // is exactly as today).
 {
  auto dueStory=[]() { auto h=nextSeal(); h->world.exploring=true; setLifecycle(*h,4,2); h->story.visits=4; setLifecycle(*h,0,2); return h; };
  { auto h=dueStory(); const std::string guide=h->explorationGuideText(1); require(has(guide,"Story quest: The Topology of Rain"),"D-12: due story line shows with no pick"); }
  { auto h=dueStory(); require(h->setActiveQuest(0),"D-12: set other quest"); const std::string guide=h->explorationGuideText(1); require(has(guide,"Next: Solo Bowl."),"D-12: quest line shows with a pick"); require(lacks(guide,"Story quest:"),"D-12: story line suppressed with a pick"); }
  { auto h=dueStory(); require(h->setActiveQuest(4),"D-12: set the due quest itself"); const std::string guide=h->explorationGuideText(1); require(has(guide,"Next: The Topology of Rain."),"D-12: due quest line shows as the active line"); require(lacks(guide,"Story quest:"),"D-12: story line suppressed when its own quest is picked"); }
  { auto h=std::make_unique<Session>(); h->progress.defeats=1; h->world.exploring=true; setLifecycle(*h,4,2); h->story.visits=4; setLifecycle(*h,0,2); require(h->setActiveQuest(0),"D-12: set during Recovery");
    const std::string guide=h->explorationGuideText(1); require(has(guide,"The errand: cook the #812 at Miss Ramen"),"D-12: errand line during dormancy"); require(has(guide,"Story quest: The Topology of Rain"),"D-12: story line stays during Recovery dormancy"); }
  { auto neverPicked=dueStory(); auto clearedPick=dueStory(); require(clearedPick->setActiveQuest(0),"D-12 cleared: set"); clearedPick->clearActiveQuest();
    const std::string clearedGuide=clearedPick->explorationGuideText(1); const std::string freshGuide=neverPicked->explorationGuideText(1);
    require(clearedGuide==freshGuide,"D-12 cleared: guide equals the never-picked guide");
    require(has(clearedGuide,"Story quest: The Topology of Rain"),"D-12 cleared: story line present after clear");
    require(lacks(clearedGuide,"Next: Solo Bowl."),"D-12 cleared: quest line absent after clear"); }
 }
 // D-13: setter during Recovery, undiscovered rejection, last pick wins.
 { auto h=std::make_unique<Session>(); h->progress.defeats=1; setLifecycle(*h,4,2); require(h->setActiveQuest(4),"D-13: setter accepts during Recovery"); require(h->validatedActiveQuest()==4,"D-13: Recovery pick validates"); }
 { auto h=nextSeal(); require(!h->setActiveQuest(5),"D-13: undiscovered rejected"); }
 { auto h=nextSeal(); visitAll(*h); setLifecycle(*h,4,2); setLifecycle(*h,0,2);
   require(h->setActiveQuest(4),"D-13: first pick"); require(h->setActiveQuest(0),"D-13: second pick");
   require(h->validatedActiveQuest()==0,"D-13: last pick wins");
   require(has(h->explorationGoal(),"Next: Solo Bowl."),"D-13: guidance follows the last pick");
   require(h->setActiveQuest(4),"D-13: third pick"); require(h->validatedActiveQuest()==4,"D-13: last pick wins again"); }
 // D-14 (G-1 Ruling 1): the Confirm-toggle. Confirm on the
 // already-picked entry clears the pick; Confirm again re-picks it;
 // toggling to a different quest switches the pick; invalid toggles
 // reject and leave the pick untouched; a dormant Recovery pick
 // toggles clear; a defeat-stale pick does not toggle clear, Confirm
 // re-picks it fresh. And the hard constraint, pinned: setActiveQuest
 // itself is NEVER a toggle, so the Map bridge (which calls the
 // setter) can never clear the pick it just set.
 {
  auto dueStory=[]() { auto h=nextSeal(); h->world.exploring=true; setLifecycle(*h,4,2); h->story.visits=4; setLifecycle(*h,0,2); return h; };
  { auto h=dueStory(); require(h->setActiveQuest(0),"D-14: set quest 0");
    require(has(h->explorationGuideText(1),"Next: Solo Bowl."),"D-14: quest line shows after set");
    require(lacks(h->explorationGuideText(1),"Story quest:"),"D-14: story line suppressed after set");
    require(h->toggleActiveQuest(0),"D-14: toggle the picked quest clears it");
    require(h->validatedActiveQuest()==-1,"D-14: pick cleared by the toggle");
    require(h->explorationGoal()=="Next: A seal holder waits in the Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","D-14: campaign line returns after clear");
    const std::string guide=h->explorationGuideText(1);
    require(has(guide,"Story quest: The Topology of Rain"),"D-14: story line returns after clear");
    require(lacks(guide,"Next: Solo Bowl."),"D-14: quest line absent after clear");
    require(h->toggleActiveQuest(0),"D-14: toggle again re-picks it");
    require(h->validatedActiveQuest()==0,"D-14: re-picked by the second toggle");
    require(has(h->explorationGoal(),"Next: Solo Bowl."),"D-14: quest line returns after re-pick"); }
  { auto h=dueStory(); require(h->setActiveQuest(0),"D-14 switch: set quest 0");
    setLifecycle(*h,3,2); require(h->toggleActiveQuest(3),"D-14 switch: toggle to quest 3 switches the pick");
    require(h->validatedActiveQuest()==3,"D-14 switch: pick is now quest 3");
    require(has(h->explorationGoal(),"Next: Two Bowls in Winter."),"D-14 switch: guidance follows the switched pick");
    require(lacks(h->explorationGoal(),"Next: Solo Bowl."),"D-14 switch: old quest line gone"); }
  { auto h=dueStory(); require(h->setActiveQuest(0),"D-14 reject: set quest 0");
    require(!h->toggleActiveQuest(24),"D-14 reject: out-of-range toggle fails");
    require(!h->toggleActiveQuest(5),"D-14 reject: undiscovered toggle fails");
    require(h->validatedActiveQuest()==0,"D-14 reject: pick unchanged after rejected toggles");
    require(h->quests.complete(4,1),"D-14 reject: complete quest 4");
    require(!h->toggleActiveQuest(4),"D-14 reject: completed toggle fails");
    require(h->validatedActiveQuest()==0,"D-14 reject: pick unchanged after completed toggle"); }
  { auto h=std::make_unique<Session>(); h->progress.defeats=1; setLifecycle(*h,4,2);
    require(h->setActiveQuest(4),"D-14 dormant: set during Recovery");
    require(h->toggleActiveQuest(4),"D-14 dormant: toggle clears the dormant pick");
    require(h->validatedActiveQuest()==-1,"D-14 dormant: pick cleared");
    h->progress.openingVictory=true; h->progress.victories=1;
    require(h->explorationGoal()=="Next: A seal holder waits in the Canal District. Seals 0/14. Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave.","D-14 dormant: campaign line after the phase change, no quest line"); }
  { auto h=nextSeal(); setLifecycle(*h,4,2);
    require(h->setActiveQuest(4),"D-14 setter-not-toggle: first set");
    require(h->setActiveQuest(4),"D-14 setter-not-toggle: second set of the same quest still succeeds");
    require(h->validatedActiveQuest()==4,"D-14 setter-not-toggle: pick survives the repeated setter call");
    require(has(h->explorationGoal(),"Next: The Topology of Rain."),"D-14 setter-not-toggle: quest line still shows"); }
  { auto h=nextSeal(); h->progress.defeats=0; setLifecycle(*h,4,2);
    require(h->setActiveQuest(4),"D-14 defeat-stale: set quest 4");
    require(h->validatedActiveQuest()==4,"D-14 defeat-stale: pick valid at the same generation");
    h->progress.defeats=1;
    require(h->validatedActiveQuest()==-1,"D-14 defeat-stale: defeat invalidates the pick");
    require(h->toggleActiveQuest(4),"D-14 defeat-stale: toggle re-picks the stale quest");
    require(h->validatedActiveQuest()==4,"D-14 defeat-stale: pick re-picked by the toggle");
    require(has(h->explorationGoal(),"Next: The Topology of Rain."),"D-14 defeat-stale: quest line shows after re-pick"); }
 }
 // Clear leaves the generation stale but the pick gone; a stale
 // generation can never re-validate a cleared pick.
 { auto h=nextSeal(); setLifecycle(*h,4,2); require(h->setActiveQuest(4),"clear: set"); h->clearActiveQuest(); require(h->validatedActiveQuest()==-1,"clear: cleared"); require(h->activeQuestPick==-1,"clear: field is -1"); }
 std::cout<<"r2_active: "<<checks<<" checks passed\n";
 return 0;
}
