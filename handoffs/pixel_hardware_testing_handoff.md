# Ramen Time — Hardware Testing Handoff (round 2)

Updated 2026-12-07. Test `main` @ `cedbaa1` or later (`https://github.com/PaulinoTech1/Ramen-Time.git`).

Round 1 certified `58eddb6` on a Pixel 10 Pro XL with an external 1080p HDMI monitor. Its report is `docs/validation/hardware-certification-58eddb6.md`; the evidence is in `docs/validation/hardware/2026-12-07-hwcert-58eddb6/`. Read the report's Defects and Harness limitations sections first.

## What changed since round 1

| Commit | Change | Hardware status |
|---|---|---|
| `e256d95` | Boss-fight HUD fix (D7): gate fights started from exploration now use the compact combat strip; combat card is wider (960 dp) and capped at 30 % of screen height | Unit-tested only. **Retest on device.** |
| `6484859` | DualSense R2 resistance over USB-C during fights, rising with throw charge | Owner felt it on the Pixel: PASS |
| `d300251` | `tools/dualsense-bt/` bench probe: trigger effects over Bluetooth via the system HID host | Owner felt R2 and L2 over Bluetooth: PASS |
| `20384db` | In-game Bluetooth triggers via a shell-identity relay (Shizuku or adb), L2 attack warning, USB-C fallback | Relay starts and reaches the HID host. **In-fight feel and Shizuku: NOT_RUN** |

## Scope and guardrails

