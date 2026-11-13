# Phase J: Full Regression + 1-12 Acceptance Matrix

Status: DONE 2026-11-13. The 12-player expansion is code-complete after this
phase. What remains is device/hardware verification (Stage H) plus Boss
decisions, listed in section 8 and in WORK_QUEUE.md.

Gates: worktree 186/186, clean-rebuild 186/186, main 186/186,
HOST_BENCH_CHECKSUM=2626 unchanged, 0 Terminated. Logs:
`~/workspace/phase-j-worktree-gate.log`,
`~/workspace/phase-j-clean-gate.log`, `~/workspace/phase-j-main-gate.log`.

## 1. Scope and rules

Phase J is verification, not a feature phase. It covers expansion spec
section 20 (acceptance matrix), section 19 (save/restore integrity), and the
controller Stage G clean rebuild. No new gameplay, no balance changes, no
divisor changes (the D6 cap stands), no save-format changes, no canon changes,
no JNI size changes (132/139 frozen). C1 untouched. Template-5 stays Noor. No
first-clear XP ledger. The headwear/back-item art item stays queued.

Every matrix cell exercises the real Session/Arena/registry/roster/save code
paths. There are no mocks of the systems under test. The only simulated
inputs are the scripted drivers of section 3, which feed real Input arrays
into real step functions.

## 2. The acceptance matrix

File: `tests/acceptance_matrix_tests.cpp` (78,282 checks). Axes: player
counts 1..12, every count, not just 1/4/8/12.

- Section A, fight matrix (every count): Golden opening full fight, Golden
  phase 1, Kettle Warden (regional), Chashu Emperor (pig, charged eggs),
  Susano (5 stages). Default builds, default soy, no Domain.
- Section B, skill distributions (n=1/4/8/12): all weak (stand still),
  one strong carry + weak, half strong / half weak, plus a build-spread
  comparison (level 50 maxed vs level 1).
- Section C, QTE matrix at QteSequence level (every count, production defs):
  fourth_egg, phoenix_awakening, poltriumph, black_hole_mash, including
  disconnect-during-QTE, leave-mid-mash, and the rescue path.
- Section D, Session-level QTEs: fourth_egg through Session at every count
  (success + failure paths); black hole mash through Session at n=1/4/12
  (success, silence, mixed).
- Section E, join/leave/disconnect: join mid-exploration (1 to 12), boss
  join deferral (predicate + latch + safe transition), disconnect mid-fight
  (n=2/4/8/12), reconnect reclaim, retune at checkpoint (every count).
- Section F, save/restore matrix (every count): mid-fight continuation with
  exact-trajectory lockstep, mid-exploration, mid-counter, mid-QTE transient,
  no-duplication under churn + checkpoint rollback.
- Section G, campaign completion (every count): regional/opening/rematch/
  Susano victory routing with an extra unbound profile present.
- Section H, Convergence + Susano at 12: governed ritual (bowls 1-6 shared,
  bowl 7 host-only), once-per-day charge spent exactly once by 12 simultaneous
  presses, rest restores exactly one charge, ungoverned any-player ritual,
  Susano gate closed/open conditions.
- Section I, presentation (every count): camera accommodation, Session party
  camera + reduced motion, host-side haptic event bits, player labels.
- Section G2, Session end-to-end (n=1/4/12): entrance + Fourth Egg + full
  fight through Session::step with QTE answering, episode counting, and
  determinism double-run at solo.

File: `tests/save_integrity_tests.cpp` (27,548 checks). Migration re-run +
extension, journal recovery matrix, torn credit-log commits, a 5000-step
adversarial sequence (seed 0x9E3779B9), interruption at every step boundary
of a 12-op scripted campaign, and repeated actions. See section 5.

File: `tests/jni_contract_tests.cpp` extended (154 checks). Arithmetic
identities for the packet derivation plus tripwires for per-slot arrays
added since Phase D. See section 6.

## 3. Sim drivers

