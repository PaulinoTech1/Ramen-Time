// Boss signatures (RT-10, Grok Bot, 2026-12-13). One table per boss:
// its three named attacks (the boss state machines in gameplay/bosses/
// already implement them; the names and lines here describe them for the
// player) plus its signature arena hazard, a name-themed floor pattern
// that gameplay/arena_mechanics.h runs with an Idle -> Telegraph -> Active
// cycle. The Boss Suite shows these so players can pick a loadout. Text
// only: every cue is a word or a shape, never a colour.
#pragma once
#include <array>
#include "boss_registry.h"
namespace ramen {
struct BossSignature {
 BossId id;
 std::array<const char*,3> attacks;
 std::array<const char*,3> lines;
 const char* hazard;
 const char* hazardLine;
};
inline constexpr std::array<BossSignature,kBossCount> kBossSignatures{{
 {BossId::KettleWarden,{{"Pressure Debt","Vacuum Snap","Boiler Fatigue"}},{{"Three floor panels burst with steam; hit a panel with an egg to vent it.","Suction drags eggs in, then a cone of steam fires at the nearest player.","Three strikes on the kettle; the third ruptures it in a wide circle."}},"Steam Vent Line","Vent pairs fire on one side at a time; cross through the open north floor or hug a valve."},
 {BossId::CensusHen,{{"Temporary Audit","Unpaid Balance","Red Tape"}},{{"A circle audit zone lands on your spot; step out before the stamp.","A debt orb follows you; pass it to a teammate or take the hit.","Two tape bands cross your line; stand between them."}},"Roll Call","One full-width row of the hall is stamped at a time; booths and desks are cover."},
 {BossId::Glassbeak,{{"Fractured Horizon","Prism Walk","Shattered Path"}},{{"A fracture line sweeps across the floor; dodge through it.","The Glassbeak blinks between three prism points.","Five shards erupt on the line from the boss to you."}},"Prism Beam","A beam crosses the room from the prism, east-west then north-south; the glass panes block it."},
 {BossId::RailConductor,{{"Departure Window","Platform Transfer","Missed Connection"}},{{"Three lanes clear in turn; stand in the lane that is not departing.","Two safe corridors shift on the whistle; follow them.","It charges back to where it departed from."}},"Express Train","The whole track is marked, then a train runs its length; be off the track or behind a barrier."},
 {BossId::BrineMatriarch,{{"Salinity Front","Undertow Spoon","Floating Islands"}},{{"A brine front sweeps across the arena.","A whirlpool pulls toward your marked spot.","Three islands rise on your line; the water between them hurts."}},"Tide Surge","A tide band surges across the north or south shallows and pushes you; hug a hull."},
 {BossId::ChalkComb,{{"Triangle Inequality","Non-Euclidean Detour","Proof by Contradiction"}},{{"Three chalk points mark a triangle; get outside it.","A chalk loop closes around you; leave before it closes.","Two proofs collide; the safe zone is the shape that is left."}},"Chalk Lines","Three parallel chalk lines are drawn, then strike; stand between them or behind a step."},
 {BossId::LatticeBantam,{{"Load-Bearing Error","Kinematic Chain","Tolerance Stack"}},{{"Three noodle beams fall in lanes.","A chain of three joints swings out from the Bantam.","Stacked tolerances shrink the safe space each beat."}},"Gantry Drop","Loads drop into two of the four loading bays; take an empty bay or the north floor."},
 {BossId::BlizzardBroody,{{"Snowpack","Whiteout Pursuit","Ice Shear"}},{{"A deep snowpack circle slows anyone inside.","A whiteout follows you; keep moving.","A shear line of ice cuts across the floor."}},"Whiteout Gust","Gusts push everyone across the ice; a drift or shelter lee holds you."},
 {BossId::OrchardHen,{{"Root Claim","Harvest Cycle","Seed Exchange"}},{{"Three root circles grab the ground.","A harvest circle is reaped at your spot.","Three seeds sprout into small circles."}},"Falling Fruit","Four small squares are marked under the branches, then fruit drops on them."},
 {BossId::ChimneyRooster,{{"Soot Curtain","Chimney Draft","Flue Reversal"}},{{"A soot wall is fanned across the floor.","A column of air lifts and drops you.","A flue circle reverses and blasts out."}},"Soot Columns","Two soot columns fall in the middle lanes; the side bays are still air."},
 {BossId::Bellringer,{{"Bell Interference","Tolling Silence","Resonant Floor"}},{{"The echo of a bell returns along its line.","After the toll comes silence; then the floor answers.","The floor resonates sector by sector."}},"Toll Ring","Each toll sends a square ring out from the bell, wider each time; put a sector wall between you and it."},
 {BossId::ArchivistChick,{{"Recorded Footsteps","Margin Note","Revised Edition"}},{{"Your old footsteps are replayed as hazards.","A note zone is written on your spot.","The last attack is reissued, revised."}},"Quiet Please","The reading room is silenced and hurts; wait it out in the aisles behind a shelf."},
 {BossId::BrothBroker,{{"Margin Call","Volatility Halt","Liquidity Crisis"}},{{"A margin zone is called on your spot.","Trading halts in a circle; anyone inside is frozen out.","The floor dries up; the safe zone shrinks."}},"Market Crash","The trading pit crashes, then the flank aisles; the rails decide where you can cross."},
 {BossId::LanternFowl,{{"Lantern Judgment","Extinguished Path","Final Illumination"}},{{"The great eye marks a judged circle on you.","The lights go out along a path; walk the outlined route.","Every lantern flares at once."}},"Flare","A flare floods the lit middle, then the dark alcoves; follow the outlined paths."},
 {BossId::GoldenChicken,{{"Fire Egg","Electric Egg","Dive"}},{{"Fire eggs burst and burn the ground.","Electric eggs stun on hit.","The Chicken dives on a marked spot."}},"Golden Egg Bombs","One quadrant at a time is bombed with golden eggs."},
 {BossId::ChashuEmperor,{{"Braised Impact","Fat Render","Rolling Roast"}},{{"A braised circle slams your spot.","A grease slick spreads around the Emperor.","It rolls to your marked spot."}},"Rolling Pork Log","A pork log rolls across the whole room; run to a gap in the ring arcs."},
 {BossId::TonkotsuTitan,{{"Collagen Cage","Broth Tension","Emulsion Failure"}},{{"A cage circle closes on your spot.","The broth surface tenses around the Titan.","Two oil slicks split along your line."}},"Broth Geyser","Geysers erupt at two diagonal floor vents, then the other two."},
 {BossId::TruffleTyrant,{{"Aromatic Overload","Perfect Plate","Critics' Rejection"}},{{"A fragrance cloud fills the room; find the clear air.","A plate is marked on you; hit it with an egg.","The critics reject the bowl in a wave."}},"Spore Cloud","Spores fill the tasting centre, then the service corridors; the dividers are cover."},
 {BossId::SusanoChicken,{{"Storm Stage","Fifth Bowl","Final Count"}},{{"Each stage changes the storm's pattern.","The fifth ring closes in.","The room keeps the count; the last stage is the fastest."}},"Storm Cross","Lightning strikes a cross of two bars that moves each cycle; the stage pillars are cover."},
}};
inline const BossSignature& bossSignature(BossId id) {
 const int i=static_cast<int>(id);
 if(i<0 || i>=kBossCount) return kBossSignatures[static_cast<std::size_t>(BossId::GoldenChicken)];
 return kBossSignatures[static_cast<std::size_t>(i)];
}
} // namespace ramen
