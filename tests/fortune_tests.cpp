#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <iostream>
#include <cstdlib>
#include <cctype>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"fortune assertion failed: "<<why<<'\n'; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
void acknowledge(ramen::Session& s,unsigned player=0) { for(int t=0;t<ramen::kOpeningMinLineTicks;t++) s.step(idle(),15); auto in=idle(); in[player].interact=true; s.step(in,15); }
void rejects(const std::string& text) { auto f=ramen::FortuneEncounter::mainStory(); const auto before=ramen::saveFortune(f); require(!ramen::loadFortune(text,f),"corrupt record rejected"); require(ramen::saveFortune(f)==before && f.blocking(),"reject cannot skip pending mandatory scene"); }
std::string record(const std::string& p) { return "RTFORTUNE 1 "+std::to_string(ramen::openingHash(p))+"\n"+p; }
std::array<std::string,7> frozen(const ramen::Session& s) { return {{ramen::saveArenaState(s.arena),ramen::saveOpeningState(s.opening),ramen::saveMealState(s.meal),ramen::saveNarrative(s.story),ramen::saveCat(s.cat),ramen::saveWorld(s.world),ramen::saveWinter(s.winter)}}; }
}
int main() {
 using namespace ramen;
 require(std::string(kFortunePrediction)=="You will find a soft soul. One you should befriend.","exact gentle ambiguous prediction");
 for(const auto& node:kFortuneScene) { std::string text=std::string(node.title)+" "+node.text; for(auto& c:text) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); require(text.find("cat")==std::string::npos && text.find("kitten")==std::string::npos && text.find("feline")==std::string::npos,"no forbidden animal words anywhere in her scene"); }
 Session s; require(!s.fortune.campaign,"component fixtures do not implicitly become app campaign"); s.beginFortuneRestore(); require(s.fortune.blocking() && !s.fortune.complete(),"Android campaign entry always arms mandatory prelude");
 s.world.enter(15);s.world.visited=7;s.progress.genoGreeted=true; // The world is established before the encounter can gate input.
 const auto old=frozen(s); auto input=idle(); input[0].interact=true;
 for(int t=0;t<100;t++) { s.step(input,15); require(s.fortune.page==0 && frozen(s)==old,"held input cannot skip scene or advance old gameplay"); }
 require(!s.openCounter() && !s.openCat() && !s.beginExploration(15) && !s.openWinter(15),"all noncombat/story interaction entry points gated");
 s.restartFight(15); s.startHungryFight(15); s.prepareArenaFrame(input,1); require(frozen(s)==old,"restart/input/presence cannot bypass gate or mutate checkpoint");
 input[0].connected=false; s.step(input,15); require(s.fortune.page==0,"disconnected cannot acknowledge"); input=idle(); input[0].interact=true; input[0].cancel=true; s.step(input,15); require(s.fortune.page==0,"cancel cannot acknowledge"); s.step(idle(),0); s.step(input,0); require(s.fortune.page==0,"absent cannot acknowledge");
 int predictionEntries=0;
 for(int page=0;page<3;page++) {
  require(s.fortune.page==page && !fortuneText(s.fortune).empty(),"three beats are one encounter");
  if(page==1) ++predictionEntries;
  FortuneEncounter copy; require(loadFortune(saveFortune(s.fortune),copy) && copy.page==page && copy.blocking(),"each unfinished page restores same ongoing encounter");
  auto held=idle(); held[3].fire=true; for(int t=0;t<60;t++) copy.step(held,15); require(copy.page==page,"restored physical holds cannot skip");
  acknowledge(s,static_cast<unsigned>(page));
 }
 require(predictionEntries==1 && s.fortune.complete() && fortuneText(s.fortune).empty(),"one prediction then no later explanation or return text");
 const auto done=saveFortune(s.fortune);s.world.returnMarket(); require(s.opening.line==0 && s.opening.ajitama==0,"original forced ordering still untouched");
 for(int line=0;line<kOpeningLineCount;line++) acknowledge(s);
 require(s.opening.stage==OpeningStage::Entrance && s.opening.ajitama==4,"all answers still force four ajitama");
 for(int t=0;t<500 && !s.opening.fightReady();t++) { auto in=idle(); in[0].interact=true; s.step(in,15); } // the entrance runs 240 ticks plus the Fourth Egg QTE (up to 106)
 require(s.opening.fightReady() && s.arena.finalPhase==3 && s.fortune.complete(),"unskippable entrance hands to same three-phase fight after prelude");
 for(int reload=0;reload<1000;reload++) { FortuneEncounter copy; require(loadFortune(done,copy) && copy.complete() && !copy.blocking() && fortuneText(copy).empty(),"completed save never presents woman or prediction again"); copy.step(input,15); require(saveFortune(copy)==done,"completed ledger cannot advance/reopen"); }
 for(int t=0;t<60000;t++) { s.step(idle(),15); require(s.fortune.page==3 && fortuneText(s.fortune).empty(),"60k-tick normal simulation cannot return to prophecy"); }
 for(std::size_t i=0;i<done.size();i++) { auto bad=done; bad[i]=bad[i]=='8'?'7':'8'; rejects(bad); }
 rejects(""); rejects(std::string(129,'x')); rejects("RTFORTUNE 2 0\n0"); rejects(done.substr(0,done.size()-1)); for(const char* p:{"-1","4","999999999999999999999999","nan","1 trailing","0 1"}) rejects(record(p));
 // Durable high-water merge prevents a stale Bundle from replaying a completed preference record.
 for(int a=0;a<4;a++) for(int b=0;b<4;b++) {
  auto first=FortuneEncounter::mainStory(),second=first; first.page=a; second.page=b; FortuneEncounter merged;
  require(mergeFortune(saveFortune(first),saveFortune(second),merged) && merged.page==std::max(a,b),"valid Bundle/preference merge is monotonic");
 }
 FortuneEncounter merged; require(mergeFortune("bad",done,merged) && merged.complete(),"corrupt Bundle cannot hide completed prefs"); require(mergeFortune(done,"bad",merged) && merged.complete(),"corrupt prefs cannot hide completed Bundle"); const auto beforeMerge=saveFortune(merged); require(!mergeFortune("bad","bad",merged) && saveFortune(merged)==beforeMerge,"invalid pair cannot mutate restore destination");
 Session transaction; transaction.beginFortuneRestore(); transaction.prepareFortuneRestore(); require(!transaction.fortune.blocking(),"data restore temporarily allows existing checkpoint initialization"); transaction.beginFortuneRestore(); require(transaction.fortune.blocking(),"restore transaction always rearms before gameplay");
 // Existing content can fulfill the ambiguous wording without ANY back-reference/callback.
 Narrative customer; MarketCat cat;
 for(int scene=0;scene<6;scene++) { customer.emit(StoryEvent::CounterVisit); customer.talk(); require(customer.emit(StoryEvent::Acknowledge),"original six customer scenes complete after prophecy"); }
 cat.relationships[0].trust=60; require(cat.adopt(0,customer)==CatResult::Adopted && std::string(kCustomerStory[1].text).find("Sorry, it's all gone.")!=std::string::npos,"existing stray adoption and refusal/slurp unchanged");
 WinterRomance winter; auto world=DistrictWorld{}; world.exploring=true; world.area=AreaId::Canal; world.visited=3; world.walkers[0]={-3,2.4f};
 for(int serial=1;serial<=13;serial++) { world.visits[1]=serial; winter.arrive(serial); if(winter.eligible()) { require(winter.open(world,1),"romance available"); for(int t=0;t<kCounterMinTicks;t++) winter.step(idle(),1,world); auto in=idle(); in[0].interact=true; winter.step(in,1,world); } }
 require(winter.progress.complete() && winter.householdAdopted && saveFortune(s.fortune)==done,"Mira/Eli/Pip can complete with no prophecy explanation or return");
 Session legacy; legacy.opening=MarketOpening::afterOrder(); legacy.arena.players[0].present=true; legacy.arena.players[0].health=0; legacy.openCounter(); legacy.beginFortuneRestore();require(!legacy.fortuneBlocking(),"legacy counter is not interrupted before world exploration");legacy.meal.counterOpen=false;legacy.world.enter(15);legacy.world.visited=7;legacy.progress.genoGreeted=true; const auto keep=frozen(legacy); for(int t=0;t<60;t++) legacy.step(idle(),15); require(frozen(legacy)==keep,"missing older record catches up once without erasing saved stories/menu/fight");
 for(int p=0;p<3;p++) acknowledge(legacy); require(legacy.world.exploring && legacy.fortune.complete(),"legacy exploration resumes after the later one-time encounter");
 std::cout<<"fortune checks="<<checks<<" PASS; forced campaign prelude once/save, no animal words/explanation, original stories/fight preserved, RTFORTUNE1 corruption rejection\n";
}