The fight driver is ported from `tests/boss_scaling_tests.cpp` (Phase G) and
extended with a weak mask (weak slots stand still: connected, no input) and a
revive-weak policy flag. Per tick, each live strong slot: strafes an orbit
around the boss, fires aimed eggs, dodges on Execute, revives the nearest
downed player (carry sims do not revive weak players: reviving them is a
driver policy, not game behavior, and the revive-everyone policy wipes the
carry at n=4), refills at supply pads, avoids hazards and projectiles, and
uses the charged-egg policy for Chashu (the heat mechanic is load-bearing:
a fire-only script loses). The driver is deterministic: the same count
produces bit-identical tick counts and digests across runs (pinned by
double-runs at n=1/6/12 for Golden + Kettle, and at solo for the end-to-end
run).

Caps: Golden/Kettle/Chashu 18000 ticks; Susano 60000 ticks (the script
grinds slowly: solo Susano takes 47511 ticks with 0 damage taken); carry and
mixed sims 36000 ticks. A cap timeout with survivors alive and the boss
damaged is a progressing timeout, not a stall; the suite distinguishes win,
wipe, and progressing timeout explicitly.

The QTE driver presses only during AwaitingInput, only on even ticks (fresh
edges), and only for unresolved targets in the answer mask. The Session
end-to-end driver answers QTEs when a cinematic def is set and otherwise runs
the fight driver on the Session arena.

## 4. Results

### 4.1 Fight matrix (default builds, scripted driver, soy default, no Domain)

| Count | Golden full (18000) | Golden phase 1 | Kettle Warden | Chashu Emperor | Susano (60000) |
|---|---|---|---|---|---|
| 1 | wipe 3765 ticks, 0 surv | WIN 2336 ticks, 1 surv | WIN 5982 ticks, 1 surv | WIN 2581 ticks, 1 surv | WIN 47511 ticks, 1 surv 5 stages |
| 2 | wipe 3524 ticks, 0 surv | WIN 1978 ticks, 2 surv | WIN 5731 ticks, 2 surv | WIN 2088 ticks, 2 surv | WIN 34619 ticks, 2 surv 5 stages |
| 3 | wipe 4061 ticks, 0 surv | WIN 1903 ticks, 2 surv | WIN 5791 ticks, 3 surv | WIN 1871 ticks, 3 surv | WIN 26871 ticks, 3 surv 5 stages |
| 4 | wipe 4069 ticks, 0 surv | WIN 2262 ticks, 4 surv | WIN 6026 ticks, 4 surv | WIN 1831 ticks, 4 surv | WIN 21931 ticks, 4 surv 5 stages |
| 5 | wipe 3812 ticks, 0 surv | WIN 1773 ticks, 5 surv | WIN 4963 ticks, 5 surv | WIN 1634 ticks, 5 surv | WIN 20018 ticks, 5 surv 5 stages |
| 6 | wipe 3651 ticks, 0 surv | WIN 2253 ticks, 6 surv | WIN 6510 ticks, 6 surv | WIN 1627 ticks, 6 surv | WIN 19506 ticks, 6 surv 5 stages |
| 7 | wipe 3335 ticks, 0 surv | WIN 1628 ticks, 6 surv | WIN 5998 ticks, 7 surv | WIN 1587 ticks, 7 surv | WIN 18909 ticks, 7 surv 5 stages |
| 8 | wipe 3637 ticks, 0 surv | WIN 1782 ticks, 6 surv | WIN 5970 ticks, 8 surv | WIN 1586 ticks, 8 surv | WIN 19352 ticks, 8 surv 5 stages |
| 9 | wipe 3658 ticks, 0 surv | WIN 1770 ticks, 9 surv | WIN 5744 ticks, 9 surv | WIN 1659 ticks, 9 surv | WIN 16670 ticks, 9 surv 5 stages |
| 10 | wipe 2642 ticks, 0 surv | WIN 1751 ticks, 9 surv | WIN 5761 ticks, 10 surv | WIN 1587 ticks, 10 surv | WIN 16015 ticks, 10 surv 5 stages |
| 11 | wipe 5484 ticks, 0 surv | WIN 1471 ticks, 11 surv | WIN 5499 ticks, 11 surv | WIN 1586 ticks, 11 surv | WIN 16383 ticks, 11 surv 5 stages |
| 12 | wipe 2255 ticks, 0 surv | WIN 1565 ticks, 11 surv | WIN 5719 ticks, 12 surv | WIN 1586 ticks, 12 surv | WIN 15540 ticks, 12 surv 5 stages |

