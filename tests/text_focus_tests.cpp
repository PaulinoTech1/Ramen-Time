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
 // --- storyOpenModalText: the open modal renders alone (Batch 2) ---
 // Correspondence: in a state where exactly one modal quest contributes,
 // storyText is exactly "\n" + the helper. The helper requires the quest
 // to be the first pending quest AND its modal open; a closed modal
 // renders its entry menu (or deferral) through storyText in the
 // default rung, and a modal for a quest that is not at branch renders
 // nothing through the helper.
 {
  auto storyOnly=[&](const QuestLog& log,int clock,StoryTrigger trigger,const Debate* d,const RestaurantModal* r,const CompetitionModal* c,const LateNightModal* l,int minute) {
   return storyText(log,clock,trigger,false,0,d,r,c,l,minute);
  };
  // Quest 6 (debate): branch clock 7; stages sweep the open stages, the
  // closed entry menu, the deferral, the not-at-branch guard, and the
  // chosen guard.
  for(int stage=0;stage<=3;stage++) for(int sel=0;sel<4;sel++) for(int pos=-1;pos<3;pos++) {
   QuestLog log; log.stages[6]=2;
   Debate d; d.stage=static_cast<DebateStage>(stage); d.selection=sel; d.position=pos; d.support=1; d.closedAt=-1;
   const std::string helper=storyOpenModalText(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480);
   const std::string full=storyOnly(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480);
   if(stage==0) {
    require(helper.empty(),"debate: a closed modal renders nothing through the helper");
    require(startsWith(full,"\n[The Great Ramen Debate] ") && full.find("Make your argument:")!=std::string::npos,"debate: the closed modal renders its entry menu through storyText");
   } else {
    require(!helper.empty(),"debate: an open modal renders through the helper");
    require(full=="\n"+helper,"debate: storyText is exactly the helper plus its leading newline");
    require(startsWith(helper,"[The Great Ramen Debate] "),"debate: the helper carries the modal title");
   }
  }
  {
   QuestLog log; log.stages[6]=2;
   Debate d; d.closedAt=7;
   require(storyOpenModalText(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480).empty(),"debate: a deferred modal renders nothing through the helper");
   require(storyOnly(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480).find("Come back on another visit.")!=std::string::npos,"debate: the deferral renders through storyText");
   Debate open; open.begin();
   require(storyOpenModalText(log,6,StoryTrigger::Counter,&open,nullptr,nullptr,nullptr,480).empty(),"debate: an open modal for a quest below its branch clock renders nothing");
   require(storyOnly(log,6,StoryTrigger::Counter,&open,nullptr,nullptr,nullptr,480).find("EXHIBIT A")!=std::string::npos,"debate: below the branch clock the beat line renders instead");
   log.stages[6]=3; log.choices[6]=1; log.chosenAt[6]=6;
   require(storyOpenModalText(log,7,StoryTrigger::Counter,&open,nullptr,nullptr,nullptr,480).empty(),"debate: an open modal for a chosen quest renders nothing");
   require(storyOpenModalText(log,7,StoryTrigger::Counter,nullptr,nullptr,nullptr,nullptr,480).empty(),"debate: null modal pointers render nothing");
  }
  // Quest 15 (restaurant): event-gated; solid flag via marks.
  for(int stage=0;stage<=4;stage++) for(int sel=0;sel<4;sel++) for(int marks:{0,2,4,6}) {
   QuestLog log; log.stages[15]=2; log.marks[15]=static_cast<std::uint8_t>(marks);
   RestaurantModal r; r.stage=static_cast<RestaurantStage>(stage); r.selection=sel; r.option=1; r.deferredAt=-1;
   const std::string helper=storyOpenModalText(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480);
   const std::string full=storyOnly(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480);
   if(stage==0) {
    require(helper.empty(),"restaurant: a closed modal renders nothing through the helper");
    require(startsWith(full,"\n[The Ramen That Saved the Restaurant] "),"restaurant: the closed modal renders its entry menu through storyText");
   } else {
    require(!helper.empty(),"restaurant: an open modal renders through the helper");
    require(full=="\n"+helper,"restaurant: storyText is exactly the helper plus its leading newline");
   }
  }
  {
   QuestLog log; log.stages[15]=2;
   RestaurantModal r; r.deferredAt=1;
   require(storyOpenModalText(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480).empty(),"restaurant: a deferred modal renders nothing through the helper");
   require(storyOnly(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480).find("Come back on another visit.")!=std::string::npos,"restaurant: the deferral renders through storyText");
  }
  // Quest 23 (competition): event-gated; praise flag via marks.
  for(int stage=0;stage<=4;stage++) for(int sel=0;sel<5;sel++) for(int marks:{0,1,2,4,8,255}) {
   QuestLog log; log.stages[23]=2; log.marks[23]=static_cast<std::uint8_t>(marks);
   CompetitionModal c; c.stage=static_cast<CompetitionStage>(stage); c.selection=sel; c.option=2; c.deferredAt=-1;
   const std::string helper=storyOpenModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480);
   const std::string full=storyOnly(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480);
   if(stage==0) {
    require(helper.empty(),"competition: a closed modal renders nothing through the helper");
    require(startsWith(full,"\n[The Last Bowl] "),"competition: the closed modal renders its entry menu through storyText");
   } else {
    require(!helper.empty(),"competition: an open modal renders through the helper");
    require(full=="\n"+helper,"competition: storyText is exactly the helper plus its leading newline");
   }
  }
  {
   QuestLog log; log.stages[23]=2;
   CompetitionModal c; c.deferredAt=1;
   require(storyOpenModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480).empty(),"competition: a deferred modal renders nothing through the helper");
   require(storyOnly(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480).find("Come back on another visit.")!=std::string::npos,"competition: the deferral renders through storyText");
  }
  // Quest 13 (late night): Market trigger; the clock gate lives in the modal.
  for(int stage=0;stage<=3;stage++) for(int sel=0;sel<3;sel++) for(int minute:{0,132,133,150,180,181,480}) for(int nh=0;nh<2;nh++) {
   QuestLog log; log.stages[13]=2;
   LateNightModal l; l.stage=static_cast<LateNightStage>(stage); l.selection=sel; l.option=1; l.notHere=nh!=0; l.deferredAt=-1;
   const std::string helper=storyOpenModalText(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&l,minute);
   const std::string full=storyOnly(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&l,minute);
   if(stage==0) {
    require(helper.empty(),"late-night: a closed modal renders nothing through the helper");
   } else {
    require(!helper.empty(),"late-night: an open modal renders through the helper");
    require(full=="\n"+helper,"late-night: storyText is exactly the helper plus its leading newline");
   }
  }
  {
   QuestLog log; log.stages[13]=2;
   LateNightModal l; l.begin(LateNightStage::Rumor);
   require(storyOpenModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,nullptr,&l,150).empty(),"late-night: the Market quest renders nothing for the Counter trigger");
   LateNightModal deferred; deferred.deferredAt=1;
   require(storyOpenModalText(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&deferred,150).empty(),"late-night: a deferred modal renders nothing through the helper");
   require(storyOnly(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&deferred,150).find("Come back on another visit.")!=std::string::npos,"late-night: the deferral renders through storyText");
  }
  // First pending quest wins: quests 6 and 15 both at branch, both
  // modals open; the helper returns the debate (first in kStoryQuests
  // order, matching storyPending), while storyText concatenates both.
  {
   QuestLog log; log.stages[6]=2; log.stages[15]=2;
   Debate d; d.begin(); RestaurantModal r; r.begin(RestaurantStage::Taste);
   const std::string helper=storyOpenModalText(log,7,StoryTrigger::Counter,&d,&r,nullptr,nullptr,480);
   require(startsWith(helper,"[The Great Ramen Debate] "),"first-pending: the helper returns the first pending quest's modal");
   require(helper.find("The Ramen That Saved the Restaurant")==std::string::npos,"first-pending: the helper does not carry the later modal");
   const std::string full=storyOnly(log,7,StoryTrigger::Counter,&d,&r,nullptr,nullptr,480);
   require(full.find("The Great Ramen Debate")!=std::string::npos && full.find("The Ramen That Saved the Restaurant")!=std::string::npos,"first-pending: storyText still concatenates both");
  }
  // A non-modal pending quest renders no modal: the branch menu stays
  // in storyText in the default rung.
  {
   QuestLog log; log.stages[7]=2;
   Debate d; d.begin();
   require(storyOpenModalText(log,4,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480).empty(),"non-modal: a branch menu renders nothing through the helper");
   require(storyOnly(log,4,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480).find("Choose what happens next:")!=std::string::npos,"non-modal: the branch menu renders through storyText");
  }
 }
 // --- Counter rung bounds (Batch 2): each rung shows one surface ---
 {
  std::size_t ml=0,mc=0,mll=0;
  for(int stage=1;stage<=3;stage++) for(int sel=0;sel<4;sel++) for(int pos=-1;pos<3;pos++) {
   QuestLog log; log.stages[6]=2;
   Debate d; d.stage=static_cast<DebateStage>(stage); d.selection=sel; d.position=pos; d.support=1;
   measureBounds(storyOpenModalText(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480),ml,mc,mll);
  }
  for(int stage=1;stage<=4;stage++) for(int sel=0;sel<4;sel++) for(int marks:{0,2,4,6}) {
   QuestLog log; log.stages[15]=2; log.marks[15]=static_cast<std::uint8_t>(marks);
   RestaurantModal r; r.stage=static_cast<RestaurantStage>(stage); r.selection=sel; r.option=1;
   measureBounds(storyOpenModalText(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480),ml,mc,mll);
  }
  for(int stage=1;stage<=4;stage++) for(int sel=0;sel<5;sel++) for(int marks:{0,1,2,4,8,255}) {
   QuestLog log; log.stages[23]=2; log.marks[23]=static_cast<std::uint8_t>(marks);
   CompetitionModal c; c.stage=static_cast<CompetitionStage>(stage); c.selection=sel; c.option=2;
   measureBounds(storyOpenModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480),ml,mc,mll);
  }
  for(int stage=1;stage<=3;stage++) for(int sel=0;sel<3;sel++) for(int minute:{0,132,133,150,180,181,480}) for(int nh=0;nh<2;nh++) {
   QuestLog log; log.stages[13]=2;
   LateNightModal l; l.stage=static_cast<LateNightStage>(stage); l.selection=sel; l.option=1; l.notHere=nh!=0;
   measureBounds(storyOpenModalText(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&l,minute),ml,mc,mll);
  }
  require(ml<=12,"the modal rung stays within 12 lines (measured 9)");
  require(mc<=600,"the modal rung stays within 600 chars (measured 453)");
  require(mll<=220,"no modal line exceeds 220 chars (measured 183)");
 }
 {
  // The default rung keeps the full composition (restaurant + narrative
  // prompt + cat preview + hospital + quest text); the bound pins its
  // worst case over every quest-state combination.
  std::size_t ml=0,mc=0,mll=0;
  for(int clock=1;clock<=12;clock++) for(int sel=0;sel<5;sel++) for(int mode=0;mode<3;mode++) {
   HEAP_SESSION(s);
   s.meal.counterOpen=true; s.opening.stage=OpeningStage::Fight; s.story.visits=clock;
   s.storyQuests.selection=sel;
   for(const auto& def:kStoryQuests) {
    if(def.trigger!=StoryTrigger::Counter) continue;
    const auto q=static_cast<std::size_t>(def.quest);
    if(mode==0) { s.quests.stages[q]=2; s.quests.choices[q]=0; }
    else if(mode==1) { s.quests.stages[q]=3; s.quests.choices[q]=1; s.quests.chosenAt[q]=static_cast<std::uint8_t>(clock-1); }
    else { s.quests.stages[q]=2; s.quests.choices[q]=0; s.quests.marks[q]=4; }
   }
   for(int hs=0;hs<4;hs++) {
    s.hospital.stage=static_cast<HospitalStage>(hs); s.hospital.visitsSinceChange=hs;
    measureBounds(restaurantText(s.meal,15,s.progress.openingVictory)+"\n"+narrativeText(s.story)+"\n"+catText(s.cat,s.story,15,s.catWeather())+"\n"+hospitalText(s.hospital)+storyText(s.quests,s.story.visits,StoryTrigger::Counter,s.weather.raining(),s.storyQuests.selection,&s.storyQuests.debate,&s.storyQuests.restaurant,&s.storyQuests.competition,&s.storyQuests.lateNight,s.clock.minuteOfDay),ml,mc,mll);
   }
  }
  require(ml<=50,"the default counter view stays within 50 lines (measured 46)");
  require(mc<=4600,"the default counter view stays within 4600 chars (measured 4199)");
  require(mll<=280,"no default-view line exceeds 280 chars (measured 243)");
 }
 {
  // The single-panel rungs: each panel alone, over its own states.
  std::size_t ml=0,mc=0,mll=0;
  for(int order=0;order<4;order++) for(int verdict=0;verdict<2;verdict++) for(int sel=0;sel<3;sel++) {
   HEAP_SESSION(s); s.customer.openTalk(); s.customer.orderState=order; s.customer.showVerdict=verdict!=0;
   if(verdict!=0) s.customer.verdict="That bowl tasted like someone made it for a person.";
   s.customer.selection=sel;
   measureBounds(customerText(s.customer),ml,mc,mll);
  }
  require(ml<=8,"the customer panel stays within 8 lines (measured 5)");
  require(mc<=500,"the customer panel stays within 500 chars (measured 285)");
  require(mll<=150,"no customer line exceeds 150 chars (measured 91)");
  ml=0; mc=0; mll=0;
  for(int stage=1;stage<=5;stage++) for(int sel=0;sel<4;sel++) for(int tasted=0;tasted<3;tasted++) {
   HEAP_SESSION(s);
   s.festival.stage=static_cast<FestivalStage>(stage); s.festival.selection=sel;
   if(tasted==1) { s.festival.lastTasted="shio"; s.festival.lastTastedName="Shio Tare"; }
   if(tasted==2) { s.festival.lastTasted="shoyu"; s.festival.lastTastedName="Shoyu Tare"; }
   measureBounds(s.festival.text(),ml,mc,mll);
  }
  require(ml<=20,"the festival panel stays within 20 lines (measured 18)");
  require(mc<=2300,"the festival panel stays within 2300 chars (measured 2110)");
  require(mll<=250,"no festival line exceeds 250 chars (measured 220)");
  ml=0; mc=0; mll=0;
  // narrativeText with active + ready + stage 6 indexes out of bounds
  // (latent, unreachable: validNarrative rejects ready+complete); the
  // sweep keeps stage 6 ready=false (the completion path) and never
  // drives the unreachable combination.
  for(int stage=0;stage<=6;stage++) for(int ready=0;ready<2;ready++) for(int sel=0;sel<3;sel++) {
   if(stage==6 && ready!=0) continue;
   HEAP_SESSION(s);
   s.story.active=true; s.story.stage=stage; s.story.ready=ready!=0; s.story.selection=sel; s.story.visits=1;
   measureBounds(narrativeText(s.story),ml,mc,mll);
  }
  require(ml<=8,"the story panel stays within 8 lines (measured 5)");
  require(mc<=800,"the story panel stays within 800 chars (measured 723)");
  require(mll<=300,"no story line exceeds 300 chars (measured 266)");
  ml=0; mc=0; mll=0;
  for(int clock:{0,5400,10000}) for(int temp=0;temp<2;temp++) for(int hunger:{0,45,100}) for(int adopter:{-1,2}) {
   HEAP_SESSION(s);
   s.cat.menuOpen=true; s.cat.clock=clock; s.cat.temperament=static_cast<CatTemperament>(temp);
   s.cat.hunger=hunger; s.cat.adopter=adopter; s.story.stage=1;
   s.cat.result[0]=CatResult::Petted; s.cat.result[1]=CatResult::Fed;
   measureBounds(catText(s.cat,s.story,15,s.catWeather()),ml,mc,mll);
  }
  require(ml<=45,"the cat panel stays within 45 lines (measured 42)");
  require(mc<=2100,"the cat panel stays within 2100 chars (measured 1860)");
  require(mll<=250,"no cat line exceeds 250 chars (measured 213)");
 }
 std::cout<<"text_focus: "<<checks<<" checks passed\n";
 return 0;
}
