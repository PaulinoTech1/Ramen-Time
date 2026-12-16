// Guidance depth pass 3: guide, ground arrow, scooter pointer, and
// map destination agreement across campaign phases, interiors, night,
// rain, low HP, and a full party. One derivation, no contradictory
// directions, no undiscovered leaks.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatRecord(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=r.encountered=r.defeated=r.restaurantLiberated=r.rewardClaimed=true;
 r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s,int count) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  defeatRecord(s,def.id); ++n;
 }
}
// Phase setups, by index: 0 None, 1 Recovery pre-tour, 2 Recovery
// post-tour, 3 NextSeal 0, 4 NextSeal 7, 5 NextSeal 13,
// 6 GoldenRematch, 7 Convergence, 8 DomainCharge, 9 SusanoGate,
// 10 Complete.
static void setupPhase(Session& s,int phase) {
 switch(phase) {
  case 0: break;
  case 1: s.progress.defeats=1; break;
  case 2: s.progress.defeats=1; s.missInterior.sequenceComplete=true; break;
  case 3: s.progress.openingVictory=true; break;
  case 4: s.progress.openingVictory=true; grantSeals(s,7); break;
  case 5: s.progress.openingVictory=true; grantSeals(s,13); break;
  case 6: s.progress.openingVictory=true; grantSeals(s,14); break;
  case 7: s.progress.openingVictory=true; grantSeals(s,14); defeatRecord(s,BossId::GoldenChicken); break;
  case 8: s.progress.openingVictory=true; grantSeals(s,14); defeatRecord(s,BossId::GoldenChicken);
          s.domain.domainUnlocked=true; break;
  case 9: s.progress.openingVictory=true; grantSeals(s,14); defeatRecord(s,BossId::GoldenChicken);
          s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true;
          s.domain.domainLastSpentDay=1; break;
  case 10: s.progress.openingVictory=true; grantSeals(s,14); defeatRecord(s,BossId::GoldenChicken);
           s.domain.domainUnlocked=true; s.domain.domainActivatedOnFinalGolden=true;
           s.domain.domainLastSpentDay=1; s.bossProgress.susanoDefeated=true; break;
 }
}
int main() {
 // Agreement sweep: 11 phases x 12 areas. The guide goal is never
 // empty, the map default destination is the objective area, and
 // when the guide routes by Collect retreat the scooter pointer
 // must not direct the rider at a gate instead.
 for(int phase=0;phase<11;phase++) {
  for(int a=0;a<12;a++) {
   HEAP_SESSION(s);
   exploreIn(s,static_cast<AreaId>(a));
   setupPhase(s,phase);
   s.world.scooters[0].owned=true; s.world.scooters[0].riding=true; // depth6: unowned ride is corrupt, no pointer
   const std::string goal=s.explorationGoal();
   require(!goal.empty(),"guide goal never empty");
   require(s.mapDestinationEffective()==s.objectiveArea(),"map destination agrees with objective area");
   const std::string scooter=s.scooterObjectiveLine(15);
   if(has(goal,"Press Square (Collect) to return to the Market")) {
    if(s.world.inTechnocopia()) {
     require(scooter.empty(),"scooters stay outside Technocopia: no indoor scooter pointer");
    } else {
     require(!has(scooter,"gate"),"scooter pointer does not contradict Collect guidance");
     require(has(scooter,"Collect"),"scooter pointer names the Collect return the guide names");
    }
   }
   // Arrow waypoint, when present outdoors, sits on a gate side or
   // an in-area spot: never NaN, never outside the area bounds.
   float x=0,z=0;
   if(s.wayfindingWaypoint(x,z)) {
    require(x==x && z==z,"waypoint finite");
    require(x>=-9.f && x<=9.f && z>=-9.5f && z<=9.5f,"waypoint inside area bounds");
   }
   // No undiscovered boss name leaks into the goal while the next
   // seal holder is undiscovered.
   if(phase==3) {
    const auto seal=s.objectiveState().seal;
    require(!has(goal,bossShortName(seal)),"undiscovered seal holder not named in goal");
   }
  }
 }
 // Night and rain do not change the direction: same goal, same
 // map destination, same scooter side at 03:00 in rain as at noon.
 for(int a=0;a<12;a++) {
  HEAP_SESSION(day); exploreIn(day,static_cast<AreaId>(a)); setupPhase(day,4);
  day.world.scooters[0].riding=true;
  HEAP_SESSION(night); exploreIn(night,static_cast<AreaId>(a)); setupPhase(night,4);
  night.world.scooters[0].riding=true;
  night.clock.minuteOfDay=180;
  night.weather.phase=WeatherPhase::Rain;
  require(night.explorationGoal()==day.explorationGoal(),"night rain goal agrees with day goal");
  require(night.mapDestinationEffective()==day.mapDestinationEffective(),"night rain destination agrees");
  require(night.scooterObjectiveLine(15)==day.scooterObjectiveLine(15),"night rain scooter pointer agrees");
 }
 // Full party: the guide head still leads with the objective and
 // names the stay-together rule exactly once.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,4095); setupPhase(s,4);
  const std::string guide=s.explorationGuideText(4095);
  // Text depth 2 splits the goal one sentence per line in the guide
  // head, so the verbatim goal string no longer appears; its first
  // sentence heads the guide instead.
  const std::string goal=s.explorationGoal();
  // 0d0fda56: a talk prompt leads the guide; the objective follows the talk lines.
  { const std::string first=goal.substr(0,goal.find(". ")+1); const auto at=guide.find(first);
    bool onlyTalkAbove=at!=std::string::npos; if(onlyTalkAbove) { std::size_t p=0; while(p<at) { const auto e=guide.find('\n',p); const std::string l=guide.substr(p,(e==std::string::npos?guide.size():e)-p); if(e==std::string::npos || e>=at) break; if(l.find("Confirm to talk")==std::string::npos) onlyTalkAbove=false; p=e+1; } }
    require(onlyTalkAbove,"full-party guide carries the objective right after any talk prompts"); }
  const std::string stay="Stay together";
  require(guide.find(stay)==guide.rfind(stay),"stay-together named once at 12 players");
 }
 // Low HP arrow intent: below half of build max health steers to
 // the nearest open shop, including the Market counter itself;
 // at or above half it routes the objective. A high-Vitality build
 // at 60/140 is below half and must steer to healing.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); setupPhase(s,3);
  float x=0,z=0; Session::WaypointIntent intent{};
  s.arena.players[0].health=10;
  require(s.wayfindingIntentWaypoint(1,x,z,intent),"low HP waypoint exists in Market");
  require(intent==Session::WaypointIntent::NearestShop,"low HP in Market steers to counter heal");
  require(x==0.f && z==-3.5f,"Market heal waypoint is the counter");
  s.arena.players[0].health=80;
  require(s.wayfindingIntentWaypoint(1,x,z,intent),"healthy waypoint exists");
  require(intent==Session::WaypointIntent::MainObjective,"healthy routes the objective");
  s.arena.build[0].maxHealth=140;
  s.arena.players[0].health=60;
  require(s.wayfindingIntentWaypoint(1,x,z,intent),"high-vitality waypoint exists");
  require(intent==Session::WaypointIntent::NearestShop,"60 of 140 is below half and steers to healing");
  s.arena.players[0].health=70;
  require(s.wayfindingIntentWaypoint(1,x,z,intent),"half-health waypoint exists");
  require(intent==Session::WaypointIntent::MainObjective,"exactly half routes the objective");
 }
 // Low HP in a district with an open shop steers to that shop;
 // with the shop shut it routes the objective, never a shut shop.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); setupPhase(s,3);
  float x=0,z=0; Session::WaypointIntent intent{};
  s.arena.players[0].health=10;
  require(s.wayfindingIntentWaypoint(1,x,z,intent),"low HP waypoint exists in Canal");
  require(intent==Session::WaypointIntent::MainObjective,"shut Canal shop is not the heal target");
  defeatRecord(s,BossId::KettleWarden);
  require(s.wayfindingIntentWaypoint(1,x,z,intent),"low HP waypoint exists with shop open");
  require(intent==Session::WaypointIntent::NearestShop,"open Canal shop is the heal target");
 }
 std::cout<<"guidance_depth3: "<<checks<<" checks passed\n";
 return 0;
}
