# Display Architecture (audited, DM-01)

Baseline audit of the display path as it exists on main at `6f5adb5d`
(PIG-02). No code was changed for this audit. Everything below is read
from the listed files, not inferred from the directive. Line numbers are
from that commit.

Status vocabulary: NOT_STARTED, IN_PROGRESS, IMPLEMENTED_UNVERIFIED,
HOST_TESTED, ANDROID_BUILT, DEVICE_VERIFIED, PLAYTESTED, POLISHED,
BLOCKED. DM-01 itself is HOST_TESTED (read-only audit plus docs; nothing
here ran on a device).

## 1. One authoritative simulation: already true

There is exactly one gameplay simulation, and it lives in native code.

- `app/src/main/cpp/native.cpp:22`: `ramen::Session session;` is a
  file-scope static. It survives activity recreation inside one process;
  only a process kill destroys it.
- `native.cpp:24`: `ramen::Arena& arena=session.arena;` is the opening
  arena. The frame function draws from this session and nothing else.
- `native.cpp` `GameActivity_frame`: locks `arenaMutex`, copies the
  40-float input packet into `ramen::Input[4]`, steps the session at
  most 6 ticks per frame, then draws. One session, one step loop, one
  draw.
- No second simulation exists anywhere in the tree for phone, monitor,
  or receiver. A future casting path must capture from this same frame
  function; it must not simulate.

As built:

```text
                  RAMEN TIME
                       |
                       v
               NATIVE GAME ENGINE (ramen::Session, native.cpp:22)
                       |
                       v
                GAME STATE / FRAME (GameActivity_frame, 55-float snapshot)
                       |
                       v
       LOCAL DISPLAY ONLY
            |
       ANDROID WINDOW (GLSurfaceView, GameActivity.java:380)
            |
       OPENGL ES 3 (direct rendering, no FBO)
            |
       PHONE (only display ever exercised)
```

The OPTIONAL CAST branch of the directive's diagram does not exist.
No capture, encoder, transport, receiver, or pairing code is present
(see `casting.md` and `receiver-compatibility.md`).

## 2. Local display path (phone, as built)

### Activities

- Launcher: `ControllerActivity` (manifest). Controller lobby and
  diagnostics. It owns `Controllers` and passes assignments, dead zone,
  and feedback settings to `GameActivity` by Intent.
- Game: `GameActivity` (manifest: `screenOrientation="landscape"`,
  `exported="false"`). It owns the `GLSurfaceView`, the HUD, the pause
  menu, and all JNI save/restore calls.
- `MainActivity.kt` exists (`app/src/main/java/com/ramentime/game/`)
  and is declared in the manifest (`exported="false"`). The native
  `MainActivity_*` JNI entry points are the shared implementation that
  the `GameActivity_*` entry points delegate to. The launcher never
  starts MainActivity directly.

### Renderer

- `GameActivity.java:380`: `GLSurfaceView`, EGL context client version
  3, `setRenderer(this)`.
- `GameActivity.java:721`: `onSurfaceChanged` calls the native
  `resize(w, h)`.
- `native.cpp:323,342`: resize sets `glViewport(0, 0, w, h)` and the
  file-scope `aspect = w / h`. Direct rendering at the surface size.
  There is no framebuffer object and no internal render resolution
  (Part VII NOT_STARTED).
- `native.cpp:303`: `initialize()` builds the shader program, the box
  batch VAO/VBO, and the rain VAO/VBO. It runs on every surface
  creation, so GL context loss is handled by rebuilding resources.
  Previous-context resources are reclaimed with their EGL context.
- The renderer is a parameterized oblique projection, not a 3D view
  matrix (`gameplay/camera.h`). `box()` consumes a `CameraFrame`
  (pan, tilt, offset, zoom). The gameplay frame is pan 0, tilt
  .8/.55, offset -1.6, zoom 1.
- `native.cpp` frame function: wide floor and backdrop boxes sized
  from `visibleHalfWidth(aspect, zoom)` fill the side space on wide
  screens (Pixel feedback Batch 2). The scene draws over them.

### What the frame function draws, in order

Map schematic (if open) > fortune > district exploration > opening >
ramen counter > market hall / opening arena. The arena branch draws
only `session.arena`, the OPENING arena. A live regional fight runs
in `session.regional` and has no draw path here. See defect D3 in
`baseline-audit.md`.

### Snapshot (Java HUD source)

