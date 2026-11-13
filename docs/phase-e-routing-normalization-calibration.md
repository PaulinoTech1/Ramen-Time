# Phase E: Gameplay Routing + Controller Stages C/D

Expansion Phase E (2026-11-13). Java drives 12 players; input routing runs
from the Stage B registry to sim slots; controller Stages C (normalization)
and D (calibration) land; the Phase C duplication window closes on the load
side (slots derive from profiles, legacy records inert); B-M3 join
enforcement lands. No lobby/menu UI (Phase F), no boss retuning (Phase G:
the D6 divisor is unchanged), no camera/HUD scaling (Phase F), no haptics
beyond disconnect rumble-stop (Stage F), no save-format changes, no JNI
contract size changes (132/139, Phase D contract test still passes).

## A. Native: profile routing (duplication-window closure)

New header `gameplay/profile_routing.h` (leaf; includes only
character_profiles.h + save_separation.h):

- `SlotBindings`: 12 slots, each holding a ProfileId or kInvalidProfileId
  (0 = unbound).
- `bindSlot`: M-4 gated (the id must be committed in the store), slot
  0..11, an id bound to at most one slot (no duplicate activation).
- `validSlotBindings` / `dropInvalidBindings`: re-validation after a
  restore rewinds the store; invalid bindings drop, fail closed.
- `profileGoverned`: ANY binding governs the session.
- `deriveSlotProgression`: TOTAL governance. Bound slots copy
  level/loadout/mastery from their profile; unbound slots reset to fresh
  defaults (level 1, starting loadout, zero mastery). Refuses when
  ungoverned (never resets slots from nothing) and when any binding is
  invalid (nothing changes). Validates before copying.
- `flushSlotProgression`: save-side write-back. Copies each bound slot's
  level/loadout/mastery into its profile, validating each candidate
  (invalid slots skipped, never fabricated; missing profiles skipped).
  Without flush, progression earned during play would be lost on the next
  profile-derived load.

Session (`gameplay/session.h`):

- `slotBindings` member + `bindSlotProfile` (binds AND derives immediately
  + applyBuilds), `unbindSlotProfile` (never re-derives),
  `deriveSlotsFromProfiles` (drops invalid bindings, derives when
  governed), `flushSlotsToProfiles`, `profileGoverned()`.
- Legacy inertness when governed: `beginLevelRestore` /
  `beginLoadoutRestore` / `beginMasteryRestore` are no-ops (derived state
  preserved) and `restoreLevels` / `restoreLoadouts` / `restoreMastery`
  accept-and-ignore WITHOUT parsing (return true; corrupt text is inert
  too). The Susano grant inside restoreLoadouts is skipped when inert:
  granted items already reached the profiles through flush at save time.
- `beginProfileRestore` clears bindings (store reset + bindings reset);
  `restoreProfiles` drops invalid bindings after a successful restore but
  does NOT derive. Rule: "restore clears bindings; re-bind after restore"
  (mirrors the ActiveProfiles re-validation rule). Both bind orders
  (bindings-before-restore, bindings-after-restore) converge; tests cover
  both.
- Ungoverned behavior is byte-identical: legacy round-trips pin it.

JNI (`app/src/main/cpp/native.cpp`):

- `saveProfiles` flushes bound slots into their profiles BEFORE
  serializing (no-op when ungoverned).
- New `bossFightActive()` query (see the join gate below). The Java
  declaration is `private native boolean bossFightActive()`.

`Session::bossFightActive()` predicate: `!world.exploring &&
(regional.has_value() || (arena.combat && opening.fightReady() &&
progress.result==Active && !fightOver(arena)))`. The opening walk (stage
before Fight) and the counter read false, so joins stay open there;
`fightOver` alone is true pre-fight (it returns false when !combat), so
`fightReady()` is the discriminator. Pure state predicate; pinned across
8 states in the routing suite.

The duplication window is now closed on the LOAD side: governed sessions
never read legacy records. The legacy records are still WRITTEN from the
slot arrays (a current mirror; the ungoverned fallback stays sound).
Removal of the legacy records themselves is Phase H. Per-character
first-clear XP ledger: NOT implemented (still Boss-gated).

## B. Java: 12-player routing

