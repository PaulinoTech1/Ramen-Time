Current status: read the final session update below and session-delivery.md. Earlier capture tables are historical and do not describe the current installed build.

# Controller diagnostic delivery

## Assessment

High confidence: the standalone diagnostic APK compiled, was signed and verified, installed on the physical Pixel 10 Pro XL (Android 17), and launched with `am start -W` reporting `Status: ok`. No physical gamepads were detected in the captured input inventory. USB dump reported host_connected=false at capture. The phone was connected to the development computer; four-controller hub topology was not available for verification.

The screen was initially accessible to UI automation. A later capture encountered the phone's lockscreen/dozing state. No unlock credentials or security settings were changed. `controller-screen.png` reflects that later blocked visual check, not successful game UI rendering.

## Implemented

- Dedicated `controller-diagnostics` Java Android module, requiring no NDK, CMake or native-library load. Main app manifest also routes its launcher to diagnostics.
- InputManager listener, actual gamepad filtering, device IDs, names, VID/PID, descriptors, motion ranges, normalized axes and raw key/scancode readouts.
- Four slots, Cross/BUTTON_A provisional join, excess-controller rejection, disconnected identity reservation, explicit release/reclaim, automatic identity match on join only when not known ambiguous. Configuration recreation saves assignment identities. No USB port order is used.
- Button-action remapping stored in app preferences; adjustable stick dead zone. Defaults are hypotheses, not verified DualSense mappings. Right-stick/trigger action remapping and gameplay consumption remain follow-up work; all reported axes are displayed for calibration.
- `Feedback` gameplay event interface with Android-only implementation. Selects an accessible vibrator from the assigned InputDevice's VibratorManager on API 31+, legacy device vibrator otherwise. Never retrieves phone vibration service. One exposed channel is sufficient; no dual-motor claim.
- Fifteen bounded event patterns, per-player enable/intensity, global enable/intensity, reduced mode, individual test/stop and stop-all. No repeating effects. Fixed-amplitude devices scale on-duration rather than claiming amplitude control. API acceptance remains explicitly UNVERIFIED physical output.
- Focus/pause cancels feedback and clears input; no busy-wait threads; UI refresh coalesced at 10 Hz. Haptic requests run on UI thread, outside native rendering.

START GAME / INPUT SESSION currently arms diagnostics only. It does not start a four-player world. No new poison/grabbing/combat/progression mechanics were added.

## Assumptions and limits

| Assumption | Status | Impact / validation |
|---|---|---|
| Android reports distinguishable controller descriptors | Unverified with four identical pads | Ambiguous identities require explicit reclaim; test unplug/replug and hub relocation |
| Standard controller vibrator produces physical output | Unverified | Capability and request success do not prove vibration; test each controller independently |
| VID/PID match means wired controller | Insufficient evidence | UI says USB candidate, not USB verified; verify actual cables/topology |

Firmware, controllers and hub models are unknown. Audio output routing and display mode are untested. No audio engine exists yet. Advanced audio-based DualSense haptics and adaptive triggers are not implemented or demonstrated. No input/haptic latency, CPU overhead or frame-time measurements were collected. APK launch timing is not controller latency.

## Acceptance tests

| Test | Result | Reason |
|---|---|---|
| A: one controller | BLOCKED | No physical gamepad available in capture |
| B: two independent | BLOCKED | Same |
| C: three independent | BLOCKED | Same |
| D: four independent | BLOCKED | Same |
| E: four simultaneous movement | BLOCKED | Same; native four-player movement not integrated |
| F: disconnect isolation | BLOCKED | Requires controllers |
| G: physical reconnect/reclaim | BLOCKED | Host assignment logic passed; hardware not tested |
| H: Player 2 rumble isolation | BLOCKED | Requires multiple vibration-capable controllers and human observation |
| I: distinct simultaneous rumble | BLOCKED | Same |
| J: controller without vibration | BLOCKED | No controller to exercise input with vibration unavailable; no-device launch passed |
| K: controllers with external display | BLOCKED | Exact hub/display topology absent |
| L: extended leak test | NOT TESTED | No extended session executed |

## Build and test evidence

