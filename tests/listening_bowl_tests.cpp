// The Listening Bowl (story quest 10) as an event: holding the room.
// The brief at the counter starts it; on the bench in the Market's
// north-west corner a regular tells the practitioner his week in ten
// parts, and the party keeps the room quiet enough for him to say it:
// stay in earshot to hear a part, and walk out to meet anything loud
// before it reaches the bench. The debrief resolves the ending the
// sitting earned. Pinned here: the encoding and save round trip (older
// bytes read as a fresh quest), the run in isolation with several kinds
// of player, the modal, and the whole loop through the Session with
// stick input, the way a player would.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/listening_bowl.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
// --- Players. ---
// A guard notices a loud thing react ticks after it appears, walks
// straight at the one closest to reaching the bench, and goes back next
// to the bench when nothing loud is coming. letSkeptic leaves the grey
// coat alone. A chaser does the same but never goes back. A sitter
// stays on the stool. The walk is 0.06 a tick, the game's walk speed.
struct Guard { int react{20}; bool letSkeptic{}; bool returns{true}; bool sits{}; };
static constexpr float kHomeX=kListenBenchX, kHomeZ=kListenBenchZ+0.5f;
// Where the guard wants to go this tick, or false to stay put.
static bool guardTarget(const ListeningRun& r,const Guard& g,float& tx,float& tz) {
 if(g.sits) return false;
 int best=-1; float bestT=1e9f;
 for(int k=0;k<kListenMaxNoise;k++) {
  const auto& z=r.noises[static_cast<std::size_t>(k)];
  if(!z.live || z.leaving || z.ticks<g.react) continue;
  if(g.letSkeptic && z.kind==ListenNoiseKind::Skeptic) continue;
  const float t=(listenBenchDistance(z.x,z.z)-kListenNoiseReach)/z.def().speed;
  if(t<bestT) { bestT=t; best=k; }
 }
 if(best>=0) { tx=r.noises[static_cast<std::size_t>(best)].x; tz=r.noises[static_cast<std::size_t>(best)].z; return true; }
 if(!g.returns) return false;
 tx=kHomeX; tz=kHomeZ; return true;
}
static void walk(WorldWalker& w,float tx,float tz) {
 const float dx=tx-w.x,dz=tz-w.z,d=std::sqrt(dx*dx+dz*dz);
 if(d<=0.06f) { w.x=tx; w.z=tz; return; }
 w.x+=dx/d*0.06f; w.z+=dz/d*0.06f;
}
static ListeningRun playIsolated(int attempt,Guard g) {
 ListeningRun r; r.start(attempt);
 std::array<WorldWalker,12> w{}; w[0]={kListenStoolX,kListenStoolZ};
 int guard=0;
 while(r.active && guard++<20000) {
  r.step(w,1u);
  float tx=0.f,tz=0.f;
  if(guardTarget(r,g,tx,tz)) walk(w[0],tx,tz);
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kListeningQuest]==2 && storyAtBranch(kListeningQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kListeningQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kListeningQuest,"quest 10 is the pending counter branch");
 dismissCounterExtras(s);
}
static std::string counterText(const Session& s) {
 return storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.listening);
}
static Inputs stickToward(const Session& s,float tx,float tz) {
 auto in=idle();
 const float dx=tx-s.world.walkers[0].x,dz=tz-s.world.walkers[0].z;
 in[0].x=std::abs(dx)<0.05f?0.f:std::clamp(dx*6.f,-1.f,1.f);
 in[0].z=std::abs(dz)<0.05f?0.f:std::clamp(dz*6.f,-1.f,1.f);
 return in;
}
static void walkTo(Session& s,float x,float z,int ticks) { for(int i=0;i<ticks;i++) s.step(stickToward(s,x,z),1); }
static void playSession(Session& s,Guard g) {
 int guard=0;
 while(s.listening.active && guard++<20000) {
  float tx=0.f,tz=0.f;
  if(guardTarget(s.listening,g,tx,tz)) s.step(stickToward(s,tx,tz),1);
  else s.step(idle(),1);
 }
 require(!s.listening.active,"the sitting ends on its own");
}
int main() {
 require(validListeningBowl(),"the quest 10 encoding fits the marks byte, older bytes read fresh, the stool hears and the noise starts outside earshot");
 require(validQuestRecords(),"the quest records validate with quest 10 as a chain quest");
 // --- Save. ---
 {
  QuestLog log; listenRecord(log,9,true);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(listenLogged(back) && listenHeard(back)==9 && listenSkepticSpoke(back) && listenEarnedOption(back)==0,"the log survives a save");
  listenRecord(log,10,false);
  require(listenHeard(log)==10 && !listenSkepticSpoke(log),"all ten parts fit, and the grey coat bit clears");
  listenRecord(log,5,false);
  require(listenEarnedOption(log)==2,"five parts is unclear");
  listenRecord(log,3,false);
  require(listenEarnedOption(log)==-1,"three parts is not enough to tell");
  QuestLog old; old.discover(10); old.activate(10); old.marks[10]=2; // a byte from before the sitting
  require(listenChainStep(old)==0 && !listenSitting(old) && listenEarnedOption(old)==-1,"an older byte reads as a fresh quest");
 }
 // --- The run in isolation. ---
 {
  Guard quick; quick.react=20;
  const auto a=playIsolated(7,quick),b=playIsolated(7,quick);
  require(a.heard==b.heard && a.results==b.results && a.cueCount==b.cueCount,"one sitting is one week of noise: deterministic");
  bool differs=false;
  for(int k=0;k<8 && !differs;k++) { ListeningRun x; x.start(100+k); ListeningRun y; y.start(7); differs=x.cues[1].tick!=y.cues[1].tick || x.cues[1].spawn!=y.cues[1].spawn; }
  require(differs,"another sitting is another week of noise");
  {
   ListeningRun r; r.start(3);
   int skeptics=0, firstPart=0;
   for(int c=0;c<r.cueCount;c++) {
    const auto& cue=r.cues[static_cast<std::size_t>(c)];
    if(cue.kind==ListenNoiseKind::Skeptic) ++skeptics;
    if(cue.tick<kListenLeadTicks+kListenPartTicks) ++firstPart;
   }
   require(skeptics==1,"the grey coat comes once");
   require(firstPart==0,"the first part is quiet");
  }
  const int runs=300;
  struct Row { const char* name; Guard g; int earned[4]{}; int sum{}; int skeptic{}; };
  Row rows[]={{"guard, 1/3 s to notice",{20,false,true,false}},{"guard, 1/2 s to notice",{30,false,true,false}},{"guard, 3/4 s to notice",{45,false,true,false}},
   {"guard, 1 s to notice",{60,false,true,false}},{"guard, lets the grey coat by",{20,true,true,false}},{"chases, never comes back",{20,false,false,false}},{"sits on the stool",{0,false,true,true}}};
  for(auto& row:rows) {
   for(int k=0;k<runs;k++) {
    const auto r=playIsolated(k,row.g);
    require(!r.active && r.heard+r.lost==kListenParts,"every sitting runs all ten parts");
    row.earned[listenEarnedOptionFor(true,r.heard)+1]++; row.sum+=r.heard;
    if(r.skepticSpoke) ++row.skeptic;
   }
   std::printf("  %-30s mean heard %.2f | none %d, comfort %d, unclear %d | grey coat spoke %d\n",row.name,1.0*row.sum/runs,row.earned[0],row.earned[1],row.earned[3],row.skeptic);
  }
  require(rows[0].earned[1]*10>=runs*9,"a guard who notices in a third of a second earns Comfort in at least nine sittings in ten");
  require(rows[1].earned[1]*10>=runs*7,"a guard who notices in half a second earns Comfort in at least seven in ten");
  require(rows[2].earned[1]+rows[2].earned[3]>=runs*9/10,"a slower guard still earns an ending nine times in ten");
  require(rows[2].earned[1]*2<runs,"but Comfort takes quicker attention: under half the time at three quarters of a second");
  require(rows[4].skeptic==runs && rows[4].earned[1]*10>=runs*8,"letting the grey coat by costs a part, not the ending, and he always gets to speak");
  require(rows[0].skeptic*20<=runs,"meeting him keeps him from the bench");
  require(rows[5].earned[1]==0 && rows[5].earned[3]==0,"chasing noise without coming back hears nothing worth telling");
  require(rows[6].earned[1]==0 && rows[6].earned[3]==0 && rows[6].skeptic==runs,"sitting still hears only the quiet first part");
 }
 // --- The rules: earshot, meeting, drowning, two players. ---
 {
  ListeningRun r; r.start(5);
  std::array<WorldWalker,12> w{}; w[0]={kListenStoolX,kListenStoolZ};
  r.step(w,1u);
  require(r.inEarshot,"the stool is in earshot");
  w[0]={kListenBenchX+kListenEarshot+0.2f,kListenBenchZ}; r.step(w,1u);
  require(!r.inEarshot,"a step past the earshot ring is out of it");
  // Run to the first loud thing's arrival with the player out of the way.
  w[0]={kListenBenchX,kListenBenchZ+kListenEarshot+1.f};
  int guard=0; while(r.approaching()==0 && guard++<5000) r.step(w,1u);
  require(r.approaching()==1 && r.part()==1,"the first loud thing comes in the second part");
  int k=-1; for(int i=0;i<kListenMaxNoise;i++) if(r.noises[static_cast<std::size_t>(i)].live) k=i;
  // Stand right in its path: it goes quiet.
  ListeningRun h=r; std::array<WorldWalker,12> v=w;
  v[0]={h.noises[static_cast<std::size_t>(k)].x,h.noises[static_cast<std::size_t>(k)].z}; h.step(v,1u);
  require(h.hushed==1 && h.noises[static_cast<std::size_t>(k)].leaving && h.drowned[1]==0,"meeting a loud thing quiets it");
  // Leave it be: it reaches the bench and that part is lost.
  guard=0; while(r.drowned[1]==0 && guard++<5000) r.step(w,1u);
  require(r.drowned[1]==1 && listenBenchDistance(r.noises[static_cast<std::size_t>(k)].x,r.noises[static_cast<std::size_t>(k)].z)>kListenEarshot,"a loud thing drowns him from outside earshot");
  // Two players: one guards while the other listens.
  ListeningRun t; t.start(9);
  std::array<WorldWalker,12> p{}; p[0]={kListenStoolX,kListenStoolZ}; p[1]=p[0];
  guard=0;
  while(t.active && guard++<20000) {
   t.step(p,3u);
   float tx=0.f,tz=0.f; Guard g; g.react=30;
   ListeningRun view=t; // the second player only chases
   if(guardTarget(view,g,tx,tz) && !(tx==kHomeX && tz==kHomeZ)) walk(p[1],tx,tz);
  }
  require(t.heard>=kListenComfort,"two players, one listening and one guarding, hear the week");
  ListeningRun c; c.start(9); std::array<WorldWalker,12> q{}; q[0]={kListenStoolX,kListenStoolZ}; q[1]={kListenStoolX,kListenStoolZ};
  guard=0; while(c.active && guard++<20000) { c.step(q,1u); float tx=0.f,tz=0.f; Guard g; g.react=30; if(guardTarget(c,g,tx,tz) && !(tx==kHomeX && tz==kHomeZ)) walk(q[1],tx,tz); }
  require(c.heard<=1,"a companion slot neither listens nor quiets anyone");
 }
 // --- The modal. ---
 {
  QuestLog log; log.discover(10); log.activate(10); ListeningModal m;
  const std::array<const char*,2> beats{{"b1","b2"}};
  m.begin(ListenStage::Brief);
  const auto brief=m.text(beats,log);
  require(has(brief,"Sit with them") && has(brief,"Not now") && has(brief,"north-west corner") && has(brief,"cannot do both"),"the brief says where to go and what it costs");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==ListenOutcome::Closed && m.deferredAt==10 && !listenSitting(log),"Not now defers and starts nothing");
  m.begin(ListenStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==ListenOutcome::Started && listenSitting(log) && m.deferredAt==11,"Sit with them starts it and defers the debrief");
  m.begin(ListenStage::Debrief);
  require(has(m.text(beats,log),"still on the bench") && has(m.text(beats,log),"Go and sit with them") && has(m.text(beats,log),"(hear more of his week first)"),"with no log, the debrief says go and sit");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==ListenOutcome::Open && log.stages[10]==2,"Tell her with nothing heard resolves nothing");
  listenRecord(log,2,false);
  require(has(m.text(beats,log),"2 of 10") && has(m.text(beats,log),"lost to the room"),"a thin log says so");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==ListenOutcome::Open,"a thin log resolves nothing");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==ListenOutcome::Started && listenSitting(log) && !listenLogged(log),"Sit with them again clears the old log");
  listenRecord(log,8,false); m.begin(ListenStage::Debrief);
  require(!has(m.text(beats,log),"grey coat"),"no grey coat row when he never reached the bench");
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==ListenOutcome::Resolved && m.option==0,"seven or more parts earns Comfort");
  listenRecord(log,8,true); m.begin(ListenStage::Debrief);
  require(has(m.text(beats,log),"Let the man in the grey coat have his say") && has(m.text(beats,log),"still saying it"),"the grey coat at the bench opens his row");
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==ListenOutcome::Resolved && m.option==0,"the tell row still earns Comfort");
  m.begin(ListenStage::Debrief); m.step(idle(),1,13,log); m.step(stick(1.f),1,13,log); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==ListenOutcome::Resolved && m.option==1,"the grey coat row earns Skepticism");
  listenRecord(log,1,true); m.begin(ListenStage::Debrief); m.step(idle(),1,13,log); m.step(stick(1.f),1,13,log); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==ListenOutcome::Resolved && m.option==1,"the grey coat row is open whatever the count");
  listenRecord(log,5,false); m.begin(ListenStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==ListenOutcome::Resolved && m.option==2,"four to six parts earns Unclear");
  listenRecord(log,1,false); m.attempts=ListeningModal::kMaxAttempts; m.begin(ListenStage::Debrief);
  require(has(m.text(beats,log),"all 3 sittings used"),"the retry row says the sittings are used up");
  m.step(idle(),1,14,log); r=m.step(confirmOn(),1,14,log);
  require(r==ListenOutcome::Resolved && m.option==2,"with no sittings left, a thin log closes as Unclear");
  m.attempts=0;
  m.begin(ListenStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==ListenOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(ListenStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==ListenOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 // --- The whole loop through the Session. ---
 const int clock=branchClock();
 require(clock==15,"quest 10 reaches its branch on counter visit 15");
 struct Scenario { int option; bool letSkeptic; const char* ending; };
 const Scenario scenarios[]={{0,false,"Comfort"},{1,true,"Skepticism"}};
 for(const auto& sc:scenarios) {
  const std::string tag=sc.ending;
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.listening.open() && s.storyQuests.listening.stage==ListenStage::Brief,tag+": the brief opens at the counter");
  require(has(counterText(s),"Sit with them"),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(listenQuestLive(s.quests) && listenSitting(s.quests) && !s.storyQuests.listening.open(),tag+": sitting");
  require(has(counterText(s),"empty stool"),tag+": the counter says where the bench is");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  s.world.area=AreaId::Market;
  s.world.walkers[0]={-2.f,-3.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(!s.listening.active && has(s.explorationGuideText(1),"empty stool"),tag+": the guide points at the stool");
  walkTo(s,kListenStoolX,kListenStoolZ,240);
  require(s.listening.active,tag+": sitting on the stool starts it");
  require(has(s.explorationGoal(),"The Listening Bowl"),tag+": his week owns the guide");
  for(int i=0;i<kListenLeadTicks+20;i++) s.step(stickToward(s,kHomeX,kHomeZ),1);
  require(has(s.explorationGoal(),"Monday the landlord"),tag+": in earshot, the guide carries what he says");
  Guard g; g.react=20; g.letSkeptic=sc.letSkeptic;
  playSession(s,g);
  require(listenLogged(s.quests) && listenHeard(s.quests)>=kListenComfort,tag+": an attentive guard hears the week");
  require(listenSkepticSpoke(s.quests)==sc.letSkeptic,tag+": the grey coat reaches the bench only if let by");
  require(has(s.ambientText,"Tell her at the counter"),tag+": the banner sends the party to the counter");
  for(int i=0;i<120;i++) s.step(stickToward(s,kListenStoolX,kListenStoolZ),1);
  require(!s.listening.active,tag+": a logged sitting does not restart");
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kListeningQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.listening.open() && s.storyQuests.listening.stage==ListenStage::Debrief,tag+": the debrief opens");
  require(has(counterText(s),"parts of his week"),tag+": the debrief reads the log");
  if(sc.letSkeptic) { s.step(idle(),1); s.step(stick(1.f),1); s.step(idle(),1); }
  press(s,confirmOn());
  require(s.quests.stages[kListeningQuest]==3 && s.quests.choices[kListeningQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the chosen ending");
  require(std::string(storyOption(kListeningQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!listenQuestLive(s.quests),tag+": the quest is closed once told");
 }
 // Leaving mid-sitting (the counter, or the district) keeps no log, and the bench waits.
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kListeningQuest);
  listenStart(s.quests); s.story.visits=clock;
  s.world.area=AreaId::Market;
  s.world.walkers[0]={kListenStoolX,kListenStoolZ}; for(int i=0;i<kListenStoolDwell+5;i++) s.step(idle(),1);
  require(s.listening.active,"mid-sitting");
  for(int i=0;i<300;i++) s.step(idle(),1);
  require(s.openCounter(),"the counter opens mid-sitting");
  require(!s.listening.active && listenSitting(s.quests) && !listenLogged(s.quests),"opening the counter ends the sitting with no log and keeps the bench waiting");
  storySync(s.quests,s.story.visits,StoryTrigger::Counter); drainUntil(s.quests,s.progress,s.story.visits,kListeningQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.listening.open() && s.storyQuests.listening.stage==ListenStage::Debrief && has(counterText(s),"still on the bench"),"the counter mid-sitting shows the empty log");
  { auto back=idle(); back[0].dodge=true; s.step(back,1); }
  require(!s.storyQuests.listening.open() && !s.counterStoryWaiting(),"Circle backs out of the debrief for this visit");
  require(s.beginExploration(1),"back out");
  s.world.area=AreaId::Market; s.world.walkers[0]={kListenStoolX,kListenStoolZ+0.8f}; s.step(idle(),1);
  walkTo(s,kListenStoolX,kListenStoolZ,120);
  require(s.listening.active,"sitting back down starts a fresh sitting");
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.listening.active && !listenLogged(s.quests),"leaving the Market ends the sitting with no log");
  require(has(s.ambientText,"whole week"),"the banner says the sitting needs the whole week");
 }
 std::cout<<"listening_bowl: "<<checks<<" checks passed\n";
 return 0;
}