`GameActivity_frame` writes 55 floats. Per player (10 each): position,
eggs, HP, events, connected, charge, cancel, interact, revive
progress. Shared slots: [40] targetHealth, [42] boss state, [43] boss
attack (Java clamps to 0..18), [44] phase, [45] scene status, [46]
opening stage, [50] counter state. The HUD text is assembled from
these floats plus JNI strings (`worldText`, `progressText`,
`restaurantText`, `cinematicText`, and others). There is no free
snapshot slot for a regional boss name; a regional header needs a
small JNI string getter (planned in the M1 presentation follow-up).

## 3. Projection fairness (verified by code, not by device)

- `gameplay/camera.h`: `visibleHalfWidth(aspect, zoom)` is
  `max(6.4, 9/aspect) / max(0.5, zoom) * aspect`. Its minimum is 9
  world units of half-width. The arena is 14 wide (half-width 7).
- `native.cpp:72`: `halfZ = max(6.4, 9/aspect) / zoom`. Vertical
  half-extent is 6.4 for every aspect at or wider than 1.406, and
  grows for narrower aspects.
- Consequence: the full arena is visible at every aspect ratio. A
  wider window shows more environment at the sides, never more
  gameplay information. A narrower window cannot hide a boss hazard.
  Fairness holds by construction. Device verification across real
  aspect ratios is still owed (DM-07, tests DISP-02/03).
- The camera does not follow the boss or players in ordinary combat
  (gameplay frame only; cinematic frames move it). That is a known
  gap from the Ramen Time gaps rundown, not a Big Screen defect.

## 4. Fixed timestep and resize stalls

- `GameActivity.java:761-762`: `accumulator += min(0.1, dt)`,
  `steps = min(6, accumulator * 60)`. A long stall (for example a
  window resize) cannot produce a catch-up burst: at most 6 ticks
  per frame, at most 0.1 s of accumulated time.
- `last` and `accumulator` reset to 0 on resume and when the running
  state toggles (`updateRendering`, `onResume`, `onSurfaceCreated`).
- While paused or unfocused the surface uses
  `RENDERMODE_WHEN_DIRTY`, so `session.step` is not called.

## 5. Session restore across activity recreation

Two independent layers:

1. Native statics. The `Session` object survives activity recreation
   inside one process (the `.so` stays loaded). Only a process kill
   destroys it.
