#pragma once
#include "world.h"
#include <array>
namespace ramen {
// Walk-up area dialogue for the seven areas with no roster NPCs:
// Worcester Common, Portland Street, Southbridge Street, Quinsigamond Lake,
// Technocopia lobby, Technocopia floor 6 (research), and Norwich Street.
// The roster in worcester_npcs.h covers Market (5), Canal (3), and Kelley
// Square (1); these speakers fill the remaining areas so no district feels
// empty. Voice follows the roster: ordinary language, the absurd taken as
// normal, place identity carried by the reference pack
// (ramen-time-visual-rehaul/reference/areas.md). Stylized Worcester, not
// photoreal. No cars anywhere (canon: the game has no cars). No real-person
// likenesses: every speaker is invented. Southbridge lines never quote the
// real neon sign wording; they describe the tower in original words.
//
// WALK-UP ONLY, NOT PERSISTED. These speakers are plain data: talking to
// one changes nothing that survives Continue. No familiarity, no trust, no
// event flags, no save record. The roster route with persistence needs an
// RTNPC v3 migration and is gated on Boss's word; nothing here assumes it.
// This header is deliberately separate from conversations.h and
// worcester_npcs.h so the shared modules stay untouched.
struct AreaSpeaker {
 AreaId area;
 const char* name; // invented speaker name, never a roster NPC name
 const char* role; // one-line writing guidance, never displayed
 const char* lines[3];
 int lineCount; // 2 or 3
};
inline constexpr std::array<AreaId,7> kWalkUpAreas{{
 AreaId::WorcesterCommon, AreaId::PortlandStreet, AreaId::SouthbridgeStreet,
 AreaId::QuinsigamondLake, AreaId::TechnocopiaLobby,
 AreaId::TechnocopiaResearch, AreaId::NorwichStreet,
}};
inline constexpr std::array<AreaSpeaker,21> kAreaSpeakers{{
 // Worcester Common: Burnside Fountain (boy on a turtle, pink granite
 // basin), the civic lawn and oval, City Hall stone and clock tower west,
 // Soldiers Memorial, the 1850 convention marker.
 {AreaId::WorcesterCommon,"Ruth","Sketches the fountain on her lunch break.",
  {"The boy on the turtle. I have drawn him eleven times and the turtle still wins.",
   "Pink granite. Everybody photographs the tower and walks right past the basin.",
   "Best seat on the Common is this bench. The oval keeps the wind off your paper."},3},
 {AreaId::WorcesterCommon,"Marcus","Groundskeeper for the Common.",
  {"Mowed the oval this morning. The lawn forgives a lot, the fountain forgives nothing.",
   "That plaque is the 1850 convention. Folks read it, then look at the fountain again.",
   "City Hall clock runs five minutes fast. I stopped correcting people years ago."},3},
 {AreaId::WorcesterCommon,"Fern","Office worker eating lunch on the green.",
  {"Twenty minutes, a sandwich, and the fountain. That is my whole lunch plan.",
   "The Soldiers Memorial is quieter than the rest of the green. I eat over here on purpose.",
   "You can hear the clock tower from my desk. Out here it sounds like a different city."},3},
 // Portland Street: the Printers Building (seven-story red-brown brick,
 // repeating tall dark windows), the pale Union Station twin towers seen at
 // a distance, the rail platform strip.
 {AreaId::PortlandStreet,"Sal","Press operator in the Printers Building.",
  {"Seven floors of windows and every one of them the same rhythm. I count them on my break.",
   "The old presses shook the whole block. You could feel it in your shoes.",
   "Loading bay is still there, recessed in the brick. They built things to last on this street."},3},
 {AreaId::PortlandStreet,"Denise","Commuter on the station approach.",
  {"The station towers are the first thing I look for. Pale stone, two of them, you cannot miss them.",
   "My train is never early. The platform signs say otherwise, but they lie politely.",
   "Portland Street is the shortcut everyone takes and nobody admits to taking."},3},
 {AreaId::PortlandStreet,"Walt","Sweeps the rail platform edge.",
  {"I sweep the platform edge every morning. The metal strip stays clean, the rest is weather.",
   "The station looks close from here. It is a longer walk than it looks, every time.",
   "Red brick on this side, pale stone over there. The street cannot decide what it wants to be."},3},
 // Southbridge Street: the tall neon tower (described, never quoted), the
 // Miss Ramen diner (cream siding, blue awning), Betty's, the mural wall.
 {AreaId::SouthbridgeStreet,"Carla","Cook in the diner.",
  {"Cream siding, blue awning, strip windows. This diner has not changed and neither have I.",
   "Steps are flush with the door. You step in, you sit down, the coffee finds you.",
   "Betty's is two doors down and the tower lights the whole street after dark."},3},
 {AreaId::SouthbridgeStreet,"Marco","Paints the mural wall beside the tower.",
  {"That wall was blank for a year. Now it has a face, and the face has opinions.",
   "I paint what the street gives me. Brick, neon, and people in a hurry.",
   "The tower is the brightest thing on Southbridge after dark. I paint in its light sometimes."},3},
 {AreaId::SouthbridgeStreet,"Selma","Night-shift regular on Southbridge.",
  {"The tower buzzes when it warms up. You get used to it, then you miss it when it stops.",
   "Best bowl on this street is the one you eat standing up, watching the neon.",
   "I finish my shift when the tower is brightest. Southbridge belongs to the night crew then."},3},
 // Quinsigamond Lake: the open water plane, the far shore of trees and
 // rooflines, the shore shelf, the 2,000-meter buoy lane, Regatta Point.
 {AreaId::QuinsigamondLake,"Tom","Rower on the buoy lane.",
  {"Two thousand meters of buoys, straight as a ruler. The lake does not forgive a crooked stroke.",
   "Regatta Point at dawn is the quietest place in Worcester. Just water and oars.",
   "The far shore is Shrewsbury. We wave. They pretend not to see us."},3},
 {AreaId::QuinsigamondLake,"Grace","Angler on the western shore.",
  {"The shelf drops off right past the stones. That is where the fish wait.",
   "Reeds on this bank, gravel underfoot, and the water the color of weak tea.",
   "Lake Park side is better in the evening. The wind drops and the water goes flat."},3},
 {AreaId::QuinsigamondLake,"Henry","Walks the shore every morning.",
  {"I walk the shore every morning. The buoy lane is my mile marker.",
   "The far shore is just trees and rooflines. It looks closer than it is.",
   "Somebody left a dock plank loose again. I step over it. Everybody steps over it."},3},
 // Technocopia lobby (44 Portland Street): narrow industrial entry, dark
 // stair-core door, reception table, elevator shaft, cement floor, rubber mat.
 {AreaId::TechnocopiaLobby,"Sam","Front-desk volunteer in the lobby.",
  {"Sign in at the table, elevator is on the right, exit is on the left. Same as yesterday.",
   "The mat by the door has seen more boots than the sidewalk outside.",
   "Stair-core door stays shut. The elevator does the climbing around here."},3},
 {AreaId::TechnocopiaLobby,"Nadia","Member hauling a crate of parts upstairs.",
  {"This crate is all aluminum extrusion and good intentions. Floor six, if the elevator agrees.",
   "I have carried heavier. I have also dropped heavier, and we do not talk about that.",
   "The cement floor forgives a dropped wrench. My toes do not."},3},
 {AreaId::TechnocopiaLobby,"Leo","First-time visitor to Technocopia.",
  {"First time here. The lobby is smaller than I expected and the elevator is louder.",
   "Somebody said floor six has five stations. I am still counting the doors down here.",
   "The reception table is the only thing in the room that looks brand new."},3},
 // Technocopia floor 6 (research): bright workfloor, square columns, high
 // glazing, workbench modules, overhead cable tray, bounded task zones, the
 // ramen lab bench, pegboard, offcuts.
 {AreaId::TechnocopiaResearch,"Farah","Electronics bench tinkerer on floor 6.",
  {"This bench is electronics. The cable tray above us carries everything and hides nothing.",
   "High windows, square columns, and a soldering iron that has outlived three projects.",
   "The ramen lab bench is down the row. Their broth timer beeps more than my multimeter."},3},
 {AreaId::TechnocopiaResearch,"Gus","Fabrication member on floor 6.",
  {"Pegboard, offcuts, and a lamp that only points where I need it. That is the whole station.",
   "The aisles are wide on purpose. You learn why the first time you carry a sheet of plywood.",
   "Fabrication, cooling, broth, notebook. Five stations, one floor, no cleanroom nonsense."},3},
 {AreaId::TechnocopiaResearch,"Kit","Broth-lab note-taker on floor 6.",
  {"I log every batch on the broth bench. The notebook outlasts the broth, which is the point.",
   "The mats under the benches are the anti-static kind. The broth does not care, but the circuits do.",
   "Floor six smells like sawdust and stock. Nobody here thinks that is strange."},3},
 // Norwich Street: short older downtown side street, brick and stone
 // facades, tall ground-floor glazing, masonry lintels, narrow sidewalk
 // canyon, the Main Street vista, the Antiquarian Society marker (its true
 // home is 185 Salisbury Street, named in the line, not relocated).
 {AreaId::NorwichStreet,"Ada","Archivist who minds the Society marker.",
  {"The marker is for the Antiquarian Society, 185 Salisbury Street. The building stays there; the story travels.",
   "Founded 1812. The marker says so, the stone band above the door says older.",
   "This street is a shortcut with good bones. Brick, stone, and lintels that outlived their builders."},3},
 {AreaId::NorwichStreet,"Frank","Washes the tall storefront glazing.",
  {"Tall glazing on the ground floor, converted windows above. I wash them all, and the street watches.",
   "The canyon light comes down in slices. Morning is the good side, afternoon is the other.",
   "Basement wells, service doors, notice slots. Every door on Norwich has a job."},3},
 {AreaId::NorwichStreet,"Molly","Cuts through Norwich to Main Street daily.",
  {"Norwich to Main is the fastest way downtown. The vista at the end is the reward.",
   "The sidewalk is narrow and the daylight is narrower. You walk single file and like it.",
   "I cut through here every day. The street never changes, which is why I trust it."},3},
}};
inline constexpr int kAreaSpeakerCount=21;
// Speakers for one area, in authored order. No allocation; the caller walks
// the table. Returns 0 when the area has no walk-up speakers.
inline int areaSpeakerCount(AreaId area) {
 int n=0;
 for(const auto& s:kAreaSpeakers) if(s.area==area) n++;
 return n;
}
inline const AreaSpeaker* areaSpeakerAt(AreaId area,int index) {
 int seen=0;
 for(const auto& s:kAreaSpeakers) {
  if(s.area!=area) continue;
  if(seen==index) return &s;
  seen++;
 }
 return nullptr;
}
// Structural check: every speaker sits in one of the seven walk-up areas,
// has a name and role, and has 2 or 3 non-empty lines; every walk-up area
// has at least 2 speakers. Content checks (no cars, no roster names) live
// in tests/area_dialogue_tests.cpp.
inline bool validAreaDialogue() {
 for(const auto& s:kAreaSpeakers) {
  bool inSet=false;
  for(const auto a:kWalkUpAreas) if(s.area==a) inSet=true;
  if(!inSet) return false;
  if(s.name==nullptr || !*s.name || s.role==nullptr || !*s.role) return false;
  if(s.lineCount<2 || s.lineCount>3) return false;
  for(int i=0;i<s.lineCount;i++) if(s.lines[i]==nullptr || !*s.lines[i]) return false;
 }
 for(const auto a:kWalkUpAreas) if(areaSpeakerCount(a)<2) return false;
 return true;
}
}
