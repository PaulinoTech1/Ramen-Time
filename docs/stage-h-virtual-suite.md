# Stage H-Virtual: Virtual Test Suite for the 12-Player Expansion

Boss directive 2026-11-13 16:01 EST: build a virtual test suite for
hardware testing, since the physical controllers will take a while to
arrive, and keep working on the game after. This batch builds the
virtual suite and prepares (does not run) the emulator layer.
Physical Stage H stays queued for when the controllers arrive.

## 0. Honest limits (read first)

The virtual suite proves everything ABOVE the USB layer. It drives the
real production Java (Controllers, registry, JoinGate, mapper,
calibration, character select, lobby rows, HapticRouter, feedback)
with simulated devices, and it prepares scripted emulator runs. It
CANNOT prove:

- USB hub enumeration (12 distinct Android device IDs on one hub),
- power delivery for 12 charging controllers,
- per-model mapping quirks of real hardware (a pad that reports
  axes the virtual pads never model),
- real latency or feel (input-to-photon, stick feel, mash feel),
- real rumble motors (waveforms are recorded, never felt).

Physical Stage H runs the SAME acceptance matrix (docs/phase-j-acceptance.md)
against real hardware when it arrives. No virtual result in this
document, in the checks output, or in any report is a hardware
result. The emulator artifacts in tests/emulator/ are PREPARED,
NOT RUN: the tunnel to the home PC has been down since 2026-11-13
~14:32 EST and no PC contact was possible during this batch. Every
emulator artifact says NOT-RUN on its face, with its run conditions.

## 1. Two layers

Layer 1 (built now, runs on the PC JVM): a virtual-device harness
that drives the REAL production path with 12 simulated gamepads.
Fake Android stubs (tests/fake-android/) stand in for the framework
classes production code calls; the harness scripts enumeration,
input, calibration, lobby, and haptics through them. Runs under
tests/run-virtual-gamepad.cmd via tools/verify-gameplay.ps1.

Layer 2 (prepared now, runs later): emulator-level injection
scripts and a runbook for the home PC emulator (emulator-5554,
x86_64 generic profile). Scripted adb input injection driving the
real app, plus expected-observation checklists. NOT RUN. See
tests/emulator/stage-h-virtual-runbook.md.

## 2. Layer 1 architecture

### 2.1 Why stubs, and why they are faithful

Controllers.java and AndroidFeedback.java cannot execute on a plain
JVM: they call static Android framework methods
(InputDevice.getDevice/getDeviceIds, SystemClock.uptimeMillis) and
framework services (InputManager, SharedPreferences, VibratorManager)
that have no JVM implementation. The existing compile-only gate
(tests/run-controllers-compile.cmd) proves syntax against the real
android.jar but executes nothing. The virtual suite takes the same
approach the C++ side already uses for GL (tests/fake/): minimal
recording stubs that implement the framework semantics production
code relies on, and drive the REAL production sources against them.

Stub fidelity rules (each pinned by a check where a wrong value
would change production behavior):

- Constant values are the REAL Android values, stable since API 12:
  AXIS_X=0, AXIS_Y=1, AXIS_Z=11, AXIS_RX=12, AXIS_RY=13, AXIS_RZ=14,
  AXIS_HAT_X=15, AXIS_HAT_Y=16, AXIS_LTRIGGER=17, AXIS_RTRIGGER=18,
  AXIS_GAS=22, AXIS_BRAKE=23; SOURCE_GAMEPAD=0x401,
  SOURCE_JOYSTICK=0x01000010, SOURCE_CLASS_JOYSTICK=0x10;
  KEYCODE_BUTTON_A=96, B=97, X=99, Y=100, L1=102, R1=103, L2=104,
  R2=105, START=108, BUTTON_1=188; ACTION_DOWN=0, ACTION_UP=1;
  VibrationEffect.DEFAULT_AMPLITUDE=-1. The checks pin the axis
  ids against NormalizedGamepad's mirror constants and the keycodes
  against Controllers.DEFAULT_KEYS, so a stub drift fails loudly.
- supportsSource/isFromSource use the real bit tests
  ((sources & source) == source). getMotionRanges filtering uses
  the real (source & SOURCE_CLASS_JOYSTICK) test.
- MotionEvent.getAxisValue returns 0.0f for an unreported axis (the
  real behavior); the harness puts NaN explicitly to exercise the
  non-finite guard in Controllers.motion().
