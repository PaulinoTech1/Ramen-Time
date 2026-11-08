# DM-01 Baseline Audit: confirmed defects vs unverified behavior

Milestone DM-01 (Operation Big Screen). Audit of main at `6f5adb5d`
(PIG-02). Read-only inspection of the 12 files the directive lists,
plus the grep checks the audit needed. No code changed.

Rule used throughout: a defect is CONFIRMED only when the code itself
shows it (a wrong value, a missing path, an absent API). Anything that
needs a Pixel, a monitor, or a receiver to observe is UNVERIFIED, even
when the code looks correct. A missing device is never reported as a
passing test.

## Confirmed defects (code shows them)

### D1. HUD height uses global display metrics, not window metrics
- `GameActivity.java:382`: the HUD `ScrollView` layout height is
  `getResources().getDisplayMetrics().heightPixels / 2`.
- `GameActivity.java:482`: the same global metric is used again for
  menu states (combat uses `WRAP_CONTENT`).
- In a desktop window occupying part of the display, the HUD is sized
  from the full display height, not the window. This is the core
  defect DM-02 exists to fix.
- Related: `:383` uses the deprecated `getSystemWindowInsetLeft /
  Top / Right / Bottom` (deprecated since API 30). No `WindowMetrics`,
  no current view bounds, no `onSizeChanged` anywhere in the app.

### D2. Immersive mode forcibly hides system bars on every focus gain
- `GameActivity.java:436-438`: `immersiveGame()` hides all system bars
  with transient-by-swipe behavior (API 30+).
- `GameActivity.java:961`: `onWindowFocusChanged` calls it whenever
  focus returns.
- There is no check for window state. In an ordinary desktop window
  this hides the desktop's system bars. The directive forbids
  forcibly hiding Android's desktop interface in a desktop window.
  DM-02 must gate this on phone fullscreen only.

### D3. Regional fights render the stale opening scene
- `native.cpp` frame function draws only `session.arena` (the opening
  arena, `native.cpp:24`). `session.regional` has no draw path.
- The 55-float snapshot carries the opening arena's boss fields, and
  `GameActivity.java` hardcodes the header to "THE GOLDEN CHICKEN -
  PHASE I/II/III HP".
- During a regional fight the Pixel shows the wrong scene, the wrong
  boss name, and the wrong HP. Already documented in
  `docs/boss_catalog.md` as the M1 remaining item; re-confirmed here
  because it is the largest display defect in the tree. Fix planned:
  a regional branch in the frame function drawing the regional
  arena's players and eggs, a boss box at `RegionalFight` bossX /
  bossZ with telegraph rings and a health bar from bossHealth /
  bossMaxHealth, the snapshot fed from the regional arena when
  active, plus a Java header naming the active boss (needs a small
  JNI string getter; no free snapshot slot exists).

### D4. No save/restore path for a live regional fight
- Grep over `native.cpp`, `GameActivity.java`, and `session.h` for
  `saveRegional`, `restoreRegional`, and regional save variants: zero
  hits. No such JNI method exists.
- The ~40 saved records cover boss PROGRESS (defeated, seals), not a
  live encounter. A configuration-change recreation in the middle of
  a regional fight loses the fight; the player falls back to the
  RTARENA checkpoint and must re-trigger it.
- Device behavior of that fallback is unverified; the code gap is
  confirmed. DM-04 must add the record (or document the fallback as
  the intended behavior) and test it.

### D5. No keyboard or mouse support
- `GameActivity.dispatchKeyEvent`: any event from a non-gamepad
  device is passed to `super` (unhandled).
- `Controllers.key` / `motion` accept gamepad and joystick sources
  only. Mouse motion is not a joystick source; keyboard keys are not
  gamepad keys.
- No WASD mapping, no mouse aim, no click mapping, no key-release
  handling for keyboard, no cursor capture or release. Part XI
  NOT_STARTED. The directive's suggested defaults (WASD, mouse aim,
  left click throw, right click charge, Space dodge, Shift guard, E
  interact, F collect, Escape pause, M map) have no code behind them.

### D6. Guard never reaches native; action names are crossed
- `gameplay/arena.h:14`: `Input` is `{x, z, aimX, aimZ, fire,
  connected, dodge, charge, cancel, interact, collect}`. There is no
  guard field, so Guard cannot be forwarded to the simulation.
