// Text-bombardment milestone (Boss directive 2026-11-14, demo Sun
// Nov 15): at any moment the player sees ONE focused text surface.
// Secondary text is suppressed or queued, never stacked alongside.
// This suite pins the native side of the rule: the world-branch
// transient first lines the Java HudFocus predicates rely on, the
// Geno/cinematic title partition, the plain-guide first-line guard,
// and the measured bounds behind the dump guard (guide, map, and, in
// later batches, the counter compositions). The Java predicates
// themselves are pinned by tests/java/HudFocusChecks.java; the two
// JNI-composed first lines (Geno lesson header, WORCESTER) are recorded
// mirror pairs in DECISIONS.md, pinned here through the branch
// functions the JNI calls. Bounds carry headroom above the measured
// maxima (guide 55 lines / 3835 chars, map 69 lines / 4720 chars with
// all 12 areas; owner decision 2026-12-09: raise the map caps, the map
// scrolls and keeps each cross-street under both ends):
// they catch stacking regressions, not single-line content growth.
#include <algorithm>
#include <array>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#include "gameplay/pause_menu.h"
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
  for(int a=0;a<kWorldAreas;a++) {
   HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a),15);
   s.ambientText.clear(); s.ambientTextTicks=0;
   s.showArrivalBanner(1u);
   require(s.ambientTextTicks==360,"first-visit arrival banner dwell follows the E2 6s ceiling (was 600)");
   require(s.ambientText.find("Sign: ")!=std::string::npos,"first visit reads the street sign");
   const auto ls=linesOf(s.ambientText);
   // Name, objective, atmosphere (district identity pass B), plus the
   // district micro-event line ("[Burnside Fountain Bell] ...") before
   // the atmosphere line when the area has one today.
   require((ls.size()==5 || ls.size()==6) && ls[ls.size()-3][0]=='[' && ls.back().rfind("Landmark: ",0)==0,"the arrival banner carries atmosphere, sign, then landmark on first visit");
   require(ls[0]==std::string("Now entering ")+areaShortName(static_cast<AreaId>(a))+".","the banner names the area first");
   require(!ls[1].empty(),"the banner carries an objective or arrival line");
  }
  HEAP_SESSION(held); exploreIn(held,AreaId::Market,15);
  held.ambientText="A claimed line."; held.ambientTextTicks=100;
  held.showArrivalBanner(1u);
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
    require(first!=genoSceneHeader(false),"the guide never opens with the Geno title");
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
    if(!d.empty()) { ++seen; require(firstLine(d)!=genoSceneHeader(false),"no cinematic display opens with the Geno title"); }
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
  for(int a=0;a<kWorldAreas;a++) for(unsigned visited:{1u,(1u<<kWorldAreas)-1u}) for(int d=0;d<=kWorldAreas;d++) {
   HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a),15);
   s.world.visited=visited;
   for(auto& b:s.bossProgress.bosses) { b.discovered=true; }
   measureBounds(mapText(s.world,s.bossProgress,d==kWorldAreas?AreaId::Count:static_cast<AreaId>(d),&s.historicalMap),ml,mc,mll);
  }
  require(ml<=75,"the map stays within 75 lines (69 measured union, door markers + historical map)");
  // Re-recorded 2026-12-11 (locked-area guidance, Boss request): the map now counts explored areas, marks each
  // visited district's guarded gates "(locked: ...)" and names the gate on each living guard's line; worst case
  // 3699 -> 3948 chars, lines 68 -> 69. The map is a scroll view; the budget moves 3900 -> 4000.
  // RT-13 (Boss 2026-12-14): each cross-street line now says north or south
  // ("Cross-street: south on ..."); worst case 3948 -> 4066 chars. The map is a
  // scroll view; the budget moves 4000 -> 4200.
  // Union (grok flat grid + Living Worcester): [door] legend/entrance lines,
  // door descriptors on boss lines, generic undiscovered doors, and the
  // historical-map section stack in the worst case; measured 4066 -> 4720
  // chars, 69 lines, longest 197. The map is a scroll view; budget 4200 -> 4900.
  require(mc<=4900,"the map stays within 4900 chars (measured 4720 union)");
  require(mll<=400,"no map line exceeds 400 chars (measured 197 union)");
 }
 // --- storyModalText: the open modal renders alone (Batch 2) ---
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
   const std::string helper=storyModalText(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480);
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
   require(storyModalText(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480).empty(),"debate: a deferred modal renders nothing through the helper");
   require(storyOnly(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480).find("Come back on another visit.")!=std::string::npos,"debate: the deferral renders through storyText");
   Debate open; open.begin();
   require(storyModalText(log,6,StoryTrigger::Counter,&open,nullptr,nullptr,nullptr,480).empty(),"debate: an open modal for a quest below its branch clock renders nothing");
   require(storyOnly(log,6,StoryTrigger::Counter,&open,nullptr,nullptr,nullptr,480).find("EXHIBIT A")!=std::string::npos,"debate: below the branch clock the beat line renders instead");
   log.stages[6]=3; log.choices[6]=1; log.chosenAt[6]=6;
   require(storyModalText(log,7,StoryTrigger::Counter,&open,nullptr,nullptr,nullptr,480).empty(),"debate: an open modal for a chosen quest renders nothing");
   require(storyModalText(log,7,StoryTrigger::Counter,nullptr,nullptr,nullptr,nullptr,480).empty(),"debate: null modal pointers render nothing");
  }
  // Quest 15 (restaurant): event-gated; solid flag via marks.
  for(int stage=0;stage<=4;stage++) for(int sel=0;sel<4;sel++) for(int marks:{0,2,4,6}) {
   QuestLog log; log.stages[15]=2; log.marks[15]=static_cast<std::uint8_t>(marks);
   RestaurantModal r; r.stage=static_cast<RestaurantStage>(stage); r.selection=sel; r.option=1; r.deferredAt=-1;
   const std::string helper=storyModalText(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480);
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
   require(storyModalText(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480).empty(),"restaurant: a deferred modal renders nothing through the helper");
   require(storyOnly(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480).find("Come back on another visit.")!=std::string::npos,"restaurant: the deferral renders through storyText");
  }
  // Quest 23 (competition): event-gated; praise flag via marks.
  for(int stage=0;stage<=4;stage++) for(int sel=0;sel<5;sel++) for(int marks:{0,1,2,4,8,255}) {
   QuestLog log; log.stages[23]=2; log.marks[23]=static_cast<std::uint8_t>(marks);
   CompetitionModal c; c.stage=static_cast<CompetitionStage>(stage); c.selection=sel; c.option=2; c.deferredAt=-1;
   const std::string helper=storyModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480);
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
   require(storyModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480).empty(),"competition: a deferred modal renders nothing through the helper");
   require(storyOnly(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480).find("Come back on another visit.")!=std::string::npos,"competition: the deferral renders through storyText");
  }
  // Quest 13 (late night): Market trigger; the clock gate lives in the modal.
  for(int stage=0;stage<=3;stage++) for(int sel=0;sel<3;sel++) for(int minute:{0,132,133,150,180,181,480}) for(int nh=0;nh<2;nh++) {
   QuestLog log; log.stages[13]=2;
   LateNightModal l; l.stage=static_cast<LateNightStage>(stage); l.selection=sel; l.option=1; l.notHere=nh!=0; l.deferredAt=-1;
   const std::string helper=storyModalText(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&l,minute);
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
   require(storyModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,nullptr,&l,150).empty(),"late-night: the Market quest renders nothing for the Counter trigger");
   LateNightModal deferred; deferred.deferredAt=1;
   require(storyModalText(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&deferred,150).empty(),"late-night: a deferred modal renders nothing through the helper");
   require(storyOnly(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&deferred,150).find("Come back on another visit.")!=std::string::npos,"late-night: the deferral renders through storyText");
  }
  // First pending quest wins: quests 6 and 15 both at branch, both
  // modals open; the helper returns the debate (first in
  // kStoryQuestOrder, matching storyPendingQuest), while storyText
  // concatenates both.
  {
   QuestLog log; log.stages[6]=2; log.stages[15]=2;
   Debate d; d.begin(); RestaurantModal r; r.begin(RestaurantStage::Taste);
   const std::string helper=storyModalText(log,7,StoryTrigger::Counter,&d,&r,nullptr,nullptr,480);
   require(startsWith(helper,"[The Great Ramen Debate] "),"first-pending: the helper returns the first pending quest's modal");
   require(helper.find("The Ramen That Saved the Restaurant")==std::string::npos,"first-pending: the helper does not carry the later modal");
   const std::string full=storyOnly(log,7,StoryTrigger::Counter,&d,&r,nullptr,nullptr,480);
   require(full.find("The Great Ramen Debate")!=std::string::npos && full.find("The Ramen That Saved the Restaurant")!=std::string::npos,"first-pending: storyText still concatenates both");
  }
  // F2+F3+F4 batch, F4: a non-modal pending quest renders alone
  // through the modal helper, so the branch is on screen; the full
  // text still carries the branch menu in the default rung.
  {
   QuestLog log; log.stages[7]=2;
   Debate d; d.begin();
   require(storyModalText(log,4,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480)=="[The Perfect Pressure] The engineers ask. Choose what happens next:\n> Add tasting data to the objective\n  Tell them the model is the achievement\n  Ask a chef to taste it\nThe choice is final.\nLeft stick up/down: choose | Cross/R1: decide.\nCircle: back.","non-modal: a branch menu renders alone through the helper");
   require(storyOnly(log,4,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480).find("Choose what happens next:")!=std::string::npos,"non-modal: the branch menu renders through storyText");
  }
 }
 // --- Counter rung bounds (Batch 2): each rung shows one surface ---
 {
  std::size_t ml=0,mc=0,mll=0;
  for(int stage=1;stage<=3;stage++) for(int sel=0;sel<4;sel++) for(int pos=-1;pos<3;pos++) {
   QuestLog log; log.stages[6]=2;
   Debate d; d.stage=static_cast<DebateStage>(stage); d.selection=sel; d.position=pos; d.support=1;
   measureBounds(storyModalText(log,7,StoryTrigger::Counter,&d,nullptr,nullptr,nullptr,480),ml,mc,mll);
  }
  for(int stage=1;stage<=4;stage++) for(int sel=0;sel<4;sel++) for(int marks:{0,2,4,6}) {
   QuestLog log; log.stages[15]=2; log.marks[15]=static_cast<std::uint8_t>(marks);
   RestaurantModal r; r.stage=static_cast<RestaurantStage>(stage); r.selection=sel; r.option=1;
   measureBounds(storyModalText(log,1,StoryTrigger::Counter,nullptr,&r,nullptr,nullptr,480),ml,mc,mll);
  }
  for(int stage=1;stage<=4;stage++) for(int sel=0;sel<5;sel++) for(int marks:{0,1,2,4,8,255}) {
   QuestLog log; log.stages[23]=2; log.marks[23]=static_cast<std::uint8_t>(marks);
   CompetitionModal c; c.stage=static_cast<CompetitionStage>(stage); c.selection=sel; c.option=2;
   measureBounds(storyModalText(log,1,StoryTrigger::Counter,nullptr,nullptr,&c,nullptr,480),ml,mc,mll);
  }
  for(int stage=1;stage<=3;stage++) for(int sel=0;sel<3;sel++) for(int minute:{0,132,133,150,180,181,480}) for(int nh=0;nh<2;nh++) {
   QuestLog log; log.stages[13]=2;
   LateNightModal l; l.stage=static_cast<LateNightStage>(stage); l.selection=sel; l.option=1; l.notHere=nh!=0;
   measureBounds(storyModalText(log,1,StoryTrigger::Market,nullptr,nullptr,nullptr,&l,minute),ml,mc,mll);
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
   for(int quest:kStoryQuestOrder) {
    const auto* rec=questRecord(quest);
    if(rec==nullptr || rec->trigger!=QuestTrigger::Counter) continue;
    const auto q=static_cast<std::size_t>(quest);
    if(mode==0) { s.quests.stages[q]=2; s.quests.choices[q]=0; }
    else if(mode==1) { s.quests.stages[q]=3; s.quests.choices[q]=1; s.quests.chosenAt[q]=static_cast<std::uint8_t>(clock-1); }
    else { s.quests.stages[q]=2; s.quests.choices[q]=0; s.quests.marks[q]=4; }
   }
   for(int hs=0;hs<4;hs++) {
    s.hospital.stage=static_cast<HospitalStage>(hs); s.hospital.visitsSinceChange=hs;
    measureBounds(restaurantText(s.meal,15,s.progress.openingVictory)+"\n"+narrativeText(s.story)+"\n"+catText(s.cat,s.story,15,s.catWeather())+"\n"+hospitalText(s.hospital)+storyText(s.quests,s.story.visits,StoryTrigger::Counter,s.weather.raining(),s.storyQuests.selection,&s.storyQuests.debate,&s.storyQuests.restaurant,&s.storyQuests.competition,&s.storyQuests.lateNight,s.clock.minuteOfDay),ml,mc,mll);
   }
  }
  require(ml<=52,"the default counter view stays within 52 lines (measured 51; +1 branch consequence line, quest depth pass 2)");
  require(mc<=4700,"the default counter view stays within 4700 chars (measured 4659; 46c833ce order rows name Order & Eat and the +10% HP boss buff)");
  require(mll<=290,"no default-view line exceeds 290 chars (measured 283: the 35ca6b2f Recovery outcome line in quest_records.h)");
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
 // --- Batch 3: every remaining surface is one focused surface, bounded ---
 // The management surfaces (builder, character sheet, quest journal) are
 // multi-cursor views the player deliberately opens; they are not
 // stacking violations, and their bounds pin the measured maxima with
 // headroom against runaway growth. The modal surfaces (fortune, chat,
 // tutorial, cooking, pressure, winter, opening) each show alone.
 {
  std::size_t ml=0,mc=0,mll=0;
  for(int sec=0;sec<4;sec++) for(int cur=0;cur<21;cur++) for(int notice=0;notice<4;notice++) for(unsigned presence:{1u,15u,4095u}) {
   BowlBuilder b; b.openBuilder();
   std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{}; std::array<TechniqueMastery,12> mastery{};
   for(int i=0;i<12;i++) { b.section[static_cast<std::size_t>(i)]=sec; b.cursor[static_cast<std::size_t>(i)]=cur; b.notice[static_cast<std::size_t>(i)]=notice; levels[static_cast<std::size_t>(i)].level=50; levels[static_cast<std::size_t>(i)].attributes.fill(5); loadouts[static_cast<std::size_t>(i)].ownedBowls=(1u<<kBowls.size())-1; loadouts[static_cast<std::size_t>(i)].ownedIngredients=(1u<<kIngredients.size())-1; loadouts[static_cast<std::size_t>(i)].ownedTechniques=(1u<<kTechniques.size())-1; for(auto& x:mastery[static_cast<std::size_t>(i)].xp) x=1000; }
   measureBounds(bowlBuilderText(b,levels,loadouts,presence,&mastery),ml,mc,mll);
   measureBounds(bowlBuilderText(b,levels,loadouts,presence,nullptr),ml,mc,mll);
  }
  require(ml<=65,"the bowl builder stays within 65 lines (measured 62)");
  require(mc<=8600,"the bowl builder stays within 8600 chars (measured 8407 with 12 players on Ingredients; build depth 2 added charge/stun/synergy percents and floor honesty, mastery bonus text rides the technique line, 2026-12-18 the Ingredients row names one pairing per player)");
  require(mll<=260,"no builder line exceeds 260 chars (measured 244: the Ingredients row names one pairing, 2026-12-18; rows wrap on device and the selected row reveals whole)");
  ml=0; mc=0; mll=0;
  for(int lv:{1,50,99}) for(int known:{0,1}) for(int owned:{0,1}) {
   std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{}; std::array<TechniqueMastery,12> mastery{};
   for(int i=0;i<12;i++) { levels[static_cast<std::size_t>(i)].level=lv; levels[static_cast<std::size_t>(i)].xp=99999; levels[static_cast<std::size_t>(i)].attributes.fill(10); levels[static_cast<std::size_t>(i)].bossWins=20; levels[static_cast<std::size_t>(i)].repeatWins=30; if(owned) { loadouts[static_cast<std::size_t>(i)].ownedBowls=(1u<<kBowls.size())-1; loadouts[static_cast<std::size_t>(i)].ownedIngredients=(1u<<kIngredients.size())-1; loadouts[static_cast<std::size_t>(i)].ownedTechniques=(1u<<kTechniques.size())-1; } for(auto& x:mastery[static_cast<std::size_t>(i)].xp) x=5000; }
   measureBounds(characterText(levels,loadouts,mastery,known!=0),ml,mc,mll);
  }
  require(ml<=68,"the character sheet stays within 68 lines (measured 63; journal/inventory clarity 2026-12-09 added the attribute legend and equipped-ingredient lines)");
  require(mc<=5000,"the character sheet stays within 5000 chars (measured 4714; same addition)");
  require(mll<=120,"no character line exceeds 120 chars (measured 99)");
  ml=0; mc=0; mll=0;
  for(int mode=0;mode<4;mode++) {
   QuestLog log;
   for(int q=0;q<kQuestCount;q++) { if(mode==1) log.stages[static_cast<std::size_t>(q)]=2; else if(mode==2) { log.stages[static_cast<std::size_t>(q)]=3; log.choices[static_cast<std::size_t>(q)]=1; log.endings[static_cast<std::size_t>(q)]=2; } else if(mode==3) { log.stages[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(q%4); log.choices[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(q%5); } }
   log.achievements=0xFFFFFFFFu;
   measureBounds(questJournalText(log),ml,mc,mll);
  }
  require(ml<=110,"the quest journal stays within 110 lines (measured 105; R1 M3 Change 2 added stage text, the completed divider, and reward lines; Batch D F2 added chain action lines)");
  require(mc<=6700,"the quest journal stays within 6700 chars (measured 6542; R1 M3 Change 2 added stage text, the completed divider, and reward lines; Batch D F2 added chain action lines)");
  require(mll<=160,"no journal line exceeds 160 chars (measured 154; teach batch M7 adds the next-step pointer lines, longest is the Q3 pointer at 154)");
 }
 {
  std::size_t ml=0,mc=0,mll=0;
  for(int camp=0;camp<2;camp++) for(int page=0;page<4;page++) { FortuneEncounter f; f.campaign=camp!=0; f.page=page; measureBounds(fortuneText(f),ml,mc,mll); }
  require(ml<=4,"fortune stays within 4 lines (measured 3)");
  require(mc<=300,"fortune stays within 300 chars (measured 232)");
  require(mll<=180,"no fortune line exceeds 180 chars (measured 159)");
  ml=0; mc=0; mll=0;
  for(int sp=0;sp<5;sp++) for(int v=0;v<3;v++) for(int init:{0,3,11}) { HEAP_SESSION(s); s.chats.turn.active=true; s.chats.speaker=sp; s.chats.variant=v; s.chats.initiator=init; measureBounds(chatText(s.chats),ml,mc,mll); }
  require(ml<=5,"chat stays within 5 lines (measured 4)");
  require(mc<=550,"chat stays within 550 chars (measured 481)");
  require(mll<=240,"no chat line exceeds 240 chars (measured 213)");
  ml=0; mc=0; mll=0;
  for(int l=0;l<=kTutorialLessonCount;l++) for(int crs:{0,1}) for(int qte:{0,1}) { MovesTutorial t; t.active=true; t.lesson=static_cast<TutorialLesson>(l); t.chargeReadySeen=crs!=0; t.qteRan=qte!=0; t.qteSucceeded=qte!=0; measureBounds(tutorialText(t),ml,mc,mll); }
  measureBounds(tutorialOfferLine(),ml,mc,mll);
  require(ml<=8,"tutorial lessons stay within 8 lines (measured 7; teach batch: the Read the boss card is 7 lines)");
  require(mc<=800,"tutorial lessons stay within 800 chars (measured 764; teach batch: the Read the boss card is the longest lesson text)");
  require(mll<=520,"no tutorial line exceeds 520 chars (measured 499; teach batch: the Strengthen your bowl attribute line is one long line)");
  ml=0; mc=0; mll=0;
  for(int stage=0;stage<6;stage++) for(int cur=0;cur<6;cur++) for(int serve:{0,1}) for(int entry:{0,1,2}) {
   HEAP_SESSION(s); s.cooking.open=true; s.cooking.stage=static_cast<CookingStage>(stage); s.cooking.cursor=cur; s.cooking.serveOffered=serve!=0; s.cooking.orderHint="Mabel asked for: clear broth, salt tare (Chintan + Shio)"; s.cooking.houseLesson=true; s.cooking.restaurantEntry=entry==1; s.cooking.competitionEntry=entry==2;
   s.cooking.brothOptions={0,1,2}; s.cooking.tareOptions={0,1}; s.cooking.oilOptions={-1,0,1}; s.cooking.toppingOptions={-1,0,1,2};
   measureBounds(cookingText(s.cooking,15),ml,mc,mll);
  }
  require(ml<=12,"cooking stays within 12 lines (measured 10)");
  require(mc<=700,"cooking stays within 700 chars (measured 587)");
  require(mll<=190,"no cooking line exceeds 190 chars (measured 163)");
  ml=0; mc=0; mll=0;
  for(int p:{0,50,100}) for(int d:{0,50,100}) for(int pw:{0,50,100}) for(int v:{0,50,100}) for(int cur=0;cur<4;cur++) for(int notice=0;notice<3;notice++) for(int q:{-1,0,60,95}) { PressureChallenge c; c.open=true; c.pressure=p; c.duration=d; c.power=pw; c.volume=v; c.cursor=cur; c.notice=notice; c.lastQuality=q; measureBounds(pressureChallengeText(c),ml,mc,mll); }
  require(ml<=9,"the pressure challenge stays within 9 lines (measured 7)");
  require(mc<=450,"the pressure challenge stays within 450 chars (measured 368)");
  require(mll<=120,"no pressure line exceeds 120 chars (measured 98)");
  ml=0; mc=0; mll=0;
  for(int st=0;st<6;st++) for(int arc=0;arc<2;arc++) { HEAP_SESSION(s); s.world.exploring=true; s.world.area=AreaId::Canal; if(arc==0) { s.winter.progress.stage=st; s.winter.progress.active=true; } else { s.winter.progress.stage=6; s.winter.progress.active=false; s.winter.continuation.stage=st; s.winter.continuation.active=true; } measureBounds(winterText(s.winter,s.world,15),ml,mc,mll); }
  require(ml<=9,"winter stays within 9 lines (measured 7)");
  require(mc<=1100,"winter stays within 1100 chars (measured 996)");
  require(mll<=450,"no winter line exceeds 450 chars (measured 415)");
  ml=0; mc=0; mll=0;
  for(int stage=0;stage<5;stage++) for(int page=0;page<4;page++) { MarketOpening o; o.stage=static_cast<OpeningStage>(stage); o.arrivalPage=page; measureBounds(openingText(o),ml,mc,mll); }
  require(ml<=6,"the opening text stays within 6 lines (measured 4)");
  require(mc<=250,"the opening text stays within 250 chars (measured 172)");
  require(mll<=150,"no opening line exceeds 150 chars (measured 130)");
 }
 {
  // The Geno lesson: the worldText JNI composes the Geno lesson header
  // + the defeat-guidance ambient text + one control line. The
  // composition is mirrored here (the JNI is not host-callable); the
  // voice mirror is pinned by the voice suite.
  std::size_t ml=0,mc=0,mll=0;
  for(int ticks:{0,359,360,1000}) for(int armed:{0,1}) {
   HEAP_SESSION(s); s.openingDefeatGuidance(); s.genoScene.ticks=ticks; s.genoScene.armed=armed!=0;
   std::string t=genoSceneHeader(false)+"\n"+s.ambientText;
   t+=s.genoScene.ticks<360?"\n"+genoPausedLine():s.genoScene.armed?"\nPress Confirm to explore Worcester.":"\nRelease all controls, then press Confirm to explore Worcester.";
   measureBounds(t,ml,mc,mll);
  }
  require(ml<=8,"the Geno lesson stays within 8 lines (measured 8: the errand guidance is two lines)");
  require(mc<=680,"the Geno lesson stays within 680 chars (measured 678: H-F4 full-title header and paused line, H-L1 errand clause in whole words)");
  require(mll<=220,"no Geno line exceeds 220 chars (measured 200)");
 }
 {
  // The ambient banner: WORCESTER + one transient line, over every
  // setter family (arrival, walkup, stuggle, broth walkers, the Miss
  // Ramen order menu, all fourteen scene dialogues, the Susano offer,
  // and NPC talk lines). The order menu dominates lines/chars; the
  // scene descriptions dominate line length.
  std::size_t ml=0,mc=0,mll=0;
  auto banner=[&](const std::string& ambient) { measureBounds("WORCESTER\n"+ambient,ml,mc,mll); };
  for(int a=0;a<10;a++) { HEAP_SESSION(s); s.world.exploring=true; s.world.area=static_cast<AreaId>(a); s.showArrivalBanner(1u); banner(s.ambientText); }
  for(int sp=0;sp<kWalkupSpeakerCount;sp++) for(int lib:{0,1}) { HEAP_SESSION(s); banner(std::string(walkupName(sp))+": "+s.walkups.talk(sp,lib!=0)); }
  for(int dlg=-4;dlg<40;dlg++) for(int enc:{0,1}) { StuggleBrother b; b.currentDialogue=dlg; b.encounterActive=enc!=0; banner(b.currentText()); }
  for(int stage=0;stage<6;stage++) for(int id=0;id<12;id++) for(unsigned presence:{1u,4095u}) { HEAP_SESSION(s); s.brothWalkers.stage=static_cast<BrothWalkerStage>(stage); s.brothWalkers.walker.dialogueId=id; banner(s.brothWalkers.text(presence)); }
  for(unsigned presence:{1u,15u,4095u}) for(int cur=0;cur<8;cur++) for(int res:{0,1}) {
   HEAP_SESSION(s); s.missInterior.ordering=true; s.missInterior.orderCursor=cur; s.missInterior.orderPlayer=3;
   if(res) s.missInterior.lastOrderResult="That bowl tasted like someone made it for a person, not a prize.";
   for(int i=0;i<12;i++) { auto& d=s.meal.diners[static_cast<std::size_t>(i)]; d.fullness=100; d.tickets=99; for(int k=0;k<kFoodCount;k++) d.tray[static_cast<std::size_t>(k)]=9; for(int k=0;k<kMissMenuCount;k++) d.missTray[static_cast<std::size_t>(k)]=9; }
   banner(s.missInterior.orderText(s.meal,presence));
  }
  {
   HEAP_SESSION(s);
   auto drive=[&](auto& scene,int maxStep) {
    for(int ap=0;ap<12;ap++) for(int st=0;st<=maxStep;st++) for(unsigned presence:{1u,15u,4095u}) { scene.active=true; scene.activePlayer=ap; scene.step=st; banner(scene.text(presence)); }
   };
   drive(s.antiquarianSociety,8); drive(s.bancroftTower,8); drive(s.bettysExterior,8); drive(s.bettysInterior,8);
   drive(s.blackstoneCanal,8); drive(s.greenHillPark,8); drive(s.mechanicsHall,8); drive(s.missRamen,8);
   drive(s.totalityWall,8); drive(s.turtle,8); drive(s.unionStation,8); drive(s.worcesterCommon,8);
   drive(s.missInterior,8);
   for(int ap=0;ap<12;ap++) for(int egg=0;egg<8;egg++) for(unsigned presence:{1u,15u,4095u}) { s.easterEggs.active=true; s.easterEggs.activePlayer=ap; s.easterEggs.activeEgg=egg; banner(s.easterEggs.text(presence)); }
   for(int ap=0;ap<12;ap++) for(int done=0;done<8;done++) for(unsigned presence:{1u,15u,4095u}) { s.convergence.active=true; s.convergence.activePlayer=ap; s.convergence.stepsDone=done; banner(s.convergence.text(presence)); }
   for(int ap=0;ap<12;ap++) for(int ticks:{0,60,240,1000}) for(unsigned presence:{1u,15u,4095u}) { s.susanoChoice.active=true; s.susanoChoice.activePlayer=ap; s.susanoChoice.dialogueTicks=ticks; banner(s.susanoChoice.offerText(presence)); }
  }
  for(int id=0;id<kNpcCount;id++) { const auto& def=npcDef(static_cast<NpcId>(id)); for(int li=0;li<4;li++) banner(std::string(def.name)+": "+def.lines[li]); }
  require(ml<=20,"the ambient banner stays within 20 lines (measured 18, the order menu)");
  require(mc<=2600,"the ambient banner stays within 2600 chars (measured 2334)");
  require(mll<=460,"no banner line exceeds 460 chars (measured 422, a scene description)");
 }
 {
  // Refusals: one short line each, over every guard in post-fight
  // states (counterAllowed true, so no guard is shadowed).
  std::vector<std::string> seen;
  for(int g=0;g<14;g++) { HEAP_SESSION(s); s.opening.stage=OpeningStage::Fight; s.progress.result=RunResult::Victory;
   switch(g) { case 0: s.progress.shopOpen=true; break; case 1: s.builder.open=true; break; case 2: s.fortune=FortuneEncounter::mainStory(); s.fortune.page=1; break; case 3: s.story.active=true; break; case 4: s.cat.menuOpen=true; break; case 5: s.customer.open=true; break; case 6: s.cooking.open=true; break; case 7: s.challenge.open=true; break; case 8: s.festival.begin(FestivalStage::Hub); break; case 9: s.winter.progress.active=true; break; case 10: s.chats.turn.active=true; break; case 11: s.quests.stages[7]=2; s.story.visits=4; break; case 12: s.world.exploring=true; s.world.area=AreaId::Canal; break; case 13: break; }
   for(const std::string& r:{s.exploreRefusalReason(),s.counterRefusalReason()}) {
    if(r.empty()) continue;
    require(r.find('\n')==std::string::npos,"a refusal reason is one line");
    require(r.size()<=45,"a refusal reason stays within 45 chars (longest 41)");
    seen.push_back(r);
   }
  }
  std::sort(seen.begin(),seen.end()); seen.erase(std::unique(seen.begin(),seen.end()),seen.end());
  require(seen.size()>=10,"the refusal sweep reaches the guard set");
  require(std::find(seen.begin(),seen.end(),"A story moment is waiting at the counter.")!=seen.end(),"the longest refusal reason is reachable");
 }
 {
  // The soy shop: one modal surface, over every cursor/notice/presence.
  std::size_t ml=0,mc=0,mll=0;
  for(int cur=0;cur<18;cur++) for(int owned:{0,1}) for(int notice=0;notice<4;notice++) for(unsigned presence:{1u,15u,4095u}) {
   HEAP_SESSION(s); s.progress.shopOpen=true;
   for(int i=0;i<12;i++) { s.progress.cursor[static_cast<std::size_t>(i)]=cur; s.progress.owned[static_cast<std::size_t>(i)]=owned?(1u<<cur):0; s.progress.equipped[static_cast<std::size_t>(i)]=static_cast<Soy>(cur); s.progress.notice[static_cast<std::size_t>(i)]=notice; s.meal.diners[static_cast<std::size_t>(i)].tickets=99; }
   measureBounds(progressText(s.progress,s.meal,presence),ml,mc,mll);
  }
  require(ml<=15,"the soy shop stays within 15 lines (measured 13)");
  require(mc<=3100,"the soy shop stays within 3100 chars (measured 2834)");
  require(mll<=260,"no shop line exceeds 260 chars (measured 230)");
 }
 {
  // The fight-result composition, mirrored from the Java fight branch:
  // heading + progress tail + cine outcome block + explore line +
  // refusal lines + full party rows + revive line. One result surface:
  // the map/notice/touch appends cannot reach it (Batch 1: they require
  // inWorld, false during fights), and the paused lines are discarded
  // by showHud. The worst cine block is computed once over all defs;
  // rows use a 24-character placeholder name (generous: template names
  // are shorter).
  std::string worstCine;
  for(const auto& def:kCinematicDefs) {
   std::array<QtePrompt,5> prompts{};
   for(int i=0;i<def.promptCount;++i) { prompts[static_cast<std::size_t>(i)]=def.prompts[static_cast<std::size_t>(i)]; if(prompts[static_cast<std::size_t>(i)].runtimeTarget) prompts[static_cast<std::size_t>(i)].targetPlayer=0; }
   QteSequence q; if(!q.begin(prompts.data(),def.promptCount,true)) continue;
   Inputs in=idle();
   for(int tick=0;tick<1200 && q.active();++tick) { const std::string d=cinematicDisplay(q,def); if(d.size()>worstCine.size()) worstCine=d; q.step(in,4095); }
  }
  require(!worstCine.empty() && linesOf(worstCine).size()<=4,"the cine outcome block is at most four lines");
  std::size_t ml=0,mc=0,mll=0;
  for(int result:{1,2}) for(int armed:{0,1}) for(int regional:{0,1}) for(int refusals=0;refusals<4;refusals++) {
   HEAP_SESSION(s);
   s.progress.result=result==1?RunResult::Victory:RunResult::Defeat; s.progress.retryArmed=armed!=0; s.progress.openingVictory=true; s.progress.kind=RunKind::Opening;
   const std::string prog=progressText(s.progress,s.meal,4095);
   const auto firstLine=prog.find('\n');
   std::string t=result==1?"Victory!\nThe chicken returns to normal and leaves.\n\n":"You're cooked\nYour campaign progress is safe.\n\n";
   t+=firstLine==std::string::npos?prog:prog.substr(firstLine+1);
   t+=worstCine+"\n";
   if(!regional) t+="X (Explore binding) / EXPLORE DISTRICT: walk Market and Canal District.\n";
   if(refusals&1) t+="A story moment is waiting at the counter.\n";
   if(refusals&2) t+="Return to the Market first.\n";
   for(int p=0;p<12;p++) t+="P"+std::to_string(p+1)+" TwentyFourCharPlayerName DOWN | HP 0 | Eggs 99 +99 | Helping 100%\n";
   t+="\nHold X near a downed teammate to revive.";
   measureBounds(t,ml,mc,mll);
  }
  require(ml<=28,"the fight-result screen stays within 28 lines (measured 25)");
  require(mc<=1500,"the fight-result screen stays within 1500 chars (measured 1302)");
  require(mll<=110,"no result line exceeds 110 chars (measured 98)");
 }
 std::cout<<"text_focus: "<<checks<<" checks passed\n";
 return 0;
}