Reading the table. The scripted default-build party wipes the full 3-phase
Golden fight at every count (pinned as the measured D6-era baseline; the
fight is won by skilled play, builds, and the Domain, not by the script).
Golden phase 1, Kettle, Chashu, and Susano are all won by the script at every
count, so the solo-completable claim holds for every boss the script can
reach: solo Susano wins in 47511 ticks with 0 damage taken, all 5 stages.
The 12-player Golden wipe at 2255 ticks and the 4-player wipe at 4069 ticks
reproduce the Phase G baselines exactly. End-of-fight boss HP rises with
count in the Golden-full column (250 at n=1 to 5110 at n=12): the wipe
arrives earlier in phase 1 at larger latches, consistent with the D6
analysis (2x divisor from n=4 up, growing HP pool, script DPS per player
flat).

### 4.2 Skill-distribution cells (Kettle Warden unless noted)

| Count | All weak | One carry + weak | Half strong / half weak | Golden p1 carry |
|---|---|---|---|---|
| 1 | wipe 2310 ticks, boss undamaged (400 HP) | n/a | n/a | n/a |
| 4 | wipe 7215 ticks, boss undamaged (1300 HP) | WIN 26785 ticks, 1 surv | WIN 18062 ticks, 4 surv | wipe 1946 ticks, boss at 1390 |
| 8 | wipe 7935 ticks, boss undamaged (2500 HP) | timeout 36000 ticks, 2 surv, boss at 830 | WIN 14262 ticks, 8 surv | wipe 2206 ticks, boss at 3160 |
| 12 | wipe 10305 ticks, boss undamaged (3700 HP) | timeout 36000 ticks, 1 surv, boss at 2030 | WIN 14416 ticks, 11 surv | wipe 2653 ticks, boss at 4800 |

Weak players are a liability, not just dead weight. All-weak parties wipe
with the boss undamaged at every tested count. A lone carry wins the
flat-damage Kettle at n=4 but only grinds it at n=8/12 (progressing
timeouts, boss at 830/2030 HP). A half-strong party wins the Kettle at every
tested count. A lone carry wipes Golden phase 1 at every tested count: the
latched pool (1950+ HP) at the 2x divisor outlasts one scripted dodger with
no healing. The spec's solo-completable claim is about the solo latch (won),
not about carrying dead weight at a latched count.

Build spread: the strong build (level 50, attributes maxed) has 180 max HP
and 150% egg damage vs 100 HP and 110% for the level-1 build; in a shared
3000-tick Kettle window the strong build ends at 135 HP and the plain build
at 16 HP. Boss damage percent is 100 for both (the spread is HP + egg
damage, not mitigation).

### 4.3 QTE, join/leave, save, campaign, Convergence, presentation

All cells PASS. Evidence is the passing suite (78,282 checks) with per-count
loops; the pins per cell:

- QTEs: all 27 cinematic defs structurally valid (1-5 prompts, windows
  39-120 ticks, Mash prompts carry thresholds). fourth_egg: all-answer
  success, unanswered failure, per-player independence at every count.
  phoenix_awakening: 2-prompt success, second-prompt failure. poltriumph:
  target-slot success, production stopOnMiss failure (rescue never runs),
  rescue path with stopOnMiss=false. black_hole_mash: all-mash success
  (12+ edges each), silent-player failure, disconnect-mid-mash suspension
  past the 90-tick window + reconnect resolve, leave-mid-mash removal from
  promptTargets. Session fourth_egg at every count (success + exactly 20
  damage on failure). Session black hole at n=1/4/12: mashers live, silence
  is lethal for every present player including one placed far from the well
  (the Boss-decided H-1 rule), mixed runs kill only the silent player.
