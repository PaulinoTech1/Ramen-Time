# Phase D: Native Player Expansion (4 to 12)

2026-11-12. Twelve-player expansion, Phase D. Scope: expand the native sim,
targeting, bitmasks, presence handling, QTE membership, and the JNI contract
from 4 to 12 players. No gameplay routing (Phase E), no lobby/menu UI
(Phase F), no boss scaling or retuning (Phase G), no balance changes, no
camera/HUD changes beyond the expanded snapshot, no controller Stages C/D
work. Per-character first-clear XP ledger NOT implemented (Boss-gated).

## 1. JNI contract: old to new

The contract lives in one leaf header, `gameplay/jni_contract.h`, included by
`native.cpp` and by the contract test. Java has no shared header with C++;
the Java side matches by inspection (see section 6) and is
IMPLEMENTED_UNVERIFIED until Grok's compile run.

| Item | Before | After | Where |
|---|---|---|---|
| Input packet | 44 floats (4 x 11) | 132 floats (12 x 11) | `jni_contract.h` kFrameInputSize; `GameActivity.java` pending/controls |
| Snapshot | 59 floats (4 x 10 + 19 globals) | 139 floats (12 x 10 + 19 globals) | `jni_contract.h` kFrameSnapshotSize; `GameActivity.java` snapshot |
| Input stride | 11 floats/player, field order unchanged | unchanged | `native.cpp` frame() |
| Snapshot stride | 10 floats/player, field order unchanged | unchanged | `native.cpp` snapshot fill |
| Snapshot globals base | index 40 | index 120 | `native.cpp`, `GameActivity.java` |
| Presence / collectMask width | 4 bits, mask 15u | 12 bits, mask 4095u | `jni_contract.h` kPresenceMask; all `&15u` sites |
| Steps clamp | 0..6 | unchanged | `native.cpp` frame() |
| Guard | literal `!=44 \|\| !=59`, silent return | `validFramePacket()` predicate, silent return preserved | `native.cpp` frame() |

Snapshot globals keep their relative order, shifted +80: boss HP [40] to
[120], ticks [41] to [121], boss state [42] to [122], boss attack [43] to
[123], phase [44] to [124], result/explore [45] to [125], opening stage
[46] to [126], opening line [47] to [127], opening selection [48] to [128],
ajitama [49] to [129], counterOpen [50] to [130], diner fullness [51..54] to
[131..134], truffle fields [55..58] to [135..138].

The silent-guard failure mode (wrong sizes = silent return, no error) is
addressed by the contract test, not removed: `tests/jni_contract_tests.cpp`
pins both sizes, both strides, the globals base, the mask width, and the
guard predicate's accept/reject behavior, including rejection of the stale
44/59 pair. A future size change that updates only one side fails the
contract test on the host.

## 2. Capacity representation

Gameplay headers use literals (12, 11, 4095u) at the classified sites,
matching the codebase's existing literal style. No `kMaxPlayers` constant is
threaded through the 100+ gameplay headers: include order is fragile
(`session.h` relies on transitive includes) and a shared constant would be a
new coupling for no behavioral gain. The contract test cross-checks the
gameplay array sizes against 12 as a tripwire (`jni_contract.h` carries the
constants only for the JNI boundary and the test).

## 3. Formations (first 4 players bit-identical)

Every formation keeps the first four positions exactly as authored and
extends in rows of four. Verified inside `validWorld` (+/-7 / +/-3.8) and
arena bounds.

- Arena spawn pads: `pad(p) = -4.5 + 3*(p%4)`, `padZ(p) = 3.5 / 2.0 / 0.5`
  by row `p/4`. The constructor sets x AND z (z previously stayed at the
  default 3.5f, which equals row 0). The pickup check uses `padZ`.
  `supplyX/supplyZ` index<4 branches are unaffected (they index supplies,
  not players).
- World walkers: `x = -1.8 + 1.2*(i%4)`, `z = 1.5 - 1.2*(i/4)` (rows
  1.5 / 0.3 / -0.9). Travel arrivals: the spread coordinate uses `i%4`, the
  inward coordinate steps 0.8 per row further inside. Technocopia arrivals:
  x = +/-5 stepping 0.8 inward per row, `z = -0.6 + 0.4*(i%4)`.