- `GameActivity.dispatchKeyEvent`: the "Guard" binding (L1) sets
  `openSoyRequested`, and the "Soy sauce" binding (Triangle) sets
  `exploreRequested`. The behavior matches the HUD hint ("L1: soy
  sauces") but the action NAMES are crossed against the bindings
  (`Controllers.java:27` vs `GameActivity.java`).
- Do NOT rename the bindings: saved rebind preferences store them by
  name, and renaming would orphan those prefs. The fix is a native
  guard field plus a behavior correction, not a rename. This is the
  Operation Refinement Phase 3 remainder; it also gates the
  directive's keyboard Shift-equals-Guard mapping.

### D7. HUD attack hint mislabels BlackHole
- The `attacks[]` array in `GameActivity.java` has 19 entries
  (indices 0..18, ending at PINBALL PECK). There is no BlackHole hint
  string.
- The attack index is clamped: `Math.min(18, (int) snapshot[43])`.
  During BlackHole (`BossAttack` 19) the HUD shows the PINBALL PECK
  hint ("it rebounds off the walls, then strikes - watch the bounce")
  for a pull attack. Wrong advice in the moment the player most
  needs the right one.

### D8. No display settings panel
- No DISPLAY, CAST, UI SCALE, or RENDER QUALITY string exists in
  `GameActivity.java`. The pause Settings panel contains only the
  Reduced motion toggle. Part XXVI NOT_STARTED. The display and
  casting settings land with DM-14 (after the capabilities they
  control exist).

### D9. No casting infrastructure of any kind
- Grep over the Java and C++ trees for MediaProjection,
  VirtualDisplay, MediaCodec, Cast, WebRTC, and DisplayManager: zero
  hits.
- Manifest permissions: VIBRATE only. No INTERNET (a local-network
  receiver needs it), no RECORD_AUDIO, no FOREGROUND_SERVICE (a
  MediaProjection capture needs a foreground service with the media
  projection type).
- No receiver, no discovery, no pairing, no session tokens, no
  casting indicator, no casting UI. DM-08 through DM-14 are all
  NOT_STARTED. The directive's recommended first path (app-only
  MediaProjection, then a local-network WebRTC receiver) is a design
  decision for DM-09/DM-11, not a fact about the current tree.

### D10. No internal render resolution or quality settings
- The resize JNI is `glViewport(0, 0, w, h)` plus `aspect = w / h`
  (`native.cpp:323`). Direct rendering at the surface size only.
- No framebuffer-object path, no Performance / Balanced / Automatic
  presets, no render-scale setting. Part VII NOT_STARTED. A wider
  window currently costs exactly what the surface costs; there is no
  knob to turn down internal resolution on a large monitor.

### D11. Fixed 16sp HUD text, no text scaling
- `GameActivity.java:381`: `hud.setTextSize(16)`. No `fontScale` or
  `textScale` string exists anywhere in the file (grep-verified).
- This is the Quality Fortress P2 open finding, re-confirmed. It
  matters more on Big Screen than on the phone: text sized for a
  hand-held display becomes unreadable from television viewing
  distance. DM-05 must add a scaling setting; the fixed size is the
  defect.

### D12. docs/controllers.md has an invalid UTF-8 byte
- `muse.read` fails on the file: invalid UTF-8 sequence at index
  5644. The content was read with `iconv -c` (bad byte dropped).
  File hygiene only; no gameplay impact.

### D13. Incidental, out of scope: world-map destination sentinel
- `gameplay/world_map.h:21`: `MapState.destination` defaults to
  `AreaId::Count` (the "none" sentinel).
- `native.cpp:519`: the `mapDestination` JNI accepts `area` 0..9 and
  rejects 10, so Java cannot pass the sentinel through it.
- `GameActivity.java` passes 9 to "clear" the destination in three
  places (on unpause and on map close), but 9 is now
  QuinsigamondLake since M2 added the tenth area. The D-pad cycles
  `(mapDest + 1) % 9`, so the lake can never be chosen as a
  destination, while "clear" sets the gold marker onto it.
