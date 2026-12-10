// Companion depth pass 3: crew as characters. On main the companions
// never spoke: no victory/wipe reaction, no arrival word, nothing at
// the counter. Lines are per actual slot identity, distinct, honest.
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/crew_voice.h"
#include "gameplay/session.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const char* what){++checks;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
static bool has(const std::string& t,const char* n){return t.find(n)!=std::string::npos;}
int main(){
 // No crew, no voice, every moment.
 for(auto m:{CrewMoment::Victory,CrewMoment::Wipe,CrewMoment::Arrival,CrewMoment::Counter})
  require(crewMomentText(m,0u,0,"Market").empty(),"no crew stays silent");
 // Distinct lines: 12 identities x 4 moments, no duplicates, no em dashes.
 std::set<std::string> seen;
 for(auto m:{CrewMoment::Victory,CrewMoment::Wipe,CrewMoment::Arrival,CrewMoment::Counter})
  for(int slot=0;slot<12;slot++){
   const std::string line=crewMomentLine(m,slot);
   require(!line.empty(),"every identity has a line");
   require(seen.insert(line).second,"no line is shared");
   require(line.find("\xE2\x80\x94")==std::string::npos,"no em dashes");
  }
 require(seen.size()==48,"48 distinct crew lines");
 // Speaker is the actual slot identity, rotating by seed.
 require(has(crewMomentText(CrewMoment::Victory,6u,0),"Theo:"),"seed 0 Theo speaks");
 require(has(crewMomentText(CrewMoment::Victory,6u,1),"Wren:"),"seed 1 Wren speaks");
 require(has(crewMomentText(CrewMoment::Victory,6u,2),"Theo:"),"rotation wraps");
 require(has(crewMomentText(CrewMoment::Victory,(1u<<0)|(1u<<5),1),"Pax:"),"non-Theo/Wren crew speaks as itself");
 require(has(crewMomentText(CrewMoment::Wipe,6u,0),"No progress was lost."),"wipe states the honest rule");
 require(has(crewMomentText(CrewMoment::Arrival,6u,0,"Canal District"),"Canal District, first visit"),"arrival names the district");
 // Session wiring: regional victory banner carries a crew line.
 {
  auto s=std::make_unique<Session>();
  s->setSoloOptions(true,false);
  s->opening.stage=OpeningStage::Fight;
  s->progress.openingVictory=true;
  s->progress.result=RunResult::Victory;
  s->world.enter(1u);
  require(s->startRegionalFight(BossId::KettleWarden,1u),"regional fight starts");
  require(s->companions.mask==6u,"crew present");
  // Force the win through the production tail.
  s->regional->setBossHealth(0);
  std::array<Input,12> in{}; in[0].connected=true;
  for(int i=0;i<600 && s->regional.has_value();i++){s->regional->setBossHealth(0); s->step(in,1u);}
  require(!s->regional.has_value(),"fight resolved");
  require(has(s->ambientText,"is beaten"),"victory banner present");
  require(has(s->ambientText,"Theo:")||has(s->ambientText,"Wren:"),"crew reacts to victory");
 }
 // Session wiring: wipe leaves a crew line, not silence; without crew
 // the ambient stays empty so the guide shows (pinned behavior).
 {
  auto s=std::make_unique<Session>();
  s->setSoloOptions(true,false);
  s->opening.stage=OpeningStage::Fight;
  s->progress.openingVictory=true;
  s->progress.result=RunResult::Victory;
  s->world.enter(1u);
  require(s->startRegionalFight(BossId::KettleWarden,1u),"regional fight starts for wipe");
  for(int i=0;i<3;i++) s->regional->arena().players[static_cast<std::size_t>(i)].health=0;
  std::array<Input,12> in{}; in[0].connected=true;
  for(int i=0;i<600 && s->regional.has_value();i++){for(int j=0;j<3;j++) s->regional->arena().players[static_cast<std::size_t>(j)].health=0; s->step(in,1u);}
  require(!s->regional.has_value(),"wipe resolved");
  require(has(s->ambientText,"No progress was lost."),"crew reacts to wipe honestly");
 }
 // Counter: crew waits, never orders; line names a crew member.
 {
  auto s=std::make_unique<Session>();
  s->setSoloOptions(true,false);
  s->opening.stage=OpeningStage::Fight;
  s->progress.openingVictory=true;
  s->progress.result=RunResult::Victory;
  s->world.enter(1u);
  s->companions.syncSlots(1u,false);
  require(s->openCounter(nullptr,1u),"counter opens");
  require(has(s->ambientText,"Theo:")||has(s->ambientText,"Wren:"),"crew speaks at the counter");
 }
 std::cout<<"crew_voice: "<<checks<<" checks PASS\n";
 return 0;
}
