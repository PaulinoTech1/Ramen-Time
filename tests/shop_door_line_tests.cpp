// Shop door line: every guide, goal, handoff and gate line that sends the
// player into a ramen shop tells them once, in order, what to do: press
// Confirm at the door, then walk to the counter and order. The old line
// read "step inside its ramen shop, and press Confirm (X) to step inside,
// walk to the counter, and order", saying "step inside" twice in one
// sentence. This sweeps every area, every seal count from 0 to 14 and
// bosses discovered or not, and checks that no sentence says "step
// inside" twice and that the new wording is what the player reads.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static int count(const std::string& s,const std::string& frag) { int n=0; for(std::size_t p=s.find(frag);p!=std::string::npos;p=s.find(frag,p+frag.size())) ++n; return n; }
static std::vector<std::string> sentences(const std::string& text) {
 std::vector<std::string> out; std::string cur;
 for(std::size_t i=0;i<text.size();++i) {
  const char c=text[i];
  if(c=='\n' || (c=='.' && (i+1==text.size() || text[i+1]==' ' || text[i+1]=='\n'))) { out.push_back(cur); cur.clear(); continue; }
  cur+=c;
 }
 if(!cur.empty()) out.push_back(cur);
 return out;
}
static int doorLines{};
static void checkText(const std::string& text,const std::string& where) {
 for(const auto& line:sentences(text)) {
  std::string low=line; for(auto& c:low) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  require(count(low,"step inside")<=1,where+": one sentence says step inside twice: "+line);
 }
 require(text.find("to step inside, walk to the counter, and order")==std::string::npos,where+": old order line is gone");
 require(text.find("step inside its ramen shop, and press")==std::string::npos,where+": old shop line is gone");
 require(text.find("Step inside its ramen shop and press")==std::string::npos,where+": old gate line is gone");
 if(text.find("to step inside, then walk to the counter and order")!=std::string::npos) ++doorLines;
}
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
int main() {
 auto h=std::make_unique<Session>(); Session& s=*h;
 s.progress.openingVictory=true; s.progress.victories=1;
 const auto baseBosses=s.bossProgress;
 for(int seals=0;seals<=14;++seals) for(int disc=0;disc<2;++disc) for(int a=0;a<static_cast<int>(AreaId::Count);++a) {
  s.bossProgress=baseBosses;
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
  for(int side:{-1,1,-2,2}) checkText(s.world.gatePromptForSide(side),where+" gate "+std::to_string(side));
 }
 require(doorLines>=100,"the sweep reached the door line many times ("+std::to_string(doorLines)+")");
 // The line the player reads at the Canal before the Kettle Warden is met.
 s.bossProgress=baseBosses; s.world.area=AreaId::Canal;
 require(s.explorationGoal()=="Next: A seal holder waits at the pressure house, here in the Canal District. Seals 0/14. Walk to the pressure house and press Confirm (X) at its ramen shop door to step inside, then walk to the counter and order.","Canal goal reads in one pass");
 std::cout<<"shop_door_line_tests: "<<checks<<" checks, "<<doorLines<<" door lines\n";
 return 0;
}