- `docs/controller-build.log`: Gradle attempt FAILED before project evaluation loading native-platform.dll. No claim of Gradle build success.
- `tools/build-controller-diagnostics.ps1`: SDK-only debug build using JDK 25 javac `--release 17`, jar, SDK build-tools 36.0.0 d8/aapt2/zipalign/apksigner and API 37 android.jar. Signature verified (v3). Warnings about JDK native-access restrictions were emitted by apksigner; not suppressed. Initial Java encoding errors were corrected to UTF-8 without BOM before the successful build.
- `docs/controller-sdk-build.log`: successful final packaging/signature evidence.
- `docs/controller-install.log`: `adb install -r` Success.
- `docs/controller-launch.log`: final launch status. Lock screen can prevent visible interaction even when Activity launch succeeds.
- `docs/controller-assignment-tests.log`: 18 pure Java assignment checks passed; these are simulated policy checks, not A–L hardware acceptance.
- No Git repository exists, so a Git diff was unavailable. Changes were restricted to this project.

Rebuild:

```powershell
powershell -File tools/build-controller-diagnostics.ps1
adb install -r .tools/diagnostics/controller-diagnostics-debug.apk
adb shell am start -W -n com.ramentime.controllers/com.ramentime.game.controllers.ControllerActivity
```

Gradle path once fixed: `./gradlew.bat -PdiagnosticsOnly :controller-diagnostics:assembleDebug`.

Host tests (runner added Stage B, 2026-11-12; manual paths corrected, the old `tests/` path was stale):

```powershell
cmd /c tests\run-controller-registry.cmd
```

Manual equivalent:

```powershell
& "$env:JAVA_HOME/bin/javac.exe" --release 17 -d .tools/controller-tests app/src/main/java/com/ramentime/game/controllers/Assignments.java app/src/main/java/com/ramentime/game/controllers/DeviceRecord.java app/src/main/java/com/ramentime/game/controllers/ControllerRegistry.java tests/java/ControllerAssignmentsTest.java tests/java/ControllerRegistryChecks.java
& "$env:JAVA_HOME/bin/java.exe" -cp .tools/controller-tests ControllerAssignmentsTest
& "$env:JAVA_HOME/bin/java.exe" -cp .tools/controller-tests ControllerRegistryChecks
```

Debug key is generated locally under ignored `.tools/diagnostics`; not suitable for distribution. Direct SDK packaging is a documented bootstrap, not a replacement claim for the native game's Gradle/CMake build.

## USB research and decision

Android InputDevice documentation: https://developer.android.com/reference/android/view/InputDevice . It exposes device-specific vibrator management; capability detection is not a guarantee of physical feedback.

Inspected upstream RetroArch Android rumble code: https://github.com/libretro/RetroArch/blob/master/input/drivers_joypad/android_joypad.c . Its USB path uses a Java USB output method and falls back to vibrator APIs on unavailable identity/permission/transfer. It documents the distinction between Android-exposed channels and physical motors. This supports investigation, not compatibility certification for our Pixel/controller firmware. No upstream code was copied.

Raw HID backend intentionally remains unimplemented until standard vibration tests demonstrate a need. Before enabling it: review upstream licensing and current reports, verify VID/PID/firmware and exact output format, obtain Android USB authorization, avoid forced interface claims that disrupt input, bound transfers, close connections and cancel outputs on all exits. No raw USB reports or permission requests were sent in this session.

## Next gate

Reordered roadmap: 0 toolchain/device validation; 1 native launch; 2 four wired gamepads independently detected; 3 assignment and four-player movement; 4 per-controller rumble tests; 5 four-player eggs; 6 chicken prototype. Diagnostic build is now usable; native launch remains blocked by native toolchain/dependencies. Before expanding gameplay, run A–L with the exact powered hub, cables, four controllers and optional external display, recording firmware and actual mappings.

## Files changed in this delivery

Created: `controller-diagnostics/build.gradle.kts`, `controller-diagnostics/src/main/AndroidManifest.xml`, `app/src/main/java/com/ramentime/game/controllers/Assignments.java`, `Feedback.java`, `AndroidFeedback.java`, `Controllers.java`, `ControllerActivity.java`, `tests/ControllerAssignmentsTest.java`, `tools/build-controller-diagnostics.ps1`, `docs/controllers.md`, `docs/controller-input-baseline.txt`, `docs/controller-usb-baseline.txt`, `docs/controller-build.log`, `docs/controller-javac.log`, `docs/controller-sdk-build.log`, `docs/controller-assignment-tests.log`, `docs/controller-install.log`, `docs/controller-launch.log`, `docs/controller-ui.xml`, `docs/controller-screen.png`, and `artifacts/controller-diagnostics-debug.apk`.

