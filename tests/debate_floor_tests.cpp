// The Great Ramen Debate's floor (gameplay/debate_floor.h): a sound
// argument at the counter earns the floor; in the courtyard the player
// steps onto the podium, keeps to the moderator's moving lamp to make
// eight points, and dodges the paper objections the other two teams
// throw. This checks the encoding, that the event rewards play (a
// player who dodges wins, one who ignores the paper or stands still
// does not), and the whole loop through the Session with stick input.
#include "gameplay/session.h"
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
using namespace ramen;
using Inputs=std::array<Input,12>;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn() { auto in=idle(); in[0].interact=true; return in; }
static Inputs navOn(float z) { auto in=idle(); in[0].z=z; return in; }

// --- Bots that play the floor like people of different skill. ---
enum class Style { Dodger, IgnoresPaper, StandsStill };
static constexpr float kStepPerTick=0.06f;     // exploration walk speed (3.6 per second)
static float kReactTicks=20.f;                // a third of a second to see a throw on a phone screen
// Where the bot wants to stand this tick. A Dodger follows the lamp,
// and when a ball is on course for it, steps sideways across the ball's
// line, toward the lamp where it can.
static void botTarget(const DebateFloorRun& r,const WorldWalker& me,Style style,float& tx,float& tz) {
 tx=r.lightX; tz=r.lightZ;
 if(style==Style::StandsStill) { tx=me.x; tz=me.z; return; }
 if(style!=Style::Dodger) return;
 for(const auto& b:r.balls) {
  if(!b.live) continue;
  // A person sees the paper a beat after it leaves the hand.
  const float fx=b.x-r.throwerX(b.thrower),fz=b.z-kThrowerZ;
  if(std::sqrt(fx*fx+fz*fz)<kReactTicks*kObjectionSpeed) continue;
  const float rx=me.x-b.x,rz=me.z-b.z;
  const float sp=std::sqrt(b.vx*b.vx+b.vz*b.vz);
  const float ux=b.vx/sp,uz=b.vz/sp;
  const float along=rx*ux+rz*uz;          // ahead of the ball?
  if(along<0.f || along>2.2f) continue;
  const float across=-rx*uz+rz*ux;        // signed miss distance
  if(std::abs(across)>0.75f) continue;
  // Step out across the line, away from it on the side you already
  // lean to (so the choice holds while you move); dead centre, toward
  // the lamp.
  float side=across>=0.f?1.f:-1.f;
  if(std::abs(across)<0.05f) { const float lx=r.lightX-b.x,lz=r.lightZ-b.z; side=(-lx*uz+lz*ux)>=0.f?1.f:-1.f; }
  tx=me.x+(-uz)*side; tz=me.z+ux*side;
  // Keep inside the chalk square.
  tx=std::clamp(tx,kFloorCx-kFloorHx+0.2f,kFloorCx+kFloorHx-0.2f);
  tz=std::clamp(tz,kFloorCz-kFloorHz+0.2f,kFloorCz+kFloorHz-0.2f);
  if(std::abs(tz-me.z)<0.05f && std::abs(tx-me.x)<0.05f) { tz=me.z+(me.z<kFloorCz?0.8f:-0.8f); } // pinned at an edge: go the other way
  return;
 }
}
static void walkToward(WorldWalker& w,float tx,float tz) {
 const float dx=tx-w.x,dz=tz-w.z,d=std::sqrt(dx*dx+dz*dz);
 if(d<=kStepPerTick) { w.x=tx; w.z=tz; return; }
 w.x+=dx/d*kStepPerTick; w.z+=dz/d*kStepPerTick;
}
static FloorEvent playIsolated(int attempt,int position,Style style) {
 DebateFloorRun r; r.start(attempt,position);
 std::array<WorldWalker,12> w{}; w[0]={kPodiumX,kPodiumZ};
 FloorEvent ev=FloorEvent::None;
 for(int guard=0;guard<kFloorTimeTicks+10;guard++) {
  float tx{},tz{}; botTarget(r,w[0],style,tx,tz); walkToward(w[0],tx,tz);
  ev=r.step(w,1u);
  if(ev==FloorEvent::Won || ev==FloorEvent::Lost || ev==FloorEvent::TimedOut) return ev;
 }
 return ev;
}

