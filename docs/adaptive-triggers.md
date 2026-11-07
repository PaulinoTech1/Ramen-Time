# Experimental L2/R2 trial

Result: **BLOCKED on the tested Pixel/controller USB path**. No adaptive trigger resistance was established. Standard rumble remains separately owner-confirmed.

## Contract and assumptions

Goal: a manual, fixed low-force L2 or R2 test, resetting both triggers after 1.5 seconds, without taking over the kernel input interface. Non-goals: gameplay integration, advanced audio haptics, adaptive R3 (the stick click has no adaptive resistance), firmware configuration, forced driver detachment.

| Assumption | Status | Consequence / validation |
|---|---|---|
| Documented USB report layout matches these controllers | Unverified physically | Test only whitelisted 054c:0ce6 with fixed report; no arbitrary payload UI |
| Android permits output while kernel input remains attached | Failed for tested access paths | SET_REPORT negative; non-forced claim denied; do not force ownership |
| Reset can be delivered after enabling | Not established | No enable transfer succeeded; bounded timer and explicit reset exist; unplug if an interrupted future trial leaves resistance |

USB device revision 1.00 was reported; this is not a verified controller firmware version.

## Implementation

Created `TriggerReport.java`, `TriggerActivity.java`, `tests/TriggerReportTest.java`. Modified `ControllerActivity.java` to expose the experiment, both application manifests to register the internal activity, and updated debug APK. This module is isolated from standard input/rumble and targets an explicitly selected USB device path, not a guessed player assignment.

Report: 48 bytes including ID 0x02. Enable flag 0x08 for L2, 0x04 for R2; effect blocks at offsets 22 and 11 including ID. Fixed mode 1, start 0x60, force 0x30. Reset enables both trigger update flags with zero/off effect blocks. No rumble, microphone, audio, power or LED control flags enabled. No calibration modes or user-entered bytes.

Single worker handles bounded 250 ms USB calls. First tries class/interface HID SET_REPORT (0x21/0x09, wValue 0x0202); on failure attempts `claimInterface(hid,false)` before an interrupt-OUT endpoint fallback. Never uses force=true. Releases any acquired interface and closes connection. Pause/destroy request reset/close; successful effects would get a scheduled reset after 1.5 seconds. This timeout is an application timer, not a controller-side safety watchdog. Process kill, unplug and firmware failure cannot guarantee reset delivery.

Android authorization was granted using **Only this time**, not Always allow. The platform warns that this composite USB controller can expose audio interfaces. This implementation opens only the HID output path; it does not read audio, request microphone permission, or change audio interfaces.

## Executed evidence

- SDK-only build and APK signature verification: PASS, `trigger-build.log`.
- Host report tests: PASS, `trigger-report-tests.log` (size, flags, L2/R2 isolation, reserved bytes, reset). These validate construction, not physical protocol compatibility.
- Updated APK installed successfully: `trigger-install.log`; Activity launched: `trigger-launch.log`.
- Screen lists two whitelisted controllers. Selected test device: `/dev/bus/usb/001/007`.
- First L2 hardware trial: SET_REPORT returned **-1/48** (`trigger-result-ui.xml`). Root cause not established by a negative return alone.
- Follow-up L2 access trial: SET_REPORT **-1/48**, non-forced HID interface claim **denied** (`trigger-fallback-ui.xml`, `trigger-device-log.txt`). Interrupt-OUT write was consequently NOT RUN. No kernel driver was detached.
- Both DualSense gamepad input devices remain enumerated afterward (`trigger-input-after.txt`). Actual post-trial button responsiveness still requires player confirmation.
- R2 and second controller adaptive output: NOT TESTED; the access gate is blocked. Physical force, timer reset and independent adaptive effects: NOT VERIFIED.

## Sources and limits

Protocol research: https://raw.githubusercontent.com/nondebug/dualsense/main/dualsense-explorer.html (USB common report size 47 excluding ID, effect block layout, mode 1/start/force and off mode). Implementation independently encodes a restricted subset of the documented protocol; upstream application code was not copied.

Android interface ownership: https://developer.android.com/reference/android/hardware/usb/UsbDeviceConnection . Its force parameter can disconnect a kernel driver. This experiment explicitly avoids that option to preserve input handling.

Current conclusion (High confidence): this non-disruptive experiment did not obtain usable adaptive-output access on the tested device. It does not prove the controller or Android can never support adaptive triggers through another implementation. Keep the feature experimental and disabled in gameplay. Investigate supported coexistence mechanisms before any driver-ownership experiment; forced claim would conflict with preserving the established Android input path.

Build: `powershell -File tools/build-controller-diagnostics.ps1`. Report test: compile TriggerReport.java and tests/TriggerReportTest.java with `javac --release 17 -d .tools/controller-tests`, then `java -cp .tools/controller-tests TriggerReportTest`.