- `Assignments.LIMIT` 4 to 12; existing semantics (reserved-until-released,
  unique-identity reconnect, reclaim) extend mechanically. `release()` is
  untouched (no bounds check added, per the fix-batch convention).
- `publish()` fills all 12 slots: presence from `identities[p] != null`
  (reserved slots stay present), connected from `devices[p] >= 0`
  (pending field 5). The disconnect branch (one-shot clearing, +8 flag,
  triggerArmed=false) now covers all 12. Held arrays grow to 12:
  interacting, chargeButton, chargeHeld, triggerArmed, guardHeld,
  menuUpHeld, menuDownHeld, touchMenuNav. Frame-loop one-shot clearing and
  touch-menu application grow to 12. `cancelControls()` grows to 12.
- Bundle/Intent length checks grow to `Assignments.LIMIT` (GameActivity
  onCreate + ControllerActivity onCreate + onActivityResult), or 12-slot
  assignments are lost on rotation/activity-result. Feedback
  enabled/intensity arrays grow to 12 with `v1.enabled4..11` /
  `v1.intensity4..11` keys (pre-existing v1.* settings pattern).
- `AndroidFeedback` arrays/guards/stopAll grow to LIMIT (disconnect
  rumble-stop covers all 12; haptic EVENT loops stay p<4, Stage F owns
  event scaling).
- The touch path (p==0) is unchanged.

### Join gate (B-M3 + boss deferral)

New Android-free `JoinGate`: `evaluate(deviceId, registry, fightActive)`
returns ALLOWED / REJECTED_FULL / DEFERRED_FIGHT. Precedence: REJECTED_FULL
beats DEFERRED_FIGHT. A device absent from both registry lists is ALLOWED
(enumeration race; refresh() precedes input). The gate applies to NEW joins
only, NEVER to reclaims. The pending queue is keyed by device id with
latest-identity-wins dedupe; `drain()` returns a copy and clears.

- `Controllers.key()`: the Confirm join path consults the gate. Rejected
  devices get "Registry full"; deferred joins queue with a notice and join
  when the fight ends. The reclaim path is untouched by the gate.
- `Controllers.fightActive` (volatile): written once per frame by
  GameActivity from the `bossFightActive()` JNI query; read on the main
  thread. The lobby never sets it, so joins are never deferred there. The
  cached value is at most one frame stale; the sim tolerates presence
  changes mechanically (Phase D soak), so staleness is a design-rule edge,
  not a safety hole.
- GameActivity detects the true-to-false edge in onDrawFrame and drains via
  runOnUiThread: `Controllers.drainDeferredJoins()` re-checks each queued
  device (B-M3 + current fight state), requires it still be connected,
  re-queues if a fight restarted, drops registry-full devices.
- Join/leave/disconnect semantics per spec section 12: join mid-exploration
  when safe (exploration is never a fight); boss join deferred to the safe
  transition (fight end); disconnect releases controls (publish() clears
  one-shots), cancels charge (triggerArmed=false), stops rumble
  (refresh()/stop), preserves profile + rewards (flush at save; XP awards
  stay presence-gated, pinned in the routing suite); no HP-to-zero on
  disconnect (defeat = all PRESENT players at 0 HP; absent players do not
  count); no join/leave duplication (awardXp is presence-gated and the win
  handler fires once per result flip). "No impossible survivor fight" /
  retune-at-checkpoint is Phase G (documented boundary).

## C. Stage C normalization

New Android-free `ControllerMapper` + `NormalizedGamepad` +
`MappingProfile` + `ProfileStore` (Java). No Paddleboat.

- `ControllerMapper.map(raw, ranges, profile, globalDeadZone)` produces the
  8 logical axes (stick X/Y, aim X/Y, hat X/Y, trigger L/R). Fallbacks are
  presence-based and deterministic per event: aim prefers Z/RZ, else RX/RY;
  triggers prefer LTRIGGER/RTRIGGER, else BRAKE/GAS. The choice is fixed by
  which axes the device DECLARES (the ranges map).
- Bit-identical rule: with a default profile (neutral 0, no inversion,
  profile dead zone equal to the global), stick/trigger math is exactly the
  pre-Stage-C motion() math (pinned numerically in the checks). The one
  deliberate change: hats quantize to -1/0/+1 at 0.5 (hats are digital).
