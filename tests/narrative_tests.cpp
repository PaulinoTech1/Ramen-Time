#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
#include <cctype>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"narrative assertion failed: "<<message<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
void settle(ramen::Narrative& n) { for(int t=0;t<21;t++) n.step(idle(),15); }
void confirm(ramen::Narrative& n,int player=0,unsigned presence=15) { settle(n); auto in=idle(); in[static_cast<std::size_t>(player)].interact=true; n.step(in,presence); n.step(idle(),presence); }
std::string record(const std::string& p) { return "RTSTORY 1 "+std::to_string(ramen::mealHash(p))+"\n"+p; }
void rejects(const std::string& text) { ramen::Narrative d; d.emit(ramen::StoryEvent::CounterVisit); d.talk(); const auto before=ramen::saveNarrative(d); require(!ramen::loadNarrative(text,d),"invalid save rejected"); require(ramen::saveNarrative(d)==before,"rejection transactional"); }
std::string lower(std::string s) { for(char& c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
void canon(const std::string& text) {
 const auto s=lower(text);
 for(const char* bad:{"i am poor","i'm poor","i have no money","i cannot afford","i can't afford","my poverty","financial hardship","save me from poverty","charity will fix"}) require(s.find(bad)==std::string::npos,"no poverty declarations/moral speech");
}
}
int main() {
 using namespace ramen;
 require(validateStoryDefinitions(kCustomerStory,kCustomerTransitions),"story validates");
 { auto n=kCustomerStory; n[2].id=44; require(!validateStoryDefinitions(n,kCustomerTransitions),"missing node reference"); n=kCustomerStory; n[3].text=nullptr; require(!validateStoryDefinitions(n,kCustomerTransitions),"missing text"); }
 { auto t=kCustomerTransitions; t[2].to=99; require(!validateStoryDefinitions(kCustomerStory,t),"missing destination"); t=kCustomerTransitions; t[2].to=1; require(!validateStoryDefinitions(kCustomerStory,t),"cycle rejected"); t=kCustomerTransitions; t[2].event=StoryEvent::CounterVisit; require(!validateStoryDefinitions(kCustomerStory,t),"invalid event"); t=kCustomerTransitions; t[2].anyFlags=128; require(!validateStoryDefinitions(kCustomerStory,t),"invalid condition"); t=kCustomerTransitions; t[2]=t[1]; require(!validateStoryDefinitions(kCustomerStory,t),"duplicate/missing transition"); t=kCustomerTransitions; t[2].minVisits=0; require(!validateStoryDefinitions(kCustomerStory,t),"invalid visit condition"); }
 for(const auto& node:kCustomerStory) canon(node.text);
 require(std::string(kCustomerStory[0].text).find("Not sure I even like ramen. Cats? Not for me.")!=std::string::npos,"initial dislikes explicit");
 require(std::string(kCustomerStory[1].text).find("CUSTOMER: Sorry, it's all gone.\nHe immediately slurps loudly.")!=std::string::npos,"exact line then loud slurp");
 require(std::string(kCustomerStory[4].text).find(kCatFood)!=std::string::npos,"last ramen is cat-safe fiction");
 require(std::string(kCatSafetyNotice).find("not a real-world feeding recommendation")!=std::string::npos,"safety disclaimer");
 for(const char* word:{"sodium","onion","garlic","unsuitable ingredients","Do not feed ordinary ramen to cats."}) require(std::string(kCatSafetyNotice).find(word)!=std::string::npos,"safety specifics");
 // Both branches, all players; every stage survives active and inactive restore.
 for(int branch=0;branch<2;branch++) for(int player=0;player<4;player++) {
  Narrative n; require(!n.emit(StoryEvent::Acknowledge),"cannot skip without visit");
  for(int scene=0;scene<kCustomerScenes;scene++) {
   require(n.emit(StoryEvent::CounterVisit) && n.ready,"visit makes pending scene");
   require(validNarrative(n),"pending state valid");
   n.talk(); settle(n);
   if(scene==0 && branch==1) { auto in=idle(); in[static_cast<std::size_t>(player)].z=1; n.step(in,15); n.step(idle(),15); }
   const auto text=narrativeText(n); canon(text);
   if(scene==2) require(text.find(branch==0?"remembers your question":"small nod")!=std::string::npos,"persistent branch condition changes text");
   if(scene==3 || scene==4) require(text.find(kCatSafetyNotice)!=std::string::npos,"safety notice visible during setup and share");
   Narrative restored; require(loadNarrative(saveNarrative(n),restored),"active save restores");
   require(n.stage==restored.stage && n.visits==restored.visits && n.events==restored.events && n.ready==restored.ready && restored.active,"persistent facts exact");
   // Selection deliberately ephemeral. Restore starts with choice zero; choose again if required.
   n=restored; settle(n);
   if(scene==0 && branch==1) { auto in=idle(); in[static_cast<std::size_t>(player)].z=1; n.step(in,15); n.step(idle(),15); }
   confirm(n,player); require(n.stage==scene+1 && !n.ready && !n.active,"acknowledge advances once");
   require(n.events==((1u<<static_cast<unsigned>(scene+1))-1u),"event ledger contiguous");
   if(scene==0) require(n.flags==(branch==0?kAskedSpecials:kWatchedQuietly),"branch persisted");
   n.talk(); confirm(n,player); require(n.stage==scene+1,"same visit only rereads");
   require(loadNarrative(saveNarrative(n),restored),"inactive save restores"); n=restored;
  }
  require(n.complete(),"quest completes"); n.talk(); require(narrativeText(n).find("QUEST COMPLETE")!=std::string::npos,"completion displayed");
  const auto flags=n.flags,events=n.events; for(int i=0;i<100;i++) { n.emit(StoryEvent::CounterVisit); n.talk(); confirm(n,player); }
  require(n.complete() && n.flags==flags && n.events==events,"completion idempotent");
 }
 // Late encounter: skipped/ignored visits never skip scenes or force charity.
 { Narrative n; for(int i=0;i<100010;i++) n.emit(StoryEvent::CounterVisit); require(n.visits==100000 && n.stage==0,"background visits bounded, no skipped story"); n.talk(); confirm(n); require(n.stage==1,"late entry progresses normally"); }
 // Debounce, absent/disconnected/cancel handling and simultaneous co-op acknowledgement.
 { Narrative n; n.emit(StoryEvent::CounterVisit); n.talk(); auto held=idle(); held[0].interact=true;
  for(int i=0;i<100;i++) n.step(held,1); require(n.stage==0,"held across open cannot advance");
  settle(n); auto in=idle(); in[0].interact=true; in[0].connected=false; n.step(in,1); require(n.stage==0,"disconnected ignored");
  in=idle(); in[0].interact=true; n.step(in,0); require(n.stage==0,"absent ignored");
  in[0].cancel=true; n.step(in,1); require(n.stage==0,"cancel ignored");
  n.step(idle(),15); in=idle(); for(auto& p:in) p.interact=true; n.step(in,15); require(n.stage==1,"four confirms only advance once");
 }
 // Codec rejects valid-checksum but invalid facts, future versions, truncation and bit corruption.
 for(const std::string p:{"-1 0 0 0 0 0","7 7 127 1 0 0","2 1 3 1 0 0","2 2 1 1 0 0","1 1 1 3 0 0","0 0 0 0 1 0","6 6 63 1 1 0","0 100001 0 0 1 0","1 1 1 1 2 0","1 1 1 1 0 2","1 1 1 0 0 0","1 1 1 1 1 0","1 1 1 1 0 0 extra"}) rejects(record(p));
 rejects(""); rejects(std::string(1025,'x')); rejects("RTSTORY 2 0\n0 0 0 0 0 0");
 { Narrative n; const auto s=saveNarrative(n); for(std::size_t i=0;i<s.size();i++) { rejects(s.substr(0,i)); auto corrupt=s; corrupt[i]='X'; rejects(corrupt); } }
 for(int stage=0;stage<8;stage++) for(int visits=0;visits<9;visits++) for(unsigned flags=0;flags<8;flags++) for(int r=0;r<2;r++) {
  Narrative n; n.stage=stage; n.visits=visits; n.flags=flags; n.events=(1u<<static_cast<unsigned>(stage))-1u; n.ready=r!=0;
  Narrative out; const bool valid=validNarrative(n); require(loadNarrative(saveNarrative(n),out)==valid,"state grid validity roundtrip");
 }
 // Integrated Session: opening/fight gates intact, story pauses menu, no charge/rewards.
 { Session s; const auto opening=saveOpeningState(s.opening); const auto meal=saveMealState(s.meal); const auto checkpoint=saveArenaState(s.arena);
  require(!s.openCounter() && s.story.visits==0,"opening cannot trigger narrative"); require(saveOpeningState(s.opening)==opening && saveMealState(s.meal)==meal && saveArenaState(s.arena)==checkpoint,"opening meal fight untouched");
  s.opening=MarketOpening::afterOrder(); require(!s.openCounter(),"active fight cannot trigger narrative");
  s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0;
  require(s.openCounter() && s.story.visits==1,"loss permits counter and story"); require(s.openCounter() && s.story.visits==1,"repeated open idempotent");
  for(int i=0;i<21;i++) s.step(idle(),15);
  auto in=idle(); in[3].collect=true; s.step(in,15); require(s.story.active,"player four Square talks");
  const auto foodBefore=saveMealState(s.meal),fightBefore=saveArenaState(s.arena); const int fullness=s.meal.diners[0].fullness;
  for(int i=0;i<21;i++) s.step(idle(),15);
  in=idle(); in[0].interact=true; s.step(in,15); require(s.story.stage==1,"session completes first scene");
  require(saveMealState(s.meal)==foodBefore && s.meal.diners[0].fullness==fullness && saveArenaState(s.arena)==fightBefore,"story consumes no tickets/food and fight frozen");
  s.step(in,15); require(s.meal.diners[0].trayCount()==0,"held story confirm never orders");
  s.meal.counterOpen=false; s.openCounter(); require(s.story.visits==2 && s.story.ready,"next visit advances eligibility");
  const auto recordStory=saveNarrative(s.story); s.restartFight(15); require(s.story.stage==1 && !s.story.active,"restart keeps persistent story");
  Narrative restored; require(loadNarrative(recordStory,restored) && restored.stage==1,"independent record compatible");
 }
 // Complete both paths through real Session input/menu routing with inter-visit restores.
 for(int branch=0;branch<2;branch++) {
  Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0;
  for(int scene=0;scene<kCustomerScenes;scene++) {
   require(s.openCounter(),"integrated visit");
   for(int i=0;i<21;i++) s.step(idle(),15);
   auto in=idle(); in[2].collect=true; s.step(in,15); require(s.story.active,"integrated talk");
   for(int i=0;i<21;i++) s.step(idle(),15);
   if(scene==0 && branch==1) { in=idle(); in[2].z=1; s.step(in,15); s.step(idle(),15); }
   in=idle(); in[2].interact=true; s.step(in,15); s.step(idle(),15);
   require(s.story.stage==scene+1,"integrated stage advance");
   // A pending data-driven story branch (Perfect Pressure at visit 4,
   // Topology of Rain at visit 6) holds the counter until the player
   // chooses; resolve it with the default option before leaving.
   for(int drain=0; drain<5 && storyPendingQuest(s.quests,s.story.visits,StoryTrigger::Counter)!=-1; drain++) {
    s.step(idle(),15);
    auto choose=idle(); choose[0].interact=true; s.step(choose,15);
   }
   // The modal steps re-hold the meal's confirm, so release once more
   // before the Leave press, or the held interact is not a fresh edge.
   s.step(idle(),15);
   // The Perfect Pressure choice opens the cooking challenge modal, which
   // consumes the frame until completed; finish it (optimal parameters
   // succeed on confirm) before leaving the counter.
   if(s.challenge.open) {
    auto confirm=idle(); confirm[0].interact=true; s.step(confirm,15); s.step(idle(),15);
    require(!s.challenge.open,"challenge completes before leaving");
   }
   // Leave using the preserved meal action, not a test-only story mutation.
   s.meal.diners[2].cursor=kActionLeave; s.step(in,15); s.step(idle(),15);
   require(!s.meal.counterOpen,"leave via restaurant controller input");
   Session restored;
   require(loadArenaState(saveArenaState(s.arena),restored.arena),"fight checkpoint alongside story");
   require(loadOpeningState(saveOpeningState(s.opening),restored.opening),"RTOPEN 1 alongside story");
   require(loadMealState(saveMealState(s.meal),restored.meal),"RTMEAL 1 alongside story");
   require(loadNarrative(saveNarrative(s.story),restored.story),"story alongside older records");
   s=restored;
  }
  require(s.story.complete() && s.story.flags==(branch==0?kAskedSpecials:kWatchedQuietly),"integrated completion and branch restore");
 }
 // Compatibility: an old RTMEAL open-counter save with no RTSTORY can start immediately.
 { Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(1); s.arena.players[0].health=0;
  s.meal.open(); s.beginStoryRestore(); require(s.story.visits==1 && s.story.ready,"legacy open counter starts first scene");
  s.story.stage=6; s.beginStoryRestore(); require(s.story.stage==0 && s.story.flags==0,"restore defaults clear stale process globals");
  s.meal.counterOpen=false; s.beginStoryRestore(); require(s.story.visits==0 && !s.story.ready,"legacy closed counter waits for visit");
 }
 // Seeded event/input soak with periodic persistence and range invariants.
 { Narrative n; unsigned rng=0x7a18u;
  for(int t=0;t<60000;t++) {
   rng=rng*1664525u+1013904223u;
   if(t%1000==0) n.emit(StoryEvent::CounterVisit);
   if(t%1000==21) n.talk();
   auto in=idle(); for(unsigned p=0;p<4;p++) { in[p].interact=((rng>>(p+1))&3u)==1; in[p].collect=((rng>>(p+5))&15u)==0; in[p].z=((rng>>(p+9))&1u)!=0?1.f:-1.f; }
   n.step(in,rng&15u);
   require(validNarrative(n),"soak persistent state valid"); require(n.selection>=0 && n.selection<2,"soak choice bounded");
   if(t%127==0) { Narrative restored; require(loadNarrative(saveNarrative(n),restored),"soak restore"); n=restored; }
  }
 }
 // O2 (hardware session 2026-11-26): a fresh confirm tap inside the
 // min-tick window is honored when the window expires instead of
 // being eaten by the edge latch; a level held from entry stays dead.
 { Narrative n; n.emit(StoryEvent::CounterVisit); n.talk();
  auto in=idle(); for(int t=0;t<5;t++) n.step(in,1);
  in[0].interact=true; n.step(in,1); in[0].interact=false; n.step(in,1);
  require(n.active && n.stage==0,"O2: the tap does not fire inside the min-tick window");
  for(int t=0;t<kCounterMinTicks;t++) n.step(in,1);
  require(n.stage==1 && !n.active,"O2: the queued fresh tap acknowledges when the window expires"); }
 { Narrative n; n.emit(StoryEvent::CounterVisit); n.talk();
  auto in=idle(); in[0].interact=true; for(int t=0;t<kCounterMinTicks+5;t++) n.step(in,1);
  require(n.active && n.stage==0,"O2: a confirm level held from entry never acknowledges"); }
 std::cout<<"narrative tests: "<<checks<<" checks passed\n";
}