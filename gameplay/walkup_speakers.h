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
#include <string>
#include "area_dialogue.h"
#include "area_dialogue_more.h"
#include "boss_registry.h"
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
// Feel Alive D1: one liberation line per speaker, in spot-table order.
// A speaker in a liberated area shows this line once per session, then
// the ordinary rotation resumes. The lines are generic district-relief
// lines in each speaker's voice: no boss names anywhere (C2), even
// though a defeated boss is discovered, because background characters
// would not name bosses. Vera's "the chicken" is the public opening
// story, the same story knowledge the guide keeps. The lines claim no
// quest, no reward, and no resolution beyond the district feeling
// like itself again. Transient like the rotation: never saved.
inline constexpr std::array<const char*,38> kWalkupLiberatedLines{{
 "The Common feels like itself again. I drew the fountain twice today and the turtle let me finish both.", // Ruth
 "Mowed the oval this morning and nothing argued with me. The lawn forgives a lot, and today it did.", // Marcus
 "Twenty minutes, a sandwich, and the fountain, and nobody hurrying past like something was wrong. That is my whole lunch plan, back to normal.", // Fern
 "Seven floors of windows, same rhythm, and the street sounds like itself again. I counted them twice, just to enjoy it.", // Sal
 "The station towers, the platform signs, and a morning that minds its own business. Portland Street feels like a shortcut again, not a detour.", // Denise
 "Swept the platform edge and the metal strip stayed clean all morning. The street cannot decide what it wants to be, but today it decided calm.", // Walt
 "Cream siding, blue awning, and a street that lets you hear the coffee. This diner has not changed, and Southbridge finally caught up.", // Carla
 "I paint what the street gives me, and today the street gave me quiet. The face on the wall looks pleased with itself.", // Marco
 "The tower buzzes, the neon warms up, and the night crew gets the street to itself again. Southbridge belongs to us after dark, like it should.", // Selma
 "Two thousand meters of buoys and not a ripple out of place. The lake does not forgive a crooked stroke, but today it forgave everything.", // Tom
 "The shelf, the reeds, the water the color of weak tea, and nothing stirring it up. Lake Park side is better in the evening, and today it was better all day.", // Grace
 "I walk the shore every morning. Today the buoy lane was just a mile marker again, and the loose plank was the only thing out of place.", // Henry
 "Sign in at the table, elevator on the right, and the controller on six finally behaving. Same as yesterday, only working.", // Sam
 "This crate is all aluminum extrusion and good intentions, and the elevator agreed the whole way up. Floor six feels fixed.", // Nadia
 "First time here since they fixed the controller, they tell me. The lobby is smaller than I expected and the elevator is louder, and everybody is pleased about it.", // Leo
 "This bench is electronics, and the ramen lab timer finally beeps on schedule. The cable tray carries everything, and today everything works.", // Farah
 "Pegboard, offcuts, and a controller that stopped arguing. Five stations, one floor, and the broth bench smells like broth again.", // Gus
 "I log every batch, and today's batch logged itself clean. The notebook outlasts the broth, and the broth finally behaves.", // Kit
 "The marker is for the Antiquarian Society, and the street is a shortcut with good bones again. Brick, stone, and nothing in a hurry.", // Ada
 "Tall glazing, canyon light in slices, and a street that lets you wash in peace. Morning is the good side, and today both sides were good.", // Frank
 "Norwich to Main is the fastest way downtown, and today it was just a walk. The street never changes, which is why I trust it, and today I trusted it twice.", // Molly
 "The mature trees do the real work, and today the wind left nothing behind to trim. City Hall stone in morning light, pale and warm, like it used to be.", // Iris
 "I walk the oval twice before work. The boy on the turtle never moves, the clock tower tells the time, and today nothing else needed checking.", // Owen
 "The twin towers are how I know I am nearly home, and the platform signs told the truth today. I read the board and did not need to ask.", // Bea
 "I repoint brick on this street. The old mortar crumbles, the new mortar argues, and today the wall just stood there being a wall.", // Ray
 "Betty's runs on regulars, and the regulars all came back at once. I knew the orders before the door finished swinging, and the tower hummed along.", // Nina
 "I service the tower lights. The flame at the top stayed lit all night, and the street stayed bright without complaining. Neon is glass and gas and patience, and today it was mostly glass and gas.", // Cole
 "I paddle the north basin at dawn. The water was flat, the far shore was just a dark green line, and I paddled it straight for once.", // Willa
 "The reeds hide more birds than the trees do, and today the herons fished both sides without a care. I counted them and the lake counted me back, and we agreed.", // Ezra
 "Sign in at the table, elevator on the right, and six floors up the controller hums like it means it. I still check the sign, out of habit.", // Hana
 "I maintain the elevator. It is louder than it should be and slower than it looks, and today it worked, and so did everything on six.", // Victor
 "Cooling bench is mine. The fans hum, the broth bench steams, and the controller finally stopped making the cable tray buzz. Both jobs matter, and both jobs are done.", // Dana
 "My notebook has five stations in it, and today I wrote 'fixed' next to the controller. The offcuts stack approves. Floor six smells like sawdust and stock, like always.", // Felix
 "My shop is the narrow one with the tall glazing. The light came down in slices and landed on the books, and the street outside minded its own business for once.", // Clara
 "I repair masonry on this street. The lintels outlived their builders, the sidewalk stayed narrow, and today the daylight was generous.", // Hugo
 "My stall is outside the yellow awning, and the market hall sounds like a market again. The planters do the decorating, the chicken stays beaten, and I do the selling.", // Vera
 "The canal is buried under Harding Street, and the blue stone inlay marks where the water used to run. Today the canyon of brick felt like a street again, not a held breath.", // Irene
 "I tend the grasses on the peanut islands. The granite walls hold the soil, the soil holds the grasses, and today the square held still long enough to enjoy it.", // Otis
}};
// Recognition lines (named NPC depth, 2026-12-09), spot-table order.
// Walk-up speakers have no familiarity record, so recognition is
// transient like the rotation: once a player has heard a speaker's
// whole rotation and comes back, that talk gains this coda, once per
// session. It claims no quest, no reward, and no saved fact; a
// Continue re-arms it, exactly like the liberation lines.
inline constexpr std::array<const char*,38> kWalkupRecognitionLines{{
 "You keep stopping at this bench. I will save you the fountain side of it.", // Ruth
 "You walk the oval enough that the lawn knows your shoes. So do I.", // Marcus
 "Lunch regular. Same bench, same fountain. I respect a routine.", // Fern
 "You count windows too, or you just like the street. Either way, welcome back.", // Sal
 "Platform regular. If the signs lie to you again, I will hear about it first.", // Denise
 "You sweep past here often enough. Mind the clean strip, it is yours too now.", // Walt
 "Counter seat has your shape in it by now. Coffee first, questions later.", // Carla
 "You look at the wall every time. The face appreciates an audience.", // Marco
 "Night crew recognizes night crew. You are on the list now.", // Selma
 "Shore regular. The buoys have stopped being surprised by you.", // Tom
 "You come back to this bank like the fish do. Quietly, and on schedule.", // Grace
 "Morning walker. The loose plank and I both expect you now.", // Henry
 "You sign in without being asked now. The table approves.", // Sam
 "Crate route regular. If the elevator stalls, you are helping me carry.", // Nadia
 "You were new here once. Now you point other visitors at the elevator.", // Leo
 "Bench visitor. I have started leaving the good stool out for you.", // Farah
 "You know the five stations by smell now. That makes you floor six people.", // Gus
 "Your visits are in the notebook. Page with the good batches.", // Kit
 "Archive regular. I keep the quiet-shops folder where you can reach it.", // Ada
 "Morning side, every time. The glazing and I have your schedule down.", // Frank
 "Shortcut regular. Norwich gets you to Main, and I get the credit.", // Molly
 "You check the trees like a volunteer. The Common notices that.", // Iris
 "Oval walker. Twice around, same as me. The turtle approves of us both.", // Owen
 "You read the board like a local now. Towers, signs, home.", // Bea
 "You watch mortar cure for fun. Masonry people recognize each other.", // Ray
 "Regular. I know your order and your stool. Do not move either.", // Nina
 "Tower lights, street bright, and you under them again. Good.", // Cole
 "Dawn paddler energy, even at this hour. The basin knows you.", // Willa
 "You count herons with me now. The lake counts us both back.", // Ezra
 "Toolbox route, sign-in sheet, elevator. You have the whole ritual down.", // Hana
 "You ride the loud elevator without flinching now. Maintenance respects that.", // Victor
 "Cooling bench regular. Fans hum, broth steams, you appear. Clockwork.", // Dana
 "You are a notebook entry now. 'Fixed, and keeps visiting.'", // Felix
 "Bookshop regular. The light lands on the same shelf when you come in.", // Clara
 "You look up at lintels. Most people never do. I remember that.", // Hugo
 "Stall regular. Flowers for the table, ramen after. I know the order.", // Vera
 "You walk the buried canal like you can hear it. Archivists notice.", // Irene
 "Island regular. Grasses, granite, and you. The square holds still for us.", // Otis
}};
inline const char* walkupRecognitionLine(int index) {
 if(index<0 || index>=kWalkupSpeakerCount) return "";
 return kWalkupRecognitionLines[static_cast<std::size_t>(index)];
}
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
inline const char* walkupLiberatedLine(int index) {
 if(index<0 || index>=kWalkupSpeakerCount) return "";
 return kWalkupLiberatedLines[static_cast<std::size_t>(index)];
}
// Feel Alive D1: is an area liberated, for the walk-up liberation
// lines? Market turns on the opening victory (the fight the whole
// district witnessed at the counter), not on the later rematch or the
// Broth Broker. The Technocopia floors turn on the repaired
// controller (ramenExeStage>=3), the durable state the engineer line
// already reads. Every other area turns on ALL of its trigger bosses
// being defeated. The area-to-boss mapping is derived from the boss
// prompt derivation in Session (the near* prompt block): a boss
// belongs to the area its trigger sits in. Susano has no area trigger
// and never counts. The defeated mask is passed in (this header is
// included by world.h, so it cannot include boss_progress.h without
// a cycle); the Session builds it from BossProgress. The mapping is
// pinned in tests/walkup_speakers_tests.cpp, so a moved trigger
// breaks the test loudly instead of silently changing a line.
inline bool walkupAreaLiberated(AreaId area,const std::array<bool,static_cast<std::size_t>(kBossCount)>& defeatedMask,bool openingVictory,int ramenExeStage) {
 if(area==AreaId::Market) return openingVictory;
 if(area==AreaId::TechnocopiaLobby || area==AreaId::TechnocopiaResearch) return ramenExeStage>=3;
 auto defeated=[&](BossId id){ return defeatedMask[static_cast<std::size_t>(id)]; };
 switch(area) {
  case AreaId::Canal: return defeated(BossId::KettleWarden) && defeated(BossId::TonkotsuTitan);
  case AreaId::PortlandStreet: return defeated(BossId::CensusHen) && defeated(BossId::RailConductor) && defeated(BossId::LanternFowl);
  case AreaId::QuinsigamondLake: return defeated(BossId::BrineMatriarch) && defeated(BossId::OrchardHen);
  case AreaId::WorcesterCommon: return defeated(BossId::ChalkComb) && defeated(BossId::BlizzardBroody) && defeated(BossId::Bellringer) && defeated(BossId::Glassbeak) && defeated(BossId::TruffleTyrant);
  case AreaId::NorwichStreet: return defeated(BossId::LatticeBantam);
  case AreaId::SouthbridgeStreet: return defeated(BossId::ChimneyRooster);
  case AreaId::KelleySquare: return defeated(BossId::ArchivistChick) && defeated(BossId::ChashuEmperor);
  default: return false;
 }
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
  const char* lib=kWalkupLiberatedLines[static_cast<std::size_t>(i)];
  if(lib==nullptr || !*lib) return false;
  const char* rec=kWalkupRecognitionLines[static_cast<std::size_t>(i)];
  if(rec==nullptr || !*rec) return false;
  if(std::abs(spot.x)>7.f || std::abs(spot.z)>9.28f) return false;
 }
 return true;
}
// Transient line rotation: one line index per speaker, session-local,
// never saved. Talk returns the current line and advances, cycling
// through the speaker's lines in authored order. A bad index returns
// "" and mutates nothing. Feel Alive D1: when the caller's area is
// liberated, the first talk shows the speaker's liberation line once
// per session without advancing the rotation; the next talk resumes
// the ordinary rotation at the line it would have shown. The shown
// flags are transient too: a Continue re-arms every liberation line.
struct WalkupState {
 std::array<int,kWalkupSpeakerCount> lineIndex{};
 std::array<bool,kWalkupSpeakerCount> liberatedShown{};
 // Ordinary talks heard this session, capped at lineCount+1 so the
 // recognition coda fires exactly once (on talk lineCount+1, the
 // first return after the full rotation). Liberation talks do not
 // count. Transient, never saved.
 std::array<int,kWalkupSpeakerCount> talkCount{};
 bool recognitionDue(int index) const {
  if(index<0 || index>=kWalkupSpeakerCount) return false;
  return talkCount[static_cast<std::size_t>(index)]==walkupLineCount(index);
 }
 std::string talk(int index,bool liberated=false) {
  if(liberated && index>=0 && index<kWalkupSpeakerCount && !liberatedShown[static_cast<std::size_t>(index)]) {
   liberatedShown[static_cast<std::size_t>(index)]=true;
   return walkupLiberatedLine(index);
  }
  const int count=walkupLineCount(index);
  if(count<=0) return "";
  auto& slot=lineIndex[static_cast<std::size_t>(index)];
  if(slot<0 || slot>=count) slot=0;
  std::string line=walkupLine(index,slot);
  slot=(slot+1)%count;
  auto& heard=talkCount[static_cast<std::size_t>(index)];
  if(heard<0 || heard>count+1) heard=heard<0?0:count+1; // corrupt count normalizes (depth 5)
  const bool recognition=heard==count;
  if(heard<count+1) heard++;
  if(recognition) {
   line+=" ";
   line+=walkupRecognitionLine(index);
  }
  return line;
 }
};
inline bool validWalkupState(const WalkupState& st) {
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const int slot=st.lineIndex[static_cast<std::size_t>(i)];
  if(slot<0 || slot>=walkupLineCount(i)) return false;
  const int heard=st.talkCount[static_cast<std::size_t>(i)];
  if(heard<0 || heard>walkupLineCount(i)+1) return false;
 }
 return true;
}
} // namespace ramen