- SharedPreferences.apply() commits synchronously in the stub. This
  is behaviorally indistinguishable here: production never re-reads
  a pref it just wrote (the binding flow mutates the in-memory
  ProfileStore directly; loadSettings reads only at construction).
- SystemClock.uptimeMillis() is harness-controlled (default 0) so
  the GroundSlam suppression window is deterministic. The stub
  affordance is named testSetUptime; production reads it the same
  way it reads the real clock.
- Build.VERSION.SDK_INT is a mutable stub field (default 34) so
  both vibrator paths (VibratorManager at 31+, getVibrator below)
  are exercised. Production reads it the same way.
- Stub-only test affordances are all named test* (testAttach,
  testDetach, testReset, testRecorded, testWarnings, testSetUptime,
  testFailLookup). They exist only in the stub tree, which is never
  on the app build path: the Gradle build compiles app/src only,
  and the harness runner compiles stubs into .tools/, never into
  the APK. The compile-only gate against the real android.jar
  remains the API type-correctness gate; the stubs never weaken it.

### 2.2 What is driven (the real production path)

The harness constructs a REAL Controllers instance against a stub
Context (in-memory prefs, stub InputManager) and drives it:

- Enumeration: stub InputDevice registry mutations + the public
  InputDeviceListener callbacks (onInputDeviceAdded/Changed/
  Removed) -> Controllers.refresh() -> syncRegistry/recordFor ->
  ControllerRegistry.synchronize. The harness fires the callbacks
  exactly as the framework would: attach then Added, detach then
  Removed, capability change then Changed.
- Keys: stub KeyEvents -> Controllers.key() -> binding flow,
  reclaim flow, JoinGate.evaluate (with the A-E2 refresh-first),
  Assignments.join, registry.noteInput.
- Motion: stub MotionEvents -> Controllers.motion() ->
  ControllerMapper.map -> controllers.axes map. The checks assert
  the axes-map contents field by field, with hand-computed expected
  values (never by re-calling the mapper: that would be circular).
- Calibration: virtual-pad axis scripts feed CalibrationWizard
  directly (its API takes raw axis maps), and the resulting profile
  is installed via ProfileStore.setDeviceProfile and verified
  through a real Controllers.motion() call.
- Character select and lobby: CharacterSelect and LobbyRows are
  driven from the live Controllers state (assignments + registry)
  after each scripted step, including per-device D-pad cycling
  (editor == own slot) and the validate() invariant after churn.
- Haptics: stub Vibrators record every vibrate()/cancel() call, so
  AndroidFeedback.play/stop/stopAll are verified end to end per
  device, including waveform contents, the scale formula, the
  GroundSlam window, and the SDK<31 path. The GameActivity loop
  shape (HapticRouter.resolve per player, skip null) is replicated
  in the checks and pinned; GameActivity itself is not executed
  (see 2.3).

### 2.3 The boundary: what Layer 1 does NOT execute

GameActivity.java is not executed. It is a 1294-line Activity
(GLSurfaceView, Choreographer, native methods, resources); stubbing
it faithfully would be a second app, not a test. Consequences,
stated plainly:

- publish() (the 132/132/139 JNI arrays) is NOT executed here.
  Layer 1 pins the exact INPUTS publish() reads: the axes-map keys
  and values per assigned slot, the presence-bit rule
  (identity != null), and the connected-flag rule (device id >= 0),
  for a 12-pad frame. The JNI contract itself (sizes, stride,
  presence mask, step clamp) is pinned on the native side by the
  Phase J jni-contract suite. publish() execution belongs to
  Layer 2 (the real app on the emulator) and to physical Stage H.
- The native sim is not stepped from Java here. The C++ acceptance
  matrix (Phase J) covers the sim at 1..12 with real state
  transitions; the virtual suite covers the Java input path that
  feeds it. The two meet at the pinned contract, not in one run.
- No production seam was needed. The harness required ZERO changes
  to production code: every driven path is a public API
  (constructor, listener callbacks, key/motion, profile store,
  wizard, select, rows, router, feedback). This is deliberate: a
  seam would test a different program than the one that ships.

### 2.4 Stub inventory (tests/fake-android/)

android/content/Context.java (abstract: getSystemService,
getSharedPreferences), android/content/SharedPreferences.java
(in-memory, Editor with apply/commit),
android/hardware/input/InputManager.java (listener registration),
android/os/Build.java (mutable SDK_INT), android/os/Handler.java
(empty), android/os/SystemClock.java (harness clock),
android/os/VibrationEffect.java (recorded waveform),
android/os/Vibrator.java (recording), android/os/VibratorManager.java,
android/util/Log.java (recorded warnings),
android/view/InputDevice.java (harness-driven static registry,
MotionRange), android/view/KeyEvent.java (constants, test
constructor, keyCodeToString), android/view/MotionEvent.java
(constants, test constructor, axis map).

