# Nightmare Difficulty: Baseline Measurement (Priority 1)

Date: 2026-11-07. Harness: `tests/baseline_difficulty.cpp` (host-only, deterministic,
seeded boss RNG). Bots are scripted policies, NOT human players. A bot win proves the
mechanics allow a win with that policy; it says nothing about human win rates.
No device/FPS claim. Run with `tests/run-baseline.cmd` or the `baseline` runner.

## Results (pre-overhaul)

| Policy | Outcome | Time | Attacks | Player dmg | Eggs hit |
|---|---|---|---|---|---|
| Skilled solo | Victory | 46.1s | 10 (13.0/min) | 25 | 180/196 (91.8%) |
| Passive solo | Defeat (P1) | 64.9s | 10 (9.2/min) | 100 | 9/12 (75.0%) |
| Skilled 4-player | Victory | 11.8s | 3 (15.2/min) | 25 | 180/200 (90.0%) |

Skilled bot: holds a 3.5-5.5 range band and strafes, throws uncharged eggs on
cooldown with velocity lead, restocks at supply pads below 5 eggs, dodges telegraphed
attacks that threaten its position 12 ticks before execution, sidesteps travelling orbs.
Passive bot: stands at spawn, throws on cooldown, never moves, dodges or collects.

## Why the fight is easy (confirmed, not assumed)

1. **Attack cadence is very low.** Phase I cycle is Flight 120 + Approach 90 +
   Telegraph ~72 + Execute ~30 + Recovery 90 + Flight 120 = ~8.7s per attack.
   The boss initiated only 10 attacks in the 46s skilled-solo fight. Boss idle
   time (Flight + Recovery) was 47.8% of the fight (51.6% in the passive run).
2. **The boss is hittable ~100% of the time.** Even in Flight (height 2.2) the
   hurtbox (body to height+1.8, head to +2.45) is reachable by eggs aimed at
   0.9 + boss height. There is no invulnerability window in any state.
3. **Player DPS dwarfs boss HP.** One skilled bot sustains ~39 DPS (180 hits x 10
   damage / 46s) against 600 HP per phase: ~15s per phase. Four players: ~12s
   for the whole encounter.
4. **No multiplayer scaling.** Boss HP is a flat 600 per phase and attack cadence
   is unchanged with player count. The 4-player fight is 4x faster than solo.
5. **Telegraphs are long and marks are static.** Telegraphs run 30-90 ticks
   (0.5-1.5s); Dive/Teleport marks snapshot the target position at telegraph
   start, so strafing defeats them without dodging. The skilled bot used 5 dodges
   in 46s.
6. **The boss is slower than the player.** Approach 0.03 units/tick (1.8 u/s) vs
   player walk 4.0 u/s. The player dictates range permanently; the boss cannot
   punish kiting.
7. **No memory, no combos, no adaptation.** Attack selection is uniform random
   from the phase pool; target is uniform random each attack; the boss never
   punishes repeated player behavior.
8. **Phase transitions are instant.** `enterPhoenix` / `enterPoltriumph` take
   effect in a single tick: no transition state, no telegraph, no hazard.
9. **Poltriumph has no ricochet.** Charge is a straight line; a wall hit
   self-stuns. There is no reflection, no rebound chain, no pinball movement.
10. **Egg supply is the real gate for passive play, not boss damage.** The passive
    bot died in Phase I after 10 attacks, but only because it threw its starting
    12 eggs and never restocked. The skilled bot restocks freely (8 pads, +3,
    15-tick refill).
11. **Poison never lands on a competent player.** 0 poison applications in both
    skilled runs. Peck is a 1.2-range melee attack from a boss that approaches
    at 1.8 u/s and stops at 2.5 units. Its lethality (1 dose kills an unprotected
    player in ~50s, no solo cure) is therefore untested by real play.

## Baseline invariants (kept as regression gates)

- Boss stays in the arena (x in [-6.5, 6.5], z in [-4, 4.5]); positions finite.
- Deterministic: identical seed reproduces identical boss state/position/attack.
- Skilled solo CAN win (winnability floor). The overhaul must raise cost, not
  remove the win path: target post-overhaul skilled-solo victory in ~2.5-4 min
  with 150+ damage taken and 15+ dodges, passive solo defeated in Phase I,
  skilled 4-player victory in ~60-90s. These are calibration targets for
  Priority 10, not assertions.
