// Guard-guidance wording, A4 part 2 (B10, Boss ruling 2026-11-21,
// option (c)): the objective direction names BOTH routes into a
// district when the first hop is guarded and a second route exists,
// and says the guard is the only way in when no route avoids the
// hop at all (Truffle Tyrant for Norwich). D2 stays held per hop:
// each route names only the first living guard of its own first
// guarded hop; the two guards across the two routes are the ruling's
// own content (direct Chashu Emperor, long way Rail Conductor), not
// a second guard on one gate. C2 holds throughout: an undiscovered
// guard stays generic on either route. Words only: no guard
// mechanics, no gate behavior, no save-format change. Join note:
// the long-way guard sentence runs into the pocket warning with no
// period ("...in Portland Street A boss waits just inside"),
// matching the existing pinned join ("Take the east gate A boss
// waits just inside.", tests/r3_handoff_tests.cpp:283); the clause
// carries no trailing period because the caller appends ".".
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static int countOf(const std::string& text,const char* needle) {
 int n=0; std::size_t at=0;
 while(true) { const auto found=text.find(needle,at); if(found==std::string::npos) break; ++n; at=found+1; }
 return n;
}
// The B10 board: standing in Kelley Square at 0 seals, with the
// ground the route needs already visited, exactly as the real game
// has it (Kelley is reachable at 0 seals only via Southbridge, so a
// player standing there has visited Market, Portland, Southbridge).
static void b10Board(Session& s) {
 s.world.area=AreaId::KelleySquare;
 s.world.visited=(1u<<static_cast<unsigned>(AreaId::Market))
  |(1u<<static_cast<unsigned>(AreaId::KelleySquare))
  |(1u<<static_cast<unsigned>(AreaId::PortlandStreet))
  |(1u<<static_cast<unsigned>(AreaId::SouthbridgeStreet));
 s.progress.openingVictory=true; // NextSeal phase, Kettle Warden next
}
int main() {
 // --- objectiveRoute avoidHop: edge exclusion only, never the area ---
 {
  BossProgress p;
  const auto direct=objectiveRoute(AreaId::KelleySquare,AreaId::Canal,p);
  require(direct.path.size()==2 && direct.path[0]==AreaId::KelleySquare && direct.path[1]==AreaId::Canal,"avoidHop: no exclusion, the direct hop stands");
  const auto alt=objectiveRoute(AreaId::KelleySquare,AreaId::Canal,p,(1u<<static_cast<unsigned>(AreaId::Count))-1u,AreaId::Canal);
  require(alt.path.size()==5 && alt.path[0]==AreaId::KelleySquare && alt.path[1]==AreaId::WorcesterCommon && alt.path[2]==AreaId::PortlandStreet && alt.path[3]==AreaId::Market && alt.path[4]==AreaId::Canal,"avoidHop: over the full graph the long way runs via the Common (BFS area order)");
  require(alt.usesGuardedHop && alt.firstOriginGuard==BossId::Count,"avoidHop: the long way's first hop is open; its guards sit further along");
  // The clause itself routes over known ground only, so with the
  // Common unvisited the named long way runs via Southbridge.
  const unsigned known=(1u<<static_cast<unsigned>(AreaId::Market))|(1u<<static_cast<unsigned>(AreaId::KelleySquare))|(1u<<static_cast<unsigned>(AreaId::PortlandStreet))|(1u<<static_cast<unsigned>(AreaId::SouthbridgeStreet))|(1u<<static_cast<unsigned>(AreaId::Canal));
  const auto altKnown=objectiveRoute(AreaId::KelleySquare,AreaId::Canal,p,known,AreaId::Canal);
  require(altKnown.path.size()==5 && altKnown.path[0]==AreaId::KelleySquare && altKnown.path[1]==AreaId::SouthbridgeStreet && altKnown.path[2]==AreaId::PortlandStreet && altKnown.path[3]==AreaId::Market && altKnown.path[4]==AreaId::Canal,"avoidHop: over known ground the long way runs via Southbridge");
  const auto none=objectiveRoute(AreaId::WorcesterCommon,AreaId::NorwichStreet,p,(1u<<static_cast<unsigned>(AreaId::Count))-1u,AreaId::NorwichStreet);
  require(none.path.empty(),"avoidHop: Norwich has no route that avoids the Common west hop");
 }
 // --- B10: both routes, exact wording, C2 over both guards ---
 {
  HEAP_SESSION(s); b10Board(s);
  const std::string longWay=" Or take the long way: Kelley Square -> Southbridge Street -> Portland Street -> Worcester Public Ramen Market -> Canal Ramen District.";
  const std::string warn=" A boss waits just inside. Press Square to return to the Market if you need to leave";
  require(s.firstGateDirection(AreaId::Canal)=="A boss guards the west gate here in Kelley Square. Defeat it first, then take the west gate"+longWay+" A boss guards the east gate in Portland Street"+warn,"B10: undiscovered guards stay generic on both routes");
  require(!has(s.firstGateDirection(AreaId::Canal),"Chashu") && !has(s.firstGateDirection(AreaId::Canal),"Rail Conductor"),"B10: no undiscovered guard is named anywhere");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].discovered=true;
  require(s.firstGateDirection(AreaId::Canal)=="Defeat the Chashu Emperor, guarding the west gate here in Kelley Square, then take the west gate"+longWay+" A boss guards the east gate in Portland Street"+warn,"B10: discovering the direct guard names it and leaves the long-way guard generic");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered=true;
  require(s.firstGateDirection(AreaId::Canal)=="Defeat the Chashu Emperor, guarding the west gate here in Kelley Square, then take the west gate"+longWay+" The Rail Conductor guards the east gate in Portland Street"+warn,"B10: discovering both guards names both, one per route");
  require(countOf(s.firstGateDirection(AreaId::Canal),"Chashu Emperor")==1 && countOf(s.firstGateDirection(AreaId::Canal),"Rail Conductor")==1,"B10: each guard is named exactly once (D2 held per hop)");
  // Through the full objective line: seals, both routes, one period.
  const auto goal=s.explorationGoal();
  require(has(goal,"Seals 0/14"),"B10: the objective line still carries the seal count");
  require(has(goal,"Defeat the Chashu Emperor, guarding the west gate here in Kelley Square, then take the west gate Or take the long way: Kelley Square -> Southbridge Street -> Portland Street -> Worcester Public Ramen Market -> Canal Ramen District. The Rail Conductor guards the east gate in Portland Street"),"B10: the objective line names both routes");
  require(!has(goal,".."),"B10: the objective line carries no doubled period");
  // Defeating the direct guard restores the plain direction with no
  // long-way clause: the long way is only named while a guard blocks
  // the direct hop.
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)].defeated=true;
  require(s.firstGateDirection(AreaId::Canal)=="Take the west gate"+warn,"B10: beating the direct guard restores the plain direction");
  require(!has(s.explorationGoal(),"long way"),"B10: the objective line drops the long way once the direct hop opens");
 }
 // --- B10 silence: a second route through unvisited ground is
 // neither named nor denied ---
 {
  HEAP_SESSION(s);
  s.world.area=AreaId::KelleySquare; // visited stays {Market} only
  s.progress.openingVictory=true;
  require(s.firstGateDirection(AreaId::Canal)=="A boss guards the west gate here in Kelley Square. Defeat it first, then take the west gate A boss waits just inside. Press Square to return to the Market if you need to leave","B10 silence: the long way runs through unvisited ground, so no clause and no only-way claim");
  require(!has(s.firstGateDirection(AreaId::Canal),"long way") && !has(s.firstGateDirection(AreaId::Canal),"no other way"),"B10 silence: neither the route nor the denial appears");
 }
 // --- Truffle-required: the only way into Norwich, through the
 // objective line (13/14 seals, Lattice Bantam next) ---
 {
  HEAP_SESSION(s);
  s.world.enter(1); s.world.area=AreaId::WorcesterCommon; s.world.refresh(1);
  s.progress.openingVictory=true;
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional" && def.id!=BossId::LatticeBantam) { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)]; r.defeated=true; r.encountered=true; r.bestPhase=1; }
  require(has(s.explorationGoal(),"Seals 13/14"),"Truffle: thirteen seals");
  require(has(s.explorationGoal(),"A boss guards the west gate here in Worcester Common. Defeat it first, then take the west gate There is no other way in."),"Truffle: the undiscovered guard is the only way in");
  require(!has(s.explorationGoal(),"Truffle"),"Truffle: the undiscovered Tyrant is never named");
  require(!has(s.explorationGoal(),".."),"Truffle: the objective line carries no doubled period");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].discovered=true;
  require(has(s.explorationGoal(),"Defeat the Truffle Tyrant, guarding the west gate here in Worcester Common, then take the west gate There is no other way in."),"Truffle: discovery names the Tyrant and keeps the only-way sentence");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].defeated=true;
  require(has(s.explorationGoal(),"Take the west gate."),"Truffle: defeating the guard restores the plain direction");
  require(!has(s.explorationGoal(),"no other way"),"Truffle: the only-way sentence leaves with the guard");
 }
 std::cout<<"guard_guidance_both_routes checks="<<checks<<" PASS\n";
 return 0;
}