### 2.5 Harness (tests/java-virtual/)

The harness lives in its own folder, not tests/java/: tests/java/ is
also Gradle's unit-test source set (app/build.gradle.kts), which compiles
against the real android.jar, where these stub-only classes cannot
compile. Keep stub-dependent files here.

VirtualGamepad.java: FakeContext, pad attach/detach/change with
listener firing, key press/release, motion send, clock control,
vibrator-record access, and two pad models: DualSense-style
(Z/RZ aim, LTRIGGER/RTRIGGER) and Xbox-style (RX/RY aim,
BRAKE/GAS triggers). VirtualGamepadChecks.java and
VirtualHapticsChecks.java hold the scripted sequences. Both run
under tests/run-virtual-gamepad.cmd (one compile set, two mains),
registered in tools/verify-gameplay.ps1 as 'virtual-gamepad'.

## 3. Coverage map

Sequences in VirtualGamepadChecks (each asserts production state,
not harness state):

- V1 enumeration: 0, 1, 2, 4, 8, 12 pads; registry size, identity
  scheme, axes, slots, vibrator caps; 13th pad rejected with
  REASON_FULL and visible in the inventory line; 20 pads (8
  rejected); disconnect frees capacity and the rejected pad
  becomes eligible on the next refresh.
- V2 join flow: Confirm joins slots 1..12 in order; 13th Confirm
  is refused with the registry-full notice and takes no slot;
  the A-E2 path (Confirm before any listener refresh) still
  refuses the 13th pad because key() refreshes first.
- V3 disconnect/reclaim: detach reserves the slot (identity kept,
  device -1, DISCONNECTED label); reattach under a new id with the
  same identity re-joins the reserved slot on Confirm; the
  explicit reclaim flow (reclaim=N + Confirm) re-attaches and
  rejects identity mismatch and occupied slots; release frees.
- V4 churn: a 200-round deterministic sequence (fixed seed) of
  attach/detach/press/motion; after every round: registry size <=
  12, no two slots share a device id, every assigned device is
  registered or reserved-disconnected, CharacterSelect.validate()
  holds, LobbyRows lines match assignments state.
- V5 motion: DualSense vs Xbox pad models; stick math incl. dead
  zone and flat; aim fallback Z/RZ preferred, RX/RY alias keys;
  trigger fallback LTRIGGER/RTRIGGER preferred, BRAKE/GAS alias
  keys; hat quantization at 0.5; NaN/infinite axis values read as
  0; per-device profile resolution (a remapped pad maps
  differently from a default pad in the same frame).
- V6 binding: the binding flow writes exactly one v2 key and the
  pressing device's profile; overlap rejected with the notice;
  per-device isolation; legacy unversioned keys never written;
  malformed v2 records dropped at load (device falls back to
  global); legacy ints seed the global profile (repaired).
- V7 calibration: full wizard flow driven by virtual-pad scripts
  (left stick, right stick via RX/RY, triggers via BRAKE/GAS,
  buttons incl. overlap rejection and skip, D-pad presence,
  neutral warn); ambiguity rejection (two sticks at once);
  cancel() discards; the calibrated profile changes real mapping
  through Controllers.motion().
- V8 join deferral: fightActive defers Confirm joins (pending
  queue, notice); drainDeferredJoins after the fight ends joins
  them; a registry-full deferred join is dropped; a fight that
  restarts re-queues; reclaims are never deferred.
- V9 ambiguity: twin descriptors flag both pads ambiguous in the
  registry and in Controllers.ambiguous; an ambiguous identity
  never auto-reclaims (unique=false); the explicit reclaim flow
  still works; the flag clears when one twin leaves.
- V10 vibrator caps: caps recorded per identity; a failed lookup
  is not cached (retried next refresh) and logs once per identity
  (vendor:product only, never the descriptor); onInputDeviceChanged
  drops the cached caps so capability appearing later is seen.
- V11 select/lobby: 12-slot cycling with input ownership (a pad
  cycles only its own slot; host edits any slot); duplicate
  prevention; host naming rules; roster-drop on delete; slot lines
  and inventory header through join/disconnect/reconnect/release.
- V12 JNI-input contract: for a 12-pad frame, every assigned slot
  has all canonical axes keys with finite values in [-1,1]; the
  presence rule and connected-flag rule match publish()'s reads
  exactly. (publish() itself: see 2.3.)

