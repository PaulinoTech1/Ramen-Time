// Reachability (2026-12-12): after a second loss to the same boss with
// crew off, the wipe retry line names where the crew toggle lives. The
// host audit's combat bot loses the Golden Chicken rematch and the
// Susano Chicken every time without crew (solo, Second Wind, two
// players) and wins every fight with crew on, so the toggle is the
// in-game way past those walls.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
namespace {
int checks{};
void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
}
using namespace ramen;
int main() {
 auto st=std::make_unique<Session>(); Session& s=*st;
 auto line=[&](BossId id,int defeats,bool crew,unsigned presence) {
  s.setSoloOptions(crew,false);
  s.companions.mask=0u;
  s.bossProgress.bosses[static_cast<std::size_t>(id)].discovered=true;
  s.bossProgress.bosses[static_cast<std::size_t>(id)].defeatCount=defeats;
  s.regionalWipeRetry=id; s.regionalWipeRetryArmed=false;
  return s.regionalWipeRetryLine(presence);
 };
 const std::string one=line(BossId::SusanoChicken,1,false,1u);
 require(has(one,"Press Confirm to retry"),"the retry clause is offered");
 require(!has(one,"Crew companions"),"one loss: no crew tip yet");
 const std::string two=line(BossId::SusanoChicken,2,false,1u);
 require(has(two,kCrewHelpTip),"second loss, solo, crew off: the crew tip shows");
 require(two.find("Press Confirm to retry")<two.find(kCrewHelpTip),"the retry clause still leads");
 require(has(line(BossId::GoldenChicken,5,false,3u),kCrewHelpTip),"two players with crew off: the tip shows (crew fills to 3)");
 require(!has(line(BossId::GoldenChicken,5,false,7u),kCrewHelpTip),"three players: no room for crew, no tip");
 require(!has(line(BossId::GoldenChicken,5,true,1u),kCrewHelpTip),"crew already on: no tip");
 s.regionalWipeRetryArmed=true;
 require(!has(s.regionalWipeRetryLine(1u),kCrewHelpTip),"the armed confirm prompt stays short");
 require(has(kCrewHelpTip,"Return to Main Menu") && has(kCrewHelpTip,"Crew companions"),"the tip names the menu entry and the lobby toggle as the app labels them");
 std::cout<<"crew_help_tip: "<<checks<<" checks passed\n";
}
