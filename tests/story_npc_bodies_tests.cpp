// Story-quest NPC world bodies, mandatory-spine subset (Boss
// 2026-12-15): the first four quests in kStoryQuestOrder (7, 6, 4,
// 5) have a standing body at a counter-adjacent Market table.
// Pins: 4 of 20 denominator and subset identity, placement
// clearance against live roster/walk-up/trigger positions, talk
// lines derived from story state (undiscovered / active beat /
// branch pending / complete), talk mutating nothing (quest log,
// choices, counter clock), prompt/routing agreement including the
// roster overlap lens, and companion exclusion.
#include <array>
#include <cmath>
#include <bit>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/complete_game_cohesion.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static float dist2(float ax,float az,float bx,float bz) { const float dx=ax-bx,dz=az-bz; return dx*dx+dz*dz; }
static void exploreMarket(Session& s,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=AreaId::Market;
 s.world.gateCooldown=0;
 s.clock.minuteOfDay=720; // noon: Mara, Okafor, Silas, Geno present
 s.step(idle(),presence);
 s.step(idle(),presence);
}
static void pressInteract(Session& s,unsigned player=0,unsigned presence=1) {
 Inputs in=idle(); in[player].interact=true; s.step(in,presence);
 s.step(idle(),presence);
}
struct LogSnapshot {
 std::array<std::uint8_t,kQuestCount> stages,endings,choices,marks,chosenAt;
 unsigned achievements; int visits;
 bool operator==(const LogSnapshot& o) const {
  return stages==o.stages && endings==o.endings && choices==o.choices && marks==o.marks
   && chosenAt==o.chosenAt && achievements==o.achievements && visits==o.visits;
 }
};
static LogSnapshot snap(const Session& s) {
 return {s.quests.stages,s.quests.endings,s.quests.choices,s.quests.marks,s.quests.chosenAt,
         s.quests.achievements,s.story.visits};
}
int main() {
 // Subset identity: exactly the first four of kStoryQuestOrder,
 // 4 of the 20 story quests, all Counter-trigger legacy givers.
 require(kStoryNpcBodyCount==4,"four bodies");
 require(static_cast<int>(kStoryQuestOrder.size())==20,"20 story quests denominator");
 for(int i=0;i<kStoryNpcBodyCount;i++) {
  const auto& body=kStoryNpcBodies[static_cast<std::size_t>(i)];
  require(body.quest==kStoryQuestOrder[static_cast<std::size_t>(i)],"body is spine quest in order");
  const QuestRecord* rec=questRecord(body.quest);
  require(rec!=nullptr && rec->kind==QuestKind::Story,"story quest record");
  require(rec->trigger==QuestTrigger::Counter,"counter trigger stays counter");
  require(rec->defaultTarget.kind==TargetKind::Npc && rec->defaultTarget.table==4,"legacy string giver");
  require(body.ambient!=nullptr && body.ambient[0]!=0,"ambient line authored");
  require(body.closing!=nullptr && body.closing[0]!=0,"closing line authored");
 }
 // The other 16 have no body.
 for(int i=kStoryNpcBodyCount;i<20;i++)
  for(const auto& body:kStoryNpcBodies)
   require(body.quest!=kStoryQuestOrder[static_cast<std::size_t>(i)],"non-spine quest has no body");

 // Placement clearance against live positions: every Market
 // roster NPC, every Market walk-up spot, and the named Market
 // triggers, all more than the 2.0 talk radius away.
 for(const auto& body:kStoryNpcBodies) {
  require(nearestStoryNpcBody(AreaId::Market,body.x,body.z)>=0,"near at own table");
  require(nearestStoryNpcBody(AreaId::Canal,body.x,body.z)==-1,"area scoped to Market");
  require(!(std::abs(body.x)<2.95f && body.z<-8.38f),"outside counter AABB");
  for(int k=0;k<kNpcCount;k++) {
   const auto& def=kNpcDefs[static_cast<std::size_t>(k)];
   if(def.area!=AreaId::Market) continue;
   require(dist2(body.x,body.z,def.x,def.z)>4.f,"clear of Market roster");
  }
  for(int sIdx=0;sIdx<kWalkupSpeakerCount;sIdx++) {
   const auto& spot=kWalkupSpots[static_cast<std::size_t>(sIdx)];
   if(spot.area!=AreaId::Market) continue;
   require(dist2(body.x,body.z,spot.x,spot.z)>4.f,"clear of Market walk-ups");
  }
  require(dist2(body.x,body.z,kGoldenRematchX,kGoldenRematchZ)>4.f,"clear of Golden rematch");
  require(dist2(body.x,body.z,kSitInX,kSitInZ)>4.f,"clear of sit-in ring");
  require(dist2(body.x,body.z,kAjitamaBoothX,kAjitamaBoothZ)>4.f,"clear of ajitama booth");
  require(dist2(body.x,body.z,kSparringMatX,kSparringMatZ)>4.f,"clear of sparring mat");
  require(dist2(body.x,body.z,kMarketCookX,kMarketCookZ)>4.f,"clear of cook");
  require(dist2(body.x,body.z,kMarketCustomerX,kMarketCustomerZ)>4.f,"clear of story customer");
  require(dist2(body.x,body.z,kMarketRegularX,kMarketRegularZ)>4.f,"clear of regular");
  require(dist2(body.x,body.z,kChairmanCrateX,kChairmanCrateZ)>4.f,"clear of chairman crate");
  require(dist2(body.x,body.z,kMarketFrontDoorX,kMarketFrontDoorZ)>4.f,"clear of front door");
  for(const auto& gate:std::array<std::pair<float,float>,4>{{{-6.f,0.f},{6.f,0.f},{0.f,8.78f},{0.f,-8.78f}}})
   require(dist2(body.x,body.z,gate.first,gate.second)>4.f,"clear of gates");
  for(const auto& other:kStoryNpcBodies) {
   if(&other==&body) continue;
   require(dist2(body.x,body.z,other.x,other.z)>4.f,"clear of other bodies");
  }
 }

 // Talk text derivation, pure over (log, clock): all four states
 // for every body, and no mutation of the log it reads.
 for(int i=0;i<kStoryNpcBodyCount;i++) {
  const auto& body=kStoryNpcBodies[static_cast<std::size_t>(i)];
  const QuestRecord* rec=questRecord(body.quest);
  const int branchClock=storyBranchClock(body.quest);
  require(branchClock>1,"branch clock derived");
  QuestLog log;
  const QuestLog pristine=log;
  // Undiscovered: ambient, no quest title claim.
  std::string text=storyNpcBodyTalkText(i,log,0);
  require(has(text,body.ambient),"undiscovered ambient line");
  require(!has(text,rec->title),"undiscovered names no quest");
  // Active before the first beat lands: still ambient.
  log.discover(body.quest); log.activate(body.quest);
  text=storyNpcBodyTalkText(i,log,0);
  require(has(text,body.ambient),"active pre-beat ambient");
  // Active at the first beat: the beat verbatim plus counter pointer.
  int firstBeat=-1; const char* firstBeatText=nullptr;
  for(int sIdx=0;sIdx<rec->stageCount;sIdx++) {
   const QuestStageDef* stage=questStage(*rec,sIdx);
   if(stage!=nullptr && stage->advanceKind==StageAdvance::Visit) { firstBeat=stage->advanceParam; firstBeatText=stage->text; break; }
  }
  require(firstBeat>=1 && firstBeatText!=nullptr,"first beat exists");
  text=storyNpcBodyTalkText(i,log,firstBeat);
  require(has(text,body.ambient),"active beat keeps the person's own line");
  require(has(text,rec->title) && has(text,"at the counter"),"active beat encourages the counter");
  require(!has(text,firstBeatText),"active beat does not replace them with the journal recap");
  // Branch pending: their own line, then the counter, no menu.
  text=storyNpcBodyTalkText(i,log,branchClock);
  require(has(text,body.ambient) && has(text,"When you want to choose, the counter is ready."),"branch encourages the counter after their own line (0d0fda56 wording)");
  require(!has(text,"Left stick"),"branch shows no choice menu at the body");
  // Complete: closing line; result pointer only on the result visit.
  log.choices[static_cast<std::size_t>(body.quest)]=1;
  log.chosenAt[static_cast<std::size_t>(body.quest)]=static_cast<std::uint8_t>(branchClock);
  require(log.complete(body.quest,1),"complete for closing state");
  text=storyNpcBodyTalkText(i,log,branchClock+1);
  require(has(text,body.closing) && has(text,"waiting to be read at the counter"),"complete result visit pointer");
  text=storyNpcBodyTalkText(i,log,branchClock+2);
  require(has(text,body.closing) && !has(text,"waiting to be read"),"complete closing only after result visit");
  // Reading mutated nothing beyond the test's own writes.
  QuestLog expected=pristine;
  expected.discover(body.quest); expected.activate(body.quest);
  expected.choices[static_cast<std::size_t>(body.quest)]=1;
  expected.chosenAt[static_cast<std::size_t>(body.quest)]=static_cast<std::uint8_t>(branchClock);
  expected.complete(body.quest,1);
  require(log.stages==expected.stages && log.choices==expected.choices
   && log.chosenAt==expected.chosenAt && log.marks==expected.marks
   && log.endings==expected.endings && log.achievements==expected.achievements,
   "talk text derivation mutates nothing");
 }
 require(storyNpcBodyTalkText(-1,QuestLog{},0).empty(),"invalid body fails closed");
 require(storyNpcBodyTalkText(kStoryNpcBodyCount,QuestLog{},0).empty(),"out of range body fails closed");

 // Session routing: prompt names the body, Confirm shows the
 // line, and the quest log plus counter clock are byte-identical
 // after talking in every state.
 {
  HEAP_SESSION(s); exploreMarket(s);
  const auto& engineers=kStoryNpcBodies[0];
  s.world.walkers[0].x=engineers.x; s.world.walkers[0].z=engineers.z;
  require(has(s.storyNpcBodyPromptLines(1),"talk to the engineers"),"prompt names engineers");
  require(has(s.explorationGuideText(1),"talk to the engineers"),"guide carries body prompt");
  // Undiscovered talk: ambient, no discovery, no clock move.
  LogSnapshot before=snap(s);
  pressInteract(s);
  require(has(s.ambientText,engineers.ambient),"session ambient talk");
  require(snap(s)==before,"undiscovered talk mutates nothing");
  // Active beat talk.
  s.quests.discover(7); s.quests.activate(7); s.story.visits=2;
  before=snap(s);
  pressInteract(s);
  require(has(s.ambientText,engineers.ambient),"session beat talk keeps their own line");
  require(has(s.ambientText,"The Perfect Pressure") && has(s.ambientText,"at the counter"),"session beat talk encourages the counter");
  require(snap(s)==before,"beat talk mutates nothing");
  // Branch-pending talk: no choice recorded, modal not opened.
  s.story.visits=storyBranchClock(7);
  // Confirm where you pressed reads the rest of the banner first.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) pressInteract(s);
  before=snap(s);
  pressInteract(s);
  require(has(s.ambientText,engineers.ambient) && has(s.ambientText,"When you want to choose"),"session branch talk keeps them and points at the counter");
  require(snap(s)==before,"branch talk chooses nothing");
  require(!s.meal.counterOpen,"branch talk opens no counter");
  // Complete talk.
  s.quests.choices[7]=1; s.quests.chosenAt[7]=static_cast<std::uint8_t>(s.story.visits);
  require(s.quests.complete(7,1),"complete engineers");
  s.story.visits+=2;
  // Confirm where you pressed reads the rest of the banner first.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) pressInteract(s);
  before=snap(s);
  pressInteract(s);
  require(has(s.ambientText,engineers.closing),"session closing talk");
  require(snap(s)==before,"closing talk mutates nothing");
  // Repeatable: talking again shows the same line.
  pressInteract(s);
  require(has(s.ambientText,engineers.closing),"talk repeatable");
 }

 // Every body is reachable and promptable at its own table.
 {
  HEAP_SESSION(s); exploreMarket(s);
  for(int i=0;i<kStoryNpcBodyCount;i++) {
   const auto& body=kStoryNpcBodies[static_cast<std::size_t>(i)];
   s.world.walkers[0].x=body.x; s.world.walkers[0].z=body.z;
   s.step(idle(),1);
   // e7dff245 (prompt/press agreement): a pantry cart inside the body's
   // disc claims the press (Auntie Lan's cart stands 0.5 from the debate
   // teams' table), so the body neither offers nor takes it there.
   if(nearestPantryVendor(AreaId::Market,body.x,body.z)>=0) {
    require(s.storyNpcBodyBranchIndex(0)==-1,"a pantry cart at the table claims the press");
    require(!has(s.storyNpcBodyPromptLines(1),body.displayName),"the body prompt does not promise a press the pantry claims");
    continue;
   }
   require(s.storyNpcBodyBranchIndex(0)==i,(std::string("branch index at own table (body ")+std::to_string(i)+" got "+std::to_string(s.storyNpcBodyBranchIndex(0))+")").c_str());
   require(has(s.storyNpcBodyPromptLines(1),body.displayName),"prompt at own table");
   const LogSnapshot before=snap(s);
   pressInteract(s);
   require(has(s.ambientText,body.ambient),"ambient talk at own table");
   require(snap(s)==before,"own-table talk mutates nothing");
  }
 }

 // Roster overlap lens: between the student and Okafor both talk
 // discs cover the player; roster routes first, so the body
 // prompt stays silent and the press talks to Okafor.
 {
  HEAP_SESSION(s); exploreMarket(s);
  s.world.walkers[0].x=2.8f; s.world.walkers[0].z=-3.6f;
  s.step(idle(),1);
  require(nearStoryNpcBody(AreaId::Market,2.8f,-3.6f),"lens point inside body disc");
  require(s.npcs.nearestNpc(2.8f,-3.6f)==NpcId::UnfriendlyChef,"lens point inside roster disc");
  require(s.storyNpcBodyBranchIndex(0)==-1,"roster wins lens in prompt derivation");
  require(s.storyNpcBodyPromptLines(1).empty(),"no body prompt in roster lens");
  pressInteract(s);
  require(has(s.ambientText,"Okafor"),"press talks to roster in lens");
  require(!has(s.ambientText,"Forty categories"),"press does not talk to body in lens");
 }

 // Companion exclusion: a crew companion standing at a body with
 // Confirm held never triggers the talk; the human still can.
 {
  HEAP_SESSION(s); s.setSoloOptions(true,false); exploreMarket(s);
  require(s.companions.mask!=0u,"crew active");
  const unsigned comp=static_cast<unsigned>(std::countr_zero(s.companions.mask));
  const auto& debate=kStoryNpcBodies[1];
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=6.f;
  // e7dff245: Auntie Lan's cart (4.5,-6, radius 1.5) claims the press at the
  // table itself; (6.2,-7) is inside the debate disc (2) and clear of the cart.
  const float debateX=6.2f, debateZ=-7.0f; (void)debate;
  s.world.walkers[comp].x=debateX; s.world.walkers[comp].z=debateZ;
  s.ambientText.clear(); s.ambientTextTicks=0;
  const LogSnapshot before=snap(s);
  pressInteract(s,comp,1);
  require(!has(s.ambientText,"rehearsing an argument"),"companion Confirm never talks to body");
  require(snap(s)==before,"companion press mutates nothing");
  s.world.walkers[0].x=debateX; s.world.walkers[0].z=debateZ;
  pressInteract(s,0,1);
  require(has(s.ambientText,"rehearsing an argument"),"human talks to debate teams");
 }

 std::cout<<"story_npc_bodies "<<checks<<" checks, "<<kStoryNpcBodyCount<<" of 20 bodies\n";
 return 0;
}
