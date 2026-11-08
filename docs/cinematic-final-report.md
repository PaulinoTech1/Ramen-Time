# Cinematic Combat and Visual Overhaul: Final Report (M20)

Branch: `codex/attribute-points-bowl-builder`. Head at report time:
`f036fb6a` (Cinematic M17). Final regression: **61/61 green**,
`HOST_BENCH_CHECKSUM=2740`. All verification is host-side (g++ 13.3 on
this VM); every JNI/Java and GL renderer wiring is UNVERIFIED on device
until Boss builds on Windows and playtests on the Pixel.

## What was built

### QTE foundation (M2) and the Fourth Egg (M3)

`gameplay/qte.h` is the runner: a state machine
(Inactive, CinematicStart, CameraTransition, PromptPreparation,
AwaitingInput, ResultAnimation, NextSequenceOrFinish, ReturnToGameplay)
with the fairness rules the directive orders. The prompt is visible
BEFORE the deadline starts (PromptPreparation, 15 ticks, the deadline
not running); deadlines are simulation-time, never frame counts; windows
are bounded 39–120 ticks (never below 39/0.65 s); a button held from
before the prompt never counts (fresh-edge detection from the
previous-tick levels); a wrong mapped action fails that player
immediately; a disconnected target suspends the deadline (600-tick
timeout, then a non-lethal failure the caller must treat as such);
pause freezes the timers; damage is applied exactly once by the caller,
never by the QTE; a QTE always terminates (no softlocks). Group prompts
resolve each present player independently; targeted prompts resolve
only the target; a rescue prompt (M4) runs only after a targeted
prompt failed, only with a named rescuer, never after a disconnect
timeout, never for a group failure, and a successful rescue MITIGATES
the failure without erasing it (`anyFailure` stays true).

`gameplay/cinematic.h` is the data-driven registry: 9 defs, 4 camera
timelines. The Fourth Egg (opening entrance, group Dodge 60, nonlethal,
20 damage floored at 1 HP) hooks the entrance at tick 135 with the
prelude skipped (the entrance IS the prelude) and the entrance clock
frozen while the QTE runs.

### Cinematic camera (M5)

`gameplay/camera.h`: the renderer has no 3D view matrix, so the camera
is the oblique projection parameterized as a `CameraFrame` (pan, tilt,
offset, zoom) whose gameplay value reproduces the current constants
exactly. A cinematic plays its full timeline however long the player
takes (CinematicStart covers progress 0–0.25, CameraTransition
0.25–0.5, the prompts share 0.5–1.0 evenly). A 30-tick smooth return
to gameplay follows every cinematic. Reduced motion pins the camera
and clears shake (the `v1.reducedMotion` preference, toggled in the
M11 Settings panel). Shake is deterministic (LCG) and bounded.

### Procedural mesh pipeline and models (M6–M10)

`gameplay/mesh.h`: box/sphere/cylinder/cone builders, transforms,
merge, bounds, `Model` (parts with a material colour). `native.cpp`
`drawMesh`/`drawModel` project through the current camera frame and
flush in 1024-vertex chunks (stub-harness-verified for syntax and
chunking only; GL behaviour UNVERIFIED on device).
`gameplay/models.h`: player models (spherical head, walk bob, status
parts, health bar, player-number markers) and the Golden Chicken model
(phase colours, Phoenix flames, self-stunned stars, telegraph wind-up
wings +0.3 / head dip −0.15, Poltriumph does not flap).
`gameplay/environment.h`: the market hall (floor, wet sheen, 24
checker tiles, back wall, four stalls) and the counter (body, menu,
diners, fullness, trays), both wired into native.cpp.
Lighting (M10): a directional light with ambient in mesh.h
(`shade = 0.6 + 0.4 * max(0, dot(normal, toLight))`); the six box
faces land within 0.1 of the old fixed shades, curved surfaces shade
smoothly. Only mesh-drawn geometry is lit; `box()` calls keep the old
fixed shades.

### Pause menu (M11) and world map (M12–M14)

`gameplay/pause_menu.h`: 8 functional entries (Resume, Character,
Bowl Builder, Quest Journal, World Map, Settings, Controller Options,
Return to Main Menu). The Character sheet shows level/XP/points/
attributes/bowl/ingredients/techniques with mastery tiers; the Quest
Journal shows all 24 quests with status and ending. Settings holds
only reduced motion; Controller Options shows the mapping and opens
the controller lobby (rebinding stays there).
`gameplay/world_map.h`: a single-owner map (only the opener can close
it) over the 7-area graph, BFS routes with walk (2.4 u/s) and scooter
(4.8 u/s) times, and discovery rules (unvisited areas hide their
names, undiscovered bosses hide entirely, Susano hides until
discovered). No fast travel. `native.cpp` draws a schematic map
(visited blue, unvisited dark, white player marker, gold destination,
green/red boss markers). The Map action is BUTTON_1.

