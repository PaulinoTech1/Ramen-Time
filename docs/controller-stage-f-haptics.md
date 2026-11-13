# Controller Stage F: Haptic Event Scaling (4 to 12 players)

Expansion controller engine, Stage F. The per-player haptic event
loops were deliberately left at p<4 in Phase E (only disconnect
rumble-stop covered 12). This stage grows them to 12 with identical
semantics, and pins the result with executable checks on the PC.

## 0. Haptic event map (verified by direct read, before editing)

Producers (native sim, all 12 players since Phase D):

- `gameplay/arena.h:37` documents the 17 event bits on
  `Player.events`: pickup=1, throw=2, impact=4, dodge=8, charge
  ready=16, damage=32, cluck=64, revived=128, reviver=256,
  scream=512, teleport hit=1024, phase change=2048, poison
  peck=4096, thrown=8192, cured=16384, ground impact=32768, boss
  cluck sound=65536 (sound only).
- `gameplay/session.h:2975` sets bit 65536 on every connected
  player when the menacing-cluck countdown fires. Bit 64 is never
  set there: bit 64 is the Cluck-attack damage haptic only.
- `app/src/main/cpp/native.cpp:1060` fills `snapshot[i*10+4]` from
  `players[i].events` for all 12 players. `native.cpp:838` calls
  `arena.clearEvents()` once per frame() call, before the step
  loop, so event bits are per-frame transient: a paused frame
  (steps=0) still clears, and snapshots zero events. No stale
  haptic can fire on resume from the sim side.
- The hit loop (`arena.h:249`) and the ground-impact branch
  (`arena.h:247`) both require `p.connected`, so a disconnected
  slot receives no event bits at all. The cluck block requires
  `p.connected` too.

Consumers (Java):

- `GameActivity.java:1083` (BEFORE): the main haptic event loop,
  `p<4`. Reads `snapshot[p*10+4]`, masks out bit 65536, picks one
  event by a fixed priority chain, and posts
  `controllers.feedback.play(player, event)` to the UI thread
  gated on `focused && !paused`.
- `GameActivity.java:1069` (BEFORE): the BossDefeated loop,
  `p<4`, gated on `(participants&(1<<p))` where `participants` is
  the 12-bit presence mask (`mask=presence`).
- `GameActivity.java:1084-1088`: the damage-flash and sound loops
  already read all 12 slots (Phase F). The haptic loop is the only
  per-player event consumer still at 4.
- `AndroidFeedback.play/stop/stopAll`: already LIMIT-sized
  (enabled/intensity/result/slamUntil arrays, LIMIT guards,
  stopAll loops LIMIT). `play` honors per-player intensity
  (`global*intensity[p]`, reduced-motion factor .4f) and the
  GroundSlam 260 ms suppression window per player.
- `Controllers.refresh()` disconnect branch and
  `onInputDeviceChanged`: `feedback.stop(p)` for every affected
  slot, already LIMIT-bounded. `close()` and focus loss call
  `stopAll()`.
- `Controllers.recordFor` vibrator-capability cache: keyed by
  device identity string, pruned to the live enumeration in
  `refresh()`, invalidated per identity on `onInputDeviceChanged`.
  No 4-assumption anywhere in the cache, prune, or invalidation
  paths (verified by read; see F5).
- `v1.enabled<p>` / `v1.intensity<p>` prefs: already LIMIT loops
  in `loadSettings` / `saveSettings`.
- `ControllerActivity` test-vibration UI: already LIMIT loops.

Unmapped `Feedback.Event` values (no producer, before or after):
ElectricExplosion, FireDamage, PlayerGrabbed, TeleportArrival,
PoisonWarning, DomainExpansion. Stage F invents no new mappings.

## 1. Decisions

- F1: Grow both GameActivity haptic loops to `Assignments.LIMIT`
  (not the literal 12 used by the neighboring sound/flash loops):
  LIMIT is the named capacity, and the loops are capacity loops.
- F2: Extract the pure resolution logic into the Android-free
  `HapticRouter` (same pattern as JoinGate/ControllerMapper/
  PromptLabels): `resolve(int)` owns the mask + priority chain,
  `isParticipant(int,int)` owns the BossDefeated bit test, and
  `scale(float,float,boolean)` owns the intensity formula.
  GameActivity and AndroidFeedback become thin callers. The
  checks pin the helpers exhaustively on the PC; the thin call
  sites are compile-verified by Grok (IMPLEMENTED_UNVERIFIED on
  the VM, no JDK).
- F3: The priority chain is preserved EXACTLY, bit for bit, for
  players 0..3: GroundSlam(32768) > PlayerThrown(8192) >
  PoisonPeck(4096) > PhoenixScream(512) > Cluck(64) >
  PlayerDamage(32) > EggImpact(4) > EggThrow(2) > Revived(128|256)
  > Dodge(8) > ChargeReady(16) > EggPickup (default, covering
  bits 1, 1024, 2048, 16384, and any unknown bit). No
  reordering, no new mappings.