- Opening walkers: first 4 as authored; rows at z = 3.5 / 2.3 / 1.1. Door
  formation: `x = -0.9 + 0.6*(j%4)`, z rows stepping 1.2 inward (entering
  3.5 / 2.3 / 1.1, exiting -2.3 / -1.1 / 0.1).
- Session regional/rematch/Susano spawns: `x = -1.5 + (i%4)`,
  `z = 3 / 1.5 / 0` by row.
- Native entrance queue: `qx = -1.8 + 1.2*(i%4)`, `qz = -2.3 + 1.2*(i/4)`,
  retreat target `(pad(i), padZ(i))`. Pad boxes render at `(pad(i), padZ(i))`.

## 4. Save version table

Only count-changing records bump. Every loader accepts all prior versions;
legacy payloads load with the first 4 slots identical and slots 4..11 at
fresh defaults. Runtime arrays and persistence must agree in arity or
progression for slots 4..11 silently drops (the Phase C duplication window
means legacy records drive the load path until Phase E).

| Record | Old | New | Legacy branch |
|---|---|---|---|
| RTLEVEL | 1 | 2 | v1 reads 4 records, slots 4..11 default (Lv 1) |
| RTLOADOUT | 1 | 2 | v1 reads 4, slots 4..11 `startingLoadout()` |
| RTMASTERY | 1 | 2 | header-prefix detection; v1 reads 4 lines, rest zeros |
| RTARENA | 5 | 6 | v<6 reads 4 players; per-player boss arrays branch; hazard arrays stay 4 |
| RTWORLD | 6 | 7 | v<7 reads 4 walkers + 4 scooter flags, rest ctor defaults |
| RTOPEN | 4 | 5 | v<5 reads 4 walkers (v1: none, preserved) |
| RTMEAL | 3 | 4 | diner count 4 or 12 by version in all three load loops |
| RTPROGRESS | 3 | 4 | pair count 4 or 12 by version; slots 4..11 keep owned=1 / equipped=None |
| RTCAT | 1 | 2 | relationship count 4 or 12 by version |

Records that keep their version: RTNPCMEM 1 (wire shape unchanged, decimal
ints; masks widened `uint8_t` to `uint16_t` in memory only, old 0..15 values
remain valid), RTCHAT 1 (mask `&~15u` to `&~4095u`, voices loop to bit<12),
RTWINTER 2 (embedded RTCAT handled by `loadCat`), RTPROFILE 1 (variable N,
already 12-ready), RTJOURNAL/RTBACKUP/RTAPPLIED 1 (see section 5),
RTCAMPAIGN 1 (host is a ProfileId, no arity). All other RT* records were
verified not to serialize per-player state.

Size caps: RTARENA 65536, RTWORLD/RTOPEN/RTMEAL/RTCAT 1024, RTLEVEL/RTLOADOUT
2048, RTPROGRESS 512, RTNPCMEM 4096. Worst-case v-new payloads fit (RTMEAL v4
about 800 chars max, RTWORLD v7 about 450 chars max); caps unchanged.

## 5. Migration growth (Phase C protocol, 12 slots)

`gameplay/save_migration.h` grows to 12 slots with a `slotCount` field on
`LegacySave`: 4 for v1 texts, 12 for v2 texts. Mixed versions (levels v1
with loadouts v2, or vice versa) are Invalid, fail-closed: versions must be
equal when present. `proposeMigration` and `confirmMigration` iterate
`slotCount`; confirmations beyond `slotCount` are ignored. V1 behavior is
byte-identical (same journal bytes, same event ids). RTJOURNAL/RTBACKUP/
RTAPPLIED keep version 1. Phase H owns the v2 adoption policy; this change
only keeps migration coherent with the widened loaders. Rejected: v1-only
refusal (breaks the save_migration tests and adds a surprising restriction),
migrate-first-4-only (silent data loss).

## 6. Java scope and match-by-inspection

Phase D changes `GameActivity.java` ONLY in the packet/snapshot sizes, the
arraycopy length, and the snapshot global offsets (literals + layout
comment). Everything else stays at 4 by design:

- `Assignments` stays LIMIT=4; held arrays stay [4]; `publish()` stays p<4;
  HUD/haptic loops stay p<4; `HudText`/`GameHudView` P[1-4] regexes
  unchanged; `Controllers`, `AndroidFeedback`, `ControllerActivity`
  unchanged.