### Phase-transition cinematics (M15–M16)

When the Golden Chicken's health hits zero in phase 1 or 2, the
Session starts the phase cinematic BEFORE the Arena transitions and
freezes the Arena until the QTE resolves. The QTE gates the
transition ring (radius 3.0, damage 25, one tick, via the Arena's
ordinary boss-damage path); it does not duplicate it. The outcome is
a ring-dodge mask on the Golden Chicken (`ringDodgeMask`, spent the
tick after the ring fires; `beginTransition` deliberately does not
clear it). Phoenix (group): every present player must succeed BOTH
prompts (Dodge 72, Confirm 57) to dodge the ring. Poltriumph
(targeted): only the ricochet target (the nearest living player) can
dodge the ring, by succeeding the Dodge prompt or by being rescued
after failing it; the other players take the ring normally. A new
QTE record, `everFailed[i]`, tracks per-player failure across the
whole sequence (results[] alone only holds the last prompt). The ring
shake fires once on the ring tick. No cinematic runs in a legacy
single-phase fixture.

### Regional entrance cinematics (M17)

Six intro defs (one per playable regional boss, group Dodge 60,
nonlethal, on the shared `regional_reveal` timeline), looked up by
boss via `regionalIntroDef(BossId)`. The encounter is frozen until
the intro resolves; failure is 20 damage floored at 1 HP per failing
player, with a camera shake; the intro runs once per fight. Registry
validation now requires the def's `bossId` to be a valid boss registry
id (not just `golden_chicken`), and `regional_entrance` defs must be
nonlethal. The GameActivity combat HUD now appends `cinematicText()`,
which also fixes the M15/M16 phase cinematics: the combat HUD branch
previously had no cinematic text, so the phase prompts were invisible
on device.

## Verification

Final regression: 61/61 green, `HOST_BENCH_CHECKSUM=2740`
(the checksum baseline set when the 7-area world landed; it has not
moved since). Cinematic-suite check counts:

| suite | checks |
|---|---|
| qte | 101 |
| cinematic | 38 |
| fourth_egg | 35 |
| camera | 19 |
| mesh | 28 |
| models | 32 |
| environment | 37 |
| pause_menu | 17 |
| world_map | 30 |
| phase_cinematic | 69 |
| regional_cinematic | 57 |

Host verification covers the C++ game logic (QTE state machine,
cinematic hooks, ring exemption, intro outcomes, camera frames,
mesh/model/environment builders, map routes and discovery). It does
NOT cover: the Android build (no JDK/Gradle/SDK/NDK on this VM),
any JNI/Java behaviour, any GL rendering behaviour, controller input
on the Pixel, or sustained 30 FPS on device. Those are Boss's hand
(M19).

## Gaps and known issues (honest list)

- APK build and ALL device verification outstanding (M19, Boss's hand).
  The Fourth Egg HUD, the reduced-motion path, the pause menu, the map,
  and the combat-HUD cinematic text are host-checked by signature/name
  cross-check only.
- The cinematic camera does not follow the boss or players during
  ordinary combat (a fixed gameplay frame outside cinematics).
- `drawDistrict` is still drawn with `box()` calls (the environment.h
  model pattern is the one to follow for a future conversion).
- `drawEggScatter` does not use the M5 camera frame (its projection
  math is hardcoded).
- Guard (L1) is not forwarded to the native `Input` struct, so
  HoldRelease QTEs use the charge (R2) hold input instead.
- Regional fights have no dedicated render code or HUD: native.cpp
  still draws the main arena during a regional fight, and regional
  bosses have no render code of their own. The fights are host-verified
  logically, not visually playable-verified.
- Regional fights have no teammate revive (a downed player stays down).
- Technocopia has no dedicated research-floor prop/NPC rendering pass
  and no in-game modal driving the pH/ratio mini-games or quest stage
  advances (host-side game logic only).
- `docs/progression-report.md` still contains a stale "Domain
  Expansion LOCKED" line (predates the Susano directive and the lock
  lift); not yet corrected.

## Blocked and deferred

- **M18 (Susano framework): BLOCKED.** The directive orders Susano
  cinematic defs only when the corresponding boss stages exist, and no
  Susano stage exists yet. The framework is ready (the registry
  supports five-prompt sequences, proven by qte_tests; validation now
  accepts any boss registry id, including `susano_chicken`). The
  Susano boss-stage work is the hourly cron's line (Susano roadmap
  M7+). When the stages land, M18 is data (five defs, one per stage),
  not a new runner.
- **M19 (device work): Boss's hand.** Windows build
  (`.\gradlew.bat:app:assembleDebug`), install on the Pixel without
  clearing data, verify startup/JNI/controller/rumble, run save tests
  A–F. Boss deferred this to his later hand.
- **M20 (this report): DONE.** The buildable Cinematic work (M1–M17)
  is complete and green at 61/61.