// --- Session helpers. ---
static std::unique_ptr<Session> ready() {
 auto s=std::make_unique<Session>();
 s->opening=MarketOpening::afterOrder(); s->arena.setPresence(1); for(auto& p:s->arena.players) p.health=0;
 s->fortune.campaign=true; s->fortune.page=3; s->beginExploration(1);
 return s;
}
static void press(Session& s,const Inputs& in) { s.step(idle(),1); s.step(in,1); }
static void dismissCounterExtras(Session& s) {
 for(int i=0;i<8;i++) {
  s.step(idle(),1);
  if(!s.challenge.open) continue;
  auto in=idle(); in[0].dodge=true; s.step(in,1);
 }
}
static Inputs stickToward(const Session& s,float tx,float tz) {
 auto in=idle();
 const float dx=tx-s.world.walkers[0].x,dz=tz-s.world.walkers[0].z;
 in[0].x=std::abs(dx)<0.04f?0.f:std::clamp(dx*8.f,-1.f,1.f);
 in[0].z=std::abs(dz)<0.04f?0.f:std::clamp(dz*8.f,-1.f,1.f);
 return in;
}
// Counter visit 7 with Perfect Pressure settled: the debate is the
// pending branch. Argue a position with its sound evidence.
static void argueSoundly(Session& s,int position) {
 require(s.openCounter(),"openCounter from the Market");
 s.story.visits=7; storySync(s.quests,7,StoryTrigger::Counter);
 if(s.quests.stages[7]==2) require(storyChoose(s.quests,s.progress,7,0,7,false),"Perfect Pressure settled first");
 require(storyPendingQuest(s.quests,7,StoryTrigger::Counter)==kDebateQuest,"the debate is the pending counter branch");
 dismissCounterExtras(s);
 require(s.storyQuests.debate.open(),"the debate modal opens at the counter");
 for(int i=0;i<position;i++) { press(s,navOn(1.f)); }
 press(s,confirmOn());
 require(s.storyQuests.debate.stage==DebateStage::Support && s.storyQuests.debate.position==position,"the position is argued");
 const int want=kDebateCorrectSupport[static_cast<std::size_t>(position)];
 for(int i=0;i<want;i++) press(s,navOn(1.f));
 press(s,confirmOn());
}
static FloorEvent playSession(Session& s,Style style) {
 int guard=0;
 while(s.debateFloor.active && guard++<kFloorTimeTicks+50) {
  float tx{},tz{}; botTarget(s.debateFloor,s.world.walkers[0],style,tx,tz);
  s.step(stickToward(s,tx,tz),1);
 }
 require(!s.debateFloor.active,"the floor ends on its own");
 return FloorEvent::None;
}
static void walkTo(Session& s,float x,float z,int maxTicks=400) {
 for(int i=0;i<maxTicks;i++) {
  const float dx=x-s.world.walkers[0].x,dz=z-s.world.walkers[0].z;
  if(dx*dx+dz*dz<0.04f*0.04f) return;
  s.step(stickToward(s,x,z),1);
 }
}