- Slots 4..11 of the controls array stay zero; presence bits 4..11 are never
  set by Java in Phase D. Phase E owns routing, Phase F owns lobby/HUD
  scaling. This is the Phase D/E boundary; the native sim accepts 12 but
  Java drives 4 until Phase E.

Match table for Grok's compile run (Java literal to native constant):

| Java | Native |
|---|---|
| `pending[132]`, `controls[132]` | kFrameInputSize = 132 |
| `snapshot[139]` | kFrameSnapshotSize = 139 |
| arraycopy length 132 | kFrameInputSize |
| `snapshot[120]` boss HP | globals base 120 + 0 |
| `snapshot[122]` boss state | base + 2 |
| `snapshot[124]` phase | base + 4 |
| `snapshot[125]` result/explore | base + 5 |
| `snapshot[126]` opening stage | base + 6 |
| `snapshot[130]` counterOpen | base + 10 |

`GameActivity.java` is mixed line endings (1224 CRLF + 1 lone LF); the edit
preserved the lone LF byte-exactly. The Java changes are
IMPLEMENTED_UNVERIFIED (no JDK on the VM); the contract test pins the native
side only.

## 7. Systems notes

- **Damage divisor UNCHANGED** (flagged consequence). The
  `(100 + 100*(n-1)/3)/100` divisor in `arena.h` (3 sites) and `session.h`
  stays. At 12 players it yields 4.66x base boss damage vs 2x at 4 players.
  That is existing tuning extended, not a Phase D retune. Phase G owns
  retuning. The party-size latch clamps to 1..12; `phaseMaxHealth =
  600 + 450*(n-1)` extends naturally (max 5550); the checkpoint cap moves
  1950 to 5550. `boss_encounter` HP formula is count-based and unchanged.
- **Golden Chicken.** `mark2X/Z` grow to 12 (per-player volley marks);
  `markCount` stays 4 (Scramble zones are a design constant). The Scramble
  overwrite range-for is left uncapped: safe once the arrays are 12 (marks
  beyond `markCount` are written but unused by the 4-zone execution). The
  3-egg volley cap (`index<3`) stays as preserved tuning (Phase G may
  revisit). Orbit/hazard/feint arrays stay 4. Fireball single-`random()`
  structure, nearest-player strict-`<` tie-break (lowest slot wins),
  anti-3-streak penalty, and count-driven weights are preserved. Susano
  `:207` validation moves `>3` to `>11`; its 4-attack pool stays 4.
- **QTE.** All per-player arrays, guards, masks, and loops grow to 12.
  `prompts[5]` stays. H-1/H-2/A-A7/L-A1 semantics unchanged: suspension-only
  gate confirmed by G-041; the A-A7b residual policy stands (if a future
  non-mash prompt is judged by `everDisconnected`, that flag must not shield
  an already-failed player). QTE state is transient, never persisted.
- **Cats and winter.** Cat relationships/cursor/result/held grow to 12;
  RTCAT 1 to 2. The winter slot-0 representative design is KEPT: the
  validation loop extends to 1..11 asserting zero stray relationships, and
  the slot-0 trust gates are unchanged.
- **NPC memory.** Masks widen `uint8_t` to `uint16_t`; validations `>15` to
  `>4095`; guards `>3` to `>11`; truncating casts widened. No version bump
  (see section 4).
- **Identities and colors.** `kPlayerIdentities` grows to 12, mirroring
  `kCharacterTemplates` exactly (name/color/blurb for all 12; template 5
  "Noor" provisional, Boss-renameable). `models.h` colors grow to 12
  (template colors); secondary apron colors for slots 4..11 are derived as
  primary mixed 60% toward white, documented in the header. Headwear and
  back-item chains are UNCHANGED: slots 4..11 share the June headband / Sol
  ladle fallback; Phase F/art owns distinct props. `pause_menu.h` names grow
  to 12. `native.cpp` per-slot colors grow to 12.
- **Counter rendering stays 4 seats** (flagged consequence). Diners grow to
  12 in the sim, but `environment.h` counter seats, drawCounter shadows, and
  the snapshot diner globals (reading `diners[0..3]`) stay 4. Phase F owns
  counter scaling. The `drawCachedCounter` cache-key array MUST grow to 12
  diners (`1 + 12*(1+kFoodCount)` at both declarations): it ranges over ALL
  diners, so leaving it at 4 would overflow.