- Dead zone: `max(global, profile, flat/extent)`; neutral offsets in raw
  units; per-axis inversion flags (API-set, never auto-detected); trigger
  rest floor from calibration (0 = today's behavior).
- `NormalizedGamepad.toAxisMap()` writes each logical value under its
  CANONICAL key (Z/RZ/LTRIGGER/RTRIGGER) and under the SOURCE key, so
  publish() and triggerValue() read unchanged. Axis ids mirror the Android
  MotionEvent constants (X=0, Y=1, Z=11, RX=12, RY=13, RZ=14, HAT_X=15,
  HAT_Y=16, LTRIGGER=17, RTRIGGER=18, GAS=22, BRAKE=23); the checks pin
  them; production reads with the real constants.
- `Controllers.motion()` now builds raw + range maps and delegates to the
  mapper; the stored axes map carries the normalized logical set (the old
  map carried every reported axis; nothing read the dropped axes).
- Per-device versioned profiles replace the one global unversioned remap
  map. `MappingProfile`: 10 actions, complete bindings, overlap prevention
  at bind (reject, keep old), calibration (deadZone, neutral[4],
  invert[4], triggerDeadZone), strict `MP1;...` serialization (malformed
  records drop wholesale; per-field semantic faults repair to defaults +
  `repaired` flag; canonical round-trip). Keycodes are opaque ints;
  defaults live in Controllers via KeyEvent constants.
- `ProfileStore` (Java): resolution device -> global -> defaults; device
  profiles complete and isolated, seeded from the current resolution at
  creation. Persistence (the grep gate): the ONLY profile keys written are
  `v2.profile.<identity>` strings. Legacy unversioned action-name keys are
  NEVER written and stay readable forever as the global fallback (with
  overlap repair: the old map had no prevention). Malformed v2 records
  drop; the device falls back to global.
- Binding flow: the PRESSING device's profile gets the binding (overlap
  rejected with a notice naming the conflicting action), persisted as one
  v2 key. HUD labels use the GLOBAL resolution (device -1) until Phase F
  scales prompts per player; input matching is per-device.
- Axis-only Explore: the left trigger rising past .5 sets the same
  `exploreRequested` flag the Explore key sets (per-player edge state);
  the frame loop consumes it once, so key + axis in one frame explore
  once. Gated on focused + map-closed, mirroring the key path.
- Hat-X map cycling: edge-triggered on the normalized (quantized) HAT_X
  value in dispatchGenericMotionEvent; holding the hat does not repeat.
  The D-pad key path is unchanged. (Design deviation, documented: the
  working sketch routed hat-X through a second MenuNavigation instance,
  but MenuNavigation's held-state needs key-UP events the map branch never
  sees, which would have broken repeat cycling. Edge detection is the
  correct dedup here and needs no throttle.)
- `DeviceRecord.mappingProfile` stays "default" (vestigial Stage B field);
  the real per-device profile lives in ProfileStore, keyed by identity.

## D. Stage D calibration

New Android-free `CalibrationWizard`: a state machine (LEFT_STICK,
RIGHT_STICK, TRIGGERS, BUTTONS, DPAD, NEUTRAL, DONE) fed raw axis samples
and key codes, driven with `next()`.

- Stick steps capture rest neutrals (sample means) and raise the dead zone
  from rest deviation (clamped [.05,.5], max-merged across sticks).
  Ambiguity: a sample with the OTHER stick moving past .5 is rejected
  ("move one stick at a time") and never accumulated.
- Trigger step calibrates the rest floor only (max rest value + .05,
  clamped [0,.5]); the range comes from MotionRange. Assumes standard
  [0,1] trigger ranges; exotic ranges fail soft to a small/zero dead zone.
  No full-press gate at API level (the UI layer shows a live meter).
- Buttons step binds actions in order with overlap rejection (stays on the
  action) and skip support (keeps the working binding).
- D-pad step is a presence check (`dpadSeen()`), stores nothing. Neutral
  step warns when sticks are not centered, never fails.
- The working profile is a copy: `cancel()` discards it, the prior profile
  is untouched. `result()` is null until DONE (and forever after cancel).
- NO CalibrationActivity in Phase E: the wizard is API-level only, gated
  by the mapper runner. The hosting UI is a follow-up (runs outside
  GameActivity per the Stage A audit).
