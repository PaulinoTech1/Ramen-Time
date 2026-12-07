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
  "cue_steam_vent_hiss","Staggered steam vents create predictable crossing windows along wet service lanes.",
  4,{{{ -4.5f,0.35f,-2.2f, 0.55f,0.35f,1.4f, 0.45f,0.48f,0.52f, true},
      {  4.5f,0.35f,-2.2f, 0.55f,0.35f,1.4f, 0.45f,0.48f,0.52f, true},
      { -4.5f,0.35f, 2.2f, 0.55f,0.35f,1.4f, 0.72f,0.44f,0.20f, false},
      {  4.5f,0.35f, 2.2f, 0.55f,0.35f,1.4f, 0.72f,0.44f,0.20f, false}}}},
 {BossId::CensusHen,"Downtown Records Hall",ArenaShape::QueueHall,
  0.34f,0.31f,0.27f, 0.58f,0.22f,0.18f, 0.90f,0.26f,0.22f,
  "cue_audit_stamp_bell","Ledger counters split the hall into crisp short queue lanes.",
  4,{{{ -3.4f,0.55f,-1.8f, 0.35f,0.55f,2.1f, 0.48f,0.34f,0.22f, true},
      {  3.4f,0.55f,-1.8f, 0.35f,0.55f,2.1f, 0.48f,0.34f,0.22f, true},
      {  0.0f,1.40f,-5.2f, 5.20f,1.40f,0.25f,0.36f,0.32f,0.28f, false},
      {  0.0f,0.04f, 0.0f, 2.60f,0.04f,0.22f,0.82f,0.68f,0.32f, true}}}},
 {BossId::Glassbeak,"Common Glass Conservatory",ArenaShape::PrismConservatory,
  0.26f,0.38f,0.36f, 0.76f,0.92f,0.96f, 0.96f,0.94f,0.62f,
  "cue_prism_chime","Angular walkways circle the central prism; silhouettes stay high-contrast.",
  4,{{{  0.0f,0.95f, 0.0f, 0.65f,0.95f,0.65f, 0.72f,0.92f,0.98f, false},
      { -5.2f,1.10f,-3.8f, 0.25f,1.10f,1.2f, 0.64f,0.84f,0.88f, true},
      {  5.2f,1.10f,-3.8f, 0.25f,1.10f,1.2f, 0.64f,0.84f,0.88f, true},
      {  0.0f,0.03f, 2.8f, 4.40f,0.03f,0.35f,0.20f,0.28f,0.30f, true}}}},
 {BossId::RailConductor,"Union Station Platforms",ArenaShape::ParallelPlatforms,
  0.25f,0.25f,0.28f, 0.88f,0.72f,0.22f, 0.95f,0.55f,0.16f,
  "cue_station_whistle","Parallel platforms and crossing bridges telegraph track sweeps in advance.",
  4,{{{  0.0f,0.06f,-3.2f, 6.80f,0.06f,1.1f, 0.42f,0.40f,0.38f, true},
      {  0.0f,0.06f, 3.2f, 6.80f,0.06f,1.1f, 0.42f,0.40f,0.38f, true},
      { -2.8f,0.08f, 0.0f, 0.85f,0.08f,2.0f, 0.85f,0.68f,0.24f, true},
      {  2.8f,0.08f, 0.0f, 0.85f,0.08f,2.0f, 0.85f,0.68f,0.24f, true}}}},
 {BossId::BrineMatriarch,"Quinsigamond Regatta Shallows",ArenaShape::IslandCourse,
  0.18f,0.40f,0.56f, 0.56f,0.42f,0.28f, 0.36f,0.82f,0.95f,
  "cue_regatta_horn","Linked wooden docks and floating islands offer outer routes around water currents.",
  4,{{{ -4.2f,0.08f, 0.0f, 1.60f,0.08f,2.2f, 0.54f,0.40f,0.26f, true},
      {  4.2f,0.08f, 0.0f, 1.60f,0.08f,2.2f, 0.54f,0.40f,0.26f, true},
      {  0.0f,0.08f,-2.6f, 2.40f,0.08f,0.7f, 0.62f,0.48f,0.32f, true},
      {  0.0f,0.08f, 2.6f, 2.40f,0.08f,0.7f, 0.62f,0.48f,0.32f, true}}}},
 {BossId::ChalkComb,"Clark Chalk Lecture Hall",ArenaShape::SteppedGeometry,
  0.18f,0.26f,0.22f, 0.92f,0.92f,0.86f, 0.96f,0.84f,0.36f,
  "cue_chalk_snap","Stepped geometry diagrams mark safe triangles before each proof strikes.",
  4,{{{  0.0f,0.03f, 0.0f, 3.60f,0.03f,0.12f,0.92f,0.92f,0.86f, true},
      {  0.0f,0.03f, 0.0f, 0.12f,0.03f,3.20f,0.92f,0.92f,0.86f, true},
      { -5.0f,0.28f,-3.6f, 1.40f,0.28f,0.65f,0.32f,0.38f,0.34f, false},
      {  5.0f,0.28f,-3.6f, 1.40f,0.28f,0.65f,0.32f,0.38f,0.34f, false}}}},
 {BossId::LatticeBantam,"WPI Machine Shop",ArenaShape::GantryShop,
  0.26f,0.28f,0.30f, 0.86f,0.58f,0.18f, 0.94f,0.46f,0.16f,
  "cue_gantry_clang","Loading bays and overhead gantries alternate the active safe lane.",
  4,{{{ -4.8f,1.50f, 0.0f, 0.35f,1.50f,0.35f,0.78f,0.52f,0.16f, false},
      {  4.8f,1.50f, 0.0f, 0.35f,1.50f,0.35f,0.78f,0.52f,0.16f, false},
      {  0.0f,0.03f,-2.2f, 5.40f,0.03f,0.25f,0.88f,0.72f,0.18f, true},
      {  0.0f,0.03f, 2.2f, 5.40f,0.03f,0.25f,0.88f,0.72f,0.18f, true}}}},
 {BossId::BlizzardBroody,"Elm Park Snowfield",ArenaShape::ShelteredSnowfield,
  0.76f,0.82f,0.88f, 0.78f,0.18f,0.16f, 0.32f,0.68f,0.96f,
  "cue_wind_gust","Red Elm Park footbridges and windbreak shelters frame slick ice lanes.",
  4,{{{  0.0f,0.45f,-3.6f, 2.40f,0.25f,0.65f,0.78f,0.18f,0.16f, true},
      { -4.6f,0.70f, 0.4f, 0.40f,0.70f,1.50f,0.48f,0.34f,0.24f, false},
      {  4.6f,0.70f, 0.4f, 0.40f,0.70f,1.50f,0.48f,0.34f,0.24f, false},
      {  0.0f,0.02f, 1.4f, 3.00f,0.02f,1.40f,0.58f,0.82f,0.96f, true}}}},
 {BossId::OrchardHen,"Green Hill Orchard Clearing",ArenaShape::OrchardRows,
  0.26f,0.42f,0.22f, 0.78f,0.42f,0.18f, 0.90f,0.32f,0.20f,
  "cue_root_rustle","Curved orchard rows and the packing shed open clean flank exits.",
  4,{{{ -4.4f,0.65f,-2.4f, 0.65f,0.65f,0.65f,0.22f,0.48f,0.20f, false},
      {  4.4f,0.65f,-2.4f, 0.65f,0.65f,0.65f,0.22f,0.48f,0.20f, false},
      { -4.4f,0.65f, 2.4f, 0.65f,0.65f,0.65f,0.76f,0.30f,0.18f, false},
      {  4.4f,0.65f, 2.4f, 0.65f,0.65f,0.65f,0.76f,0.30f,0.18f, false}}}},
 {BossId::ChimneyRooster,"Vernon Hill Chimneyworks",ArenaShape::ChimneyFlues,
  0.28f,0.22f,0.20f, 0.68f,0.28f,0.18f, 0.96f,0.48f,0.14f,
  "cue_flue_draft","Long brick flues and short side bays advertise soot draft lanes.",
  4,{{{ -3.8f,0.90f,-2.8f, 0.55f,0.90f,0.55f,0.62f,0.24f,0.18f, false},
      {  3.8f,0.90f,-2.8f, 0.55f,0.90f,0.55f,0.62f,0.24f,0.18f, false},
      {  0.0f,0.03f, 0.0f, 6.20f,0.03f,0.40f,0.20f,0.18f,0.18f, true},
      {  0.0f,0.03f, 2.8f, 3.80f,0.03f,0.35f,0.88f,0.44f,0.16f, true}}}},
 {BossId::Bellringer,"Holy Cross Bell Chamber",ArenaShape::CircularSectors,
  0.34f,0.32f,0.36f, 0.84f,0.70f,0.30f, 0.94f,0.82f,0.36f,
  "cue_bell_toll","Circular floor sectors telegraph expanding sonic rings from the center.",
  4,{{{  0.0f,0.03f, 0.0f, 0.60f,0.03f,0.60f,0.86f,0.72f,0.28f, true},
      {  0.0f,0.03f, 0.0f, 4.80f,0.03f,0.10f,0.62f,0.58f,0.64f, true},
      {  0.0f,0.03f, 0.0f, 0.10f,0.03f,4.20f,0.62f,0.58f,0.64f, true},
      {  0.0f,1.25f,-4.8f, 1.10f,1.25f,0.55f,0.78f,0.62f,0.24f, false}}}},
 {BossId::ArchivistChick,"Downtown Library Stacks",ArenaShape::StackMaze,
  0.32f,0.27f,0.22f, 0.64f,0.44f,0.24f, 0.88f,0.68f,0.32f,
  "cue_page_turn_echo","Wide central reading room framed by marked stack aisles.",
  4,{{{ -4.8f,0.95f,-2.0f, 0.35f,0.95f,2.2f, 0.52f,0.34f,0.20f, false},
      {  4.8f,0.95f,-2.0f, 0.35f,0.95f,2.2f, 0.52f,0.34f,0.20f, false},
      {  0.0f,0.03f, 0.0f, 2.80f,0.03f,2.20f,0.42f,0.36f,0.28f, true},
      {  0.0f,0.03f, 3.2f, 5.20f,0.03f,0.25f,0.84f,0.66f,0.30f, true}}}},
 {BossId::BrothBroker,"Shrewsbury Trading Floor",ArenaShape::TradingPits,
  0.24f,0.26f,0.30f, 0.24f,0.78f,0.44f, 0.94f,0.30f,0.24f,
  "cue_market_bell","Octagonal trading pit floor with outer service aisles and ticker cues.",
  4,{{{  0.0f,0.04f, 0.0f, 3.20f,0.04f,2.40f,0.18f,0.32f,0.28f, true},
      {  0.0f,1.50f,-5.0f, 5.60f,0.35f,0.20f,0.22f,0.78f,0.44f, false},
      { -5.2f,0.45f, 1.8f, 0.45f,0.45f,1.40f,0.44f,0.40f,0.36f, false},
      {  5.2f,0.45f, 1.8f, 0.45f,0.45f,1.40f,0.44f,0.40f,0.36f, false}}}},
 {BossId::LanternFowl,"Lincoln Square Lantern House",ArenaShape::LanternAlcoves,
  0.18f,0.17f,0.22f, 0.98f,0.74f,0.26f, 0.98f,0.84f,0.38f,
  "cue_lantern_flare","Warm glowing alcoves and outlined walkways preserve routes in dark phases.",
  4,{{{ -4.4f,1.10f,-3.0f, 0.30f,0.30f,0.30f,0.98f,0.74f,0.26f, false},
      {  4.4f,1.10f,-3.0f, 0.30f,0.30f,0.30f,0.98f,0.74f,0.26f, false},
      {  0.0f,0.03f, 0.0f, 5.60f,0.03f,0.24f,0.86f,0.64f,0.24f, true},
      {  0.0f,0.03f, 0.0f, 0.24f,0.03f,4.00f,0.86f,0.64f,0.24f, true}}}},
 {BossId::GoldenChicken,"Worcester Public Market Ceremonial Arena",ArenaShape::CeremonialMarket,
  0.27f,0.25f,0.24f, 0.96f,0.76f,0.20f, 0.98f,0.48f,0.16f,
  "cue_golden_crow","Ceremonial Market floor with distinct phase lighting and counter racks.",
  4,{{{  0.0f,0.03f, 0.0f, 3.80f,0.03f,3.00f,0.44f,0.34f,0.20f, true},
      { -5.8f,0.75f,-4.2f, 0.45f,0.75f,0.45f,0.94f,0.74f,0.22f, false},
      {  5.8f,0.75f,-4.2f, 0.45f,0.75f,0.45f,0.94f,0.74f,0.22f, false},
      {  0.0f,0.55f,-5.2f, 3.00f,0.55f,0.55f,0.62f,0.36f,0.20f, false}}}},
 {BossId::ChashuEmperor,"Shrewsbury Braising Hall",ArenaShape::ConcentricRing,
  0.34f,0.24f,0.20f, 0.86f,0.46f,0.22f, 0.96f,0.36f,0.18f,
  "cue_braise_sizzle","Broad central ring with outer workstations and lateral rolling escape gaps.",
  4,{{{  0.0f,0.03f, 0.0f, 3.40f,0.03f,2.60f,0.50f,0.30f,0.22f, true},
      { -5.4f,0.55f, 0.0f, 0.55f,0.55f,1.80f,0.62f,0.38f,0.24f, false},
      {  5.4f,0.55f, 0.0f, 0.55f,0.55f,1.80f,0.62f,0.38f,0.24f, false},
      {  0.0f,0.03f, 3.4f, 4.80f,0.03f,0.25f,0.86f,0.56f,0.24f, true}}}},
 {BossId::TonkotsuTitan,"Underground Broth Lab",ArenaShape::TankRoom,
  0.22f,0.26f,0.28f, 0.86f,0.88f,0.82f, 0.92f,0.76f,0.32f,
  "cue_vessel_pulse","Clinical tank room where pressure visibly shifts between inspection stations.",
  4,{{{  0.0f,0.85f,-3.8f, 1.30f,0.85f,1.00f,0.76f,0.78f,0.74f, false},
      { -4.8f,0.55f,-1.0f, 0.55f,0.55f,0.85f,0.44f,0.54f,0.58f, true},
      {  4.8f,0.55f,-1.0f, 0.55f,0.55f,0.85f,0.44f,0.54f,0.58f, true},
      {  0.0f,0.03f, 1.6f, 4.40f,0.03f,0.24f,0.84f,0.86f,0.78f, true}}}},
 {BossId::TruffleTyrant,"Luxury Truffle Tasting Room",ArenaShape::TastingCorridors,
  0.26f,0.20f,0.24f, 0.82f,0.68f,0.38f, 0.72f,0.34f,0.64f,
  "cue_cloche_lift","Formal tasting center ringed by service corridors and plating stations.",
  4,{{{  0.0f,0.03f, 0.0f, 2.80f,0.03f,2.00f,0.42f,0.24f,0.30f, true},
      { -5.0f,0.50f, 2.2f, 0.80f,0.50f,0.50f,0.78f,0.66f,0.38f, false},
      {  5.0f,0.50f, 2.2f, 0.80f,0.50f,0.50f,0.78f,0.66f,0.38f, false},
      {  0.0f,0.03f,-3.0f, 5.20f,0.03f,0.24f,0.82f,0.68f,0.38f, true}}}},
 {BossId::SusanoChicken,"The Hidden Fifth Bowl Arena",ArenaShape::ShiftingEndgame,
  0.14f,0.14f,0.18f, 0.92f,0.84f,0.56f, 0.96f,0.26f,0.30f,
  "cue_susano_resonance","Spare reconfiguring endgame space with crisp range rings and focus.",
  4,{{{  0.0f,0.03f, 0.0f, 4.60f,0.03f,0.12f,0.92f,0.84f,0.56f, true},
      {  0.0f,0.03f, 0.0f, 0.12f,0.03f,3.80f,0.92f,0.84f,0.56f, true},
      { -5.4f,1.40f,-4.2f, 0.25f,1.40f,0.25f,0.88f,0.78f,0.48f, false},
      {  5.4f,1.40f,-4.2f, 0.25f,1.40f,0.25f,0.88f,0.78f,0.48f, false}}}},
}};
inline const BossArenaSpec& bossArenaSpec(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return kBossArenaSpecs[static_cast<std::size_t>(BossId::GoldenChicken)];
 return kBossArenaSpecs[static_cast<std::size_t>(idx)];
}
} // namespace ramen
