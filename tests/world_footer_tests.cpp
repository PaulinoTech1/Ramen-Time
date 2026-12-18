// World footer (2026-12-18): the walking HUD footer ended with the
// streamer's engine note ("Detail: two detail slots follow the two
// closest chunks; adjacent areas stay loaded."). It told a player
// nothing they could act on. The footer keeps its controls lines.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool has(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
int main() {
 for(int a=0;a<kWorldAreas;a++) for(unsigned presence:{1u,3u,15u,4095u}) {
  DistrictWorld w; w.enter(presence);
  w.area=static_cast<AreaId>(a);
  w.visited=0xFFFFFFFFu;
  const auto t=worldText(w,presence);
  const std::string tag="area "+std::to_string(a)+" presence "+std::to_string(presence);
  require(!has(t,"detail slots") && !has(t,"chunks") && !has(t,"stay loaded") && !has(t,"\nDetail:"),tag+": no engine note on the walking HUD");
  require(has(t,"Left stick / lower-left touch: walk."),tag+": the walk line stays");
  require(has(t,"Press Map to see the world map (no fast travel; walk or scooter)."),tag+": the map line stays");
  if(!w.inTechnocopia()) require(has(t,presence==1u?"Stand at a gate and press Confirm to cross.":"Stand at a gate and press Confirm to move the whole party."),tag+": the gate line matches the party");
  else require(has(t,"Doors and the elevator open with Confirm."),tag+": Technocopia keeps its door line");
 }
 // The live session guide carries no engine note either.
 Session s; s.progress.openingVictory=true; s.world.enter(1u);
 const auto g=s.explorationGuideText(1u);
 require(!has(g,"detail slots"),"session guide: no engine note");
 std::cout<<"world_footer: "<<(checks-failures)<<"/"<<checks<<(failures==0?" PASS\n":" FAIL\n");
 return failures==0?0:1;
}
