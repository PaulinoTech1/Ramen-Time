#include "gameplay/world.h"
#include <cstring>
#include <iostream>
using namespace ramen;
static int checks{};
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<why<<"\n";std::exit(1);}}
int main() {
 bool seen[10]{};
 for(const auto& site:kSites) {
  require(siteReachable(site.x,site.z),"every door can be walked up to");
  require(site.line && site.line[0],"every door tells the player what Press X does");
  seen[static_cast<int>(site.area)]=true;
 }
 for(int i=0;i<10;i++) require(seen[i],"every area has a door");
 // The Technocopia door is the authored entrance (2,-9.98); the standable
 // stoop at z=-9.28 sits inside its trigger, clear of Union Station and
 // every gate. The branch door literal (0,-2) conflicts with the
 // entrance trigger and is not used.
 DistrictWorld street; street.area=AreaId::PortlandStreet; street.exploring=true;
 street.walkers[0]={kTechnocopiaEntranceX,-9.28f};
 require(street.nearTechnocopiaEntrance(0) && !street.nearUnionStation(0) && !street.nearGate(0),"the Technocopia door is its own spot on Portland Street");
 require(street.enterTechnocopiaLobby(1),"the lobby can be entered from that door");
 require(street.area==AreaId::TechnocopiaLobby && street.nearTechnocopiaElevator(0)==false,"arrival in the lobby is the exit side, not the elevator");
 street.walkers[0]={5.f,0.f};
 require(street.nearTechnocopiaElevator(0) && street.takeElevator(1) && street.area==AreaId::TechnocopiaResearch,"the elevator reaches the research floor");
 require(street.takeElevator(1) && street.area==AreaId::TechnocopiaLobby,"the elevator returns to the lobby");
 street.walkers[0]={-5.f,0.f};
 require(street.nearTechnocopiaExit(0) && street.exitTechnocopia(1) && street.area==AreaId::PortlandStreet,"the lobby exit returns to Portland Street");
 // siteLine: the query over the same table. A door names its boss only
 // once that boss is discovered (H-F7); open ground and out-of-range
 // slots answer null, and the stoop answers the Technocopia line, not a
 // neighboring door's. The default mask 0 fails closed.
 DistrictWorld canal; canal.area=AreaId::Canal; canal.exploring=true;
 canal.walkers[0]={kPressureHouseX,kPressureHouseZ};
 require(canal.siteLine(0)==nullptr,"an undiscovered boss door returns no line at all");
 const char* pressure=canal.siteLine(0,1u<<static_cast<unsigned>(BossId::KettleWarden));
 require(pressure && std::strstr(pressure,"Kettle Warden")!=nullptr,"the pressure house line names the Kettle Warden once discovered");
 canal.walkers[0]={0.f,0.f};
 require(canal.siteLine(0)==nullptr,"open ground has no site line");
 require(canal.siteLine(12)==nullptr,"an out-of-range slot has no site line");
 DistrictWorld portland; portland.area=AreaId::PortlandStreet; portland.exploring=true;
 portland.walkers[0]={kTechnocopiaEntranceX,-9.28f};
 const char* stoop=portland.siteLine(0);
 require(stoop && std::strstr(stoop,"Technocopia")!=nullptr,"the Technocopia stoop returns the Technocopia line");
 // G1: the three Technocopia interior doors sit on their named
 // constants (world.h: lobby elevator 5,0; lobby exit -5,0; floor 6
 // elevator 5,0), not on raw literals.
 bool lobbyElevator=false,lobbyExit=false,floor6Elevator=false;
 for(const auto& site:kSites) {
  if(site.area==AreaId::TechnocopiaLobby && std::strstr(site.line,"Elevator")!=nullptr) { require(site.x==kTechnocopiaLobbyElevatorX && site.z==kTechnocopiaLobbyElevatorZ,"the lobby elevator door sits on its named constant"); lobbyElevator=true; }
  if(site.area==AreaId::TechnocopiaLobby && std::strstr(site.line,"Exit")!=nullptr) { require(site.x==kTechnocopiaLobbyExitX && site.z==kTechnocopiaLobbyExitZ,"the lobby exit door sits on its named constant"); lobbyExit=true; }
  if(site.area==AreaId::TechnocopiaResearch) { require(site.x==kTechnocopiaFloor6ElevatorX && site.z==kTechnocopiaFloor6ElevatorZ,"the floor 6 elevator door sits on its named constant"); floor6Elevator=true; }
 }
 require(lobbyElevator && lobbyExit && floor6Elevator,"all three Technocopia interior doors were found in the table");
 // G3 overlap lenses: where two trigger discs (radius 2) overlap, the
 // line names the NEAREST site, matching the X routing priority in
 // Session, not the first table entry. Each exact midpoint is
 // equidistant, so each probe sits just inside the lens toward the
 // routing-first site while both near* predicates still hold.
 // Union Station (5,-2) vs Technocopia (2,-6.8): pair distance 5.66, so
 // the discs no longer overlap (the walking-space layout pushed the
 // Technocopia entrance north). The Portland touch point is now the
 // Ledger Office (-5,2) vs Lantern House (-5,-2): the discs touch at
 // (-5,0), an exact tie, so table order wins (Ledger Office first).
 portland.walkers[0]={-5.f,0.f};
 require(portland.nearLedgerOffice(0) && portland.nearLanternHouse(0),"the Portland touch point sits in both trigger discs");
 const char* portlandTie=portland.siteLine(0,(1u<<static_cast<unsigned>(BossId::CensusHen))|(1u<<static_cast<unsigned>(BossId::LanternFowl)));
 require(portlandTie && std::strstr(portlandTie,"Census Hen")!=nullptr,"an exact tie keeps table order, the Ledger Office first");
 DistrictWorld common; common.area=AreaId::WorcesterCommon; common.exploring=true;
 // Truffle house (-5,2) vs Bell tower (-4,6.8): pair distance 4.90, so
 // the discs no longer overlap (the walking-space layout pushed the bell
 // tower north). Each disc routes to its own boss.
 common.walkers[0]={-4.f,9.28f}; // inside the bell tower disc only, from the south walk edge
 require(common.nearBellTower(0) && !common.nearTruffleHouse(0),"the bell tower disc is separate from the truffle house disc");
 const char* bellLine=common.siteLine(0,1u<<static_cast<unsigned>(BossId::Bellringer));
 require(bellLine && std::strstr(bellLine,"Bell tower")!=nullptr,"the bell tower disc names the Bell tower");
 common.walkers[0]={-5.f,2.f}; // the truffle house alone
 require(common.nearTruffleHouse(0) && !common.nearBellTower(0),"the truffle house disc is separate from the bell tower disc");
 const char* truffleLine=common.siteLine(0,1u<<static_cast<unsigned>(BossId::TruffleTyrant));
 require(truffleLine && std::strstr(truffleLine,"Truffle house")!=nullptr,"the truffle house disc names the Truffle house");
 // Mechanics Hall (2,-2) vs Elm Park (0,-3.5): pair distance 2.5,
 // midpoint (1,-2.75) equidistant at 1.25. Routing checks Elm first.
 // Probe (0.6,-3.05): 0.75 from Elm Park, 1.75 from Mechanics Hall.
 common.walkers[0]={0.6f,-3.05f};
 require(common.nearElmPark(0) && common.nearMechanicsHall(0),"the Elm probe sits in both trigger discs");
 const char* elmLens=common.siteLine(0,1u<<static_cast<unsigned>(BossId::BlizzardBroody));
 require(elmLens && std::strstr(elmLens,"Elm Park")!=nullptr,"the Elm overlap lens names the nearest site, Elm Park");
 std::cout<<"sites checks="<<checks<<" PASS\n";
}