Modified: `settings.gradle.kts`, `app/src/main/AndroidManifest.xml`, `README.md`, `docs/agent_handoff.md`. Ignored `.tools` contains compiler outputs, debug signing key and intermediate packaging files. No native gameplay implementation was changed.


## Two-controller scope update

User currently has two controllers. Immediate hardware acceptance targets two wired DualSense devices; four-slot architecture is retained. Three/four-controller tests C/D/E and four-controller variants of H/I are deferred, not required to progress with the two-player prototype. Test H/I equivalents must still verify isolation and distinct feedback between players 1 and 2.

Live follow-up: Android enumerated two DualSense gamepad devices (IDs 14 and 15), VID/PID 054c:0ce6. Kernel input records report USB bus 0x0003 for both. Model names contain "Wireless Controller" even on this wired transport. A Telink receiver also advertises gamepad/joystick capabilities and is shown as a third candidate; it is not a third DualSense. Initial unassigned-slot rendering incorrectly queried Android device -1 and displayed Virtual; fixed to show Waiting for unassigned slots. No physical button/axis mapping, independent rumble, input latency or external display result is established by enumeration. See controller-input-two-player-check.txt and controller-two-player-ui.xml.

## Live two-player join verification

UI inspection after the owner joined both controllers confirms Player 1 assigned Android device 15 and Player 2 assigned device 14, with distinct descriptors. Slots 3 and 4 remain waiting. Both assigned controllers report motion events and standard vibrator API capability. Reported joystick ranges include X/Y, Z/RZ, HAT_X/Y, LTRIGGER/RTRIGGER and BRAKE/GAS. Both observed normalized snapshots were neutral; this does not prove simultaneous or independent nonzero movement. Rumble physical output and isolation remain UNVERIFIED. Evidence: controller-two-player-joined.xml, controller-two-player-joined-details.xml, controller-player2-details.xml. Test A detection/join passes for this setup; B independent full input remains pending deliberate movement/button tests. No advanced haptics or latency result established.

Owner hardware observation: both connected controllers physically vibrate. Standard rumble output is confirmed by the owner for both devices. This does not establish advanced DualSense haptics, adaptive trigger support, exact motor control, or an executed isolation test proving other controllers remain silent.

Adaptive trigger follow-up: experimental L2/R2 screen installed and trial executed. SET_REPORT returned -1/48; non-forced HID claim denied. No adaptive resistance established and no forced detach attempted. See adaptive-triggers.md and trigger-device-log.txt. Standard rumble remains owner-confirmed; this failure does not negate it.

## Native arena integration

Lobby now starts GameActivity, transferring joined slots, dead zone and standard-feedback settings to the native scene. Four-slot simulation and 18 assignment tests passed. Physical two-controller arena movement/throw/rumble routing remains pending. See arena-delivery.md. The earlier diagnostics-only START label and missing native tooling described above are historical; current NDK and CMake are installed and SDK/NDK bootstrap APK renders on Pixel.

## Dodge/charge control update

Owner confirms both controllers' movement and aiming work independently. Circle dodge and R2 charge/release are added, with host tests and device HUD/pause/restart checks. Physical new-button mapping and feedback isolation still await testing. R2 uses standard input axes; adaptive resistance remains unverified. See controls-delivery.md.

## Current session update (2026-11-07)

Owner previously accepted two-controller movement/aim/dodge/charge and defeated the practice fixture; standard vibration physically works on both by owner observation. Current updated native arena adds hold-Cross teammate revives, flight and more ammunition; these need a physical cooperative test. Four slots remain supported in code and host tests, not four-controller hardware acceptance.

Controller preferences now persist global enabled/intensity, reduced mode, dead zone and per-player enabled/intensity settings. Disabling global rumble preserves its configured intensity. Android cold-restart UI tests verified global/reduced flags and restored the original preferences; other slider persistence and remapping remain code/compile evidence, not physical acceptance. Assignment results return from arena to lobby; return/re-entry UI worked, but newly joined-controller transfer has not been exercised physically.

Pause/focus loss cancels held interactions, charges and feedback. Paused rendering uses on-demand mode. New revive feedback is addressed to the helper and revived player independently, honoring their settings; output isolation has not been physically observed in this build.