2. Bundle plus SharedPreferences. `GameActivity.onSaveInstanceState`
   saves about 40 records (progress, levels, loadouts, mastery, clock,
   world, boss, domain, fight, opening, meal, story, cat, weather,
   winter, fortune, chats, quests, hospital, plus paused, touchPlayer,
   controller assignments, and feedback settings). `onCreate` restores
   Bundle-first, then a Base64 SharedPreferences fallback per record.
   `onSurfaceCreated` re-runs `initialize()` and restores every record
   with per-record rejection logging ("record rejected; using safe
   defaults"). Rejected records keep safe defaults; they never crash
   the restore.

What is NOT covered: a live regional fight has no save/restore record
(defect D4). The boss record persists boss PROGRESS (defeated, seals),
not a live encounter.

## 6. Controller model

- `Controllers.java`: identity is VID:PID:descriptor. Disconnect
  reserves the identity; nothing auto-reassigns a slot. Reclaim is
  explicit and identity-checked. Assignments survive recreation via
  Bundle and Intent extras.
- `Controllers.key` / `motion` accept gamepad and joystick sources
  only. Keyboard and mouse events are not handled (defect D5).
- `GameActivity.dispatchKeyEvent`: Confirm (Cross) sets interact,
  Charge (R2) sets charge, Throw (R1), Dodge (Circle), Collect
  (Square), Pause (Start), Map (Button 1). The "Guard" binding (L1)
  opens the soy menu and the "Soy sauce" binding (Triangle) opens
  exploration; the names are crossed against the bindings, the
  behavior matches the HUD hint, and saved rebind preferences forbid
  renaming (defect D6). The native `Input` struct
  (`gameplay/arena.h:14`) has no guard field.
- Focus loss cancels controls, stops all feedback, and clears input
  (`cancelControls`, `onWindowFocusChanged`). Disconnect stops that
  player's feedback and marks the slot reserved.
- Verified on device: two DualSense controllers enumerated (Android
  device IDs 14 and 15, VID/PID 054c:0ce6), standard rumble
  owner-confirmed on both. Adaptive triggers failed
  (SET_REPORT -1/48; no forced HID claim attempted). Three and four
  controller behavior is untested; only two physical controllers are
  available.

## 7. HUD and menus (phone, as built)

- HUD: one `TextView`, fixed 16sp, semi-transparent black background,
  inside a `ScrollView` overlaid on the `GLSurfaceView` in a
  `FrameLayout`. Text refresh is throttled (dirty flag or every 10th
  frame).
- Touch action bar: a `HorizontalScrollView` of buttons (movement,
  restart, pickup, interact, skip, market, counter, rest, soy,
  builder, cat, explore, canal moment, NPC chat, music, profile,
  pause, menu entries, controllers). It hides once any controller is
  assigned and reappears when paused or unassigned.
- Pause menu: 8 entries (Resume, Character, Bowl Builder, Quest
  Journal, World Map, Settings, Controller Options, Return to Main
  Menu). Controller-navigable (D-pad move, Cross select, Circle
  back). The Settings panel contains only the Reduced motion toggle.
  There is no display settings panel (defect D8).
- Touch fallback: right half of the surface fires, left half moves.
  Coordinates use the view's own width and height (correct).

## 8. Audio (as built)

- `MusicController` implements `AudioManager.OnAudioFocusChangeListener`
  and `CuePlayer` plays chat cues and the slurp cue. There is no game
  sound-effects engine and no audio capture path. Casting audio has no
  source to capture from yet (Part XX NOT_STARTED).

## 9. Profiling and measurement (as built)

- `gameplay/profiler.h`: diagnostic-only, PROFILE off by default, no
  save record, no gameplay feedback. GPU rendering, thermal, and TPU
  report UNAVAILABLE (no backend); they are never fabricated as
  zeros. Memory is JVM used heap only, not RSS, native, or GPU.
- `FrameTiming.java`: bounded 600-element windows of callback
  intervals and JNI submission spans, nearest-rank percentiles. The
  class doc states it is not GPU completion or display-present timing.
- The 30 FPS sustained target is unverified on every display. The
  only device numbers are the 2026-11-07 smoke test (10 retained
  600-callback windows, callback 59.97-60.01 Hz, JNI submission p50
  about 15.2 ms) and those are callback cadence, not presented FPS.
  See `performance.md`.

## 10. Manifest and build (as built)

- `app/build.gradle.kts`: compileSdk 37, minSdk 29, targetSdk 37.
- Manifest: `VIBRATE` is the only permission. No INTERNET, no
  RECORD_AUDIO, no FOREGROUND_SERVICE, no POST_NOTIFICATIONS.
- `GameActivity` declares `screenOrientation="landscape"` and nothing
  else: no `configChanges`, no `resizeableActivity`, no multi-window
  or picture-in-picture attributes. At targetSdk 37 the app is
  resizeable by default, but no desktop behavior has ever been
  exercised or declared deliberately.
- `docs/controllers.md` has one invalid UTF-8 byte at index 5644
  (file hygiene, defect D12).

## 11. Milestone readiness map

| Milestone | State after DM-01 | What blocks it |
|---|---|---|
| DM-01 Baseline | HOST_TESTED (this audit) | Nothing; done |
| DM-02 Window metrics | NOT_STARTED | Defects D1, D2 |
| DM-03 Desktop resizing | NOT_STARTED | DM-02; device (monitor) |
| DM-04 Display transitions | NOT_STARTED | Defects D3, D4; device |
| DM-05 Responsive HUD | NOT_STARTED | Defects D3, D7, D11; device |
| DM-06 Render scaling | NOT_STARTED | Defect D10; device measurement |
| DM-07 Controller validation | NOT_STARTED | Device (monitor + 2 controllers) |
| DM-08 System casting | NOT_STARTED | Defect D9; device |
| DM-09 Capture prototype | NOT_STARTED | Defect D9; device consent flow |
| DM-10 Hardware encoding | NOT_STARTED | Defect D9; device |
| DM-11 Receiver | NOT_STARTED | Defect D9; receiver hardware |
| DM-12 Pairing | NOT_STARTED | DM-11; device |
| DM-13 Audio | NOT_STARTED | DM-09; audio capture path |
| DM-14 Casting UI | NOT_STARTED | DM-08..DM-13; device |
| DM-15 Performance | NOT_STARTED | Device measurement on each display |
| DM-16 Stress testing | NOT_STARTED | DM-02..DM-14 |
| DM-17 Polish | NOT_STARTED | Playtests on monitor and receiver |

DM-02 onward is Java and Android-platform work that cannot be
compiled or verified on this VM. Every acceptance test DISP-01..15
needs the Pixel, and DISP-02..15 also need a monitor, a receiver, or
both. Device validation is Boss's hand throughout.
