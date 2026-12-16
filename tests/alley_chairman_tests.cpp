// The Alleyway Chairman (story quest 12) as an event: the regulars'
// crate hands over a saucer, the party walks it to the cat by the
// Market's side door while it watches the door, freezes when its ears
// twitch and it looks, and holds still beside the saucer while it
// decides. The ending follows from the approach. Every live check
// drives the Session with stick and button input, the way a player
// would.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/story_quests.h"
using namespace ramen;
using Inputs=std::array<Input,12>;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
// A Session exploring the Market with quest 12 the pending Market branch.
static std::unique_ptr<Session> atMarket(unsigned presence=1) {
 auto sp=std::make_unique<Session>(); Session& s=*sp;
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory; s.progress.openingVictory=true;
 s.world.enter(presence); s.world.area=AreaId::Market;
 s.world.visits[0]=3; s.storyQuests.lastMarketVisit=3;
 storySync(s.quests,3,StoryTrigger::Market);
 require(storyPendingQuest(s.quests,3,StoryTrigger::Market)==kChairmanQuest,"quest 12 is the pending Market branch on visit 3");
 s.clock.minuteOfDay=12*60;
 return sp;
}
static void pressConfirm(Session& s,unsigned presence=1) { s.step(idle(presence),presence); auto in=idle(presence); in[0].interact=true; s.step(in,presence); s.step(idle(presence),presence); }
static void stickDown(Session& s,unsigned presence=1) { auto in=idle(presence); in[0].z=1.f; s.step(in,presence); s.step(idle(presence),presence); }
static void atCrate(Session& s) { s.world.walkers[0]={kChairmanCrateX+0.8f,kChairmanCrateZ}; s.step(idle(),1); s.step(idle(),1); }
static void startApproach(Session& s) {
 atCrate(s);
 pressConfirm(s);
 require(s.storyQuests.chairman.open() && s.marketStoryModalOpen(),"Confirm at the crate opens the Chairman modal");
 pressConfirm(s);
 require(s.chairman.active,"Take the saucer starts the approach");
}
// Players: careful walks only while the cat watches the door and stop
// at the twitch; reckless walks straight at the cat whatever it does.
static void playApproach(Session& s,bool careful,unsigned presence=1,bool fakeOut=false) {
 int guard=0;
 while(s.chairman.active && guard++<5000) {
  auto in=idle(presence);
  const bool go=!careful || (s.chairman.phase==ChairmanPhase::Away);
  bool pressed=false;
  for(unsigned p=0;p<12;p++) {
   if((presence&(1u<<p))==0) continue;
   const float dx=s.chairman.x()-s.world.walkers[p].x,dz=s.chairman.z()-s.world.walkers[p].z,len=std::sqrt(dx*dx+dz*dz);
   if(len<=0.6f && p==0) { if(!pressed && s.chairman.phase!=ChairmanPhase::Sit && !s.chairmanConfirmHeld[0]) { in[0].interact=true; pressed=true; } continue; }
   // fakeOut: walks through every twitch, betting it is fake, and needs
   // 12 ticks (0.2 s, a quick human) to stop once the cat really turns.
   const bool betting=fakeOut && (s.chairman.phase==ChairmanPhase::Twitch || (s.chairman.phase==ChairmanPhase::Look && s.chairman.phaseTicks<12));
   if((go || betting) && len>0.6f && s.chairman.phase!=ChairmanPhase::Sit) { in[p].x=dx/len; in[p].z=dz/len; }
  }
  s.step(in,presence);
 }
 require(!s.chairman.active,"the approach ends on its own");
}
int main() {
 require(validAlleyChairman(),"the quest 12 encoding and the alley hold");
 require(validQuestRecords(),"the quest records validate with quest 12 as an earned-ending quest");
 {
  QuestLog log; chairmanRecord(log,false,3,false);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(chairmanTried(back) && chairmanEarnedOption(back)==1 && chairmanFlinches(back)==3 && !chairmanBored(back),"the approach result survives a save");
  QuestLog old; require(!chairmanTried(old),"an old save (marks 0) has not tried");
 }
 // --- The cat, in isolation. ---
 {
  ChairmanRun r; std::array<WorldWalker,12> w{}; w[0]={kChairmanCrateX,kChairmanCrateZ};
  r.start(0,w);
  int looks=0,twitches=0,fakes=0,guard=0; ChairmanPhase prev=r.phase;
  while(r.active && guard++<kChairmanBoredTicks+10) {
   const auto ev=r.step(w,1u,0u);
   if(ev==ChairmanEvent::Look) ++looks;
   if(ev==ChairmanEvent::Twitch) ++twitches;
   if(prev==ChairmanPhase::Twitch && r.phase==ChairmanPhase::Away) ++fakes;
   prev=r.phase;
  }
  require(r.bored && r.flinches==0,"a player who never moves never flinches, and the cat gets bored after a minute");
  require(looks>=8 && twitches>looks && fakes>=1,"the cat looks often, always twitches first, and sometimes twitches without turning");
  std::cout<<"one minute of cat: "<<twitches<<" twitches, "<<looks<<" looks, "<<fakes<<" fake-outs\n";
  // Every look is announced by a twitch at least kChairmanTwitchTicks long.
  ChairmanRun t; t.start(5,w); int sinceTwitch=-1; guard=0;
  while(t.active && guard++<kChairmanBoredTicks) {
   const auto before=t.phase; t.step(w,1u,0u);
   if(before!=ChairmanPhase::Twitch && t.phase==ChairmanPhase::Twitch) sinceTwitch=0; else if(sinceTwitch>=0) ++sinceTwitch;
   if(before==ChairmanPhase::Twitch && t.phase==ChairmanPhase::Look) require(sinceTwitch>=kChairmanTwitchTicks-1,"the ears give half a second of warning");
  }
  ChairmanRun a,b; a.start(0,w); b.start(1,w); bool differ=false;
  for(int k=0;k<1200;k++) { a.step(w,1u,0u); b.step(w,1u,0u); if(a.phase!=b.phase) differ=true; }
  require(differ,"two approaches do not share a rhythm");
 }
 // --- Live: the branch waits at the crate and never takes the stick. ---
 {
  auto sp=atMarket(); Session& s=*sp;
  s.world.walkers[0]={0.f,0.f};
  s.step(idle(),1);
  require(!s.marketStoryModalOpen() && s.marketStoryModalText().empty(),"the Chairman modal does not open by itself");
  require(has(s.marketSignalLine(),"crate") && has(s.marketSignalLine(),"west wall"),"the Market line says where the crate is");
  for(int t=0;t<90;t++) { auto in=idle(); in[0].x=1.f; s.step(in,1); }
  require(s.world.walkers[0].x>1.f,"holding the stick walks the player");
  require(s.storyQuests.marketDeferredQuest!=kChairmanQuest,"walking never defers the Chairman");
  require(s.quests.choices[kChairmanQuest]==0,"nothing is chosen by walking");
  atCrate(s);
  require(has(s.explorationGuideText(1),"Press Confirm to take a saucer of broth from the regulars."),"the crate prompts the approach");
  pressConfirm(s);
  const std::string brief=s.marketStoryModalText();
  require(has(brief,"[The Alleyway Chairman]") && has(brief,"Take the saucer") && has(brief,"Not now") && has(brief,"nobody moves") && has(brief,"ears twitch"),"the brief gives the rules and the way out");
  require(has(brief,"counted in saucers"),"the brief carries the alley's economy of broth");
  stickDown(s); pressConfirm(s);
  require(!s.storyQuests.chairman.open() && !s.chairman.active,"Not now closes the brief");
  pressConfirm(s);
  auto back=idle(); back[0].dodge=true; s.step(back,1); s.step(idle(),1);
  require(!s.storyQuests.chairman.open() && s.quests.choices[kChairmanQuest]==0,"Circle backs out of the brief and chooses nothing");
 }
 // --- Live: a careful player is accepted, in several rhythms. ---
 for(int attempt=0;attempt<4;attempt++) {
  auto sp=atMarket(); Session& s=*sp;
  s.storyQuests.chairman.attempts=attempt;
  startApproach(s);
  require(has(s.explorationGoal(),"The Alleyway Chairman, at the side door:"),"the cat owns the guide line");
  playApproach(s,true);
  require(chairmanTried(s.quests) && chairmanEarnedOption(s.quests)==0,"a player who freezes on the twitch is accepted (rhythm "+std::to_string(attempt)+")");
  require(chairmanFlinches(s.quests)==0,"a careful player never flinches");
  require(has(s.ambientText,"crate"),"the end banner says where to tell the regulars");
  atCrate(s);
  require(has(s.explorationGuideText(1),"Press Confirm to tell the regulars how it went with the Chairman."),"the crate prompts the debrief");
  pressConfirm(s);
  const std::string debrief=s.marketStoryModalText();
  // cf2b1ae3: retry is offered only while approaches remain; the last one says so.
  const bool retryLeft=s.storyQuests.chairman.attempts<3;
  require(has(debrief,"Sit with the Chairman") && has(debrief,"it is just a cat") && has(debrief, retryLeft?"Try the saucer again":"all 3 approaches used"),"the debrief offers the earned ending, the cat, and another try (or states none are left)");
  pressConfirm(s);
  require(s.quests.stages[kChairmanQuest]==3 && s.quests.choices[kChairmanQuest]==1,"The Chairman accepts");
  require(s.quests.hasAchievement(4),"Chairman of the Alley is earned");
  const auto scene=chairmanScene(s.quests,3,s.chairman);
  require(scene.cat && scene.saucer,"the accepted Chairman keeps its saucer by the side door");
 }
 // --- Live: a reckless player flinches three times and the cat leaves. ---
 {
  auto sp=atMarket(); Session& s=*sp;
  startApproach(s);
  playApproach(s,false);
  require(chairmanTried(s.quests) && chairmanEarnedOption(s.quests)==1 && chairmanFlinches(s.quests)==3,"walking through its looks earns three flinches and a no");
  atCrate(s); pressConfirm(s);
  const std::string debrief=s.marketStoryModalText();
  require(has(debrief,"over the fence") && has(debrief,"Leave the alley to the Chairman") && !has(debrief,"Sit with the Chairman"),"three flinches cannot sit with it");
  // Try again: a second, careful approach replaces the result.
  stickDown(s); stickDown(s); pressConfirm(s);
  require(s.chairman.active && s.quests.choices[kChairmanQuest]==0,"Try the saucer again starts a new approach and chooses nothing");
  playApproach(s,true);
  require(chairmanEarnedOption(s.quests)==0,"a careful second approach is accepted");
 }
 // --- A player fooled by the fake twitch flinches; one who waits does not. ---
 {
  int fooled=0;
  for(int attempt=0;attempt<6;attempt++) {
   auto sp=atMarket(); Session& s=*sp; s.storyQuests.chairman.attempts=attempt;
   startApproach(s); playApproach(s,true,1u,true);
   fooled+=chairmanFlinches(s.quests);
  }
  require(fooled>0,"walking through the twitch costs flinches when it is real: the grace is shorter than a human stop");
  std::cout<<"walking through twitches over 6 approaches: "<<fooled<<" flinches\n";
 }
 // --- Holding still beside the saucer matters. ---
 {
  auto sp=atMarket(); Session& s=*sp;
  startApproach(s);
  s.world.walkers[0]={s.chairman.x()-0.4f,s.chairman.z()};
  s.step(idle(),1);
  auto in=idle(); in[0].interact=true; s.step(in,1);
  require(s.chairman.saucerDown && s.chairman.phase==ChairmanPhase::Sit,"Confirm beside the cat sets the saucer down");
  for(int t=0;t<20;t++) s.step(idle(),1);
  auto walk=idle(); walk[0].x=-1.f; s.step(walk,1);
  require(s.chairman.flinches==1 && s.chairman.saucerDown && s.chairman.phase==ChairmanPhase::Away,"moving while it decides is a flinch; the saucer stays down");
  require(has(s.ambientText,"has not left"),"the banner says the cat stayed");
  // Leaving the Market abandons the approach.
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.chairman.active && !chairmanTried(s.quests) && has(s.ambientText,"left with the saucer"),"leaving the Market ends the approach and records nothing");
  s.world.area=AreaId::Market;
  atCrate(s); pressConfirm(s);
  require(has(s.marketStoryModalText(),"left the Market halfway"),"the brief remembers the walk-off");
 }
 // --- "It is just a cat" is a choice anyone can make; companions never flinch. ---
 {
  auto sp=atMarket(); Session& s=*sp;
  chairmanRecord(s.quests,true,1,false);
  atCrate(s); pressConfirm(s); stickDown(s); pressConfirm(s);
  require(s.quests.choices[kChairmanQuest]==3,"saying it out loud resolves The Chairman is just a cat");
  const auto scene=chairmanScene(s.quests,3,s.chairman);
  require(scene.cat && !scene.saucer,"after that it is just a cat by the door");
  auto sp2=atMarket(); Session& d=*sp2; chairmanRecord(d.quests,false,3,false);
  atCrate(d); pressConfirm(d); pressConfirm(d);
  require(d.quests.choices[kChairmanQuest]==2 && chairmanScene(d.quests,3,d.chairman).saucer && !chairmanScene(d.quests,3,d.chairman).cat,"declined: an empty saucer by the door");
  ChairmanRun r; std::array<WorldWalker,12> w{}; r.start(0,w);
  while(r.phase!=ChairmanPhase::Look) r.step(w,1u,0u);
  for(int k=0;k<10;k++) { w[1].x+=0.06f; r.step(w,1u,0u); }
  require(r.flinches==0,"a companion walking (not a human slot) never flinches for the party");
  QuestLog fresh; ChairmanRun none; require(!chairmanScene(fresh,5,none).cat,"no cat before the quest starts");
  QuestLog beat; storySync(beat,1,StoryTrigger::Market); ChairmanRun idleRun;
  require(chairmanScene(beat,1,idleRun).cat && !chairmanScene(beat,1,idleRun).saucer,"beat 1: the cat watches the door");
  require(chairmanScene(beat,2,idleRun).saucer,"beat 2: the tribute it has not acknowledged");
 }
 // --- Co-op: two careful players get there together. ---
 {
  auto sp=atMarket(3u); Session& s=*sp;
  s.world.walkers[0]={kChairmanCrateX+0.8f,kChairmanCrateZ}; s.world.walkers[1]={kChairmanCrateX+0.8f,kChairmanCrateZ-0.8f};
  s.step(idle(3u),3u); s.step(idle(3u),3u);
  auto go=idle(3u); go[0].interact=true; s.step(go,3u); s.step(idle(3u),3u);
  s.step(go,3u); s.step(idle(3u),3u);
  require(s.chairman.active,"the party takes the saucer");
  playApproach(s,true,3u);
  require(chairmanEarnedOption(s.quests)==0 && chairmanFlinches(s.quests)==0,"two careful players are accepted");
 }
 std::cout<<"alley chairman checks="<<checks<<" PASS\n";
 return 0;
}
