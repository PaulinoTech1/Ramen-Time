# Deterministic gameplay replay (P2, validation system)

Headless, deterministic replay of the Ramen Time simulation: a replay file
records an initial state, a seed, and a dense input sequence; the driver
(`gameplay/replay.h`) re-runs the inputs through `Session::step` and
compares observed state hashes against the recorded expectations. Same
inputs on the same build produce identical hashes; any behavior change
that moves authoritative state moves a hash. The framework is additive:
no production code includes `replay.h`, no save format changes, no JNI
change, and the driver is only `Session::step` calls plus reads through
the existing save writers.

## Replay file format (RAMENREPLAY v2, v1 reads preserved)

LF lines, single-space tokens, classic locale, `max_digits10` floats
(exact round-trip). The parser tolerates one trailing `\r` per line
(CRLF input canonicalizes to LF on re-serialize). Layout, in fixed order:

```text
RAMENREPLAY 2
initial fresh-fight
seed 1380011333
presence 15
ticks 600
tick 0 <12 slots x 14 fields>
...
tick 599 <12 slots x 14 fields>
expect 60 3231965190
...
expect 600 2708993041
```

- `initial`: a named setup. `fresh` (default-constructed Session) and
  `fresh-fight` (the opening fight, mirroring the `startOpening` test
  pattern: `OpeningStage::Fight`, `RunKind::Opening`, `makeOpeningFight`,
  `applyBuilds`, `setPresence`, `meal.beginFight`). Unknown names are
  rejected. New initials are added in `setupReplayInitial` only, with a
  version bump if an old file would change meaning.
- `seed`: the live boss LCG seed read from the constructed initial state
  (Golden Chicken: `0x52414D45`). The driver REFUSES a file whose seed
  disagrees with the live seed before stepping; replays never re-seed.
- `presence`: 12-bit player-presence mask, passed to `Session::step`.
- `ticks`: exactly this many tick lines follow, numbered `0..ticks-1` in
  order. Each tick line holds 12 slots in order; each slot holds 14
  fields in `Input` order: `x z aimX aimZ fire connected dodge charge
  cancel interact collect guard lockToggle aimHold` (floats, then
  `0`/`1` bools). Inputs are
  DENSE: a release tick is behaviorally significant (requireRelease
  semantics), so every tick is recorded even when nothing changes.
  Non-present slots carry default (disconnected) inputs.
- `expect`: one or more lines, strictly increasing ticks in `[1, ticks]`,
  the last one exactly `ticks`. An expect tick `T` is the hash AFTER `T`
  steps (1-based). Hashes are unsigned 32-bit decimal.

The parser is strict: fixed line order, exact tick counts, exact token
counts, finite floats only (full consumption), `0`/`1` bools only, and no
trailing content. Errors name the line number and the reason.

## Version history

- v1: 12 fields per slot (no `lockToggle`/`aimHold`). v1 files still
  parse and verify: the two v2 inputs read as `false`, so a v1 replay
  re-simulates exactly as it did before v2 existed. A parsed v1 file
  re-serializes as v1, byte-identically. The preserved v1 golden
  `tests/replays/opening_fight_600_v1.replay` pins this; its checkpoint
  hashes are identical to the v2 golden's.
- v2 (current): 14 fields per slot, appending `lockToggle` (R3 edge)
  and `aimHold` (L2 held) so re-simulation reproduces lock/aim behavior.
  The writer always emits v2 for new captures. Versions outside 1..2
  are rejected, as are version/field-count mismatches (a v2 magic with
  12-field tick lines, or a v1 magic with 14-field tick lines).

## State hash

`replayStateHash(const Session&)` is FNV-1a 32-bit (offset `2166136261`,
prime `16777619`, the same function as `mealHash`/`stateHash`) over
length-framed records (`size + ":" + record`, so no boundary ambiguity).
The framed records, in fixed order, are the outputs of the 43 existing
save writers, read-only: arena (`RTARENA`), world, quests, progress,
clock, NPC memory, boss progress, domain, meal, levels, loadouts,
mastery, opening, weather, winter, fortune, chats, cat, narrative,
hospital, credit log, campaign, NPC roster, and the 20 landmark/interior
records. A regional projection follows: the literal `NO-REGIONAL` marker
when no regional fight is active, else the regional fight's id, boss
health, defeated flag, boss position, and boss state, plus the regional
arena's full `RTARENA` payload.

