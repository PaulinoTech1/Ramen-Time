// District identity (in-world detail pass B, 2026-12-09): one table
// that gives every area a canonical name, a street-sign line, a
// landmark, an ambient routine, and time-of-day plus rain atmosphere
// lines, so each district reads as itself in text before graphics.
//
// Naming contract: canonicalName must equal areaShortName(area), the
// kAreas derivation the banner, map, and objective already print, so
// this table can never drift from the names in play. guidanceName
// pins the guidanceAreaName short form where it differs on purpose
// (Canal District, Technocopia Research). Colloquial Worcester forms
// in dialogue (Lake Quinsigamond, Lake Quinsig, Woostah) are speech,
// not signage, and stay as authored.
//
// Pure data and pure functions: no save impact, no checksum impact,
// no new subsystem. Consumers: living_chatter.h atmosphere notes,
// pedestrians.h routine pacing, session.h arrival banner.
#pragma once
#include <array>
#include <string>
#include "world.h"
namespace ramen {
struct DistrictIdentity {
 AreaId area;
 const char* canonicalName; // == areaShortName(area), test-pinned
 const char* guidanceName;  // == guidanceAreaName(area), test-pinned
 const char* signText;      // street-sign line: name plus cross streets
 const char* landmark;      // the one thing a local points at
 const char* routine;       // ambient pedestrian character, in words
 int pausePercent;          // pedestrian arrival-pause chance, 10..45
 float speedScale;          // pedestrian walk speed factor, 0.8..1.2
 const char* morning;
 const char* midday;
 const char* evening;
 const char* lateNight;
 const char* rain;
};
inline constexpr std::array<DistrictIdentity,12> kDistrictIdentities{{
 {AreaId::Market,"Worcester Public Market","the Market",
  "WORCESTER PUBLIC MARKET - 160 Green Street, Portland Street west, Canal District east",
  "the Kuru Kuru Ramen Counter, first shop in the city and number one, bar none",
  "market regulars doing the counter circuit",25,1.0f,
  "Market shutters rattle up and the first broth of the day perfumes the hall.",
  "Lunch lines braid around the counters and every stool in the Market is spoken for.",
  "The Market lights come on stall by stall as the dinner crowd drifts in from Portland Street.",
  "One counter lamp stays lit in the Market, simmering for whoever the night sends.",
  "Rain drums the Market roof while regulars shake out umbrellas over steaming bowls."},
 {AreaId::Canal,"Canal Ramen District","Canal District",
  "CANAL RAMEN DISTRICT - Harding Street, buried Blackstone Canal trace",
  "the blue paving trace of the buried Blackstone Canal",
  "canal walkers tracing the buried waterway",35,0.9f,
  "Morning mist sits on the blue paving where the Blackstone Canal used to run.",
  "Canal District counters fill with Harding Street crews on their lunch break.",
  "Lanterns reflect on the canal trace paving as the evening bowls come out.",
  "The buried canal is quiet at night, but the broth pots along Harding Street are not.",
  "Rain darkens the blue canal paving until the buried waterway almost looks wet again."},
 {AreaId::KelleySquare,"Kelley Square","Kelley Square",
  "KELLEY SQUARE - Main Street north, Grafton Street south, negotiations always",
  "the square itself, the circle, the negotiations",
  "drivers and diners negotiating the square on foot",15,1.15f,
  "Kelley Square wakes up negotiating: five streets, one circle, no agreement.",
  "Midday at Kelley Square means horns, hand signals, and a bowl eaten standing up.",
  "Evening traffic circles Kelley Square while the ramen signs take over the skyline.",
  "Late night Kelley Square is empty enough to hear your own footsteps cross it.",
  "Rain slicks Kelley Square and every driver suddenly discovers patience."},
 {AreaId::WorcesterCommon,"Worcester Common","Worcester Common",
  "WORCESTER COMMON - Main Street south, Highland Street north, est. 1669",
  "Burnside Fountain and Turtle Boy at the center of the Common",
  "Common strollers looping the fountain paths",40,0.85f,
  "Joggers circle Worcester Common while Turtle Boy watches the sun clear City Hall.",
  "The Common fills with lunch blankets, fountain spray, and opinions about broth.",
  "Golden hour on Worcester Common turns every bowl steam into a small weather event.",
  "The Common empties to fountain sounds and one stubborn tonkotsu cart.",
  "Rain rings the Burnside Fountain basin and the Common paths shine like broth."},
 {AreaId::PortlandStreet,"Portland Street","Portland Street",
  "PORTLAND STREET - Union Station east, Technocopia at number 44",
  "Union Station, opened 1911, at the east end of the street",
  "commuters and makers cutting between station and Technocopia",15,1.2f,
  "Portland Street runs on train time: coffee, timetables, and a quick bowl to go.",
  "Makers spill out of Technocopia at midday and argue about noodles on the sidewalk.",
  "Union Station glows at the end of Portland Street as the evening trains roll in.",
  "Portland Street after midnight belongs to night-shift bakers and broth couriers.",
  "Rain hisses on Portland Street while the station clock keeps its own counsel."},
 {AreaId::TechnocopiaLobby,"Technocopia Lobby","Technocopia Lobby",
  "TECHNOCOPIA - 44 Portland Street, lobby and directory, elevator right",
  "the lobby directory, equal parts makerspace and menu",
  "members signing in with projects under one arm",25,1.0f,
  "The Technocopia lobby smells of coffee, solder, and somebody's breakfast ramen.",
  "Lobby traffic peaks at midday: tours, deliveries, and a debate about broth viscosity.",
  "Evening classes file through the lobby carrying toolboxes and takeout bowls.",
  "The lobby lights dim to the directory glow and the elevator hum.",
  "Wet footprints cross the lobby tiles in a dotted line to the elevator."},
 {AreaId::TechnocopiaResearch,"Technocopia Ramen Research","Technocopia Research",
  "TECHNOCOPIA RAMEN RESEARCH - Floor 6, programming, chemistry, tasting",
  "the Floor 6 tasting bench, where broth meets instrumentation",
  "researchers moving between benches with clipboards and spoons",30,0.9f,
  "Floor 6 starts with calibration: scales zeroed, broth refractometer warmed up.",
  "Midday tastings on Floor 6 are blind, scored, and taken very seriously.",
  "Evening experiments simmer under hoods while the whiteboard fills with noodle math.",
  "One Floor 6 bench stays lit late, chasing a broth result that will not repeat.",
  "Rain on the Floor 6 windows, steam on the glass, data on the clipboard."},
 {AreaId::SouthbridgeStreet,"Southbridge Street","Southbridge Street",
  "SOUTHBRIDGE STREET - Miss Ramen west, Hurricane Betty's east",
  "Miss Ramen, a 1948 lunch car under the elevated railroad",
  "diner regulars and Betty's crowd sharing one sidewalk",30,0.95f,
  "Southbridge Street wakes to Miss Ramen coffee and the first train overhead.",
  "The lunch car line and the Betty's line merge at midday and sort themselves out.",
  "Neon from both sides of Southbridge Street argues about where dinner happens.",
  "Southbridge Street late night is a lunch car window and a long quiet block.",
  "Rain rattles the elevated railroad over Southbridge Street and the awnings drip in rhythm."},
 {AreaId::NorwichStreet,"Norwich Street","Norwich Street",
  "NORWICH STREET - Foster Street north, Elm Park west",
  "the American Antiquarian Society, founded 1812, at the north end",
  "quiet walkers and the occasional hungry shuffle",20,0.9f,
  "Norwich Street is hushed in the morning, all brick, archives, and broth steam.",
  "A few readers drift out of the Antiquarian Society at midday, blinking at the light.",
  "Evening settles early on Norwich Street; the ramen signs do the talking.",
  "Norwich Street at night could pass for a film set, and once did.",
  "Rain on Norwich Street turns the whole block into a black-and-white photograph."},
 {AreaId::QuinsigamondLake,"Quinsigamond Lake","Quinsigamond Lake",
  "QUINSIGAMOND LAKE - Regatta Point, rowed since 1857",
  "the 2,000-meter rowing course at Regatta Point",
  "rowers, shoreline walkers, and broth tasters at the shallows",35,0.85f,
  "Shells slice the morning lake while coaches call splits from the shore path.",
  "Midday sun flattens Quinsigamond Lake to a sheet of hammered tin.",
  "Evening light runs gold down the rowing course toward Regatta Point.",
  "The lake goes black and patient at night, holding the shore lights upside down.",
  "Rain stipples Quinsigamond Lake and the regatta buoys bob like dumplings."},
 {AreaId::ShrewsburyStreet,"Shrewsbury Street","Shrewsbury Street",
  "SHREWSBURY STREET - Restaurant Row, Grafton Street north",
  "Restaurant Row, awning after awning of broth bars",
  "Restaurant Row grazers comparing menus window by window",20,1.05f,
  "Shrewsbury Street preps in public: crates, chalkboards, and stockpots on the curb.",
  "Restaurant Row at midday is a contact sport played with menus.",
  "Evening on Shrewsbury Street means every awning lit and every table argued over.",
  "Late night Shrewsbury Street keeps one broth bar open for the industry crowd.",
  "Rain hisses off the Restaurant Row awnings and the whole street smells like dinner."},
 {AreaId::ElmPark,"Elm Park","Elm Park",
  "ELM PARK - Highland Street, ponds and red footbridges, est. 1854",
  "the red footbridges over the Elm Park ponds",
  "park walkers, dog people, and cat diplomats",45,0.8f,
  "Elm Park opens with dog walkers, pond mist, and the first footbridge crossings.",
  "Midday Elm Park belongs to picnic blankets and very confident squirrels.",
  "Evening light catches the red footbridges and the pond goes copper.",
  "Elm Park at night is pond sounds, path lamps, and one late ramen kiosk.",
  "Raindrops dimple the Elm Park ponds beneath the red footbridges."},
}};
inline const DistrictIdentity* districtIdentity(AreaId area) {
 for(const auto& d:kDistrictIdentities) if(d.area==area) return &d;
 return nullptr;
}
inline std::string districtSignText(AreaId area) {
 const auto* d=districtIdentity(area);
 return d?std::string(d->signText):std::string{};
}
} // namespace ramen
