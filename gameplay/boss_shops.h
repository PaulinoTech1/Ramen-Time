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
 {BossId::KettleWarden,"Harding Street Pressure Kettle","Chef Marco","Canal Miso-Tonkotsu",
  "Menu: Canal Miso-Tonkotsu. Four ajitama available. Pressure fines waived for the brave.",
  "Sit anywhere the steam lets you. Mind the valves, they mind you back.",
  "Pressure gauges tick over the counter like slow metronomes, and every stool faces the big kettle.",
  "Steam-pipe lanes","Overhead steam pipes vent across the counter lanes in staggered pairs; the safe crossing alternates sides.",
  ShopDifferentialPattern::SteamPipes},
 {BossId::CensusHen,"Ledger Office Noodle Counter","Chef Priya","Commuter Shoyu Express",
  "Menu: Commuter Shoyu Express. Every bowl counted. Every egg audited.",
  "Name, party size, bowl. In that order. The ledger forgives nothing.",
  "Numbered tickets hang in a neat row by the register, each one stamped, filed, and faintly feared.",
  "Queue rails","Counter queue rails split the shop floor into short audited lanes; crossing between lanes is the fight's rhythm.",
  ShopDifferentialPattern::QueueRails},
 {BossId::Glassbeak,"Glass Garden Ramen Conservatory","Chef Hannah","1669 Common Shio Classic",
  "Menu: 1669 Common Shio Classic. Served clear as glass. Mind the shards.",
  "Mind the glass, mind the light. The conservatory grows both.",
  "Seedlings crowd the window shelves between the bowls, and the whole room smells of rain on leaves.",
  "Prism shards","Angled glass shards ring the central prism; sight lines and safe angles change as you circle the counter.",
  ShopDifferentialPattern::PrismShards},
 {BossId::RailConductor,"Union Express Ramen Counter","Chef Bruno","Departure Shoyu, Track Two",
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
 {BossId::ChalkComb,"Geometry Hall Ramen Lecture","Chef Ada","Axiom Chalk-Dusted Shoyu",
  "Menu: Axiom Shoyu. Proof of appetite required. Show your work.",
  "Take a seat. The lecture begins when the broth does.",
  "Chalk diagrams cover the back wall, half geometry, half grocery list, all in the same careful hand.",
  "Chalk triangles","Chalk triangles diagram the floor; the safe zone is a shape you read, not a color you spot.",
  ShopDifferentialPattern::ChalkTriangles},
 {BossId::LatticeBantam,"Machine Shop Midnight Ramen","Chef Dev","Load-Bearing Tantanmen",
  "Menu: Load-Bearing Tantanmen. Tolerance checked twice. Served once.",
  "Hard hats by the door. Bowls on the bench. Nothing load-bearing gets leaned on.",
  "Tool shadows are painted on the pegboard behind the counter, every wrench and ladle in its outline.",
  "Gantry beams","Overhead gantry beams frame alternating loading bays; the active bay swaps on a mechanical cycle.",
  ShopDifferentialPattern::GantryBeams},
 {BossId::BlizzardBroody,"Highland Footbridge Ramen Kiosk","Chef Mei","1854 Park Yuzu-Shio",
  "Menu: 1854 Park Yuzu-Shio. Hot enough to melt the snowfield. Mind the ice.",
  "In, in. Shake the snow off by the mat, the kiosk keeps the rest.",
  "Frost feathers the window corners, and a row of drying mittens steams gently over the radiator.",
  "Snow shelters","Windbreak shelters dot a slick central ice patch; shelter position, not speed, beats the gusts.",
  ShopDifferentialPattern::SnowShelters},
 {BossId::OrchardHen,"Green Hill Orchard Ramen Shed","Chef June","Harvest Scallion Shoyu",
  "Menu: Harvest Scallion Shoyu. Scallions asked for, never taken.",
  "Sit under the awning. Scallions were asked for this morning, politely.",
  "Crates of orchard fruit line the shed wall, and the menu is chalked on a salvaged orchard sign.",
  "Orchard crates","Curved rows of orchard crates bend the lanes; flank exits open at the row ends.",
  ShopDifferentialPattern::OrchardCrates},
 {BossId::ChimneyRooster,"Vernon Hill Wok-Hei Ramen","Chef Rosa","Smoked Tare Char-Bowl",
  "Menu: Smoked Tare Char-Bowl. Flue-cured flavor. Draft included.",
  "Counter is warmest. The flue draws better when somebody is eating.",
  "Soot-dark brick, a woodpile by the stove, and the whole room smells of smoke and garlic oil.",
  "Flue stacks","Brick flue stacks channel soot drafts down long lanes; side bays are the only still air.",
  ShopDifferentialPattern::FlueStacks},
 {BossId::Bellringer,"Bell Chamber Ramen Counter","Chef Clara","Resonance Clear Broth",
  "Menu: Resonance Clear Broth. Served between tolls. Silence is an ingredient.",
  "Softly, please. The room rings if you let it.",
  "Ropes hang coiled by the counter, and the bowls are set down on felt so the china never chimes.",
  "Bell arches","Arched bell frames divide the round floor into sectors; sonic rings expand sector by sector.",
  ShopDifferentialPattern::BellArches},
 {BossId::ArchivistChick,"Library Stacks Ramen Reading Room","Chef Miriam","Margin-Note Miso",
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
 {BossId::LanternFowl,"Lincoln Square Lantern House Ramen","Chef Yuki","Final Illumination Shoyu",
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
 {BossId::ChashuEmperor,"Peanut Roundabout Chashu Kitchen","Chef Sal","Seven-Way Garlic Chashu",
  "Menu: Seven-Way Garlic Chashu. Thick-cut. Braised under imperial seal.",
  "Approach the counter. The braise has been expecting an audience.",
  "Seven braising pots tick at seven temperatures, and the imperial seal is stamped on every ticket.",
  "Braising rings","Concentric braising rings circle the central counter; rolling attacks follow the ring, gaps break it.",
  ShopDifferentialPattern::BraisingRings},
 {BossId::TonkotsuTitan,"Underground Broth Laboratory Ramen","Chef Ingrid","Titan Paitan, Vessel Nine",
  "Menu: Titan Paitan, Vessel Nine. Emulsified under laboratory conditions.",
  "Gloves on the tray, please. Vessel Nine does not like surprises.",
  "Clipboards hang by every tank, broth logs in three handwritings, and the air hums like a held note.",
  "Tank vessels","Broth tank vessels ring the clinical counter; pressure shifts station to station around the vessel.",
  ShopDifferentialPattern::TankVessels},
 {BossId::TruffleTyrant,"Luxury Truffle Tasting Room","Chef Auguste","Truffle Mayu, Critic's Portion",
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
   for(int i=0;i<6;i++) put(i,(i%2?5.6f:-5.6f),0.6f,-3.f+1.5f*float(i/2),0.35f,0.6f,0.7f,false);
   break;
  case ShopDifferentialPattern::OrchardCrates: // curved crate rows
   for(int i=0;i<6;i++) { const float x=-5.f+2.f*float(i); put(i,x,0.4f,(i%2?2.8f:-2.8f)+0.12f*x,0.45f,0.4f,0.45f,false); }
   break;
  case ShopDifferentialPattern::FlueStacks: // tall brick stacks
   for(int i=0;i<6;i++) put(i,(i%3-1)*3.8f,1.1f,(i<3?-2.8f:2.8f),0.4f,1.1f,0.4f,false);
   break;
  case ShopDifferentialPattern::BellArches: // arch posts in a ring
   for(int i=0;i<6;i++) { const float a=float(i)*1.0472f; put(i,std::cos(a)*4.6f,1.2f,std::sin(a)*3.4f,0.2f,1.2f,0.2f,false); }
   break;
  case ShopDifferentialPattern::StackShelves: // aisle shelf walls
   for(int i=0;i<6;i++) put(i,(i%2?4.8f:-4.8f),0.95f,-2.4f+1.6f*float(i/2),0.3f,0.95f,0.7f,false);
   break;
  case ShopDifferentialPattern::TickerStands: // stands around the pit
   for(int i=0;i<6;i++) { const float a=float(i)*1.0472f; put(i,std::cos(a)*4.0f,0.7f,std::sin(a)*2.9f,0.35f,0.7f,0.12f,true); }
   break;
  case ShopDifferentialPattern::LanternPosts: // lit path posts
   for(int i=0;i<6;i++) put(i,-5.f+2.f*float(i),1.0f,(i%2?3.4f:-3.4f),0.14f,1.0f,0.14f,true);
   break;
  case ShopDifferentialPattern::GoldenRacks: // counter racks flanking
   for(int i=0;i<6;i++) put(i,(i%2?5.8f:-5.8f),0.75f,-3.f+1.5f*float(i/2),0.4f,0.75f,0.4f,false);
   break;
  case ShopDifferentialPattern::BraisingRings: // ring segments (flat bars)
   for(int i=0;i<6;i++) { const float a=float(i)*1.0472f; put(i,std::cos(a)*3.4f,0.04f,std::sin(a)*2.6f,0.9f,0.04f,0.18f,true); }
   break;
  case ShopDifferentialPattern::TankVessels: // round-ish vessel blocks
   for(int i=0;i<6;i++) put(i,(i%3-1)*4.4f,0.85f,(i<3?-3.6f:3.6f),0.65f,0.85f,0.65f,false);
   break;
  case ShopDifferentialPattern::ClocheTables: // tasting tables with domes
   for(int i=0;i<6;i++) put(i,(i%3-1)*4.6f,0.5f,(i<3?-3.0f:3.0f),0.7f,0.5f,0.5f,false);
   break;
  case ShopDifferentialPattern::FifthBowlRings: // five rings + center marker
   for(int i=0;i<5;i++) put(i,0.f,0.03f,0.f,1.2f+0.9f*float(i),0.03f,0.1f,true);
   put(5,0.f,0.5f,-4.2f,0.5f,0.5f,0.5f,false);
   break;
 }
 return out;
}
// Order-flow text. The first Confirm steps inside and reads the menu
// (the arm); the second confirms the order and the fight begins.
// Wording keeps intent unmistakable and preserves the PR #21/#27
// protections: one press never starts anything, companions never
// order. Undiscovered bosses keep their name and shop hidden (C2).
inline std::string bossShopPromptLine(BossId id,bool discovered) {
 const auto& s=bossShopSpec(id);
 if(!discovered) return "A ramen shop waits here. Press Confirm to step inside and read the menu.";
 if(id==BossId::GoldenChicken) return std::string("Step inside ")+s.shopName+". Press Confirm twice to order "+s.signatureBowl+" again.";
 return std::string("Step inside ")+s.shopName+". Press Confirm twice to order the "+s.signatureBowl+".";
}
inline std::string bossShopOrderArmLine(BossId id,bool discovered) {
 const auto& s=bossShopSpec(id);
 if(!discovered) return "Inside, the counter is quiet and the menu lists one bowl. Press Confirm again to confirm the order, or walk away.";
 return std::string(s.chefName)+" at "+s.shopName+": \""+s.chefGreeting+"\" "+s.menuLine+" "+s.houseDetail+" \"One "+s.signatureBowl+"?\" Press Confirm again to confirm the order, or walk away.";
}
inline std::string bossShopOrderAcceptedLine(BossId id) {
 const auto& s=bossShopSpec(id);
 return std::string(s.chefName)+" sets down the "+s.signatureBowl+". The shop goes quiet. Shell Shock, all over again.";
}
} // namespace ramen
