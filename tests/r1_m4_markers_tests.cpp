// R1 M4 Change 2: the story-quest guidance line and quest markers
// on the map. This file pins the ONLY two pin-literal changes M4
// authorizes, both explicitly specified by the design:
//
// (1) The story guidance line (design 3.3): when the party stands in
// a story quest's trigger area and the quest is at its branch or has
// a current beat, the guide shows ONE line naming the quest and its
// current stage objective. Condition evidence: the condition matrix
// below (trigger area, branch, beat thresholds, lifecycle gates,
// kind gate, one-line rule, not-exploring absence). Option A reads
// "unviewed beat" as a current beat (no seen ledger persists;
// design L1); the threshold boundary tests pin that reading.
//
// (2) Map quest-marker lines (design 3.2): each active quest with a
// resolvable, discovered target contributes one marker line under
// its area. The full-map literal below documents the single added
// line in a fresh world; every other map expectation is an
// additive-only equivalence against the unmarked map, so no M0 map
// literal is re-baselined here. Markers in unvisited areas are
// suppressed, never question-marked.
//
// No other pin literal changes in M4. The M0 files are untouched,
// replay hashes, checksum, story text, modal behavior, and save
// bytes are pinned by the existing suites and must stay identical.
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/quest_markers.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
static std::vector<std::string> linesOf(const std::string& s) {
 std::vector<std::string> lines; std::size_t start=0;
 while(true) { const auto nl=s.find('\n',start); if(nl==std::string::npos) { if(start<s.size()) lines.push_back(s.substr(start)); break; } lines.push_back(s.substr(start,nl-start)); start=nl+1; }
 return lines;
}
static int countPrefix(const std::vector<std::string>& lines,const char* prefix) { int n=0; for(const auto& l:lines) if(l.rfind(prefix,0)==0) n++; return n; }
static std::string firstPrefix(const std::vector<std::string>& lines,const char* prefix) { for(const auto& l:lines) if(l.rfind(prefix,0)==0) return l; return ""; }
// Session is large; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void setStage(QuestLog& log,int quest,int stage) { log.stages[static_cast<std::size_t>(quest)]=static_cast<std::uint8_t>(stage); }
static std::string storyLineOf(Session& s,unsigned presence=15) { return firstPrefix(linesOf(s.explorationGuideText(presence)),"Story quest:"); }
static int storyLineCount(Session& s,unsigned presence=15) { return countPrefix(linesOf(s.explorationGuideText(presence)),"Story quest:"); }
int main() {
 // --- Story line condition matrix, through the guide. ---
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market);
   require(storyLineCount(s)==0,"m4 story: fresh session shows no story line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,2); s.story.visits=0;
   require(storyLineCount(s)==0,"m4 story: active quest below its first beat shows no line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,2); s.story.visits=3;
   require(storyLineCount(s)==0,"m4 story: one visit below the beat threshold shows no line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,2); s.story.visits=4;
   require(storyLineOf(s)=="Story quest: The Topology of Rain. The mathematician predicts rain. Hear the model, check the log, and decide what to say.","m4 story: first beat reached shows the exact line");
   require(storyLineCount(s)==1,"m4 story: exactly one line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,2); s.story.visits=5;
   require(storyLineCount(s)==1,"m4 story: second beat reached shows the line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,2); s.story.visits=6;
   require(storyLineOf(s)=="Story quest: The Topology of Rain. The mathematician predicts rain. Hear the model, check the log, and decide what to say. A choice is waiting.","m4 story: at the branch the objective names the waiting choice"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,3); s.quests.endings[4]=3; s.story.visits=6;
   require(storyLineCount(s)==0,"m4 story: completed quest shows no line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,1); s.story.visits=6;
   require(storyLineCount(s)==0,"m4 story: discovered-only quest shows no line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Canal); setStage(s.quests,4,2); s.story.visits=4;
   require(storyLineCount(s)==0,"m4 story: outside the trigger area shows no line"); }
 { HEAP_SESSION(s); setStage(s.quests,4,2); s.story.visits=4;
   require(lacks(s.explorationGuideText(15),"Story quest:"),"m4 story: not exploring shows no line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,2); setStage(s.quests,5,2); s.story.visits=9;
   require(storyLineCount(s)==1,"m4 story: two due quests still show one line");
   require(storyLineOf(s)=="Story quest: The Topology of Rain. The mathematician predicts rain. Hear the model, check the log, and decide what to say. A choice is waiting.","m4 story: the first due quest in registry order wins");
   require(lacks(s.explorationGuideText(15),"The Last Noodle"),"m4 story: the second due quest is not named"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,1,2); s.story.visits=4;
   require(storyLineCount(s)==0,"m4 story: hand-built quests never qualify"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,7,2); s.story.visits=1;
   require(storyLineOf(s)=="Story quest: The Perfect Pressure. The engineers have modeled the optimal ramen. Taste it and decide what the model is missing.","m4 story: quest 7 shows its line with no challenge interaction"); }
 // Market-clock quest: the Market visit count is the clock, and the
 // counter visit count must not substitute for it.
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,12,2); s.story.visits=100; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=0;
   require(storyLineCount(s)==0,"m4 story: Market quest ignores the counter clock"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,12,2); s.world.visits[static_cast<std::size_t>(AreaId::Market)]=1;
   require(storyLineOf(s)=="Story quest: The Alleyway Chairman. The cat watches the Market's side door. Take a saucer from the regulars' crate and get it there without the cat seeing you move.","m4 story: Market quest shows its line on Market visits"); }
 // Chain quest 15: intermediate steps follow the beat rule, the
 // final step is the branch.
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,15,2); s.quests.marks[15]=static_cast<std::uint8_t>(1); s.story.visits=0;
   require(storyLineCount(s)==0,"m4 story: chain step below its beat threshold shows no line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,15,2); s.quests.marks[15]=static_cast<std::uint8_t>(0); s.story.visits=16;
   require(storyLineOf(s)=="Story quest: The Ramen That Saved the Restaurant. The struggling restaurant is doing the math on a napkin. Taste the food, help with the competition, and see how it ends.","m4 story: chain entry beat shows the line"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,15,2); s.quests.marks[15]=static_cast<std::uint8_t>(2); s.story.visits=0;
   require(storyLineCount(s)==1,"m4 story: chain final step is the branch and shows the line"); }
 // Placement: directly after the campaign objective line.
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); s.progress.openingVictory=true; s.progress.victories=1; setStage(s.quests,4,2); s.story.visits=4;
   const auto lines=linesOf(s.explorationGuideText(15));
   require(lines.size()>=2,"m4 story: guide has a head");
   // Guide head is sentence-per-line (text depth 2): the objective
   // sentences lead, in order, then the story line directly after.
   require(lines.size()>=6,"m4 story: guide carries objective sentences plus story line");
   require(lines[0]=="Next: A seal holder waits in Canal District." && lines[1]=="Seals 0/14." && lines[2]=="Take the east gate." && lines[3]=="A boss waits just inside; the house challenge is optional, no seal hangs on it." && lines[4]=="Press Square to return to the Market if you need to leave.","m4 story: the objective sentences stay first (wayfinding re-pin: the east hop warns of the pocket)");
   require(lines[5]=="Story quest: The Topology of Rain. The mathematician predicts rain. Hear the model, check the log, and decide what to say.","m4 story: the story line rides directly after the objective"); }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market); setStage(s.quests,4,2); s.story.visits=4;
   const auto lines=linesOf(s.explorationGuideText(15));
   require(lines.size()>=2 && lines[0]=="Next: Fight.","m4 story: the opening line heads the guide (Batch E: None yields the fight line)");
   require(lines[1]=="Story quest: The Topology of Rain. The mathematician predicts rain. Hear the model, check the log, and decide what to say.","m4 story: the story line rides directly after the objective"); }
 // --- The due predicate, directly. ---
 { const QuestRecord* rec=questRecord(4);
   const QuestStageDef* beat=questStage(*rec,0);
   QuestStageView v{4,2,0,rec,beat,false,false};
   require(!storyQuestLineDue(*rec,v,3,AreaId::Market),"m4 predicate: below the threshold");
   require(storyQuestLineDue(*rec,v,4,AreaId::Market),"m4 predicate: at the threshold");
   require(!storyQuestLineDue(*rec,v,4,AreaId::Canal),"m4 predicate: wrong area");
   v.lifecycle=1; require(!storyQuestLineDue(*rec,v,4,AreaId::Market),"m4 predicate: discovered only");
   v.lifecycle=3; require(!storyQuestLineDue(*rec,v,4,AreaId::Market),"m4 predicate: completed");
   v.lifecycle=2; v.fine=2; v.stage=questStage(*rec,2); v.branchPending=true;
   require(storyQuestLineDue(*rec,v,0,AreaId::Market),"m4 predicate: branch pending needs no beat");
   const QuestRecord* hand=questRecord(0);
   QuestStageView hv{0,2,0,hand,questStage(*hand,0),false,false};
   require(!storyQuestLineDue(*hand,hv,100,AreaId::Market),"m4 predicate: hand-built kind excluded");
   require(questTriggerArea(*rec)==AreaId::Market && questTriggerArea(*questRecord(3))==AreaId::Count,"m4 predicate: trigger areas");
 }
 // --- Objective and target helpers. ---
 { const QuestRecord* rec=questRecord(4);
   QuestStageView v{4,2,0,rec,questStage(*rec,0),false,false};
   ResolvedTarget r; r.resolved=true; r.name="The mathematician"; r.marker="[person]";
   require(questObjectiveText(*rec,v,r)=="The mathematician predicts rain. Hear the model, check the log, and decide what to say.","m4 objective: template filled from the resolved name");
   require(questViewTarget(*rec,v).kind==TargetKind::Npc,"m4 target: stage without override uses the default");
   const QuestStageDef overrideStage{"Label","Text","Meet {target} at dawn.",QuestTarget{TargetKind::Place,0,static_cast<int>(AreaId::Canal),0,nullptr},"",StageAdvance::Visit,0,0,0};
   QuestStageView ov{4,2,0,rec,&overrideStage,false,false};
   require(questViewTarget(*rec,ov).kind==TargetKind::Place,"m4 target: stage override wins");
   require(questObjectiveText(*rec,ov,r)=="Meet The mathematician at dawn.","m4 objective: stage text wins over the template");
   QuestRecord blank=*rec; blank.objectiveTemplate="";
   require(questMarkerText(blank,v,r).empty(),"m4 marker: empty objective yields no marker");
 }
 // --- Marker eligibility, synthetically (no marker without a referent). ---
 { const QuestRecord* rec=questRecord(4);
   QuestStageView v{4,2,0,rec,questStage(*rec,0),false,false};
   ResolvedTarget r; r.resolved=true; r.area=AreaId::Market; r.marker="[person]"; r.name="The mathematician";
   require(questMarkerEligible(v,r,true),"m4 eligible: active, resolved, discovered, visited");
   require(!questMarkerEligible(v,r,false),"m4 eligible: unvisited area suppresses");
   r.gated=true; require(!questMarkerEligible(v,r,true),"m4 eligible: gated resolution suppresses");
   r.gated=false; r.resolved=false; require(!questMarkerEligible(v,r,true),"m4 eligible: unresolved suppresses");
   r.resolved=true; r.area=AreaId::Count; require(!questMarkerEligible(v,r,true),"m4 eligible: no area suppresses");
   r.area=AreaId::Market; v.lifecycle=1; require(!questMarkerEligible(v,r,true),"m4 eligible: discovered only");
   v.lifecycle=3; require(!questMarkerEligible(v,r,true),"m4 eligible: completed");
   v.lifecycle=0; require(!questMarkerEligible(v,r,true),"m4 eligible: undiscovered");
   v.lifecycle=2; r.marker="[boss]"; r.gated=true;
   require(!questMarkerEligible(v,r,true),"m4 eligible: undiscovered boss target suppresses");
   r.gated=false;
   require(questMarkerEligible(v,r,true),"m4 eligible: discovered boss target would show");
   require(questMarkerText(*rec,v,r)=="[boss] The Topology of Rain: The mathematician predicts rain. Hear the model, check the log, and decide what to say.","m4 marker: shape plus title plus objective");
 }
 // --- Markers from real records. ---
 { QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
   require(questMapMarkers(in,&bosses).empty(),"m4 markers: fresh log yields none");
   setStage(log,0,2);
   const auto one=questMapMarkers(in,&bosses);
   require(one.size()==1u,"m4 markers: one active quest yields one marker");
   require(one[0].area==AreaId::Market,"m4 markers: the counter venue sits in the Market");
   require(one[0].line=="[place] Solo Bowl: Kuru Kuru counter is where the two-bowl order repeats. Keep coming back and watch what changes.","m4 markers: exact venue marker line");
   setStage(log,0,1);
   require(questMapMarkers(in,&bosses).empty(),"m4 markers: discovered only yields none");
   setStage(log,0,3); log.endings[0]=3;
   require(questMapMarkers(in,&bosses).empty(),"m4 markers: completed yields none");
 }
 { QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
   setStage(log,1,2); setStage(log,2,2); setStage(log,4,2);
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
   const auto markers=questMapMarkers(in,&bosses);
   require(markers.size()==3u,"m4 markers: three active quests yield three markers");
   require(markers[0].line=="[place] The Right Ramen: Kuru Kuru counter is where the customer compares portions. Keep coming back and watch the cat find its place.","m4 markers: hand-built venue marker");
   require(markers[1].line=="[place] The Soft Soul: Worcester Public Market entrance is where the reading happens. Hear the prediction and let it stand unexplained.","m4 markers: entrance venue marker");
   require(markers[2].line=="[person] The Topology of Rain: The mathematician predicts rain. Hear the model, check the log, and decide what to say.","m4 markers: legacy person marker");
   for(const auto& m:markers) require(lacks(m.line,"{target}"),"m4 markers: every template is filled");
 }
 // Unvisited suppression: the Canal quest stays hidden until the
 // Canal is visited, then appears under its own area.
 { QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
   setStage(log,3,2);
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
   require(questMapMarkers(in,&bosses).empty(),"m4 markers: target in an unvisited area is suppressed");
   world.visited|=1u<<static_cast<unsigned>(AreaId::Canal);
   const auto markers=questMapMarkers(in,&bosses);
   require(markers.size()==1u && markers[0].area==AreaId::Canal,"m4 markers: visited target appears under the Canal");
   require(markers[0].line=="[place] Two Bowls in Winter: Copper Spoon Ramen table is where the story unfolds across the seasons. Keep returning and follow the moments as they come.","m4 markers: exact Canal marker line");
 }
 // All 24 active: registry order, every template filled, and the
 // unvisited-area quest suppressed when only the Market is visited.
 { QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
   for(int q=0;q<kQuestCount;q++) setStage(log,q,2);
   narrative.visits=100; world.visits[static_cast<std::size_t>(AreaId::Market)]=100;
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
   const auto marketOnly=questMapMarkers(in,&bosses);
   require(marketOnly.size()==23u,"m4 markers: all active with Market only visited yields 23");
   for(const auto& m:marketOnly) require(lacks(m.line,"Two Bowls in Winter"),"m4 markers: the Canal quest is the suppressed one");
   world.visited=0x3FFu;
   const auto all=questMapMarkers(in,&bosses);
   require(all.size()==24u,"m4 markers: all active with all visited yields 24");
   for(std::size_t i=0;i<all.size();i++) {
    require(has(all[i].line,std::string(kQuestRecords[i].title)+":"),"m4 markers: registry order");
    require(lacks(all[i].line,"{target}"),"m4 markers: all templates filled");
    require(lacks(all[i].line,"???"),"m4 markers: no question-marked marker");
    require(all[i].line.rfind("[",0)==0,"m4 markers: shape leads every line");
   }
 }
 // --- Map integration: placement, additive-only, defense in depth. ---
 { HEAP_SESSION(s); setStage(s.quests,0,2);
   const QuestDerivationInputs in{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
   const auto markers=questMapMarkers(in,&s.bossProgress);
   require(mapText(s.world,s.bossProgress,AreaId::Count,nullptr,&markers)=="WORLD MAP (no fast travel; walk or scooter)\nSeals: 0/14. Defeat the seal holders to open the final Golden Chicken rematch.\nExplored: 1/12 areas; ??? rows are still to find.\nLegend: > you are here. (destination) mark. [ACTIVE] pick. [door] restaurant entrance.\nBosses: (seal) counts to 14; (optional) no seal; (rematch) final.\nSchematic: cube you; frame destination; spike challenge; slab beaten; post site.\nOwner D-pad left/right: pick visited destination. Owner Map/Dodge: close.\n  ??? (unvisited)\n  ??? (unvisited)\n> Worcester Public Market - Green Street food hall\n    [place] Solo Bowl: Kuru Kuru counter is where the two-bowl order repeats. Keep coming back and watch what changes.\n    [door] Kuru Kuru Ramen Counter - Foundational ramen counter, centre stall, north wall.\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n  ??? (unvisited)\n","m4 map: one added marker line under the Market, everything else identical");
 }
 { DistrictWorld w; w.visited=0x3FFu; w.area=AreaId::Canal; BossProgress p;
   auto setBoss=[&](BossId id,bool discovered,bool defeated) { auto& r=p.bosses[static_cast<std::size_t>(id)]; r.discovered=discovered; if(defeated) { r.encountered=true; r.defeated=true; r.bestPhase=1; } };
   setBoss(BossId::KettleWarden,true,true); setBoss(BossId::CensusHen,true,false); setBoss(BossId::GoldenChicken,true,false);
   QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter;
   setStage(log,0,2); setStage(log,3,2); setStage(log,4,2);
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,w};
   const auto markers=questMapMarkers(in,&p);
   const std::string with=mapText(w,p,AreaId::Count,nullptr,&markers);
   const std::string without=mapText(w,p);
   std::string filtered;
   for(const auto& line:linesOf(with)) if(line.rfind("    [",0)!=0 || line.rfind("    [door]",0)==0) { filtered+=line; filtered+="\n"; }
   require(filtered==without,"m4 map: markers are purely additive; boss lines and layout unchanged");
   require(has(with,"The Kettle Warden (seal beaten)") && has(with,"The Census Hen (seal challenge) - west gate") && has(with,"The Golden Chicken (rematch; opens at 14 seals)"),"m4 map: boss lines intact beside markers");
   require(has(with,"[place] Solo Bowl:") && has(with,"[place] Two Bowls in Winter:") && has(with,"[person] The Topology of Rain:"),"m4 map: all three markers present");
   const std::string noMarkers=mapText(w,p,AreaId::Count,nullptr,nullptr);
   require(noMarkers==without,"m4 map: null marker list equals the old call");
   const std::vector<MapQuestMarker> empty;
   require(mapText(w,p,AreaId::Count,nullptr,&empty)==without,"m4 map: empty marker list equals the old call");
 }
 { DistrictWorld w; BossProgress p;
   const std::vector<MapQuestMarker> stray{{AreaId::Canal,"[place] Fake: nothing"}};
   require(lacks(mapText(w,p,AreaId::Count,nullptr,&stray),"Fake"),"m4 map: a marker for an unvisited area never prints");
 }
 { QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
   for(int q=0;q<kQuestCount;q++) setStage(log,q,2);
   world.visited=0x3FFu; world.area=AreaId::Market;
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
   const auto markers=questMapMarkers(in,&bosses);
   const std::string with=mapText(world,bosses,AreaId::Count,nullptr,&markers);
   const std::string without=mapText(world,bosses);
   require(linesOf(with).size()==linesOf(without).size()+24u,"m4 map: 24 markers add exactly 24 lines");
   std::size_t longest=0;
   for(const auto& line:linesOf(with)) longest=std::max(longest,line.size());
   require(longest<=400u,"m4 map: no marker line exceeds the 400-char HUD bound");
 }
 // --- C2 sweep over the new outputs: no boss name may leak. ---
 { for(int q=0;q<kQuestCount;q++) for(unsigned visited:{1u,0x3FFu}) {
    QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
    setStage(log,q,2); narrative.visits=100; world.visits[static_cast<std::size_t>(AreaId::Market)]=100; world.visited=visited; world.area=AreaId::Market;
    const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
    const std::string line=storyQuestGuidanceLine(in,&bosses,AreaId::Market);
    require(!questTextNamesBoss(line.c_str()),"m4 c2: story line names no boss");
    for(const auto& m:questMapMarkers(in,&bosses)) require(!questTextNamesBoss(m.line.c_str()),"m4 c2: marker line names no boss");
   }
 }
 { HEAP_SESSION(s); exploreIn(s,AreaId::Market);
   for(int q=0;q<kQuestCount;q++) setStage(s.quests,q,2);
   s.story.visits=100; s.world.visits[static_cast<std::size_t>(AreaId::Market)]=100;
   require(storyLineCount(s)==1,"m4 c2: all quests active still shows one story line");
   require(!questTextNamesBoss(storyLineOf(s).c_str()),"m4 c2: guide story line names no boss");
   require(lacks(storyLineOf(s),"???"),"m4 c2: guide story line never question-marks");
 }
 // --- F1: the Recovery campaign marker. Derived by Session and
 // passed in; same visited-area eligibility as quest markers.
 { HEAP_SESSION(s); s.progress.defeats=1;
   require(s.recoveryObjectiveActive(),"f1: Recovery active after a defeat");
   require(s.recoveryObjectiveShort()=="Cook the #812 at Miss Ramen","f1: short objective names the tour");
   s.missInterior.sequenceComplete=true;
   require(s.recoveryObjectiveShort()=="Prepare at the Market counter for the rematch","f1: short objective follows the errand state");
 }
 { QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
   world.visited=1u<<static_cast<unsigned>(AreaId::SouthbridgeStreet); world.area=AreaId::Market;
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
   const auto markers=questMapMarkers(in,&bosses,-1,AreaId::SouthbridgeStreet,"Cook the #812 at Miss Ramen");
   require(markers.size()==1 && markers[0].area==AreaId::SouthbridgeStreet && markers[0].line=="* The errand: Cook the #812 at Miss Ramen","f1: Recovery marker resolves to the errand objective");
   world.visited=1u<<static_cast<unsigned>(AreaId::Market);
   const QuestDerivationInputs in2{log,narrative,hospital,fortune,winter,world};
   require(questMapMarkers(in2,&bosses,-1,AreaId::SouthbridgeStreet,"Cook the #812 at Miss Ramen").empty(),"f1: Recovery marker suppressed for an unvisited area");
   require(questMapMarkers(in,&bosses).empty(),"f1: default call stays byte-identical (no Recovery marker)");
 }
 std::cout<<"r1_m4_markers: "<<checks<<" checks passed\n";
 return 0;
}