- This is a map-logic bug from the M2 area addition, not a display
  defect. It belongs to the map / Fourteen Seals queue, not to Big
  Screen. Recorded here only because the audit read this code path.
  Fix (later, not DM-01): accept 10 as Count in the JNI, pass 10 at
  the three clear sites, cycle `% 10`.

## Unverified behavior (needs a device; code alone cannot settle it)

### U1. Desktop window states and display migration
- Windowed, maximized, fullscreen, moving the game between phone and
  monitor, monitor hot-plug while running, focus changes: no test has
  ever run. The restore path is comprehensive in code (about 40
  records plus native statics), but no desktop-mode recreation has
  been executed. DISP-02, DISP-03, DISP-04 BLOCKED: no monitor.

### U2. Controllers across display transitions
- Disconnect and reconnect during combat, after a resize, after a
  recreation, and player-identity retention across a display move:
  untested. The identity-reservation model is sound in code, but the
  only device evidence is two controllers joining in the lobby on the
  phone. DISP-05 BLOCKED: needs a monitor and two controllers; three
  and four controller retention is untestable with the available
  hardware.

### U3. Rendering and GL context behavior on an external display
- GL context recreation on display switch, surface size changes,
  refresh-rate differences between the phone panel and a monitor, and
  the wide-floor/backdrop fill at desktop aspect ratios: no
  measurements. `initialize()` rebuilds GL resources on surface
  creation, which is the correct shape, but it has never run against
  a display transition.

### U4. HUD layout at desktop window sizes
- The projection is aspect-fair by code (full arena visible at every
  aspect), but HUD text length, the ScrollView behavior, the touch
  button bar, and menu fit at narrow, wide, and maximized window
  sizes are unobserved. The Batch 2 wide-floor fix was verified on
  the phone only.

### U5. All wireless casting behavior
- DISP-06 through DISP-15 are BLOCKED. There is no receiver, no
  transport, and no stream to measure. Latency, audio sync, graceful
  degradation on weak Wi-Fi, receiver disconnect cleanup, casting
  during a boss fight, cinematic, or save, phone lock during casting,
  and long sessions: all unmeasured because the feature does not
  exist yet.

### U6. Audio across display transitions; casting audio feasibility
- `MusicController` handles audio focus; `CuePlayer` exists. Whether
  music survives a display move, and whether AudioPlaybackCapture can
  supply game audio for a cast, is untested. No audio engine exists
  for game sound effects.

### U7. Sustained 30 FPS on any display
- No presented-frame, GPU-time, or thermal backend exists anywhere
  (profiler.h reports them UNAVAILABLE; FrameTiming measures callback
  intervals and JNI submission spans only). The 30 FPS target is
  unverified on the phone and on every other display. Any future
  claim needs Perfetto/AGI presented-frame data from the device.

### U8. Save integrity across a recreation mid-regional-fight
- The device side of D4. The fallback (RTARENA checkpoint plus
  re-trigger) has never been exercised, on the phone or anywhere
  else.

### U9. Keyboard and mouse behavior
- Nothing exists to test (D5). Any keyboard/mouse claim waits on
  implementation plus a device with a keyboard and mouse attached.

### U10. Legacy MainActivity path
- `MainActivity.kt` is declared but never launched; the native
  `MainActivity_*` JNI functions are the shared implementation behind
  the `GameActivity_*` delegates. No defect observed. Noted only
  because the audit read the manifest and the JNI layer.

## Per-file inspection notes