- Join/leave: exploration party grows 1 to 12 with finite in-bounds
  walkers. bossFightActive() is false on a fresh session and in exploration,
  true during the opening fight, false after the fight ends. A growing mask
  mid-fight never re-latches and never changes existing fighters' health;
  the native layer admits the mask it is given (deferral is JoinGate's job
  on the Java side; see section 7). The next fight start admits the full
  party at full health with the full-count pool. Disconnect mid-fight
  (n=2/4/8/12): the survivor keeps damaging the boss, the latch stays
  frozen, dropped slots' health is UNCHANGED, and the lone survivor wins
  the 90000-tick loop (no impossible survivor fight). Reconnect reclaim
  preserves exact health, inventory, and position. Fresh Kettle encounters
  latch 400+300*(n-1) at every count.
- Save/restore: mid-fight continuation reproduces the exact trajectory
  (digest equality at restore and every 50 ticks for 200 lockstep ticks, at
  every count; the arena seed persists in RTARENA). Mid-exploration walker
  positions are exact after restore. Mid-counter: Restaurant + all 12
  diners round-trip, re-save byte-identical, meal text round-trip keeps the
  counter open. Mid-QTE: restore drops the transient cinematic and the
  entrance re-triggers fourth_egg. No duplication under roster churn +
  checkpoint rollback: replayed victories add no events, completions stay
  1, credit ids unique, roster valid.
- Campaign: at every count, regional victory sets the bit only, opening
  victory sets the Golden bit only, each rematch victory adds exactly one
  completion (1 then 2), Susano sets the bit only, and the extra unbound
  profile gains nothing.
- Convergence + Susano at 12: governed ritual bowls 1-6 from a non-host
  slot, bowl 7 refused from a non-host slot, bowl 7 from the host completes
  the ritual and unlocks the Domain; a completed ritual takes no more
  bowls; 12 simultaneous presses spend exactly one ritual-sourced charge;
  a wipe ends the fight; rest restores exactly one charge and never stacks.
  Ungoverned ritual: any player offers all 7 bowls. Susano gate closed
  without the Domain-on-Golden conditions, open with them, latching 7500
  at 12.
- Presentation: camera accommodation zooms within [0.5, 1], never touches
  the vantage canon (tilt .8/.55, offset -1.6), is deterministic, and pans
  within bounds at every count; Session party camera + reduced-motion pins
  hold; the Fire cone sets event bit 32 and damages the highest present
  slot only; the menacing cluck sets bit 65536 for every present slot and
  never bit 64; labels read "P{i+1} (name)" with non-empty names.

### 4.4 Session end-to-end (entrance + QTEs + full fight, scripted driver)

| Count | Outcome | Ticks | Survivors | QTE episodes resolved | End phase |
|---|---|---|---|---|---|
| 1 | wipe | 4000 | 0 | 4 | 2 |
| 4 | wipe | 4612 | 0 | 6 | 2 |
| 12 | wipe | 4232 | 0 | 5 | 2 |

The end-to-end runs wipe in phase 2 at every tested count, resolving 4-6
QTE episodes each (Fourth Egg, black hole, phoenix/poltriumph/close as they
arise). The solo run is deterministic across double-runs. The wipe outcome
is consistent with the raw-arena Golden-full column: the script does not win
the full fight at Session level either.

## 5. Save/restore integrity (spec section 19)

`tests/save_integrity_tests.cpp`, 27,548 checks, all PASS.

