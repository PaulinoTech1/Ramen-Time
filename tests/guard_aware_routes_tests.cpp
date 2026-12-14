// Guard-aware directions and map routes (area-access audit D1). The
// objective line and the map route used to direct the player into shut
// gates with no warning: firstGateDirection called mapRoute with no
// guard input, and mapRoute takes only a visited mask. The fix names
// the requirement instead of rerouting around it (the guard is the
// content on the way, and some destinations have no other route):
// firstGateDirection consults livingGateGuard for the first hop, and
// mapText annotates every guarded hop on the plotted route. C2 spoiler
// gating is load-bearing throughout: a discovered guard is named, an
// undiscovered one stays the generic form mirroring the gate prompt,
// and no surface ever reveals a second guard (D2 stays held). The gate
// prompt itself gains the location sentence "It waits here in this
// district." These tests pin the exact wording, the C2 table over all
// nine guard entries, the no-guard regression, the double-guard
// sequence, every objective phase that funnels through the direction,
// and the map annotation lines including their length cap.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static int countOf(const std::string& text,const char* needle) {
 int n=0; std::size_t at=0;
 while(true) { const auto found=text.find(needle,at); if(found==std::string::npos) break; ++n; at=found+1; }
 return n;
}
static void defeatAllRegionals(BossProgress& p) {
 for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") { auto& r=p.bosses[static_cast<std::size_t>(def.id)]; r.defeated=true; r.encountered=true; r.bestPhase=1; }
}
int main() {
 // --- Helpers: short names, side words, hop sides ---
 {
  require(areaShortName(AreaId::Market)=="Worcester Public Ramen Market","short name: Market");
  require(areaShortName(AreaId::Canal)=="Canal Ramen District","short name: Canal");
  require(areaShortName(AreaId::KelleySquare)=="Kelley Square","short name: Kelley Square");
  require(areaShortName(AreaId::WorcesterCommon)=="Worcester Common","short name: Common");
  require(areaShortName(AreaId::PortlandStreet)=="Portland Street","short name: Portland Street");
  require(areaShortName(AreaId::TechnocopiaLobby)=="Technocopia Lobby","short name: lobby");
  require(areaShortName(AreaId::TechnocopiaResearch)=="Technocopia Ramen Research","short name: research floor");
  require(areaShortName(AreaId::SouthbridgeStreet)=="Southbridge Street","short name: Southbridge Street");
  require(areaShortName(AreaId::NorwichStreet)=="Norwich Street","short name: Norwich Street");
  require(areaShortName(AreaId::QuinsigamondLake)=="Quinsigamond Lake","short name: lake");
  require(areaShortName(AreaId::Count).empty(),"short name: Count is empty");
  require(std::string(gateSideWord(-1))=="west" && std::string(gateSideWord(1))=="east" && std::string(gateSideWord(-2))=="south" && std::string(gateSideWord(2))=="north","side words: all four gates");
  require(std::string(gateSideWord(0)).empty() && std::string(gateSideWord(99)).empty(),"side words: no gate is empty");
  // Every street link in kAreas reports its own side, both ways.
  for(int a=0;a<10;a++) {
   const auto area=static_cast<AreaId>(a);
   const auto& def=kAreas[static_cast<std::size_t>(area)];
   if(def.west!=AreaId::Count) require(mapHopSide(area,def.west)==-1,"hop side: west link");
   if(def.east!=AreaId::Count) require(mapHopSide(area,def.east)==1,"hop side: east link");
   if(def.south!=AreaId::Count) require(mapHopSide(area,def.south)==-2,"hop side: south link");
   if(def.north!=AreaId::Count) require(mapHopSide(area,def.north)==2,"hop side: north link");
  }
  require(mapHopSide(AreaId::PortlandStreet,AreaId::TechnocopiaLobby)==0,"hop side: the Technocopia entrance is not a street gate");
  require(mapHopSide(AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch)==0,"hop side: the elevator is not a street gate");
  require(mapHopSide(AreaId::Market,AreaId::Market)==0,"hop side: same area is no hop");
  require(mapHopSide(AreaId::Count,AreaId::Market)==0 && mapHopSide(AreaId::Market,AreaId::Count)==0,"hop side: Count is no hop");
  require(mapHopSide(AreaId::Market,AreaId::NorwichStreet)==0,"hop side: non-adjacent areas are no hop");
 }
 // --- The C2 table over all nine guard entries: generic, named, plain ---
 // Each row drives firstGateDirection at the guard's own gate. The
 // Lantern Fowl row pre-defeats the Census Hen: the table returns the
 // first living guard, so the Fowl is only exposed once the Hen falls.
 // Wayfinding re-pin: two rows bypass their guard entirely (the
 // Portland west rows take the unguarded south loop, so the generic /
 // named forms never appear there), and a direction that lands in a
 // sealed pocket carries the pocket warning on every form (the Kelley
 // west row lands in Canal). The warn() suffix below is that warning
 // under the row's live progress; rows whose destination is never a
 // pocket read it empty, so their strings are unchanged.
 {
  for(const auto& g:kGateGuards) {
   const auto& def=kAreas[static_cast<std::size_t>(g.area)];
   const AreaId dest=g.side==-1?def.west:g.side==1?def.east:g.side==-2?def.south:def.north;
   const std::string sideWord=gateSideWord(g.side);
   const std::string via=g.side==-2?(def.southStreet?def.southStreet:""):g.side==2?(def.northStreet?def.northStreet:""):"";
   const std::string take="take the "+sideWord+" gate"+(via.empty()?"":" via "+via);
   const std::string plain="Take the "+sideWord+" gate"+(via.empty()?"":" via "+via);
   // Pigs depth 2: a pig guard direction carries the optional clause.
   const std::string pigClause=bossIsOptionalPig(g.boss)?"; the house challenge is optional, no seal hangs on it":"";
   const std::string generic="A boss guards the "+sideWord+" gate here in "+areaShortName(g.area)+". Defeat it first, then "+take+pigClause;
   const std::string named="Defeat the "+bossShortName(g.boss)+", guarding the "+sideWord+" gate here in "+areaShortName(g.area)+", then "+take+pigClause;
   // Open-world gates (4607abd) gave five guard rows an unguarded
   // detour, and the guard-aware route takes it (wayfinding re-pin):
   // the Portland west rows and the Rail Conductor row take the south
   // loop; the Chashu row goes north through the Common, around to the
   // Canal by Elm Park and Norwich Street; the Truffle row reaches
   // Norwich through Elm Park. B10's "There is no other way in" no
   // longer applies to any row: Norwich has three neighbours now.
   std::string southLoop;
   if(g.area==AreaId::PortlandStreet) southLoop="Take the south gate via Green Street and Franklin Street";
   else if(g.boss==BossId::ChashuEmperor) southLoop="Take the south gate via Grafton Street"; // RT-13 grid: Kelley's only other exit; Shrewsbury, the lake and the Market reach the Canal from the west
   // RT-13 grid: the Truffle Tyrant guards no gate, so it has no row.
   const bool bypass=!southLoop.empty();
   HEAP_SESSION(s);
   s.world.area=g.area;
   if(g.boss==BossId::LanternFowl) { auto& census=s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)]; census.defeated=true; census.encountered=true; census.bestPhase=1; }
   auto warn=[&]{ const auto r=objectiveRoute(g.area,dest,s.bossProgress); return (r.path.size()==2 && r.firstArrivalGuard!=BossId::Count)?std::string(". A boss waits just inside")+(bossIsOptionalPig(r.firstArrivalGuard)?"; the house challenge is optional, no seal hangs on it":"")+". Press Square to return to the Market if you need to leave":""; };
   if(bypass) {
    require(s.firstGateDirection(dest)==southLoop,"undiscovered guard: a row with an unguarded detour takes it");
    require(!has(s.firstGateDirection(dest),bossShortName(g.boss).c_str()),"undiscovered guard: the bypass direction carries no boss name");
    s.bossProgress.bosses[static_cast<std::size_t>(g.boss)].discovered=true;
    require(s.firstGateDirection(dest)==southLoop,"discovered guard: discovery does not change the bypass");
    s.bossProgress.bosses[static_cast<std::size_t>(g.boss)].defeated=true;
    // The Census row still faces the living Lantern Fowl, so the west
    // hop stays shut and the loop stands; the Lantern row has both
    // west guards down, so the plain west gate returns (plus the
    // pocket warning: the Common is still sealed on its other exits).
    if(g.boss==BossId::CensusHen) require(s.firstGateDirection(dest)==southLoop,"Census beaten, Lantern undiscovered: the bypass stands (D2 held: the second guard is never named)");
    else require(s.firstGateDirection(dest)==plain+warn(),"defeated guard: the plain direction returns with the pocket warning");
    continue;
   }
   require(s.firstGateDirection(dest)==generic+warn(),"undiscovered guard: the generic direction names no boss");
   require(!has(s.firstGateDirection(dest),bossShortName(g.boss).c_str()),"undiscovered guard: the direction carries no boss name");
   s.bossProgress.bosses[static_cast<std::size_t>(g.boss)].discovered=true;
   require(s.firstGateDirection(dest)==named+warn(),"discovered guard: the direction names the guard and the gate");
   s.bossProgress.bosses[static_cast<std::size_t>(g.boss)].defeated=true;
   // The Census row still faces the living Lantern Fowl, so it stays
   // generic (undiscovered second guard); every other row goes plain.
   if(g.boss==BossId::CensusHen) require(s.firstGateDirection(dest)==generic+warn(),"Census beaten, Lantern undiscovered: the direction stays generic (D2 held)");
   else require(s.firstGateDirection(dest)==plain+warn(),"defeated guard: the plain direction returns");
  }
 }
 // --- The audit case, through the full objective line ---
 {
  HEAP_SESSION(s);
  s.world.enter(1); s.world.area=AreaId::WorcesterCommon; s.world.refresh(1);
  s.progress.openingVictory=true;
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional" && def.id!=BossId::LatticeBantam) { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(def.id)]; r.defeated=true; r.encountered=true; r.bestPhase=1; }
  const auto goal=s.explorationGoal();
  require(has(goal,"Seals 13/14"),"audit case: thirteen seals");
  // Open-world gates (4607abd): Elm Park opens a second way into
  // Norwich, so the objective detours north around the living guard.
  // RT-13 grid: Norwich Street is the Common's south neighbour (Foster
  // Street) and the Chalk Comb there is beaten, so the hop is direct.
  require(has(goal,"Take the south gate via Foster Street."),"audit case: the objective takes the direct south hop to Norwich Street");
  require(!has(goal,"Truffle"),"audit case: the undiscovered Truffle Tyrant is never named");
  require(!has(goal,"Take the west gate"),"audit case: the plain direction is gone while the gate is shut");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].discovered=true;
  require(has(s.explorationGoal(),"Take the south gate via Foster Street."),"audit case: discovering the Truffle Tyrant (no gate) changes nothing");
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].defeated=true;
  require(has(s.explorationGoal(),"Take the south gate via Foster Street."),"audit case: defeating the Truffle Tyrant changes nothing");
 }
 // --- Reroute (wayfinding re-pin): the direction now takes the
 // unguarded south loop instead of naming the double guard on the
 // west gate. This overturns the D1 name-don't-reroute pin below it
 // (the guard is no longer "the content on the way" for this hop);
 // the reroute is Grok 53347e11 as applied. D1 OVERTURNED (Boss,
 // 2026-11-19 ~07:50 EST, option (a)): the reroute stands. mapRoute
 // itself stays the direct BFS path through a guarded gate.
 {
  HEAP_SESSION(s);
  s.world.area=AreaId::PortlandStreet;
  const auto dir=s.firstGateDirection(AreaId::WorcesterCommon);
  require(has(dir,"south gate") && !has(dir,"west gate"),"double guard alive: the direction takes the south loop, not the guarded west gate");
  const auto route=mapRoute(AreaId::PortlandStreet,AreaId::WorcesterCommon);
  require(route.path.size()==2 && route.path[1]==AreaId::WorcesterCommon,"mapRoute stays the direct BFS path through a guarded gate");
 }
 // --- No-guard regression: every unguarded first hop reads unchanged ---
 {
  HEAP_SESSION(s);
  s.world.area=AreaId::Market;
  require(s.firstGateDirection(AreaId::Canal)=="Take the east gate. A boss waits just inside; the house challenge is optional, no seal hangs on it. Press Square to return to the Market if you need to leave","unguarded: Market east warns of the optional arrival pig inside Canal (pigs depth 2)");
  require(s.firstGateDirection(AreaId::PortlandStreet)=="Take the west gate. A boss waits just inside. Press Square to return to the Market if you need to leave","unguarded: Market west warns of the arrival boss inside Portland");
  s.world.area=AreaId::PortlandStreet;
  require(s.firstGateDirection(AreaId::SouthbridgeStreet)=="Take the south gate via Green Street and Franklin Street","unguarded: Portland south stays plain with its street");
  s.world.area=AreaId::NorwichStreet;
  require(s.firstGateDirection(AreaId::WorcesterCommon)=="Take the north gate via Foster Street. A boss waits just inside. Press Square to return to the Market if you need to leave","unguarded: Norwich north warns of the arrival boss inside the Common");
  s.world.area=AreaId::SouthbridgeStreet;
  require(s.firstGateDirection(AreaId::PortlandStreet)=="Take the north gate via Green Street and Franklin Street","unguarded: Southbridge north stays plain");
  require(s.firstGateDirection(AreaId::SouthbridgeStreet).empty(),"same area: no direction");
  require(s.firstGateDirection(AreaId::Count).empty(),"Count: no direction");
  s.world.area=AreaId::TechnocopiaLobby;
  require(s.firstGateDirection(AreaId::PortlandStreet).empty(),"interior: no gate direction (unchanged)");
 }
 // --- Hop-specific, not area-wide: a living guard off the route is silent ---
 {
  HEAP_SESSION(s);
  s.world.area=AreaId::KelleySquare;
  // The Chashu Emperor guards the west gate; the route north is open.
  // The Common is no longer a sealed pocket (its north gate to Elm Park
  // is unguarded), so the north hop carries no warning either.
  // RT-13 grid: Kelley's open exit is south, Grafton Street to Shrewsbury Street.
  require(s.firstGateDirection(AreaId::ShrewsburyStreet)=="Take the south gate via Grafton Street","a guard on another gate does not touch the direction");
 }
 // --- Every objective phase that funnels through the direction ---
 // Endgame phases require all fourteen seals, so no regional guard
 // can be alive in them: the guarded-hop pins below use pig guards
 // (seal-less, legally alive), and the plain pins document that an
 // off-route guard never touches the direction.
 {
  // GoldenRematch from the Canal: the west gate is held by the
  // Tonkotsu Titan (undiscovered), so the guard-aware route walks
  // east around it instead of naming the requirement. Wayfinding
  // re-pin: this overturns the D1 name-don't-reroute pin.
  HEAP_SESSION(r);
  r.world.enter(1); r.world.area=AreaId::Canal; r.world.refresh(1);
  r.progress.openingVictory=true; defeatAllRegionals(r.bossProgress);
  require(has(r.explorationGoal(),"All fourteen seals are collected. Return to the Worcester Public Market, step inside the Kuru Kuru Ramen Counter, and order The Four-Ajitama Bowl again for the final Golden Chicken rematch. Take the east gate."),"GoldenRematch: the pig-guarded first hop is bypassed east, not named");
  // Convergence from the Canal: the first hop runs east (Kettle
  // beaten), so the living Titan on the west gate stays silent.
  { auto& gld=r.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; gld.defeated=true; gld.encountered=true; gld.bestPhase=3; }
  // Merge re-pin (justification: the F7 Convergence line now carries the
  // purpose and seven-bowl structure, so the old two-sentence form is
  // gone; the east hop stays the plain direction, which is what this pin
  // documents, and the off-route Titan stays silent).
  require(has(r.explorationGoal(),"Begin the Ramen Convergence at Worcester Common to wake the Domain. Seven bowls, one press each, at the convergence circle on the east side. Take the east gate."),"Convergence: the open east hop stays plain with an off-route guard alive");
  // DomainCharge from the Canal: the Titan, discovered, is bypassed
  // east like the rematch hop above (wayfinding re-pin).
  r.domain.domainUnlocked=true;
  r.domain.domainChargeAvailable=true; // the F1 available variant needs the charge (unlockDomain grants it; the default false would read the spent line, which carries no direction)
  r.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].discovered=true;
  // Merge re-pin (justification: the F1 DomainCharge line now names the
  // rematch-again, the spend input, and the gate condition; the east
  // detour is unchanged, which is what this pin documents).
  require(has(r.explorationGoal(),"The Domain is awake. Return to the Worcester Public Market, order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter, and press Confirm during the fight to spend the Domain charge. Winning with the charge spent opens the secret gate. Take the east gate."),"DomainCharge: the discovered Titan is bypassed east");
  // SusanoGate from Kelley: the north hop is open and the Common is no
  // longer sealed: Glassbeak and the Chalk Comb are beaten, so one open
  // exit remains even with the Truffle Tyrant alive; no warning appears.
  // The plain direction stands.
  r.domain.domainActivatedOnFinalGolden=true; r.domain.domainLastSpentDay=1; r.domain.domainChargeAvailable=false; // the charge was spent on the final Golden day, so the constructed state stays valid
  r.world.area=AreaId::KelleySquare; r.world.refresh(1);
  // RT-13 grid: Kelley has no north gate; with the Chashu Emperor alive
  // on the west gate the route leaves by Grafton Street.
  require(has(r.explorationGoal(),"Take the south gate via Grafton Street."),"SusanoGate: the open south hop stays plain around the living pig");
  // Recovery (the Miss Ramen errand) never meets a guard: plain as before.
  HEAP_SESSION(e);
  e.world.enter(1); e.progress.defeats=1;
  require(has(e.explorationGoal(),"Take the west gate."),"Recovery: the errand direction stays plain");
 }
 // --- Map annotations: the route line plus one line per guarded hop ---
 {
  // Open-world gates (4607abd): Market to Norwich now runs over Foster
  // Street with no guarded hop, so the two-annotation pin moves to the
  // Common-to-Market route, where every path crosses a guard: Glassbeak
  // on the Common east gate, the Rail Conductor on the Portland east
  // gate. (The Portland west double guard is never on a plotted route
  // any more; D2 stays pinned in the C2 table above.)
  DistrictWorld w; w.enter(1); w.area=AreaId::WorcesterCommon; w.visited=0xFFFu;
  BossProgress bp;
  const std::string text=mapText(w,bp,AreaId::Market,nullptr);
  require(has(text,"Route to Worcester Public Ramen Market: Worcester Common -> Portland Street -> Worcester Public Ramen Market"),"map: the route line plots the path in short names");
  require(countOf(text,"Guarded gate:")==2,"map: both guarded hops on the Common-Market route are annotated");
  require(has(text,"Guarded gate: defeat the boss guarding the east gate in Worcester Common first."),"map: the Common hop is generic while undiscovered");
  require(has(text,"Guarded gate: defeat the boss guarding the east gate in Portland Street first."),"map: the Portland hop is generic while undiscovered");
  require(!has(text,"Glassbeak") && !has(text,"Rail Conductor"),"map: no undiscovered guard is named anywhere");
  // Discovery names each guard independently.
  bp.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered=true;
  const std::string half=mapText(w,bp,AreaId::Market,nullptr);
  require(has(half,"Guarded gate: defeat the Rail Conductor first; it guards the east gate in Portland Street."),"map: the discovered Rail Conductor is named");
  require(has(half,"Guarded gate: defeat the boss guarding the east gate in Worcester Common first.") && !has(half,"Glassbeak"),"map: the undiscovered Glassbeak stays generic beside it");
  bp.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered=true;
  const std::string named=mapText(w,bp,AreaId::Market,nullptr);
  require(has(named,"Guarded gate: defeat the Glassbeak first; it guards the east gate in Worcester Common."),"map: the discovered Glassbeak is named");
  // Defeat clears the annotations; unguarded routes never had them.
  for(auto& b:bp.bosses) b.defeated=true;
  require(!has(mapText(w,bp,AreaId::Market,nullptr),"Guarded gate:"),"map: defeated guards leave no annotation");
  DistrictWorld mk; mk.enter(1); mk.area=AreaId::Market; mk.visited=0xFFFu;
  BossProgress none;
  require(!has(mapText(mk,none,AreaId::NorwichStreet,nullptr),"Guarded gate:"),"map: the Foster Street route to Norwich has no annotation");
  BossProgress fresh;
  require(!has(mapText(mk,fresh,AreaId::QuinsigamondLake,nullptr),"Guarded gate:"),"map: the unguarded lake route from the Market has no annotation");
  // A single guarded hop annotates once, on its own short line.
  DistrictWorld c; c.enter(1); c.area=AreaId::Canal; c.visited=0x3FFu;
  BossProgress kp; kp.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  const std::string canal=mapText(c,kp,AreaId::KelleySquare,nullptr);
  require(countOf(canal,"Guarded gate:")==1 && has(canal,"Guarded gate: defeat the Kettle Warden first; it guards the east gate in Canal Ramen District."),"map: a single guarded hop annotates once");
  // Unvisited destinations keep the no-route line plus the F8 first hop, with no annotation.
  DistrictWorld u; u.enter(1); u.area=AreaId::Market; u.visited=1u;
  const std::string unvisited=mapText(u,fresh,AreaId::NorwichStreet,nullptr);
  // Merge re-pin (justification: the F8 unvisited line now reads "No
  // route yet" plus the plain first hop from the full graph; no guarded
  // annotation appears, which is what this pin documents).
  require(has(unvisited,"No route yet: that district is unvisited. From here, take the west gate.") && !has(unvisited,"Guarded gate:"),"map: an unvisited destination keeps the no-route line plus the first hop (west, toward Portland Street; RT-13 grid)");
  // Annotation lines stay short: the route line already runs long, so
  // the annotations ride their own lines inside the map line cap.
  std::size_t at=0;
  while(true) {
   const auto found=named.find("Guarded gate:",at); if(found==std::string::npos) break;
   const auto end=named.find('\n',found);
   require(end-found<120,"map: every annotation line stays under 120 chars");
   at=found+1;
  }
 }
 // --- The gate prompt names the guard, the gate, and the destination (Confirm to cross) ---
 // B11: an unvisited destination renders "???" in every form, mirroring
 // the map; a visited destination is still named in every form.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::Canal;
  w.walkers[0]={6.5f,0.f};
  w.gateGuardName[1]="Kettle Warden";
  require(w.gatePrompt(0)=="The Kettle Warden guards the east gate to ???. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.","gate prompt: a named guard still hides an unvisited destination");
  w.gateGuardName[1]="boss guarding this gate";
  require(w.gatePrompt(0)=="A boss guards the east gate to ???. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.","gate prompt: the generic guard still hides an unvisited destination");
  w.gateGuardName[1]=nullptr;
  require(w.gatePrompt(0)=="East gate: ???. Press Confirm to go.","gate prompt: the unguarded prompt hides an unvisited destination");
  w.visited|=(1u<<static_cast<unsigned>(AreaId::KelleySquare));
  w.gateGuardName[1]="Kettle Warden";
  require(w.gatePrompt(0)=="The Kettle Warden guards the east gate to Kelley Square. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.","gate prompt: the named guard names a visited destination");
  w.gateGuardName[1]="boss guarding this gate";
  require(w.gatePrompt(0)=="A boss guards the east gate to Kelley Square. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.","gate prompt: the generic guard names a visited destination");
  w.gateGuardName[1]=nullptr;
  require(w.gatePrompt(0)=="East gate: Kelley Square. Press Confirm to go.","gate prompt: the unguarded prompt names a visited destination");
  // Through the real Session derivation: the guide head carries it.
  HEAP_SESSION(s);
  exploreIn(s,AreaId::PortlandStreet,1);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::CensusHen)].discovered=true;
  s.world.walkers[0]={-6.5f,0.f};
  s.step(idle(),1);
  require(has(s.explorationGuideText(1),"AT GATE - The Census Hen guards the west gate to ???."),"guide: the at-gate prompt names the guard and the gate, and hides the unvisited destination");
  HEAP_SESSION(m);
  exploreIn(m,AreaId::Market,1);
  m.world.walkers[0]={6.5f,0.f};
  m.step(idle(),1);
  require(has(m.explorationGuideText(1),"East gate: ???. Press Confirm to go.") && !has(m.explorationGuideText(1),"It waits here"),"guide: no location sentence at an unguarded gate, and the unvisited destination stays ???");
 }
 std::cout<<"guard_aware_routes checks="<<checks<<" PASS\n";
 return 0;
}
