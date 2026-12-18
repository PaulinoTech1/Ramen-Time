// World systems at twelve players (expansion Phase F): host authority
// for irreversible story decisions, initiator attribution, once-per-
// campaign events, NPC/narrative equivalence for every slot, the host
// lifecycle, and the lobby roster operations. Host authority applies
// ONLY when profile-governed; ungoverned sessions keep the legacy
// any-player rule everywhere. No new narrative content: existing
// systems are wired to the twelve-player presence model.
#include "gameplay/session.h"
#include "gameplay/story_quests.h"
#include "gameplay/debate.h"
#include "gameplay/restaurant_quest.h"
#include "gameplay/competition.h"
#include "gameplay/late_night.h"
#include "gameplay/conversations.h"
#include "gameplay/susano_choice.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"world_systems assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
Inputs press(unsigned slot) { auto in=idle(); in[slot].interact=true; return in; }
Inputs nav(unsigned slot,float z) { auto in=idle(); in[slot].z=z; return in; }
void exploreIn(Session& s,AreaId area,unsigned presence=4095) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
  ++n;
 }
}
void grantGolden(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
void openGate(Session& s) {
 grantSeals(s); grantGolden(s);
 s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1;
}
void atCircle(Session& s,unsigned slot=0) { s.world.walkers[slot].x=5.f; s.world.walkers[slot].z=-2.f; }
void govern(Session& s,ProfileId& a,ProfileId& b) {
 require(s.profileCreate(0,"Alpha",a),"govern: the host profile is created");
 require(s.profileCreate(1,"Beta",b),"govern: the second profile is created");
 s.confirmProfilesCommitted();
 require(s.bindSlotProfile(0,a),"govern: slot 0 binds the host profile");
 require(s.bindSlotProfile(1,b),"govern: slot 1 binds the second profile");
 require(s.profileGoverned() && s.hostSlot==0,"govern: the session is governed with slot 0 hosting");
}
void drainUntil(QuestLog& log,CampaignProgress& progress,int clock,StoryTrigger trigger,int want) {
 for(int i=0;i<24;i++) {
  const int quest=storyPendingQuest(log,clock,trigger);
  if(quest<0) { require(false,"drain ran out of pending branches"); return; }
  if(quest==want) return;
  bool done=false;
  for(int o=0;o<storyOptionCount(quest);o++) {
   const auto* opt=storyOption(quest,o);
   if(opt!=nullptr && opt->needsVictory) continue;
   if(storyChoose(log,progress,quest,o,clock,false)) { done=true; break; }
  }
  require(done,"drain resolves an earlier branch");
 }
 require(false,"drain did not reach the wanted branch");
}
void finishChat(NpcChats& c,unsigned slot,unsigned presence) {
 for(int t=0;t<kCounterMinTicks;t++) c.step(idle(),presence);
 auto in=idle(); in[slot].interact=true; c.step(in,presence);
 require(!c.active(),"another connected player may acknowledge shared dialogue");
}
bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
} // namespace
int main() {
 // --- Generic story choice: host-only resolve, shared navigation ---
 {
  QuestLog log; CampaignProgress progress;
  storySync(log,1,StoryTrigger::Counter);
  require(storyPendingQuest(log,4,StoryTrigger::Counter)==7,"visit 4: Perfect Pressure is pending");
  panelRecord(log,0); // quest 7 is the tasting panel now: the batch is run, so the counter opens its debrief (Tell the cook / Run another batch)
  StoryQuestRuntime runtime;
  require(storyStep(runtime,idle(),4095,log,progress,4,StoryTrigger::Counter,false,480,0),"the story modal consumes the frame");
  require(log.stages[7]==2,"the choice is unresolved before any confirm");
  require(storyStep(runtime,press(5),4095,log,progress,4,StoryTrigger::Counter,false,480,0),"a non-host press consumes the frame");
  require(log.stages[7]==2 && runtime.lastChoicePlayer==-1,"a non-host confirm is ignored and records no attribution");
  storyStep(runtime,idle(),4095,log,progress,4,StoryTrigger::Counter,false,480,0);
  storyStep(runtime,nav(5,1.f),4095,log,progress,4,StoryTrigger::Counter,false,480,0);
  require(runtime.panel.selection==1,"non-host navigation still deliberates");
  storyStep(runtime,idle(),4095,log,progress,4,StoryTrigger::Counter,false,480,0);
  storyStep(runtime,nav(5,-1.f),4095,log,progress,4,StoryTrigger::Counter,false,480,0);
  require(runtime.panel.selection==0,"navigation returns to the first option");
  storyStep(runtime,idle(),4095,log,progress,4,StoryTrigger::Counter,false,480,0);
  require(storyStep(runtime,press(0),4095,log,progress,4,StoryTrigger::Counter,false,480,0),"the host confirm resolves");
  require(log.stages[7]==3 && runtime.lastChoiceQuest==7 && runtime.lastChoiceOption==0 && runtime.lastChoicePlayer==0,"the host resolve records quest, option, and slot attribution");
  require(!storyStep(runtime,press(3),4095,log,progress,4,StoryTrigger::Counter,false,480,0),"a resolved choice never re-fires for another player");
  require(!storyChoose(log,progress,7,0,4,false),"a completed quest cannot be chosen again");
 }
 // --- Legacy any-player rule when ungoverned ---
 {
  QuestLog log; CampaignProgress progress;
  storySync(log,1,StoryTrigger::Counter);
  panelRecord(log,0);
  StoryQuestRuntime runtime;
  storyStep(runtime,idle(),4095,log,progress,4,StoryTrigger::Counter,false);
  storyStep(runtime,press(7),4095,log,progress,4,StoryTrigger::Counter,false);
  // Quest 7 is a modal branch now (the tasting panel debrief); like the
  // debate and the other modal branches it attributes to the host slot,
  // which is unknown (-1) when ungoverned.
  require(log.stages[7]==3 && runtime.lastChoicePlayer==-1,"ungoverned: any present player may resolve");
 }
 // --- Debate modal: host-only confirm at both stages ---
 {
  Debate d; d.begin();
  require(d.step(idle(),4095,7,0)==DebateOutcome::Open,"the debate opens");
  require(d.step(press(2),4095,7,0)==DebateOutcome::Open && d.stage==DebateStage::Position && d.position==-1,"a non-host confirm does not argue the position");
  d.step(idle(),4095,7,0);
  d.step(nav(2,1.f),4095,7,0);
  require(d.selection==1,"non-host navigation moves the debate selection");
  d.step(idle(),4095,7,0);
  require(d.step(press(0),4095,7,0)==DebateOutcome::Open && d.stage==DebateStage::Support && d.position==1,"the host confirm argues the position");
  d.step(idle(),4095,7,0);
  require(d.step(press(2),4095,7,0)==DebateOutcome::Open && d.support==-1,"a non-host confirm does not pick the support");
  // Evidence order: the need count (correct support for position 1)
  // sits at index 0, under the opening Support cursor.
  require(d.selection==0,"the support cursor opens on the need count");
  require(d.step(press(0),4095,7,0)==DebateOutcome::Resolved && d.support==0,"the host confirm with the correct support resolves");
  Debate legacy; legacy.begin(); legacy.step(idle(),4095,7);
  require(legacy.step(press(9),4095,7)==DebateOutcome::Open && legacy.stage==DebateStage::Support,"ungoverned: any player advances the debate");
 }
 // --- Restaurant modal: host-only confirm at the branch ---
 {
  QuestLog log; RestaurantModal m; m.begin(RestaurantStage::Branch);
  require(m.step(idle(),4095,7,log,0)==RestaurantOutcome::Open,"the restaurant branch opens");
  require(m.step(press(4),4095,7,log,0)==RestaurantOutcome::Open && m.option==-1,"a non-host confirm does not resolve the restaurant");
  m.step(idle(),4095,7,log,0);
  // No solid entry on record, so Recovery is closed and the cursor
  // rests on the first open ending (A cooperative, option 1).
  require(m.selection==1,"a branch with no solid entry rests on the first open ending");
  m.step(nav(4,1.f),4095,7,log,0);
  require(m.selection==2,"non-host navigation moves the restaurant selection");
  m.step(idle(),4095,7,log,0);
  require(m.step(press(0),4095,7,log,0)==RestaurantOutcome::Resolved && m.option==2,"the host confirm resolves the restaurant");
  QuestLog log2; RestaurantModal legacy; legacy.begin(RestaurantStage::Branch); legacy.step(idle(),4095,7,log2);
  legacy.step(nav(8,1.f),4095,7,log2); legacy.step(idle(),4095,7,log2);
  require(legacy.step(press(8),4095,7,log2)==RestaurantOutcome::Resolved,"ungoverned: any player resolves the restaurant");
 }
 // --- Competition modal: host-only confirm at the branch ---
 {
  QuestLog log; CompetitionModal m; m.begin(CompetitionStage::Branch);
  require(m.step(idle(),4095,7,log,0)==CompetitionOutcome::Open,"the competition branch opens");
  require(m.step(press(4),4095,7,log,0)==CompetitionOutcome::Open && m.option==-1,"a non-host confirm does not resolve the competition");
  m.step(idle(),4095,7,log,0);
  m.step(nav(4,1.f),4095,7,log,0);
  require(m.selection==1,"non-host navigation moves the competition selection");
  m.step(idle(),4095,7,log,0);
  require(m.step(press(0),4095,7,log,0)==CompetitionOutcome::Resolved && m.option==1,"the host confirm resolves the competition");
 }
 // --- Late-night modal: host-only confirm at the branch ---
 {
  QuestLog log; LateNightModal m; m.begin(LateNightStage::Branch);
  require(m.step(idle(),4095,7,133,log,0)==LateNightOutcome::Open,"the late-night branch opens");
  require(m.step(press(4),4095,7,133,log,0)==LateNightOutcome::Open && m.option==-1,"a non-host confirm does not resolve the late-night choice");
  m.step(idle(),4095,7,133,log,0);
  m.step(nav(4,1.f),4095,7,133,log,0);
  require(m.selection==1,"non-host navigation moves the late-night selection");
  m.step(idle(),4095,7,133,log,0);
  require(m.step(press(0),4095,7,133,log,0)==LateNightOutcome::Resolved && m.option==1,"the host confirm resolves the late-night choice");
 }
 // --- Debate through storyStep: the wrapper records the host ---
 {
  QuestLog log; CampaignProgress progress;
  storySync(log,7,StoryTrigger::Counter);
  drainUntil(log,progress,7,StoryTrigger::Counter,6);
  require(storyPendingQuest(log,7,StoryTrigger::Counter)==6,"visit 7: the Debate is pending");
  StoryQuestRuntime runtime;
  require(storyStep(runtime,idle(),4095,log,progress,7,StoryTrigger::Counter,false,480,0),"the debate modal opens through storyStep");
  storyStep(runtime,press(2),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  require(runtime.debate.stage==DebateStage::Position && runtime.debate.position==-1,"a non-host press does not argue through the wrapper");
  storyStep(runtime,idle(),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  storyStep(runtime,nav(2,1.f),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  storyStep(runtime,idle(),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  storyStep(runtime,press(0),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  require(runtime.debate.stage==DebateStage::Support && runtime.debate.position==1,"the host argues through the wrapper");
  storyStep(runtime,idle(),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  storyStep(runtime,press(2),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  require(runtime.debate.support==-1,"a non-host press does not pick the support through the wrapper");
  storyStep(runtime,idle(),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  // Need count (correct support for position 1) is evidence index 0.
  storyStep(runtime,press(0),4095,log,progress,7,StoryTrigger::Counter,false,480,0);
  // A sound argument earns the floor (debate_floor.h); the host slot is
  // attributed when it takes the floor, and holding the floor resolves it.
  require(debateOnFloor(log) && log.stages[6]==2 && runtime.lastChoicePlayer==0,"the wrapper records the host slot when the floor is taken");
  require(storyDebateFloorWon(log,progress,7,false) && log.stages[6]==3,"holding the floor resolves the debate");
  require(!storyChoose(log,progress,6,0,7,false),"the resolved debate cannot be chosen again");
 }
 // --- Susano choice: confirm records who accepted ---
 {
  SusanoChoice c;
  require(!c.confirm(0) && c.confirmedBy==-1,"no confirm without an offer");
  require(c.offer(3),"the offer opens for player 4");
  require(c.confirm(3) && c.confirmedBy==3 && !c.active,"accepting records the confirmer");
  require(validSusanoChoice(c),"a confirmed choice stays valid");
  SusanoChoice d;
  require(d.offer(2) && d.confirm(2) && d.confirmedBy==2,"the confirmer is recorded even when the offer came from another slot");
 }
 // --- Susano Session: any player may discover, only the host accepts ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s,0); atCircle(s,1);
  ProfileId a,b; govern(s,a,b);
  s.step(idle(),4095);
  s.step(press(1),4095);
  require(s.susanoChoice.active && s.susanoChoice.activePlayer==1,"a non-host press offers the choice with attribution");
  require(s.bossProgress.susanoDiscovered && !s.regional.has_value(),"the offer alone starts no fight");
  s.step(idle(),4095);
  s.step(press(1),4095);
  require(s.susanoChoice.active && !s.regional.has_value(),"a non-host accept is ignored and the offer stands");
  require(!s.bossProgress.susanoChallengeUnlocked && s.bossProgress.susanoAttemptCount==0,"a non-host accept records nothing");
  s.step(idle(),4095);
  s.step(press(0),4095);
  require(!s.susanoChoice.active && s.susanoChoice.confirmedBy==0,"the host accept consumes the offer with attribution");
  require(s.bossProgress.susanoChallengeUnlocked && s.regional.has_value() && s.regional->id()==BossId::SusanoChicken,"the host accept starts the Susano fight");
  require(s.bossProgress.susanoAttemptCount==1,"accepting counts the first attempt");
 }
 // --- Susano Session ungoverned: the legacy any-player accept ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); openGate(s); atCircle(s,1);
  s.step(idle(),4095);
  s.step(press(1),4095);
  require(s.susanoChoice.active,"ungoverned: the offer opens");
  s.step(idle(),4095);
  // Confirm on "more" reads the offer through to its accept line.
  for(int pg=0;pg<8 && s.ambientPaging();pg++) { s.step(press(1),4095); s.step(idle(),4095); }
  s.step(press(1),4095);
  require(s.regional.has_value() && s.regional->id()==BossId::SusanoChicken,"ungoverned: any player may accept");
 }
 // --- Convergence: shared ritual, host-only seventh bowl ---
 {
  require(Convergence{}.nextUnlocks()==false,"an unstarted ritual does not unlock on the next bowl");
  Convergence almost; almost.stepsDone=6;
  require(almost.nextUnlocks(),"six bowls done means the next bowl unlocks");
  Convergence done; done.stepsDone=7; done.complete=true;
  require(!done.nextUnlocks(),"a completed ritual unlocks nothing more");
  Session s; exploreIn(s,AreaId::WorcesterCommon); grantSeals(s); grantGolden(s); atCircle(s,0); atCircle(s,1);
  ProfileId a,b; govern(s,a,b);
  require(convergenceAvailable(s.bossProgress,s.domain),"all seals plus the Golden defeat opens the Convergence");
  s.step(idle(),4095);
  for(int beat=0;beat<6;beat++) {
   const unsigned slot=beat%2==0?0u:1u;
   float dx,dz; Convergence::seatOffset(beat,dx,dz); s.world.walkers[slot]={5.f+dx,-2.f+dz}; // E3: stand at the bowl seat
   s.step(press(slot),4095);
   require(s.convergence.stepsDone==beat+1,"each shared press completes one bowl");
   require(s.convergence.activePlayer==static_cast<int>(slot),"each bowl names its initiating player");
   require(!s.domain.domainUnlocked,"the Domain stays locked before the seventh bowl");
   for(int t=0;t<241;t++) s.step(idle(),4095);
   require(!s.convergence.active,"the beat expires after its dialogue ticks");
  }
  require(s.convergence.nextUnlocks(),"the seventh bowl is the unlock");
  { float dx,dz; Convergence::seatOffset(6,dx,dz); s.world.walkers[0]={5.f+dx,-2.f+dz}; s.world.walkers[1]={5.f+dx,-2.f+dz}; } // E3: seventh seat
  s.step(press(1),4095);
  require(s.convergence.stepsDone==6 && !s.convergence.complete && !s.domain.domainUnlocked,"a non-host seventh bowl is ignored");
  for(int t=0;t<241;t++) s.step(idle(),4095);
  s.step(press(0),4095);
  require(s.convergence.stepsDone==7 && s.convergence.complete && s.domain.domainUnlocked,"the host seventh bowl unlocks the Domain");
  require(s.convergence.activePlayer==0,"the unlock names the host");
  for(int t=0;t<241;t++) s.step(idle(),4095);
  s.step(press(1),4095);
  require(s.convergence.stepsDone==7,"a completed Convergence takes no more bowls");
 }
 // --- Convergence ungoverned: any player may offer the seventh bowl ---
 {
  Session s; exploreIn(s,AreaId::WorcesterCommon); grantSeals(s); grantGolden(s); atCircle(s,1);
  s.step(idle(),4095);
  for(int beat=0;beat<7;beat++) {
   float dx,dz; Convergence::seatOffset(beat,dx,dz); s.world.walkers[1]={5.f+dx,-2.f+dz}; // E3 seat
   s.step(press(1),4095);
   for(int t=0;t<241;t++) s.step(idle(),4095);
  }
  require(s.convergence.complete && s.domain.domainUnlocked,"ungoverned: one player may complete the whole ritual");
 }
 // --- Geno guidance fires once per campaign state at twelve players ---
 {
  Session owed;
  owed.opening.stage=OpeningStage::Fight;
  owed.progress.beginRun(RunKind::Opening);
  owed.arena=makeOpeningFight(); owed.applyBuilds(); owed.arena.setPresence(4095);
  owed.meal.beginFight();
  owed.progress.result=RunResult::Defeat;
  owed.step(idle(),4095);
  require(owed.world.exploring && owed.genoScene.active,"an owed greeting fires on Leave re-entry");
  require(owed.ambientText.starts_with("You're cooked\n"),"the owed greeting is Geno guidance");
  Session greeted;
  greeted.opening.stage=OpeningStage::Fight;
  greeted.progress.beginRun(RunKind::Opening);
  greeted.arena=makeOpeningFight(); greeted.applyBuilds(); greeted.arena.setPresence(4095);
  greeted.meal.beginFight();
  greeted.progress.result=RunResult::Defeat;
  greeted.progress.genoGreeted=true;
  greeted.ambientText="sentinel";
  greeted.step(idle(),4095);
  require(greeted.world.exploring && !greeted.genoScene.active,"a greeted campaign is not re-guided on Leave re-entry");
  require(greeted.ambientText=="sentinel","no guidance text is written when none is owed");
 }
 // --- NPC chats: every slot initiates, heard masks cover twelve bits ---
 {
  NpcChats chats; DistrictWorld w; w.enter(4095); for(auto& p:w.walkers) p={5,2};
  // A10: chats open on Confirm through Session routing (or the NPC CHAT
  // button), never on Dodge/Collect; per-slot initiation goes through
  // open(), the shared primitive both paths use.
  for(unsigned slot=0;slot<12;slot++) {
   require(chats.open(3,static_cast<int>(slot)) && chats.initiator==static_cast<int>(slot) && chats.speaker==3,"each slot initiates the shared NPC");
   require(has(chatText(chats),"started by P"+std::to_string(slot+1)),"the dialogue names the initiating player");
   finishChat(chats,(slot+1)%12,4095);
  }
  require(chats.heard[3]==4095 && chats.talks[3]==12,"heard-player masks and shared counts cover all twelve slots");
  const auto saved=saveChats(chats); NpcChats restored;
  require(loadChats(saved,restored) && restored.heard[3]==4095 && restored.talks[3]==12,"twelve-bit heard masks round-trip through the save record");
  NpcChats fresh;
  require(fresh.request(w,1u<<7,false,true) && fresh.initiator==7,"request opens for a lone present player at any slot");
  NpcChats crowded;
  require(crowded.request(w,4095,false,true) && crowded.initiator==0,"request opens for the lowest present nearby player");
 }
 // --- Host lifecycle: promotion, override, invalidation ---
 {
  Session s;
  ProfileId a{},b{},c{};
  require(s.profileCreate(0,"Alpha",a) && s.profileCreate(1,"Beta",b) && s.profileCreate(2,"Gamma",c),"three profiles are created");
  require(!s.profileGoverned(),"no bindings yet: ungoverned");
  require(s.hostConfirms(7) && s.storyHostSlot()==-1,"ungoverned: every slot confirms, story routing is legacy");
  require(!s.bindSlotProfile(5,a),"an uncommitted profile cannot bind (M-4 watermark)");
  s.confirmProfilesCommitted();
  require(s.bindSlotProfile(5,a),"the first binding succeeds after commit");
  require(s.profileGoverned() && s.hostSlot==5 && s.hostProfileId==a,"the first binding becomes host");
  require(!s.setHostProfile(b),"an unbound profile cannot become host");
  require(s.bindSlotProfile(2,b),"a second binding succeeds");
  require(s.hostSlot==5,"a later binding does not move the host");
  require(s.setHostProfile(b) && s.hostSlot==2 && s.hostProfileId==b,"the lobby can name another bound profile host");
  require(s.hostConfirms(2) && !s.hostConfirms(5),"only the host slot confirms when governed");
  require(s.storyHostSlot()==2,"story routing uses the host slot when governed");
  s.unbindSlotProfile(2);
  require(s.hostSlot==5 && s.hostProfileId==a,"unbinding the host promotes the lowest bound slot");
  require(s.profileDelete(a,true),"deleting the host profile succeeds with confirmation");
  require(!s.profileGoverned() && s.hostSlot==0 && s.hostProfileId==kInvalidProfileId,"deleting the last binding clears the host");
  require(s.hostConfirms(11) && s.storyHostSlot()==-1,"ungoverned again: the legacy any-player rule returns");
  s.beginProfileRestore();
  require(s.hostSlot==0 && s.hostProfileId==kInvalidProfileId,"restore resets the host");
 }
 // --- Roster listing: templates then profiles, tab-separated ---
 {
  Session s; ProfileId a;
  require(s.profileCreate(0,"Bob",a),"a profile is created for listing");
  const std::string list=s.profileListText();
  int templates=0,profiles=0; bool noor=false; std::string profileLine;
  std::istringstream lines(list);
  for(std::string line;std::getline(lines,line);) {
   if(line.rfind("T\t",0)==0) {
    templates++;
    if(line.rfind("T\t4\tNoor\t",0)==0) noor=true;
   } else if(line.rfind("P\t",0)==0) { profiles++; profileLine=line; }
  }
  require(templates==12,"the listing names all twelve templates");
  require(noor,"template 4 lists under the provisional name Noor");
  require(profiles==1,"the listing names the one created profile");
  const auto* found=findProfile(s.profileStore.roster,a);
  require(found!=nullptr,"the created profile is in the roster");
  require(profileLine=="P\t"+std::to_string(a)+"\t426f62\t"+std::to_string(found->level.level),"the profile line carries id, hex name, and level");
 }
 // --- Rename never resets progression; delete needs confirmation ---
 {
  Session s; ProfileId a;
  require(s.profileCreate(0,"Old",a),"a profile is created for rename and delete");
  s.confirmProfilesCommitted();
  require(s.bindSlotProfile(0,a),"the profile binds before rename");
  const int levelBefore=findProfile(s.profileStore.roster,a)->level.level;
  require(s.profileRename(a,"New"),"rename succeeds");
  const auto* renamed=findProfile(s.profileStore.roster,a);
  require(renamed!=nullptr && renamed->displayName=="New" && renamed->level.level==levelBefore,"rename changes only the name");
  require(!s.profileRename(a,""),"an empty name is rejected");
  require(findProfile(s.profileStore.roster,a)!=nullptr && findProfile(s.profileStore.roster,a)->displayName=="New","a rejected rename leaves the profile untouched");
  require(!s.profileDelete(a,false),"delete without confirmation is a no-op");
  require(findProfile(s.profileStore.roster,a)!=nullptr && s.profileGoverned(),"an unconfirmed delete leaves roster and binding untouched");
  require(s.profileDelete(a,true),"delete with confirmation succeeds");
  require(findProfile(s.profileStore.roster,a)==nullptr && !s.profileGoverned(),"a confirmed delete removes the profile and drops its binding");
 }
 std::cout<<"world systems tests: "<<checks<<" checks passed\n";
}