- Migration: v1 (4-slot) and v2 (12-slot) migrate with progression verbatim;
  confirmations beyond a v1 slotCount are ignored (no fabricated slots).
  Mixed versions fail closed in every combination (v1/v2 levels, loadouts,
  mastery). A 12-slot v2 migration over a pre-existing 2-profile roster with
  3 partial confirmations yields exactly 5 profiles; pre-existing profiles
  are untouched (H12); unconfirmed slots get no profile. Identical confirms
  build identical bundles (same roster text, journal text, event id).
  Confirm validation: all-skipped is NothingConfirmed; template -2 and
  out-of-range are Invalid; template + name overrides land. Corrupt texts
  (wrong magic, negative version, version 3, bad hash, truncation, level 99,
  bowl 99, NUL bytes, levels-only, loadouts-only) are all Invalid; empty is
  NothingToMigrate. Oversized journal/backup/applied-log texts are rejected.
- Journal recovery: NoJournal writes nothing; RolledBack removes the journal
  and keeps the roster + backup; RolledForward completes the applied log and
  verifies (with and without the event already applied); CorruptJournal and
  both Inconsistent shapes fail closed touching nothing; StorageFailed keeps
  the journal and recovery succeeds once storage returns; recovery is
  idempotent; a foreign in-flight journal refuses prepare and commit while
  the same event resumes idempotently; crash injection on the prepare batch
  leaves nothing in flight and on the commit batch leaves a prepared journal
  that rolls back, and the migration succeeds after both; the CAS baseline
  refuses moved rosters at prepare and commit; a second run is
  AlreadyApplied; commit without prepare is NotPrepared; corrupt bundles are
  refused before any write; the happy path uses exactly 2 batches.
- Torn credit-log commits: roster + log + campaign together dedup replays
  (no new events, completions stay 1). A torn write (roster + campaign
  survive, log lost) RE-GRANTS on replay (completions 2, fresh events).
  This is the DOCUMENTED PRE-EXISTING RESIDUAL from Phase H (H4): the log
  and roster are separate records with no atomic commit. It is pinned as
  current behavior, not fixed; fixing it needs a save-format decision. A log
  without a roster grants nothing and creates no phantom profiles; fresh
  profiles under the same campaign earn exactly once. Failed restores are
  transactional across roster, campaign, log, and levels.
- Adversarial sequence v2: 5000 steps, seed 0x9E3779B9, 16 ops (begin
  resets, legacy restores with good/v1/corrupt/empty texts, roster restores,
  bind/unbind, host changes, campaign assigns, victories, migration
  prepare/commit/recover, regional create/destroy with participation
  observation, snapshot save/restore, direct credit grants, flush/derive,
  epoch resets). Invariants hold every step: roster valid, governed implies
  suppressed, save texts honor the latch, the latch clears only via a
  begin-restore op, the host is bound or invalid, counters monotonic within
  an epoch, and every 500 steps credit uniqueness + record canonicality +
  stored-record validity.
- Interruption: a 12-op scripted campaign (create, confirm, restore, assign,
  bind, host, four victories, flush) run with a full snapshot save + restore
  at every step boundary produces a final state byte-identical to the
  uninterrupted control. The snapshot helper flushes slots to profiles
  before serializing, mirroring the production saveProfiles JNI path;
  without the flush, victory-earned slot progression is lost across a
  governed boundary (the legacy texts are suppressed), which the first
  version of this test demonstrated.
- Repeated actions: double-save byte-identical; double-restore idempotent;
  double-bind refused with state unchanged; double-unbind a no-op; double
  confirm leaves the watermark; double-apply of the same credit event is
  AlreadyApplied with stats frozen; zero event id rejected; double
  begin-restore and double flush idempotent.

## 6. JNI contract re-verification (Stage G)

