# Hardware test handoff: 97f16fd3 as 0.1.54 (code 54)

This branch carries the built APK, its provenance and the Phase B brief, so the
hardware run can happen on a PC that has the Pixel. It contains no source code.
The source is commit `97f16fd38463376fea661dcf7f8504a972167a39` on `main`.

- Built on PS5Killer on 2026-11-30 at 10:20 EST.
- Pushed the same day at Boss's request ("The pixel is not here send it to
  github repo so the hardware testing can happen on another pc").
- Nothing has been installed. Phase B has not started.

## Use this APK. Do not rebuild.

The Ramen Time currently on the Pixel was signed with PS5Killer's debug key
(cert SHA-256 `6c323ad9…ac617`), and this APK is signed with the same key.

An APK built on any other PC is signed with that PC's debug key. Android refuses
`adb install -r` across keys, and the only way past that is an uninstall, which
erases the campaign. Never uninstall.

## Files

| Path | What it is |
|---|---|
| `apk/ramen-time-0.1.54-97f16fd3-debug.apk` | The Phase A APK |
| `SHA256SUMS` | SHA-256 of every file on this branch |
| `provenance/phase-a-readiness.txt` | Phase A record: export, tree check, build command, result |
| `provenance/tree-97f16fd-blobs.tsv` | Blob id and path for all 1413 source files in the build tree |
| `pads/` | Virtual-pad tooling from the 0.1.54 hwval session. Paths point at `C:\Users\Public\ramen-time-evidence\ramen-time-2026-11-30-hwval-97f16fd3\` (its `shots\` and `pads\` subfolders). adb is found through `%LOCALAPPDATA%\Android\Sdk\platform-tools`. |

## Provenance (Phase A)

| Field | Value |
|---|---|
| Source commit | 97f16fd38463376fea661dcf7f8504a972167a39 (tree bf09a46535ef5d413ee0a86f76ff697b59af503e) |
| Source zip | **SHA-256 not verified.** The account `ps5killer` was denied access to `C:\Users\muse-build.PS5KILLER\pc-gate\ramen-time-main-97f16fd3.zip` (expected `472e6435…fdf64`). At Boss's "verify and build it", the tree was exported from the local git commit instead (`git -c core.autocrlf=false archive`). All 1413 files hash to their committed blobs, with no extra files. |
| Added to the tree | `local.properties` (sdk.dir) only. All files were touched to PC time before the build. |
| Build command | `.\gradlew.bat :app:assembleDebug --console=plain "-PramenDebugKeystore=%USERPROFILE%\.android\debug.keystore" "-PramenVersionCode=54" "-PramenVersionName=0.1.54"` |
| Build result | BUILD SUCCESSFUL in 1m 24s, exit 0. Native CMake arm64-v8a was built from scratch. |
| APK SHA-256 | `b125fa635c46f33858d5e9f07e885810cd8ac98b2019840881926b6defc0ebec` (49,150,150 bytes) |
| Signer SHA-256 | `6c323ad905305ca6175973e15ca6e235a5ed12b5308db630a3a60645020ac617` (CN=Android Debug, v2) |
| Package / label | `com.ramentime.controllers` / Ramen Time |
| versionName / versionCode | 0.1.54 / 54. This is the same stamp as the installed 0.1.54 built from 122f821, so the version is not changed. |
| Launcher | `com.ramentime.controllers/com.ramentime.game.controllers.ControllerActivity` |

## Before installing

1. **Check what is installed.** Run `adb shell dumpsys package com.ramentime.controllers`.
   - Expected: 0.1.54 / 54, lastUpdateTime 2026-11-30 02:05:08.
   - Pull `base.apk` (path from `adb shell pm path com.ramentime.controllers`) and hash it. Expected: `aed5c5a71845dec8d4b448964baff840abe7d8e996378b606499a0b569a53c0a`, signer `6c323ad9…`.
   - If anything differs, another session has installed something. Stop and ask Boss.
2. **One agent on the phone.** `adb shell ps -A | grep -E "atlas.test|instrument"` should print nothing.
3. **Back up the save.** The app is debuggable:
   `adb exec-out run-as com.ramentime.controllers tar -cf - shared_prefs files > app-data-before.tar`.
   Hash the tar and list its contents.
4. **Install:** `adb install -r apk/ramen-time-0.1.54-97f16fd3-debug.apk`. The versionCode is equal to the installed one, so `-r` accepts it.
5. **Step 0.** Pull the installed `base.apk` again and check it against the provenance table: package, label, version, APK SHA-256, signer SHA-256 and launcher component. Stop on any mismatch.

## Phase B brief (from Boss's run sheet)

### Bounds
- Never erase the campaign.
- No new game without Boss's word.
- No settings changes without Boss's word.
- No signing or versioning changes.
- No pushes to main.
- Virtual pads are allowed. Do not request 12 physical controllers.
- One agent on the phone.
- Privacy: delete any frame that shows personal notifications or contacts. Never copy names or notification text into the report.

### Tests
Run them in order. Report each as PASS, FAIL, UNCLEAR, BLOCKED or NOT RUN.

1. **A1R+A2 shadows:** tall-caster clipping, boss diagonal striping, grazing acne, contact-shadow attachment.
2. **Golden intended-loss demo segment:** fight entry, telegraphs, charge-stack and aim-line readability, loss screen, post-loss guidance into Worcester.
3. **Worcester walk:** Portland seam with the camera still for 70 s, pause, and area-leave; facade pop watch; Southbridge plaza stripe retest; Market traversal.
4. **Frame pacing:** logcat-only fight windows, entry and exit long frames, mid-fight p95/p99.
5. **G1 baseline only:** health fill and low-health diamond at HP 100/40/6/2. The G1 fix is not in 97f16fd3; do not claim it fixed.

### Evidence and teardown
- **Evidence:** save it under `C:\Users\Public\ramen-time-evidence\ramen-time-2026-11-30-hwval-97f16fd3\`, with provenance, shots, logs and `actions.log`.
- **Teardown:** restore any approved settings, unregister the pads, stop logcat, leave the game paused, and report the device state.
- **Report back:**
  - provenance table;
  - per-test verdicts with evidence paths;
  - exact build and scene for every result;
  - untested remainder;
  - any decision needed from Boss.
- Host-green is not device proof.

## What each test is looking for

### 1. Shadows
- **A1R** (126d799): `kShadowMaxHeight` went from 12.0 to 10.5. The tallest measured caster is the backdrop wall top at 10.0. Check that no tall caster's shadow is cut off.
- **A2** (5eb0755): the receiver bias is now `0.0015 + 0.0019 * min(tan, 4.2)`. The maximum is 0.00948, under the 0.01 peter-pan bound, and ground contact is 0.0029.
  - The old bias under-covered the grazing band (n·l below about 0.4), where diagonal striping on the boss was seen on device. Look for striping on the boss and acne on grazing surfaces.
  - Look also for contact shadows detached from feet.
- **Before frames** (0.1.54) exist only on PS5Killer, in `ramen-time-2026-11-30-hwval-0.1.54` (for example `shots/crops/fH-f8-g4-shadows.png`).

### 2. Golden loss
- **Path:** the Market counter, then Challenge (the counter rematch is 7-8 hat-ups from item 0). Step one press at a time and read P1's `>` row.
- **Loss line:** this campaign took its first loss long ago, so the screen should read "You're cooked / The Golden Chicken is still too strong. Level up, then come back."
- **Guidance:** after that, Chef Geno's guidance should end with "Press Confirm to explore Worcester" (`openingDefeatGuidance`, `session.h:3635`).
- **Not reachable here:** the first-loss line, "Losing the first Golden Chicken is expected", needs a new game, so it needs Boss's word.

### 3. Walk
On 0.1.54 the seam retest passed: Portland and Southbridge seams were clean. Walking speed is 2.4 units/s, and gates trigger within 1 unit of the gate point.

### 4. Frame pacing (0.1.54 baseline, 4 players, telemetry off)
- RamenPerf mid-fight windows had p95 17.4-17.8 ms and p99 ≤ 18.6 ms.
- 1-2 frames of 50-110 ms appeared per fight, at entry and at exit.

### 5. G1 baseline
- **On 0.1.54:** the fill was invisible at every HP, and the diamond was a few-pixel sliver right of the tick. The 97f16fd3 code is the same.
- **Cause:** the `RESIDENT_BOSS` vertex-shader branch claims pose tags ≥ 7, which swallows the bar tags 17-19. Also, `boxMesh` takes half extents, so the diamond sits inside the bar.
- **Fix:** it is on PS5Killer branch `fix-health-bar-fill-diamond`, which is uncommitted and not in this APK.

## Virtual pad notes

- **Daemon and client:**
  - `pads/rtpadd.py` is the daemon. It runs one `adb shell hid -` per pad, and its focus guard writes `pads/STOP` when Ramen Time loses focus. Delete STOP by hand to resume.
  - `pads/rtpad.py` is the client. Stick values run from -1 to 1. Use the range form, for example `p1-4 stick -1 0 2500`.
- **Button bits:** bit0 Cross, bit1 Circle, bit3 Square, bit4 Triangle, bit6 L1, bit7 R1, bit8 L2, bit9 R2, bit11 Start, bit14 R3, plus a hat.
- **Circle:** never press it on Boss Suite Results, because it leaves the suite.
- **Failed navigation:** never let it fall through to a Cross press. RAMEN PARTY raises the system nearby-devices permission dialog. Dismiss that with adb `KEYCODE_BACK`, never with Allow.
- **Pause and settings menus:**
  - They ignore adb DPAD keys and touch, so use a pad's hat.
  - The pause menu remembers its cursor. Read the "›" row instead of counting presses.
- **Continue:** the game opens paused. Press X on Resume, then X again ("Press X to explore Worcester").
- **`install -r`:** it kills the app, and the guard writes STOP. Delete it, then rejoin each pad with X.
- **Logcat:** the ring buffer is 256 KiB. Stream game tags to a host file.
- **Raw screencaps:** each is about 10 MB. Keep key frames only.
- **uiautomator:** `uiautomator dump` fails during live fights.
- **Teardown:** the phone stays awake on USB, so press HOME when done.
