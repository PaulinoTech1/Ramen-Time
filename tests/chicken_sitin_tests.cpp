// The Great Chicken Sit-In (story quest 21) as an event: the brief and
// the debrief open on Confirm at the protesters' ring in the Market,
// the eggs roll toward the counter, a player saves one by running into
// it past the ring, and the ending follows from the eggs saved. Every
// live check drives the Session with stick and button input at walking
// speed, the way a player would.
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
static void drainUntil(QuestLog& log,CampaignProgress& progress,int clock,int want) {
 for(int i=0;i<24;i++) {
  const int quest=storyPendingQuest(log,clock,StoryTrigger::Market);
  require(quest>=0,"drain ran out of pending branches");
  if(quest==want) return;
  bool done=false;
  for(int o=0;o<storyOptionCount(quest);o++) {
   const auto* opt=storyOption(quest,o);
   if(opt!=nullptr && opt->needsVictory) continue;
   if(storyChoose(log,progress,quest,o,clock,false)) { done=true; break; }
  }
  require(done,"drain resolves an earlier branch");
 }
}
// A Session exploring the Market with quest 21 the pending Market branch.
static std::unique_ptr<Session> atMarket(unsigned presence=1) {
 auto sp=std::make_unique<Session>(); Session& s=*sp;
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory; s.progress.openingVictory=true;
 s.world.enter(presence); s.world.area=AreaId::Market;
 s.world.visits[0]=6; s.storyQuests.lastMarketVisit=6;
 storySync(s.quests,6,StoryTrigger::Market);
 drainUntil(s.quests,s.progress,6,kSitInQuest);
 require(storyPendingQuest(s.quests,6,StoryTrigger::Market)==kSitInQuest,"quest 21 is the pending Market branch");
 s.clock.minuteOfDay=12*60;
 return sp;
}
static void pressConfirm(Session& s,unsigned presence=1) { s.step(idle(presence),presence); auto in=idle(presence); in[0].interact=true; s.step(in,presence); s.step(idle(presence),presence); }
static void stickDown(Session& s,unsigned presence=1) { auto in=idle(presence); in[0].z=1.f; s.step(in,presence); s.step(idle(presence),presence); }
static void standAtRing(Session& s,float ox=0.f,float oz=1.2f) { s.world.walkers[0]={kSitInX+ox,kSitInZ+oz}; s.step(idle(),1); s.step(idle(),1); }
// The player's read of the eggs: run to the earliest point on the most
// urgent egg's lane that a walk reaches before the egg does.
static bool interceptPoint(const SitIn& sit,float px,float pz,float& tx,float& tz) {
 float best=1e9f; bool any=false;
 for(int e=0;e<kSitInEggs;e++) {
  const auto& egg=sit.eggs[static_cast<std::size_t>(e)];
  if(egg.state!=SitInEggState::Wobble && egg.state!=SitInEggState::Rolling) continue;
  const auto& d=kSitInSchedule[static_cast<std::size_t>(e)];
  const float wait=egg.state==SitInEggState::Wobble?static_cast<float>(d.start+kSitInWobbleTicks-sit.ticks):0.f;
  for(float at=std::max(egg.dist,kSitInCatchFrom+0.15f);at<egg.length-0.05f;at+=0.05f) {
   const float ex=kSitInX+egg.dirX*at,ez=kSitInZ+egg.dirZ*at;
   const float eggTicks=wait+(at-egg.dist)/d.speed;
   const float walk=std::sqrt((ex-px)*(ex-px)+(ez-pz)*(ez-pz))/kWalkSpeedPerTick;
   if(walk+3.f<=eggTicks) {
    const float crack=wait+(egg.length-egg.dist)/d.speed;
    if(crack<best) { best=crack; tx=ex; tz=ez; any=true; }
    break;
   }
  }
 }
 return any;
}
static int playSitIn(Session& s,bool move) {
 int guard=0;
 while(s.sitIn.active && guard++<3000) {
  auto in=idle();
  float tx,tz;
  if(move && interceptPoint(s.sitIn,s.world.walkers[0].x,s.world.walkers[0].z,tx,tz)) {
   const float dx=tx-s.world.walkers[0].x,dz=tz-s.world.walkers[0].z,len=std::sqrt(dx*dx+dz*dz);
   if(len>0.04f) { in[0].x=dx/len; in[0].z=dz/len; }
  }
  s.step(in,1);
 }
 require(!s.sitIn.active,"the sit-in ends on its own");
 return sitInSaved(s.quests);
}
static void startSitIn(Session& s) {
 standAtRing(s);
 pressConfirm(s);
 require(s.storyQuests.sitIn.open() && s.marketStoryModalOpen(),"Confirm at the ring opens the sit-in modal");
 pressConfirm(s);
 require(s.sitIn.active,"Sit in with them starts the sit-in");
}
int main() {
 require(validChickenSitIn(),"the quest 21 encoding and the egg table hold");
 require(validQuestRecords(),"the quest records validate with quest 21 as an earned-ending quest");
 {
  QuestLog log; sitInRecord(log,6);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(sitInSat(back) && sitInSaved(back)==6 && sitInEarnedOption(back)==2,"the sit-in result survives a save");
  QuestLog old; require(!sitInSat(old) && sitInSaved(old)==0,"an old save (marks 0) has not sat in");
 }
 // --- The eggs, in isolation. ---
 {
  SitIn sit; sit.start(false);
  std::array<WorldWalker,12> walkers{}; walkers[0]={kSitInX,kSitInZ}; // inside the ring
  int guard=0; while(!sit.finished() && guard++<5000) sit.step(walkers,1u);
  require(sit.finished() && sit.saved()==0 && sit.cracked()==kSitInEggs,"a player inside the ring catches nothing: an egg counts only past the protesters");
  require(guard<1100,"the whole sit-in runs under twenty seconds");
  SitIn perfect; perfect.start(true);
  guard=0;
  while(!perfect.finished() && guard++<5000) {
   for(const auto& e:perfect.eggs) if(e.state==SitInEggState::Rolling && e.dist>=kSitInCatchFrom) { walkers[0]={e.x(),e.z()}; break; }
   perfect.step(walkers,1u);
  }
  require(perfect.saved()==kSitInEggs,"standing on each egg past the ring saves all eight (mirrored run)");
  for(const auto& e:perfect.eggs) require(std::abs(e.dirX)<1.f && e.dirZ<0.f,"every lane rolls south toward the counter");
  SitIn other; other.start(false);
  bool mirroredDiffers=false;
  for(int e=0;e<kSitInEggs;e++) if(std::abs(other.eggs[static_cast<std::size_t>(e)].dirX-perfect.eggs[static_cast<std::size_t>(e)].dirX)>0.05f) mirroredDiffers=true;
  require(mirroredDiffers,"a second sit-in rolls the lanes mirrored, not memorized");
 }
 // --- No single spot wins: a player who stands still somewhere never saves five. ---
 {
  int bestStill=0;
  for(float x=-3.f;x<=3.f;x+=0.25f) for(float z=-8.3f;z<=-6.5f;z+=0.25f) {
   SitIn sit; sit.start(false);
   std::array<WorldWalker,12> walkers{}; walkers[0]={x,z};
   int guard=0; while(!sit.finished() && guard++<5000) sit.step(walkers,1u);
   bestStill=std::max(bestStill,sit.saved());
  }
  require(bestStill<kSitInSaveGoal,"standing still anywhere saves fewer than five (best "+std::to_string(bestStill)+")");
  std::cout<<"best standing-still save: "<<bestStill<<" of "<<kSitInEggs<<"\n";
 }
 // --- Live: the branch waits at the ring and never takes the stick. ---
 {
  auto sp=atMarket(); Session& s=*sp;
  s.world.walkers[0]={3.f,2.f};
  s.step(idle(),1);
  require(!s.marketStoryModalOpen() && s.marketStoryModalText().empty(),"the sit-in modal does not open by itself");
  require(has(s.marketSignalLine(),"in front of the counter") && has(s.marketSignalLine(),"ring"),"the Market line says where the sit-in is");
  for(int t=0;t<90;t++) { auto in=idle(); in[0].x=-1.f; s.step(in,1); }
  require(s.world.walkers[0].x<1.f,"holding the stick walks the player: the pending branch does not freeze them");
  require(!s.storyQuests.marketWalkedAway && s.storyQuests.marketDeferredQuest!=kSitInQuest,"walking never defers the sit-in");
  require(s.quests.stages[kSitInQuest]==2 && s.quests.choices[kSitInQuest]==0,"nothing is chosen by walking");
  standAtRing(s);
  require(has(s.explorationGuideText(1),"Press Confirm to sit in with the protesters."),"the ring prompts the sit-in");
  pressConfirm(s);
  require(s.storyQuests.sitIn.stage==SitInStage::Brief,"Confirm at the ring opens the brief");
  const std::string brief=s.marketStoryModalText();
  require(has(brief,"[The Great Chicken Sit-In]") && has(brief,"Sit in with them") && has(brief,"Not now") && has(brief,"save 5"),"the brief names the sit-in, the goal and the way out");
  require(has(brief,"Vietnamese") && has(brief,"Twi"),"the signs speak the Market's languages");
  stickDown(s); pressConfirm(s);
  require(!s.storyQuests.sitIn.open() && !s.sitIn.active,"Not now closes the brief and starts nothing");
  pressConfirm(s);
  auto back=idle(); back[0].dodge=true; s.step(back,1); s.step(idle(),1);
  require(!s.storyQuests.sitIn.open(),"Circle backs out of the brief");
  require(s.quests.choices[kSitInQuest]==0,"backing out chooses nothing");
 }
 // --- Live: a solo player who reads the eggs earns the fight. ---
 for(int run=0;run<2;run++) {
  auto sp=atMarket(); Session& s=*sp;
  if(run==1) s.storyQuests.sitIn.attempts=1; // the mirrored lanes
  startSitIn(s);
  require(has(s.explorationGoal(),"The Great Chicken Sit-In:"),"the eggs own the guide line");
  const int saved=playSitIn(s,true);
  std::cout<<"solo read, run "<<run<<": "<<saved<<" of "<<kSitInEggs<<" saved\n";
  require(saved>=kSitInSaveGoal,"a solo player with a good read saves five (run "+std::to_string(run)+")");
  require(sitInSat(s.quests) && s.quests.choices[kSitInQuest]==0,"the result is recorded, the choice is not made yet");
  require(has(s.ambientText,"Press Confirm at the ring"),"the end banner says where to tell them");
  standAtRing(s);
  require(has(s.explorationGuideText(1),"Press Confirm to tell the protesters how the sit-in went."),"the ring prompts the debrief");
  pressConfirm(s);
  require(s.storyQuests.sitIn.stage==SitInStage::Debrief,"Confirm at the ring opens the debrief");
  const std::string debrief=s.marketStoryModalText();
  require(has(debrief,"Walk in and order four ajitama (starts a fight)") && has(debrief,"Sit in again"),"five eggs offer the order, and the fight is named before it starts");
  const unsigned before=s.progress.owned[0];
  pressConfirm(s);
  require(s.quests.stages[kSitInQuest]==3 && s.quests.choices[kSitInQuest]==3,"the quest completes with Order four ajitama");
  require((before&(1u<<static_cast<unsigned>(Soy::Shellguard)))==0 && (s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Shellguard)))!=0,"Counter-Lip Shoyu is earned by the eggs");
  require(s.progress.kind==RunKind::Rematch && s.arena.combat,"ordering four ajitama starts the fight");
 }
 // --- Live: a player who does not move gets the absurd escalation, and can sit in again. ---
 {
  auto sp=atMarket(); Session& s=*sp;
  startSitIn(s);
  const int saved=playSitIn(s,false);
  require(saved<=1 && sitInEarnedOption(s.quests)==1,"a still player earns the absurd escalation");
  standAtRing(s); pressConfirm(s);
  const std::string debrief=s.marketStoryModalText();
  require(has(debrief,"Tell the protesters how it went") && !has(debrief,"starts a fight"),"without five eggs the debrief offers no fight");
  stickDown(s); pressConfirm(s);
  require(s.sitIn.active && s.sitIn.mirror,"Sit in again starts a second, mirrored sit-in");
  require(s.quests.choices[kSitInQuest]==0,"a retry chooses nothing");
  // Leaving the Market mid-sit-in ends it; the earlier result stays.
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.sitIn.active && has(s.ambientText,"You left the ring"),"leaving the Market leaves the sit-in");
  require(sitInSat(s.quests) && sitInSaved(s.quests)==saved,"an abandoned retry keeps the earlier result");
  s.world.area=AreaId::Market; s.step(idle(),1);
  standAtRing(s); pressConfirm(s);
  require(s.storyQuests.sitIn.stage==SitInStage::Debrief,"back at the ring, the debrief opens");
  pressConfirm(s);
  require(s.quests.stages[kSitInQuest]==3 && s.quests.choices[kSitInQuest]==2,"telling them resolves An absurd escalation");
  require(s.progress.kind!=RunKind::Rematch,"no fight starts without the four eggs");
  const auto scene=sitInScene(s.quests,6,false);
  require(scene.protesters && scene.chickens==4 && scene.extraCrowd,"the escalation leaves more chickens and more protesters in the Market");
 }
 // --- The middle ending, and the scenes. ---
 {
  auto sp=atMarket(); Session& s=*sp;
  sitInRecord(s.quests,3);
  standAtRing(s); pressConfirm(s); pressConfirm(s);
  require(s.quests.choices[kSitInQuest]==1,"three eggs resolve An ordinary explanation");
  const auto scene=sitInScene(s.quests,6,false);
  require(!scene.protesters && scene.chickens==1,"after the ordinary explanation the chicken stays alone");
  QuestLog log; CampaignProgress p; storySync(log,4,StoryTrigger::Market);
  require(sitInScene(log,4,false).protesters && sitInScene(log,4,false).chickens==0,"beat 1: the protesters sit before the chicken arrives");
  require(sitInScene(log,5,false).chickens==1,"beat 2: the chicken arrives");
  QuestLog fresh; require(!sitInScene(fresh,9,false).protesters && sitInScene(fresh,9,false).chickens==0,"nothing stands before the quest starts");
 }
 // --- Co-op: two players split the lanes. ---
 {
  auto sp=atMarket(3u); Session& s=*sp;
  s.world.walkers[0]={kSitInX-1.2f,kSitInZ-1.6f}; s.world.walkers[1]={kSitInX+1.2f,kSitInZ-1.6f};
  s.storyQuests.sitIn.begin(SitInStage::Brief); s.step(idle(3u),3u);
  auto go=idle(3u); go[0].interact=true; s.step(go,3u); s.step(idle(3u),3u);
  require(s.sitIn.active,"the party sits in");
  int guard=0;
  while(s.sitIn.active && guard++<3000) {
   auto in=idle(3u);
   for(unsigned p=0;p<2;p++) {
    // Each player covers their own side of the fan.
    SitIn half=s.sitIn;
    for(auto& e:half.eggs) if((p==0)!=(e.dirX<0.f)) e.state=SitInEggState::Caught;
    float tx,tz;
    if(interceptPoint(half,s.world.walkers[p].x,s.world.walkers[p].z,tx,tz)) {
     const float dx=tx-s.world.walkers[p].x,dz=tz-s.world.walkers[p].z,len=std::sqrt(dx*dx+dz*dz);
     if(len>0.04f) { in[p].x=dx/len; in[p].z=dz/len; }
    }
   }
   s.step(in,3u);
  }
  std::cout<<"two players, split lanes: "<<sitInSaved(s.quests)<<" of "<<kSitInEggs<<" saved\n";
  require(sitInSaved(s.quests)==kSitInEggs,"two players splitting the ring save all eight");
 }
 std::cout<<"chicken sit-in checks="<<checks<<" PASS\n";
 return 0;
}