| File | What the audit found |
|---|---|
| AndroidManifest.xml | 10 lines. Launcher is ControllerActivity. GameActivity landscape-only, no configChanges, no resizeableActivity, no multi-window attrs. VIBRATE is the only permission. |
| GameActivity.java (964) | Surface + HUD + pause + JNI save/restore. D1, D2, D3 (header), D5, D6, D7, D8, D11. Restore path is comprehensive; regional fight is the hole (D4). |
| ControllerActivity.java (132) | Lobby only. Programmatic vertical ScrollView, fixed padding 20, 16sp text. Saves/restores assignments. No window or display handling. |
| Controllers.java (99) | Gamepad/joystick only. Identity model sound. Reduced motion pref. No keyboard/mouse. |
| FrameTiming.java (26) | Bounded 600-element windows, callback + submission spans. Doc states it is not GPU or present timing. |
| native.cpp (1023) | One session, one frame path. Resize is glViewport + aspect. Frame draws opening arena only (D3). GL resources rebuilt in initialize(). |
| camera.h (162) | Parameterized oblique projection. visibleHalfWidth minimum 9; fairness holds by construction. Camera does not follow combat. |
| session.h (1559) | Read for restore surface and map state; the ~40-record save surface is the restore mechanism DM-04 relies on. No regional record. |
| profiler.h (75) | Diagnostic-only, off by default. GPU/thermal/TPU UNAVAILABLE, never zero-filled. Memory is JVM heap only. |
| docs/performance.md | 30 FPS unverified; callback cadence is not FPS; Phase 14 is host-only measurement. |
| docs/controllers.md | Two DualSense verified; rumble owner-confirmed; adaptive triggers failed; tests A-L mostly BLOCKED; test K (external display) BLOCKED. File has one bad UTF-8 byte (D12). |
| docs/session-device-summary.md | Pixel 10 Pro XL, Android 17, PowerVR DXT-48-1536, 2404x1080. Surface bounds [161,59][2404,992]: the surface does not cover the full display even on the phone (the resize JNI correctly receives surface size, not display size). 10 retained 600-callback windows; callback 59.97-60.01 Hz. No external-display acceptance executed. |

## DISP test status after DM-01

| Test | Status | Reason |
|---|---|---|
| DISP-01 Phone only baseline | BLOCKED | No new device run in this milestone; last phone numbers are the 2026-11-07 smoke test, which is callback cadence, not presented FPS |
| DISP-02 Connected monitor, windowed | BLOCKED | No monitor |
| DISP-03 Connected monitor, maximized | BLOCKED | No monitor |
| DISP-04 External display disconnect | BLOCKED | No monitor |
| DISP-05 Two DualSense controllers | BLOCKED | Needs monitor plus two controllers |
| DISP-06 Phone with wireless casting | BLOCKED | No receiver; no casting code |
| DISP-07 Casting with game audio | BLOCKED | No casting code; no audio capture path |
| DISP-08 Casting with weak Wi-Fi | BLOCKED | No casting code |
| DISP-09 Receiver disconnect | BLOCKED | No receiver |
| DISP-10 Casting during boss fight | BLOCKED | No casting code |
| DISP-11 Casting during cinematic | BLOCKED | No casting code |
| DISP-12 Casting during save | BLOCKED | No casting code |
| DISP-13 Phone lock during casting | BLOCKED | No casting code |
| DISP-14 Desktop resize during casting | BLOCKED | No casting code |
| DISP-15 Long gameplay session | BLOCKED | No sustained session measured on any display |

No test is marked passing. A missing device is never reported as a
passing test.

## Defect-fix status (after the DM-01 audit)

Fixed in the push after `f6fa0858` (this section records the fix; the
audit above is the DM-01 record and is not rewritten). Boss's rulings
of 2026-11-08: D4 is intended behavior (no saving during a fight),
D5 is permanently out of scope (PS5 controllers only, no
keyboard/mouse). All other defects below are fixed in code; the C++
mechanics are HOST_TESTED, the Java/GL/JNI sides are
IMPLEMENTED_UNVERIFIED until Boss validates on the Pixel.

- D1 FIXED: `windowHeightPx()` returns the current window height
  (WindowMetrics on API 30+, display fallback below); both HUD height
  sites use it, and the insets listener uses `getInsets(systemBars())`
  on API 30+ with the deprecated calls kept as the fallback.
- D2 FIXED: `immersiveGame()` shows the system bars and returns in
  multi-window mode; phone fullscreen still hides them with
  transient-by-swipe.
- D3 FIXED (with a follow-up): the frame function draws the regional
  fight first (`drawRegionalFight()` reuses the camera, box batch,
  player models, egg scatter/piles, and in-flight eggs); the snapshot
  is fed from the regional arena when active; `regionalActive()` and
  `regionalBossName()` (registry displayName, Susano gets its stage)
  feed the Java header. One defect found while writing the host tests
  is also fixed here: the boss box was sized by `boss.height`, which
  is 0 on the ground, so the boss was invisible; the box is now a
  fixed 1.8 tall with its base at the flight height and the health
  bar above it. FOLLOW-UP (not done): per-attack telegraph geometry.
  The state ring marks the boss's state (Telegraph amber, Execute
  red), not the exact damage region; lanes, corridors, and circles
  still need their own drawn geometry.