- **Renderer cache fallback** (flagged consequence). `gfx.h` is UNCHANGED.
  Actor GPU slots use stream kinds `3+index`; kinds 5..8 are the 4 actors
  and kind 9 is eggs, so a 12-actor cache would collide with kind 9 (actor
  slot 6 would draw as eggs). `drawPlayer` falls back to the uncached
  `drawModel` path for `index>=4`, with a comment citing the kind-9
  collision. Phase I owns the renderer cache. `profileScenario` popcount
  grows to 12; the `==4` scenario thresholds are kept (12-player fights
  classify Courtyard; diagnostic wart, Phase I owns profiler scenarios).
- **Bench preservation (NOT a re-baseline).** `tests/profile_bench.cpp`:
  `cooperative()` draws LCG seeds for slots 0..3 ONLY (preserving the
  4-slot seed stream from tick 1 onward) and sums the digest over PRESENT
  players only (same measured population as before: 4 present players;
  frozen absent slots excluded). `world()` keeps its `i<4` input loop and
  slot-0 spawn/arrival coordinates bit-identical. The printed
  HOST_BENCH_CHECKSUM stays 2626. Unpreserved, the mover arithmetic is +800
  at constructor-time values plus seed-stream divergence from tick 1. Grok must
  challenge this preservation: it is a deliberate decision, not an accident.
- **Coincidental 4s never touched.** Supply crates, hazard pools, orbiters,
  Scramble zones, gate sides, chunk order, 4-chunk windows, dialogue/option/
  page/stage indices, `%4` probabilities, menu cycles (cat/bowl/pressure/
  noodle/weather), 4x4 matrices, NPC counts/line rotations, phase ranges,
  notice codes, history buffers, technique tiers, season counts, kind-9
  eggs, the 12 separation passes (already 12), volley[3]/fireballs[3]/
  pool[9], feint[2], 5 QTE prompts, 13 techniques, 7 attributes,
  8 ingredients, 5 techniques per loadout, 64 eggs, 10 areas, 18 soy sauces.

## 8. Verification

- New suites: `jni_contract` (132 checks), `twelve_player` (118 checks),
  `twelve_player_soak` (6592 checks). Gate 172 to 175 suites. Registered per
  the rules: CMakeLists.txt block, `tools/verify-gameplay.ps1` runner entry,
  `tests/run-<name>.cmd` (CRLF), gate-count comment in
  `tools/build-and-test.sh`.
- The soak is deterministic and exercises real state transitions: 6000-tick
  arena soak with a presence flap schedule (4095, no-11, 0x555, 4095,
  only-11, 4095), 3000-tick world soak, 1200-tick Session soak with a
  mid-soak save/restore, QTE leave (L-A1 removal) and suspension (A-A7)
  phases. Soak digests are pinned in the test output, not asserted as
  golden values.
- 1-4 player preservation: every formation keeps first-4 positions
  bit-identical, every formula keeps 1-4 values identical, and every
  existing regression test pinning 1-4 behavior passes unchanged in outcome.
  Test files that changed did so only where a bound moved (4 to 12), a save
  version bumped, or a fixture iterated a now-12-wide array; no 1-4 behavior
  expectation was weakened. The restaurant fuzz test preserves its 4-player
  random stream (slots 0..3, then presence as the 5th draw, then slots
  4..11) with a comment explaining why.
- IMPLEMENTED_UNVERIFIED: Java/JNI wiring (no JDK on the VM), `native.cpp`
  (not host-compiled), gfx-adjacent rendering (kind-9 fallback path, pad
  boxes, entrance queue). Grok's compile run + device build own these.

## 9. Residuals and follow-ups

- L-A7 no-render gap (G-041: real and ACCEPTABLE as documented): pause-time
  presence observation has no render path; queued in WORK_QUEUE.md as future
  JNI observe work.
- A-A7b residual policy: recorded in DECISIONS.md.
- D6 divisor consequence, D9 counter seats, D15 renderer fallback, D16
  bench preservation: all flagged for Grok's step-6 challenge.
- Phase E owns routing (presence bits 4..11 from Java, 12-player join
  gating incl. the B-M3 registry-full rule). Phase F owns lobby/HUD/counter
  scaling and distinct headwear/back-item props for slots 4..11. Phase G
  owns boss scaling/retuning (divisor, volley cap, HP). Phase H owns v2 save
  adoption policy and legacy-record removal. Phase I owns the renderer cache
  and profiler scenarios.
