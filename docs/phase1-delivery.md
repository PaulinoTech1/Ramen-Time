# Phase I combat prototype - 2026-11-07

## Assessment

High confidence: first Phase I prototype compiles, installs and renders on Pixel 10 Pro XL through the working SDK/NDK bootstrap. Live inspection showed both player states, boss approach/recovery, and independent damage: P1 HP100 while P2 HP66, then HP32 in the screenshot. This is observed combat output, not a full successful fight or an exhaustive four-controller test.

The owner previously accepted independent movement/aiming, dodge/charge update and practice-target defeat. Those controls remain. Full Phase I acceptance, sustained performance and solo/co-op victory are not yet measured. This is a prototype of Phase I, not the three-phase opening or final game.

## Contract and assumptions

Goal: a moving boss using deterministic attack selection and explicit approach -> telegraph -> execution -> recovery states, with real player damage and dodge protection. Non-goals: Phase II/III, restaurant dialogue, progression, final ending, Domain unlock, full animation/audio or production art.

| Assumption | Status | Impact / validation |
|---|---|---|
| Warnings are readable and timings fair on two-controller hardware | Geometry and timing tests passed; user playtest pending | Tune after observing avoidance with actual controls |
| Egg aiming in XZ plane is adequate for the prototype | Existing control playtest accepted | Flight height is visual; eggs can still hit elevated boss; real 3D hit volumes deferred |
| Renewable pads support a full fight without upgrades | Replenishment regression passed | Full combat victory/replenishment playtest remains pending |

No hidden health floor, armor gate, forced death or Domain grant. Boss HP is 600 regardless of player count. Normal eggs deal 10 damage; maximum charged eggs deal 30. Finishing egg resolves before that tick's boss damage and cancels boss hazards. This establishes consistent damage/cleanup behavior; it does not establish that a human has completed this new encounter.

## Mechanics

The GoldenChicken state machine has seeded attack and active-target selection; approach moves toward the nearest active player. Damage is not randomized. Players receive bounded, once-per-attack damage. No overlapping boss attacks: the electric projectile is removed before recovery, with 90 recovery ticks and 90 approach ticks before the next warning. Initial approach is 120 ticks.

| Attack | Warning | Hazard / damage | Base counterplay |
|---|---|---|---|
| Cluck | 72 ticks / 1.2s, outlined 3-unit ring | One impact, 34 damage | Leave ring or dodge at impact; three hits kill a 100HP player |
| Fire | 72 ticks / 1.2s, two cone boundary lines | 5-unit, ~34.5 degree half-angle cone; 30 active ticks; 25 damage once | Leave locked cone before/during execution; a short dodge alone does not grant immunity for the whole fire duration |
| Electric egg | 72 ticks / 1.2s, dotted direction path | One traveling projectile, 6 units/s, radius0.6, up to90 ticks; swept collision; 22 damage | Sidestep visible path or dodge past the projectile |
| Golden Dive | 90 ticks / 1.5s, ring and cross | Locked, clamped destination; 30-tick visual descent; radius1.6 impact, 40 damage | Leave cross/ring or dodge on landing |

Direction/destination locks at warning start. Shapes and explicit HUD instructions differentiate attacks beyond color. Sound cues and complete animation are absent. Flight currently consists of the dive's elevated hover/descent, not a complete independent flight/reposition ability. Fire/electric effects use primitives, not finished VFX.

Dodge protects for its existing burst steps. Taking damage cancels charge/actions. Dead players cannot move, throw or remain valid boss targets. Controller loss freezes the affected player's controls without assigning their slot elsewhere. If no connected living players remain, the boss stops progressing; living disconnected teammates can reconnect. All present players at0HP produces TEAM DOWN, with explicit Restart Fight. No automatic revival or co-op rescue system yet.

The boss can be damaged throughout warning, execution and recovery. Phase I defeat displays a prototype defeat message and collapse; no campaign completion, final chicken death, later phase or Domain unlock is inferred. Restart Fight resets this prototype.

## Changes

Created `gameplay/bosses/golden_chicken.h`, `tests/boss_tests.cpp`, `tests/run-boss.cmd`.

Modified `gameplay/arena.h` (optional combat mode, player damage, dodge immunity, moving-boss hit target and cleanup), `app/src/main/cpp/native.cpp` (combat mode, boss pose/markers/projectile, down-player display, output snapshot), `GameActivity.java` (HP/stage/avoidance HUD, damage feedback, team state), `ControllerActivity.java` (Start above diagnostics details), `CMakeLists.txt` (host boss target), documentation and debug artifacts.

Practice regression remains available via default `Arena(false)` in host tests. Active native game uses `Arena(true)`. JNI input remains36 floats; output is now42: existing38 plus boss state, attack, remaining state ticks, outcome (0 combat,1 Phase I defeated,2 team down). Gameplay remains renderer-independent.

Prior accepted controls APK retained at `artifacts/ramen-time-controls-debug.apk`. Current build: `artifacts/ramen-time-phase1-debug.apk`; `ramen-time-arena-debug.apk` also points to the current build. Same debug application ID com.ramentime.controllers.

## Verification

PASS: `cmd /c tests\run-boss.cmd` (/W4 /WX). Attack geometry including outside-ring/cone/path positions; three-cluck lethality; independent player damage; dodge protection; one hit per fire attack; dead-player movement lock; 15000-step seed repeatability and all-four-attack selection; marker bounds; defeat hazard cleanup; finishing egg prevents same-tick retaliatory damage. Tests construct isolated states for reproducibility; they are not end-to-end human victory proof. See phase1-tests.log.

PASS: `cmd /c tests\run-arena.cmd` retained movement/inventory/charge/dodge/cancellation/pooling/replenishment regression checks. See phase1-regression.log.

PASS: `powershell -File tools/build-controller-diagnostics.ps1 -IncludeNative`, native warnings-as-errors, Java compile, APK signature verification (phase1-build.log); ADB install (phase1-install.log), launch (phase1-launch.log). Known Java inset deprecation and JDK25 signer native-access warnings remain visible. Full Gradle/CMake build is still unresolved; no compiler check was bypassed.

PASS, limited device smoke: two player records in live combat, separate health values and boss movement/recovery, scene screenshot inspected (phase1-live-ui.xml, phase1-live.png). Final minor down-label/lobby patch compiled/installed and native HUD42-field integration rendered (phase1-final-ui.xml). Do not label every attack's graphics, every damage event or new physical dodge timing as hardware-verified solely from these snapshots.

NOT TESTED: complete victory in this new fight; each physical attack counter on each controller; sustained30FPS, latency, energy, thermal behavior, leak tests, four-controller fight, external display, process-death save recovery. No balance/availability/performance claim is made.

## Residual work

Placeholder market geometry has no solid counter/table collision or player-vs-player collision; it is not cover. No full animation, audio, injury flash, stamina, guard, soy modifiers, independent flight attacks, Phase II/III, poison, grabbing, save/load or secret ending. Readability and fairness require owner playtest before marking Phase I complete.

Next: fight on both controllers, verify each warning/counter, confirm damage and restart/defeat behavior, then refine Phase I movement/VFX and collisions before Phoenix Flower. Preserve the previous controls APK for regression comparison.
