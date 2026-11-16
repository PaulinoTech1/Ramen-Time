# Long-duration reliability soak (Validation P9, host-side)

The host soak drives the game simulation far longer than any other
suite and checks it stays correct throughout. It is a host suite only:
it runs `Session` through scripted inputs on the build machine, with no
production code, no device contact, and no new rendering, save-format,
JNI, shader, or fallback-path change. The harness drives the public
`Session` APIs externally, exactly like the replay driver
(`docs/validation/replay-format.md`).

Suite: `tests/long_duration_soak_tests.cpp` (ctest name
`long_duration_soak`, runner `tests/run-long-duration-soak.cmd`).

## Scenarios

| # | Scenario | What it drives | Length |
|---|---|---|---|
| 1 | Explore wander | 12-player scripted exploration, map open/close cycles, round-trips at intervals | 90,000 ticks |
| 2 | Directed tour | Gate-by-gate tour of all 10 areas, including the Technocopia lobby and research floor | 14 gate legs + 4 interior legs |
| 3 | Opening Golden | The full opening fight to its conclusion | 985 ticks (measured) |
| 4 | Kettle Warden | Regional fight, deliberate driver | 1,533 ticks (measured) |
| 5 | Chashu Emperor | Regional fight, random driver | 3,650 ticks (measured) |
| 6 | Susano Chicken | Five-stage endgame fight, deliberate driver | 4,838 ticks (measured) |
| 7 | Save/load churn, exploration | 24 save/load cycles mid-exploration | ~13,400 ticks |
| 8 | Save/load churn, fight | 9 save/load cycles mid-opening-fight | 1,442 ticks (measured) |
| 9 | Regional restore | One restore mid-regional-fight | 300 ticks + restore |
| 10 | Presence churn, exploration | Presence flapping across all 12 slots + map-owner disconnects | 5,000 ticks |
| 11 | Presence churn, fight | Poison seeded + presence flapping in a regional fight | 4,141 ticks (measured) |
| 12 | Determinism | The same long run twice: 30,000-tick wander + full Kettle fight | 20 checkpoints |

Total: roughly 200,000 stepped ticks per suite run, plus 33
save/load cycles and 20 determinism checkpoints.

Tick counts marked "measured" are the values observed on the
reference run (g++, `-O2`, Linux VM, base `44a258e5`); they are
reported, not asserted, except where a scenario pins a structural
property (termination within a cap, a stage reached, an outcome
recorded exactly once).

## Invariants

Exploration (scenarios 1, 2, 7, 10):

- `validWorld` and `validProgress` hold at every sampled tick.
- The world clock never moves backward: `(day, minuteOfDay)` is
  lexicographically non-decreasing, and the clock rolls past day 1.
- Every gate leg of the tour arrives in the expected area; the
  visited mask covers all 10 areas.
- The map opens, stays open under idle steps, and closes, on every
  cycle; a map-owner disconnect closes the overlay within one tick
  (disconnect-fairness D4).
- Save/load round-trips are byte-identical on all 43 records and
  hash-equal at the snapshot (see "Restore semantics" below).

Combat (scenarios 3-6, 8, 11):

- Opening fight: `validState` holds at every tick.
- Regional fights: boss health within `[0, max]`, boss state in
  range, boss height within `[0, 2.2]`, player health within
  `[0, 400]` and positions within the arena bounds, egg damage
  within `[0, kMaxEggDamage]`, Susano stage within `[0, 5]`.
- Every fight terminates within its cap (no stuck states).
- The outcome records exactly once: the opening defeat increments
  `defeats` by exactly one and is stable over 600 idle ticks; a
  regional victory sets the defeated flag and blocks re-challenge;
  a regional wipe records neither a victory nor a progress defeat
  and leaves the boss re-challengeable; the Susano victory sets
  `susanoDefeated` and offers no rematch.
- Susano stages never regress within a fight, and all five stages
  are reached.
- Disconnect churn in a fight: poison neither ticks nor spreads on
  a disconnected slot (disconnect-fairness D1), checked every tick
  against the previous tick's values, with a non-vacuity check that
  presence actually flapped.

Save/load churn (scenarios 7-9):

- Every cycle: all 43 records byte-identical after the round-trip,
  and `replayStateHash` equal at the snapshot.
- The restored session stays valid under continued stepping on its
  own future (60 ticks per cycle).
- Restore idempotence: restoring the restored session yields
  byte-identical records again.
- A restore mid-regional-fight drops the fight cleanly: the
  restored session has no regional encounter, is valid exploration
  state, and can re-challenge the undefeated boss. Regional fights
  are transient and are never checkpointed; there is no checkpoint
  record for them.

Determinism (scenario 12):

- The same scripted run twice produces identical `replayStateHash`
  at every checkpoint (20 checkpoints: 10 wander + 9 fight + 1
  final). Same-toolchain scope only, per the replay format doc;
  hashes are never compared across toolchains.

## Restore semantics: what a restore does and does not preserve

### Snapshot fidelity holds; continuation equality does not

A restore reproduces all 43 persisted records byte-identically.
It does NOT reproduce the session's future: the restored session,
stepped with the same inputs as the unrestored session, will in
general diverge. This is by design, not a defect. A restore
deliberately resets transient gating state that is never
serialized:

1. **Mastery anti-farm cooldowns** (`Arena::masteryCooldown`, 300
   ticks). After a technique earns 1 XP it cannot earn again for
   5 seconds. The cooldowns are not serialized, so a restore
   clears them and the restored session re-earns XP the unrestored
   session's active cooldown would suppress. Measured: a
   mid-fight continuation diverged at +10 ticks on exactly one
   mastery token (player 3, technique 0: 1 vs 2 XP).
