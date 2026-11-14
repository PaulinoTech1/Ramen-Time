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
  {"The mature trees at the edge do the real work. I just trim what the wind leaves behind.",
   "City Hall stone looks different in morning light. Pale, almost warm, then it goes gray by noon.",
   "The oval path drains after rain. The lawn does not, so I wear boots on wet days."},3},
 {AreaId::WorcesterCommon,"Owen","Walks the oval twice before work.",
  {"I walk the oval twice before work. The fountain is my turnaround point.",
   "The boy on the turtle never moves. I check every morning, just in case.",
   "Best thing about the Common: the clock tower tells you the time without asking your phone."},3},
 // Portland Street: the Printers Building (seven-story red-brown brick,
 // repeating tall dark windows), the pale Union Station twin towers seen at
 // a distance, the rail platform strip.
 {AreaId::PortlandStreet,"Bea","Ticket clerk on the station approach.",
  {"The twin towers are how I know I am nearly home. Pale stone, two of them, even in fog.",
   "The platform signs are polite liars. I read the board, then I ask the conductor.",
   "Seven floors of windows on the Printers Building. I stopped counting at forty and started over."},3},
 {AreaId::PortlandStreet,"Ray","Mason repointing brick on Portland Street.",
  {"I repoint brick on this street. The old mortar crumbles, the new mortar argues with it.",
   "The loading bay doors are recessed for a reason. A hand truck used to roll straight in.",
   "Red-brown brick on this side, pale stone across the way. Portland Street never picked a color."},3},
 // Southbridge Street: the tall neon tower (described, never quoted), the
 // Miss Ramen diner (cream siding, blue awning), Betty's, the mural wall.
 {AreaId::SouthbridgeStreet,"Nina","Server at Betty's.",
  {"Betty's runs on regulars. I know the orders before the door finishes swinging.",
   "The tower hums when the neon warms up. You stop hearing it, then you notice it again at midnight.",
   "The diner awning is blue and white stripes. Rain slides right off it, straight onto my shoes."},3},
 {AreaId::SouthbridgeStreet,"Cole","Maintains the neon tower lights.",
  {"I service the tower lights. The flame at the top goes out first and complains the loudest.",
   "The tower is the brightest thing on this street after dark. I climb up and it still surprises me.",
   "Neon is glass and gas and patience. Mostly patience."},3},
 // Quinsigamond Lake: the open water plane, the far shore of trees and
 // rooflines, the shore shelf, the 2,000-meter buoy lane, Regatta Point.
 {AreaId::QuinsigamondLake,"Willa","Kayaker on the north basin.",
  {"I paddle the north basin at dawn. The water is flat and the far shore is just a dark green line.",
   "The buoy lane is two thousand meters. I have never paddled it straight, not once.",
   "Regatta Point is where the rowers launch. I give them the right of way and they pretend not to notice."},3},
 {AreaId::QuinsigamondLake,"Ezra","Birdwatcher on the western shore.",
  {"The reeds hide more birds than the trees do. I count them and the lake counts me back.",
   "The far shore is Shrewsbury. The herons do not care which side they fish from.",
   "The shelf drops off past the stones. I stay on the gravel and let the fish keep their side."},3},
 // Technocopia lobby (44 Portland Street): narrow industrial entry, dark
 // stair-core door, reception table, elevator shaft, cement floor, rubber mat.
 {AreaId::TechnocopiaLobby,"Hana","Member hauling a toolbox upstairs.",
  {"Sign in at the table, elevator on the right. I have done it a hundred times and still check the sign.",
   "The rubber mat by the door eats mud. My boots are grateful, my toolbox is not.",
   "The stair-core door stays shut. Six floors is a long way to walk with a spool of wire."},3},
 {AreaId::TechnocopiaLobby,"Victor","Elevator technician for the building.",
  {"I maintain the elevator. It is louder than it should be and slower than it looks, and it works.",
   "The shaft well is the loudest part of the lobby. You learn to talk over it.",
   "The cement floor shows every scuff. The mat by the door is the only thing that forgives."},3},
 // Technocopia floor 6 (research): bright workfloor, square columns, high
 // glazing, workbench modules, overhead cable tray, bounded task zones, the
 // ramen lab bench, pegboard, offcuts.
 {AreaId::TechnocopiaResearch,"Dana","Cooling bench member on floor 6.",
  {"Cooling bench is mine. The fans hum, the broth bench steams, and the cable tray holds it all together.",
   "The aisles are wide for a reason. Try carrying a sheet of plywood through a narrow one.",
   "The square columns hold the roof and my pegboard. Both jobs matter."},3},
 {AreaId::TechnocopiaResearch,"Felix","Notebook bench archivist on floor 6.",
  {"My notebook has five stations in it. Electronics, fabrication, cooling, broth, and this bench.",
   "The offcuts stack is my library. Every failed cut teaches the next one.",
   "Floor six smells like sawdust and stock. I wrote that down once and nobody disagreed."},3},
 // Norwich Street: short older downtown side street, brick and stone
 // facades, tall ground-floor glazing, masonry lintels, narrow sidewalk
 // canyon, the Main Street vista, the Antiquarian Society marker (its true
 // home is 185 Salisbury Street, named in the line, not relocated).
 {AreaId::NorwichStreet,"Clara","Keeps the narrow bookshop with tall glazing.",
  {"My shop is the narrow one with the tall glazing. The light comes down in slices and lands on the books.",
   "The marker is for the Antiquarian Society, 185 Salisbury Street. People read it, then ask me where the building is.",
   "Norwich to Main is the fastest way downtown. My customers cut through and stay for an hour."},3},
 {AreaId::NorwichStreet,"Hugo","Mason repairing the street masonry.",
  {"I repair masonry on this street. The lintels outlived their builders and intend to keep doing it.",
   "The sidewalk is narrow and the daylight is narrower. I work in the morning slice.",
   "Every doorway on Norwich has a purpose, even the ones that stay shut all week."},3},
 // Market: the yellow awning and trim, the multi-story brick food hall
 // with lofts above, the Green Street sidewalk with planters and bollards.
 // Vera is a sidewalk walk-up, not a stallholder in the roster.
 {AreaId::Market,"Vera","Flower vendor at a sidewalk stall.",
  {"My stall is outside the yellow awning, not inside it. The planters do the decorating, I do the selling.",
   "The market hall has lofts above it. I have never been up there, but the windows glow at night.",
   "The yellow bollards mark the edge of the sidewalk. Everybody respects them, mostly."},3},
 // Canal: heavy mill frontage, the tight mill-street canyon, the buried
 // canal trace marked by the blue stone inlay in the paving.
 {AreaId::Canal,"Irene","Mill archivist who walks Harding Street.",
  {"The canal is buried under Harding Street. The blue stone inlay marks where the water used to run.",
   "Three stories of mill brick, window grids like a ledger. I count the panes when I am bored.",
   "The street is a canyon of brick. The granite curbs are older than the asphalt and proud of it."},3},
 // Kelley Square: the peanut islands (granite median walls, ornamental
 // grasses, red brick paver crosswalks), painted wall signs on red brick,
 // the three-decker and the highway signs.
 {AreaId::KelleySquare,"Otis","Tends the grasses on the peanut islands.",
  {"I tend the grasses on the peanut islands. The granite walls hold the soil, the soil holds the grasses.",
   "The brick pavers are red and the tactile strips are yellow. You can cross with your eyes closed, but do not.",
   "The pizza sign is painted on the brick four stories up. You can read it from anywhere in the square."},3},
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