- F4: Bit 65536 stays sound-only at 12. `resolve` masks it before
  the chain, so a cluck-only frame resolves to no event, and a
  cluck combined with any other bit resolves exactly as that bit
  alone. Bit 64 keeps its existing behavior (Cluck-attack damage
  haptic, beating PlayerDamage). Both are pinned by check.
- F5: No change to the vibrator-capability cache, the disconnect
  stop paths, the prefs, or the test UI: all verified 12-correct
  by read (identity-keyed cache, LIMIT-bounded loops). Changing
  working code to prove a point is out of scope.
- F6: No change to the sim, the JNI contract (132/139 frozen),
  the divisor (D6 decided: cap at 2x), any save format, or any
  gameplay timing/damage. Haptics only.
- F7: The C++ suite pins the SUPPLY side (event bits set for
  slots 4..11 under real arena/session steps) and the
  disconnected-slot silence rule. The Java checks pin the
  CONSUMER side (resolution, routing, intensity scale). Neither
  side claims the other's verification.

## 2. The resolver contract (HapticRouter)

- `resolve(rawEvents)`: `events = rawEvents & ~65536`; null when
  the masked value is 0; otherwise the highest-priority event per
  F3, defaulting to EggPickup. Unknown high bits fall through to
  EggPickup, exactly as the old inline chain did.
- `isParticipant(mask, player)`: false for out-of-range players,
  else `(mask & (1<<player)) != 0`. Bit 11 is a player; bit 12+
  is not.
- `scale(global, intensity, reduced)`: exactly
  `max(0, min(1, global*intensity*(reduced ? .4f : 1)))`, the
  formula AndroidFeedback already used inline. Each player's own
  intensity value drives their own scale, independently.

## 3. Disconnect / reconnect / reclaim consistency

- Disconnect: `refresh()` stops the slot's rumble in both
  disconnect branches (stale-device check and enumeration-diff
  check), and `onInputDeviceRemoved` funnels through `refresh()`.
  `onInputDeviceChanged` stops the slot before re-enumerating.
  All paths already loop or address LIMIT slots.
- Reclaim: a reclaimed slot's device is newly attached; no
  waveform was ever started on it (the previous device's
  waveform was cancelled at disconnect). `AndroidFeedback.stop`
  clears that slot's `slamUntil`, so a reclaim never inherits a
  stale suppression window.
- Pause/focus: the GameActivity loop gates on `focused &&
  !paused` inside the posted runnable, AND the sim snapshots
  zero events on paused frames (clearEvents runs regardless of
  steps). Either guard alone prevents paused haptics; both are
  preserved.
- Stuck rumble: `stopAll()` runs on `close()`, focus loss, and
  every settings change in ControllerActivity. No new stuck
  path is introduced: the grown loops only ADD `play` calls for
  slots 4..11, and every `play` path is already covered by the
  same stop paths.

## 4. Defect-rule coverage

- Supply side (C++ suite `haptic_events`): damage bit 32 for
  slots 4 and 11 under a real Fire hit; Cluck-attack bits 32|64
  for a high slot; ground-impact bit 32768 for all 12 connected
  players with no health loss and no repeat next frame;
  phase-change bit 2048 for all present players; pickup/throw/
  dodge bits for slot 7; revive bits 128/256 for slots 11/10;
  menacing-cluck bit 65536 for all 12 connected players with bit
  64 never set; disconnected slot silence (no damage bit, no
  ground-impact bit for a disconnected slot 11); clearEvents
  resets bits between frames.
- Consumer side (Java checks `HapticRouterChecks`): the full
  single-bit table (17 bits + 0); every adjacent-priority pair;
  all-bits-set; the cluck-exclusion sweep (65536 combined with
  every single bit and with all bits); unknown-bit fall-through;
  `isParticipant` over masks 0/1/2048/4095/4096 and out-of-range
  players; the intensity scale table incl. clamping and the
  reduced-motion factor; a 12-slot routing harness (distinct
  events per slot, cluck-only and zero slots silent, exact
  per-slot delivery, no cross-talk); a 200-round deterministic
  churn sequence over pseudo-random event words asserting exact
  delivery counts and per-slot attribution.
- Not covered by executable checks (stated plainly): physical
  vibration output on real devices (needs hardware + Boss's
  hand); the Android `VibratorManager` lookup behavior (Binder);
  GameActivity's thin call sites (Grok compile + checks run
  owed); `AndroidFeedback.play` waveform construction (Android
  API; the scale formula is pinned, the waveform is not).

## 5. What stays residual

- Per-device labels for group prompts (Phase F residual): not
  haptics, untouched.
- Haptic event loops for the touch path: touch players use
  slot 0 and were already covered; no change.
- The `Feedback.Event` values with no producer (section 0):
  still unmapped. Mapping them is a gameplay decision, not a
  Stage F fix.
- Device verification of 12-player rumble (Stage H hardware):
  BLOCKED until hub + 12 controllers exist.

## 6. IMPLEMENTED_UNVERIFIED

All Java (HapticRouter, GameActivity loop edits, AndroidFeedback
scale call) and all on-device behavior. The C++ suite verifies
sim-side event supply only. Grok's compile (run-controllers-
compile.cmd, extended with HapticRouter.java) and checks run
(run-haptic-router.cmd) are owed.