Hashed means: every durable record plus the regional accessors and the
regional arena. Excluded by design: cinematic/QTE transient state
INCLUDING the `cinematicDef` pointer (address-dependent); camera,
`viewAspect`, and reduced-motion state; map overlay, builder/cooking/
challenge/customer modal transient state, tutorial, and voice queue;
`ProfileStore`, slot bindings, host slot, and the legacy latch; last-seen
observation counters; regional-encounter boss INTERNALS (only the
accessors and the regional arena are hashed: a change confined to boss
internals moves the hash when it changes an observable outcome);
profiler/wall-clock/thermal state; `StoryQuestRuntime`/`FestivalModal`
runtime (no saver exists; outcomes persist via `RTQUEST` marks); R3
lock-on / L2 aim transient state (`lockedOn`, lock timers, cooldown,
`aiming`): never serialized, never hashed. Their EFFECTS (facing,
movement, egg trajectories) land in durable records and hash there; the
v2 input fields are what make re-simulation reproduce them.

## Determinism scope

Hashes are comparable across runs and across revisions built with the
SAME toolchain. Cross-toolchain equality (g++ vs MSVC vs clang) is NOT
assumed: the checked-in golden replay must verify on every gate that runs
the suite, and a toolchain divergence fails the suite loudly. The one
known determinism hazard, wall-clock profiler spans, is excluded: the
driver always steps with `profiler=nullptr`, and timings never feed
gameplay. The sim has no other wall-clock, `rand()`, or unordered
iteration in the stepped path (verified by grep at P2 assessment).

## The worked replay

`tests/replays/opening_fight_600.replay`: 600 ticks, presence 15,
`fresh-fight`, the `profile_bench` cooperative LCG input program (seed
17, slots 0-3), checkpoints every 60 ticks plus the final tick (10
checkpoints). `tests/replay_tests.cpp` verifies it, proves capture
reproduces the file byte-for-byte, proves a double run is identical,
proves driver-vs-manual bit-identity, and proves both divergence
directions (a wrong expected hash fails at its own tick; one perturbed
input diverges at the next checkpoint; a re-seeded file is refused).

Regenerate the golden ONLY after a Boss-approved behavior change, never
to paper over a divergence:

```sh
replay_tests --capture tests/replays/opening_fight_600.replay
```

Capture mode writes the file only after the fresh capture verifies
clean. A regenerated golden is a deliberate, reviewed change: the diff
is the behavior change's fingerprint.

## What P3 (emulator automation) needs from this

- Consume `.replay` files as the input language: P3 records emulator
  inputs into this format (dense ticks, same 14-field v2 slots; v1 files
  are still accepted) and verifies
  them with `verifyReplay`, or captures expected hashes on host and
  compares against emulator runs.
- Do NOT compare emulator hashes against host hashes unless the emulator
  build's float-text rendering is proven identical to the host toolchain
  first; the determinism scope above is same-toolchain. If P3 needs
  cross-build comparison, it must first establish a toolchain-equivalence
  proof (same golden verifying on both) and record it, or compare
  emulator-vs-emulator only.
- The `REPLAY*` stdout lines are the generator's input: P3 evidence logs
  that embed replay blocks must keep the exact line format
  (`docs/validation/gate-report-schema.md`, replay section). A replay
  block is header, checkpoints in increasing tick order, one result.
- New initials for emulator scenarios (e.g. a mid-campaign state) go
  through `setupReplayInitial` with the same refusal semantics: the seed
  is read from the constructed state, never injected, and an unknown
  initial is rejected.
- The hash surface is the durable records only. Emulator-only state
  (frame timing, thermal, GPU) is never part of a replay hash; P3 records
  those separately, never by extending this format's hash.
