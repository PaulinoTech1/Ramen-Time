#pragma once
#include <array>
#include <string>
#include "southbridge_npcs.h"
#include "walkup_speakers.h"
#include "wave2_residents.h"
#include "worcester_npcs.h"
namespace ramen {
// NAMED NPC CONDITIONS (depth pass 2). Roster and Southbridge locals
// keep hour windows, but walk-up speakers and Wave 2 residents stand
// their spots around the clock and in any weather, and their rotating
// lines never noticed: lunch-break sketching at 3 AM, shore walks in
// a downpour, neon after dusk at noon. Talking now appends one short
// condition coda in the speaker's own voice when it is raining on
// them or when the city is in its night hours (22:00-06:00). Rain
// outranks night when both hold. An empty entry means that person
// never carries that coda: indoor roster staff do not comment on
// rain they cannot feel, scheduled locals are absent at night so
// they have no night line, and only Geno, present around the clock,
// carries a roster night line. Codas are transient text only: no
// familiarity, no save record, rotation and liberation lines are
// untouched. Every coda is unique to its speaker; the test pins
// uniqueness, the empty pattern, and no em dashes.
enum class NpcCondition { None, Rain, Night };
inline NpcCondition npcConditionNow(bool raining,int hour) {
 if(raining) return NpcCondition::Rain;
 // A corrupt hour fabricated night (depth 6); no coda instead.
 if(hour<0 || hour>23) return NpcCondition::None;
 if(hour>=22 || hour<6) return NpcCondition::Night;
 return NpcCondition::None;
}
// Walk-up codas in spot-table order. Rain is empty for the ten
// Technocopia speakers (indices 12-17, 29-32): they are indoors.
inline constexpr std::array<const char*,kWalkupSpeakerCount> kWalkupRainCodas{{
 "Rain stipples the basin and the turtle wears it better than I do.", // Ruth
 "Rain on fresh-cut grass. The oval smells like a lawn again.", // Marcus
 "Rain on the green and my sandwich is getting soggy. Lunch finds a way.", // Fern
 "Rain beads on the brick and the windows fog from the inside. Portland weather.", // Sal
 "Rain on the platform approach. My train will be late and wet about it.", // Denise
 "Rain washes the platform edge for me. I sweep anyway. Habit.", // Walt
 "Rain on the awning, coffee inside. Diner weather, best weather.", // Carla
 "Rain darkens the brick and the mural face looks like it is thinking.", // Marco
 "Rain makes the neon bleed down the sidewalk. Night crew calls that decoration.", // Selma
 "Rain rings the buoy lane. Rowers call that texture.", // Tom
 "Rain dimples the shelf. Fish rise for it. I wait for it.", // Grace
 "Rain on the shore path. The loose plank floats a little. I step wider.", // Henry
 "", // Sam (indoors)
 "", // Nadia (indoors)
 "", // Leo (indoors)
 "", // Farah (indoors)
 "", // Gus (indoors)
 "", // Kit (indoors)
 "Rain on the marker stone. Archives survive worse than weather.", // Ada
 "Rain does half my glazing work and leaves the other half streaked.", // Frank
 "Rain in the canyon. Single file, hoods up, Norwich rules.", // Molly
 "Rain through the mature canopy. The trees drink first, we get the rest.", // Iris
 "Rain on the oval. The boy on the turtle has seen wetter centuries.", // Owen
 "Rain on the platform signs. They still lie, just with droplets.", // Bea
 "Rain finds every bad mortar joint I have not repointed yet.", // Ray
 "Rain drives the regulars in early. Betty's fills up fast when it pours.", // Nina
 "Rain hisses on the tower glass. Neon and rain, glass and gas and weather.", // Cole
 "Rain stipples the north basin. Flat water is a rumor today.", // Willa
 "Rain brings the herons closer to the reeds. Even birds want cover.", // Ezra
 "", // Hana (indoors)
 "", // Victor (indoors)
 "", // Dana (indoors)
 "", // Felix (indoors)
 "Rain slices down the canyon and lands on my shop step. Books stay dry.", // Clara
 "Rain tests the lintels. They have passed this test for a century.", // Hugo
 "Rain on the stall awning. Flowers love it. Flower sellers negotiate.", // Vera
 "Rain over the buried canal. The blue inlay shines like the water remembered.", // Irene
 "Rain settles the peanut-island soil. Grasses approve. I supervise.", // Otis
}};
inline constexpr std::array<const char*,kWalkupSpeakerCount> kWalkupNightCodas{{
 "Night sketching is mostly memory and lamplight. The turtle keeps still for both.", // Ruth
 "Night shift on the Common is just me, the oval, and the clock lying five minutes fast.", // Marcus
 "Night on the green. My lunch bench becomes a thinking bench after dark.", // Fern
 "Night windows on Portland Street. Seven floors, half of them dreaming.", // Sal
 "Night platform. The towers glow and the signs finally stop promising.", // Denise
 "Night sweeping. The platform edge is mine until the first train argues.", // Walt
 "Night diner hours. Coffee tastes more honest after midnight.", // Carla
 "Night is when the mural face does its best work. Neon light, no audience.", // Marco
 "Night crew hours. This street finally sounds like itself.", // Selma
 "Night water. The buoys blink and the lane belongs to nobody.", // Tom
 "Night fishing is mostly listening. The shelf keeps its secrets after dark.", // Grace
 "Night shore walk. I know every plank by feel now.", // Henry
 "Night desk. Sign in, elevator on the right, city asleep on the left.", // Sam
 "Night crate run. The elevator sounds louder when the building sleeps.", // Nadia
 "Night visit. The lobby is smaller and the elevator is still louder.", // Leo
 "Night bench. The cable tray hums and the timer beeps for an audience of one.", // Farah
 "Night fabrication. Pegboard shadows and one good lamp.", // Gus
 "Night batch in the notebook. Broth keeps its own hours.", // Kit
 "Night archives. The marker stone holds the day's warmth a while.", // Ada
 "Night glazing reflects the street back at itself. I wash the day off tomorrow.", // Frank
 "Night shortcut. Norwich to Main, lamplight the whole way.", // Molly
 "Night canopy. The mature trees hold the dark up off the paths.", // Iris
 "Night oval. Two laps, no witnesses, turtle still winning.", // Owen
 "Night board at the station. Fewer trains, same honest towers.", // Bea
 "Night brickwork cools slow. Mortar sets while the street sleeps.", // Ray
 "Night regulars at Betty's. Orders get simpler after midnight.", // Nina
 "Night tower work. The flame at the top is my office light.", // Cole
 "Night basin. I paddle by shore lights and memory.", // Willa
 "Night reeds. The herons roost and the lake goes quiet.", // Ezra
 "Night sign-in. Six floors up, somebody is always still working.", // Hana
 "Night elevator. It rests between floors like it is thinking.", // Victor
 "Night cooling bench. Fans hum lower when nobody is watching.", // Dana
 "Night notebook. Five stations, all asleep, all logged.", // Felix
 "Night bookshop window. The tall glazing keeps the light in slices.", // Clara
 "Night masonry. Stone holds the day longer than people do.", // Hugo
 "Night stall is closed, but the flowers and I keep an eye on the hall.", // Vera
 "Night over Harding Street. The buried canal runs dark under all of it.", // Irene
 "Night on the islands. Grasses, granite, and traffic thinking it owns the square.", // Otis
}};
// Wave 2 residents, table order: Nonno Gianni, Valerie, Dante,
// Carmela, Maeve, Arthur, Jules, Tessa.
inline constexpr std::array<const char*,kWave2ResidentCount> kWave2RainCodas{{
 "NONNO GIANNI: Rain on Restaurant Row. The awnings earn their keep today.",
 "VALERIE: Rain empties the patios and fills the dining rooms. Trade you one for the other.",
 "DANTE: Rain steams off the back alley. Pork bones and weather, same cloud.",
 "CARMELA: Rain run on the East Side Trail. Puddles are just interval training.",
 "MAEVE: Rain rings the pond paths. Sketching water on water today.",
 "ARTHUR: Rain sends the ducks under the footbridge. Sensible birds.",
 "JULES: Rain on pond ice, or pond water. Either way I check it myself.",
 "TESSA: Rain walks with two dogs. The beagle votes yes, the other votes porch.",
}};
inline constexpr std::array<const char*,kWave2ResidentCount> kWave2NightCodas{{
 "NONNO GIANNI: Night on Shrewsbury Street. Garlic oil and lamplight, best block in the dark too.",
 "VALERIE: Night patio shift. The griffins keep watch and I keep the tables.",
 "DANTE: Night line break. The neon does the talking after dark.",
 "CARMELA: Night cooldown on the trail. Seven hills, all of them quieter now.",
 "MAEVE: Night sketching by the footbridge. The arch frames the street lights.",
 "ARTHUR: Night benches. Highland Street sleeps and the pond keeps watch.",
 "JULES: Night pond check. Ice or water, the park tells the truth after dark.",
 "TESSA: Night dog walk past the three-deckers. Porch lights all the way home.",
}};
// Roster codas in NpcId order. Rain only for the outdoor four (Dev,
// Mr. Vance, Ana and Ben, Priya); night only for Geno.
inline constexpr std::array<const char*,kNpcCount> kRosterRainCodas{{
 "", // Mara (indoors)
 "", // Chef Okafor (indoors)
 "\"Rain.\" \"Still long.\" \"Wetter, though.\"", // Dev
 "", // Mr. Abernathy (indoors)
 "\"Rain is good for business. People come in to get dry and stay to spend.\"", // Mr. Vance
 "", // Silas (indoors)
 "\"Rain.\" \"We are sharing an umbrella.\" \"We are sharing my umbrella.\" \"Details.\"", // Ana and Ben
 "\"Rain makes the canal path slick. Walk careful, okay?\"", // Priya
 "", // Geno (counter)
}};
inline constexpr std::array<const char*,kNpcCount> kRosterNightCodas{{
 "", "", "", "", "", "", "", "",
 "\"Night is for broth and patience. Eat, then sleep. Training resumes at dawn.\"", // Geno
}};
// Southbridge locals, table order: June, Rosa, Tomas, Eddie. All
// four keep daytime windows, so rain codas only.
inline constexpr std::array<const char*,kSouthbridgeNpcCount> kSouthbridgeRainCodas{{
 "\"Rain on the diner car. Sounds like applause on the roof.\"",
 "\"Rain washes the street clean. Kitchens could learn from that.\"",
 "\"Rain on break. Even the board cannot schedule this away.\"",
 "\"Rain outside Betty's. One bowl weather. Same as every weather.\"",
}};
// The coda for one speaker under one condition, or "" when that
// person carries none. Kinds mirror AjitamaSpeakerKind plus Wave2.
enum class NpcCodaKind { Roster, Walkup, Southbridge, Wave2 };
inline const char* npcConditionCoda(NpcCodaKind kind,int key,NpcCondition condition) {
 // A corrupt condition fabricated the night coda (depth 6).
 if(condition!=NpcCondition::Rain && condition!=NpcCondition::Night) return "";
 const bool rain=condition==NpcCondition::Rain;
 switch(kind) {
  case NpcCodaKind::Walkup:
   if(key<0 || key>=kWalkupSpeakerCount) return "";
   return rain?kWalkupRainCodas[static_cast<std::size_t>(key)]:kWalkupNightCodas[static_cast<std::size_t>(key)];
  case NpcCodaKind::Wave2:
   if(key<0 || key>=kWave2ResidentCount) return "";
   return rain?kWave2RainCodas[static_cast<std::size_t>(key)]:kWave2NightCodas[static_cast<std::size_t>(key)];
  case NpcCodaKind::Roster:
   if(key<0 || key>=kNpcCount) return "";
   return rain?kRosterRainCodas[static_cast<std::size_t>(key)]:kRosterNightCodas[static_cast<std::size_t>(key)];
  case NpcCodaKind::Southbridge:
   if(key<0 || key>=kSouthbridgeNpcCount || !rain) return "";
   return kSouthbridgeRainCodas[static_cast<std::size_t>(key)];
 }
 return "";
}
// Append the coda as its own line when one exists; otherwise the
// talk text is returned unchanged.
inline std::string withNpcConditionCoda(std::string text,NpcCodaKind kind,int key,NpcCondition condition) {
 const char* coda=npcConditionCoda(kind,key,condition);
 if(coda==nullptr || !*coda) return text;
 text+="\n"; text+=coda;
 return text;
}
} // namespace ramen
