// Walk-up speaker wiring (Feel Alive A11): positions, unified access,
// looks, and transient line rotation for the 38 authored speakers in
// area_dialogue.h (21, b03) and area_dialogue_more.h (17). Before this
// header the speakers were plain data with no positions, no routing
// branch, no prompt, and no draw call: 7 areas had no walk-up dialogue
// at all. This header wires them using only the existing frameworks:
// the Session interact routing loop (one branch, after roster talk),
// the guide prompt helpers, and buildNpcModel for drawing.
//
// WALK-UP ONLY, NOT PERSISTED. Talking to a speaker changes nothing
// that survives Continue: no familiarity, no trust, no event flags, no
// memory record, no save record. Line rotation lives in WalkupState,
// a transient Session member. The roster route with persistence needs
// an RTNPC v3 migration and stays gated on Boss's word; nothing here
// assumes it. The five renamed speakers (Fern, Marco, Selma, Kit,
// Vera) fix name collisions that only matter now the speakers are
// visible: the old names collided with a player template (June, Theo),
// a chat speaker (Tess), or a same-area Southbridge local (Eddie,
// Rosa). The speakers were never visible before this wiring, so the
// renames fix unshipped content, not canon.
//
// PLACEMENT RULE. Every spot is more than 2.0 from every boss trigger,
// landmark, plaque, egg, gate, roster NPC, Southbridge local, and chat
// spot in its area, more than 2.0 from every other speaker in its
// area, clear of the Market counter, clear of Technocopia furniture,
// and more than 2.0 from the pedestrian last-resort spawn (-2.5,-2.5)
// so the pedestrian keep-out extension never invalidates a crowd.
// Positions are pinned against the LIVE trigger code (not copied
// constants) in tests/walkup_speakers_tests.cpp. A player standing at
// a speaker is outside every higher-priority trigger, so the press
// talks; in a lens overlap the higher branch wins by routing order.
// Do not move a spot without re-running that test.
//
// Index order is the authored order: indices 0..20 are kAreaSpeakers
// in table order, indices 21..37 are kAreaSpeakersMore in table
// order. The spot table must stay in the same order; validWalkupSpeakers
// cross-checks every spot area against its speaker's area.
#pragma once
#include <array>
#include <cmath>
#include "area_dialogue.h"
#include "area_dialogue_more.h"
#include "npc_models.h"
namespace ramen {
struct WalkupSpot { AreaId area; float x; float z; };
inline constexpr std::array<WalkupSpot,38> kWalkupSpots{{
 // Worcester Common (b03): Ruth by the fountain oval, Marcus and Fern
 // on the west edge by City Hall, Iris and Owen on the east edge.
 {AreaId::WorcesterCommon,3.5f,-0.5f},   // Ruth
 {AreaId::WorcesterCommon,-6.5f,3.5f},   // Marcus
 {AreaId::WorcesterCommon,-6.5f,-3.5f},  // Fern
 // Portland Street (b03): Sal mid-street, Denise on the station
 // approach, Walt by the platform end.
 {AreaId::PortlandStreet,-3.5f,0.f},     // Sal
 {AreaId::PortlandStreet,0.f,-3.5f},     // Denise
 {AreaId::PortlandStreet,6.5f,3.5f},     // Walt
 // Southbridge Street (b03): Carla by the diner end, Marco and Selma
 // on the tower side, Nina by Betty's end, Cole mid-street.
 {AreaId::SouthbridgeStreet,-6.5f,-3.5f},// Carla
 {AreaId::SouthbridgeStreet,6.5f,3.5f},  // Marco
 {AreaId::SouthbridgeStreet,-6.5f,3.5f}, // Selma
 // Quinsigamond Lake (b03): Tom on the buoy-lane end, Grace and Henry
 // on the western shore, Willa and Ezra mid-shore.
 {AreaId::QuinsigamondLake,6.5f,-3.5f},  // Tom
 {AreaId::QuinsigamondLake,-6.5f,3.5f},  // Grace
 {AreaId::QuinsigamondLake,-6.5f,-3.5f}, // Henry
 // Technocopia lobby (b03): Sam at the reception table, the rest at
 // the corners, clear of the exit, the elevator, and the furniture.
 {AreaId::TechnocopiaLobby,0.f,-1.5f},   // Sam
 {AreaId::TechnocopiaLobby,6.5f,-3.5f},  // Nadia
 {AreaId::TechnocopiaLobby,-6.5f,-3.5f}, // Leo
 // Technocopia floor 6 (b03): one speaker at each bench front.
 {AreaId::TechnocopiaResearch,-6.f,-2.f},// Farah (electronics)
 {AreaId::TechnocopiaResearch,-3.f,-2.f},// Gus (fabrication)
 {AreaId::TechnocopiaResearch,3.f,-2.f}, // Kit (broth bench)
 // Norwich Street (b03): Ada by the marker, the rest at the corners.
 {AreaId::NorwichStreet,2.f,-3.5f},      // Ada
 {AreaId::NorwichStreet,-6.5f,3.5f},     // Frank
 {AreaId::NorwichStreet,6.5f,-3.5f},     // Molly
 // Worcester Common (more): Iris and Owen on the east edge.
 {AreaId::WorcesterCommon,6.5f,-3.5f},   // Iris
 {AreaId::WorcesterCommon,6.5f,3.5f},    // Owen
 // Portland Street (more): Bea and Ray on the west edge.
 {AreaId::PortlandStreet,-6.5f,-3.5f},   // Bea
 {AreaId::PortlandStreet,-6.5f,3.5f},    // Ray
 // Southbridge Street (more): Nina by Betty's end, Cole mid-street.
 {AreaId::SouthbridgeStreet,6.5f,-3.5f}, // Nina
 {AreaId::SouthbridgeStreet,0.f,0.5f},   // Cole
 // Quinsigamond Lake (more): Willa on the north basin, Ezra mid-shore.
 {AreaId::QuinsigamondLake,0.f,-3.5f},   // Willa
 {AreaId::QuinsigamondLake,0.f,3.5f},    // Ezra
 // Technocopia lobby (more): Hana and Victor at the south corners.
 {AreaId::TechnocopiaLobby,-6.5f,3.5f},  // Hana
 {AreaId::TechnocopiaLobby,6.5f,3.5f},   // Victor
 // Technocopia floor 6 (more): Dana and Felix at their bench fronts.
 {AreaId::TechnocopiaResearch,0.f,-2.f}, // Dana (cooling)
 {AreaId::TechnocopiaResearch,6.f,-2.f}, // Felix (notebook)
 // Norwich Street (more): Clara and Hugo at the corners.
 {AreaId::NorwichStreet,-6.5f,-3.5f},    // Clara
 {AreaId::NorwichStreet,6.5f,3.5f},      // Hugo
 // Roster areas (more): one walk-up each.
 {AreaId::Market,6.f,-3.f},              // Vera (sidewalk stall)
 {AreaId::Canal,2.f,-3.5f},              // Irene (mill archivist)
 {AreaId::KelleySquare,0.f,3.5f},        // Otis (peanut islands)
}};
inline constexpr int kWalkupSpeakerCount=38;
// Unified speaker access. Out-of-range indices return empty values, so
// a bad index degrades to silence instead of reading past a table.
inline const char* walkupName(int index) {
 if(index<0 || index>=kWalkupSpeakerCount) return "";
 if(index<kAreaSpeakerCount) return kAreaSpeakers[static_cast<std::size_t>(index)].name;
 return kAreaSpeakersMore[static_cast<std::size_t>(index-kAreaSpeakerCount)].name;
}
inline int walkupLineCount(int index) {
 if(index<0 || index>=kWalkupSpeakerCount) return 0;
 if(index<kAreaSpeakerCount) return kAreaSpeakers[static_cast<std::size_t>(index)].lineCount;
 return kAreaSpeakersMore[static_cast<std::size_t>(index-kAreaSpeakerCount)].lineCount;
}
inline const char* walkupLine(int index,int line) {
 const int count=walkupLineCount(index);
 if(line<0 || line>=count) return "";
 if(index<kAreaSpeakerCount) return kAreaSpeakers[static_cast<std::size_t>(index)].lines[static_cast<std::size_t>(line)];
 return kAreaSpeakersMore[static_cast<std::size_t>(index-kAreaSpeakerCount)].lines[static_cast<std::size_t>(line)];
}
inline AreaId walkupArea(int index) {
 if(index<0 || index>=kWalkupSpeakerCount) return AreaId::Count;
 return kWalkupSpots[static_cast<std::size_t>(index)].area;
}
// One look per speaker, in spot-table order. Same-area speakers differ
// in the (headwear, front, back) triple, so no two speakers in one
// district share a silhouette: identity is shape and gear, never
// colour alone. Roles guide the gear (the archivist carries a
// notebook, the flower vendor wears an apron and a wide-brim hat).
inline NpcLook walkupLook(int index) {
 static constexpr std::array<NpcLook,38> kLooks{{
  // Ruth: dusty plum, scarf, notebook (sketcher).
  {0.55f,0.42f,0.55f, 0.90f,0.85f,0.70f, 0.25f,0.18f,0.12f, 0.98f,0.f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::Notebook},
  // Marcus: olive, cap, towel (groundskeeper).
  {0.45f,0.50f,0.30f, 0.60f,0.55f,0.40f, 0.60f,0.60f,0.60f, 1.02f,0.f, NpcHeadwear::Cap,NpcFront::None,NpcBack::Towel},
  // Fern: slate blue, tie, satchel (office worker).
  {0.40f,0.50f,0.62f, 0.60f,0.30f,0.20f, 0.15f,0.12f,0.10f, 0.97f,0.f, NpcHeadwear::FlatCap,NpcFront::Tie,NpcBack::Satchel},
  // Sal: brick red-brown, apron, towel (press operator).
  {0.55f,0.35f,0.28f, 0.60f,0.60f,0.60f, 0.20f,0.15f,0.10f, 1.00f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Towel},
  // Denise: teal, scarf, satchel (commuter).
  {0.30f,0.50f,0.50f, 0.90f,0.75f,0.30f, 0.35f,0.25f,0.15f, 0.96f,0.f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::Satchel},
  // Walt: grey, apron (sweeper).
  {0.50f,0.50f,0.52f, 0.35f,0.35f,0.38f, 0.85f,0.85f,0.85f, 0.95f,0.f, NpcHeadwear::FlatCap,NpcFront::Apron,NpcBack::None},
  // Carla: cream, apron, spoon (diner cook).
  {0.85f,0.80f,0.70f, 0.30f,0.45f,0.65f, 0.20f,0.15f,0.12f, 1.00f,0.f, NpcHeadwear::ChefHat,NpcFront::Apron,NpcBack::Spoon},
  // Marco: paint white, apron, towel (mural painter).
  {0.75f,0.72f,0.68f, 0.30f,0.60f,0.55f, 0.10f,0.10f,0.12f, 1.01f,0.f, NpcHeadwear::Headband,NpcFront::Apron,NpcBack::Towel},
  // Selma: dark purple, scarf, satchel (night-shift regular).
  {0.40f,0.30f,0.50f, 0.75f,0.75f,0.80f, 0.60f,0.30f,0.20f, 0.97f,0.f, NpcHeadwear::Hood,NpcFront::Scarf,NpcBack::Satchel},
  // Tom: rowing blue, towel (rower).
  {0.30f,0.45f,0.65f, 0.90f,0.90f,0.90f, 0.40f,0.30f,0.20f, 1.03f,0.f, NpcHeadwear::Headband,NpcFront::None,NpcBack::Towel},
  // Grace: moss, cane (angler).
  {0.45f,0.55f,0.35f, 0.70f,0.60f,0.45f, 0.70f,0.70f,0.70f, 0.95f,0.f, NpcHeadwear::WideBrim,NpcFront::None,NpcBack::Cane},
  // Henry: brown, scarf (shore walker).
  {0.50f,0.40f,0.30f, 0.35f,0.50f,0.30f, 0.88f,0.88f,0.88f, 0.94f,0.f, NpcHeadwear::FlatCap,NpcFront::Scarf,NpcBack::None},
  // Sam: navy, tie, notebook (front desk).
  {0.30f,0.35f,0.50f, 0.80f,0.65f,0.30f, 0.12f,0.10f,0.08f, 1.00f,0.f, NpcHeadwear::Hair,NpcFront::Tie,NpcBack::Notebook},
  // Nadia: rust, apron, towel (crate hauler).
  {0.60f,0.35f,0.25f, 0.35f,0.45f,0.60f, 0.30f,0.22f,0.15f, 1.01f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Towel},
  // Leo: green, scarf, satchel (first-time visitor).
  {0.35f,0.50f,0.35f, 0.85f,0.50f,0.25f, 0.80f,0.68f,0.45f, 0.98f,0.f, NpcHeadwear::Hood,NpcFront::Scarf,NpcBack::Satchel},
  // Farah: maroon, notebook (electronics bench).
  {0.50f,0.25f,0.30f, 0.90f,0.87f,0.78f, 0.12f,0.10f,0.10f, 0.98f,0.f, NpcHeadwear::Hair,NpcFront::None,NpcBack::Notebook},
  // Gus: denim, apron, towel (fabrication).
  {0.35f,0.45f,0.60f, 0.50f,0.38f,0.25f, 0.50f,0.30f,0.20f, 1.05f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Towel},
  // Kit: forest, apron, notebook (broth-lab note-taker).
  {0.30f,0.45f,0.30f, 0.75f,0.65f,0.50f, 0.35f,0.25f,0.18f, 0.97f,0.f, NpcHeadwear::Headband,NpcFront::Apron,NpcBack::Notebook},
  // Ada: plum, scarf, notebook (archivist).
  {0.45f,0.35f,0.50f, 0.90f,0.86f,0.75f, 0.80f,0.80f,0.82f, 0.96f,0.f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::Notebook},
  // Frank: work blue, apron, towel (glazing washer).
  {0.35f,0.50f,0.65f, 0.55f,0.55f,0.58f, 0.20f,0.16f,0.12f, 1.02f,0.f, NpcHeadwear::Cap,NpcFront::Apron,NpcBack::Towel},
  // Molly: rose, satchel (daily cut-through).
  {0.70f,0.45f,0.50f, 0.92f,0.90f,0.88f, 0.38f,0.28f,0.18f, 0.98f,0.f, NpcHeadwear::Hood,NpcFront::None,NpcBack::Satchel},
  // Iris: sage, apron (tree volunteer).
  {0.50f,0.60f,0.45f, 0.80f,0.70f,0.55f, 0.45f,0.25f,0.15f, 1.00f,0.f, NpcHeadwear::WideBrim,NpcFront::Apron,NpcBack::None},
  // Owen: navy, scarf (oval walker).
  {0.25f,0.35f,0.50f, 0.70f,0.25f,0.20f, 0.80f,0.65f,0.40f, 1.03f,0.f, NpcHeadwear::Headband,NpcFront::Scarf,NpcBack::None},
  // Bea: burgundy, tie, notebook (ticket clerk).
  {0.50f,0.25f,0.30f, 0.90f,0.88f,0.80f, 0.12f,0.10f,0.10f, 0.99f,0.f, NpcHeadwear::Hair,NpcFront::Tie,NpcBack::Notebook},
  // Ray: ochre, apron (mason).
  {0.65f,0.50f,0.25f, 0.50f,0.40f,0.30f, 0.45f,0.38f,0.30f, 1.04f,0.f, NpcHeadwear::Headband,NpcFront::Apron,NpcBack::None},
  // Nina: coral, apron, towel (Betty's server).
  {0.75f,0.45f,0.40f, 0.92f,0.92f,0.90f, 0.30f,0.20f,0.12f, 0.98f,0.f, NpcHeadwear::Hair,NpcFront::Apron,NpcBack::Towel},
  // Cole: charcoal, scarf (tower lights).
  {0.30f,0.30f,0.33f, 0.85f,0.60f,0.25f, 0.75f,0.60f,0.35f, 1.02f,0.f, NpcHeadwear::Cap,NpcFront::Scarf,NpcBack::None},
  // Willa: aqua, scarf (kayaker).
  {0.35f,0.60f,0.60f, 0.85f,0.50f,0.40f, 0.18f,0.14f,0.10f, 0.99f,0.f, NpcHeadwear::Cap,NpcFront::Scarf,NpcBack::None},
  // Ezra: khaki, notebook (birdwatcher).
  {0.60f,0.55f,0.40f, 0.45f,0.50f,0.30f, 0.50f,0.45f,0.38f, 1.00f,0.f, NpcHeadwear::Hood,NpcFront::None,NpcBack::Notebook},
  // Hana: purple, satchel (toolbox hauler).
  {0.50f,0.40f,0.60f, 0.85f,0.60f,0.65f, 0.10f,0.10f,0.10f, 0.96f,0.f, NpcHeadwear::Headband,NpcFront::None,NpcBack::Satchel},
  // Victor: steel grey, notebook (elevator technician).
  {0.45f,0.48f,0.50f, 0.85f,0.70f,0.25f, 0.65f,0.65f,0.65f, 1.03f,0.f, NpcHeadwear::FlatCap,NpcFront::None,NpcBack::Notebook},
  // Dana: ice blue, scarf (cooling bench).
  {0.55f,0.68f,0.78f, 0.25f,0.35f,0.50f, 0.50f,0.30f,0.18f, 1.00f,0.f, NpcHeadwear::Hood,NpcFront::Scarf,NpcBack::None},
  // Felix: tweed brown, tie, satchel (notebook archivist).
  {0.45f,0.38f,0.30f, 0.30f,0.45f,0.30f, 0.60f,0.58f,0.55f, 0.99f,0.f, NpcHeadwear::FlatCap,NpcFront::Tie,NpcBack::Satchel},
  // Clara: sage, tie, notebook (bookshop keeper).
  {0.50f,0.58f,0.48f, 0.50f,0.25f,0.30f, 0.14f,0.12f,0.10f, 0.97f,0.f, NpcHeadwear::FlatCap,NpcFront::Tie,NpcBack::Notebook},
  // Hugo: stone grey, apron (mason).
  {0.50f,0.48f,0.45f, 0.45f,0.35f,0.25f, 0.70f,0.65f,0.55f, 1.04f,0.f, NpcHeadwear::Headband,NpcFront::Apron,NpcBack::None},
  // Vera: sunflower yellow, apron (flower vendor).
  {0.85f,0.70f,0.30f, 0.40f,0.55f,0.35f, 0.40f,0.30f,0.20f, 0.99f,0.f, NpcHeadwear::WideBrim,NpcFront::Apron,NpcBack::None},
  // Irene: dusty rose, scarf, notebook (mill archivist).
  {0.60f,0.45f,0.50f, 0.65f,0.65f,0.68f, 0.78f,0.78f,0.80f, 0.95f,0.f, NpcHeadwear::Hair,NpcFront::Scarf,NpcBack::Notebook},
  // Otis: grass green, towel (peanut-island tender).
  {0.40f,0.55f,0.30f, 0.70f,0.60f,0.45f, 0.85f,0.85f,0.85f, 1.00f,0.f, NpcHeadwear::Cap,NpcFront::None,NpcBack::Towel},
 }};
 if(index<0 || index>=kWalkupSpeakerCount) return NpcLook{};
 return kLooks[static_cast<std::size_t>(index)];
}
// The nearest speaker within radius 2 of a walker, or -1. Mirrors
// NpcRoster::nearestNpc exactly, including the <= tie-break (a tie goes
// to the later table entry), so the two talk radii behave the same way.
// Non-finite coordinates match nothing: NaN comparisons are false, so a
// NaN walker position yields -1 instead of a spurious speaker.
inline int nearestWalkupSpeaker(AreaId area,float x,float z) {
 int best=-1; float bestD=4.f;
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
  if(spot.area!=area) continue;
  const float dx=x-spot.x,dz=z-spot.z,d=dx*dx+dz*dz;
  if(d<=bestD) { bestD=d; best=i; }
 }
 return best;
}
// Structural check: the spot table and the dialogue tables agree on
// every speaker's area, every speaker has a name and 2 or 3 non-empty
// lines, and every spot sits inside the walk bounds. Placement against
// triggers, gates, NPCs, chats, furniture, and other speakers lives in
// tests/walkup_speakers_tests.cpp, against the live trigger code.
inline bool validWalkupSpeakers() {
 if(kWalkupSpots.size()!=static_cast<std::size_t>(kWalkupSpeakerCount)) return false;
 if(kAreaSpeakerCount+kAreaSpeakerMoreCount!=kWalkupSpeakerCount) return false;
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const auto& spot=kWalkupSpots[static_cast<std::size_t>(i)];
  AreaId speakerArea=AreaId::Count;
  const char* name=nullptr;
  int lineCount=0;
  if(i<kAreaSpeakerCount) {
   const auto& s=kAreaSpeakers[static_cast<std::size_t>(i)];
   speakerArea=s.area; name=s.name; lineCount=s.lineCount;
   for(int l=0;l<s.lineCount;l++) if(s.lines[static_cast<std::size_t>(l)]==nullptr || !*s.lines[static_cast<std::size_t>(l)]) return false;
   if(s.role==nullptr || !*s.role) return false;
  } else {
   const auto& s=kAreaSpeakersMore[static_cast<std::size_t>(i-kAreaSpeakerCount)];
   speakerArea=s.area; name=s.name; lineCount=s.lineCount;
   for(int l=0;l<s.lineCount;l++) if(s.lines[static_cast<std::size_t>(l)]==nullptr || !*s.lines[static_cast<std::size_t>(l)]) return false;
   if(s.role==nullptr || !*s.role) return false;
  }
  if(spot.area!=speakerArea) return false;
  if(name==nullptr || !*name) return false;
  if(lineCount<2 || lineCount>3) return false;
  if(std::abs(spot.x)>7.f || std::abs(spot.z)>3.8f) return false;
 }
 return true;
}
// Transient line rotation: one line index per speaker, session-local,
// never saved. Talk returns the current line and advances, cycling
// through the speaker's lines in authored order. A bad index returns
// "" and mutates nothing.
struct WalkupState {
 std::array<int,kWalkupSpeakerCount> lineIndex{};
 const char* talk(int index) {
  const int count=walkupLineCount(index);
  if(count<=0) return "";
  auto& slot=lineIndex[static_cast<std::size_t>(index)];
  if(slot<0 || slot>=count) slot=0;
  const char* line=walkupLine(index,slot);
  slot=(slot+1)%count;
  return line;
 }
};
inline bool validWalkupState(const WalkupState& st) {
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const int slot=st.lineIndex[static_cast<std::size_t>(i)];
  if(slot<0 || slot>=walkupLineCount(i)) return false;
 }
 return true;
}
} // namespace ramen
