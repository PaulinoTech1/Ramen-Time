#pragma once
#include <array>
#include <cstddef>
#include <cstring>
#include "world.h"
namespace ramen {
// Lived-in Worcester remarks (2026-12-14). One short aside per entry of
// the owner's Worcester research doc ("Worcester, 1926 to 2026: events
// and artifacts for Ramen Time"), spoken by whoever the player is
// talking to in that district. They ride on ordinary talk: every third
// rotating talk line in a district gets the next aside from that
// district's pool. Nothing is gated, rewarded or saved; the city just
// keeps mentioning itself.
//
// Rules this table keeps (tests/worcester_remarks_tests.cpp checks them):
// - Real facts stay as the doc has them. Fiction is framed as a
//   speaker's own claim ("my uncle swears"), never as history.
// - Real businesses are described, not named (the repo's Miss Ramen
//   rule). Dead historical figures and public places can be named.
// - Living people are never named; the Holy Cross point guard is "the
//   point guard" until his fictional stand-in exists.
// - The three tragedies and the war memorials are not remark material.
//   They get quiet places of their own, with no joke attached.
struct WorcesterRemark {
 AreaId area;
 const char* id;   // doc entry this comes from, unique
 const char* line; // the aside, appended under the speaker's line
};

inline constexpr int kWorcesterRemarkCount = 111;
inline constexpr std::array<WorcesterRemark, kWorcesterRemarkCount> kWorcesterRemarks{{
 // Market (Green Street, the game's starting block)
 {AreaId::Market, "loom_works_tower", "That brick tower up Green Street was the loom works in the 1880s. Half this block cooks in the shadow of a loom."},
 {AreaId::Market, "lunch_car_auction", "When the lunch-car factory shut in '57, they auctioned everything in '61. My uncle swears he came home with a counter stool."},
 {AreaId::Market, "pie_bakery_founders", "Two Greek immigrants started the 4-inch pie bakery in 1924. Small pie, whole city."},
 {AreaId::Market, "pie_bakery_loom_works", "The 4-inch pie bakery is building in the old loom works now. Pies where the looms ran. This town never wastes a brick."},
 {AreaId::Market, "public_market", "Two dozen counters under one roof, right here on Green Street. In this town that means two dozen arguments about broth."},
 {AreaId::Market, "corn_syrup_spill", "Over in Gardner in '68, a barrel of corn syrup burst in the street and the candy shop crew scooped it up by hand. Nobody here wastes broth either."},
 {AreaId::Market, "wormtown", "Wormtown? People say a late-'70s DJ named it, a jab at the punk scene and at Beantown. Nobody agrees, which is the most Worcester part."},
 {AreaId::Market, "kunitz_walk", "The Kunitz poetry walk starts at the ballpark and passes Green Street. He grew up on Vernon Hill and was Poet Laureate at 95."},
 // Canal
 {AreaId::Canal, "crompton_park_field", "Crompton Park was the loom family's field. The widow sold it to the city in 1888, twelve and a bit acres of playground."},
 {AreaId::Canal, "crompton_park_1919", "By 1919 that park had shelters and a wading pool, and ball fields by '24. A century of lost balls in that grass."},
 {AreaId::Canal, "crompton_sled_knoll", "Winter, the kids sled the knoll in Crompton's southeast corner. Sixteen feet of hill. At eight years old it's a mountain."},
 {AreaId::Canal, "crompton_flooded_court", "Some winters volunteers flood a court at Crompton for skating. There's a photo of skaters in that park from 1951."},
 {AreaId::Canal, "crompton_skate_park", "The skate park at Crompton has a bowl and a snake run. The kids name their tricks after noodle folds now."},
 {AreaId::Canal, "green_island_triple_deckers", "Green Island triple-deckers: the owner on one floor, renters on two, three generations arguing on the stairs."},
 {AreaId::Canal, "green_island_rye", "A Millbury Street grocer used to get a 12-pound rye loaf by railway express from New York, every single day."},
 {AreaId::Canal, "green_island_waves", "Irish canal diggers, then Polish, Lithuanian, Puerto Rican and Vietnamese families. Same streets, a new bowl every generation."},
 {AreaId::Canal, "pie_store_canal", "The 4-inch pie people opened a shop on Canal Street in 2017, their first store in over twenty years."},
 {AreaId::Canal, "crompton_rebuilds", "They rebuilt the Crompton pool in 2010 with a slide and a shallow end, then the two courts in 2019. The park keeps getting a second wind."},
 // Kelley Square
 {AreaId::KelleySquare, "kelley_seven_streets", "Seven streets meet at Kelley Square. It was the scariest crossing in the state. Now it's a roundabout and we argue about that instead."},
 {AreaId::KelleySquare, "millbury_hotel_bar", "The old hotel bar at the top of Millbury Street is one of the oldest bar rooms in the city. There's a speakeasy room in its basement."},
 {AreaId::KelleySquare, "millbury_polish_market", "The Polish market on Millbury Street hangs kielbasa from the ceiling. Sauerkraut, imported jars, and everybody's aunt."},
 {AreaId::KelleySquare, "water_street_deli", "Water Street was a row of Jewish shops. A deli from 1920, rye and half-moon cookies across the way. Then the highway cut off the walk."},
 {AreaId::KelleySquare, "ballpark", "The ballpark seats 9,508. On game nights the broth carts follow the crowd like gulls follow a ferry."},
 {AreaId::KelleySquare, "cousy_court", "The court at Crompton Park carries a point guard's name, a Holy Cross kid who made the pros. The city put his marker up in '64."},
 {AreaId::KelleySquare, "cousy_foul_contest", "In '69 he took on all comers at the foul line for charity. Beat the point guard, help a kid. Nobody beat him, I bet."},
 {AreaId::KelleySquare, "green_island_diner", "Green Island used to gather at a little diner on Millbury Street. Every neighborhood needs one counter that knows your order."},
 {AreaId::KelleySquare, "quinsigamond_village", "Quinsigamond Village down the road was Swedish wire-mill families. Streets named Stockholm, Malmo, Halmstad."},
 // Worcester Common (downtown)
 {AreaId::WorcesterCommon, "downtown_mall", "The downtown mall opened in '71 on top of half the old downtown. Closed, came back as outlets, closed again, came down in 2011."},
 {AreaId::WorcesterCommon, "salem_square_bell", "The French-Canadian church in Salem Square came down a few years back. They kept the 3,500-pound bell."},
 {AreaId::WorcesterCommon, "smoke_shop_brain_trust", "The old smoke shop on Main had a back room the regulars called the brain trust. Three generations of one family behind the counter."},
 {AreaId::WorcesterCommon, "smoke_shop_oddities", "That smoke shop sold tennis rackets and music boxes too. Ask a philosopher where to buy a racket, you get a philosopher's answer."},
 {AreaId::WorcesterCommon, "pushkin_sister_city", "Worcester's been sister city to Pushkin, Russia, since 1987. Somewhere over there someone is arguing about broth too."},
 {AreaId::WorcesterCommon, "union_station_reopened", "The station reopened to trains in 2000, about $32 million later. Then they added an 820-foot platform."},
 {AreaId::WorcesterCommon, "diocese_1950", "The Diocese of Worcester was created in 1950. Quinsigamond Community College opened in 1963, the junior college back in 1938."},
 {AreaId::WorcesterCommon, "colleges_consortium", "The colleges here formed a consortium in '68. One long argument about which bowl near campus is best."},
 {AreaId::WorcesterCommon, "brain_trust_back_room", "The tobacco shop on Main sold rackets, music boxes and board games too. Three generations ran it. The regulars called the back room the brain trust."},
 {AreaId::WorcesterCommon, "weekly_since_76", "The weekly city magazine started in '76. Its bowl reviews have ended more friendships than any election."},
 // Portland Street (Main Street south)
 {AreaId::PortlandStreet, "market_building", "The Market Building on Main was billed as the biggest grocery building in the country. Look up: terracotta vegetables on the walls."},
 {AreaId::PortlandStreet, "market_building_medallions", "Those medallions on the Market Building? Farm produce in terracotta, 1914. Some folks collect them in photos like stamps."},
 {AreaId::PortlandStreet, "main_street_hardware", "The hardware store on Main opened in 1782 and sold oddball stuff until 2017. Somebody took home the last tape measure with its name."},
 {AreaId::PortlandStreet, "hardware_clerk", "One clerk at that hardware store worked there 35 years. You could ask him for a left-handed ladle and he'd find one."},
 {AreaId::PortlandStreet, "music_hall", "The music hall on Main opened in 1928 as a movie house. Now it's 2,160 seats of loud, and the pit gets hungry between sets."},
 {AreaId::PortlandStreet, "metal_festival", "Once a year the music hall hosts the big metal and hardcore festival. Best night of the year to sell broth by the quart."},
 {AreaId::PortlandStreet, "lunch_car_word", "Before about 1925 hardly anybody said diner. They were lunch cars, and Worcester built 651 of them."},
 {AreaId::PortlandStreet, "pawn_counter", "The pawn counter takes ladles as collateral. Don't ask how they price a ladle. Don't ask what happens if you never come back."},
 // Technocopia Lobby (industry)
 {AreaId::TechnocopiaLobby, "grinding_wheel", "A pottery worker named Sven Pulson made a grinding wheel of clay and emery in 1873. That wheel turned into a whole company."},
 {AreaId::TechnocopiaLobby, "grinding_wheel_sold", "The grinding-wheel works fought off a hostile takeover, then sold to a French company in 1990 anyway."},
 {AreaId::TechnocopiaLobby, "forge_1883", "The forge that started here in 1883 made loom crankshafts. By the war its parts were in every American combat plane."},
 {AreaId::TechnocopiaLobby, "great_press", "In '55 that forge built a 50,000-ton press in North Grafton. Biggest machine in the world back then. Imagine it on dough."},
 {AreaId::TechnocopiaLobby, "forge_sold", "The old forge got bought out in 2000. Over a century of Worcester steel, and it still has the 1883 in its bones."},
 {AreaId::TechnocopiaLobby, "capacitor_company", "Folks say the capacitor company was ours. Its home was North Adams. It did open a chip plant here in 1966, though."},
 {AreaId::TechnocopiaLobby, "umass_medical", "UMass Medical School was founded here in 1962. The grinding-wheel works went public the same year."},
 {AreaId::TechnocopiaLobby, "science_center", "The science center opened in 1971, the same year Mechanics Tower went up. Kids still drag their parents there."},
 // Technocopia Research (science and the suit makers)
 {AreaId::TechnocopiaResearch, "foundation_1944", "The Worcester Foundation opened in 1944. Pincus and Chang worked out the combined pill there in the 1950s."},
 {AreaId::TechnocopiaResearch, "foundation_brodie", "In 1971 Angela Brodie began work at the Foundation that led to aromatase inhibitors for breast cancer. Quiet lab, long reach."},
 {AreaId::TechnocopiaResearch, "rna_interference", "In '98 a UMass Medical researcher and a colleague showed how to switch off one chosen gene. Nobel in 2006. Worcester did that."},
 {AreaId::TechnocopiaResearch, "goddard_centennial", "March 16, 2026 was a hundred years since Goddard's rocket left the farm in Auburn. It rose about 41 feet. Everything starts small."},
 {AreaId::TechnocopiaResearch, "suit_mill_girdle", "In 1940 a Worcester knitting mill sewed a football bladder into a girdle so pilots wouldn't black out in hard turns."},
 {AreaId::TechnocopiaResearch, "suit_mill_founder", "The knitting-mill founder left high school junior year, on a promise of night classes. Then he dressed pilots for space."},
 {AreaId::TechnocopiaResearch, "suit_mill_antig", "That girdle became the first standard anti-G suit by 1943. One fighter group roughly doubled its kills wearing them."},
 {AreaId::TechnocopiaResearch, "suit_mill_gemini", "The suits on the first American spacewalks came out of that same Worcester mill. One hangs in the Smithsonian."},
 {AreaId::TechnocopiaResearch, "suit_mill_handsewn", "In 2013 they still sewed pressure suits by hand there, about four a month, from 2,800 pattern pieces."},
 {AreaId::TechnocopiaResearch, "suit_mill_headsets", "Those green headsets pilots wear? Worcester. Production started in 1975."},
 {AreaId::TechnocopiaResearch, "suit_mill_jump", "The suit for the 2012 jump from the edge of space was sewn across town. Four layers, about a hundred pounds."},
 // Southbridge Street
 {AreaId::SouthbridgeStreet, "hot_dog_counter", "The hot dog counter up the street turned 100 in 2018. Locals order theirs up. Don't ask, just say it."},
 {AreaId::SouthbridgeStreet, "neon_hand", "That neon hand over the hot dog counter went up in 1940, drawn by an immigrant sign maker. The city chipped in to restore it."},
 {AreaId::SouthbridgeStreet, "furniture_showroom", "The furniture store down Southbridge called itself the biggest showroom in New England. 200,000 square feet. Picture it empty."},
 {AreaId::SouthbridgeStreet, "miss_ramen_factory", "Miss Ramen was built in 1948 and set right across the street from the factory that made her. Never had far to go."},
 {AreaId::SouthbridgeStreet, "picture_palace", "The old picture palace at the top of Southbridge had 3,500 seats by '26. Went dark in '98, came back restored in 2008."},
 {AreaId::SouthbridgeStreet, "sunday_junk_hall", "Sundays there's an indoor junk sale on Quinsigamond Ave, down from Miss Ramen. Old bowls, broken ladles, a fold chart if you're lucky."},
 {AreaId::SouthbridgeStreet, "benchley_south_high", "Robert Benchley went to South High, then made a short called How to Sleep that won an Academy Award. Somebody make How to Eat Ramen."},
 {AreaId::SouthbridgeStreet, "route_146", "Route 146 went through in 1952. Half the trucks on it smell like somebody's lunch."},
 // Quinsigamond Lake
 {AreaId::QuinsigamondLake, "lake_park_gift", "Lake Park was a gift. Two men gave the city over a hundred acres of shore in 1884, and it helped pass the Parks Act that fall."},
 {AreaId::QuinsigamondLake, "lake_park_waiting", "Some say the city took about twenty years to accept that gift. A hundred acres, sitting there unopened like a takeout bag."},
 {AreaId::QuinsigamondLake, "lake_park_1956", "In '56 the state took 27 acres for the state park. The city kept 74, still its third-biggest park."},
 {AreaId::QuinsigamondLake, "tivnan_field", "There's a ball diamond in Lake Park called Tivnan Field. Nobody I ask knows who Tivnan was."},
 {AreaId::QuinsigamondLake, "coburn_court", "The fenced court near Coburn Avenue is where the night pickup games happen. Bring your own ball and your own broth."},
 {AreaId::QuinsigamondLake, "twin_sisters", "Out on the Lake Park trails there's a split boulder folks call the Twin Sisters, and the ruins of an old tower."},
 {AreaId::QuinsigamondLake, "rowing_course", "This lake's been a racing course since the 1800s, a true 2,000 meters. The rowing center opened in '93."},
 {AreaId::QuinsigamondLake, "lake_shape", "About four miles long and narrow, like a noodle somebody dropped between two towns."},
 {AreaId::QuinsigamondLake, "route_9_store", "Across the town line on Route 9 there was a discount store. No bags, prices in black marker, free tomato seedlings every spring."},
 {AreaId::QuinsigamondLake, "route_9_waypoint", "Planes coming in still pass a waypoint named for that old Route 9 store. There's a bronze cowboy hat where it stood."},
 {AreaId::QuinsigamondLake, "olson_mail_route", "Charles Olson's father carried the mail on the east side by this lake. Olson said it plain: my subject is Worcester."},
 // Shrewsbury Street (East Side)
 {AreaId::ShrewsburyStreet, "east_side_lunch_car", "The lunch car down the street has been here since 1936. One family's run it since 1969. That's a long time to get the coffee right."},
 {AreaId::ShrewsburyStreet, "restaurant_row", "Over forty restaurants on this street. Every summer something new opens, and every summer somebody says the old place was better."},
 {AreaId::ShrewsburyStreet, "station_towers", "Union Station lost its two marble towers in 1926. The ones up there now are fiberglass, from the 2000 restoration. Don't tell them."},
 {AreaId::ShrewsburyStreet, "five_flags", "Ghana, the Dominican Republic, Vietnam, Albania, Brazil. Walk this side of the city long enough and you'll taste all five."},
 {AreaId::ShrewsburyStreet, "union_hill", "Up on Union Hill there were seven synagogues within three blocks once. The last one on the East Side was on Providence Street."},
 {AreaId::ShrewsburyStreet, "behrman_account", "S.N. Behrman grew up in a Providence Street tenement and wrote it all down. Even the family doctor who played the oboe at night."},
 {AreaId::ShrewsburyStreet, "armenian_church", "The first Armenian church in the Western Hemisphere was dedicated in this city in 1891, on Laurel Street."},
 {AreaId::ShrewsburyStreet, "grafton_street_bakery", "The bakery on Grafton Street ran 89 years. When the last baker retired, there was nobody to hand it to. She just said it was time."},
 {AreaId::ShrewsburyStreet, "sports_car_club", "A sports car club started up here in '54. They still argue about the fastest road to a late bowl."},
 // Elm Park (west side)
 {AreaId::ElmPark, "armor_museum", "A steelmaker opened an armor museum here in 1931, steel and glass. Its mascot was an armored dog named Helmutt."},
 {AreaId::ElmPark, "armor_museum_closed", "When the armor museum closed in 2013, the whole collection moved over to the Art Museum. Even the suits of armor walked."},
 {AreaId::ElmPark, "rockwell_snack", "Norman Rockwell set his painting Midnight Snack in the armor museum in 1962. Somebody always gets hungry among the knights."},
 {AreaId::ElmPark, "hope_cemetery", "Hope Cemetery on Webster Hill holds Goddard, Elizabeth Bishop and Abby Kelley Foster. People read poems at Bishop's grave."},
 {AreaId::ElmPark, "forbes_notes", "Esther Forbes wrote Johnny Tremain here. Her unfinished notes on old New England witchcraft sit at the Antiquarian Society."},
 {AreaId::ElmPark, "prescott_lunch_car", "There's a 1930 lunch car on Prescott Street joined to an old wire-works building with a club inside. Noodles at the counter, a band through the wall."},
 {AreaId::ElmPark, "chandler_fish_and_chips", "The fish and chips pub on Chandler Street ran from 1970 and closed overnight in 2022. No goodbye. Regulars still talk about it."},
 {AreaId::ElmPark, "mann_street_bakery", "The bakery on Mann Street sent a convoy of bread trucks out every morning. Later it made tools. Now it's batting cages."},
 {AreaId::ElmPark, "airport_hill_1927", "The airport opened on the hill west of here in '27, the same year they built the stadium off Chandler. Pilots say the fog up there smells like broth."},
 // Norwich Street (north downtown, Lincoln Square, the arena)
 {AreaId::NorwichStreet, "arena_opening", "The arena opened in '82 with Sinatra as the first paid show. About 12,000 seats. The name on it has changed since."},
 {AreaId::NorwichStreet, "arena_frozen_four", "The arena got picked as a regional host for college hockey's big tournament. The north end will smell like nachos and broth."},
 {AreaId::NorwichStreet, "point_guard_statue", "There's a bronze of the point guard by the arena. Holy Cross, three-time All-American, lived in Worcester over seventy years."},
 {AreaId::NorwichStreet, "auditorium_organ", "Inside the Auditorium there's a pipe organ with 6,853 pipes, never altered since it went in, in 1933."},
 {AreaId::NorwichStreet, "auditorium_murals", "Leon Kroll painted the murals inside the Auditorium from 1938 to 1941. Biggest of their kind in the country back then."},
 {AreaId::NorwichStreet, "auditorium_empty", "The Auditorium has sat empty since 2008. The organ concerts stopped after a pipe burst one winter."},
 {AreaId::NorwichStreet, "lincoln_square_deli", "A deli near Lincoln Square opened December '82 and was gone within a year. The shoeshine man in that building outlasted it."},
 {AreaId::NorwichStreet, "interstate_190", "Interstate 190 opened in 1983. Before that, getting north meant knowing which back road had the best bowl on it."},
 {AreaId::NorwichStreet, "pharmacy_campus", "A pharmacy college opened a campus downtown in 2000, and the main library got redone the year after. Both crowds are very precise about broth ratios."},
 {AreaId::NorwichStreet, "galleria_gone", "The downtown mall went outlet, closed in 2006, and came down by 2011. New blocks went up where it stood. Some people still walk the old hallway in their heads."},
}};

inline constexpr int kWorcesterRemarkEvery = 3;

inline int worcesterRemarkPoolSize(AreaId area) {
 int n = 0;
 for (const auto& r : kWorcesterRemarks) if (r.area == area) ++n;
 return n;
}

// The k-th remark (wrapping) of an area's pool, in table order.
inline const char* worcesterRemarkAt(AreaId area, int k) {
 const int n = worcesterRemarkPoolSize(area);
 if (n <= 0) return nullptr;
 int want = ((k % n) + n) % n;
 for (const auto& r : kWorcesterRemarks) {
  if (r.area != area) continue;
  if (want == 0) return r.line;
  --want;
 }
 return nullptr;
}

// Transient (never saved): per-area talk counters and pool cursors.
struct WorcesterRemarkState {
 std::array<int, static_cast<std::size_t>(AreaId::Count)> talks{};
 std::array<int, static_cast<std::size_t>(AreaId::Count)> cursor{};
 // Counts one rotating talk in the area. Returns the aside for this
 // talk (every kWorcesterRemarkEvery-th talk), or nullptr.
 const char* onTalk(AreaId area) {
  const auto a = static_cast<std::size_t>(area);
  if (a >= talks.size()) return nullptr;
  ++talks[a];
  if (talks[a] % kWorcesterRemarkEvery != 0) return nullptr;
  const char* line = worcesterRemarkAt(area, cursor[a]);
  if (line != nullptr) ++cursor[a];
  return line;
 }
};

inline bool validWorcesterRemarks() {
 for (std::size_t i = 0; i < kWorcesterRemarks.size(); ++i) {
  const auto& r = kWorcesterRemarks[i];
  if (r.id == nullptr || !*r.id || r.line == nullptr || !*r.line) return false;
  if (r.area == AreaId::Count) return false;
  if (std::strlen(r.line) > 170) return false;
  for (std::size_t j = i + 1; j < kWorcesterRemarks.size(); ++j)
   if (std::strcmp(r.id, kWorcesterRemarks[j].id) == 0) return false;
 }
 return true;
}
}  // namespace ramen