Sequences in VirtualHapticsChecks:

- H1 routing: 12 distinct vibrators, one event per player, no
  cross-talk, no dropped plays; the GameActivity loop shape
  (resolve per player, null skipped) end to end.
- H2 waveforms: per-event timings/amplitudes pinned; amplitude
  control scales amplitudes (min 1); without it, amplitudes become
  DEFAULT_AMPLITUDE and timings scale (min 1); reduced-motion .4f
  factor; per-player intensity independence.
- H3 cluck: bit 65536 alone resolves to null (no play); combined
  with damage bits it changes nothing; bit 64 keeps its Cluck
  damage behavior.
- H4 slam window: GroundSlam sets a 260 ms per-player window in
  which non-slam events are suppressed; GroundSlam itself is
  exempt; the window is per-player.
- H5 guards: out-of-range players, globallyEnabled off,
  per-player disabled, global/intensity zero, unassigned slot,
  no vibrator (UNSUPPORTED result) all produce no vibrate call.
- H6 lifecycle: stop(p) cancels that device only; stopAll cancels
  all 12; disconnect stops the slot (via the refresh path);
  supportsRumble per slot incl. the SDK<31 getVibrator path and
  the exception-false path.

## 4. Layer 2: emulator artifacts (PREPARED, NOT RUN)

Artifacts in tests/emulator/ (runbook + scripts). Run conditions:
tunnel to ps5killer recovered, emulator-5554 up, an RT_2 build at
or after the Stage H-virtual push installed, adb reachable. None
of these held during this batch; no emulator result is claimed.

- stage-h-virtual-runbook.md: setup, discovery-first procedure,
  the three script groups, expected-observation checklists, and
  the stop conditions (any step that needs a real gamepad stops
  and is recorded as awaiting hardware, never faked).
- discover-input-devices.ps1: dumpsys input, getevent -i/-p,
  /dev/input inventory. This runs FIRST: nothing else asserts
  anything until the emulator's actual input topology is known.
- inject-touch-drive.ps1: touch-driven emulator checks (the app's
  touch buttons work on the emulator): lobby, character select,
  HUD, pause, counter. These verify the 12-player GAME paths on a
  real Android runtime; they do not verify gamepad paths.
- inject-sendevent-template.sh: a DISCOVERY-GATED template for
  sendevent injection to a joystick-class input node, if one
  exists. It asserts nothing until discovery names the node, and
  it is a template, not a runnable script, until the node, event
  codes, and axis ranges are filled in from discovery output.

Known emulator injection limit, stated in the runbook: `adb shell
input keyevent` injects through the virtual keyboard device, so
Controllers.key() correctly ignores it (not a gamepad). Key-event
injection CANNOT exercise the gamepad path; only sendevent to a
real joystick-class node (if the emulator exposes one) or real
hardware can. The runbook does not pretend otherwise.

## 5. What did not change

No gameplay, balance, divisor, save-format, JNI-size, or canon
changes. No production Java changed at all (zero seams). No C++
changed. The VM gate stays 186 ctest suites; the new runner is
PC-only (verify-gameplay.ps1). C1 untouched. Template-5 stays
provisional Noor. No first-clear XP ledger. Camera untouched.

## 6. Verification status

IMPLEMENTED_UNVERIFIED on this VM: no JDK, so no Java compiled or
ran here. The harness is pinned by careful code-read against the
production sources (every stub semantic and every expected value
was derived from a direct read, cited in the checks). Verification
owed to a PC run: tests/run-virtual-gamepad.cmd under
tools/verify-gameplay.ps1 (javac --release 17 + both mains), plus
the existing run-controllers-compile.cmd type gate. The first PC
run may find stub or expectation errors; those are harness bugs
until proven otherwise, and they are fixed in the harness, never
by weakening a check. Emulator verification is owed per section 4.

## 7. Physical Stage H (queued)

When the controllers and hub arrive: run the Phase J acceptance
matrix on hardware (12 distinct device IDs via dumpsys input,
13th-device display, reclaim, JoinGate drain, calibration wizard
on hardware, real-GPU cache behavior, thermal trigger/recovery,
30 FPS floor on the Pixel, Pixel save-duration/thermal capture,
migration driver on device, device playtest of matrix outcomes,
mash tuning, haptics feel, camera, 12 counter seats). The virtual
suite does not shorten that list; it makes the hardware time
count by proving everything above USB first.
