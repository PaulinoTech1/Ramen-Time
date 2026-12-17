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
  {
   "Eleven drawings of the boy on the turtle and the turtle wins every one.",
   "A rival is a mirror that charges rent.",
   "My stool. Forty years. Ask anyone."},3},
 {AreaId::WorcesterCommon,"Marcus","Groundskeeper for the Common.",
  {
   "The richest boughs hang lowest. Remember that before you brag about your broth.",
   "1850 convention plaque, right there, and most folks read it twice.",
   "The bowl empties. The man who emptied it does not."},3},
 {AreaId::WorcesterCommon,"Fern","Office worker eating lunch on the green.",
  {
   "Feeding people is the oldest argument against despair.",
   "Soldiers Memorial side is quieter, so I eat over there.",
   "Clock tower sounds different out here than from my desk."},3},
 // Portland Street: the Printers Building (seven-story red-brown brick,
 // repeating tall dark windows), the pale Union Station twin towers seen at
 // a distance, the rail platform strip.
 {AreaId::PortlandStreet,"Sal","Press operator in the Printers Building.",
  {
   "Seven floors, same window rhythm all the way up, I count on breaks.",
   "Ask the cook about the flood year. Then sit down, it takes a while.",
   "They were humble, those old cooks. Humble, and the chickens never came for them."},3},
 {AreaId::PortlandStreet,"Denise","Commuter on the station approach.",
  {
   "Twin towers, pale stone, first thing I look for.",
   "Train is never early, whatever the platform signs claim.",
   "Ask him about the contest. Watch which year he starts with."},3},
 {AreaId::PortlandStreet,"Walt","Sweeps the rail platform edge.",
  {
   "Platform edge gets swept every morning, rest is weather.",
   "Two kitchens, one street, forty years. Nobody has blinked.",
   "Before the eggs, this street was quiet. Nobody misses quiet."},3},
 // Southbridge Street: the tall neon tower (described, never quoted), the
 // Miss Ramen diner (cream siding, blue awning), Betty's, the mural wall.
 {AreaId::SouthbridgeStreet,"Carla","Cook in the diner.",
  {
   "Cream siding, blue awning, diner has not changed and neither have I.",
   "They say a man has never enjoyed the same bowl of ramen twice, because every bowl changes the man.",
   "Steps flush with the door, sit down and coffee finds you."},3},
 {AreaId::SouthbridgeStreet,"Marco","Paints the mural wall beside the tower.",
  {
   "That wall was blank a year. Now it has a face with opinions.",
   "Second-best bowl on the street is still a reason to wake up angry.",
   "Tower lights the whole street after dark, I paint in it sometimes."},3},
 {AreaId::SouthbridgeStreet,"Selma","Night-shift regular on Southbridge.",
  {
   "Tower buzzes warming up, and I miss it when it stops.",
   "Life is like a bowl of noodles. You can never really predict how they will fold.",
   "Greed and generosity use the same ladle. The hand decides."},3},
 // Quinsigamond Lake: the open water plane, the far shore of trees and
 // rooflines, the shore shelf, the 2,000-meter buoy lane, Regatta Point.
 {AreaId::QuinsigamondLake,"Tom","Rower on the buoy lane.",
  {
   "Two thousand meters of buoys and the lake hates a crooked stroke.",
   "I lost to that shop once. The bowl remembers, even if I pretend not to.",
   "Old men here still count bowls the old way. One, two, three. Then they stop talking."},3},
 {AreaId::QuinsigamondLake,"Grace","Angler on the western shore.",
  {
   "Shelf drops off past the stones, that is where the fish wait.",
   "Broth forgives almost everything except being ignored.",
   "Evening is better on the Lake Park side, wind drops flat."},3},
 {AreaId::QuinsigamondLake,"Henry","Walks the shore every morning.",
  {
   "Buoy lane is my mile marker, every morning.",
   "Time is the only ingredient you cannot buy more of at the market.",
   "She fed the whole street during the hard winter. One egg each. That is the story, that is all of it."},3},
 // Technocopia lobby (44 Portland Street): narrow industrial entry, dark
 // stair-core door, reception table, elevator shaft, cement floor, rubber mat.
 {AreaId::TechnocopiaLobby,"Sam","Front-desk volunteer in the lobby.",
  {
   "Sign in at the table, elevator right, exit left, same as yesterday.",
   "A bowl is a small room where nobody is alone.",
   "Stair-core door stays shut, elevator does the climbing."},3},
 {AreaId::TechnocopiaLobby,"Nadia","Member hauling a crate of parts upstairs.",
  {
   "Crate of aluminum extrusion, floor six, if the elevator agrees.",
   "Four in a bowl. In the before times that got you thrown out, or crowned. Depended on the street.",
   "Cement forgives a dropped wrench, toes do not."},3},
 {AreaId::TechnocopiaLobby,"Leo","First-time visitor to Technocopia.",
  {
   "First time here, lobby smaller than expected and the elevator louder.",
   "Three eggs is a feast. Nobody talks about four. There is nothing to talk about.",
   "His sign is bigger. Mine is older. The street decides."},3},
 // Technocopia floor 6 (research): bright workfloor, square columns, high
 // glazing, workbench modules, overhead cable tray, bounded task zones, the
 // ramen lab bench, pegboard, offcuts.
 {AreaId::TechnocopiaResearch,"Farah","Electronics bench tinkerer on floor 6.",
  {
   "Electronics bench, cable tray overhead carrying everything.",
   "Every mistake today is a part of tomorrow's recipe.",
   "Broth timer down the row beeps more than my multimeter."},3},
 {AreaId::TechnocopiaResearch,"Gus","Fabrication member on floor 6.",
  {
   "Pegboard, offcuts, lamp that points where I need it.",
   "A dull knife cuts the cook. A sharp one cuts only what it is told.",
   "Aisles are wide on purpose, try carrying plywood through a narrow one."},3},
 {AreaId::TechnocopiaResearch,"Kit","Broth-lab note-taker on floor 6.",
  {
   "Every batch gets logged, notebook outlasts the broth.",
   "A broth is not made in a day. Neither is the cook, he just pretends otherwise.",
   "The bowl can hold four. Whether the man can is another question."},3},
 // Norwich Street: short older downtown side street, brick and stone
 // facades, tall ground-floor glazing, masonry lintels, narrow sidewalk
 // canyon, the Main Street vista, the Antiquarian Society marker (its true
 // home is 185 Salisbury Street, named in the line, not relocated).
 {AreaId::NorwichStreet,"Ada","Archivist who minds the Society marker.",
  {
   "Antiquarian Society marker, 185 Salisbury Street. Building stays there, story travels.",
   "We send each other customers on slow days. Then we deny it.",
   "The bowl holds the broth, the broth holds the stories."},3},
 {AreaId::NorwichStreet,"Frank","Washes the tall storefront glazing.",
  {
   "Tall glazing below, converted windows above, I wash all of it.",
   "He copied my broth in the spring. By winter I was copying his.",
   "These blocks remember. Careful what you teach them."},3},
 {AreaId::NorwichStreet,"Molly","Cuts through Norwich to Main Street daily.",
  {
   "Norwich to Main, fastest way downtown, vista at the end.",
   "One egg starts the day, but four ends life.",
   "Sidewalk narrow, daylight narrower, single file and like it."},3},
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
