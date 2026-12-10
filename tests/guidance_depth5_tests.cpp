// Guidance depth pass 5: corrupt guidance state fails closed, and
// suite mode carries no campaign head lines. A corrupt manual map
// destination indexed the area table out of bounds in the map text
// (ASan-confirmed on base) instead of falling back to the objective
// default; a corrupt current area fabricated a gate direction, a
// waypoint at the origin, and crashed the guide. Suite mode named
// its own step in the goal (depth 4) while the guide head still
// carried the campaign heal line, victory handoff, story line, and
// unspent-points line underneath it.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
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
int main() {
 // Corrupt manual destination: falls back to the objective
 // default, map text and spoken map agree, nothing crashes.
 for(const int bad:{99,-1,12}) {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market); s.progress.openingVictory=true;
  s.map.destination=static_cast<AreaId>(bad);
  require(s.mapDestinationEffective()==AreaId::Canal,"corrupt destination falls back to objective default");
  const std::string map=mapText(s.world,s.bossProgress,s.mapDestinationEffective());
  require(has(map,"district is unvisited"),"map text states the fallback destination");
  require(has(voiceMapText(s),"district is unvisited"),"spoken map agrees on the fallback destination");
  // A corrupt destination passed straight to the map text is
  // treated as no destination, never indexed.
  const std::string direct=mapText(s.world,s.bossProgress,static_cast<AreaId>(bad));
  require(!has(direct,"Route to"),"corrupt direct destination plots no route");
 }
 // Corrupt current area: no fabricated direction, waypoint, gate
 // side, scooter pointer, or gate prompt; surfaces stay silent
 // about where to walk instead of inventing a gate.
 for(const int bad:{99,-1}) {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market); s.progress.openingVictory=true;
  s.world.area=static_cast<AreaId>(bad);
  s.world.scooters[0].riding=true;
  const std::string goal=s.explorationGoal();
  require(!goal.empty(),"corrupt area still names the objective");
  require(!has(goal,"Take the"),"corrupt area fabricates no gate direction");
  require(s.objectiveGateSide()==0,"corrupt area has no objective gate side");
  float x=9.f,z=9.f;
  require(!s.wayfindingWaypoint(x,z),"corrupt area has no waypoint");
  require(s.scooterObjectiveLine(15).empty(),"corrupt area has no scooter pointer");
  require(s.gatePromptLines(15).empty(),"corrupt area has no gate prompt");
  require(objectiveRoute(s.world.area,AreaId::Canal,s.bossProgress).path.empty(),"corrupt origin routes nowhere");
  require(mapRoute(s.world.area,AreaId::Canal).path.empty(),"corrupt origin has no map route");
  require(areaShortName(s.world.area).empty(),"corrupt area has no short name");
  require(!voiceMapText(s).empty(),"spoken map survives a corrupt area");
 }
 // Suite mode: the guide head is the suite step only. No campaign
 // heal line, victory handoff, story line, or unspent-points line
 // underneath it, even with a hurt, point-carrying party.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet); s.progress.openingVictory=true;
  s.suite.active=true;
  s.arena.players[0].health=10;
  s.levels[0].level=10;
  const std::string guide=s.explorationGuideText(15);
  require(has(guide,"Pick a boss"),"suite guide names the suite step");
  require(!has(guide,"low on health"),"no campaign heal line in suite mode");
  require(!has(guide,"visit the ramen counter"),"no victory handoff in suite mode");
  require(!has(guide,"unspent attribute"),"no unspent-points line in suite mode");
  require(!has(guide,"Canal District"),"no campaign destination in suite guide");
  // The same state outside suite mode keeps every campaign line:
  // the suppression is suite-scoped, not a removal.
  s.suite.active=false;
  const std::string campaign=s.explorationGuideText(15);
  require(has(campaign,"low on health"),"campaign heal line outside suite mode");
  require(has(campaign,"visit the ramen counter"),"victory handoff outside suite mode");
  require(has(campaign,"unspent attribute"),"unspent-points line outside suite mode");
 }
 // Agreement sweep: every area, objective destination elsewhere,
 // the map default, spoken map, and goal never contradict on
 // silence: goal always non-empty, spoken map always speaks.
 for(int a=0;a<12;a++) {
  HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a)); s.progress.openingVictory=true;
  s.world.visited|=(1u<<static_cast<unsigned>(a));
  require(!s.explorationGoal().empty(),"goal never empty in any area");
  require(has(voiceMapText(s),"Current area:"),"spoken map names the current area");
  require(s.mapDestinationEffective()!=AreaId::Count,"map default always resolves");
 }
 std::cout<<"guidance_depth5: "<<checks<<" checks passed\n";
 return 0;
}
