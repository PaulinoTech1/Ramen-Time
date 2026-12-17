#pragma once
#include "world.h"
#include <array>
namespace ramen {
// Second walk-up speaker set for city life, companion to b03's
// area_dialogue.h (do not modify that header; this one stands beside it).
// Two more speakers per area for the same seven roster-less areas
// (Worcester Common, Portland Street, Southbridge Street, Quinsigamond
// Lake, Technocopia lobby, Technocopia floor 6 research, Norwich Street),
// plus one walk-up regular each for Market, Canal, and Kelley Square.
// The Market, Canal, and Kelley Square speakers are plain walk-ups, not
// roster NPCs: they have different names from all 9 roster NPCs in
// worcester_npcs.h (Mara, Okafor, Dev, Abernathy, Vance, Silas, Ana, Ben,
// Priya, Geno) and from all 21 of b03's speakers, and they carry no
// schedule, no familiarity, and no memory. Voice follows b03 and the
// roster: ordinary language, the absurd taken as normal, place identity
// carried by the reference pack
// (ramen-time-visual-rehaul/reference/areas.md). Stylized Worcester, not
// photoreal. No cars anywhere (canon: the game has no cars). No real-person
// likenesses: every speaker is invented. Southbridge lines never quote the
// real neon sign wording; they describe the tower in original words. The
// Kelley Square lines describe the painted wall signs without quoting them
// as trademarks. The Norwich marker line names the Antiquarian Society at
// its true 185 Salisbury Street address, never as a relocated building.
//
// WALK-UP ONLY, NOT PERSISTED. These speakers are plain data: talking to
// one changes nothing that survives Continue. No familiarity, no trust, no
// event flags, no save record. The roster route with persistence needs an
// RTNPC v3 migration and is gated on Boss's word; nothing here assumes it.
// This header is deliberately separate from conversations.h,
// worcester_npcs.h, and area_dialogue.h so the shared modules stay
// untouched.
struct AreaSpeakerMore {
 AreaId area;
 const char* name; // invented speaker name, never a roster or b03 name
 const char* role; // one-line writing guidance, never displayed
 const char* lines[3];
 int lineCount; // 2 or 3
};
inline constexpr std::array<AreaId,7> kWalkUpAreasMore{{
 AreaId::WorcesterCommon, AreaId::PortlandStreet, AreaId::SouthbridgeStreet,
 AreaId::QuinsigamondLake, AreaId::TechnocopiaLobby,
 AreaId::TechnocopiaResearch, AreaId::NorwichStreet,
}};
inline constexpr std::array<AreaId,3> kRosterAreasMore{{
 AreaId::Market, AreaId::Canal, AreaId::KelleySquare,
}};
inline constexpr std::array<AreaSpeakerMore,17> kAreaSpeakersMore{{
 // Worcester Common: Burnside Fountain (boy on a turtle, pink granite
 // basin), the civic lawn and oval, City Hall stone and clock tower west,
 // Soldiers Memorial, the 1850 convention marker.
 {AreaId::WorcesterCommon,"Iris","Volunteer who tends the Common trees.",
  {
   "Mature trees at the edge do the real work, I trim what wind leaves.",
   "City Hall stone goes pale in morning, gray by noon.",
   "The heaviest branch bows. The empty one points at the sky and makes noise."},3},
 {AreaId::WorcesterCommon,"Owen","Walks the oval twice before work.",
  {
   "The oval twice before work, fountain is the turnaround.",
   "Some streets you walk. This one walks with you.",
   "Boy on the turtle never moves, I check anyway."},3},
 // Portland Street: the Printers Building (seven-story red-brown brick,
 // repeating tall dark windows), the pale Union Station twin towers seen at
 // a distance, the rail platform strip.
 {AreaId::PortlandStreet,"Bea","Ticket clerk on the station approach.",
  {
   "The twin towers mean nearly home, even in fog.",
   "He moved away in spring. His order is still on the board.",
   "Printers Building windows, stopped counting at forty."},3},
 {AreaId::PortlandStreet,"Ray","Mason repointing brick on Portland Street.",
  {
   "Old mortar crumbles, new mortar argues with it.",
   "We do not hate the shop across the road. We study them.",
   "Loading bay doors recessed so a hand truck rolled straight in."},3},
 // Southbridge Street: the tall neon tower (described, never quoted), the
 // Miss Ramen diner (cream siding, blue awning), Betty's, the mural wall.
 {AreaId::SouthbridgeStreet,"Nina","Server at Betty's.",
  {
   "Regulars, mostly, I know orders before the door stops swinging.",
   "The difference between marinating and rotting is intention and time.",
   "People often order a burden they cannot shoulder. Heavy is the weight of the fourth ajitama."},3},
 {AreaId::SouthbridgeStreet,"Cole","Maintains the neon tower lights.",
  {
   "Tower flame goes out first and complains loudest.",
   "Patience is just hunger that learned manners.",
   "The same flame that heats a home burns it. Ambition is much the same."},3},
 // Quinsigamond Lake: the open water plane, the far shore of trees and
 // rooflines, the shore shelf, the 2,000-meter buoy lane, Regatta Point.
 {AreaId::QuinsigamondLake,"Willa","Kayaker on the north basin.",
  {
   "Grandmother said the fullest bowl is carried with two hands and no speeches.",
   "The buoy lane is two thousand meters, never paddled it straight.",
   "The winter here teaches the soup things."},3},
 {AreaId::QuinsigamondLake,"Ezra","Birdwatcher on the western shore.",
  {
   "He boasted about his eggs one winter. The hens have long memories.",
   "Herons fish both sides, Shrewsbury or here, they do not care.",
   "Shell Shock, my grandfather called it something else. He took the name with him."},3},
 // Technocopia lobby (44 Portland Street): narrow industrial entry, dark
 // stair-core door, reception table, elevator shaft, cement floor, rubber mat.
 {AreaId::TechnocopiaLobby,"Hana","Member hauling a toolbox upstairs.",
  {
   "Sign in, elevator on the right, hundredth time and I still check.",
   "Rubber mat eats mud, boots grateful and toolbox less so.",
   "Bow low, cook quiet, and the yard stays peaceful. That was the whole religion."},3},
 {AreaId::TechnocopiaLobby,"Victor","Elevator technician for the building.",
  {
   "Elevator is louder and slower than it looks. It works.",
   "The shaft well is the loudest part of the lobby, you talk over it.",
   "We learned humility from the trees. The chickens enforced it."},3},
 // Technocopia floor 6 (research): bright workfloor, square columns, high
 // glazing, workbench modules, overhead cable tray, bounded task zones, the
 // ramen lab bench, pegboard, offcuts.
 {AreaId::TechnocopiaResearch,"Dana","Cooling bench member on floor 6.",
  {
   "Cooling bench is mine, cable tray holds it all together.",
   "Wide aisles, sheet of plywood, you learn fast.",
   "A man who cooks for himself and others is fed twice with every bowl."},3},
 {AreaId::TechnocopiaResearch,"Felix","Notebook bench archivist on floor 6.",
  {
   "Five stations in the notebook, broth bench included.",
   "A recipe is a map of someone else's hunger.",
   "Offcuts stack is my library, every failed cut teaches."},3},
 // Norwich Street: short older downtown side street, brick and stone
 // facades, tall ground-floor glazing, masonry lintels, narrow sidewalk
 // canyon, the Main Street vista, the Antiquarian Society marker (its true
 // home is 185 Salisbury Street, named in the line, not relocated).
 {AreaId::NorwichStreet,"Clara","Keeps the narrow bookshop with tall glazing.",
  {
   "The richest boughs hang lowest. The proud ones get pruned, ask the coop.",
   "Enough is a flavor. Most people never taste it.",
   "Marker says 185 Salisbury Street, customers ask me where the building is."},3},
 {AreaId::NorwichStreet,"Hugo","Mason repairing the street masonry.",
  {
   "Lintels outlived their builders and plan to keep doing it.",
   "Pride is just hunger with better posture.",
   "Morning slice of light is when I work, sidewalk being narrow."},3},
 // Market: the yellow awning and trim, the multi-story brick food hall
 // with lofts above, the Green Street sidewalk with planters and bollards.
 // Vera is a sidewalk walk-up, not a stallholder in the roster.
 {AreaId::Market,"Vera","Flower vendor at a sidewalk stall.",
  {
   "Stall outside the yellow awning, planters decorate, I sell.",
   "You can tell a neighborhood by who gets fed without asking.",
   "Salt teaches the first lesson. Enough is a place, not an amount."},3},
 // Canal: heavy mill frontage, the tight mill-street canyon, the buried
 // canal trace marked by the blue stone inlay in the paving.
 {AreaId::Canal,"Irene","Mill archivist who walks Harding Street.",
  {
   "Canal buried under Harding Street, blue stone inlay marks the water.",
   "You cannot stir yesterday's pot. You can only season today's.",
   "Mill brick, window grids like a ledger, I count panes when bored."},3},
 // Kelley Square: the peanut islands (granite median walls, ornamental
 // grasses, red brick paver crosswalks), painted wall signs on red brick,
 // the three-decker and the highway signs.
 {AreaId::KelleySquare,"Otis","Tends the grasses on the peanut islands.",
  {
   "Granite walls hold the soil on the peanut islands, soil holds the grasses.",
   "The egg does not rush for anyone. That is why it is perfect.",
   "Pizza sign painted four stories up, readable from anywhere in the square."},3},
}};
inline constexpr int kAreaSpeakerMoreCount=17;
// Speakers for one area, in authored order. No allocation; the caller walks
// the table. Returns 0 when the area has no walk-up speakers.
inline int areaSpeakerMoreCount(AreaId area) {
 int n=0;
 for(const auto& s:kAreaSpeakersMore) if(s.area==area) n++;
 return n;
}
inline const AreaSpeakerMore* areaSpeakerMoreAt(AreaId area,int index) {
 int seen=0;
 for(const auto& s:kAreaSpeakersMore) {
  if(s.area!=area) continue;
  if(seen==index) return &s;
  seen++;
 }
 return nullptr;
}
// Structural check: every speaker sits in one of the ten covered areas,
// has a name and role, and has 2 or 3 non-empty lines; every walk-up area
// has exactly 2 speakers and every roster area has exactly 1 walk-up.
// Content checks (no cars, no roster or b03 names) live in
// tests/area_dialogue_more_tests.cpp.
inline bool validAreaDialogueMore() {
 for(const auto& s:kAreaSpeakersMore) {
  bool inSet=false;
  for(const auto a:kWalkUpAreasMore) if(s.area==a) inSet=true;
  for(const auto a:kRosterAreasMore) if(s.area==a) inSet=true;
  if(!inSet) return false;
  if(s.name==nullptr || !*s.name || s.role==nullptr || !*s.role) return false;
  if(s.lineCount<2 || s.lineCount>3) return false;
  for(int i=0;i<s.lineCount;i++) if(s.lines[i]==nullptr || !*s.lines[i]) return false;
 }
 for(const auto a:kWalkUpAreasMore) if(areaSpeakerMoreCount(a)!=2) return false;
 for(const auto a:kRosterAreasMore) if(areaSpeakerMoreCount(a)!=1) return false;
 return true;
}
}
