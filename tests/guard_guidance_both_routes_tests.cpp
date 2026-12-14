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
// mechanics, no gate behavior, no save-format change. Join note
// (2026-12-09): each piece is its own sentence. The arrival warning
// follows the direct-route instruction it is about, then the long
// way: "...then take the east gate. A boss waits just inside. ...
// Or take the long way: ...". The clause carries no trailing period
// because the caller appends ".".
// The ruling's boards (Kelley to the Canal, Truffle for Norwich) were
// re-pinned for the open-world gates: see the note above b10Board.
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
// Open-world re-pin (4607abd added the Elm Park, Foster Street,
// Grafton Street and Shrewsbury Street gates). The ruling's original
// boards no longer reach the wording: Kelley Square to the Canal now
// has an unguarded detour (north through the Common, Elm Park and
// Norwich Street), which the guard-aware route takes, and Norwich
// has three neighbours, so the Truffle Tyrant is no longer the only
// way in. The B10 board moves to the Canal heading for Kelley Square,
// which keeps the ruling's shape: the direct east hop is held by the
// Kettle Warden, and the long way, north over Foster Street through
// Norwich Street and the Common, meets the Chalk Comb on the Common's
// south gate. The player has walked that ground, as the clause names
// known ground only.
static unsigned bit(AreaId a) { return 1u<<static_cast<unsigned>(a); }
static void b10Board(Session& s) {
 s.world.area=AreaId::Canal;
 // RT-13 grid: the long way runs west and round by the lake and
 // Shrewsbury Street, so the board knows those districts too.
 s.world.visited=bit(AreaId::Market)|bit(AreaId::Canal)|bit(AreaId::NorwichStreet)|bit(AreaId::WorcesterCommon)|bit(AreaId::QuinsigamondLake)|bit(AreaId::ShrewsburyStreet)|bit(AreaId::KelleySquare);
 s.progress.openingVictory=true; // NextSeal phase, Kettle Warden next
}
int main() {
 // --- objectiveRoute avoidHop: edge exclusion only, never the area ---
 {
  BossProgress p;
  const auto direct=objectiveRoute(AreaId::Canal,AreaId::KelleySquare,p);
  require(direct.path.size()==2 && direct.path[0]==AreaId::Canal && direct.path[1]==AreaId::KelleySquare && direct.usesGuardedHop && direct.firstOriginGuard==BossId::KettleWarden,"avoidHop: no exclusion, the direct guarded hop stands when every route is guarded");
  const auto alt=objectiveRoute(AreaId::Canal,AreaId::KelleySquare,p,(1u<<static_cast<unsigned>(AreaId::Count))-1u,AreaId::KelleySquare);
  // RT-13 grid: the Canal has no south gate, so the long way leaves by
  // the west gate (the Tonkotsu Titan) and runs Market - Lake -
  // Shrewsbury - Kelley; its guard now sits on the first hop.
  require(alt.path.size()==5 && alt.path[0]==AreaId::Canal && alt.path[1]==AreaId::Market && alt.path[2]==AreaId::QuinsigamondLake && alt.path[3]==AreaId::ShrewsburyStreet && alt.path[4]==AreaId::KelleySquare,"avoidHop: over the full graph the long way runs west and round by the lake and Shrewsbury Street");
  require(alt.usesGuardedHop && alt.firstOriginGuard==BossId::TonkotsuTitan,"avoidHop: the long way's first hop is the Titan's west gate");
  // The clause routes over known ground only: with Norwich Street
  // unvisited there is no long way to name.
  const unsigned known=bit(AreaId::Market)|bit(AreaId::Canal)|bit(AreaId::WorcesterCommon)|bit(AreaId::KelleySquare);
  require(objectiveRoute(AreaId::Canal,AreaId::KelleySquare,p,known,AreaId::KelleySquare).path.empty(),"avoidHop: over known ground without Norwich Street there is no long way");
  // An unguarded detour wins outright: Kelley to the Canal no longer
  // uses the Chashu Emperor's west gate at all.
  const auto detour=objectiveRoute(AreaId::KelleySquare,AreaId::Canal,p);
  require(detour.path.size()==5 && detour.path[1]==AreaId::ShrewsburyStreet && detour.path[2]==AreaId::QuinsigamondLake && detour.path[3]==AreaId::Market && !detour.usesGuardedHop,"avoidHop: an unguarded detour beats the guarded direct hop");
 }
 // --- B10: both routes, exact wording, C2 over both guards ---
 {
  HEAP_SESSION(s); b10Board(s);
  // Pigs depth 2: the arrival guard here is the Chashu Emperor (pig).
  const std::string warn=". A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave";
  const std::string longWay=". Or take the long way: Canal Ramen District -> Worcester Public Ramen Market -> Quinsigamond Lake -> Shrewsbury Street -> Kelley Square.";
  const std::string pig="; the house challenge is optional, no seal hangs on it";
  require(s.firstGateDirection(AreaId::KelleySquare)=="A boss guards the east gate here in Canal Ramen District. Defeat it first, then take the east gate"+warn+longWay+" A boss guards the west gate in Canal Ramen District"+pig,"B10: undiscovered guards stay generic on both routes");
  require(!has(s.firstGateDirection(AreaId::KelleySquare),"Kettle") && !has(s.firstGateDirection(AreaId::KelleySquare),"Titan"),"B10: no undiscovered guard is named anywhere");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  require(s.firstGateDirection(AreaId::KelleySquare)=="Defeat the Kettle Warden, guarding the east gate here in Canal Ramen District, then take the east gate"+warn+longWay+" A boss guards the west gate in Canal Ramen District"+pig,"B10: discovering the direct guard names it and leaves the long-way guard generic");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].discovered=true;
  require(s.firstGateDirection(AreaId::KelleySquare)=="Defeat the Kettle Warden, guarding the east gate here in Canal Ramen District, then take the east gate"+warn+longWay+" The "+bossShortName(BossId::TonkotsuTitan)+" guards the west gate in Canal Ramen District"+pig,"B10: discovering both guards names both, one per route");
  require(countOf(s.firstGateDirection(AreaId::KelleySquare),"Kettle Warden")==1 && countOf(s.firstGateDirection(AreaId::KelleySquare),bossShortName(BossId::TonkotsuTitan).c_str())==1,"B10: each guard is named exactly once (D2 held per hop)");
  require(!has(s.explorationGoal(),".."),"B10: the objective line carries no doubled period");
  // Defeating the direct guard restores the plain direction with no
  // long-way clause: the long way is only named while a guard blocks
  // the direct hop.
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  require(s.firstGateDirection(AreaId::KelleySquare)=="Take the east gate"+warn,"B10: beating the direct guard restores the plain direction");
  require(!has(s.explorationGoal(),"long way"),"B10: the objective line drops the long way once the direct hop opens");
 }
 // --- B10 silence: a second route through unvisited ground is
 // neither named nor denied ---
 {
  HEAP_SESSION(s);
  s.world.area=AreaId::Canal; // visited stays {Market} only
  s.progress.openingVictory=true;
  require(s.firstGateDirection(AreaId::KelleySquare)=="A boss guards the east gate here in Canal Ramen District. Defeat it first, then take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave","B10 silence: the long way runs through unvisited ground, so no clause and no only-way claim");
  require(!has(s.firstGateDirection(AreaId::KelleySquare),"long way") && !has(s.firstGateDirection(AreaId::KelleySquare),"no other way"),"B10 silence: neither the route nor the denial appears");
 }
 // --- Only-way claims: B10 says "There is no other way in" only when
 // no route avoids the hop. With the open-world gates every street
 // district has a second way in, so no direction from any street area
 // to any other may claim it, at 0 seals, over known or unknown ground.
 {
  int pairs=0;
  for(unsigned vis:{0xFFFu,1u})
   for(int a=0;a<static_cast<int>(AreaId::Count);a++)
    for(int b=0;b<static_cast<int>(AreaId::Count);b++) {
     const auto from=static_cast<AreaId>(a),to=static_cast<AreaId>(b);
     if(a==b || from==AreaId::TechnocopiaLobby || from==AreaId::TechnocopiaResearch || to==AreaId::TechnocopiaLobby || to==AreaId::TechnocopiaResearch) continue;
     HEAP_SESSION(s); s.world.area=from; s.world.visited=vis|bit(from); s.progress.openingVictory=true;
     require(!has(s.firstGateDirection(to),"no other way"),"only-way: no street district claims a single way in");
     ++pairs;
    }
  require(pairs==180,"only-way: the sweep covers every ordered pair of the ten street areas, twice");
 }
 // --- Truffle: Norwich Street is reached around the living guard ---
 {
  HEAP_SESSION(s);
  s.world.enter(1); s.world.area=AreaId::WorcesterCommon; s.world.refresh(1);
  s.progress.openingVictory=true;
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional" && def.id!=BossId::LatticeBantam) { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)]; r.defeated=true; r.encountered=true; r.bestPhase=1; }
  require(has(s.explorationGoal(),"Seals 13/14"),"Truffle: thirteen seals");
  // RT-13 grid: the Common's south gate is Foster Street to Norwich
  // Street, its Chalk Comb is beaten, and the Truffle guards no gate.
  require(has(s.explorationGoal(),"Take the south gate via Foster Street."),"Truffle: the objective takes the open south hop to Norwich Street");
  require(!has(s.explorationGoal(),"Truffle") && !has(s.explorationGoal(),"no other way"),"Truffle: the undiscovered Tyrant is never named, and no only-way claim is made");
  require(!has(s.explorationGoal(),".."),"Truffle: the objective line carries no doubled period");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].defeated=true;
  require(has(s.explorationGoal(),"Take the south gate via Foster Street."),"Truffle: defeating the Tyrant (no gate on the grid) changes nothing");
 }
 std::cout<<"guard_guidance_both_routes checks="<<checks<<" PASS\n";
 return 0;
}
