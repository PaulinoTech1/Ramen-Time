#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"cat assertion failed: "<<message<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
ramen::Narrative completed() { ramen::Narrative n; for(int i=0;i<6;i++) { n.emit(ramen::StoryEvent::CounterVisit); n.talk(); require(n.emit(ramen::StoryEvent::Acknowledge),"complete all original scenes"); } return n; }
std::string record(const std::string& p) { return "RTCAT 1 "+std::to_string(ramen::mealHash(p))+"\n"+p; }
void rejects(const std::string& s) { ramen::MarketCat c; c.relationships[2].trust=30; const auto before=ramen::saveCat(c); require(!ramen::loadCat(s,c),"reject corrupt cat record"); require(ramen::saveCat(c)==before,"rejection transactional"); }
void settle(ramen::Session& s,unsigned presence=15,int ticks=21) { for(int t=0;t<ticks;t++) s.step(idle(),presence); }
void press(ramen::Session& s,int player,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(player)].interact=true; s.step(in,presence); s.step(idle(),presence); }
}
int main() {
 using namespace ramen;
 const auto done=completed();
 MarketCat c; Restaurant meal;
 require(MarketCat::id==1,"one stable quest cat"); require(validCat(c),"defaults valid");
 for(int p=0;p<4;p++) {
  require(!c.recognized(p) && !c.befriended(p),"new faces per slot");
  require(c.pet(p)==CatResult::Petted,"pet accepted"); require(c.relationships[static_cast<std::size_t>(p)].trust==5,"cautious pet trust");
  require(c.pet(p)==CatResult::Wait,"pet cooldown blocks spam");
 }
 require(c.pet(-1)==CatResult::NotReady && c.pet(12)==CatResult::NotReady,"invalid player pet");
 require(!c.recognized(-1) && !c.befriended(4),"bad relationship indexes");
 Narrative early; early.emit(StoryEvent::CounterVisit); early.talk(); early.emit(StoryEvent::Acknowledge);
 for(int t=0;t<180;t++) c.tick(early);
 require(c.pet(0)==CatResult::Petted && c.recognized(0),"recognition at ten trust"); require(!c.recognized(1),"recognition isolated");
 MarketCat social; social.temperament=CatTemperament::Social; require(social.pet(0)==CatResult::Petted && social.relationships[0].trust==7,"temperament changes approach");
 auto beforeCat=saveCat(c); auto beforeMeal=saveMealState(meal);
 for(int k=0;k<kFoodCount;k++) { meal.diners[0].tray[static_cast<std::size_t>(k)]=1; }
 beforeMeal=saveMealState(meal);
 require(c.feed(0,CatFood::OrdinaryRamen,meal)==CatResult::Unsafe,"ordinary ramen impossible");
 require(c.feed(0,static_cast<CatFood>(8),meal)==CatResult::Unsafe,"unknown food rejected");
 require(saveCat(c)==beforeCat && saveMealState(meal)==beforeMeal,"blocked food mutates neither record");
 require(c.feed(0,CatFood::FictionalSafe,meal)==CatResult::Fed,"safe fictional bowl accepted");
 require(c.hunger==25 && meal.diners[0].tickets==7 && meal.diners[0].trayCount()==5,"separate portion no human tray consumption");
 require(c.relationships[0].trust==20 && c.feed(0,CatFood::FictionalSafe,meal)==CatResult::Wait,"feed trust and cooldown");
 for(int t=0;t<180;t++) c.tick(early);
 require(c.feed(0,CatFood::FictionalSafe,meal)==CatResult::Fed && c.hunger==0,"hunger clamps");
 for(int t=0;t<180;t++) c.tick(early);
 beforeMeal=saveMealState(meal); require(c.feed(0,CatFood::FictionalSafe,meal)==CatResult::Full && saveMealState(meal)==beforeMeal,"full cat costs nothing");
 c.hunger=60; meal.diners[1].tickets=0; beforeCat=saveCat(c);
 require(c.feed(1,CatFood::FictionalSafe,meal)==CatResult::NoTicket && saveCat(c)==beforeCat,"ticket failure atomic");
 require(c.feed(12,CatFood::FictionalSafe,meal)==CatResult::NotReady,"invalid feed slot");
 require(c.adopt(0,done)==CatResult::NotReady,"adoption needs trust");
 for(int j=0;j<20;j++) { for(int t=0;t<180;t++) c.tick(early); c.pet(0); }
 require(c.relationships[0].trust==100 && c.befriended(0),"trust cap and friendship");
 require(c.adopt(0,early)==CatResult::NotReady,"customer quest cannot be interrupted by adoption");
 require(c.adopt(-1,done)==CatResult::NotReady && c.adopt(12,done)==CatResult::NotReady,"invalid adopter");
 require(c.adopt(0,done)==CatResult::Adopted && c.adopter==0,"appropriate adoption after story");
 require(c.adopt(1,done)==CatResult::AlreadyHome && c.adopter==0,"no duplicate adoption");
 MarketCat restored; const auto saved=saveCat(c); require(loadCat(saved,restored),"cat restore"); require(saveCat(restored)==saved,"every persistent cat field roundtrips");
 require(restored.adopter==0 && restored.befriended(0) && !restored.recognized(1),"adoption recognition survive restore"); require(!restored.menuOpen,"menu transient");
 for(int t=0;t<1000;t++) { c.tick(done); restored.tick(done); require(saveCat(c)==saveCat(restored),"deterministic continuation"); }
 MarketCat moving; const float x=moving.offsetX(); for(int t=0;t<100;t++) moving.tick(early);
 require(moving.offsetX()!=x && std::abs(moving.offsetX())<=.4f,"simple movement bounded");
 require(moving.activity(CatWeather::Inclement)==CatActivity::Shelter && moving.offsetZ(CatWeather::Inclement)<0,"future weather hook shelters");
 require(moving.activity(CatWeather::Inclement,true)==CatActivity::Company && moving.offsetX(CatWeather::Calm,true)==0,"customer scenes anchor same cat");
 moving.clock=5400; require(moving.activity()==CatActivity::Rest,"basic rest schedule");
 moving.hunger=99; moving.hungerTicks=599; moving.tick(early); require(moving.hunger==100 && moving.hungerTicks==0,"hunger hook bounded");
 MarketCat sharing; sharing.observeStory(done); require(sharing.customerShared && sharing.hunger==25,"customer cat-safe share applied"); sharing.observeStory(done); require(sharing.hunger==25,"customer share not repeated");
 rejects(""); rejects(std::string(1025,'x')); rejects("RTCAT 2 0\n0"); rejects("RTCAT 1 1\n0");
 rejects(record("2 55 0 0 -1 0 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 101 0 0 -1 0 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 -1 0 0 -1 0 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 600 0 -1 0 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 7200 -1 0 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 0 12 0 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 0 -1 2 0 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 0 -1 0 101 0 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 0 -1 0 0 181 0 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 0 -1 0 0 0 -1 0 0 0 0 0 0 0 0 0"));
 rejects(record("0 55 0 0 -1 0 0 0 0 0 0 0 0 0 0 0 0 0 trailing"));
 for(std::size_t i=0;i<saved.size();i++) { auto bad=saved; bad[i]=bad[i]=='9'?'8':'9'; rejects(bad); }
 auto future=saved; future.replace(6,1,"3"); rejects(future);
 Session s; require(!s.openCat(),"no cats during forced opening"); s.opening=MarketOpening::afterOrder(); require(!s.openCat(),"no cats during combat");
 s.arena.setPresence(1); s.arena.players[0].health=0;
 require(s.openCounter() && !s.openCat(),"wait for quest cat arrival");
 // One sitting plays every beat. The cat menu waits until that scene closes.
 for(int scene=0;scene<6;scene++) {
  for(int i=0;i<21;i++) s.step(idle(),15);
  if(!s.story.active) s.story.talk();
  settle(s); const auto text=narrativeText(s.story);
  if(scene==1) require(text.find("Sorry, it's all gone.")!=std::string::npos && text.find("slurps loudly")!=std::string::npos,"exact refusal and slurp intact");
  if(scene==3 || scene==4) require(text.find(kCatSafetyNotice)!=std::string::npos,"story safety intact");
  require(!s.openCat(),"cat cannot interrupt active customer dialogue"); press(s,0);
  require(s.story.stage==scene+1,"each customer scene still fires once");
 }
 require(s.story.complete() && !s.story.active,"six beats close the scene");
 require(s.openCat(),"same stray menu opens after the scene");
 const auto storyBefore=saveNarrative(s.story); const auto arenaBefore=saveArenaState(s.arena); const auto mealBefore=saveMealState(s.meal);
 settle(s); s.cat.cursor[0]=0; press(s,0);
 require(saveNarrative(s.story)==storyBefore && saveArenaState(s.arena)==arenaBefore,"pet never mutates quest or fight");
 require(saveMealState(s.meal)==mealBefore,"pet no restaurant reward or cost");
 const auto ui=catText(s.cat,s.story,15);
 require(ui.find(kCatSafetyNotice)!=std::string::npos && ui.find("BLOCKED")!=std::string::npos,"feeding UI repeats exact safety notice");
 s.cat.close();
 // Feel Alive A3: the closed-menu line names the real input (the touch
 // MARKET CAT button). Circle closes the counter; it never opens the
 // cat menu, so the old "Circle (or MARKET CAT)" text lied.
 const auto closed=catText(s.cat,s.story,15);
 require(closed.find("MARKET CAT: meet the customer's stray cat")!=std::string::npos && closed.find("Circle")==std::string::npos,"the closed cat line names the MARKET CAT button, never Circle");
 require(s.story.complete(),"six encounters durable");
 s.cat.relationships[3].trust=60; require(s.cat.adopt(3,s.story)==CatResult::Adopted,"fourth player can adopt");
 Session copy; require(loadArenaState(saveArenaState(s.arena),copy.arena),"arena restore unchanged");
 require(loadOpeningState(saveOpeningState(s.opening),copy.opening),"opening restore unchanged");
 require(loadMealState(saveMealState(s.meal),copy.meal),"meal restore unchanged");
 copy.beginStoryRestore(); require(loadNarrative(saveNarrative(s.story),copy.story),"RTSTORY unchanged");
 copy.beginCatRestore(); require(loadCat(saveCat(s.cat),copy.cat),"RTCAT combined restore");
 require(copy.cat.adopter==3 && copy.story.complete() && copy.cat.customerShared,"shared cat facts persist");
 require(copy.openCat(),"restored cat UI opens");
 auto held=idle(); held[0].interact=true; const auto trustBefore=copy.cat.relationships[0].trust;
 for(int t=0;t<30;t++) copy.step(held,15);
 require(copy.cat.relationships[0].trust==trustBefore,"held confirmation after restore ignored");
 settle(copy); copy.cat.cursor[2]=0; auto invalid=idle(); invalid[2].interact=true; invalid[2].connected=false; const int p2=copy.cat.relationships[2].trust;
 copy.step(invalid,15); require(copy.cat.relationships[2].trust==p2,"disconnected cannot pet");
 settle(copy); invalid[2].connected=true; copy.step(invalid,11); require(copy.cat.relationships[2].trust==p2,"absent cannot pet");
 settle(copy); invalid[2].cancel=true; copy.step(invalid,15); require(copy.cat.relationships[2].trust==p2,"cancelled cannot pet");
 copy.cat.cursor[0]=3; settle(copy); press(copy,0); require(!copy.cat.menuOpen && copy.meal.counterOpen,"menu return keeps counter");
 require(copy.openCat() && copy.cat.menuOpen,"Circle/button can reopen"); require(copy.openCat() && !copy.cat.menuOpen,"Circle/button toggles back without acting");
 copy.cat.menuOpen=true; copy.restartFight(15); require(!copy.cat.menuOpen && copy.cat.adopter==3,"fight restart keeps adoption and closes UI");
 // Exercise real menu navigation/confirmation, not only the underlying rule methods.
 Session menu; menu.opening=MarketOpening::afterOrder(); menu.arena.setPresence(15); for(auto& p:menu.arena.players) p.health=0;
 require(menu.openCounter(),"menu integration counter opens"); menu.story=done; require(menu.openCat(),"menu integration cat opens"); settle(menu);
 auto nav=idle(); nav[1].z=1.f; menu.step(nav,15); require(menu.cat.cursor[1]==1 && menu.cat.cursor[0]==0,"stick moves only its player's cat cursor");
 for(int t=0;t<10;t++) menu.step(nav,15); require(menu.cat.cursor[1]==1,"held stick does not repeat selection");
 menu.step(idle(),15); const int tickets=menu.meal.diners[1].tickets; const auto menuStory=saveNarrative(menu.story);
 press(menu,1); require(menu.cat.result[1]==CatResult::Fed && menu.meal.diners[1].tickets==tickets-1,"menu confirmation feeds separate safe bowl");
 require(menu.meal.diners[1].trayCount()==0 && saveNarrative(menu.story)==menuStory,"menu feed neither fabricates human inventory nor advances story");
 menu.cat.relationships[1].trust=60; menu.step(nav,15); require(menu.cat.cursor[1]==2,"stick selects adoption"); menu.step(idle(),15); press(menu,1);
 require(menu.cat.adopter==1 && menu.cat.result[1]==CatResult::Adopted,"menu adoption works after requirements");
 menu.cat.cursor[2]=2; menu.cat.relationships[2].trust=60; press(menu,2); require(menu.cat.adopter==1 && menu.cat.result[2]==CatResult::AlreadyHome,"second menu adopter cannot steal cat");
 nav[3].z=std::numeric_limits<float>::quiet_NaN(); menu.step(nav,15); require(menu.cat.cursor[3]==0,"invalid navigation float neutralized");
 menu.cat.cursor[1]=3; press(menu,1); require(!menu.cat.menuOpen && menu.meal.counterOpen && menu.story.complete(),"return action consumes confirm without restaurant leak");
 // Multi-slot long run: hunger, cooldown, friendship, persistence and corruption stay bounded.
 MarketCat soak; Restaurant supplies; std::uint32_t rng=719u;
 for(int t=0;t<60000;t++) {
  rng=rng*1664525u+1013904223u; const int player=static_cast<int>((rng>>8)&3u);
  soak.tick(done);
  if((rng&7u)==0) soak.pet(player);
  if((rng&31u)==1) { supplies.diners[static_cast<std::size_t>(player)].tickets=8; soak.feed(player,CatFood::FictionalSafe,supplies); }
  if((rng&127u)==2) soak.adopt(player,done);
  require(validCat(soak),"soak invariants");
  MarketCat roundtrip; require(loadCat(saveCat(soak),roundtrip),"soak restore"); require(saveCat(soak)==saveCat(roundtrip),"soak exact roundtrip");
 }
 std::cout<<"cat checks="<<checks<<" PASS\n";
}