A/B: earlier two-controller controls accepted by owner. C/D/E: NOT TESTED with three/four physical pads. F/G: NOT TESTED physical disconnect/reconnect in this build. H/I: NOT TESTED independent/simultaneous rumble isolation. J: NOT TESTED controller without accessible rumble (no-controller touch fallback launch worked). K: NOT TESTED external-display setup. L: NOT TESTED extended USB/input/haptic leak acceptance; the short Pixel smoke test cannot satisfy it. Input/haptic latency unknown. No advanced haptic/adaptive-trigger support established. See session-device-summary.md for callback timing and short memory/thermal observations.

## Twelve-device registry (Stage B, 2026-11-12)

Stage B of the Universal Android Controller Compatibility Engine (Boss spec 2026-11-12 16:33 EST; scope approved 16:47 EST). Observer-only: the registry watches device enumeration and input; it never assigns slots, never changes join/reclaim/release behavior, and GameActivity.java is untouched. Gameplay still routes only the 4 assigned slots into the unchanged 44-float JNI packet.

### Architecture

- `DeviceRecord.java`: Android-free snapshot of one detected controller. Identity fields (Android device id, name, vendor/product id, descriptor, computed identity string `vendorId:productId:descriptor`, sources, enumerated motion axes, connection status, vibration capability) plus registry-owned state (assigned slot, mapping profile reference defaulting to `"default"`, last-valid-input timestamp, ambiguity flag, rejection reason). The Android device id is session-specific and is never treated as a permanent identity.
- `ControllerRegistry.java`: Android-free bounded policy, capacity exactly 12, following the `Assignments` precedent so it is unit-testable without `android.jar`. `synchronize()` replaces the registered set with the currently detected devices on every enumeration refresh: same device id plus same identity carries state over; a reconnect under a new device id reuses its record only when exactly one stale record carries that identity, so identical devices never silently alias; a device id reused by a different physical device starts fresh; duplicate device ids in one observation list resolve first-wins; devices beyond capacity go on a rejected list with the reason and never overwrite a slot. `noteInput()` updates the last-input timestamp for registered devices only; input can never grow the registry. Ambiguity is recomputed across the registered set plus the rejected list and recorded on the record; it is never resolved by guessing.
- Wiring: `Controllers.refresh()` rebuilds the snapshot from the enumerated `connected` map through a small `InputDevice` to `DeviceRecord` adapter (vibration capability uses the same API-level-checked lookup as `AndroidFeedback`, never the phone vibrator); `Controllers.key()` and `Controllers.motion()` report input timestamps. `ControllerActivity` inventory text shows the registry count/capacity, flags ambiguous identities, and lists unregistered devices with their reason. The 4 player rows and all Bundle length==4 checks are untouched.

### Thirteenth-device policy (Boss-decided 2026-11-12 16:47 EST)

The 13th device is rejected from the registry, shown in the lobby inventory as "registry full", and becomes eligible on the next refresh after a disconnect frees capacity. A rejected device never overwrites an existing slot. Recorded in `docs/automation/muse-week/DECISIONS.md`.

### Tests and verification status

- `tests/java/ControllerRegistryChecks.java`: pure-Java checks covering 0/1/2/4/8/12/13 devices, 20-device overflow, duplicate ids, identical names/VID/PID, same-descriptor pairs, rapid add/remove, reconnect with a new id, ambiguous-reconnect guard, id reuse, disconnect-frees-capacity, input timestamps, null handling, and the copy constructor.
- `tests/run-controller-registry.cmd` compiles the policy files plus `ControllerAssignmentsTest.java` (the 18 assignment checks, unmodified) and `ControllerRegistryChecks.java`, and runs both. Registered as `controller-registry` in `tools/verify-gameplay.ps1`. This also closes the wiring gap the Stage A audit flagged for `ControllerAssignmentsTest`.
- IMPLEMENTED_UNVERIFIED: the Java in this stage was never compiled on the VM (no JDK, no Android SDK here). The checks are PC-only until the javac gate runs on a PC; 12-device enumeration on hardware is untested and stays blocked-not-passed until a hub plus 12 controllers exist. The C++ host gate (170/170, checksum 2626) does not cover Java.
- The JNI contract test (44/11/59/10/15 constants) is EXPLICITLY DEFERRED to Stage G; it does not exist yet and no claim otherwise is made.
