#pragma once
// Included from inside namespace ramen, after the site coordinates.
// One readable door for every place a player can walk to and press
// Confirm. Boss door lines lead with the venue registry name
// (living_worcester.h, test-pinned) and keep the environmental
// place label in parentheses, so this table cannot become a
// second naming home.
struct Site {
 AreaId area;
 float x,z;
 float doorR,doorG,doorB;
 const char* line;
 // H-F7: the boss whose door this is (Count for a venue or landmark
 // with no boss). siteLineAt gates boss doors on discovery, so a
 // future call site cannot expose all 17 names at once.
 BossId boss{BossId::Count};
};
inline constexpr Site kSites[]={
 {AreaId::Canal,kPressureHouseX,kPressureHouseZ, .72f,.28f,.16f, "The Harding Kettle (pressure house). Press Confirm to step inside and face the Kettle Warden.", BossId::KettleWarden},
 {AreaId::Canal,kBrothLabX,kBrothLabZ, .85f,.7f,.3f, "Vessel Nine (broth lab). Press Confirm to step inside and face the Tonkotsu Titan.", BossId::TonkotsuTitan},
 {AreaId::Canal,kBlackstoneCanalX,kBlackstoneCanalZ, .2f,.45f,.7f, "Buried canal. Press X to read the trace."},
 {AreaId::PortlandStreet,kLedgerOfficeX,kLedgerOfficeZ, .75f,.55f,.2f, "Ledger & Ladle (ledger office). Press Confirm to step inside and face the Census Hen.", BossId::CensusHen},
 {AreaId::PortlandStreet,kUnionStationX,kUnionStationZ, .45f,.48f,.52f, "Union Station. Press X to read the station."},
 {AreaId::PortlandStreet,kRailPlatformX,kRailPlatformZ, .7f,.32f,.2f, "Track Two (rail platform). Press Confirm to step inside and face the Rail Conductor.", BossId::RailConductor},
 {AreaId::PortlandStreet,kLanternHouseX,kLanternHouseZ, .9f,.75f,.3f, "The Lantern House. Press Confirm to step inside and face the Lantern Fowl.", BossId::LanternFowl},
 {AreaId::PortlandStreet,kTechnocopiaEntranceX,kTechnocopiaEntranceZ, .35f,.55f,.75f, "Technocopia. Press X to enter."},
 {AreaId::WorcesterCommon,kGlassGardenX,kGlassGardenZ, .55f,.8f,.85f, "The Conservatory (glass garden). Press Confirm to step inside and face Glassbeak.", BossId::Glassbeak},
 {AreaId::WorcesterCommon,kTruffleHouseX,kTruffleHouseZ, .45f,.28f,.2f, "The Gilded Ladle (Truffle house). Press Confirm to step inside and face the Truffle Tyrant.", BossId::TruffleTyrant},
 {AreaId::WorcesterCommon,kConvergenceX,kConvergenceZ, .9f,.85f,.4f, "Convergence circle. Press X when the seals are gathered."},
 {AreaId::WorcesterCommon,kWorcesterCommonX,kWorcesterCommonZ, .6f,.58f,.52f, "City Hall steps. Press X to read the Common."},
 {AreaId::WorcesterCommon,kMechanicsHallX,kMechanicsHallZ, .55f,.35f,.22f, "Mechanics Hall. Press X to read the hall."},
 {AreaId::WorcesterCommon,kBancroftTowerX,kBancroftTowerZ, .5f,.5f,.48f, "Bancroft Tower. Press X to read the memorial."},
 {AreaId::WorcesterCommon,kGeometryHallX,kGeometryHallZ, .7f,.45f,.55f, "The Proof Kitchen (geometry hall). Press Confirm to step inside and face the Chalk Comb.", BossId::ChalkComb},
 {AreaId::ElmPark,kElmParkX,kElmParkZ, .75f,.85f,.9f, "The Footbridge (Elm Park snowfield). Press Confirm to step inside and face the Blizzard Broody.", BossId::BlizzardBroody},
 {AreaId::WorcesterCommon,kBellTowerX,kBellTowerZ, .8f,.75f,.4f, "The Bell Chamber (Bell tower). Press Confirm to step inside and face the Bellringer.", BossId::Bellringer},
 {AreaId::Market,kGoldenRematchX,kGoldenRematchZ, .9f,.7f,.2f, "Golden Chicken. Press X to challenge the rematch.", BossId::GoldenChicken},
 {AreaId::Market,kMarketFrontDoorX,kMarketFrontDoorZ, .86f,.64f,.32f, "Green Street doors. Press X to step outside to the Market front."},
 {AreaId::Market,kGreenHillParkX,kGreenHillParkZ, .3f,.6f,.28f, "Green Hill Park. Press X to read the park."},
 {AreaId::ShrewsburyStreet,kTradingFloorX,kTradingFloorZ, .75f,.55f,.2f, "Shrewsbury Exchange Noodle Bar (trading floor). Press Confirm to step inside and face the Broth Broker.", BossId::BrothBroker},
 {AreaId::KelleySquare,kPorkHouseX,kPorkHouseZ, .72f,.28f,.16f, "The Peanut (pork house). Press Confirm to step inside and face the Chashu Emperor.", BossId::ChashuEmperor},
 {AreaId::KelleySquare,kLibraryStacksX,kLibraryStacksZ, .45f,.4f,.55f, "The Reading Room (library stacks). Press Confirm to step inside and face the Archivist Chick.", BossId::ArchivistChick},
 {AreaId::SouthbridgeStreet,kMissRamenX,kMissRamenZ, .72f,.22f,.16f, "Miss Ramen. Press X to step up to the counter."},
 {AreaId::SouthbridgeStreet,kHurricaneBettysX,kHurricaneBettysZ, .18f,.42f,.3f, "Hurricane Betty's. Press X for the one bowl."},
 {AreaId::SouthbridgeStreet,kTotalityWallX,kTotalityWallZ, .15f,.16f,.22f, "Totality wall. Press X to read the wall."},
 {AreaId::SouthbridgeStreet,kChimneyworksX,kChimneyworksZ, .4f,.28f,.22f, "Vernon Hill Wok-Hei (chimneyworks). Press Confirm to step inside and face the Chimney Rooster.", BossId::ChimneyRooster},
 {AreaId::NorwichStreet,kMachineShopX,kMachineShopZ, .55f,.5f,.4f, "Dead City Midnight Broth Stand (machine shop). Press Confirm to step inside and face the Lattice Bantam.", BossId::LatticeBantam},
 {AreaId::NorwichStreet,kAntiquarianX,kAntiquarianZ, .5f,.4f,.3f, "Antiquarian Society. Press X to read the shelves."},
 {AreaId::QuinsigamondLake,kLakeShallowsX,kLakeShallowsZ, .25f,.5f,.7f, "Regatta Point Brine Shack (lake shallows). Press Confirm to step inside and face the Brine Matriarch.", BossId::BrineMatriarch},
 {AreaId::QuinsigamondLake,kOrchardX,kOrchardZ, .55f,.7f,.3f, "The Orchard Shed. Press Confirm to step inside and face the Orchard Hen.", BossId::OrchardHen},
 {AreaId::TechnocopiaLobby,kTechnocopiaLobbyElevatorX,kTechnocopiaLobbyElevatorZ, .7f,.72f,.75f, "Elevator. Press X to change floors."},
 {AreaId::TechnocopiaLobby,kTechnocopiaLobbyExitX,kTechnocopiaLobbyExitZ, .4f,.42f,.45f, "Exit. Press X to return to Portland Street."},
 {AreaId::TechnocopiaResearch,kTechnocopiaFloor6ElevatorX,kTechnocopiaFloor6ElevatorZ, .5f,.62f,.7f, "Elevator. Press X to return to the lobby."}
};
// H-F7: the door line for the nearest site, gated like bossPromptLines
// (session.h): a boss door names its boss only once that boss is
// discovered (bossDiscovered bitmask, BossRecord.discovered, default 0
// fails closed); an undiscovered boss door returns no line at all,
// mirroring worldText's "undiscovered spots show no line at all". The
// Golden rematch door returns its line only while the rematch is
// available. Venue and landmark doors (boss == Count) name no boss and
// pass through ungated. No production caller exists yet (tests only);
// the gate is here so a future wiring cannot leak all 17 names at once.
inline const char* siteLineAt(AreaId area,float x,float z,unsigned bossDiscovered=0,bool goldenRematchAvailable=false) {
 // Nearest site within radius 2, not the first table match: where two
 // trigger discs overlap, the first match can name a door other than
 // the one the X routing in Session checks first. Ties keep table
 // order (strict < keeps the earliest nearest site).
 const Site* best=nullptr; float bestD2=4.f;
 for(const auto& site:kSites) if(site.area==area) {
  const float dx=x-site.x,dz=z-site.z;
  const float d2=dx*dx+dz*dz;
  if(d2<=4.f && (best==nullptr || d2<bestD2)) { best=&site; bestD2=d2; }
 }
 if(best==nullptr || best->boss==BossId::Count) return best==nullptr?nullptr:best->line;
 if(best->boss==BossId::GoldenChicken) return goldenRematchAvailable?best->line:nullptr;
 return (bossDiscovered&(1u<<static_cast<unsigned>(best->boss)))!=0?best->line:nullptr;
}
inline bool siteReachable(float x,float z) {
 const float cx=std::clamp(x,-7.f,7.f), cz=std::clamp(z,-9.28f,9.28f);
 const float dx=x-cx,dz=z-cz;
 return dx*dx+dz*dz<=4.f;
}