The contract header is unchanged: kMaxPlayers=12, kPresenceMask=4095, input
stride 11, snapshot stride 10, 19 globals, input packet 132, snapshot packet
139, globals base 120, step clamp 0-6. The contract test now also pins the
derivation (132 = 12*11, 139 = 12*10+19, base 120 = 12*10, mask from the
player count, globals ending exactly at the packet end) and tripwires for
per-slot arrays added since Phase D: Arena revive/cure/guard completion
counters, Session last-opening/last-regional observation arrays, SlotBindings
(kMaxSlotBindings=12, tracking kMaxPlayers), ActiveProfiles (cap 12), and
the 12 character templates.

Manual re-verification against the CURRENT sources (main 47c00d7e tree):

- `app/src/main/cpp/native.cpp:819`: the frame guard
  `if(!ramen::validFramePacket(env->GetArrayLength(controls),env->GetArrayLength(output))) return;`
  returns silently on mismatch, using the contract header predicate.
- `native.cpp:823`: `std::array<float,ramen::kFrameInputSize> raw{}` with
  `GetFloatArrayRegion(controls,0,ramen::kFrameInputSize,...)` reads exactly
  132 floats.
- `native.cpp:826`: the 11-float decode order is
  x,z,aimX,aimZ,fire,connected,dodge,charge,cancel,interact,collect (from
  collectMask),guard, matching the stride comment in jni_contract.h.
- `native.cpp:838/843/851`: presence is masked with `ramen::kPresenceMask`
  at prepareArenaFrame, session.step, and the zero-step cinematic observe.
- `native.cpp:842`: `for(int tick=0;tick<std::clamp(int(steps),0,6);++tick)`
  enforces the 0-6 step clamp.
- `native.cpp:1052/1074`: the snapshot array is
  `std::array<float,ramen::kFrameSnapshotSize>` and
  `SetFloatArrayRegion(output,0,ramen::kFrameSnapshotSize,...)` writes
  exactly 139 floats. `native.cpp:1066` documents the frozen diner globals
  (4) and PIG-03 trial state at [135..138].
- `GameActivity.java:92`:
  `private final float[] pending=new float[132], controls=new float[132], snapshot=new float[139];`
  with the line-89 comment citing kFrameInputSize=132 and
  kFrameSnapshotSize=139.
- `GameActivity.java:1050`: `System.arraycopy(pending,0,controls,0,132)`
  with per-player stride-11 one-shot clearing at slots 4/6/8
  (fire/dodge/cancel). `GameActivity.java:1083`: `snapshot[p*10+4]` reads
  events at stride 10, index 4.

Java/JNI re-verification by compilation (javac + NDK syntax check) is owed
to Grok's PC run via the parent's challenge; the VM has no JDK or Android
SDK, so no compile claim is made here.

## 7. Defects

ZERO production defects found. Every failure during Phase J development was
a test-harness or test-expectation error, fixed in the tests:

- Timeout-vs-wipe invariants: the first suite assumed a lost sim leaves no
  survivors; Susano timeouts leave survivors alive with the boss damaged.
  Invariants now distinguish win, wipe, and progressing timeout.
- Skill-distribution caps: the 18000-tick cap cut off the mixed party 20 HP
  short of a Kettle win and the solo Susano grind; caps raised to 36000 /
  60000 and the outcomes pinned from measurement.
- Revive policy: the revive-everyone driver policy wiped the carry at n=4
  (the carry spent the fight reviving weak players). Carry sims now use a
  no-revive-weak policy, which is a driver choice, not game behavior; the
  revive-burden wipe is recorded in section 4.2 as measured evidence.
- Session black-hole observability: at Session level the outcome is applied
  (and the sequence reset) in the same step the QTE finishes, so `finished`
  is never observable from outside. The test drives to def consumption and
  pins the outcome (alive vs lethal), which is the observable contract.
- Presence application: Session::step alone never applies presence;
  prepareArenaFrame (called by the JNI frame loop) does. The join-deferral
  test now drives the production frame path and pins the bossFightActive()
  predicate, the frozen latch, and the safe-transition entry. The deferral
  control is JoinGate on the Java side; the native layer trusts the mask.
