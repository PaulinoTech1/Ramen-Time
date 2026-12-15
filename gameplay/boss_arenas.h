#pragma once
#include "boss_registry.h"
#include <algorithm>
#include <array>
namespace ramen {
// Distinct Boss Arena Identities for all 19 registered bosses.
// Each venue defines a recognizable layout shape, color/atmosphere palette,
// authored architectural landmarks/lanes, learnable audio cue, and safe-lane
// scaling across 1, 4, and 12 players.
enum class ArenaShape : int {
 SplitLanes = 0,      // Wet service lanes / parallel corridors
 QueueHall,           // Partitioned audit/records queues
 PrismConservatory,   // Angular conservatory walkways around center prism
 ParallelPlatforms,   // Parallel rail platforms + crossing bridges
 IslandCourse,        // Shallow water + docks + linked floating islands
 SteppedGeometry,     // Chalk lecture floor with geometric safe zones
 GantryShop,          // Machine shop loading bays + overhead gantries
 ShelteredSnowfield,  // Snowfield with red footbridges, shelters & ice
 OrchardRows,         // Curved orchard rows + packing shed clearing
 ChimneyFlues,        // Brick flues + short side bays
 CircularSectors,     // Circular bell-tower floor divided into sectors
 StackMaze,           // Library stack aisles + central reading room
 TradingPits,         // Trading pits + ticker wall + service aisles
 LanternAlcoves,      // Warm lantern alcoves + outlined paths
 CeremonialMarket,    // Transformed Worcester Public Market arena
 ConcentricRing,      // Broad central ring + outer workstations
 TankRoom,            // Clinical tank room + central collagen vessel
 TastingCorridors,    // Formal center + outer service corridors
 ShiftingEndgame,     // Spare reconfiguring Susano endgame space
};
struct ArenaStructure {
 float x,y,z;
 float hx,hy,hz;
 float r,g,b;
 bool marksLane;
};
struct BossArenaSpec {
 BossId id;
 const char* venueTitle;
 ArenaShape shape;
 float floorR,floorG,floorB;
 float trimR,trimG,trimB;
 float hazardR,hazardG,hazardB;
 const char* signatureCueId;
 const char* tacticalNote;
 int structureCount;
 std::array<ArenaStructure,4> structures;
};
// Safe-lane scale factor for 1, 4, and 12 players: guarantees readable space
// and supply access at every party size without cramping.
inline float arenaSafeLaneScale(unsigned presentCount) {
 if (presentCount <= 1) return 1.00f;
 if (presentCount <= 4) return 1.12f;
 return 1.28f; // 5..12 players: wider safe corridors and supply reach
}
inline constexpr std::array<BossArenaSpec,kBossCount> kBossArenaSpecs{{
 {BossId::KettleWarden,"Canal Pressure House",ArenaShape::SplitLanes,
  0.22f,0.28f,0.34f, 0.72f,0.48f,0.22f, 0.92f,0.62f,0.24f,
  "cue_steam_vent_hiss","A pressure main walls the south half into west and east lanes and valve pillars stand beside the crossing; vents fire on one side at a time, so the party crosses through the open north floor or hugs a valve.",
  4,{{{ 0.00f, 0.45f, 2.60f, 0.30f, 0.45f, 1.40f, 0.45f, 0.48f, 0.52f, true},
      {-2.20f, 0.60f, 0.30f, 0.35f, 0.60f, 0.35f, 0.72f, 0.44f, 0.20f, false},
      { 2.20f, 0.60f, 0.30f, 0.35f, 0.60f, 0.35f, 0.72f, 0.44f, 0.20f, false},
      { 0.00f, 0.03f,-1.00f, 6.20f, 0.03f, 0.12f, 0.45f, 0.48f, 0.52f, true}}}},
 {BossId::CensusHen,"Downtown Records Hall",ArenaShape::QueueHall,
  0.34f,0.31f,0.27f, 0.58f,0.22f,0.18f, 0.90f,0.26f,0.22f,
  "cue_audit_stamp_bell","Queue rails run the length of the hall; ticket booths at the lane ends and stamp desks on the flanks are the cover when an audit sweeps a lane.",
  4,{{{-1.80f, 0.55f, 3.70f, 0.50f, 0.55f, 0.50f, 0.48f, 0.34f, 0.22f, true},
      { 1.80f, 0.55f, 3.70f, 0.50f, 0.55f, 0.50f, 0.48f, 0.34f, 0.22f, true},
      { 5.90f, 0.45f,-3.10f, 0.50f, 0.45f, 0.40f, 0.36f, 0.32f, 0.28f, false},
      {-5.90f, 0.45f, 0.40f, 0.50f, 0.45f, 0.40f, 0.36f, 0.32f, 0.28f, false}}}},
 {BossId::Glassbeak,"Common Glass Conservatory",ArenaShape::PrismConservatory,
  0.26f,0.38f,0.36f, 0.76f,0.92f,0.96f, 0.96f,0.94f,0.62f,
  "cue_prism_chime","A solid central prism splits sight lines; two glass panes on the north flanks are the shelter when a quadrant shatters.",
  4,{{{ 0.00f, 0.95f, 0.60f, 0.50f, 0.95f, 0.50f, 0.72f, 0.92f, 0.98f, false},
      {-4.20f, 0.70f,-2.20f, 0.80f, 0.70f, 0.15f, 0.64f, 0.84f, 0.88f, true},
      { 4.20f, 0.70f,-2.20f, 0.80f, 0.70f, 0.15f, 0.64f, 0.84f, 0.88f, true},
      { 0.00f, 0.03f, 2.80f, 4.40f, 0.03f, 0.35f, 0.20f, 0.28f, 0.30f, true}}}},
 {BossId::RailConductor,"Union Station Platforms",ArenaShape::ParallelPlatforms,
  0.25f,0.25f,0.28f, 0.88f,0.72f,0.22f, 0.95f,0.55f,0.16f,
  "cue_station_whistle","Platform-edge barriers guard the west end of the north platform and the east end of the south platform, so the track sweep is crossed in the open middle or around a barrier end.",
  4,{{{ 0.00f, 0.06f,-3.20f, 6.80f, 0.06f, 1.10f, 0.42f, 0.40f, 0.38f, true},
      { 0.00f, 0.06f, 3.20f, 6.80f, 0.06f, 1.10f, 0.42f, 0.40f, 0.38f, true},
      {-4.80f, 0.40f,-1.50f, 1.20f, 0.40f, 0.15f, 0.85f, 0.68f, 0.24f, true},
      { 4.60f, 0.40f, 1.15f, 1.00f, 0.40f, 0.15f, 0.85f, 0.68f, 0.24f, true}}}},
 {BossId::BrineMatriarch,"Quinsigamond Regatta Shallows",ArenaShape::IslandCourse,
  0.18f,0.40f,0.56f, 0.56f,0.42f,0.28f, 0.36f,0.82f,0.95f,
  "cue_regatta_horn","Two moored boats split the shallows into a narrow middle channel and outer routes; hugging a hull holds you against the current.",
  4,{{{-4.20f, 0.08f, 0.00f, 1.60f, 0.08f, 2.20f, 0.54f, 0.40f, 0.26f, true},
      { 4.20f, 0.08f, 0.00f, 1.60f, 0.08f, 2.20f, 0.54f, 0.40f, 0.26f, true},
      {-2.10f, 0.35f, 0.00f, 1.20f, 0.35f, 0.35f, 0.62f, 0.48f, 0.32f, false},
      { 2.10f, 0.35f, 0.00f, 1.20f, 0.35f, 0.35f, 0.62f, 0.48f, 0.32f, false}}}},
 {BossId::ChalkComb,"Clark Chalk Lecture Hall",ArenaShape::SteppedGeometry,
  0.18f,0.26f,0.22f, 0.92f,0.92f,0.86f, 0.96f,0.84f,0.36f,
  "cue_chalk_snap","Three raised proof steps form a triangle around the middle with three gaps between them; the gaps are the routes, the steps are cover.",
  4,{{{ 0.00f, 0.03f, 0.00f, 3.60f, 0.03f, 0.12f, 0.92f, 0.92f, 0.86f, true},
      {-2.60f, 0.30f, 1.60f, 0.90f, 0.30f, 0.90f, 0.32f, 0.38f, 0.34f, false},
      { 2.60f, 0.30f, 1.60f, 0.90f, 0.30f, 0.90f, 0.32f, 0.38f, 0.34f, false},
      { 0.00f, 0.30f, 0.20f, 0.90f, 0.30f, 0.60f, 0.32f, 0.38f, 0.34f, false}}}},
 {BossId::LatticeBantam,"WPI Machine Shop",ArenaShape::GantryShop,
  0.26f,0.28f,0.30f, 0.86f,0.58f,0.18f, 0.94f,0.46f,0.16f,
  "cue_gantry_clang","Bay walls and a crate stack split the south floor into four loading bays; the gantry posts wall the flanks, so fights happen in the open north floor or in a bay.",
  4,{{{-2.40f, 0.50f, 2.60f, 0.20f, 0.50f, 1.20f, 0.78f, 0.52f, 0.16f, false},
      { 2.40f, 0.50f, 2.60f, 0.20f, 0.50f, 1.20f, 0.78f, 0.52f, 0.16f, false},
      { 0.00f, 0.45f, 3.40f, 0.50f, 0.45f, 0.50f, 0.62f, 0.46f, 0.20f, false},
      { 0.00f, 0.03f,-2.20f, 5.40f, 0.03f, 0.25f, 0.88f, 0.72f, 0.18f, true}}}},
 {BossId::BlizzardBroody,"Elm Park Snowfield",ArenaShape::ShelteredSnowfield,
  0.76f,0.82f,0.88f, 0.78f,0.18f,0.16f, 0.32f,0.68f,0.96f,
  "cue_wind_gust","Snowdrift walls stand on the ice patch at opposite corners and windbreak shelters line the flanks; the gusts push you across the ice unless you hold a lee.",
  4,{{{ 0.00f, 0.45f,-3.60f, 2.40f, 0.25f, 0.65f, 0.78f, 0.18f, 0.16f, true},
      {-3.20f, 0.45f, 1.60f, 0.25f, 0.45f, 0.90f, 0.86f, 0.90f, 0.94f, false},
      { 3.20f, 0.45f,-1.60f, 0.25f, 0.45f, 0.90f, 0.86f, 0.90f, 0.94f, false},
      { 0.00f, 0.02f, 0.00f, 2.60f, 0.02f, 2.00f, 0.58f, 0.82f, 0.96f, true}}}},
 {BossId::OrchardHen,"Green Hill Orchard Clearing",ArenaShape::OrchardRows,
  0.26f,0.42f,0.22f, 0.78f,0.42f,0.18f, 0.90f,0.32f,0.20f,
  "cue_root_rustle","Two orchard trees and a packing shed stand in the middle among curved crate rows; lanes bend around them and the row ends are the flank exits.",
  4,{{{-2.60f, 0.65f, 0.60f, 0.45f, 0.65f, 0.45f, 0.22f, 0.48f, 0.20f, false},
      { 2.60f, 0.65f,-0.40f, 0.45f, 0.65f, 0.45f, 0.22f, 0.48f, 0.20f, false},
      { 0.00f, 0.60f, 0.90f, 1.00f, 0.60f, 0.35f, 0.76f, 0.30f, 0.18f, false},
      { 0.00f, 0.03f,-1.00f, 5.60f, 0.03f, 0.20f, 0.62f, 0.46f, 0.22f, true}}}},
 {BossId::ChimneyRooster,"Vernon Hill Chimneyworks",ArenaShape::ChimneyFlues,
  0.28f,0.22f,0.20f, 0.68f,0.28f,0.18f, 0.96f,0.48f,0.14f,
  "cue_flue_draft","Staggered bay walls on each flank make still-air pockets out of the flue drafts; the long lanes between the stacks are where the soot runs.",
  4,{{{-4.60f, 0.60f, 0.40f, 0.20f, 0.60f, 0.70f, 0.62f, 0.24f, 0.18f, false},
      { 4.60f, 0.60f,-0.40f, 0.20f, 0.60f, 0.70f, 0.62f, 0.24f, 0.18f, false},
      { 0.00f, 0.03f, 0.00f, 6.20f, 0.03f, 0.40f, 0.20f, 0.18f, 0.18f, true},
      { 0.00f, 0.03f, 2.80f, 3.80f, 0.03f, 0.35f, 0.88f, 0.44f, 0.16f, true}}}},
 {BossId::Bellringer,"Holy Cross Bell Chamber",ArenaShape::CircularSectors,
  0.34f,0.32f,0.36f, 0.84f,0.70f,0.30f, 0.94f,0.82f,0.36f,
  "cue_bell_toll","Three short sector walls divide the round floor into sectors between the arch posts; a sonic ring is dodged by putting a wall between you and the bell.",
  4,{{{ 0.00f, 0.03f, 0.00f, 0.60f, 0.03f, 0.60f, 0.86f, 0.72f, 0.28f, true},
      { 0.00f, 0.50f, 3.40f, 0.15f, 0.50f, 0.90f, 0.62f, 0.58f, 0.64f, false},
      {-3.00f, 0.50f,-1.50f, 0.60f, 0.50f, 0.15f, 0.62f, 0.58f, 0.64f, false},
      { 3.00f, 0.50f,-1.50f, 0.60f, 0.50f, 0.15f, 0.62f, 0.58f, 0.64f, false}}}},
 {BossId::ArchivistChick,"Downtown Library Stacks",ArenaShape::StackMaze,
  0.32f,0.27f,0.22f, 0.64f,0.44f,0.24f, 0.88f,0.68f,0.32f,
  "cue_page_turn_echo","An open reading room in the middle, side stack walls and two south aisle shelves; the aisle mouths are the chokepoints and the shelves are cover from the sweeps.",
  4,{{{-2.00f, 0.95f, 3.00f, 0.25f, 0.95f, 1.10f, 0.52f, 0.34f, 0.20f, false},
      { 2.00f, 0.95f, 3.00f, 0.25f, 0.95f, 1.10f, 0.52f, 0.34f, 0.20f, false},
      { 0.00f, 0.03f, 0.00f, 2.80f, 0.03f, 2.20f, 0.42f, 0.36f, 0.28f, true},
      { 0.00f, 0.03f,-2.80f, 5.20f, 0.03f, 0.25f, 0.84f, 0.66f, 0.30f, true}}}},
 {BossId::BrothBroker,"Shrewsbury Trading Floor",ArenaShape::TradingPits,
  0.24f,0.26f,0.30f, 0.24f,0.78f,0.44f, 0.94f,0.30f,0.24f,
  "cue_market_bell","The trading pit is railed on its north and south sides, so it is entered only from east and west; the ticker stands ring it as cover.",
  4,{{{ 0.00f, 0.04f, 0.00f, 3.20f, 0.04f, 2.40f, 0.18f, 0.32f, 0.28f, true},
      { 0.00f, 1.50f,-5.00f, 5.60f, 0.35f, 0.20f, 0.22f, 0.78f, 0.44f, false},
      { 0.00f, 0.40f,-0.80f, 1.40f, 0.40f, 0.12f, 0.44f, 0.40f, 0.36f, false},
      { 0.00f, 0.40f, 1.30f, 1.40f, 0.40f, 0.12f, 0.44f, 0.40f, 0.36f, false}}}},
 {BossId::LanternFowl,"Lincoln Square Lantern House",ArenaShape::LanternAlcoves,
  0.18f,0.17f,0.22f, 0.98f,0.74f,0.26f, 0.98f,0.84f,0.38f,
  "cue_lantern_flare","Two alcove walls split the dark room into a lit middle and two side alcoves; outlined paths and lantern posts keep every route readable by shape.",
  4,{{{-3.60f, 0.50f, 0.00f, 0.15f, 0.50f, 1.00f, 0.98f, 0.74f, 0.26f, false},
      { 3.60f, 0.50f, 0.00f, 0.15f, 0.50f, 1.00f, 0.98f, 0.74f, 0.26f, false},
      { 0.00f, 0.03f, 0.00f, 5.60f, 0.03f, 0.24f, 0.86f, 0.64f, 0.24f, true},
      { 0.00f, 0.03f, 0.00f, 0.24f, 0.03f, 4.00f, 0.86f, 0.64f, 0.24f, true}}}},
 {BossId::GoldenChicken,"Worcester Public Market Ceremonial Arena",ArenaShape::CeremonialMarket,
  0.27f,0.25f,0.24f, 0.96f,0.76f,0.20f, 0.98f,0.48f,0.16f,
  "cue_golden_crow","Ceremonial Market floor with distinct phase lighting and counter racks.",
  4,{{{  0.0f,0.03f, 0.0f, 3.80f,0.03f,3.00f,0.44f,0.34f,0.20f, true},
      { -5.8f,0.75f,-4.2f, 0.45f,0.75f,0.45f,0.94f,0.74f,0.22f, false},
      {  5.8f,0.75f,-4.2f, 0.45f,0.75f,0.45f,0.94f,0.74f,0.22f, false},
      {  0.0f,0.55f,-5.2f, 3.00f,0.55f,0.55f,0.62f,0.36f,0.20f, false}}}},
 {BossId::ChashuEmperor,"Shrewsbury Braising Hall",ArenaShape::ConcentricRing,
  0.34f,0.24f,0.20f, 0.86f,0.46f,0.22f, 0.96f,0.36f,0.18f,
  "cue_braise_sizzle","Four braising-ring arcs circle the middle with gaps at north, south, east and west; the rolling roast is escaped through a gap, never through the ring.",
  4,{{{-2.20f, 0.40f,-2.60f, 0.80f, 0.40f, 0.20f, 0.50f, 0.30f, 0.22f, false},
      { 2.20f, 0.40f,-2.60f, 0.80f, 0.40f, 0.20f, 0.50f, 0.30f, 0.22f, false},
      {-2.20f, 0.40f, 2.80f, 0.80f, 0.40f, 0.20f, 0.50f, 0.30f, 0.22f, false},
      { 2.20f, 0.40f, 2.80f, 0.80f, 0.40f, 0.20f, 0.50f, 0.30f, 0.22f, false}}}},
 {BossId::TonkotsuTitan,"Underground Broth Lab",ArenaShape::TankRoom,
  0.22f,0.26f,0.28f, 0.86f,0.88f,0.82f, 0.92f,0.76f,0.32f,
  "cue_vessel_pulse","A central collagen vessel blocks the middle, ringed by tank rows north and south and inspection stations on the flanks; the pressure moves station to station around the vessel.",
  4,{{{ 0.00f, 0.70f, 0.90f, 0.80f, 0.70f, 0.60f, 0.76f, 0.78f, 0.74f, false},
      {-5.60f, 0.55f, 0.20f, 0.45f, 0.55f, 0.60f, 0.44f, 0.54f, 0.58f, true},
      { 5.60f, 0.55f, 0.20f, 0.45f, 0.55f, 0.60f, 0.44f, 0.54f, 0.58f, true},
      { 0.00f, 0.03f, 2.20f, 4.40f, 0.03f, 0.20f, 0.84f, 0.86f, 0.78f, true}}}},
 {BossId::TruffleTyrant,"Luxury Truffle Tasting Room",ArenaShape::TastingCorridors,
  0.26f,0.20f,0.24f, 0.82f,0.68f,0.38f, 0.72f,0.34f,0.64f,
  "cue_cloche_lift","Corridor dividers wall the formal tasting centre off from the outer service corridors; the corridors are the escape routes when a sweep fires.",
  4,{{{ 0.00f, 0.03f, 0.00f, 1.60f, 0.03f, 2.00f, 0.42f, 0.24f, 0.30f, true},
      {-2.00f, 0.45f, 0.00f, 0.15f, 0.45f, 1.20f, 0.78f, 0.66f, 0.38f, false},
      { 2.00f, 0.45f, 0.00f, 0.15f, 0.45f, 1.20f, 0.78f, 0.66f, 0.38f, false},
      { 0.00f, 0.03f, 4.20f, 5.20f, 0.03f, 0.24f, 0.82f, 0.68f, 0.38f, true}}}},
 {BossId::SusanoChicken,"The Hidden Fifth Bowl Arena",ArenaShape::ShiftingEndgame,
  0.14f,0.14f,0.18f, 0.92f,0.84f,0.56f, 0.96f,0.26f,0.30f,
  "cue_susano_resonance","Four stage pillars stand at the side walls of the spare space as the only cover; with five rings on the floor the room keeps the count.",
  4,{{{-5.20f, 1.00f,-1.60f, 0.30f, 1.00f, 0.30f, 0.88f, 0.78f, 0.48f, false},
      { 5.20f, 1.00f,-1.60f, 0.30f, 1.00f, 0.30f, 0.88f, 0.78f, 0.48f, false},
      {-5.20f, 1.00f, 2.40f, 0.30f, 1.00f, 0.30f, 0.88f, 0.78f, 0.48f, false},
      { 5.20f, 1.00f, 2.40f, 0.30f, 1.00f, 0.30f, 0.88f, 0.78f, 0.48f, false}}}},
}};
inline const BossArenaSpec& bossArenaSpec(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return kBossArenaSpecs[static_cast<std::size_t>(BossId::GoldenChicken)];
 return kBossArenaSpecs[static_cast<std::size_t>(idx)];
}
} // namespace ramen