- Profiles live in prefs (no save version bump: no save record carries
  input/controller/mapping state). Invalid/corrupt calibration data fails
  closed to defaults (parse-drop + repair, pinned in the checks).

## E. What stays 4 (Phase F / Stage F scope, documented gaps)

- HUD text loops (player status, fight rows, downed check), haptic event
  loops (BossDefeated, per-player events), damage-flash/sound loops, and
  the GameHudView names loop stay p<4. Players 5-12 play with full routing
  but no per-player HUD/haptic/sound presentation until Phase F. Edge:
  the boss-cluck and damage sounds are read from slots 0-3 only, so they
  are missed when slots 0-3 are ALL absent while 4-11 fight (vanishingly
  rare: slots fill in order from 0).
- The lobby diagnostic rows (P1-P4 cards + per-player rumble/reclaim/
  release buttons) stay 4; the heading join-status text grows to 12
  (truthful join feedback). The 12-row lobby is Stage E.
- QTE/cinematic/prompt labels show GLOBAL bindings (Phase F owns
  per-player prompts).
- The D6 damage divisor is unchanged (Phase G). The gfx.h renderer
  fallback for actors 4-11 is unchanged (Phase I). Counter rendering
  stays 4 seats (Phase F).
- C1 (controller cat-menu route) stays open and undecided: no binding or
  pause-entry change for it in this phase.

## F. Tests

- New native suite `profile_routing` (157 checks): bind rules (M-4,
  uniqueness, bounds), derive (bound/unbound/defaults, both restore
  orders, invalid-drop, restore-clears-bindings), legacy inertness
  (corrupt + valid texts ignored when governed, applied when ungoverned),
  flush round-trip + skip rules + ungoverned no-op + removed-profile skip,
  byte-identical ungoverned loads, the bossFightActive predicate across 8
  states, presence-gated XP awards under flapping presence.
- `ControllerAssignmentsTest` extended to 12 slots in place.
- New `JoinGateChecks` (B-M3 + deferral + precedence + queue semantics),
  in the controller-registry runner.
- New runner `tests/run-controller-mapper.cmd`:
  `MappingProfileChecks` (bindings/overlap/serialization/repair),
  `ProfileStoreChecks` (migration/fallback/isolation/v2-only writes),
  `ControllerMapperChecks` (axis mirrors, bit-identical pins, fallbacks,
  hats, triggers, aliases), `CalibrationWizardChecks` (full flow,
  ambiguity, overlap, cancel, warnings).
- `tools/verify-gameplay.ps1` gains the `controller-mapper` runner after
  `controller-registry`; `tests/run-controllers-compile.cmd` gains the 5
  new production classes (CalibrationWizard excluded: no production
  referrer; gated by the mapper runner).
- Gate: 176 ctest suites (175 + profile_routing),
  HOST_BENCH_CHECKSUM=2626 unchanged. Java is IMPLEMENTED_UNVERIFIED on
  the VM (no JDK); Grok's compile + checks run is owed for all Java
  changes and the native.cpp JNI additions (flush + bossFightActive).

## G. Decisions log (worker decisions, not Boss decisions)

- E1: total governance (any binding governs ALL slots; unbound slots get
  fresh defaults, never legacy values). E2: derive at bind time; restore
  clears bindings; re-bind after restore. E3: governed restores are
  fully inert (no parse) and return true. E4: flush in saveProfiles
  (validated, skip-on-invalid). E5: bossFightActive predicate shape
  (fightReady discriminator; exploring wins over a live regional
  holder). E6: JoinGate precedence FULL > FIGHT; unknown devices allowed;
  reclaims exempt. E7: fightActive cached per frame (one-frame staleness
  accepted). E8: mapper axis-only (keys stay in the existing path); axis
  id mirrors pinned in checks. E9: hat quantization at .5 (deliberate
  change from the stick-path rescale). E10: HUD labels use global
  bindings. E11: hat-X edge detection, not MenuNavigation (see section
  C). E12: wizard rest-only trigger step, no full-press gate. E13:
  wizard API-level only, no Activity. E14: presentation loops stay 4.
  E15: heading join-status grows to 12, diagnostic rows stay 4.
