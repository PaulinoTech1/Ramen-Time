#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <string>
#include "world.h"
namespace ramen {
// Lived-in Worcester markers (2026-12-14): the pictures and the quiet
// places from the owner's Worcester research doc. Each marker is a spot
// on the walk floor near a district edge, plus a piece of art drawn on
// that edge (a granite wall, a bronze plaque, a neon sign, a far
// tower). Standing on the spot and pressing Confirm reads it.
//
// Two kinds:
// - Quiet: the tragedies and the war memorials. A place to stop and
//   read. No ramen, no joke, no reward, no XP, nothing saved.
// - Sign: everything else. A picture with a line or two under it. It
//   may smile, but it gives nothing either; the city is the reward.
//
// The art always sits on the district's walk bound, outside the floor
// the player can stand on, so it needs no collider and never blocks a
// path. Native draws markerArtBoxes(); tests pin placement, routing,
// the quiet-place rules, and the box budget.
enum class WorcesterMarkerKind { Quiet, Sign };
enum class WorcesterMarkerArt {
 GraniteWall,   // polished black wall with engraved name rows
 HonorRoll,     // pale stone tablet with a bronze roll and a flagpole
 StoneTablet,   // grey stone tablet on a low base
 FireMemorial,  // dark red stone with a gold cross badge
 BronzePlaque,  // bronze plaque on a post at the edge
 CourtBoard,    // backboard and rim over a court plaque
 HangingSign,   // wooden board hung from an arm
 Medallions,    // terracotta produce medallions along a storefront
 LoomTower,     // brick tower with a clock, beyond the edge
 NeonHand,      // neon hand gripping chopsticks
 FarClockTower, // stone clock tower far beyond the edge
 BronzeHat,     // bronze cowboy hat on a plinth
 ArmorBanner,   // museum banner with an armored dog
 Bell,          // bronze bell in a low frame
 Count
};
struct WorcesterMarker {
 const char* id;
 AreaId area;
 float x, z; // the read spot on the walk floor
 WorcesterMarkerKind kind;
 WorcesterMarkerArt art;
 const char* title;
 const char* body;
};

inline constexpr int kWorcesterMarkerCount = 18;
inline constexpr std::array<WorcesterMarker, kWorcesterMarkerCount> kWorcesterMarkers{{
 // --- Quiet places ---
 {"korean_war_wall", AreaId::NorwichStreet, -4.8f, -8.3f, WorcesterMarkerKind::Quiet, WorcesterMarkerArt::GraniteWall,
  "Central Massachusetts Korean War Memorial",
  "A polished black granite wall at Foster and Front Streets, dedicated November 9, 2003. It carries the names of 191 Worcester County soldiers who died in the Korean War. A bronze GI stands with a Korean child, for the orphans saved during and after the war."},
 {"wwii_roll_of_honor", AreaId::QuinsigamondLake, -5.4f, -8.3f, WorcesterMarkerKind::Quiet, WorcesterMarkerArt::HonorRoll,
  "World War II Roll of Honor",
  "At the corner of Lake Avenue and Hamilton Street, where Lake Park begins. Built and dedicated in 1947, it honors 253 local veterans of World War II."},
 {"kelley_square_name", AreaId::KelleySquare, 4.8f, -8.3f, WorcesterMarkerKind::Quiet, WorcesterMarkerArt::BronzePlaque,
  "Kelley Square",
  "This square is named for Sergeant Cornelius F. Kelley of Worcester, who died of wounds at Verdun in October 1918."},
 {"memorial_auditorium", AreaId::NorwichStreet, 4.8f, -8.3f, WorcesterMarkerKind::Quiet, WorcesterMarkerArt::StoneTablet,
  "Worcester Memorial Auditorium",
  "Dedicated in Lincoln Square on September 26, 1933, to the residents who served in World War I and the 355 who died. Leon Kroll's murals fill its memorial hall."},
 {"worcester_six", AreaId::WorcesterCommon, 4.8f, -8.3f, WorcesterMarkerKind::Quiet, WorcesterMarkerArt::FireMemorial,
  "The Worcester Six",
  "On December 3, 1999, six Worcester firefighters died searching the Cold Storage Warehouse on Franklin Street for two people believed to be inside. A fire station opened on the site in 2008, with a memorial to them."},
 {"tornado_1953", AreaId::ElmPark, 4.8f, -8.3f, WorcesterMarkerKind::Quiet, WorcesterMarkerArt::StoneTablet,
  "June 9, 1953",
  "A tornado stayed on the ground for 84 minutes along a 45-mile path and struck Burncoat Hill, Great Brook Valley and the Assumption College campus. 94 people were killed, 1,288 were injured, and about 10,000 were left homeless."},
 {"state_hospital_tower", AreaId::QuinsigamondLake, 5.4f, -8.3f, WorcesterMarkerKind::Quiet, WorcesterMarkerArt::FarClockTower,
  "The Clock Tower on Belmont Street",
  "Worcester State Hospital opened in 1833, the state's first asylum. Fires took one wing of its abandoned main building in 1991. Most of it came down in 2008; the clock tower was kept and became a memorial in 2015."},
 // --- Signs and pictures ---
 {"marchand_court", AreaId::Canal, 4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::CourtBoard,
  "Teddy Marchand Court",
  "The city named this court for a Holy Cross point guard who never stopped coming back to teach the kids here. Pickup runs till the streetlights. Call your own fouls."},
 {"sunday_junk_hall", AreaId::SouthbridgeStreet, -4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::HangingSign,
  "Sunday Junk Hall, Quinsigamond Ave",
  "INDOORS, EVERY SUNDAY. Chipped bowls, odd ladles, fold charts, lamps, records, somebody's grandmother's soup pot. Down the street from Miss Ramen."},
 {"neon_hand", AreaId::SouthbridgeStreet, 4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::NeonHand,
  "The Neon Hand",
  "An immigrant sign maker drew the neon hand over this counter in 1940. The city helped restore it. In this town it grips chopsticks."},
 {"market_medallions", AreaId::PortlandStreet, 4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::Medallions,
  "The Market Building Medallions",
  "627 Main Street, 1914, once billed as the largest grocery building in the country. Farm produce in terracotta medallions over the doors."},
 {"loom_works_tower", AreaId::Market, -4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::LoomTower,
  "Crompton Loom Works",
  "132 to 142 Green Street, a block from where you started. The tower went up in the 1880s over a loom factory. Some cooks say fold notation started as weave patterns."},
 {"lake_park_gate", AreaId::QuinsigamondLake, -3.0f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::HangingSign,
  "Lake Park, 600 Hamilton Street",
  "Given to the city in 1884 by Horace H. Bigelow and Edward L. Davis. Tivnan Field, the softball diamond, the fenced court by Coburn Avenue, and the trails to the Twin Sisters."},
 {"route_9_hat", AreaId::ShrewsburyStreet, -4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::BronzeHat,
  "The Bronze Cowboy Hat",
  "Over the line on Route 9 a discount store ran from the 1930s to 2004. No bags, prices in black marker, free tomato seedlings every spring. A bronze hat marks the spot."},
 {"armor_banner", AreaId::ElmPark, -4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::ArmorBanner,
  "Armor at the Art Museum",
  "The armor museum opened in 1931 and closed in 2013; its suits of armor moved to the Art Museum. The banner still shows Helmutt, the armored dog."},
 {"notre_dame_bell", AreaId::WorcesterCommon, -4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::Bell,
  "The Notre Dame Bell",
  "Notre Dame des Canadiens stood in Salem Square for 89 years. When the church came down, its 3,500-pound bell was kept for a memorial to the city's immigrants, past and present."},
 {"kunitz_walk", AreaId::Market, 4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::BronzePlaque,
  "Poetry Walk: Stanley Kunitz",
  "Born in Worcester in 1905, raised on Vernon Hill, US Poet Laureate at 95. The walk in his name starts at the ballpark and passes this street."},
 {"union_station_towers", AreaId::ShrewsburyStreet, 4.8f, -8.3f, WorcesterMarkerKind::Sign, WorcesterMarkerArt::HangingSign,
  "Union Station Towers",
  "The station's two 175-foot marble towers came down in 1926. The pair you can see today are fiberglass copies, raised in the 2000 restoration."},
}};

inline constexpr float kWorcesterMarkerReadRadius2 = 2.25f;

inline int nearestWorcesterMarker(AreaId area, float x, float z) {
 int best = -1;
 float bestD2 = kWorcesterMarkerReadRadius2;
 for (int i = 0; i < kWorcesterMarkerCount; ++i) {
  const auto& m = kWorcesterMarkers[static_cast<std::size_t>(i)];
  if (m.area != area) continue;
  const float dx = x - m.x, dz = z - m.z, d2 = dx * dx + dz * dz;
  if (d2 <= bestD2) { bestD2 = d2; best = i; }
 }
 return best;
}

inline std::string worcesterMarkerPrompt(int index) {
 if (index < 0 || index >= kWorcesterMarkerCount) return {};
 const auto& m = kWorcesterMarkers[static_cast<std::size_t>(index)];
 return std::string(m.kind == WorcesterMarkerKind::Quiet ? "Press Confirm to stop at " : "Press Confirm to read ") + m.title + ".";
}

// The guide line, appended in place: the guide is rebuilt every frame
// and holds an allocation ceiling (perf_depth4), so no temporaries.
inline void appendWorcesterMarkerPrompt(std::string& out, int index) {
 if (index < 0 || index >= kWorcesterMarkerCount) return;
 const auto& m = kWorcesterMarkers[static_cast<std::size_t>(index)];
 out += m.kind == WorcesterMarkerKind::Quiet ? "Press Confirm to stop at " : "Press Confirm to read ";
 out += m.title; out += '.';
}

inline std::string worcesterMarkerText(int index) {
 if (index < 0 || index >= kWorcesterMarkerCount) return {};
 const auto& m = kWorcesterMarkers[static_cast<std::size_t>(index)];
 return std::string(m.title) + "\n" + m.body;
}

// --- Art. Boxes are laid out in a local frame against the marker's
// nearest walk bound: u runs along the bound, v runs outward (0 on the
// bound, positive away from the floor), y is up. ---
enum class MarkerSide { West, East, North, South };
inline MarkerSide markerSide(float x, float z) {
 if (std::abs(x) / kWalkBoundX >= std::abs(z) / kWalkBoundZ) return x < 0.f ? MarkerSide::West : MarkerSide::East;
 return z < 0.f ? MarkerSide::North : MarkerSide::South;
}
struct MarkerBox { float x, y, z, hx, hy, hz, r, g, b; };
inline constexpr int kMarkerArtBoxMax = 12;
struct MarkerArtBoxes { std::array<MarkerBox, kMarkerArtBoxMax> boxes{}; int count{}; };

inline MarkerArtBoxes markerArtBoxes(const WorcesterMarker& m) {
 MarkerArtBoxes out{};
 const MarkerSide side = markerSide(m.x, m.z);
 const bool alongZ = side == MarkerSide::West || side == MarkerSide::East;
 // u0: the marker's position along the bound.
 const float u0 = alongZ ? m.z : m.x;
 auto add = [&](float u, float v, float y, float hu, float hv, float hy, float r, float g, float b) {
  if (out.count >= kMarkerArtBoxMax) return;
  MarkerBox bx{};
  bx.y = y; bx.hy = hy; bx.r = r; bx.g = g; bx.b = b;
  switch (side) {
   case MarkerSide::West:  bx.x = -kWalkBoundX - v; bx.z = u0 + u; bx.hx = hv; bx.hz = hu; break;
   case MarkerSide::East:  bx.x =  kWalkBoundX + v; bx.z = u0 + u; bx.hx = hv; bx.hz = hu; break;
   case MarkerSide::North: bx.z = -kWalkBoundZ - v; bx.x = u0 + u; bx.hz = hv; bx.hx = hu; break;
   case MarkerSide::South: bx.z =  kWalkBoundZ + v; bx.x = u0 + u; bx.hz = hv; bx.hx = hu; break;
  }
  (void)alongZ;
  out.boxes[static_cast<std::size_t>(out.count++)] = bx;
 };
 switch (m.art) {
  case WorcesterMarkerArt::GraniteWall:
   add(0.f, 0.f, 0.10f, 1.30f, 0.14f, 0.10f, 0.30f, 0.30f, 0.32f);   // granite footing
   add(0.f, 0.f, 0.72f, 1.20f, 0.07f, 0.56f, 0.06f, 0.06f, 0.07f);   // polished black wall
   add(0.f, -0.02f, 1.02f, 1.00f, 0.06f, 0.02f, 0.58f, 0.58f, 0.60f); // engraved name row
   add(0.f, -0.02f, 0.84f, 1.00f, 0.06f, 0.02f, 0.58f, 0.58f, 0.60f);
   add(0.f, -0.02f, 0.66f, 1.00f, 0.06f, 0.02f, 0.58f, 0.58f, 0.60f);
   add(0.f, -0.02f, 0.48f, 1.00f, 0.06f, 0.02f, 0.58f, 0.58f, 0.60f);
   add(-0.50f, -0.22f, 0.04f, 0.10f, 0.08f, 0.04f, 0.72f, 0.12f, 0.14f); // flowers left at the wall
   add(0.40f, -0.20f, 0.04f, 0.08f, 0.08f, 0.04f, 0.86f, 0.80f, 0.30f);
   break;
  case WorcesterMarkerArt::HonorRoll:
   add(0.f, 0.f, 0.12f, 0.80f, 0.20f, 0.12f, 0.52f, 0.52f, 0.50f);   // base
   add(0.f, 0.f, 0.80f, 0.70f, 0.10f, 0.56f, 0.80f, 0.79f, 0.74f);   // pale stone tablet
   add(0.f, -0.06f, 0.86f, 0.48f, 0.03f, 0.38f, 0.56f, 0.42f, 0.22f); // bronze roll
   add(1.05f, 0.f, 1.30f, 0.04f, 0.04f, 1.30f, 0.80f, 0.80f, 0.82f); // flagpole
   add(1.30f, 0.f, 2.40f, 0.24f, 0.02f, 0.14f, 0.20f, 0.26f, 0.58f); // flag
   add(-0.40f, -0.24f, 0.04f, 0.10f, 0.08f, 0.04f, 0.72f, 0.12f, 0.14f); // flowers
   break;
  case WorcesterMarkerArt::StoneTablet:
   add(0.f, 0.f, 0.10f, 0.70f, 0.20f, 0.10f, 0.46f, 0.46f, 0.46f);
   add(0.f, 0.f, 0.68f, 0.58f, 0.10f, 0.48f, 0.66f, 0.66f, 0.64f);
   add(0.f, -0.06f, 0.92f, 0.40f, 0.03f, 0.04f, 0.38f, 0.38f, 0.38f); // inscription band
   add(0.f, -0.06f, 0.72f, 0.40f, 0.03f, 0.04f, 0.38f, 0.38f, 0.38f);
   add(0.f, -0.06f, 0.52f, 0.40f, 0.03f, 0.04f, 0.38f, 0.38f, 0.38f);
   break;
  case WorcesterMarkerArt::FireMemorial:
   add(0.f, 0.f, 0.10f, 0.74f, 0.20f, 0.10f, 0.40f, 0.40f, 0.40f);
   add(0.f, 0.f, 0.70f, 0.60f, 0.10f, 0.50f, 0.36f, 0.08f, 0.08f);   // dark red stone
   add(0.f, -0.06f, 0.86f, 0.20f, 0.03f, 0.06f, 0.86f, 0.70f, 0.26f); // gold cross badge, bar
   add(0.f, -0.06f, 0.86f, 0.06f, 0.03f, 0.20f, 0.86f, 0.70f, 0.26f); // gold cross badge, post
   add(0.f, -0.06f, 0.44f, 0.36f, 0.03f, 0.04f, 0.86f, 0.70f, 0.26f); // name band
   add(-0.36f, -0.22f, 0.04f, 0.10f, 0.08f, 0.04f, 0.72f, 0.12f, 0.14f); // flowers
   break;
  case WorcesterMarkerArt::BronzePlaque:
   add(0.f, 0.f, 0.50f, 0.07f, 0.07f, 0.50f, 0.24f, 0.22f, 0.20f);   // post
   add(0.f, -0.04f, 1.06f, 0.30f, 0.04f, 0.20f, 0.70f, 0.52f, 0.24f); // bronze plaque
   add(0.f, -0.08f, 1.10f, 0.22f, 0.02f, 0.03f, 0.44f, 0.32f, 0.14f); // raised lettering
   add(0.f, -0.08f, 0.98f, 0.22f, 0.02f, 0.03f, 0.44f, 0.32f, 0.14f);
   break;
  case WorcesterMarkerArt::CourtBoard:
   add(0.f, 0.f, 1.30f, 0.06f, 0.06f, 1.30f, 0.30f, 0.32f, 0.34f);   // pole
   add(0.f, -0.10f, 2.50f, 0.60f, 0.04f, 0.40f, 0.94f, 0.94f, 0.94f); // backboard
   add(0.f, -0.12f, 2.40f, 0.24f, 0.02f, 0.18f, 0.84f, 0.30f, 0.12f); // shooter square
   add(0.f, -0.40f, 2.16f, 0.22f, 0.22f, 0.02f, 0.92f, 0.44f, 0.10f); // orange rim
   add(0.90f, -0.04f, 0.90f, 0.26f, 0.04f, 0.18f, 0.70f, 0.52f, 0.24f); // the court's bronze plaque
   break;
  case WorcesterMarkerArt::HangingSign:
   add(0.f, 0.f, 1.24f, 0.06f, 0.06f, 1.24f, 0.26f, 0.20f, 0.16f);   // post
   add(0.f, -0.40f, 2.40f, 0.04f, 0.40f, 0.04f, 0.26f, 0.20f, 0.16f); // arm
   add(0.f, -0.50f, 1.96f, 0.60f, 0.04f, 0.30f, 0.54f, 0.36f, 0.20f); // board
   add(0.f, -0.55f, 2.06f, 0.44f, 0.01f, 0.05f, 0.94f, 0.90f, 0.78f); // lettering
   add(0.f, -0.55f, 1.86f, 0.34f, 0.01f, 0.05f, 0.94f, 0.90f, 0.78f);
   break;
  case WorcesterMarkerArt::Medallions:
   for (int i = 0; i < 5; ++i) {
    const float u = -1.2f + 0.6f * static_cast<float>(i);
    static constexpr float produce[5][3] = {{0.90f,0.48f,0.12f},{0.40f,0.62f,0.24f},{0.88f,0.70f,0.20f},{0.62f,0.26f,0.40f},{0.36f,0.56f,0.20f}};
    add(u, -0.02f, 1.90f, 0.22f, 0.03f, 0.22f, 0.72f, 0.38f, 0.22f); // terracotta disc
    add(u, -0.06f, 1.90f, 0.10f, 0.02f, 0.10f, produce[i][0], produce[i][1], produce[i][2]); // produce colours
   }
   break;
  case WorcesterMarkerArt::LoomTower:
   add(0.f, 1.20f, 2.20f, 0.80f, 0.80f, 2.20f, 0.55f, 0.24f, 0.18f); // brick tower
   add(0.f, 1.20f, 4.56f, 0.90f, 0.90f, 0.16f, 0.40f, 0.18f, 0.14f); // cornice
   add(0.f, 1.20f, 5.10f, 0.50f, 0.50f, 0.40f, 0.30f, 0.30f, 0.32f); // pyramid cap
   add(0.f, 0.38f, 3.80f, 0.36f, 0.02f, 0.36f, 0.94f, 0.92f, 0.86f); // clock face
   add(0.f, 0.36f, 3.86f, 0.03f, 0.02f, 0.22f, 0.10f, 0.10f, 0.10f); // hand
   add(0.f, 0.38f, 2.20f, 0.30f, 0.02f, 0.50f, 0.20f, 0.24f, 0.30f); // tall window
   break;
  case WorcesterMarkerArt::NeonHand:
   add(0.f, -0.02f, 1.90f, 0.70f, 0.03f, 0.42f, 0.10f, 0.10f, 0.12f); // dark sign box
   add(-0.10f, -0.06f, 1.86f, 0.22f, 0.02f, 0.18f, 0.98f, 0.36f, 0.52f); // neon palm
   add(0.14f, -0.06f, 1.98f, 0.10f, 0.02f, 0.06f, 0.98f, 0.36f, 0.52f); // curled fingers
   add(0.14f, -0.06f, 1.84f, 0.10f, 0.02f, 0.06f, 0.98f, 0.36f, 0.52f);
   add(0.20f, -0.08f, 1.92f, 0.46f, 0.02f, 0.02f, 0.98f, 0.86f, 0.30f); // chopstick
   add(0.20f, -0.08f, 1.82f, 0.46f, 0.02f, 0.02f, 0.98f, 0.86f, 0.30f); // chopstick
   break;
  case WorcesterMarkerArt::FarClockTower:
   add(0.f, 3.20f, 2.60f, 0.70f, 0.70f, 2.60f, 0.60f, 0.58f, 0.54f); // stone tower across the water
   add(0.f, 3.20f, 5.50f, 0.50f, 0.50f, 0.30f, 0.42f, 0.40f, 0.38f); // belfry
   add(0.f, 2.48f, 4.40f, 0.34f, 0.02f, 0.34f, 0.94f, 0.92f, 0.86f); // clock face
   add(0.f, 2.46f, 4.46f, 0.03f, 0.02f, 0.20f, 0.10f, 0.10f, 0.10f); // hand
   break;
  case WorcesterMarkerArt::BronzeHat:
   add(0.f, 0.30f, 0.36f, 0.34f, 0.34f, 0.36f, 0.50f, 0.50f, 0.48f);   // plinth
   add(0.f, 0.30f, 0.76f, 0.46f, 0.36f, 0.04f, 0.52f, 0.36f, 0.18f);   // brim
   add(0.f, 0.30f, 0.94f, 0.22f, 0.18f, 0.16f, 0.56f, 0.40f, 0.20f);   // crown
   add(0.f, 0.30f, 0.86f, 0.23f, 0.19f, 0.03f, 0.30f, 0.20f, 0.10f);   // band
   break;
  case WorcesterMarkerArt::ArmorBanner:
   add(0.f, 0.f, 1.40f, 0.05f, 0.05f, 1.40f, 0.30f, 0.30f, 0.32f);   // pole
   add(0.f, -0.06f, 1.96f, 0.40f, 0.02f, 0.66f, 0.56f, 0.10f, 0.14f); // crimson banner
   add(0.f, -0.09f, 1.90f, 0.20f, 0.02f, 0.12f, 0.62f, 0.64f, 0.68f); // armored dog body
   add(0.18f, -0.09f, 2.04f, 0.08f, 0.02f, 0.08f, 0.62f, 0.64f, 0.68f); // helmeted head
   add(-0.12f, -0.09f, 1.74f, 0.04f, 0.02f, 0.06f, 0.62f, 0.64f, 0.68f); // legs
   add(0.10f, -0.09f, 1.74f, 0.04f, 0.02f, 0.06f, 0.62f, 0.64f, 0.68f);
   break;
  case WorcesterMarkerArt::Bell:
   add(0.f, 0.30f, 0.10f, 0.60f, 0.30f, 0.10f, 0.46f, 0.46f, 0.46f);   // base
   add(-0.50f, 0.30f, 0.80f, 0.05f, 0.05f, 0.70f, 0.20f, 0.20f, 0.22f); // frame post
   add(0.50f, 0.30f, 0.80f, 0.05f, 0.05f, 0.70f, 0.20f, 0.20f, 0.22f);
   add(0.f, 0.30f, 1.50f, 0.56f, 0.05f, 0.05f, 0.20f, 0.20f, 0.22f);   // yoke
   add(0.f, 0.30f, 1.06f, 0.30f, 0.30f, 0.34f, 0.62f, 0.46f, 0.20f);   // bronze bell
   add(0.f, 0.30f, 0.70f, 0.38f, 0.38f, 0.04f, 0.56f, 0.40f, 0.16f);   // lip
   break;
  case WorcesterMarkerArt::Count: break;
 }
 return out;
}

inline bool validWorcesterMarkers() {
 for (std::size_t i = 0; i < kWorcesterMarkers.size(); ++i) {
  const auto& m = kWorcesterMarkers[i];
  if (m.id == nullptr || !*m.id || m.title == nullptr || !*m.title || m.body == nullptr || !*m.body) return false;
  if (m.area == AreaId::Count || m.art == WorcesterMarkerArt::Count) return false;
  if (std::abs(m.x) > kWalkBoundX - 0.4f || std::abs(m.z) > kWalkBoundZ - 0.4f) return false;
  if (std::strlen(m.body) > 300) return false;
  for (std::size_t j = i + 1; j < kWorcesterMarkers.size(); ++j)
   if (std::strcmp(m.id, kWorcesterMarkers[j].id) == 0) return false;
 }
 return true;
}
}  // namespace ramen
