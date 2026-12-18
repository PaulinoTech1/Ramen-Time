// Seal place phrase: the seal line names a district that is also the
// area name with that area's own preposition, so it reads "A seal holder
// waits in the Canal District", "holds a seal on Portland Street", "at
// Quinsigamond Lake", never "waits in Portland Street". The victory handoff
// says "go to the Canal District" the same way. The sweep covers every
// area, seal counts 0 to 14 and bosses discovered or not, across the
// goal, the guide, the victory handoff and the scooter pointer.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static const char* kWrong[]={"in Portland Street","in Worcester Common","in Quinsigamond Lake","in Kelley Square","in Norwich Street","in Shrewsbury Street","in Southbridge Street","in Canal District","go to Canal District","Travel to Canal District"};
static int seen{};
static void checkText(const std::string& text,const std::string& where) {
 for(const char* w:kWrong) require(text.find(w)==std::string::npos,where+": reads \""+w+"\": "+text.substr(0,160));
 if(text.find(" waits on ")!=std::string::npos || text.find(" holds a seal on ")!=std::string::npos || text.find(" waits in the Canal District")!=std::string::npos || text.find(" seal in the Canal District")!=std::string::npos) ++seen;
}
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
int main() {
 auto h=std::make_unique<Session>(); Session& s=*h;
 s.progress.openingVictory=true; s.progress.victories=1;
 const auto base=s.bossProgress;
 // The first seal line after the opening fight, from the Market.
 require(s.explorationGoal().rfind("Next: A seal holder waits in the Canal District. Seals 0/14.",0)==0,"first seal line: "+s.explorationGoal());
 for(int seals=0;seals<=14;++seals) for(int disc=0;disc<2;++disc) for(int a=0;a<static_cast<int>(AreaId::Count);++a) {
  s.bossProgress=base;
  int n=0;
  for(const auto& def:kBossDefs) {
   if(std::string(def.tier)=="regional" && n<seals) { defeatRecord(s,def.id); ++n; continue; }
   s.bossProgress.bosses[static_cast<std::size_t>(def.id)].discovered=disc!=0;
  }
  s.world.area=static_cast<AreaId>(a);
  const std::string where="seals "+std::to_string(seals)+(disc?" discovered":" undiscovered")+" area "+std::to_string(a);
  checkText(s.explorationGoal(),where+" goal");
  checkText(s.explorationGuideText(15),where+" guide");
  checkText(s.victoryHandoffText(),where+" handoff");
  s.world.scooters[0].riding=true;
  checkText(s.scooterObjectiveLine(1),where+" scooter");
  s.world.scooters[0].riding=false;
 }
 require(seen>=100,"the sweep read the place phrase many times ("+std::to_string(seen)+")");
 std::cout<<"seal_place_phrase_tests: "<<checks<<" checks, "<<seen<<" place lines\n";
 return 0;
}