- Testing and certification only. Do not slim the repo; do not touch `gameplay/forge_bosses/`, `*.mp4` or `*.tflite`. Add new evidence under `docs/validation/` but don't edit round 1's files.
- Don't push to `main` without the owner's approval. Put results on a branch and open a PR.
- Install a **side-by-side** debug build (`com.ramentime.hwtest`) unless the owner asks to replace `com.ramentime.game`.
- **Single-window rule:** before performance captures on an external monitor, force-stop `com.ramentime.game`, `com.ramentime.complete` and `com.ramentime.aaa*` so two GL windows never render at once.
- **Honest labels:** every result says what device and screen it ran on (`PIXEL_DEVICE` handheld / external HDMI, or the other device's name). Never mark untested paths as passed.

## Build

PowerShell, quoting every `-P` property. The last hwtest build was `0.1.78`; use 79 or later.

```powershell
$env:JAVA_HOME = "C:\Program Files\Android\Android Studio\jbr"   # any JDK 17+
.\gradlew.bat :app:assembleDebug "-PramenDebugKeystore=$HOME\.android\debug.keystore" "-PramenApplicationId=com.ramentime.hwtest" "-PramenAppLabel=Ramen Time HWTest" "-PramenVersionName=0.1.79-hwtest" "-PramenVersionCode=79"
```

Host checks before installing: `tests\run-java-checks.cmd` (should end with `TriggerFeelChecks: 393 checks passed`).

## Test matrix

### A. Regression checks for round 1 defects

1. **D7 boss-fight HUD (fixed in `e256d95`):** from the Market, go through the west gate into the Canal Ramen District and start the Kettle Warden fight. Expected: a wide, short combat strip at the top (boss name and HP, phase, party, one prompt), not the full-height exploration card. Also check the Golden Chicken opening fight is unchanged. Screenshot both.
2. **Still-open defects (no fixes yet):** reconfirm D1–D6 and D8–D11 quickly so the report stays current. Repro steps are in the round 1 report.

### B. Round 1 items left NOT_RUN or NOT_VERIFIED

3. Boss stagger: 150-tick window, 3 orbiting stars, `+30%`, chime. Needs full-charge throws. Use a real controller with analog triggers, or fix H1 (below).
4. Cooking broth unlock (2/4 cooks) and Bowl Builder tip. Hold heat at 80–95 with a real pad; timed HID pulses couldn't.
5. Living Worcester: scooter zoom and dust, wayfinding arrow, Act banner, Ajitama Toss booth, Sparring Mat, R3 Chef's Special (needs a liberated boss spot), pet return-visit recognition.
6. Test 3: P1 target-hit attribution.
7. Handheld (phone screen) pass, if the owner wants it.

### C. DualSense adaptive triggers (new)

Needs a real DualSense (or DualSense Edge). Full steps and report layouts are in `tools/dualsense-bt/README.md`.

Expected feel, live fights only:
- **R2:** firm at rest, heavier as the throw charges, maximum at full charge.
- **L2:** light brace; maximum while the boss telegraphs; heavy while the attack executes.
- **Pause, menus, exploration, leaving the fight:** both triggers slack.

8. **USB-C:** pad on a cable, no relay running. Confirm R2 and L2 behave as above. Accept the USB permission prompt ("Only this time" is fine).
9. **Bluetooth via adb relay:** cable out. `tools/dualsense-bt/start-relay.sh com.ramentime.hwtest` → expect `relay up (adb)` and `HID host ready`. Launch the game, join with ✕, start a fight. `adb logcat -s RamenTrigger RamenBtRelay` should show `Bluetooth trigger relay connected` and `client uid …`. Confirm the feel.
10. **Disconnect safety:** mid-fight with resistance on, force-stop the game. Both triggers must go slack.
11. **Bluetooth via Shizuku:** install Shizuku (Play Store), start it over wireless debugging, run `start-relay.sh stop`, relaunch the game and grant the Shizuku prompt. Confirm the feel again. This path has never run.
12. **Rumble:** still works over Bluetooth alongside the triggers.

Record which phone and Android version each result came from. The relay uses hidden Android APIs (`BluetoothHidHost.sendData`); results on other phones or Android versions are new information.

### D. Performance and thermal

13. `RamenPerf` on the external monitor: `callbackHz >= 59.5`, `callback_ms p50 <= 16.7`, `gc_count = 0` (D9 failed this in round 1), 0 crashes, 0 `gl_error`. Repeat the 15-minute soak if authorized, streaming logcat to a file.

## Device setup and gotchas (learned in round 1)

- **Find the device and displays fresh every session.** `adb devices -l`; `adb shell dumpsys display | grep mDisplayId`; `adb shell dumpsys SurfaceFlinger --display-id`. The external monitor's logical ID changes after hotplug or sleep (24 in round 1). If `am start --display N` fails with a SecurityException, the monitor is gone or the ID changed. Screenshots: `adb exec-out screencap -p -d <physical id>`.
- **Wireless ADB drops** when the phone changes Wi-Fi or sleeps; the monitor may disconnect at the same time. Re-enable Wireless debugging and reconnect. A relay started over adb may not survive this; restart it.
- **Launch** `<pkg>/com.ramentime.game.controllers.ControllerActivity`, never `GameActivity` directly.
- **Taps on the external display** (`input -d <id> tap x y`): a focusable button needs one tap to focus and a second to click. A tap outside a system dialog dismisses it.
- **uiautomator** X coordinates are mis-scaled for app windows on the external display; check against a screenshot. Dumps take about 4 s, long enough for a scripted fight to start without you.
- **Git Bash on Windows:** prefix adb commands that use `/sdcard` or `/data` paths with `MSYS_NO_PATHCONV=1`.
- **Logcat:** `adb logcat -G 16M`, or stream to a file during soaks (H2).
- **Input focus** can jump to the phone's launcher if someone touches the phone. Check focus before each input burst (H3).

## Virtual HID gamepad (`adb shell hid -`)

- The `register` JSON **must** include `"bus": "usb"` (`"vid": 4660, "pid": 16386, "bus": "usb"`).
- Send `\n` line endings only. CRLF makes `hid -` exit with `Errno 22`.
- **H1:** the round 1 descriptor has no analog trigger axis, so R2 charge (and stagger) can't be driven. Add a Z/RZ or brake/gas axis, or use a real controller.
- **Open issue:** late in round 1, after restarting the HID daemon, the virtual sticks and D-pad stopped moving players while buttons still worked. Not diagnosed. If you hit it, re-register the pads and note it.

## Deliverables

- Evidence in a new timestamped folder, e.g. `docs/validation/hardware/<date>-hwcert-<commit>/`.
- Report at `docs/validation/hardware-certification-<commit>.md`: every item PASS / FAIL / NOT_RUN with the device and screen it ran on, exact `RamenPerf` numbers, and defects with repro steps. Carry round 1's defect numbers forward (D1–D11); number new ones from D12.
- Push to a branch, open a PR, and wait for the owner to approve the merge.

## Focused D2, D9 and D10 retest after PR #39

Use the M3 Touch build identified in [the checkpoint report](../reports/m3-pixel-checkpoints.md) and record its installed version. Keep the input method, display mode and encounter constant when comparing D9 to an earlier run.

- **D2:** Cold-launch the lobby on the external 1080p display, then check fullscreen and freeform separately. Capture the entire window, especially the lower third and the status bar, immediately after launch and after bringing the lobby back into focus.
- **D10:** Capture the short exploration HUD at the Market with text shown, then hidden, then shown again. Look below the card for a translucent strip. Repeat on the original external display.
- **D9:** Capture the opening Golden Chicken fight separately from the lobby, arrival and menus. Mark the start and end times. For the soak, retain the whole log and note any interruptions. Minimizing the app, reconnecting ADB or restarting the app invalidates a continuous-window claim.

### Capture and summarize D9 on Windows

Start logging while the earlier part of the fight is visible. Use the Pixel serial from ADB and the package for the build under test. Press Ctrl+C to end logging. The commands leave the log buffer and the app's campaign data alone.

```powershell
$adb = "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe"
& $adb devices -l
$serial = 'PIXEL_SERIAL_FROM_ADB'
$package = 'com.ramentime.m3act1fix'
$gamePid = ((& $adb -s $serial shell pidof -s $package) -join '').Trim()
if ($LASTEXITCODE -ne 0 -or $gamePid -notmatch '^\d+$') { throw 'Start the selected game build first.' }
& $adb -s $serial logcat "--pid=$gamePid" -T 1 -v threadtime -s RamenPerf:I RamenFrame:I RamenGfx:I AndroidRuntime:E libc:F |
    Tee-Object -FilePath m3-opening-perf.log
python tools/perf/summarise.py m3-opening-perf.log
```

Use a fresh filename for a second run. The summary reports the minimum callback rate and the worst sampled callback times. Quote both the number of GC-sampled windows and the number that contained a collection. Missing GC samples leave coverage incomplete. A capture with no callback windows gives no D9 result. The PID filter covers only the recorded process, so check for a process restart separately if the game closes.
