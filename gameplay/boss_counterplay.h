#pragma once
#include <array>
#include "boss_registry.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 1: Mechanical counterplay cards for all 19 bosses.
// C2-safe: callers show a card only once the boss is discovered (or wiped on).
// Kettle Warden keeps its exact H-FH-2 text verbatim so all existing pins hold.
inline constexpr std::array<const char*, kBossCount> kBossCounterplayCards{{
 // 0: KettleWarden (exact H-FH-2 text preserved)
 "The Kettle Warden seals the vents. Marked floor panels burst for 20 damage unless you vent them: throw an egg across a panel before it bursts. Its suction pulls loose eggs toward one point, then fires along a line at the nearest player: do not stand in the line. Its vessel breaks on the third strike for 25 damage: move clear before then.",
 // 1: CensusHen
 "The Census Hen audits your footing. Step out of its marked audit ledger zones before the stamp falls, dodge sideways when Red Tape sweeps the floor, and punish right after Unpaid Balance.",
 // 2: Glassbeak
 "Glassbeak refracts lanes across the Common. Watch the prism line before Fractured Horizon fires, sidestep Prism Walk decoys, and throw charged eggs during its post-shatter recovery.",
 // 3: RailConductor
 "The Rail Conductor runs on strict schedules. Clear the marked track lanes before Departure Window rushes through, dodge across Platform Transfer, and strike while it resets after Missed Connection.",
 // 4: BrineMatriarch
 "The Brine Matriarch shifts the lake shallows. Step onto dry ground when Salinity Front surges, dodge perpendicular to Undertow Spoon, and use Floating Islands for safe throws.",
 // 5: ChalkComb
 "The Chalk Comb draws geometric traps. Stay outside the chalk triangle before Triangle Inequality snaps shut, avoid cornering yourself on Non-Euclidean Detour, and counter after Proof by Contradiction.",
 // 6: LatticeBantam
 "The Lattice Bantam stacks mechanical strikes. Move clear of Load-Bearing Error drop zones, circle around Kinematic Chain sweeps, and unload eggs during Tolerance Stack recovery.",
 // 7: BlizzardBroody
 "The Blizzard Broody blankets Elm Park in frost. Keep moving so Snowpack does not slow you, dodge laterally through Whiteout Pursuit, and sidestep the straight-line Ice Shear.",
 // 8: OrchardHen
 "The Orchard Hen roots the ground. Step off sprouting rings before Root Claim erupts, strafe around Harvest Cycle volleys, and punish right after Seed Exchange.",
 // 9: ChimneyRooster
 "The Chimney Rooster controls soot and updrafts. Dodge through Soot Curtain rather than backing into walls, brace or sidestep Chimney Draft pulls, and stay clear of Flue Reversal blasts.",
 // 10: Bellringer
 "The Bellringer rings shockwaves across the floor. Watch concentric rings on Bell Interference, move off Resonant Floor tiles before they chime, and throw during Tolling Silence recovery.",
 // 11: ArchivistChick
 "The Archivist Chick replays your path. Do not linger on your own trail during Recorded Footsteps, sidestep Margin Note markers, and punish right after Revised Edition.",
 // 12: BrothBroker
 "The Broth Broker trades in sudden swings. Dodge clear before Margin Call settles, hold your throws during Volatility Halt, and restock eggs immediately after Liquidity Crisis.",
 // 13: LanternFowl
 "The Lantern Fowl tests positioning in light and shadow. Step out of Lantern Judgment beams, keep moving through Extinguished Path, and counter hard after Final Illumination.",
 // 14: GoldenChicken
 "The Golden Chicken escalates across three phases. Dodge dives and fireballs in Phase 1, stay clear of Phoenix scream rings and burnt eggs in Phase 2, and dodge grabs, ricochets, and poison in Phase 3. Enraged at a quarter health, the scream pulses twice.",
 // 15: ChashuEmperor
 "The Chashu Emperor builds heat with every slam. Dodge clear of Braised Impact shockwaves, avoid sizzling Fat Render pools, and sidestep Rolling Roast charges.",
 // 16: TonkotsuTitan
 "The Tonkotsu Titan traps you in rich broth. Dodge out before Collagen Cage closes, keep distance during Broth Tension waves, and punish during Emulsion Failure.",
 // 17: TruffleTyrant
 "The Truffle Tyrant overwhelms the arena with aroma clouds. Step out of Aromatic Overload zones, dodge Perfect Plate strikes, and attack during Critic's Rejection recovery.",
 // 18: SusanoChicken
 "The Susano Chicken fights across five stages. Respect Frame Severance lines in Stage 1, weave through Falling Armory in Stage 2, punish the predictable repeats in Stage 3, clear District Fold walls in Stage 4, and save dodges for Feather Verdict in Stage 5.",
}};

inline const char* bossCounterplayCardText(BossId id) {
 const int idx = static_cast<int>(id);
 if (idx < 0 || idx >= kBossCount) return "";
 return kBossCounterplayCards[static_cast<std::size_t>(idx)];
}
} // namespace ramen
