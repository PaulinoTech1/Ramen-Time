// Boss ramen shops (Boss design batch, 2026-12-08 23:40 EST): every
// boss fight takes place inside an actual ramen shop, and ordering a
// bowl is the deliberate act that starts the fight. This header is
// the single home for that design: per boss, the shop the player
// steps into, the chef behind the counter, the signature bowl on the
// menu, and the arena differential that makes the fight space fight
// like its boss's name instead of a shared rectangle with a palette
// swap. Session reads the order-flow text from here; native draws
// the shop interior and the differential props from here. Data only:
// no fight runs in this header, nothing is saved, and the profile
// bench never reads it, so the checksum cannot move.
#pragma once
#include "boss_arenas.h"
#include "party_address.h"
#include <array>
#include <cmath>
#include <string>
namespace ramen {
// The physical layout family of a boss's differential props. One per
// boss: the geometry itself differs, not just the color. Telegraphs
// and differentials never rely on red versus green; each pattern is
// readable by shape, position, and repetition alone.
enum class ShopDifferentialPattern : int {
 SteamPipes=0, QueueRails, PrismShards, TrackSleepers, DockPosts,
 ChalkTriangles, GantryBeams, SnowShelters, OrchardCrates, FlueStacks,
 BellArches, StackShelves, TickerStands, LanternPosts, GoldenRacks,
 BraisingRings, TankVessels, ClocheTables, FifthBowlRings
};
struct BossShopSpec {
 BossId id;
 const char* shopName;      // the ramen shop the fight happens inside
 const char* chefName;      // who stands behind the counter
 const char* signatureBowl; // the bowl whose order starts the fight
 const char* menuLine;      // the menu board's one line for that bowl
 const char* chefGreeting;  // the chef's spoken welcome at the counter
 const char* houseDetail;   // what makes this shop itself, seen on entry
 const char* differentialName; // the named fight-space differential
 const char* differentialNote; // how the space fights differently
 ShopDifferentialPattern pattern;
};
inline constexpr std::array<BossShopSpec,kBossCount> kBossShopSpecs{{
 {BossId::KettleWarden,"The Harding Kettle","Chef Marco","Canal Miso-Tonkotsu",
  "Menu: Canal Miso-Tonkotsu. Four ajitama available. Pressure fines waived for the brave.",
  "Sit anywhere the steam lets you. Mind the valves, they mind you back.",
  "Pressure gauges tick over the counter like slow metronomes, and every stool faces the big kettle.",
  "Steam-pipe lanes","Overhead steam pipes vent across the counter lanes in staggered pairs; the safe crossing alternates sides.",
  ShopDifferentialPattern::SteamPipes},
 {BossId::CensusHen,"Ledger & Ladle","Chef Priya","Commuter Shoyu Express",
  "Menu: Commuter Shoyu Express. Every bowl counted. Every egg audited.",
  "Name, party size, bowl. In that order. The ledger forgives nothing.",
  "Numbered tickets hang in a neat row by the register, each one stamped, filed, and faintly feared.",
  "Queue rails","Counter queue rails split the shop floor into short audited lanes; crossing between lanes is the fight's rhythm.",
  ShopDifferentialPattern::QueueRails},
 {BossId::Glassbeak,"The Conservatory","Chef Hannah","1669 Common Shio Classic",
  "Menu: 1669 Common Shio Classic. Served clear as glass. Mind the shards.",
  "Mind the glass, mind the light. The conservatory grows both.",
  "Seedlings crowd the window shelves between the bowls, and the whole room smells of rain on leaves.",
  "Prism shards","Angled glass shards ring the central prism; sight lines and safe angles change as you circle the counter.",
  ShopDifferentialPattern::PrismShards},
 {BossId::RailConductor,"Track Two","Chef Bruno","Departure Shoyu, Track Two",
  "Menu: Departure Shoyu, Track Two. Orders leave on schedule. No exceptions.",
  "Counter seats board first. Keep your ticket where I can see it.",
  "A departure board clicks over the pass, and the stools are bolted down like train seats.",
  "Track sleepers","Rail sleepers stripe the shop floor in parallel tracks; sweeps run along the tracks, bridges cross them.",
  ShopDifferentialPattern::TrackSleepers},
 {BossId::BrineMatriarch,"Regatta Point Brine Shack","Chef Lin","2000m Rowing Shio-Brine",
  "Menu: 2000m Rowing Shio-Brine. Salt measured to the gram. Lake rules apply.",
  "Boots off the dock boards, bowl on the rail. Lake rules.",
  "Oars lean by the door, a regatta pennant hangs over the pots, and everything tastes faintly of salt air.",
  "Dock posts","Dock posts and linked platforms break the floor into islands; the currents between them push you off line.",
  ShopDifferentialPattern::DockPosts},
 {BossId::ChalkComb,"The Proof Kitchen","Chef Ada","Axiom Chalk-Dusted Shoyu",
  "Menu: Axiom Shoyu. Proof of appetite required. Show your work.",
  "Take a seat. The lecture begins when the broth does.",
  "Chalk diagrams cover the back wall, half geometry, half grocery list, all in the same careful hand.",
  "Chalk triangles","Chalk triangles diagram the floor; the safe zone is a shape you read, not a color you spot.",
  ShopDifferentialPattern::ChalkTriangles},
 {BossId::LatticeBantam,"Dead City Midnight Broth Stand","Chef Dev","After-Hours Spicy Tantanmen",
  "Menu: After-Hours Spicy Tantanmen. Tolerance checked twice. Served once.",
  "Hard hats by the door. Bowls on the bench. Nothing load-bearing gets leaned on.",
  "Tool shadows are painted on the pegboard behind the counter, every wrench and ladle in its outline.",
  "Gantry beams","Overhead gantry beams frame alternating loading bays; the active bay swaps on a mechanical cycle.",
  ShopDifferentialPattern::GantryBeams},
 {BossId::BlizzardBroody,"The Footbridge","Chef Mei","1854 Park Yuzu-Shio",
  "Menu: 1854 Park Yuzu-Shio. Hot enough to melt the snowfield. Mind the ice.",
  "In, in. Shake the snow off by the mat, the kiosk keeps the rest.",
  "Frost feathers the window corners, and a row of drying mittens steams gently over the radiator.",
  "Snow shelters","Windbreak shelters dot a slick central ice patch; shelter position, not speed, beats the gusts.",
  ShopDifferentialPattern::SnowShelters},
 {BossId::OrchardHen,"The Orchard Shed","Chef Hazel","Harvest Scallion Shoyu",
  "Menu: Harvest Scallion Shoyu. Scallions asked for, never taken.",
  "Sit under the awning. Scallions were asked for this morning, politely.",
  "Crates of orchard fruit line the shed wall, and the menu is chalked on a salvaged orchard sign.",
  "Orchard crates","Curved rows of orchard crates bend the lanes; flank exits open at the row ends.",
  ShopDifferentialPattern::OrchardCrates},
 {BossId::ChimneyRooster,"Vernon Hill Wok-Hei","Chef Rosa","Smoked Tare Char-Bowl",
  "Menu: Smoked Tare Char-Bowl. Flue-cured flavor. Draft included.",
  "Counter is warmest. The flue draws better when somebody is eating.",
  "Soot-dark brick, a woodpile by the stove, and the whole room smells of smoke and garlic oil.",
  "Flue stacks","Brick flue stacks channel soot drafts down long lanes; side bays are the only still air.",
  ShopDifferentialPattern::FlueStacks},
 {BossId::Bellringer,"The Bell Chamber","Chef Clara","Resonance Clear Broth",
  "Menu: Resonance Clear Broth. Served between tolls. Silence is an ingredient.",
  "Softly, please. The room rings if you let it.",
  "Ropes hang coiled by the counter, and the bowls are set down on felt so the china never chimes.",
  "Bell arches","Arched bell frames divide the round floor into sectors; sonic rings expand sector by sector.",
  ShopDifferentialPattern::BellArches},
 {BossId::ArchivistChick,"The Reading Room","Chef Miriam","Margin-Note Miso",
  "Menu: Margin-Note Miso. Quiet bowls. Footnotes available on request.",
  "Quiet bowls, quiet voices. The stacks are listening.",
  "Reading lamps pool light over the counter, and every menu is a card from a retired catalogue drawer.",
  "Stack shelves","Tall stack shelves wall the reading-room center into aisles; the fight is won in the aisle mouths.",
  ShopDifferentialPattern::StackShelves},
 {BossId::BrothBroker,"Shrewsbury Exchange Noodle Bar","Chef Elena","Golden Tare Exchange Bowl",
  "Menu: Golden Tare Exchange Bowl. Price moves with the Ramenomy. Order boldly.",
  "Seat's yours while the ticker likes you. Order before it changes its mind.",
  "A chalk ticker runs the length of the back wall, bowl prices rewritten in a fast, confident hand.",
  "Ticker stands","Ticker stands ring the trading-pit counter; volatility zones open and halt around the pit.",
  ShopDifferentialPattern::TickerStands},
 {BossId::LanternFowl,"The Lantern House","Chef Yuki","Final Illumination Shoyu",
  "Menu: Final Illumination Shoyu. One lantern per bowl. Darkness not served.",
  "One lantern per guest. Yours is lit; the dark can wait outside.",
  "Paper lanterns hang at three heights over the counter, each one signed by the regular who paid for it.",
  "Lantern posts","Lantern posts outline lit alcoves and paths; when the room darkens, the outlined routes remain readable by shape.",
  ShopDifferentialPattern::LanternPosts},
 {BossId::GoldenChicken,"Kuru Kuru Ramen Counter","Geno, Tenka Manmen no Hasha \u00b7 Ajitama Mus\u014d no Shinsen","The Four-Ajitama Bowl",
  "Menu: one bowl, four ajitama. The order that broke the unspoken rule.",
  "Sit. Number one shop in the city, and you already know the order.",
  "The counter is worn smooth by ten thousand elbows, and the ajitama rest in a row like they are waiting for a verdict.",
  "Golden counter racks","The Market counter racks frame the ceremonial floor; every phase re-lights the same shop you ordered in.",
  ShopDifferentialPattern::GoldenRacks},
 {BossId::ChashuEmperor,"The Peanut","Chef Sal","Seven-Way Garlic Chashu",
  "Menu: Seven-Way Garlic Chashu. Thick-cut. Braised under imperial seal.",
  "Approach the counter. The braise has been expecting an audience.",
  "Seven braising pots tick at seven temperatures, and the imperial seal is stamped on every ticket.",
  "Braising rings","Concentric braising rings circle the central counter; rolling attacks follow the ring, gaps break it.",
  ShopDifferentialPattern::BraisingRings},
 {BossId::TonkotsuTitan,"Vessel Nine","Chef Ingrid","Titan Paitan, Vessel Nine",
  "Menu: Titan Paitan, Vessel Nine. Emulsified under laboratory conditions.",
  "Gloves on the tray, please. Vessel Nine does not like surprises.",
  "Clipboards hang by every tank, broth logs in three handwritings, and the air hums like a held note.",
  "Tank vessels","Broth tank vessels ring the clinical counter; pressure shifts station to station around the vessel.",
  ShopDifferentialPattern::TankVessels},
 {BossId::TruffleTyrant,"The Gilded Ladle","Chef Auguste","Truffle Mayu, Critic's Portion",
  "Menu: Truffle Mayu, Critic's Portion. One bowl. Judged immediately.",
  "You may sit. The tasting begins when the cloche lifts, not before.",
  "White cloth, heavy cutlery, and a hush that makes the steam sound like applause withheld.",
  "Cloche tables","Cloche-topped tasting tables ring the formal center; service corridors are the escape routes.",
  ShopDifferentialPattern::ClocheTables},
 {BossId::SusanoChicken,"The Fifth Bowl Counter","Geno, Tenka Manmen no Hasha \u00b7 Ajitama Mus\u014d no Shinsen","THE FIFTH BOWL",
  "Menu: THE FIFTH BOWL. Ordered once. Answered in person.",
  "You came back to the counter. Of course you did. Sit.",
  "Five stools, five rings on the floor, and nothing else in the room that is not earning its place.",
  "Fifth-bowl rings","Five concentric rings reconfigure the spare counter space stage by stage; the room itself keeps the count.",
  ShopDifferentialPattern::FifthBowlRings},
}};
inline const BossShopSpec& bossShopSpec(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return kBossShopSpecs[static_cast<std::size_t>(BossId::GoldenChicken)];
 return kBossShopSpecs[static_cast<std::size_t>(idx)];
}
// The shop interior every boss fight happens inside: counter, menu
// board, noren curtain, stools, steam pots, shelf, lanterns, tables,
// ticket machine, and the shopkeeper's place behind the counter.
// Kind-tagged boxes so tests can assert the shop reads as a shop, and
// native can draw the shopkeeper as a figure at the counter.
enum class ShopInteriorKind : int {
 Counter=0, MenuBoard, Noren, Stool, SteamPot, Shelf, Lantern, Table,
 TicketMachine, Shopkeeper
};
struct ShopInteriorBox {
 ShopInteriorKind kind;
 float x,y,z,hx,hy,hz,r,g,b;
};
inline constexpr int kBossShopInteriorCount=18;
inline std::array<ShopInteriorBox,kBossShopInteriorCount> bossShopInterior(BossId id) {
 const auto& spec=bossArenaSpec(id);
 const float tr=spec.trimR,tg=spec.trimG,tb=spec.trimB;
 // The shop sits along the arena's north wall (z=-5.2): counter in
 // front, chef behind it, menu above, noren at the entry side.
 // Stools face the counter; tables and the ticket machine flank the
 // room so the fight floor stays the shop floor, not a void.
 return {{
  {ShopInteriorKind::Counter,     0.f,0.55f,-4.6f, 3.4f,0.55f,0.45f, 0.45f,0.30f,0.18f},
  {ShopInteriorKind::MenuBoard,   0.f,2.30f,-5.6f, 3.0f,0.70f,0.08f, 0.16f,0.14f,0.12f},
  {ShopInteriorKind::Noren,      -2.2f,1.70f,-5.5f, 0.70f,0.70f,0.05f, tr,tg,tb},
  {ShopInteriorKind::Noren,       0.f,1.70f,-5.5f, 0.70f,0.70f,0.05f, tr,tg,tb},
  {ShopInteriorKind::Noren,       2.2f,1.70f,-5.5f, 0.70f,0.70f,0.05f, tr,tg,tb},
  {ShopInteriorKind::Stool,      -2.4f,0.30f,-3.7f, 0.28f,0.30f,0.28f, 0.55f,0.36f,0.20f},
  {ShopInteriorKind::Stool,      -0.8f,0.30f,-3.7f, 0.28f,0.30f,0.28f, 0.55f,0.36f,0.20f},
  {ShopInteriorKind::Stool,       0.8f,0.30f,-3.7f, 0.28f,0.30f,0.28f, 0.55f,0.36f,0.20f},
  {ShopInteriorKind::Stool,       2.4f,0.30f,-3.7f, 0.28f,0.30f,0.28f, 0.55f,0.36f,0.20f},
  {ShopInteriorKind::SteamPot,   -1.6f,0.85f,-5.1f, 0.42f,0.30f,0.42f, 0.62f,0.64f,0.66f},
  {ShopInteriorKind::SteamPot,    1.6f,0.85f,-5.1f, 0.42f,0.30f,0.42f, 0.62f,0.64f,0.66f},
  {ShopInteriorKind::Shelf,       0.f,1.55f,-5.7f, 3.2f,0.06f,0.22f, 0.40f,0.28f,0.16f},
  {ShopInteriorKind::Lantern,    -3.6f,2.10f,-4.4f, 0.22f,0.30f,0.22f, 0.98f,0.78f,0.36f},
  {ShopInteriorKind::Lantern,     3.6f,2.10f,-4.4f, 0.22f,0.30f,0.22f, 0.98f,0.78f,0.36f},
  {ShopInteriorKind::Table,      -6.2f,0.40f, 2.6f, 0.80f,0.40f,0.55f, 0.48f,0.33f,0.20f},
  {ShopInteriorKind::Table,       6.2f,0.40f, 2.6f, 0.80f,0.40f,0.55f, 0.48f,0.33f,0.20f},
  {ShopInteriorKind::TicketMachine,-6.4f,0.80f,-3.4f, 0.40f,0.80f,0.35f, 0.30f,0.34f,0.40f},
  {ShopInteriorKind::Shopkeeper,  0.f,0.90f,-5.25f,0.30f,0.90f,0.25f, 0.92f,0.90f,0.84f},
 }};
}
// The differential props: six boxes whose arrangement is the boss's
// layout family. Geometry differs per pattern (lanes, rings, shards,
// sleepers, posts, triangles...), so the fight space reads and plays
// differently before any palette is considered.
inline constexpr int kBossShopDifferentialCount=6;
inline std::array<ArenaStructure,kBossShopDifferentialCount> bossShopDifferentialProps(BossId id) {
 const auto& shop=bossShopSpec(id);
 const auto& arena=bossArenaSpec(id);
 const float r=arena.trimR,g=arena.trimG,b=arena.trimB;
 std::array<ArenaStructure,kBossShopDifferentialCount> out{};
 auto put=[&](int i,float x,float y,float z,float hx,float hy,float hz,bool lane) {
  out[static_cast<std::size_t>(i)]={x,y,z,hx,hy,hz,r,g,b,lane};
 };
 switch(shop.pattern) {
  case ShopDifferentialPattern::SteamPipes: // overhead pipes across lanes
   for(int i=0;i<6;i++) put(i,-5.f+2.f*float(i),2.6f,(i%2?2.2f:-2.2f),0.16f,0.16f,1.5f,true);
   break;
  case ShopDifferentialPattern::QueueRails: // short parallel queue rails
   for(int i=0;i<6;i++) put(i,-4.5f+1.8f*float(i),0.45f,0.f,0.08f,0.45f,2.4f,true);
   break;
  case ShopDifferentialPattern::PrismShards: // angled shards around center
   for(int i=0;i<6;i++) { const float a=float(i)*1.0472f; put(i,std::cos(a)*3.2f,0.8f,std::sin(a)*2.4f,0.18f,0.8f,0.18f,false); }
   break;
  case ShopDifferentialPattern::TrackSleepers: // sleeper stripes, two tracks
   for(int i=0;i<6;i++) put(i,-5.f+2.f*float(i),0.05f,(i<3?-3.2f:3.2f),0.5f,0.05f,1.1f,true);
   break;
  case ShopDifferentialPattern::DockPosts: // island dock posts
   for(int i=0;i<6;i++) put(i,(i%3-1)*4.2f,0.5f,(i<3?-2.6f:2.6f),0.22f,0.5f,0.22f,false);
   break;
  case ShopDifferentialPattern::ChalkTriangles: // flat triangle markers (thin bars)
   for(int i=0;i<6;i++) put(i,(i%3-1)*3.4f,0.03f,(i<3?-1.8f:1.8f),1.1f,0.03f,0.12f,true);
   break;
  case ShopDifferentialPattern::GantryBeams: // overhead beams + posts
   for(int i=0;i<6;i++) put(i,(i%2?4.8f:-4.8f),1.5f,-3.f+1.2f*float(i/2),0.18f,1.5f,0.18f,false);
   break;
  case ShopDifferentialPattern::SnowShelters: // windbreak blocks at edges
   for(int i=0;i<6;i++) put(i,(i%2?4.9f:-4.9f),0.6f,-3.2f+1.7f*float(i/2),0.35f,0.6f,0.45f,false); // RT-9: spaced so no gap is narrower than a player (was 0.1 apart) and clear of the ticket machine
   break;
  case ShopDifferentialPattern::OrchardCrates: // curved crate rows
   for(int i=0;i<6;i++) { const float x=-4.f+1.6f*float(i); put(i,x,0.4f,(i%2?2.8f:-2.4f)+0.12f*x,0.4f,0.4f,0.4f,false); } // RT-9: rows pulled in off the wall tables and the counter corner
   break;
  case ShopDifferentialPattern::FlueStacks: // tall brick stacks
   for(int i=0;i<6;i++) put(i,(i%3-1)*3.8f,1.1f,(i<3?-2.8f:2.8f),0.4f,1.1f,0.4f,false);
   break;
  case ShopDifferentialPattern::BellArches: // arch posts in a ring
   for(int i=0;i<6;i++) { const float a=float(i)*1.0472f; put(i,std::cos(a)*4.6f,1.2f,std::sin(a)*3.4f,0.2f,1.2f,0.2f,false); }
   break;
  case ShopDifferentialPattern::StackShelves: // aisle shelf walls
   for(int i=0;i<6;i++) put(i,(i%2?4.8f:-4.8f),0.95f,-2.8f+1.8f*float(i/2),0.3f,0.95f,0.5f,false); // RT-9: aisle gaps widened from 0.2 to 0.8 and clear of the wall tables
   break;
  case ShopDifferentialPattern::TickerStands: // stands around the pit
   for(int i=0;i<6;i++) { const float a=float(i)*1.0472f; put(i,std::cos(a)*4.0f,0.7f,std::sin(a)*2.9f,0.35f,0.7f,0.12f,true); }
   break;
  case ShopDifferentialPattern::LanternPosts: // lit path posts
   for(int i=0;i<6;i++) put(i,-4.5f+1.8f*float(i),1.0f,(i%2?3.0f:-3.0f),0.14f,1.0f,0.14f,true); // RT-9: off the counter front and the wall table
   break;
  case ShopDifferentialPattern::GoldenRacks: // counter racks flanking
   for(int i=0;i<6;i++) put(i,(i%2?5.8f:-5.8f),0.75f,-2.0f+1.35f*float(i/2),0.4f,0.75f,0.3f,false); // RT-9: clear of the venue corner pillars and the ticket machine
   break;
  case ShopDifferentialPattern::BraisingRings: // ring segments (flat bars)
   for(int i=0;i<6;i++) { const float a=float(i)*1.0472f; put(i,std::cos(a)*3.4f,0.04f,std::sin(a)*2.6f,0.9f,0.04f,0.18f,true); }
   break;
  case ShopDifferentialPattern::TankVessels: // vessel blocks
   // RT-9: two north vessels flank the boss start (the old centre vessel
   // sat on it and grazed the counter) and four stand along the south;
   // all clear of the counter and wall tables (were 0.35 pinches).
   for(int i=0;i<6;i++) { if(i<2) put(i,i==0?-4.6f:4.6f,0.85f,-2.2f,0.55f,0.85f,0.55f,false); else put(i,-4.f+2.6667f*float(i-2),0.85f,3.6f,0.55f,0.85f,0.55f,false); }
   break;
  case ShopDifferentialPattern::ClocheTables: // tasting tables
   for(int i=0;i<6;i++) put(i,(i%3-1)*4.0f,0.5f,(i<3?-2.8f:2.8f),0.6f,0.5f,0.5f,false); // RT-9: off the counter and wall tables (were 0.1-0.65 pinches)
   break;
  case ShopDifferentialPattern::FifthBowlRings: // five rings + center marker
   for(int i=0;i<5;i++) put(i,0.f,0.03f,0.f,1.2f+0.9f*float(i),0.03f,0.1f,true);
   put(5,5.8f,0.5f,-3.4f,0.5f,0.5f,0.5f,false); // side marker: inside bounds, clear of the counter
   break;
 }
 return out;
}
// The opening layout leaves a gap in each row of three Golden racks.
inline bool bossShopDifferentialVisible(BossId id,std::size_t index,bool openingLayout) {
 return !openingLayout || id!=BossId::GoldenChicken || (index!=2 && index!=3);
}
// Arena shop prop collision (audit remainder, 2026-12-09): the shop
// interior and differential props are drawn solid, so they impose
// physically in the fight. Solidity rule, derived from the drawn
// boxes themselves so drawing and collision cannot drift: a prop
// collides when its base sits on the floor (y-hy <= 0.12) and its
// top rises at least 0.35 (counter, tables, ticket machine, rails,
// shards, posts, crates, stacks...). Flat floor marks (track
// sleepers, chalk triangles, braising/fifth-bowl rings) and
// overhead or wall dressing (steam pipes, menu board, noren, shelf,
// lanterns, steam pots on the counter) do not collide; eggs fly
// over furniture and are not collided either. Stools are low
// step-over furniture and the chef stands behind the counter where
// nobody can reach: neither collides (stool/counter wedges pinned
// both player and boss in the balance probe). The boss is blocked
// only by the counter: a grounded boss chasing through its own
// differential layout wedged behind rails and stands, breaking
// pathing and the balance band (probe 2026-12-09); the counter
// still keeps it out of the kitchen. Resolution pushes a mover
// who entered from outside back out along the least-penetration
// axis (so they slide along the furniture), while a mover who
// starts inside a footprint
// (several spawn pads and the boss spawn overlap differential
// footprints by design) may walk out freely and is never shoved.
struct ShopPropCollider { float x,z,hx,hz; const char* what; bool blocksBoss; };
inline constexpr int kBossShopColliderMax=24;
struct BossShopColliders { std::array<ShopPropCollider,kBossShopColliderMax> props{}; int count{}; };
inline BossShopColliders bossShopColliders(BossId id,bool openingLayout=false) {
 BossShopColliders out{};
 auto add=[&](float x,float z,float hx,float hz,const char* what,bool blocksBoss=false) {
  if(out.count<kBossShopColliderMax) out.props[static_cast<std::size_t>(out.count++)]={x,z,hx,hz,what,blocksBoss};
 };
 for(const auto& b:bossShopInterior(id)) {
  const char* what=nullptr;
  bool blocksBoss=false;
  switch(b.kind) {
   case ShopInteriorKind::Counter: what="shop counter"; blocksBoss=true; break;
   case ShopInteriorKind::Table: what="shop table"; break;
   case ShopInteriorKind::TicketMachine: what="ticket machine"; break;
   default: break; // stools step-over; chef behind counter; menu/noren/shelf/lantern/steam pot dressing
  }
  if(what) add(b.x,b.z,b.hx,b.hz,what,blocksBoss);
 }
 const auto differential=bossShopDifferentialProps(id);
 for(std::size_t index=0;index<differential.size();++index) {
  if(!bossShopDifferentialVisible(id,index,openingLayout)) continue;
  const auto& st=differential[index];
  if(st.y-st.hy<=0.12f && st.y+st.hy>=0.35f)
   add(st.x,st.z,st.hx,st.hz,bossShopSpec(id).differentialName);
 }
 // RT-9 (Grok Bot, 2026-12-13): the venue layout structures in
 // boss_arenas.h were drawn solid but never collided, so players ran
 // through walls, pillars and tanks. The same solidity rule now makes
 // them impose; they block players only (the boss keeps the counter-only
 // rule above, which the balance probe needs).
 const auto& venue=bossArenaSpec(id);
 for(int s=0;s<venue.structureCount && s<4;s++) {
  const auto& st=venue.structures[static_cast<std::size_t>(s)];
  if(st.y-st.hy<=0.12f && st.y+st.hy>=0.35f) add(st.x,st.z,st.hx,st.hz,"arena cover");
 }
 return out;
}
inline bool insideShopProp(const ShopPropCollider& c,float x,float z,float radius) {
 return std::abs(x-c.x)<c.hx+radius && std::abs(z-c.z)<c.hz+radius;
}
// Block entry into solid shop props. (prevX,prevZ) is where the mover
// stood before this tick's displacement; (x,z) is where they would
// end. Each axis is reverted independently when it would carry the
// mover from outside a prop to inside it, so pressing diagonally
// slides along the furniture. Returns true when an axis was blocked.
// Block entry into solid shop props. (prevX,prevZ) is where the mover
// stood before this tick's displacement; (x,z) is where they would
// end. A mover who started outside a prop is pushed out along the
// axis of least penetration, so pressing diagonally slides along
// the furniture instead of wedging in its corners (axis-revert
// pinned both player and boss in the balance probe). A mover who
// started inside a footprint is left alone to walk out. Returns
// true when a push happened.
inline bool resolveBossShopCollision(BossId id,float prevX,float prevZ,float& x,float& z,float radius,bool boss=false,unsigned slot=0,bool openingLayout=false) {
 const auto colliders=bossShopColliders(id,openingLayout);
 const float moveX=x-prevX,moveZ=z-prevZ;
 const float mv=std::sqrt(moveX*moveX+moveZ*moveZ);
 bool pushed=false;
 for(int pass=0;pass<3;pass++) {
  bool moved=false;
  for(int i=0;i<colliders.count;i++) {
   const auto& c=colliders.props[static_cast<std::size_t>(i)];
   if(boss && !c.blocksBoss) continue;
   if(insideShopProp(c,prevX,prevZ,radius)) continue; // started inside: free to leave
   if(!insideShopProp(c,x,z,radius)) continue;
   const float penX=(c.hx+radius)-std::abs(x-c.x);
   const float penZ=(c.hz+radius)-std::abs(z-c.z);
   float nx=0.f,nz=0.f; // outward normal of the push
   if(penX<penZ) { nx=x<c.x?-1.f:1.f; x=c.x+nx*(c.hx+radius); }
   else { nz=z<c.z?-1.f:1.f; z=c.z+nz*(c.hz+radius); }
   pushed=moved=true;
   // Slide assist (world prop precedent): a head-on press has no
   // tangential component and would stick forever; nudge along the
   // prop edge toward the lean, or alternating by slot, when the
   // nudge destination is itself clear.
   if(mv>1e-6f && std::max(c.hx,c.hz)<=2.5f) { // not the counter: pressing it must not slide you into the kitchen
    const float tx=-nz,tz=nx;
    const float into=-(moveX*nx+moveZ*nz);
    const float tang=moveX*tx+moveZ*tz;
    if(into>0.f && std::abs(tang)<0.3f*mv) {
     const float side=std::abs(tang)>1e-4f*mv?(tang>0.f?1.f:-1.f):((slot%2==0)?1.f:-1.f);
     const float candX=x+0.05f*side*tx,candZ=z+0.05f*side*tz;
     bool clear=true;
     for(int j=0;j<colliders.count;j++) {
      const auto& o=colliders.props[static_cast<std::size_t>(j)];
      if(boss && !o.blocksBoss) continue;
      if(insideShopProp(o,prevX,prevZ,radius)) continue;
      if(insideShopProp(o,candX,candZ,radius)) { clear=false; break; }
     }
     if(clear) { x=candX; z=candZ; }
    }
   }
  }
  if(!moved) break;
 }
 return pushed;
}
// Encounter-start spawn clear (arena depth 3): several spawn pads
// overlap differential footprints by layout (18 of 228 pads across
// 8 shops), and the started-inside rule would let a player begin
// the fight embedded in furniture. Push a spawn point out of every
// solid shop prop along least penetration, clamped to the arena,
// so 1/4/12-player parties all start on open shop floor.
inline void clearBossShopSpawn(BossId id,float& x,float& z,float radius,float halfWidth) {
 const auto colliders=bossShopColliders(id);
 for(int pass=0;pass<4;pass++) {
  bool moved=false;
  for(int i=0;i<colliders.count;i++) {
   const auto& c=colliders.props[static_cast<std::size_t>(i)];
   if(!insideShopProp(c,x,z,radius)) continue;
   // Nearest face exit that stays in bounds and clear of every
   // prop (arena depth 4: a least-penetration push past the wall
   // clamped straight back inside a wall-side table). Ties keep
   // the historical z-face choice, so existing clears are
   // byte-identical wherever they already worked.
   const float cand[4][2]={
    {c.x-(c.hx+radius+0.001f),z},{c.x+(c.hx+radius+0.001f),z},
    {x,c.z-(c.hz+radius+0.001f)},{x,c.z+(c.hz+radius+0.001f)}};
   int best=-1; float bestDist=0.f;
   for(int k=0;k<4;k++) {
    const float cx=cand[k][0],cz=cand[k][1];
    if(cx<-halfWidth || cx>halfWidth || cz<-4.5f || cz>5.f) continue;
    bool clear=true;
    for(int j=0;j<colliders.count;j++)
     if(insideShopProp(colliders.props[static_cast<std::size_t>(j)],cx,cz,radius)) { clear=false; break; }
    if(!clear) continue;
    const float dist=std::abs(cx-x)+std::abs(cz-z);
    if(best<0 || dist<bestDist-1e-6f || (dist<=bestDist+1e-6f && k>=2 && best<2)) {
     best=k; bestDist=dist;
    }
   }
   if(best>=0) { x=cand[best][0]; z=cand[best][1]; }
   else {
    const float penX=(c.hx+radius)-std::abs(x-c.x);
    const float penZ=(c.hz+radius)-std::abs(z-c.z);
    if(penX<penZ) x=c.x+(x<c.x?-1.f:1.f)*(c.hx+radius+0.001f);
    else z=c.z+(z<c.z?-1.f:1.f)*(c.hz+radius+0.001f);
   }
   moved=true;
  }
  x=std::clamp(x,-halfWidth,halfWidth);
  z=std::clamp(z,-4.5f,5.f);
  if(!moved) break;
 }
}
// Order-flow text. The first Confirm steps inside the shop; the
// player walks to the counter and orders from the menu cursor, and
// ordering the signature bowl begins the fight (playtest fix
// 2026-12-12). Walking out the door leaves without fighting.
// Wording keeps intent unmistakable and preserves the PR #21/#27
// protections: one press never starts anything, companions never
// order. Undiscovered bosses keep their name and shop hidden (C2).
// The three pigs are optional endgame content (no seal, not required
// for the campaign), and they guard gates, so they read as mandatory
// unless the text says otherwise before the player commits. The
// optional clause names no boss, shop, or bowl, so it rides the
// undiscovered form without leaking identity (C2).
inline bool bossShopIsOptionalPig(BossId id) { return bossIsOptionalPig(id); }
inline std::string bossShopPromptLine(BossId id,bool discovered) {
 // Boss depth 5: a corrupt id names no shop. bossShopSpec falls
 // back to the Golden spec for drawing; order text fails closed
 // instead of naming Kuru Kuru and Geno for an unknown boss.
 if(bossDef(id)==nullptr) return "";
 const auto& s=bossShopSpec(id);
 const char* optional=bossShopIsOptionalPig(id)?kOptionalPigClause:"";
 if(!discovered) return std::string("A ramen shop waits here. Press Confirm to step inside.")+optional;
 if(id==BossId::GoldenChicken) return std::string("Step inside ")+s.shopName+". Press Confirm to enter, walk to the counter, and order "+s.signatureBowl+" again.";
 return std::string("Step inside ")+s.shopName+". Press Confirm to enter, walk to the counter, and order the "+s.signatureBowl+"."+optional;
}
// Counter menu text, read at the counter inside the shop (playtest
// fix 2026-12-12; formerly the street arm banner). Ordering the
// signature bowl from the menu cursor starts the fight.
inline std::string bossShopOrderArmLine(BossId id,bool discovered,unsigned partyCount=1) {
 // Boss depth 5: a corrupt id names no shop. bossShopSpec falls
 // back to the Golden spec for drawing; order text fails closed
 // instead of naming Kuru Kuru and Geno for an unknown boss.
 if(bossDef(id)==nullptr) return "";
 const auto& s=bossShopSpec(id);
 const char* optional=bossShopIsOptionalPig(id)?kOptionalPigClause:"";
 const std::string party=partyCount>1?std::string("for the ")+countWord(partyCount)+" of you":"";
 const std::string confirmation=std::string(optional)+" Confirm: order. Dodge: back from the counter, or walk out the south door to leave.";
 if(!discovered)
  return std::string("Inside, the counter is quiet and the menu lists one bowl")+(party.empty()?"":" "+party)+"."+confirmation;
 return std::string(s.chefName)+" at "+s.shopName+": \""+s.chefGreeting+"\" "+s.menuLine+" "+s.houseDetail+
        " \"One "+s.signatureBowl+(party.empty()?"":", "+party)+"?\""+confirmation;
}
// The accepted order, spoken when the bowl is ordered at the counter. The
// Shell Shock weight is named only once the world has named the
// event (post-loss); an opening-win party ordering its first seal
// bowl hears the shop go quiet without a claim nobody has made yet.
// After Susano falls the war is history, not a recurrence: a
// sparring order in the settled city must not read as Shell Shock
// all over again (lore depth pass 3).
inline std::string bossShopOrderAcceptedLine(BossId id,bool postLoss,bool campaignComplete=false) {
 // Boss depth 5: a corrupt id names no shop. bossShopSpec falls
 // back to the Golden spec for drawing; order text fails closed
 // instead of naming Kuru Kuru and Geno for an unknown boss.
 if(bossDef(id)==nullptr) return "";
 const auto& s=bossShopSpec(id);
 std::string out=std::string(s.chefName)+" sets down the "+s.signatureBowl+". The shop goes quiet.";
 if(campaignComplete) out+=" Shell Shock is history now. This bowl is just a bowl again.";
 else if(postLoss) out+=" Shell Shock, all over again.";
 return out;
}
} // namespace ramen
