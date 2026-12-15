#pragma once
#include <array>
// Included from inside namespace ramen, after AreaId.
// One visual identity per district. The walk is the same size everywhere;
// the ground, the shop fronts, and a few landmarks are what change.
struct DistrictMark { float x,y,z,sx,sy,sz,r,g,b; };
struct DistrictLook {
 float groundR,groundG,groundB;
 float facadeR,facadeG,facadeB;
 std::array<DistrictMark,6> marks{};
 int count{};
};
inline DistrictLook districtLook(AreaId area) {
 DistrictLook look{0.27f,0.28f,0.29f, 0.42f,0.24f,0.18f, {}, 0};
 auto add=[&](DistrictMark mark) { if(look.count<6) look.marks[static_cast<std::size_t>(look.count++)]=mark; };
 switch(area) {
  case AreaId::Market:
   look={0.25f,0.27f,0.29f, 0.38f,0.25f,0.19f, {}, 0};
   // Batch C SC4: the Market had zero identity marks. A painted curb
   // line along the south edge, a planter box at each south corner,
   // and an awning valance above the counter dressing (top y 1.16):
   // the market reads as a market from the oblique view. The valance
   // hangs above the counter, never inside its footprint.
   add({0.f,0.02f,3.3f, 6.0f,0.02f,0.25f, 0.85f,0.65f,0.15f});
   add({-6.0f,0.15f,3.5f, 0.8f,0.15f,0.5f, 0.25f,0.45f,0.25f});
   add({6.0f,0.15f,3.5f, 0.8f,0.15f,0.5f, 0.25f,0.45f,0.25f});
   add({kMarketCounterValance.x,kMarketCounterValance.y,kMarketCounterValance.z, kMarketCounterValance.hx,kMarketCounterValance.hy,kMarketCounterValance.hz, 0.9f,0.7f,0.2f});
   break;
  case AreaId::Canal:
   look.groundR=0.24f; look.groundG=0.30f; look.groundB=0.36f;
   // District visual depth 2: the Canal facade was the default brick
   // with only red raised, within 0.12 of both neighbours (Market,
   // Kelley) and red-green-indistinguishable from either. Weathered
   // stone-brick now: blue carries the separation.
   look.facadeR=0.42f; look.facadeG=0.28f; look.facadeB=0.30f;
   // D7 resolved: the two blue canal-trace marks are gone. The re-haul
   // Canal scene carries the buried canal trace as a blue stone inlay
   // with granite edges at z=-2; the old marks overlapped it, the slab
   // interpenetrating it at (0,-2) and the strip crossing over it at
   // (2.4,-2). Only the tan south-edge strip remains here.
   add({0.f,0.02f,10.68f, 1.1f,0.02f,0.2f, 0.62f,0.48f,0.27f});
   // Batch C SC4: the Canal had one mark. Granite curbs along both
   // long edges and a tan towpath strip north of the buried inlay:
   // the district reads as a canal-side walk. All three clear the
   // inlay region in z (the curbs at |z| 8.83..9.43, the towpath at
   // z -3.1..-2.5 against the inlay's -2.125..-1.875), so the D7
   // no-overlap pin below still holds.
   add({0.f,0.04f,-9.13f, 6.5f,0.03f,0.3f, 0.5f,0.5f,0.52f});
   add({0.f,0.04f,9.13f, 6.5f,0.03f,0.3f, 0.5f,0.5f,0.52f});
   add({0.f,0.03f,-2.8f, 6.0f,0.02f,0.3f, 0.62f,0.48f,0.27f});
   break;
  case AreaId::WorcesterCommon:
   look={0.24f,0.40f,0.26f, 0.52f,0.50f,0.46f, {}, 0};
   add({2.f,0.12f,1.f, 0.9f,0.08f,0.9f, 0.55f,0.58f,0.60f});
   add({2.f,0.42f,1.f, 0.16f,0.26f,0.14f, 0.42f,0.52f,0.40f});
   add({-1.6f,0.08f,-1.2f, 0.7f,0.06f,0.28f, 0.42f,0.30f,0.20f});
   add({-3.6f,0.28f,0.f, 1.1f,0.28f,0.45f, 0.58f,0.55f,0.50f});
   break;
  case AreaId::PortlandStreet:
   look={0.22f,0.22f,0.24f, 0.34f,0.36f,0.40f, {}, 0};
   add({4.2f,1.55f,-2.f, 1.5f,0.08f,1.1f, 0.40f,0.44f,0.48f});
   add({3.5f,0.8f,-2.5f, 0.08f,0.75f,0.08f, 0.32f,0.34f,0.36f});
   add({4.9f,0.8f,-2.5f, 0.08f,0.75f,0.08f, 0.32f,0.34f,0.36f});
   add({5.f,0.05f,-0.6f, 1.6f,0.04f,0.35f, 0.48f,0.46f,0.40f});
   break;
  case AreaId::KelleySquare:
   look={0.40f,0.28f,0.22f, 0.55f,0.28f,0.18f, {}, 0};
   add({1.7f,0.04f,0.f, 0.4f,0.04f,0.4f, 0.62f,0.34f,0.22f});
   add({-1.7f,0.04f,0.f, 0.4f,0.04f,0.4f, 0.62f,0.34f,0.22f});
   add({0.f,0.04f,1.7f, 0.4f,0.04f,0.4f, 0.50f,0.30f,0.20f});
   add({0.f,0.04f,-1.7f, 0.4f,0.04f,0.4f, 0.50f,0.30f,0.20f});
   break;
  case AreaId::SouthbridgeStreet:
   look={0.30f,0.28f,0.26f, 0.46f,0.30f,0.22f, {}, 0};
   add({-5.f,1.45f,-2.f, 1.15f,0.07f,0.45f, 0.72f,0.22f,0.16f});
   // District visual depth 3: the east banner was green, a matched
   // red-vs-green pair identical in shape. Blue carries the pair
   // separation by blue channel and value, never hue alone.
   add({5.f,1.45f,-2.f, 1.15f,0.07f,0.45f, 0.16f,0.40f,0.62f});
   add({0.f,1.05f,-2.f, 0.12f,1.05f,1.3f, 0.14f,0.15f,0.20f});
   break;
  case AreaId::NorwichStreet:
   // District visual depth 2: ground darkened toward night blue so
   // the Canal seam (its south neighbour) separates by value; the
   // lamp marks carry the warm read.
   look={0.16f,0.20f,0.34f, 0.30f,0.32f,0.38f, {}, 0};
   add({-2.2f,1.15f,-1.8f, 0.06f,1.15f,0.06f, 0.28f,0.30f,0.32f});
   add({-2.2f,2.15f,-1.8f, 0.22f,0.06f,0.22f, 0.92f,0.74f,0.32f});
   add({2.4f,1.15f,1.4f, 0.06f,1.15f,0.06f, 0.28f,0.30f,0.32f});
   add({2.4f,2.15f,1.4f, 0.22f,0.06f,0.22f, 0.92f,0.74f,0.32f});
   break;
  case AreaId::QuinsigamondLake:
   look={0.48f,0.44f,0.36f, 0.40f,0.38f,0.32f, {}, 0};
   // Deep water south of the shore rail only (lake scene contract:
   // waterline z=9.28; the walk rectangle is the broth-testing
   // shallows and stays crossable). The old mark painted water
   // across the shallows, the east gate, and the orchard.
   add({4.6f,0.02f,10.05f, 2.0f,0.02f,0.73f, 0.24f,0.46f,0.62f});
   add({2.0f,0.08f,1.4f, 1.3f,0.06f,0.45f, 0.46f,0.36f,0.24f}); // testing dock in the shallows
   break;
  case AreaId::TechnocopiaLobby:
   // District visual depth 3: no marks. The interior draw branch
   // renders only the scene shell, so marks here were never drawn
   // and duplicated scene furniture (reception table, benches).
   look={0.62f,0.60f,0.56f, 0.50f,0.48f,0.46f, {}, 0};
   break;
  case AreaId::TechnocopiaResearch:
   look={0.46f,0.52f,0.56f, 0.36f,0.42f,0.48f, {}, 0};
   break;
  case AreaId::ShrewsburyStreet:
   // Worcester's Restaurant Row: warm brick facades, golden patio lantern strips, tasting counter.
   // Ground and facade sit apart from Southbridge Street and Kelley
   // Square by value and hue (district visual audit 2026-12-09: the
   // old ground differed from Southbridge by 0.03 total, the old
   // facade from Kelley by 0.05; both now clear 0.10). Depth 2: the
   // ground still sat 0.07 from Kelley Square, its north neighbour,
   // so the vista seam vanished; darker paver ground and a brighter
   // facade separate the seam by value, not red-green hue.
   look={0.30f,0.20f,0.16f, 0.70f,0.30f,0.16f, {}, 0};
   add({0.f,0.65f,-2.5f, 1.8f,0.65f,0.55f, 0.72f,0.22f,0.16f}); // Tasting Hall counter
   add({0.f,1.45f,-2.5f, 2.0f,0.08f,0.75f, 0.92f,0.72f,0.22f}); // Golden awning
   add({-3.6f,0.42f,2.6f, 0.75f,0.42f,0.55f, 0.54f,0.36f,0.22f}); // Sidewalk patio table west
   add({3.6f,0.42f,2.6f, 0.75f,0.42f,0.55f, 0.54f,0.36f,0.22f}); // Sidewalk patio table east
   break;
  case AreaId::ElmPark:
   // One of the first public park land purchases in America (1854): lush green lawn, twin ponds, iconic arched red footbridge, ramen kiosk.
   // Deeper lawn green than the Worcester Common, so the two greens
   // separate by value as well as by their landmarks.
   look={0.18f,0.46f,0.22f, 0.44f,0.46f,0.42f, {}, 0};
   add({-3.2f,0.02f,1.8f, 1.9f,0.02f,1.4f, 0.22f,0.48f,0.68f}); // West Elm Park pond
   add({3.2f,0.02f,1.8f, 1.9f,0.02f,1.4f, 0.22f,0.48f,0.68f}); // East Elm Park pond
   add({0.f,0.38f,1.8f, 1.5f,0.12f,0.55f, 0.78f,0.18f,0.16f}); // Iconic red arched footbridge
   // Mei's serving counter east of the kiosk door: counter body,
   // awning, and menu board read as eat-here, distinct from the
   // entrance frame at the boss trigger north-west of it.
   add({2.4f,0.65f,-1.6f, 1.5f,0.65f,0.5f, 0.52f,0.36f,0.24f}); // The Footbridge serving counter
   add({2.4f,1.55f,-1.6f, 1.7f,0.08f,0.65f, 0.78f,0.18f,0.16f}); // kiosk awning
   add({3.6f,0.75f,-1.6f, 0.34f,0.55f,0.04f, 0.20f,0.18f,0.16f}); // menu board
   break;
  case AreaId::Count: break;
 }
 return look;
}
