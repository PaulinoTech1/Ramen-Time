// Living Worcester venue identity registry (Phase B slice, Phase C
// citywide; Boss doc sections 4, 5, 13). One static table is the
// single home for every restaurant venue's identity: stable id,
// player-facing name (approved naming register, 2026-12-14),
// separate descriptor, district, functional entrance trigger, the
// environmental where-phrase the map prints, the boss and district
// shop records it binds, and its entrance architecture family.
// Chef, menu, and bowl stay single-homed in boss_shops.h /
// ramen_shops.h and are reached through the boss / districtShop
// indices here, never copied. Existing ids and indices are reused:
// nothing here is saved, no serialized index moves, and no
// subsystem is introduced. Sign, prompt, map, journal, and
// guidance surfaces that name a venue read or are test-pinned
// against this table, so the surfaces cannot drift apart (the
// Priya/Hannah/Dev liberation renames and the Union Express name
// collision are closed by construction: one venue, one name, in
// every state). Undiscovered boss venues stay generic on the map
// (C2): a boss venue's name is printed only once discovered or
// defeated, except the always-known home counter.
#pragma once
#include <array>
#include "world.h"
namespace ramen {
// Entrance architecture family: the silhouette vocabulary the
// Phase D entrance frames draw from, so an industrial mill, a
// botanical conservatory, and a park kiosk do not read as the
// same shop with different colours (Boss doc section 7.2).
enum class VenueEntranceKind : int {
 MarketCounter=0, Industrial, CountingHouse, Botanical, Rail,
 Lakeside, Academic, ParkKiosk, OrchardShed, SmokedCounter,
 BellArch, ReadingRoom, ExchangeHall, LanternHouse, ChashuKitchen,
 Laboratory, FormalRoom, DinerCar, Storefront, TastingHall, Hidden
};
struct VenueIdentity {
 const char* id;         // stable internal id, never serialized
 const char* name;       // player-facing proper name, every state
 const char* descriptor; // functional description, separate field
 AreaId area;            // district the entrance stands in (Count: hidden)
 float entranceX,entranceZ; // functional trigger centre
 const char* mapWhere;   // environmental position phrase for the map
 BossId boss;            // Count when no boss guards the venue
 int districtShop;       // kDistrictRamenShops index, -1 when none
 bool nameAlwaysKnown;   // false: C2 generic until discovered
 VenueEntranceKind entranceKind;
 bool entranceModelled;  // scene model already carries the entrance
};
// Order is presentation order only (home, seal route, pigs, hidden,
// non-boss venues); it is not a save index and nothing persists it.
inline constexpr std::array<VenueIdentity,22> kVenueRegistry{{
 {"kuru_kuru_counter","Kuru Kuru Ramen Counter",
  "Foundational ramen counter",
  AreaId::Market,kGoldenRematchX,kGoldenRematchZ,
  "centre stall, north wall",BossId::GoldenChicken,-1,true,
  VenueEntranceKind::MarketCounter,true},
 {"harding_kettle","The Harding Kettle",
  "Industrial noodle house, Canal District",
  AreaId::Canal,kPressureHouseX,kPressureHouseZ,
  "east side, by the east gate",BossId::KettleWarden,1,false,
  VenueEntranceKind::Industrial,true},
 {"ledger_and_ladle","Ledger & Ladle",
  "Downtown shoyu counter, Portland Street",
  AreaId::PortlandStreet,kLedgerOfficeX,kLedgerOfficeZ,
  "west side, by the west gate",BossId::CensusHen,2,false,
  VenueEntranceKind::CountingHouse,false},
 {"the_conservatory","The Conservatory",
  "Botanical shio kitchen, Worcester Common",
  AreaId::WorcesterCommon,kGlassGardenX,kGlassGardenZ,
  "east side, by the east gate",BossId::Glassbeak,3,false,
  VenueEntranceKind::Botanical,false},
 {"track_two","Track Two",
  "Commuter shoyu counter, Union Station platform",
  AreaId::PortlandStreet,kRailPlatformX,kRailPlatformZ,
  "east side south, station platform",BossId::RailConductor,-1,false,
  VenueEntranceKind::Rail,false},
 {"regatta_point_brine_shack","Regatta Point Brine Shack",
  "Lakeside brine shack, Lake Quinsigamond",
  AreaId::QuinsigamondLake,kLakeShallowsX,kLakeShallowsZ,
  "east shallows platform",BossId::BrineMatriarch,7,false,
  VenueEntranceKind::Lakeside,false},
 {"the_proof_kitchen","The Proof Kitchen",
  "Academic shoyu kitchen by the Common, toward Clark",
  AreaId::WorcesterCommon,kGeometryHallX,kGeometryHallZ,
  "south side, by the south gate",BossId::ChalkComb,-1,false,
  VenueEntranceKind::Academic,false},
 {"dead_city_midnight_broth_stand","Dead City Midnight Broth Stand",
  "Midnight tantanmen stand, Norwich Street machine shop",
  AreaId::NorwichStreet,kMachineShopX,kMachineShopZ,
  "south-east, machine shop front",BossId::LatticeBantam,6,false,
  VenueEntranceKind::Industrial,false},
 {"the_footbridge","The Footbridge",
  "Park kiosk by the Elm Park footbridge",
  AreaId::ElmPark,kElmParkX,kElmParkZ,
  "north side, by the footbridge",BossId::BlizzardBroody,9,false,
  VenueEntranceKind::ParkKiosk,false},
 {"the_orchard_shed","The Orchard Shed",
  "Orchard shed, Green Hill side of the lake",
  AreaId::QuinsigamondLake,kOrchardX,kOrchardZ,
  "north shore",BossId::OrchardHen,-1,false,
  VenueEntranceKind::OrchardShed,false},
 {"vernon_hill_wok_hei","Vernon Hill Wok-Hei",
  "Smoked-tare counter, Southbridge Street",
  AreaId::SouthbridgeStreet,kChimneyworksX,kChimneyworksZ,
  "south side",BossId::ChimneyRooster,5,false,
  VenueEntranceKind::SmokedCounter,false},
 {"the_bell_chamber","The Bell Chamber",
  "Resonance broth counter, Worcester Common",
  AreaId::WorcesterCommon,kBellTowerX,kBellTowerZ,
  "south-west, bell tower base",BossId::Bellringer,-1,false,
  VenueEntranceKind::BellArch,false},
 {"the_reading_room","The Reading Room",
  "Quiet miso reading room, Kelley Square",
  AreaId::KelleySquare,kLibraryStacksX,kLibraryStacksZ,
  "north-east side",BossId::ArchivistChick,-1,false,
  VenueEntranceKind::ReadingRoom,false},
 {"shrewsbury_exchange_noodle_bar","Shrewsbury Exchange Noodle Bar",
  "Exchange noodle bar, Shrewsbury Street",
  AreaId::ShrewsburyStreet,kTradingFloorX,kTradingFloorZ,
  "east side, Restaurant Row",BossId::BrothBroker,0,false,
  VenueEntranceKind::ExchangeHall,false},
 {"the_lantern_house","The Lantern House",
  "Lantern-lit shoyu house, Portland Street toward Lincoln Square",
  AreaId::PortlandStreet,kLanternHouseX,kLanternHouseZ,
  "west side, by the west gate",BossId::LanternFowl,-1,false,
  VenueEntranceKind::LanternHouse,false},
 {"the_peanut","The Peanut",
  "Chashu kitchen, Kelley Square",
  AreaId::KelleySquare,kPorkHouseX,kPorkHouseZ,
  "west side, by the west gate",BossId::ChashuEmperor,4,false,
  VenueEntranceKind::ChashuKitchen,false},
 {"vessel_nine","Vessel Nine",
  "Underground broth laboratory, Canal District",
  AreaId::Canal,kBrothLabX,kBrothLabZ,
  "west side, by the west gate",BossId::TonkotsuTitan,10,false,
  VenueEntranceKind::Laboratory,false},
 {"the_gilded_ladle","The Gilded Ladle",
  "Formal truffle tasting room, Worcester Common",
  AreaId::WorcesterCommon,kTruffleHouseX,kTruffleHouseZ,
  "west side, by the west gate",BossId::TruffleTyrant,11,false,
  VenueEntranceKind::FormalRoom,false},
 {"the_fifth_bowl_counter","The Fifth Bowl Counter",
  "Hidden counter",
  AreaId::Count,0.f,0.f,
  "hidden arena",BossId::SusanoChicken,-1,false,
  VenueEntranceKind::Hidden,true},
 {"miss_ramen","Miss Ramen",
  "Historic lunch-car diner, 302 Southbridge Street",
  AreaId::SouthbridgeStreet,kMissRamenX,kMissRamenZ,
  "west side",BossId::Count,-1,true,
  VenueEntranceKind::DinerCar,true},
 {"hurricane_bettys","Hurricane Betty's",
  "Storefront, 350 Southbridge Street. One bowl, not ramen",
  AreaId::SouthbridgeStreet,kHurricaneBettysX,kHurricaneBettysZ,
  "east side",BossId::Count,-1,true,
  VenueEntranceKind::Storefront,true},
 {"restaurant_row_tasting_hall","Restaurant Row Tasting Hall",
  "Three-broth tasting hall, Shrewsbury Street",
  AreaId::ShrewsburyStreet,0.f,-2.5f,
  "north-center, Restaurant Row",BossId::Count,8,true,
  VenueEntranceKind::TastingHall,false},
}};
inline const VenueIdentity* venueById(const char* id) {
 for(const auto& v:kVenueRegistry) {
  const char* a=v.id; const char* b=id;
  while(*a && *a==*b) { ++a; ++b; }
  if(*a==*b) return &v;
 }
 return nullptr;
}
inline const VenueIdentity* venueForBoss(BossId boss) {
 if(boss==BossId::Count) return nullptr;
 for(const auto& v:kVenueRegistry) if(v.boss==boss) return &v;
 return nullptr;
}
inline const VenueIdentity* venueForDistrictShop(int shopIdx) {
 if(shopIdx<0) return nullptr;
 for(const auto& v:kVenueRegistry) if(v.districtShop==shopIdx) return &v;
 return nullptr;
}
// Phase B names kept as aliases: the slice table grew into the
// registry; existing callers and tests keep their spelling.
using SliceVenue=VenueIdentity;
inline const VenueIdentity* sliceVenue(const char* id) { return venueById(id); }
} // namespace ramen