2. **QTE gating cooldowns** (`closeQteCooldown`, re-armed to 300;
   `bossCluckCountdown`, re-armed to 360). A restore drops the
   cinematic/QTE transient and re-arms the trigger
   (`gameplay/session.h`: "a restore drops the QTE and re-arms the
   trigger").
3. **Gate cooldown** (`DistrictWorld::gateCooldown`, reset to 30
   on load). Measured: 20 in the source, 30 in the restored
   session at the same snapshot.
4. **Input-edge tracking** (`requireRelease`). The loaders reset
   the held-state tracking, so the first Confirm edge after a
   restore is consumed differently. Measured: an exploration
   continuation diverged at +13 ticks on the narrative record
   alone (dialogue advanced on a different tick).
5. **Volley rotation** (`GoldenChicken::volleyRotation`), reset on
   restore; it offsets volley target picks.
6. **Cinematic/QTE transient**, including the `cinematicDef`
   pointer, dropped on restore (excluded from the hash by design
   in `gameplay/replay.h`).

Making continuation equality hold would require serializing the
gating state. That is a save-format decision for Boss; the soak
does not implement it and does not assert continuation equality
anywhere. The soak pins snapshot fidelity, restored-session
validity, restore idempotence, and no-restore determinism, which
are the invariants the architecture actually provides.

An earlier prototype run showed a 600-tick fight continuation
matching exactly. That run is consistent with this finding: no
cooldown-suppressed grant and no re-armed gate fired inside its
window. It does not establish continuation equality in general.

### The restore mirror: builds must be re-derived

The codec round-trip helper (`qaCodecRoundTripSession`) loads the
raw records only. The real restore path re-derives the arena
builds (`restoreLevels`, `restoreLoadouts`, `restoreMastery` each
call `applyBuilds`), and the harness mirrors it by calling
`applyBuilds` (plus the regional `applyBuilds` when a regional
fight is active) after every round-trip. Without the mirror, the
restored session fights with default builds: measured, a
continuation diverged within 2 ticks on one egg-damage token
(11 vs 10) from a different `chargePercent`. This is a harness
requirement, not a production defect: every production restore
path re-derives builds.

### The regional projection and the hash

`replayStateHash` includes a regional projection. A session with
an active regional fight therefore hashes differently from its
own restore (which correctly has no regional encounter), even
though all 43 persisted records match. The regional-restore
scenario asserts record identity only, never hash equality, and
says why.

### Loadable setup states

`validBossRecord` requires a defeated boss to have been
encountered with `bestPhase >= 1`; every production writer of
`defeated` sets the companion fields atomically. Harness setups
that mark bosses defeated must mirror the post-victory record
shape (encountered, `bestPhase`, victory count), or the state is
unloadable. The opening victory path (`CampaignProgress::observe`)
never touches the boss record, so no production path can produce
an unloadable boss record.

## Driver notes

- **Modal stalls are expected behavior.** Press-less scripted
  movement can stall behind a dialogue modal (a story quest
  waiting for Confirm). The tour driver presses Confirm
  periodically, like a player advancing dialogue. Measured: a
  stalled Market state resumed and travelled after Confirm
  presses; the stall is a modal waiting for input, not a defect.
- **Technocopia triggers.** The entrance stoop (2, -4.5) sits
  outside the walkable z-range (clamped at -3.8); the party
  arrives 0.7 away, inside the radius-2 entry disc. Interior
  legs walk press-free (the party spawns inside a trigger disc)
  and press only at the target, with a stall burst that presses
  only while the centroid is frozen.
- **Fight drivers.** The random driver (LCG inputs, connection
  flapping) loses the opening fight and wipes Chashu; the
  deliberate driver (aim, strafe, retreat, resupply, revive,
  adapted from the acceptance-matrix shape) wins Kettle and
  Susano. Outcomes under a scripted driver are driver skill, not
  invariants; the suite pins termination, per-tick validity, and
  exactly-once recording, and reports the measured outcomes.
- **Incidental fights.** The wander setup collects all seals, so
  the Golden rematch trigger is live. If a fight starts, the
  wander drives it to completion with the same script and asserts
  the arena invariants and the return to exploration. The
  reference run had zero incidental fights.

## Runtime budget

Target: under ~60 s on the VM. Measured reference run: **0.51 s**
(g++ 13.3.0, `-O2`, Linux VM x86_64, base `44a258e5`), 360
checks. The suite prints its own elapsed time on every run. The
runtime is dominated by the 90,000-tick wander and the fight
scenarios; the save/load cycles add 33 full 43-record
serializations and are negligible by comparison.

## What this does NOT prove

- **Device reliability of any kind.** Thermal behavior, sustained
  frame time, battery drain, and real-controller churn over hours
  cannot be observed on the host. The device soak remains
  device-owed and is tracked in the P10 backlog
  (`docs/validation/device-backlog.json`).
- **Cross-toolchain determinism.** The determinism scenario
  compares two runs on the same toolchain only.
- **Presented frame time or GPU behavior.** The soak steps the
  simulation only; it renders nothing and measures no GPU time.
- **Human playability.** Scripted drivers are not players: a
  scripted wipe does not mean a fight is too hard, and a scripted
  win does not mean it is too easy.
- **Restore-continuation equality.** Disproven by design; see
  "Restore semantics" above.
