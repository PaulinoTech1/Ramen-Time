# Dodge and charge controls - 2026-11-07

Owner confirmed both controllers' movement and aiming work independently. This is owner-observed hardware evidence for the preceding arena, not a measured latency or rumble-isolation result. Four-slot capacity remains; two physical controllers are the validation target.

## Implemented contract

- Circle / configured Dodge: movement-direction burst, or facing direction when stick neutral. Speed 10 world units/s, about 0.18 seconds (11 fixed simulation steps), 0.65-second cooldown subject to fixed-step rounding. Arena bounds still apply. This is movement only; no damage-immunity or boss-counterplay claim exists yet.
- Hold R2 / configured Charge, release to throw. Full charge is exactly 60 simulation ticks (one simulation second). Charge holds at 100%; release consumes one egg if the pool and cooldown permit it. Damage is 10 + floor(chargeTicks/3), from 10 to 30; projectile speed is 12 + 6*(chargeTicks/60), from 12 to 18 units/s. These are practice-arena tuning values, not final boss balance. R1 remains a ten-damage quick throw and does not discharge an active R2 charge.
- Dodging cancels charging without consuming an egg. Disconnect/focus loss/pause cancels pending throws, charging and dodge movement. R2 must return to neutral after cancellation before charging again. Empty inventory or full projectile pool cannot consume nonexistent ammunition.
- Analog R2 uses reported RTRIGGER, then GAS capability; digital Charge is the fallback when no relevant analog range is reported or the button action is remapped. Hysteresis: press >=0.2, neutral <=0.1, retain state between. This is normal trigger input, not adaptive resistance.
- HUD shows charge percentage and dodge readiness. The renderer shows charge bar and dodge trail. Bounded, settings-aware feedback events route to the acting player; physical new-event output/isolation still requires player confirmation.
- Options pauses/resumes. While paused: Cross resumes, Square restarts practice, Circle returns to controller diagnostics (configured action mappings apply). Touch buttons offer Restart Practice, Pause/Resume and Controllers. Restart clears arena state/projectiles and respawns assigned players while retaining assignments/settings. Existing touch movement/quick throw only applies when P1 has no controller assignment.

## Changes

`gameplay/arena.h`, `tests/arena_tests.cpp`, `app/src/main/cpp/native.cpp`, and controller Java files `GameActivity.java`, `Controllers.java`, `Feedback.java`, `AndroidFeedback.java`. Current debug APK updated at `artifacts/ramen-time-arena-debug.apk`. Documentation updated in README, handoff, architecture, controller report and known issues.

Wire contract: input is four players x nine floats (move X/Z, aim X/Z, quick throw edge, connected, dodge edge, charge held, cancel edge). Native output is four x nine floats (position X/Z, eggs, health, events, connected, charge fraction, dodge cooldown, remaining dodge), then target HP and tick counter: 38 floats. One JNI frame call, fixed 60Hz simulation, one shared renderer. Cancellation is processed even on zero-step paused frames. Quick/dodge edges apply only to the first step in a batch. Resume resets timing so suspension does not create a catchup burst. Accessibility settings also survive Activity state restoration; native session persistence is still absent.

## Verification

PASS: `cmd /c tests\run-arena.cmd` with MSVC /W4 /WX. Existing tests retained. Added dodge direction/cooldown/cancellation, full charge at exactly 60 ticks, no ammo consumed while holding, release damage 30, independent other-player inventory, cancel-without-shot, reconnect-without-shot, and cancellation winning over a simultaneous dodge. Evidence: `controls-host-tests.log`.

PASS: native/Java SDK bootstrap compile, APK signature verification, install and launcher start. `controls-sdk-build.log`, `controls-install.log`, `controls-launch.log`. Existing Java deprecated-inset notes and JDK25 signing native-access warnings remain visible. Full Gradle/CMake build still unresolved; no checks bypassed.

PASS: physical Pixel scene renders the expanded HUD and three practice buttons. ADB-generated touch smoke test damaged target HP100->90 (`controls-hit-ui.xml`). Pause displayed the correct menu (`controls-paused-ui.xml`); restart restored target HP100 and replenishing player (`controls-reset-ui.xml`). Screenshot inspected: `controls-scene.png`. These UI touch tests do not prove Circle/R2 physical mappings or resistance.

NOT TESTED: physical Circle/R2 hold/release on either controller, new-action per-controller rumble isolation, simultaneous charged throws, physical unplug while holding R2, performance/latency, four physical controllers. Owner's earlier movement/aim confirmation does not certify these additions. Final small touch-gating correction was compiled and installed; the same unchanged native implementation passed the listed scene smoke test before that correction.

Known limits: no player collision, boss attacks, poison, guard or invulnerability, camera orbit, save restoration or adaptive trigger resistance. Charge and dodge logic are testable foundations for Phase I, not a completed fight. Current build remains an offline debug prototype.

Build: `powershell -File tools/build-controller-diagnostics.ps1 -IncludeNative`. Install the artifact with `adb install -r artifacts/ramen-time-arena-debug.apk`. Build output is under .tools/diagnostics and is copied to the artifact only after successful compilation/signing.

Next: both controllers join again, verify Circle direction/cooldown and R2 meter/hold/release separately and together, then add Phase I attack telegraphs and dodge/damage counterplay tests.

## Owner playtest result

Owner reports: "it worked and the chick was defeated." This confirms owner acceptance of the controls update in a live playtest and defeat of the practice target. Exact per-controller inputs, simultaneous actions, latency, disconnect cases and haptic isolation were not separately reported; do not promote this to a complete hardware test matrix. The target has no boss AI, so this is not evidence that the designed Golden Chicken opening encounter or any Phase I attack is implemented/defeatable. No campaign completion or Domain unlock occurred.

Next milestone: Phase I combat, starting with deterministic readable telegraph/execution/recovery states and dodge/damage counterplay tests. Preserve the accepted controls and four-slot capacity.
