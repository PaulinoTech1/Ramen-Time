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
 // Build the player up (2026-12-18): a Starving player hears, right
 // after the retry clause, that the Market counter refills fullness.
 {
  s.regionalWipeRetryArmed=false;
  const std::string fed=line(BossId::GoldenChicken,1,true,1u);
  require(!has(fed,"Starving"),"a fed player gets no hunger clause");
  s.meal.diners[0].fullness=10;
  const std::string hungry=line(BossId::GoldenChicken,1,true,1u);
  require(has(hungry,"Eat at the Market counter first: you are Starving, so fights start at 90% HP with 9 eggs."),"a Starving solo player is told to eat first, with the cost");
  require(hungry.find("Press Confirm to retry")<hungry.find("Eat at the Market"),"the retry clause still leads");
  const std::string trimmed=guidanceBudgetTrim(hungry,kCurrentStepBudget);
  require(has(trimmed,"Eat at the Market counter first:"),"the collapsed guide keeps the advice");
  s.meal.diners[1].fullness=60;
  require(has(line(BossId::GoldenChicken,1,true,3u),"Eat at the Market counter first: P1 is Starving"),"in a party the Starving player is named");
  s.meal.diners[1].fullness=5;
  require(has(line(BossId::GoldenChicken,1,true,3u),"2 players are Starving"),"two Starving players are counted");
  bool allKeep=true;
  for(int b=0;b<static_cast<int>(BossId::Count);b++) allKeep=allKeep && has(guidanceBudgetTrim(line(static_cast<BossId>(b),1,true,3u),kCurrentStepBudget),"Eat at the Market counter first:");
  require(allKeep,"every boss's collapsed party wipe line keeps the advice");
  s.meal.diners[0].fullness=40; s.meal.diners[1].fullness=40;
  require(!has(line(BossId::GoldenChicken,1,true,3u),"Starving"),"Peckish is the standard fight: no clause");
  s.meal.diners[0].fullness=10;
  s.regionalWipeRetryArmed=true;
  require(!has(s.regionalWipeRetryLine(1u),"Starving"),"the armed confirm prompt stays short");
  s.meal.diners[0].fullness=40;
  s.regionalWipeRetryArmed=false;
  // The advice only shows when eating can lift the player out of
  // Starving: a player without the tickets would just be refused.
  s.meal.diners[0].fullness=10; s.meal.diners[0].tickets=1; // Ajitama (+8) is not enough from 10; Shio Cup needs 2
  require(!has(line(BossId::GoldenChicken,1,true,1u),"Starving"),"a Starving player who cannot afford enough food gets no eat-first advice");
  s.meal.diners[0].tickets=2;
  require(has(line(BossId::GoldenChicken,1,true,1u),"Eat at the Market counter first:"),"two tickets buy a Shio Cup (+18): the advice returns");
  s.meal.diners[0].fullness=0; s.meal.diners[0].tickets=3;
  require(!has(line(BossId::GoldenChicken,1,true,1u),"Starving"),"from 0 fullness only a 4-ticket bowl lifts the tier, so 3 tickets get no advice");
  s.meal.diners[0].tickets=4;
  require(has(line(BossId::GoldenChicken,1,true,1u),"Eat at the Market counter first:"),"4 tickets buy a Shoyu Ramen (+35)");
  s.meal.diners[0].fullness=10; s.meal.diners[0].tickets=8; s.meal.diners[1].fullness=5; s.meal.diners[1].tickets=0;
  require(!has(line(BossId::GoldenChicken,1,true,3u),"Starving"),"in a party, one Starving player who cannot pay drops the shared advice");
  s.meal.diners[0].fullness=40; s.meal.diners[1].fullness=40; s.meal.diners[0].tickets=8; s.meal.diners[1].tickets=8;
 }
 std::cout<<"crew_help_tip: "<<checks<<" checks passed\n";
}
