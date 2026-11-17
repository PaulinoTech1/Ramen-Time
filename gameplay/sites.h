#pragma once
// Included from inside namespace ramen, after the site coordinates.
// One readable door for every place a player can walk to and press X.
struct Site {
 AreaId area;
 float x,z;
 float doorR,doorG,doorB;
 const char* line;
};
inline constexpr Site kSites[]={
 {AreaId::Canal,kPressureHouseX,kPressureHouseZ, .72f,.28f,.16f, "Pressure house. Press X to face the Kettle Warden."},
 {AreaId::Canal,kBrothLabX,kBrothLabZ, .85f,.7f,.3f, "Broth lab. Press X to face the Tonkotsu Titan."},
 {AreaId::Canal,kBlackstoneCanalX,kBlackstoneCanalZ, .2f,.45f,.7f, "Buried canal. Press X to read the trace."},
 {AreaId::PortlandStreet,kLedgerOfficeX,kLedgerOfficeZ, .75f,.55f,.2f, "Ledger office. Press X to face the Census Hen."},
 {AreaId::PortlandStreet,kUnionStationX,kUnionStationZ, .45f,.48f,.52f, "Union Station. Press X to read the station."},
 {AreaId::PortlandStreet,kRailPlatformX,kRailPlatformZ, .7f,.32f,.2f, "Rail platform. Press X to face the Rail Conductor."},
 {AreaId::PortlandStreet,kLanternHouseX,kLanternHouseZ, .9f,.75f,.3f, "Lantern house. Press X to face the Lantern Fowl."},
 {AreaId::PortlandStreet,kTechnocopiaEntranceX,kTechnocopiaEntranceZ, .35f,.55f,.75f, "Technocopia. Press X to enter."},
 {AreaId::WorcesterCommon,kGlassGardenX,kGlassGardenZ, .55f,.8f,.85f, "Glass garden. Press X to face Glassbeak."},
 {AreaId::WorcesterCommon,kTruffleHouseX,kTruffleHouseZ, .45f,.28f,.2f, "Truffle house. Press X to face the Truffle Tyrant."},
 {AreaId::WorcesterCommon,kConvergenceX,kConvergenceZ, .9f,.85f,.4f, "Convergence circle. Press X when the seals are gathered."},
 {AreaId::WorcesterCommon,kWorcesterCommonX,kWorcesterCommonZ, .6f,.58f,.52f, "City Hall steps. Press X to read the Common."},
 {AreaId::WorcesterCommon,kMechanicsHallX,kMechanicsHallZ, .55f,.35f,.22f, "Mechanics Hall. Press X to read the hall."},
 {AreaId::WorcesterCommon,kBancroftTowerX,kBancroftTowerZ, .5f,.5f,.48f, "Bancroft Tower. Press X to read the memorial."},
 {AreaId::WorcesterCommon,kGeometryHallX,kGeometryHallZ, .7f,.45f,.55f, "Geometry hall. Press X to face the Chalk Comb."},
 {AreaId::WorcesterCommon,kElmParkX,kElmParkZ, .75f,.85f,.9f, "Elm Park snowfield. Press X to face the Blizzard Broody."},
 {AreaId::WorcesterCommon,kBellTowerX,kBellTowerZ, .8f,.75f,.4f, "Bell tower. Press X to face the Bellringer."},
 {AreaId::Market,kGoldenRematchX,kGoldenRematchZ, .9f,.7f,.2f, "Golden Chicken. Press X to challenge the rematch."},
 {AreaId::Market,kGreenHillParkX,kGreenHillParkZ, .3f,.6f,.28f, "Green Hill Park. Press X to read the park."},
 {AreaId::Market,kTradingFloorX,kTradingFloorZ, .75f,.55f,.2f, "Trading floor. Press X to face the Broth Broker."},
 {AreaId::KelleySquare,kPorkHouseX,kPorkHouseZ, .72f,.28f,.16f, "Pork house. Press X to face the Chashu Emperor."},
 {AreaId::KelleySquare,kLibraryStacksX,kLibraryStacksZ, .45f,.4f,.55f, "Library stacks. Press X to face the Archivist Chick."},
 {AreaId::SouthbridgeStreet,kMissRamenX,kMissRamenZ, .72f,.22f,.16f, "Miss Ramen. Press X to step up to the counter."},
 {AreaId::SouthbridgeStreet,kHurricaneBettysX,kHurricaneBettysZ, .18f,.42f,.3f, "Hurricane Betty's. Press X for the one bowl."},
 {AreaId::SouthbridgeStreet,kTotalityWallX,kTotalityWallZ, .15f,.16f,.22f, "Totality wall. Press X to read the wall."},
 {AreaId::SouthbridgeStreet,kChimneyworksX,kChimneyworksZ, .4f,.28f,.22f, "Chimneyworks. Press X to face the Chimney Rooster."},
 {AreaId::NorwichStreet,kMachineShopX,kMachineShopZ, .55f,.5f,.4f, "Machine shop. Press X to face the Lattice Bantam."},
 {AreaId::NorwichStreet,kAntiquarianX,kAntiquarianZ, .5f,.4f,.3f, "Antiquarian Society. Press X to read the shelves."},
 {AreaId::QuinsigamondLake,kLakeShallowsX,kLakeShallowsZ, .25f,.5f,.7f, "Lake shallows. Press X to face the Brine Matriarch."},
 {AreaId::QuinsigamondLake,kOrchardX,kOrchardZ, .55f,.7f,.3f, "Orchard. Press X to face the Orchard Hen."},
 {AreaId::TechnocopiaLobby,kTechnocopiaLobbyElevatorX,kTechnocopiaLobbyElevatorZ, .7f,.72f,.75f, "Elevator. Press X to change floors."},
 {AreaId::TechnocopiaLobby,kTechnocopiaLobbyExitX,kTechnocopiaLobbyExitZ, .4f,.42f,.45f, "Exit. Press X to return to Portland Street."},
 {AreaId::TechnocopiaResearch,kTechnocopiaFloor6ElevatorX,kTechnocopiaFloor6ElevatorZ, .5f,.62f,.7f, "Elevator. Press X to return to the lobby."}
};
inline const char* siteLineAt(AreaId area,float x,float z) {
 // Nearest site within radius 2, not the first table match: where two
 // trigger discs overlap, the first match can name a door other than
 // the one the X routing in Session checks first. Ties keep table
 // order (strict < keeps the earliest nearest site).
 const char* best=nullptr; float bestD2=4.f;
 for(const auto& site:kSites) if(site.area==area) {
  const float dx=x-site.x,dz=z-site.z;
  const float d2=dx*dx+dz*dz;
  if(d2<=4.f && (best==nullptr || d2<bestD2)) { best=site.line; bestD2=d2; }
 }
 return best;
}
inline bool siteReachable(float x,float z) {
 const float cx=std::clamp(x,-7.f,7.f), cz=std::clamp(z,-3.8f,3.8f);
 const float dx=x-cx,dz=z-cz;
 return dx*dx+dz*dz<=4.f;
}
