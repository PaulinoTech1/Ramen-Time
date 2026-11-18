# Living Arena: 4-core engine, Golden Chicken arena changes and prop moves

Date: 2026-11-18. Owner direction (Boss, in conversation). Status: approved to build ("build it out").

## Why

The -O2/ThinLTO engine work left the Pixel 10 Pro XL mostly idle (about 2.5 ms CPU of a
16.7 ms frame; a 600-tick replay simulates in 6.3 ms). Boss wants that room spent on
complexity and fidelity: bosses that reshape their arena, and an arena whose physical
objects both sides can exploit, Mortal Kombat style. Start with the Golden Chicken
(the Market opening fight), then the other bosses, then the living world outside
fights, then graphics.

## Goals

1. **4-core foundation.** A small worker pool (the GL thread plus 3 workers) with a
   deterministic `parallelFor`, used first by real per-frame work.
2. **The Golden Chicken reshapes the Market**, permanently within a fight, tied to its
   phases and the two cutscene videos:
   - Phase 1 (Golden): intact Market. Props: stockpots, stall awnings, soy barrels,
     hanging lanterns.
   - Phase 2 (Phoenix Flower, after *Depths of Darkness*): the Market comes back
     scorched. Some stalls are collapsed into burning debris that blocks movement and
     keeps burning. The floor gets tighter and maze-like.
   - Phase 3 (Poltriumph, after *The Void*): wreckage is scattered by the black hole;
     loose debris pieces litter the floor to be grabbed.
3. **Prop moves, both sides.** Each prop is a signature move with its own animation,
   impact and feedback. Unmistakable: the player must feel they are exploiting the
   environment.

| Prop | Player move | Effect |
|---|---|---|
| Stockpot | heave overhead, slam | broth splash zone: heavy damage, the boss is slowed |
| Stall awning | rip it down onto the boss | heavy damage, the boss is pinned (cannot act) briefly |
| Soy barrel | kick it rolling | rolls in the facing direction, hits the boss on contact |
| Hanging lantern | swing it into the boss | damage plus the existing chili-burn status |
| Debris (P2/P3) | flip it up and launch it | heavy thrown projectile |

   - The Golden Chicken uses props too: it reaches for a prop with a readable
     telegraph (existing fairness rule: every attack has a readable telegraph and
     counterplay), then hurls it at a player. Counterplay: dodge the marked landing
     zone, or deny the prop by using it first (the reach then whiffs).
   - Props break when used and do not come back. The arena wears down over the fight.
4. **Feedback for every prop move:** a hit-stop freeze on impact, a camera punch, a
   per-prop sound, a per-prop DualSense rumble pattern, a large impact flash, and a
   prompt that lights the prop and shows the Interact button when in reach.

## Non-goals (this round)

- The other 18 bosses' props (they reuse the system next).
- The living world outside fights. Graphics upgrades (they need screenshot approval).
- Physics simulation of arbitrary rigid bodies. Props move on scripted, deterministic
  paths.

## Anti-goals

- Anything that breaks determinism: a replay must reproduce the fight exactly. The
  worker pool must never let thread timing reach gameplay state.
- Unfair prop attacks: no prop hit without a telegraph; no prop that can trap a player.
- Lower frame rate or resolution on the Pixel.
- Breaking existing saves: older RTARENA saves must still load.

## Constraints

- Gameplay lives in the header-only C++ simulation (`gameplay/`), host-tested with
  MSVC (`tools/check-host.py`), deterministic on the existing LCG.
- Interact is already the revive/cure button in fights. Revive keeps priority: Interact
  near a downed or poisoned teammate revives; otherwise it uses a prop in reach.
- RTARENA moves to version 7 with the prop state; versions 1-6 load with the
  phase-appropriate default layout.
- The replay hash surface includes the arena, so the golden replay's expected hashes
  move. That is an intentional behavior change; the goldens are regenerated and the
  device replay test must still show run-vs-run agreement.
- New `Player::events` bits drive Java haptics and sound (existing pattern).

## Approaches considered

1. **A generic prop system in the Arena (chosen).** One `ArenaProps` block (fixed
   array, scripted motion) owned by the Arena; per-phase layouts; per-kind move tables.
   Reusable by the other bosses next.
2. Golden Chicken-only code inside `golden_chicken.h`. Faster for one boss, but every
   later boss would copy it. Rejected: the next step is the other bosses.
3. A rigid-body physics library. Rejected: nondeterministic across toolchains, heavy,
   and the props move on readable scripted paths anyway.

## The 4-core pool

`gameplay/job_pool.h`: a fixed pool of 3 worker threads plus the calling thread.
`parallelFor(count, fn)` splits `[0,count)` into fixed chunks and blocks until all are
done. Each index writes only its own output slot, so results never depend on which
thread ran them or when. Gameplay reductions happen afterwards on the calling thread in
index order. With the pool disabled (or count small) it runs inline, producing
identical output. First uses:
- building many models at once (the domain show's 19 boss figures, the arena props),
  then drawing them in order on the GL thread;
- per-frame prop/debris presentation work.

## Left to the builder

Exact tuning numbers (damage, radii, timings), model shapes and animation curves,
sound and rumble patterns, all within the rules above and checked by host tests and the
device replay test.

## Addendum: "this is usable" cues (approved 2026-11-18)

Why: the gold prompt only appears inside grab reach, so nothing told a player from
across the Market that the props are theirs to use. Presentation only (no gameplay
state, no replay change). One color rule: gold means usable, red means the Chicken
is reaching for it; burning and spent props never cue.

1. **Wake-up wave** when a layout is set (fight start, a restore, Phase 2 and 3):
   each usable prop, left to right 5 ticks apart, hops, flashes gold, and sends out
   a gold ring with rising sparks (30 ticks each; under 2 s in all).
2. **Gleam**: every unused prop catches a gold star glint for 18 ticks every 4 s, on
   its own offset.
3. **Invitation**: from twice grab reach inward, the prop leans and rocks toward the
   nearest player, tints gold, and a faint gold ring grows; at reach the existing
   solid ring and marker take over.

Left out: character head-turn animation (player model change); a gleam sound.
Code: `propCue`/`applyPropCue` in `gameplay/arena_props_model.h` (host-tested in
`tests/arena_props_tests.cpp`), drawn in `drawArenaProps` (native.cpp).
