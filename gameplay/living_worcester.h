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
  "Park kiosk by the Elm Park footbridge; serving counter east of the door",
  AreaId::ElmPark,kElmParkX,kElmParkZ,
  "north side door; eat counter east of it",BossId::BlizzardBroody,9,false,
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
// Phase D entrance contract geometry (Boss doc section 8.2): the
// visible door at the functional trigger. One registry-driven
// frame per venue that has no scene-modelled entrance: two posts,
// a lintel, a sign panel, a menu board beside the approach, a
// threshold mat at the trigger centre, and one accent shape from
// the venue's architecture family, so the entrance reads by
// silhouette and position, never colour alone. The frame stands
// on the north side of the trigger disc (the Harding Kettle porch
// precedent); the approach lane between the posts stays clear and
// the prompt fires inside the same disc. Pure static derivation:
// no allocation, no save, no checksum surface.
enum class VenueEntranceBoxKind : int { Post=0, Lintel, Sign, MenuBoard, Threshold, Accent };
struct VenueEntranceBox {
 VenueEntranceBoxKind kind;
 float x,y,z,hx,hy,hz,r,g,b;
};
inline constexpr int kVenueEntranceBoxMax=12;
struct VenueEntranceBoxes {
 std::array<VenueEntranceBox,kVenueEntranceBoxMax> boxes{};
 int count{};
};
inline VenueEntranceBoxes venueEntranceBoxes(const VenueIdentity& v) {
 VenueEntranceBoxes out{};
 if(v.entranceModelled || v.area==AreaId::Count) return out;
 const float ex=v.entranceX,ez=v.entranceZ,fz=ez-0.9f;
 auto add=[&](VenueEntranceBoxKind kind,float x,float y,float z,
              float hx,float hy,float hz,float r,float g,float b) {
  if(out.count<kVenueEntranceBoxMax)
   out.boxes[static_cast<std::size_t>(out.count++)]={kind,x,y,z,hx,hy,hz,r,g,b};
 };
 // Frame palette by family: shape carries the identity, colour is
 // redundant coding only.
 float pr=0.36f,pg=0.28f,pb=0.20f; // timber posts
 float sr=0.82f,sg=0.74f,sb=0.58f; // sign panel
 switch(v.entranceKind) {
  case VenueEntranceKind::Industrial: case VenueEntranceKind::Laboratory:
   pr=0.34f;pg=0.36f;pb=0.38f; break; // steel
  case VenueEntranceKind::Botanical: case VenueEntranceKind::OrchardShed:
   pr=0.30f;pg=0.42f;pb=0.28f; break; // garden timber
  case VenueEntranceKind::Rail: case VenueEntranceKind::CountingHouse:
   pr=0.28f;pg=0.30f;pb=0.36f; break; // station iron
  case VenueEntranceKind::FormalRoom:
   pr=0.24f;pg=0.20f;pb=0.18f; sr=0.90f;sg=0.82f;sb=0.62f; break;
  case VenueEntranceKind::Lakeside: case VenueEntranceKind::ParkKiosk:
   pr=0.46f;pg=0.38f;pb=0.28f; break; // weathered dock timber
  default: break;
 }
 add(VenueEntranceBoxKind::Post,ex-0.99f,1.15f,fz,0.09f,1.15f,0.09f,pr,pg,pb);
 add(VenueEntranceBoxKind::Post,ex+0.99f,1.15f,fz,0.09f,1.15f,0.09f,pr,pg,pb);
 add(VenueEntranceBoxKind::Lintel,ex,2.38f,fz,1.08f,0.10f,0.09f,pr,pg,pb);
 add(VenueEntranceBoxKind::Sign,ex,2.72f,fz,0.85f,0.20f,0.04f,sr,sg,sb);
 const float menuX=(ex+1.45f<=6.8f)?ex+1.45f:ex-1.45f;
 add(VenueEntranceBoxKind::MenuBoard,menuX,0.75f,fz,0.34f,0.55f,0.04f,0.20f,0.18f,0.16f);
 add(VenueEntranceBoxKind::MenuBoard,menuX,0.95f,fz+0.05f,0.24f,0.03f,0.02f,0.88f,0.84f,0.74f);
 add(VenueEntranceBoxKind::MenuBoard,menuX,0.75f,fz+0.05f,0.24f,0.03f,0.02f,0.88f,0.84f,0.74f);
 add(VenueEntranceBoxKind::Threshold,ex,0.02f,ez,0.60f,0.02f,0.35f,0.22f,0.20f,0.18f);
 // Accent silhouette per family, hung under or beside the lintel.
 switch(v.entranceKind) {
  case VenueEntranceKind::Industrial: // kettle silhouette
   add(VenueEntranceBoxKind::Accent,ex,1.98f,fz,0.30f,0.24f,0.05f,0.16f,0.15f,0.14f);
   add(VenueEntranceBoxKind::Accent,ex,2.26f,fz,0.16f,0.05f,0.05f,0.16f,0.15f,0.14f);
   break;
  case VenueEntranceKind::Laboratory: // vessel tank beside the frame
   add(VenueEntranceBoxKind::Accent,ex-1.45f,0.85f,fz,0.34f,0.85f,0.34f,0.52f,0.56f,0.58f);
   add(VenueEntranceBoxKind::Accent,ex-1.45f,1.78f,fz,0.20f,0.08f,0.20f,0.36f,0.38f,0.40f);
   break;
  case VenueEntranceKind::CountingHouse: // ticket rail across the approach side
   add(VenueEntranceBoxKind::Accent,ex-1.30f,0.45f,ez+0.55f,0.05f,0.45f,0.70f,0.40f,0.36f,0.28f);
   add(VenueEntranceBoxKind::Accent,ex+1.30f,0.45f,ez+0.55f,0.05f,0.45f,0.70f,0.40f,0.36f,0.28f);
   break;
  case VenueEntranceKind::Botanical: // planter boxes at the posts
   add(VenueEntranceBoxKind::Accent,ex-0.99f,0.30f,fz+0.42f,0.34f,0.30f,0.24f,0.34f,0.46f,0.30f);
   add(VenueEntranceBoxKind::Accent,ex+0.99f,0.30f,fz+0.42f,0.34f,0.30f,0.24f,0.34f,0.46f,0.30f);
   break;
  case VenueEntranceKind::Rail: // departure board, wider than the sign
   add(VenueEntranceBoxKind::Accent,ex,2.02f,fz,0.95f,0.16f,0.03f,0.18f,0.19f,0.22f);
   add(VenueEntranceBoxKind::Accent,ex,2.02f,fz+0.04f,0.80f,0.03f,0.01f,0.90f,0.86f,0.72f);
   break;
  case VenueEntranceKind::Lakeside: // oar leaning on the east post, stepped
   add(VenueEntranceBoxKind::Accent,ex+1.22f,0.55f,fz,0.05f,0.55f,0.05f,0.58f,0.46f,0.30f);
   add(VenueEntranceBoxKind::Accent,ex+1.30f,1.25f,fz,0.10f,0.22f,0.03f,0.58f,0.46f,0.30f);
   break;
  case VenueEntranceKind::Academic: // chalk triangle bars under the lintel
   add(VenueEntranceBoxKind::Accent,ex-0.34f,1.92f,fz,0.36f,0.035f,0.03f,0.90f,0.88f,0.82f);
   add(VenueEntranceBoxKind::Accent,ex+0.34f,1.92f,fz,0.36f,0.035f,0.03f,0.90f,0.88f,0.82f);
   add(VenueEntranceBoxKind::Accent,ex,1.66f,fz,0.72f,0.035f,0.03f,0.90f,0.88f,0.82f);
   break;
  case VenueEntranceKind::ParkKiosk: // wide kiosk roof slab
   add(VenueEntranceBoxKind::Accent,ex,2.58f,fz+0.25f,1.35f,0.06f,0.55f,0.52f,0.30f,0.22f);
   break;
  case VenueEntranceKind::OrchardShed: // crate stack beside the frame
   add(VenueEntranceBoxKind::Accent,ex-1.45f,0.32f,fz,0.34f,0.32f,0.34f,0.56f,0.42f,0.26f);
   add(VenueEntranceBoxKind::Accent,ex-1.45f,0.92f,fz,0.28f,0.26f,0.28f,0.62f,0.48f,0.30f);
   break;
  case VenueEntranceKind::SmokedCounter: // flue stack behind the sign
   add(VenueEntranceBoxKind::Accent,ex+0.78f,2.95f,fz-0.12f,0.16f,0.55f,0.16f,0.42f,0.30f,0.24f);
   break;
  case VenueEntranceKind::BellArch: // bell hung under the lintel
   add(VenueEntranceBoxKind::Accent,ex,2.02f,fz,0.20f,0.24f,0.20f,0.72f,0.60f,0.34f);
   add(VenueEntranceBoxKind::Accent,ex,1.74f,fz,0.26f,0.05f,0.26f,0.62f,0.50f,0.28f);
   break;
  case VenueEntranceKind::ReadingRoom: // lamp globes on the posts
   add(VenueEntranceBoxKind::Accent,ex-0.99f,2.02f,fz+0.16f,0.13f,0.13f,0.13f,0.95f,0.88f,0.68f);
   add(VenueEntranceBoxKind::Accent,ex+0.99f,2.02f,fz+0.16f,0.13f,0.13f,0.13f,0.95f,0.88f,0.68f);
   break;
  case VenueEntranceKind::ExchangeHall: // ticker strip over the sign
   add(VenueEntranceBoxKind::Accent,ex,3.02f,fz,1.05f,0.09f,0.03f,0.20f,0.20f,0.18f);
   add(VenueEntranceBoxKind::Accent,ex,3.02f,fz+0.04f,0.90f,0.025f,0.01f,0.92f,0.88f,0.74f);
   break;
  case VenueEntranceKind::LanternHouse: // three lanterns at three heights
   add(VenueEntranceBoxKind::Accent,ex-0.62f,2.05f,fz,0.14f,0.18f,0.14f,0.96f,0.80f,0.44f);
   add(VenueEntranceBoxKind::Accent,ex,1.88f,fz,0.14f,0.18f,0.14f,0.96f,0.80f,0.44f);
   add(VenueEntranceBoxKind::Accent,ex+0.62f,2.05f,fz,0.14f,0.18f,0.14f,0.96f,0.80f,0.44f);
   break;
  case VenueEntranceKind::ChashuKitchen: // braising pot beside the frame
   add(VenueEntranceBoxKind::Accent,ex-1.45f,0.42f,fz,0.38f,0.42f,0.38f,0.30f,0.26f,0.24f);
   add(VenueEntranceBoxKind::Accent,ex-1.45f,0.90f,fz,0.42f,0.06f,0.42f,0.44f,0.38f,0.32f);
   break;
  case VenueEntranceKind::FormalRoom: // cloche dome, stepped
   add(VenueEntranceBoxKind::Accent,ex,1.96f,fz,0.34f,0.06f,0.34f,0.78f,0.76f,0.72f);
   add(VenueEntranceBoxKind::Accent,ex,2.10f,fz,0.24f,0.10f,0.24f,0.84f,0.82f,0.78f);
   add(VenueEntranceBoxKind::Accent,ex,2.24f,fz,0.08f,0.06f,0.08f,0.72f,0.60f,0.34f);
   break;
  case VenueEntranceKind::TastingHall: // three small tasting signs
   add(VenueEntranceBoxKind::Accent,ex-0.55f,2.02f,fz,0.20f,0.14f,0.03f,0.86f,0.78f,0.60f);
   add(VenueEntranceBoxKind::Accent,ex,2.02f,fz,0.20f,0.14f,0.03f,0.78f,0.70f,0.54f);
   add(VenueEntranceBoxKind::Accent,ex+0.55f,2.02f,fz,0.20f,0.14f,0.03f,0.86f,0.78f,0.60f);
   break;
  default: break;
 }
 return out;
}

// Phase B names kept as aliases: the slice table grew into the
// registry; existing callers and tests keep their spelling.
using SliceVenue=VenueIdentity;
inline const VenueIdentity* sliceVenue(const char* id) { return venueById(id); }
} // namespace ramen