int main() {
 require(validDebateFloor(),"the floor encoding fits the marks byte, legacy bytes read as no floor, the square and podium sit on open stone");
 require(validQuestRecords(),"quest records stay valid with the floor step mask on quest 6");
 // --- Encoding. ---
 {
  QuestLog log; storySync(log,7,StoryTrigger::Counter);
  require(log.stages[kDebateQuest]==2 && log.marks[kDebateQuest]==0,"setup: the debate is active with an empty marks byte");
  require(!debateOnFloor(log) && debateFloorPosition(log)==-1,"an old save (marks 0) has no floor: the counter modal runs as before");
  for(int p=0;p<3;p++) {
   QuestLog l=log; debateTakeFloor(l,p);
   require(debateOnFloor(l) && debateFloorPosition(l)==p,"taking the floor keeps the argued position "+std::to_string(p));
  }
  QuestLog bad=log; debateTakeFloor(bad,3); require(!debateOnFloor(bad),"a position out of range takes no floor");
  bad.marks[kDebateQuest]=static_cast<std::uint8_t>(kDebateFloorFormat|kDebateFloorWaiting|(3<<2));
  require(!debateOnFloor(bad) && debateFloorPosition(bad)==-1,"a corrupt position byte reads as no floor");
  bad.marks[kDebateQuest]=kDebateFloorWaiting; require(!debateOnFloor(bad),"a byte without the format bit reads as no floor");
  QuestLog done=log; debateTakeFloor(done,0); CampaignProgress pr;
  require(storyDebateFloorWon(done,pr,7,false) && done.stages[kDebateQuest]==3 && done.endings[kDebateQuest]==1,"holding the floor for position 0 completes Happy");
  require(!debateOnFloor(done) && !storyDebateFloorWon(done,pr,8,false),"a settled debate has no floor and cannot be won twice");
  require((pr.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))!=0,"position 0 held grants Clear Table Shoyu");
  QuestLog none=log; require(!storyDebateFloorWon(none,pr,7,false) && none.stages[kDebateQuest]==2,"no floor, no win");
 }
 // --- The event rewards play: the same 40 lamps for each kind of player. ---
 {
  constexpr int runs=40;
  int won[3]{},lost[3]{},timed[3]{};
  const Style styles[3]={Style::Dodger,Style::IgnoresPaper,Style::StandsStill};
  for(int k=0;k<3;k++) for(int a=0;a<runs;a++) {
   const auto ev=playIsolated(a,a%3,styles[k]);
   if(ev==FloorEvent::Won) ++won[k]; else if(ev==FloorEvent::Lost) ++lost[k]; else ++timed[k];
  }
  const char* names[3]={"dodger","ignores paper","stands still"};
  for(int k=0;k<3;k++) std::printf("  %-14s won %2d  lost %2d  timed out %2d of %d\n",names[k],won[k],lost[k],timed[k],runs);
  require(won[0]>=runs*3/4,"a player who keeps to the lamp and steps out of the paper's path usually holds the floor");
  // A slower player (half a second to see the throw) still usually
  // holds it; the floor asks for attention, not reflexes.
  kReactTicks=30.f; int slowWon=0;
  for(int a=0;a<runs;a++) if(playIsolated(a,a%3,Style::Dodger)==FloorEvent::Won) ++slowWon;
  kReactTicks=20.f;
  std::printf("  slow dodger   won %2d of %d\n",slowWon,runs);
  require(slowWon>=runs*3/5 && slowWon<=won[0],"a slower dodger still usually holds the floor, and never more often than a quick one");
  require(won[1]<=runs/4,"a player who chases the lamp and ignores the paper usually loses it");
  require(won[2]==0,"standing still never holds the floor");
 }
 // --- Timing: the minimum speech fits the clock with room to dodge. ---
 require(kFloorPoints*kTicksPerPoint*3<=kFloorTimeTicks*2,"eight points take under two thirds of the time, leaving room to step out of the light");
 // --- The whole loop through the Session. ---
 for(int position=0;position<3;position++) {
  const std::string tag="position "+std::to_string(position);
  auto sp=ready(); Session& s=*sp;
  argueSoundly(s,position);
  require(debateOnFloor(s.quests) && debateFloorPosition(s.quests)==position,tag+": a sound argument earns the floor");
  require(s.quests.stages[kDebateQuest]==2 && s.quests.choices[kDebateQuest]==0,tag+": nothing is settled at the counter");
  require(!s.storyQuests.debate.open(),tag+": the counter modal closes");
  require(!s.counterStoryWaiting(),tag+": the counter does not hold the party for the floor");
  {
   const std::string t=storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,&s.storyQuests.debate);
   require(has(t,"holding the floor for you") && has(t,"podium"),tag+": the counter says where the floor is");
  }
  require(s.beginExploration(1),tag+": the party leaves the counter");
  s.world.area=AreaId::Market;
  {
   const int body=[]{ for(int b=0;b<kStoryNpcBodyCount;b++) if(kStoryNpcBodies[static_cast<std::size_t>(b)].quest==kDebateQuest) return b; return -1; }();
   require(body>=0 && has(storyNpcBodyTalkText(body,s.quests,s.story.visits),"Take the podium"),tag+": the debate teams point at the podium");
  }
  s.world.walkers[0]={-0.2f,4.2f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(!s.debateFloor.active && has(s.explorationGuideText(1),"Step onto the podium"),tag+": away from the podium the guide says where to go");
  walkTo(s,kPodiumX,kPodiumZ);
  for(int i=0;i<kPodiumDwellTicks+2 && !s.debateFloor.active;i++) s.step(idle(),1);
  require(s.debateFloor.active && s.debateFloor.position==position,tag+": standing on the podium takes the floor");
  require(has(s.explorationGoal(),"The Great Ramen Debate: point 1 of 8"),tag+": the floor owns the guide");
  // A good player keeps at it until the room hears them out.
  int tries=0; bool settled=false;
  while(!settled && tries<6) {
   ++tries;
   playSession(s,Style::Dodger);
   settled=s.quests.stages[kDebateQuest]==3;
   if(!settled) {
    require(debateOnFloor(s.quests),tag+": a lost floor keeps the floor waiting");
    walkTo(s,kPodiumX,kPodiumZ+1.2f); walkTo(s,kPodiumX,kPodiumZ);
    for(int i=0;i<kPodiumDwellTicks+2 && !s.debateFloor.active;i++) s.step(idle(),1);
    require(s.debateFloor.active,tag+": stepping back on retries");
   }
  }
  std::printf("  session %s held the floor on try %d\n",tag.c_str(),tries);
  require(settled,tag+": a dodging player holds the floor within six tries");
  const int ending=position==0?1:position==1?3:4;
  require(s.quests.choices[kDebateQuest]==static_cast<std::uint8_t>(position+1) && s.quests.endings[kDebateQuest]==ending,tag+": the argued position is the ending");
  require(has(s.ambientText,"Quest complete: The Great Ramen Debate") && has(s.ambientText,"motion carried"),tag+": the room applauds and the quest completes on the banner");
  require(((s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))!=0)==(position==0),tag+": only the best reasoning takes the Clear Table Shoyu");
  require(!debateOnFloor(s.quests),tag+": the floor is gone once settled");
  for(int i=0;i<kPodiumDwellTicks*3;i++) s.step(idle(),1);
  require(!s.debateFloor.active,tag+": the podium starts nothing once settled");
 }
 // Losing: the run ends, the floor waits, and the podium waits for
 // you to step off so a loss never restarts underfoot.
 {
  auto sp=ready(); Session& s=*sp;
  argueSoundly(s,0);
  require(s.beginExploration(1),"loss: leave the counter"); s.world.area=AreaId::Market;
  walkTo(s,kPodiumX,kPodiumZ);
  for(int i=0;i<kPodiumDwellTicks+2 && !s.debateFloor.active;i++) s.step(idle(),1);
  require(s.debateFloor.active,"loss: the floor starts");
  playSession(s,Style::StandsStill);
  require(debateOnFloor(s.quests) && s.quests.stages[kDebateQuest]==2,"loss: standing still loses the floor and settles nothing");
  require(has(s.ambientText,"Step back onto the podium"),"loss: the banner says how to try again");
  for(int i=0;i<kPodiumDwellTicks*3;i++) s.step(idle(),1);
  require(!s.debateFloor.active,"loss: still on the podium, nothing restarts");
  walkTo(s,kPodiumX,kPodiumZ+1.2f); walkTo(s,kPodiumX,kPodiumZ);
  for(int i=0;i<kPodiumDwellTicks+2 && !s.debateFloor.active;i++) s.step(idle(),1);
  require(s.debateFloor.active && s.debateFloorAttempts==2,"loss: stepping off and back on starts a fresh floor");
  // Leaving the Market mid-run ends it; the floor still waits.
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.debateFloor.active && debateOnFloor(s.quests) && has(s.ambientText,"lowers the lamp"),"leaving the Market mid-run ends the run and keeps the floor");
  // The counter also ends it.
  s.world.area=AreaId::Market; walkTo(s,kPodiumX,kPodiumZ+1.2f); walkTo(s,kPodiumX,kPodiumZ);
  for(int i=0;i<kPodiumDwellTicks+2 && !s.debateFloor.active;i++) s.step(idle(),1);
  require(s.debateFloor.active,"counter: the floor runs again");
  require(s.openCounter() && !s.debateFloor.active && debateOnFloor(s.quests),"opening the counter (the menu button too) ends the run and keeps the floor");
 }
 // A collapse still loses at the counter, with no floor.
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"collapse: Perfect Pressure settled first");
  for(int visit=7;visit<=8 && log.stages[kDebateQuest]==2;visit++) {
   auto in=[](bool i,float z){ Inputs x=idle(); x[0].interact=i; x[0].z=z; return x; };
   storyStep(runtime,in(false,0.f),1,log,progress,visit,StoryTrigger::Counter,false);
   storyStep(runtime,in(true,0.f),1,log,progress,visit,StoryTrigger::Counter,false);  // position 0
   storyStep(runtime,in(false,0.f),1,log,progress,visit,StoryTrigger::Counter,false);
   storyStep(runtime,in(true,0.f),1,log,progress,visit,StoryTrigger::Counter,false);  // wrong evidence
   storyStep(runtime,in(false,0.f),1,log,progress,visit,StoryTrigger::Counter,false);
   storyStep(runtime,in(true,0.f),1,log,progress,visit,StoryTrigger::Counter,false);  // dismiss
  }
  require(!debateOnFloor(log),"collapse: two collapses never earn the floor");
 }
 std::cout<<"debate_floor: "<<checks<<" checks passed\n";
 return 0;
}
