// Living Worcester slice identity (Phase B, Boss doc sections 5, 8,
// 14, 20). One static table for the slice venues: stable id, player
// name, separate descriptor, district, functional entrance trigger,
// and the environmental where-phrase the map prints. It reuses the
// existing trigger constants and boss ids; nothing here is saved,
// no index moves, and no subsystem is introduced. Sign, prompt,
// map, journal, and guidance surfaces that name a slice venue read
// or are test-pinned against this table, so the surfaces cannot
// drift apart. Undiscovered boss venues stay generic on the map
// (C2): the name below is printed only once discovered or defeated.
#pragma once
#include <array>
#include "world.h"
namespace ramen {
struct SliceVenue {
 const char* id;         // stable internal id, never serialized
 const char* name;       // player-facing proper name
 const char* descriptor; // functional description, separate field
 AreaId area;
 float entranceX,entranceZ; // functional trigger centre
 const char* mapWhere;   // environmental position phrase for the map
 BossId boss;            // Count when no boss guards the venue
 bool nameAlwaysKnown;   // false: C2 generic until discovered
};
inline constexpr std::array<SliceVenue,3> kSliceVenues{{
 {"kuru_kuru_counter","Kuru Kuru Ramen Counter",
  "Foundational ramen counter",
  AreaId::Market,kGoldenRematchX,kGoldenRematchZ,
  "centre stall, north wall",BossId::GoldenChicken,true},
 {"harding_kettle","The Harding Kettle",
  "Industrial noodle house, Canal District",
  AreaId::Canal,kPressureHouseX,kPressureHouseZ,
  "east side, by the east gate",BossId::KettleWarden,false},
 {"miss_ramen","Miss Ramen",
  "Historic lunch-car diner, 302 Southbridge Street",
  AreaId::SouthbridgeStreet,kMissRamenX,kMissRamenZ,
  "west side",BossId::Count,true},
}};
inline const SliceVenue* sliceVenue(const char* id) {
 for(const auto& v:kSliceVenues) {
  const char* a=v.id; const char* b=id;
  while(*a && *a==*b) { ++a; ++b; }
  if(*a==*b) return &v;
 }
 return nullptr;
}
} // namespace ramen