- D4 WAIVED by Boss: "saving should not able allowed during a fight".
  No mid-fight save is the intended behavior. A recreation
  mid-regional-fight loses the attempt; committed progression (seals,
  victories, XP) is preserved and the boss can be re-triggered. U8
  stays open as the device side of that accepted fallback.
- D5 WAIVED by Boss: "there is no play for keyboard and mouse
  support so that is fine this game is intended for gaming with ps5
  controller". Keyboard/mouse is permanently out of scope. U9 is
  closed as not applicable.
- D6 FIXED: `Input.guard` exists (12th field); the packet is 44
  floats, 11 per player, guard in slot 10 (held, never cleared as a
  one-shot); L1 is Guard, Triangle opens soy sauces, and a new
  "Explore" binding (L2, default) explores. Guard halves direct boss
  damage (opening arena and regional encounters), blocks egg throws,
  defers a charged release until Guard lifts, does not block movement,
  does not reduce poison, and clears on cancel, disconnect, and stun.
  Binding names are unchanged, so saved rebind prefs still load.
  Host suite `tests/guard_tests.cpp` (28 checks). One regression
  found by that suite and fixed in the same push: appending the
  Guard line to the single-line opening damage statement put the
  health/event/hitMask assignments after a `//` comment, so the
  opening boss could no longer hurt the player at all. The damage
  block is now split into real statements; the regional block was
  already multi-line and unaffected.
- D7 FIXED: the attacks array has the 20th entry (BLACK HOLE, index
  19) and the clamp is 19. An out-of-range attack index now shows
  "UNKNOWN ATTACK (id N)" instead of silently inheriting another
  attack's guidance. Host tripwire:
  `tests/regional_presentation_tests.cpp` asserts Cluck 0,
  PinballPeck 18, BlackHole 19.
- D8 FIXED: the pause Settings panel is now a Display settings panel
  (UI Scale, Render Quality, Reduced motion, Cast Gameplay),
  controller-navigable (D-pad moves, Cross changes), persisted in a
  "display" prefs file.
- D9 DM-08 SLICE DONE: no capture/encoder/receiver code exists yet.
  What exists is the documented system screen-mirroring workflow
  (see `docs/display/casting.md`) plus the Cast Gameplay row in the
  Display settings panel, which states it and warns it mirrors the
  whole screen including notifications. DM-09 through DM-14 (capture,
  encoding, receiver, pairing, audio, casting UI, performance,
  stress) remain NOT_STARTED.
- D10 FIXED: `gameplay/display_scaling.h` computes the internal
  render target (Performance 720p, Balanced 1080p, Automatic =
  Balanced until DM-15 measurements exist); native renders into an
  FBO and blits only when the target is smaller than the window, and
  fails closed to direct rendering. On the Pixel surface Balanced is
  a no-op (target equals window); Performance renders at 1731x720.
  Host suite `tests/display_scaling_tests.cpp` (13 checks). Still no
  device measurements.
- D11 FIXED: UI Scale (Small 14sp, Normal 16sp, Large 20sp) in the
  Display settings panel; the HUD size follows it on creation and on
  surface recreation. This closes the Quality Fortress P2 open
  finding (fixed HUD text). The controller lobby text is not scaled
  (limitation, noted).
- D12 FIXED: the two cp1252 en-dash bytes in `docs/controllers.md`
  ("A-L" in two places) are now UTF-8 en dashes; the file decodes
  clean.
- D13 FIXED: `mapDestinationIndexValid()` accepts 0..10 (Count is
  the clear sentinel); the JNI accepts it; Java clears with 10 and
  cycles `% 10`, so Quinsigamond Lake (9) is selectable and clearing
  never selects it. Host checks added to `tests/world_map_tests.cpp`.
- Packet note: the input packet grew from 40 to 44 floats. Java
  `publish()`, `cancelControls()`, the Throw/Dodge dispatch, and the
  `onDrawFrame` copy all use the 11-float stride now; the 55-float
  snapshot keeps its 10-float stride (a mismatch found and fixed
  during this work: Java was still writing stride 10 while native
  read stride 11, which would have shifted every player past P1).