- Regional latch fields: the Arena latch fields are a Golden-arena concept;
  regional encounters latch scaling at construction as bossMaxHealth. The
  test pins bossMaxHealth and waits out the ~160-tick entrance cinematic.
- Kettle-defeated setup: grantSeals marks Kettle defeated, so the
  post-ritual charge test uses Chashu (a pig, not a seal) instead.
- Entrance skipping: MarketOpening::afterOrder() skips the entrance and
  never creates the fight arena; the end-to-end driver starts from the real
  entrance state.
- Fixture validity: the save-integrity fixture initially violated the
  level/XP consistency rule (level 1 with 70 XP) and the attribute budget
  (sum <= level-1). Both are validator behaviors, pinned by the fixture fix.
- Governed inertness: legacy restores return true without parsing when
  governed; the transactional levels check runs ungoverned.
- Snapshot flush: see section 5, interruption paragraph.

The one pinned residual is the H4 torn-commit re-grant (section 5). No fix
was attempted; it needs a Boss save-format decision.

## 8. Device gate checklist (Stage H hardware items)

Every host result in this document is NOT a device result. Host numbers
prove the native logic; they say nothing about the Pixel, the hub, real
controllers, real-GPU rendering, thermals, or frame pacing. The following
stay open until hardware verification, all in Boss's hand or Grok's PC run:

- USB hub + 12 controllers: 12 real devices through a hub, registry fill,
  13th-device rejection + "registry full" display, reclaim on disconnect,
  JoinGate boss-deferral drain on the true-to-false edge, calibration wizard
  end to end on hardware.
- Real-GPU cache behavior: the Phase I 12-actor cache on the Pixel GPU
  (steady-state zero re-uploads, single-slot invalidation), NDK -fsyntax-only
  of a TU including gfx.h on the PC (owed since Phase I).
- Thermal trigger/recovery: sustained 12-player play, thermal throttle
  behavior, RenderBudget fallback on device, 30 FPS floor on the Pixel
  (frame times + screenshots per AAA phase gate).
- Pixel save-duration/thermal capture: full save bundle write time on
  device, migration driver end to end on device (ONE SharedPreferences
  commit() per batch, recover-first), torn-write behavior on real storage.
- Java compile + checks on the PC: GameActivity + ControllerActivity +
  all Android-free classes compile against android-37.0; JoinGateChecks,
  controller-mapper, phase-f-checks, haptic-router, and controller-registry
  runners green; full native.cpp compile (not just syntax checks).
- Device playtest of the matrix outcomes: Golden full fight feel at 1/4/12,
  Susano 5-stage run, Convergence ritual with 12 players, QTE mash tuning
  (12 presses / 90 ticks held pending device feel), haptic routing feel per
  event, camera accommodation on the real display, counter seats at 12.
- RT_2 signing: the 8f69835b debug key still has to move PC-to-PC by Boss's
  hand before any home-PC RT_2 build can be signed.

## 9. Registration and files

New suites: `tests/acceptance_matrix_tests.cpp`,
`tests/save_integrity_tests.cpp`. Extended: `tests/jni_contract_tests.cpp`.
Registration: CMake blocks + ctest names `acceptance_matrix`,
`save_integrity`; `tools/verify-gameplay.ps1` entries `acceptance-matrix`,
`save-integrity`; runners `tests/run-acceptance-matrix.cmd`,
`tests/run-save-integrity.cmd`; `tools/build-and-test.sh` gate-count comment
184 to 186. This doc: `docs/phase-j-acceptance.md`. DECISIONS.md, STATUS.md,
WORK_QUEUE.md updated; mirrors rebuilt byte-exact (263,139 / 3,365 bytes,
cmp-identical, through G-050).

Phase J shipped without a Grok challenge under the Grok-silence rule (Boss
2026-11-13 07:18 EST). The step-6 challenge (expected M-035) is the parent's
job after the push; no Grok verdict is invented here.
