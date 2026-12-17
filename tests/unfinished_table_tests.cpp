// The Unfinished Table (story quest 14) as an event: setting her place.
// The brief at the counter starts it; at the small table by the
// Market's front door he remembers her one thing at a time, and the
// party brings each thing from wherever people kept it around the hall
// before he lets it go. Dolores walks the south-east side alone and
// follows whoever goes to get her. The debrief resolves the ending the
// sitting earned. Pinned here: the encoding and save round trip (older
// bytes read as a fresh quest), the run in isolation with several kinds
// of player, the rules for carrying, the modal, and the whole loop
// through the Session with stick input, the way a player would.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/unfinished_table.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
// --- Players. ---
// A fetcher reads each memory for think ticks, walks to the thing he is
// remembering, brings it back, and waits on the stool between memories.
// getsFriend first goes to Dolores and leads her to the spare chair,
// staying close enough that she keeps following. A sitter stays put.
struct Fetcher { int think{90}; bool getsFriend{}; bool sits{}; bool fetches{true}; };
static void walk(WorldWalker& w,float tx,float tz) {
 const float dx=tx-w.x,dz=tz-w.z,d=std::sqrt(dx*dx+dz*dz);
 if(d<=0.06f) { w.x=tx; w.z=tz; return; }
 w.x+=dx/d*0.06f; w.z+=dz/d*0.06f;
}
// Where the player wants to go this tick, or false to stay put.
static bool fetchTarget(const TableRun& r,const Fetcher& f,const WorldWalker& me,int slot,float& tx,float& tz) {
 if(f.sits) return false;
 if(f.getsFriend && r.friendState!=TableFriendState::Seated && r.nextMemory>=kTableFriendFrom && (r.friendState==TableFriendState::Following || r.carrying[static_cast<std::size_t>(slot)]<0 || !f.fetches)) {
  const float fd=std::hypot(me.x-r.friendX,me.z-r.friendZ);
  if(r.friendState!=TableFriendState::Following) { tx=r.friendX; tz=r.friendZ; return true; }
  if(fd>1.4f) return false; // let her catch up
  tx=kTableFriendChairX; tz=kTableFriendChairZ-0.3f; return true;
 }
 if(!f.fetches) { tx=kTableStoolX; tz=kTableStoolZ; return true; }
 const int open=r.openThing();
 const int carried=r.carrying[static_cast<std::size_t>(slot)];
 if(open>=0 && carried==open) { tx=kTableX; tz=kTableZ-0.6f; return true; }
 if(carried>=0 && open>=0) { const auto& d=kTableThingDefs[static_cast<std::size_t>(carried)]; tx=d.x; tz=d.z; return true; } // put a wrong one back
 if(open>=0 && r.memoryTicks>=f.think && r.onSpot(open)) {
  const auto& d=kTableThingDefs[static_cast<std::size_t>(open)]; tx=d.x; tz=d.z; return true;
 }
 tx=kTableStoolX; tz=kTableStoolZ; return true;
}
static TableRun playIsolated(int attempt,Fetcher f) {
 TableRun r; r.start(attempt);
 std::array<WorldWalker,12> w{}; w[0]={kTableStoolX,kTableStoolZ};
 int guard=0;
 while(r.active && guard++<40000) {
  r.step(w,1u);
  float tx=0.f,tz=0.f;
  if(fetchTarget(r,f,w[0],0,tx,tz)) walk(w[0],tx,tz);
 }
 return r;
}
static std::unique_ptr<Session> ready() {
 auto s=std::make_unique<Session>();
 s->opening=MarketOpening::afterOrder(); s->arena.setPresence(1); for(auto& p:s->arena.players) p.health=0;
 s->fortune.campaign=true; s->fortune.page=3; s->beginExploration(1);
 return s;
}
static void drainUntil(QuestLog& log,CampaignProgress& progress,int clock,int want) {
 for(int i=0;i<30;i++) {
  const int quest=storyPendingQuest(log,clock,StoryTrigger::Counter);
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
static int branchClock() {
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kTableQuest]==2 && storyAtBranch(kTableQuest,c,log)) return c; }
 return -1;
}
static void press(Session& s,const Inputs& in) { s.step(idle(),1); s.step(in,1); }
static void dismissCounterExtras(Session& s) {
 for(int i=0;i<8;i++) {
  s.step(idle(),1);
  if(!s.challenge.open) continue;
  auto in=idle(); in[0].dodge=true; s.step(in,1);
 }
}
static void counterAt(Session& s,int clock) {
 require(s.openCounter(),"openCounter from the Market");
 s.story.visits=clock;
 storySync(s.quests,clock,StoryTrigger::Counter);
 drainUntil(s.quests,s.progress,clock,kTableQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kTableQuest,"quest 14 is the pending counter branch");
 dismissCounterExtras(s);
}
static std::string counterText(const Session& s) {
 return storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.table);
}
static Inputs stickToward(const Session& s,float tx,float tz) {
 auto in=idle();
 const float dx=tx-s.world.walkers[0].x,dz=tz-s.world.walkers[0].z;
 in[0].x=std::abs(dx)<0.05f?0.f:std::clamp(dx*6.f,-1.f,1.f);
 in[0].z=std::abs(dz)<0.05f?0.f:std::clamp(dz*6.f,-1.f,1.f);
 return in;
}
static void walkTo(Session& s,float x,float z,int ticks) { for(int i=0;i<ticks;i++) s.step(stickToward(s,x,z),1); }
static void playSession(Session& s,Fetcher f) {
 int guard=0;
 while(s.unfinishedTable.active && guard++<40000) {
  float tx=0.f,tz=0.f;
  if(fetchTarget(s.unfinishedTable,f,s.world.walkers[0],0,tx,tz)) s.step(stickToward(s,tx,tz),1);
  else s.step(idle(),1);
 }
 require(!s.unfinishedTable.active,"the sitting ends on its own");
}
int main() {
 require(validUnfinishedTable(),"the quest 14 encoding fits the marks byte, older bytes read fresh, and the table, her things and Dolores's walk fit the hall");
 require(validQuestRecords(),"the quest records validate with quest 14 as a chain quest");
 // --- Save. ---
 {
  QuestLog log; tableRecord(log,6,true);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(tableLogged(back) && tablePlaced(back)==6 && tableFriendSat(back) && tableEarnedOption(back)==1,"the log survives a save");
  tableRecord(log,4,false);
  require(tablePlaced(log)==4 && !tableFriendSat(log) && tableEarnedOption(log)==0,"four things on his own is quiet remembrance");
  tableRecord(log,3,true);
  require(tableEarnedOption(log)==-1,"three things is not enough to tell, even with Dolores");
  QuestLog old; old.discover(14); old.activate(14); old.marks[14]=2; // a byte from before the sitting
  require(tableChainStep(old)==0 && !tableSitting(old) && tableEarnedOption(old)==-1,"an older byte reads as a fresh quest");
 }
 // --- The run in isolation. ---
 {
  const auto a=playIsolated(7,Fetcher{}),b=playIsolated(7,Fetcher{});
  require(a.placed==b.placed && a.order==b.order,"one sitting is one order of memories: deterministic");
  bool differs=false;
  for(int k=0;k<8 && !differs;k++) { TableRun x; x.start(100+k); TableRun y; y.start(7); differs=x.order!=y.order; }
  require(differs,"another sitting remembers in another order");
  {
   TableRun r; r.start(3); auto sorted=r.order; std::sort(sorted.begin(),sorted.end());
   bool perm=true; for(int k=0;k<kTableThings;k++) perm=perm && sorted[static_cast<std::size_t>(k)]==k;
   require(perm,"he remembers each of her six things once");
  }
  const int runs=300;
  struct Row { const char* name; Fetcher f; int earned[3]{}; int sum{}; int friendSat{}; int maxTicks{}; };
  Row rows[]={{"reads 1.5 s, then fetches",{90,false,false,true}},{"reads 5 s",{300,false,false,true}},{"reads 10 s",{600,false,false,true}},
   {"reads 20 s",{1200,false,false,true}},{"gets Dolores mid-sitting, reads 1.5 s",{90,true,false,true}},{"gets Dolores mid-sitting, reads 5 s",{300,true,false,true}},{"gets Dolores mid-sitting, reads 10 s",{600,true,false,true}},
   {"gets Dolores, never fetches",{90,true,false,false}},{"sits on the stool",{0,false,true,true}}};
  for(auto& row:rows) {
   for(int k=0;k<runs;k++) {
    const auto r=playIsolated(k,row.f);
    require(!r.active && r.placed+r.letGo==kTableThings,"every sitting goes through all six memories");
    row.earned[tableEarnedOptionFor(true,r.placed,r.friendSeated())+1]++; row.sum+=r.placed;
    if(r.friendSeated()) ++row.friendSat;
    row.maxTicks=std::max(row.maxTicks,r.tick);
   }
   std::printf("  %-34s mean placed %.2f | none %d, remembrance %d, friendship %d | Dolores sat %d | longest %.0f s\n",row.name,1.0*row.sum/runs,row.earned[0],row.earned[1],row.earned[2],row.friendSat,row.maxTicks/60.0);
  }
  require(rows[0].earned[1]==runs,"a player who reads the memory and goes sets the whole place");
  require(rows[1].earned[1]==runs,"five seconds to think still sets the place");
  require(rows[2].earned[1]>=runs*9/10,"ten seconds to think still sets most of it");
  require(rows[3].earned[0]*10>=runs*9,"twenty seconds to think lets him give up on the far things: no ending nine times in ten");
  require(rows[4].earned[2]==runs && rows[4].friendSat==runs,"getting Dolores mid-sitting and fetching earns A new friendship");
  require(rows[5].earned[2]*10>=runs*9,"even a slower reader who gets Dolores earns it nine times in ten");
  require(rows[6].friendSat==runs,"leading Dolores fits inside the memories even for a ten-second reader: the window is generous on purpose");
  require(rows[7].earned[0]==runs && rows[7].friendSat==runs,"Dolores at the table without her things is not an ending");
  require(rows[8].earned[0]==runs && rows[8].sum==0,"sitting still sets nothing");
  require(rows[0].maxTicks<60*90,"a sitting where you keep up lasts under a minute and a half");
 }
 // --- The rules: earshot, carrying, swapping, Not yet, letting go, Dolores. ---
 {
  TableRun r; r.start(5);
  std::array<WorldWalker,12> w{}; w[0]={kTableStoolX,kTableStoolZ};
  require(r.step(w,1u)==TableEvent::Begin && r.inEarshot,"the stool is in earshot and he begins");
  // He waits for someone to sit with him before the first memory.
  w[0]={kTableX+kTableEarshot+0.3f,kTableZ};
  for(int i=0;i<kTableLeadTicks+60;i++) r.step(w,1u);
  require(r.openThing()<0 && has(tableGoalText(r),"waiting for someone to sit with him"),"out of earshot, he does not start remembering");
  w[0]={kTableStoolX,kTableStoolZ};
  TableEvent ev=r.step(w,1u);
  require(ev==TableEvent::Remember && r.openThing()==r.order[0],"back at the table, the first memory opens");
  require(has(tableGoalText(r),kTableThingDefs[static_cast<std::size_t>(r.order[0])].memory),"the guide carries the memory");
  const int open=r.order[0], later=r.order[1];
  auto standOn=[&](TableRun& run,std::array<WorldWalker,12>& ww,int thing,TableEvent want) {
   ww[0]={kTableThingDefs[static_cast<std::size_t>(thing)].x,kTableThingDefs[static_cast<std::size_t>(thing)].z};
   TableEvent e=TableEvent::None; int n=0;
   while(e!=want && n++<kTablePickDwell+5) e=run.step(ww,1u);
   return n;
  };
  // Walking straight across a thing does not pick it up.
  {
   TableRun x=r; std::array<WorldWalker,12> v=w;
   const auto& d=kTableThingDefs[static_cast<std::size_t>(later)];
   v[0]={d.x-1.f,d.z};
   for(int i=0;i<40;i++) { x.step(v,1u); walk(v[0],d.x+1.f,d.z); }
   require(x.carrying[0]<0 && x.onSpot(later),"walking straight past a thing does not pick it up");
  }
  // Pick up a later thing: he says not yet at the table, once.
  require(standOn(r,w,later,TableEvent::Picked)==kTablePickDwell && r.carrying[0]==later && !r.onSpot(later),"standing on a thing for a moment picks it up");
  w[0]={kTableX,kTableZ-0.6f};
  require(r.step(w,1u)==TableEvent::NotYet && r.carrying[0]==later,"a thing he has not remembered yet is not taken");
  require(r.step(w,1u)==TableEvent::None,"he says not yet once a carry");
  // Standing on the right one while carrying does nothing; put the wrong one back first.
  {
   TableRun x=r; std::array<WorldWalker,12> v=w;
   v[0]={kTableThingDefs[static_cast<std::size_t>(open)].x,kTableThingDefs[static_cast<std::size_t>(open)].z};
   for(int i=0;i<60;i++) x.step(v,1u);
   require(x.carrying[0]==later && x.onSpot(open),"one thing at a time: standing on another does nothing while carrying");
  }
  standOn(r,w,later,TableEvent::PutBack);
  require(r.carrying[0]<0 && r.onSpot(later),"standing on its own spot again puts it back");
  for(int i=0;i<60;i++) r.step(w,1u);
  require(r.carrying[0]<0,"a thing just put back is not picked up again while you stand there");
  standOn(r,w,open,TableEvent::Picked);
  require(r.carrying[0]==open,"carrying the one he is remembering");
  w[0]={kTableX,kTableZ-0.6f};
  require(r.step(w,1u)==TableEvent::Placed && r.placed==1 && r.carrying[0]<0 && r.things[static_cast<std::size_t>(open)]==TableThingState::Placed,"the thing he is remembering is set at her place");
  require(!r.onSpot(open),"a placed thing stays at her place");
  // The next memory, carried and then let go.
  int guard=0; while(r.openThing()!=later && guard++<1000) r.step(w,1u);
  require(r.openThing()==later,"the next memory opens after a quiet moment");
  standOn(r,w,later,TableEvent::Picked);
  require(r.carrying[0]==later,"carrying the second");
  guard=0; ev=TableEvent::None; while(ev!=TableEvent::LetGo && guard++<3000) { ev=r.step(w,1u); if(r.memoryTicks==kTableWindowTicks-kTableFadingTicks+1) require(has(tableGoalText(r),"starting to let it go"),"the guide says when he is letting it go"); }
  require(ev==TableEvent::LetGo && r.letGo==1 && r.carrying[0]<0 && !r.onSpot(later),"too slow: he lets it go, and it is gone from your hands");
  require(has(tableEventText(r,TableEvent::LetGo),"laugh at me"),"letting go is a quiet line, not a failure");
  // Dolores: she wanders, follows, waits when left, and sits.
  TableRun d; d.start(1);
  std::array<WorldWalker,12> p{}; p[0]={kTableStoolX,kTableStoolZ};
  const float fx0=d.friendX, fz0=d.friendZ;
  for(int i=0;i<120;i++) d.step(p,1u);
  require(d.friendState==TableFriendState::Wandering && (d.friendX!=fx0 || d.friendZ!=fz0),"Dolores walks her loop");
  p[0]={d.friendX,d.friendZ};
  require(d.step(p,1u)==TableEvent::FriendNotYet && d.friendState==TableFriendState::Wandering,"early in the sitting she says not yet");
  p[0]={d.friendX,d.friendZ};
  require(d.step(p,1u)!=TableEvent::FriendNotYet,"she says it once while you stand with her");
  d.nextMemory=kTableFriendFrom; // he is on his third memory
  p[0]={d.friendX,d.friendZ}; d.step(p,1u);
  require(d.friendState==TableFriendState::Following,"walking up to her, she follows");
  p[0]={d.friendX+kTableFriendLose+0.5f,d.friendZ}; d.step(p,1u);
  require(d.friendState==TableFriendState::Waiting,"walk off too far and she waits");
  const float wx=d.friendX; for(int i=0;i<60;i++) d.step(p,1u);
  require(d.friendX==wx,"waiting, she stays where she is");
  p[0]={d.friendX,d.friendZ}; d.step(p,1u);
  require(d.friendState==TableFriendState::Following,"go back for her and she follows again");
  guard=0;
  while(d.friendState!=TableFriendState::Seated && guard++<4000) {
   d.step(p,1u);
   if(std::hypot(p[0].x-d.friendX,p[0].z-d.friendZ)<1.4f) walk(p[0],kTableFriendChairX,kTableFriendChairZ-0.3f);
  }
  require(d.friendSeated() && d.friendX==kTableFriendChairX,"led to the spare chair, she sits");
  // Two players: one fetches, the other gets Dolores.
  TableRun t; t.start(9);
  std::array<WorldWalker,12> q{}; q[0]={kTableStoolX,kTableStoolZ}; q[1]=q[0];
  Fetcher fetch{90,false,false,true}, lead{90,true,false,false};
  guard=0;
  while(t.active && guard++<40000) {
   t.step(q,3u);
   float tx=0.f,tz=0.f;
   if(fetchTarget(t,fetch,q[0],0,tx,tz)) walk(q[0],tx,tz);
   if(fetchTarget(t,lead,q[1],1,tx,tz)) walk(q[1],tx,tz);
  }
  require(t.placed==kTableThings && t.friendSeated(),"two players, one fetching and one leading Dolores, set the whole place and bring her");
  // A companion slot neither carries nor leads.
  TableRun c; c.start(9); std::array<WorldWalker,12> cw{}; cw[0]={kTableStoolX,kTableStoolZ}; cw[1]=cw[0];
  guard=0;
  while(c.active && guard++<40000) { c.step(cw,1u); float tx=0.f,tz=0.f; if(fetchTarget(c,fetch,cw[1],1,tx,tz)) walk(cw[1],tx,tz); }
  require(c.placed==0 && c.carrying[1]<0,"a companion slot neither carries nor sets anything");
 }
 // --- The modal. ---
 {
  QuestLog log; log.discover(14); log.activate(14); TableModal m;
  const std::array<const char*,3> beats{{"b1","b2","b3"}};
  m.begin(TableStage::Brief);
  const auto brief=m.text(beats,log);
  require(has(brief,"Sit with him") && has(brief,"Not now") && has(brief,"front door") && has(brief,"Dolores") && has(brief,"b3"),"the brief says where to go, what to do and who Dolores is");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==TableOutcome::Closed && m.deferredAt==10 && !tableSitting(log),"Not now defers and starts nothing");
  m.begin(TableStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==TableOutcome::Started && tableSitting(log) && m.deferredAt==11,"Sit with him starts it and defers the debrief");
  m.begin(TableStage::Debrief);
  require(has(m.text(beats,log),"still at the small table") && has(m.text(beats,log),"Go and sit with him") && has(m.text(beats,log),"(set more of her place first)"),"with no log, the debrief says go and sit");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==TableOutcome::Open && log.stages[14]==2,"Tell the cook with nothing set resolves nothing");
  tableRecord(log,2,false);
  require(has(m.text(beats,log),"2 of her 6") && has(m.text(beats,log),"where people kept them"),"a thin log says so");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==TableOutcome::Open,"a thin log resolves nothing");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==TableOutcome::Started && tableSitting(log) && !tableLogged(log),"Sit with him again clears the old log");
  tableRecord(log,5,false); m.begin(TableStage::Debrief);
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==TableOutcome::Resolved && m.option==0,"four or more on his own earns Quiet remembrance");
  tableRecord(log,4,true); m.begin(TableStage::Debrief);
  require(has(m.text(beats,log),"Dolores sat down"),"the debrief says Dolores stayed");
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==TableOutcome::Resolved && m.option==1,"four or more with Dolores earns A new friendship");
  tableRecord(log,1,true); m.attempts=TableModal::kMaxAttempts; m.begin(TableStage::Debrief);
  require(has(m.text(beats,log),"all 3 sittings used") && has(m.text(beats,log),"(he did not stay long)"),"the rows say the sittings are used up");
  m.step(idle(),1,14,log); r=m.step(confirmOn(),1,14,log);
  require(r==TableOutcome::Resolved && m.option==2,"with no sittings left, a thin log closes as He stops appearing");
  m.attempts=0;
  m.begin(TableStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==TableOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(TableStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==TableOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 // --- The whole loop through the Session. ---
 const int clock=branchClock();
 std::printf("  quest 14 branch at counter visit %d\n",clock);
 require(clock==19,"quest 14 reaches its branch on counter visit 19");
 struct Scenario { int option; bool getsFriend; const char* ending; };
 const Scenario scenarios[]={{0,false,"Quiet remembrance"},{1,true,"A new friendship"}};
 for(const auto& sc:scenarios) {
  const std::string tag=sc.ending;
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.table.open() && s.storyQuests.table.stage==TableStage::Brief,tag+": the brief opens at the counter");
  require(has(counterText(s),"Sit with him"),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(tableQuestLive(s.quests) && tableSitting(s.quests) && !s.storyQuests.table.open(),tag+": sitting");
  require(has(counterText(s),"small table by the front door"),tag+": the counter says where the table is");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  s.world.area=AreaId::Market;
  s.world.walkers[0]={-2.f,3.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(!s.unfinishedTable.active && has(s.explorationGuideText(1),"stool at the end of his table"),tag+": the guide points at the stool");
  walkTo(s,kTableStoolX,kTableStoolZ,240);
  require(s.unfinishedTable.active,tag+": sitting on the stool starts it");
  require(has(s.explorationGoal(),"The Unfinished Table"),tag+": his memories own the guide");
  Fetcher f; f.think=90; f.getsFriend=sc.getsFriend;
  playSession(s,f);
  require(tableLogged(s.quests) && tablePlaced(s.quests)==kTableThings,tag+": a player who keeps up sets the whole place");
  require(tableFriendSat(s.quests)==sc.getsFriend,tag+": Dolores sits only if someone went to get her");
  require(has(s.ambientText,"Tell the cook at the counter"),tag+": the banner sends the party to the counter");
  for(int i=0;i<120;i++) s.step(stickToward(s,kTableStoolX,kTableStoolZ),1);
  require(!s.unfinishedTable.active,tag+": a logged sitting does not restart");
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kTableQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.table.open() && s.storyQuests.table.stage==TableStage::Debrief,tag+": the debrief opens");
  require(has(counterText(s),"6 of her 6 things"),tag+": the debrief reads the log");
  press(s,confirmOn());
  require(s.quests.stages[kTableQuest]==3 && s.quests.choices[kTableQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kTableQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!tableQuestLive(s.quests),tag+": the quest is closed once told");
 }
 // Leaving mid-sitting (the counter, or the district) keeps no log, and the table waits.
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kTableQuest);
  tableStart(s.quests); s.story.visits=clock;
  s.world.area=AreaId::Market;
  s.world.walkers[0]={kTableStoolX,kTableStoolZ}; for(int i=0;i<kTableStoolDwell+5;i++) s.step(idle(),1);
  require(s.unfinishedTable.active,"mid-sitting");
  for(int i=0;i<300;i++) s.step(idle(),1);
  require(s.openCounter(),"the counter opens mid-sitting");
  require(!s.unfinishedTable.active && tableSitting(s.quests) && !tableLogged(s.quests),"opening the counter ends the sitting with no log and keeps the table waiting");
  storySync(s.quests,s.story.visits,StoryTrigger::Counter); drainUntil(s.quests,s.progress,s.story.visits,kTableQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.table.open() && s.storyQuests.table.stage==TableStage::Debrief && has(counterText(s),"still at the small table"),"the counter mid-sitting shows the empty log");
  { auto back=idle(); back[0].dodge=true; s.step(back,1); }
  require(!s.storyQuests.table.open() && !s.counterStoryWaiting(),"Circle backs out of the debrief for this visit");
  require(s.beginExploration(1),"back out");
  s.world.area=AreaId::Market; s.world.walkers[0]={kTableStoolX,kTableStoolZ-0.8f}; s.step(idle(),1);
  walkTo(s,kTableStoolX,kTableStoolZ,120);
  require(s.unfinishedTable.active,"sitting back down starts a fresh sitting");
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.unfinishedTable.active && !tableLogged(s.quests),"leaving the Market ends the sitting with no log");
  require(has(s.ambientText,"ready"),"the banner says the table waits");
 }
 std::cout<<"unfinished_table: "<<checks<<" checks passed\n";
 return 0;
}
