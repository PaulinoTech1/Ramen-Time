// Text-bombardment milestone (Boss directive 2026-11-14, demo Sun
// Nov 15): at any moment the player sees ONE focused text surface.
// Secondary text is suppressed or queued, never stacked alongside.
// This suite pins the native side of the rule: the world-branch
// transient first lines the Java HudFocus predicates rely on, the
// Geno/cinematic title partition, the plain-guide first-line guard,
// and the measured bounds behind the dump guard (guide, map, and, in
// later batches, the counter compositions). The Java predicates
// themselves are pinned by tests/java/HudFocusChecks.java; the two
// JNI-composed first lines (GENO'S LESSON, WORCESTER) are recorded
// mirror pairs in DECISIONS.md, pinned here through the branch
// functions the JNI calls. Bounds carry headroom above the measured
// maxima (guide 55 lines / 3835 chars, map 50 lines / 2346 chars):
// they catch stacking regressions, not single-line content growth.
#include <array>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
static std::vector<std::string> linesOf(const std::string& text) {
 std::vector<std::string> out; std::size_t at=0;
 while(at<text.size()) { const auto nl=text.find('\n',at); if(nl==std::string::npos) { out.push_back(text.substr(at)); break; } out.push_back(text.substr(at,nl-at)); at=nl+1; }
 return out;
}
static std::string firstLine(const std::string& text) {
 const auto nl=text.find('\n'); return nl==std::string::npos?text:text.substr(0,nl);
}
static bool startsWith(const std::string& text,const char* prefix) { return text.rfind(prefix,0)==0; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void measureBounds(const std::string& text,std::size_t& ml,std::size_t& mc,std::size_t& mll) {
 const auto ls=linesOf(text);
 ml=std::max(ml,ls.size()); mc=std::max(mc,text.size());
 for(const auto& l:ls) mll=std::max(mll,l.size());
}
int main() {
 // --- Chat first line: the CONVERSATION branch of the worldText JNI ---
 {
  int seen=0;
  for(int sp=0;sp<5;sp++) for(int v=0;v<3;v++) for(int init:{0,3,11}) {
   HEAP_SESSION(s);
   s.chats.turn.active=true; s.chats.speaker=sp; s.chats.variant=v; s.chats.initiator=init;
   const std::string t=chatText(s.chats);
   require(!t.empty(),"an active chat renders text");
   require(startsWith(t,"CONVERSATION | "),"chat text starts with the CONVERSATION header");
   ++seen;
  }
  // The cook override keeps the header: the line changes, the branch does not.
  {
   HEAP_SESSION(s);
   s.chats.turn.active=true; s.chats.speaker=0; s.chats.variant=1; s.chats.initiator=0;
   s.chats.cookOverride="Override line from memory.";
   require(startsWith(chatText(s.chats),"CONVERSATION | "),"cook-override chat keeps the CONVERSATION header");
  }
  require(seen==45,"all speaker/variant/initiator combinations were covered");
  HEAP_SESSION(idleSession);
  require(chatText(idleSession.chats).empty(),"an inactive chat renders nothing");
 }
 // --- Winter first line: the winter branch of the worldText JNI ---
 {
  int seen=0;
  for(int st=0;st<6;st++) for(int arc=0;arc<2;arc++) {
   HEAP_SESSION(s); exploreIn(s,AreaId::Canal,15);
   if(arc==0) { s.winter.progress.stage=st; s.winter.progress.active=true; }
   else { s.winter.progress.stage=6; s.winter.progress.active=false; s.winter.continuation.stage=st; s.winter.continuation.active=true; }
   const std::string t=winterText(s.winter,s.world,15);
   require(!t.empty(),"an active winter moment renders text");
   require(startsWith(t,"TWO BOWLS, "),"winter text starts with the TWO BOWLS title");
   ++seen;
  }
  require(seen==12,"both winter arcs at every stage were covered");
  HEAP_SESSION(elsewhere); exploreIn(elsewhere,AreaId::Market,15);
  elsewhere.winter.progress.stage=2; elsewhere.winter.progress.active=true;
  require(winterText(elsewhere.winter,elsewhere.world,15).empty(),"winter text is empty outside the Canal");
 }
 // --- Arrival banner shape: the ambient branch composes WORCESTER + banner ---
 {
  for(int a=0;a<10;a++) {
   HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a),15);
   s.ambientText.clear(); s.ambientTextTicks=0;
   s.showArrivalBanner();
   require(s.ambientTextTicks==240,"the arrival banner runs 240 ticks");
   const auto ls=linesOf(s.ambientText);
   require(ls.size()==2,"the arrival banner is two lines");
   require(ls[0]==kAreas[static_cast<std::size_t>(a)].name,"the banner names the area first");
   require(!ls[1].empty(),"the banner carries an objective or arrival line");
  }
  HEAP_SESSION(held); exploreIn(held,AreaId::Market,15);
  held.ambientText="A claimed line."; held.ambientTextTicks=100;
  held.showArrivalBanner();
  require(held.ambientText=="A claimed line.","a claimed transient line is not overwritten by the banner");
 }
 // --- Plain guide first line: never a transient marker ---
 {
  int seen=0;
  for(int a=0;a<10;a++) for(int visits:{0,1,2,5}) for(unsigned presence:{1u,15u,4095u}) for(int bossState=0;bossState<3;bossState++) {
   HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a),presence);
   s.world.visits[static_cast<std::size_t>(a)]=visits;
   for(auto& b:s.bossProgress.bosses) { if(bossState>=1) b.discovered=true; if(bossState>=2) b.defeated=true; }
   for(int spread=0;spread<2;spread++) {
    for(int i=0;i<12;i++) {
     s.world.walkers[static_cast<std::size_t>(i)].x=spread?static_cast<float>((i%4)*2-3):0.0f;
     s.world.walkers[static_cast<std::size_t>(i)].z=spread?static_cast<float>((i/4)*2-2):0.0f;
    }
    s.world.tetherClampTicks=spread?240:0; s.world.lastTetherClampPlayer=spread?3:-1;
    const std::string g=s.explorationGuideText(presence);
    const std::string first=firstLine(g);
    require(!first.empty(),"the guide head is never empty while exploring");
    require(first!="GENO'S LESSON","the guide never opens with the Geno title");
    require(!startsWith(first,"CONVERSATION | "),"the guide never opens with the chat header");
    require(!startsWith(first,"TWO BOWLS, "),"the guide never opens with the winter title");
    require(first!="WORCESTER","the guide never opens with the ambient banner title");
    ++seen;
   }
  }
  require(seen==720,"the guide sweep covered every area, visit count, presence, boss state, and walker spread");
 }
 // --- Cinematic titles never collide with the Geno lesson title ---
 {
  require(kCinematicDefs.size()==27,"twenty-seven cinematic defs are covered");
  int seen=0;
  for(const auto& def:kCinematicDefs) {
   std::array<QtePrompt,5> prompts{};
   for(int i=0;i<def.promptCount;++i) {
    prompts[static_cast<std::size_t>(i)]=def.prompts[static_cast<std::size_t>(i)];
    if(prompts[static_cast<std::size_t>(i)].runtimeTarget) prompts[static_cast<std::size_t>(i)].targetPlayer=0;
   }
   QteSequence q;
   require(q.begin(prompts.data(),def.promptCount,true),"sequence begins with the prelude skipped");
   Inputs in=idle();
   for(int t=0;t<1200 && q.active();++t) {
    const std::string d=cinematicDisplay(q,def);
    if(!d.empty()) { ++seen; require(firstLine(d)!="GENO'S LESSON","no cinematic display opens with the Geno title"); }
    q.step(in,4095);
   }
   require(q.finished,"the sequence finishes under idle input");
  }
  require(seen>0,"at least one prompt display was observed");
 }
 // --- Dump guard bounds: guide and map ---
 {
  std::size_t ml=0,mc=0,mll=0;
  for(int a=0;a<10;a++) for(int visits:{0,1,2,5}) for(unsigned presence:{1u,15u,4095u}) for(int bossState=0;bossState<3;bossState++) {
   HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a),presence);
   s.world.visits[static_cast<std::size_t>(a)]=visits;
   for(auto& b:s.bossProgress.bosses) { if(bossState>=1) b.discovered=true; if(bossState>=2) b.defeated=true; }
   for(int spread=0;spread<2;spread++) {
    for(int i=0;i<12;i++) {
     s.world.walkers[static_cast<std::size_t>(i)].x=spread?static_cast<float>((i%4)*2-3):0.0f;
     s.world.walkers[static_cast<std::size_t>(i)].z=spread?static_cast<float>((i/4)*2-2):0.0f;
    }
    s.world.tetherClampTicks=spread?240:0; s.world.lastTetherClampPlayer=spread?3:-1;
    measureBounds(s.explorationGuideText(presence),ml,mc,mll);
   }
  }
  require(ml<=60,"the guide stays within 60 lines (measured 55)");
  require(mc<=4200,"the guide stays within 4200 chars (measured 3835)");
  require(mll<=400,"no guide line exceeds 400 chars (measured 343)");
 }
 {
  std::size_t ml=0,mc=0,mll=0;
  for(int a=0;a<10;a++) for(unsigned visited:{1u,1023u}) for(int d=0;d<=10;d++) {
   HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a),15);
   s.world.visited=visited;
   for(auto& b:s.bossProgress.bosses) { b.discovered=true; }
   measureBounds(mapText(s.world,s.bossProgress,d==10?AreaId::Count:static_cast<AreaId>(d),&s.historicalMap),ml,mc,mll);
  }
  require(ml<=55,"the map stays within 55 lines (measured 50)");
  require(mc<=2600,"the map stays within 2600 chars (measured 2346)");
  require(mll<=400,"no map line exceeds 400 chars (measured 383)");
 }
 std::cout<<"text_focus: "<<checks<<" checks passed\n";
 return 0;
}
