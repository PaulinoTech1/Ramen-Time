# Hardware test handoff: 0.1.55 (code 55) from main fe463ce

This branch carries the built APK, its provenance and the device-run notes, so
the Pixel run can happen on the PC that has the phone. It contains no source
code. The source is commit `fe463cebcfe43f5b8c21c7b30b9f1fe0e0bd912a` on `main`.

- Built on PS5Killer on 2026-11-30 at 12:16 EST.
- Pushed at Boss's request ("push it to github so the other pc can test").
- Nothing has been installed.

**What's in this build:**
- everything in 97f16fd3, including the A1R+A2 shadows;
- a1ffeb1: the G1 bar geometry (fill raised, larger diamond);
- 2787d54: the shader fix that keeps the health, charge and revive fills (pose tags 17-19) out of the resident-boss vertex path.

It supersedes the 0.1.55 APK built from cb7f26aa (`52dc0ec6…`). That build lacks the shader fix, so do not install it. It also contains everything on the `hwval-97f16fd3` branch.

## Use this APK. Do not rebuild.

The Ramen Time on the Pixel was signed with PS5Killer's debug key (cert
SHA-256 `6c323ad9…ac617`), and this APK is signed with the same key.

An APK built on any other PC is signed with that PC's debug key. Android refuses
`adb install -r` across keys, and the only way past that is an uninstall, which
erases the campaign. Never uninstall.

## Files

| Path | What it is |
|---|---|
| `apk/ramen-time-0.1.55-fe463ceb-debug.apk` | The APK |
| `SHA256SUMS` | SHA-256 of every file on this branch (`sha256sum -c SHA256SUMS`) |
| `provenance/build-readiness.txt` | Export, tree check, build command, result, host gates |
| `provenance/tree-fe463ceb-blobs.tsv` | Blob id and path for all 1415 source files in the build tree |
| `pads/` | Virtual-pad tooling. Paths point at `C:\Users\Public\ramen-time-evidence\ramen-time-2026-11-30-hwval-fe463ceb\` (its `shots\` and `pads\` subfolders). adb is found through `%LOCALAPPDATA%\Android\Sdk\platform-tools`. |

## Provenance

| Field | Value |
|---|---|
| Source commit | fe463cebcfe43f5b8c21c7b30b9f1fe0e0bd912a (tree 844469c1b364c0b8d59dda8445e884daf5b2429f). This is cb7f26aa plus 2787d54 (the shader fix) plus fe463ce (docs). |
| Source zip | **None for fe463ce.** The muse-build zip for cb7f26aa (expected `21a48d28…0fb0`) was unreadable from the `ps5killer` account. The tree was exported from the local git commit (`git -c core.autocrlf=false archive`), the route Boss accepted for 97f16fd3. All 1415 files hash to their committed blobs, with no extra files. |
| Added to the tree | `local.properties` (sdk.dir) only. All files were touched to PC time before the build. |
| Build command | `.\gradlew.bat :app:assembleDebug --console=plain "-PramenDebugKeystore=%USERPROFILE%\.android\debug.keystore" "-PramenVersionCode=55" "-PramenVersionName=0.1.55"` |
| Build result | BUILD SUCCESSFUL in 1m 2s, exit 0. Native CMake arm64-v8a was built from scratch. |
| APK SHA-256 | `448139004e9369aff7ef2e22bdcbf1a32f24725012ca35b329a26cc284ab0118` (49,150,174 bytes) |
| Signer SHA-256 | `6c323ad905305ca6175973e15ca6e235a5ed12b5308db630a3a60645020ac617` (CN=Android Debug, v2) |
| Package / label | `com.ramentime.controllers` / Ramen Time |
| versionName / versionCode | 0.1.55 / 55 |
| Launcher | `com.ramentime.controllers/com.ramentime.game.controllers.ControllerActivity` |
| Shader check | The packaged `libramentime.so` contains `if(tag>=7&&tag<=16)`, and does not contain the old `if(tag>=7) {` |
| Host gates (2787d54) | MSVC CMake ctest 297/297; `run-player-health-bar.cmd` /W4 /WX, 2421 checks; NDK ARM64 -Werror exit 0. GLSL compiles only on device. Host-green is not device proof. |

## Before installing

1. **Check what is installed.** Run `adb shell dumpsys package com.ramentime.controllers`.
   - Expected: 0.1.54 / 54, signed with `6c323ad9…`.
   - The `base.apk` SHA-256 is either `aed5c5a71845dec8d4b448964baff840abe7d8e996378b606499a0b569a53c0a` (122f821, installed 2026-11-30 02:05) or `b125fa635c46f33858d5e9f07e885810cd8ac98b2019840881926b6defc0ebec` (97f16fd3, if the `hwval-97f16fd3` APK was installed).
   - If anything else is installed, stop and ask Boss.
2. **One agent on the phone.** `adb shell ps -A | grep -E "atlas.test|instrument"` should print nothing.
3. **Back up the save.** The app is debuggable:
   `adb exec-out run-as com.ramentime.controllers tar -cf - shared_prefs files > app-data-before.tar`.
   Hash the tar and list its contents.
4. **Install:** `adb install -r apk/ramen-time-0.1.55-fe463ceb-debug.apk`. Going from 54 to 55 is a normal upgrade, and the save is kept.
   - Afterwards, code-54 APKs (including `hwval-97f16fd3`) need a downgrade to reinstall, so test those first if they are still owed.
5. **Step 0.** Pull the installed `base.apk` (path from `adb shell pm path com.ramentime.controllers`) and check it against the provenance table: package, label, version, APK SHA-256, signer SHA-256 and launcher component. Stop on any mismatch.

## Bounds (from Boss's run sheets)
- Never erase the campaign.
- No new game without Boss's word.
- No settings changes without Boss's word.
- No signing or versioning changes.
- No pushes to main.
- Virtual pads are allowed. Do not request 12 physical controllers.
- One agent on the phone.
- Privacy: delete any frame that shows personal notifications or contacts. Never copy names or notification text into the report.
- Report each test as PASS, FAIL, UNCLEAR, BLOCKED or NOT RUN, with evidence paths and the exact build and scene for every result.
- Save evidence under `C:\Users\Public\ramen-time-evidence\ramen-time-2026-11-30-hwval-fe463ceb\`, with provenance, shots, logs and `actions.log`.
- Teardown: restore any approved settings, unregister the pads, stop logcat, leave the game paused, and report the device state.

## What to check on this build

### G1 fix: health bar, diamond, charge and revive bars
New in 0.1.55. Check at HP 100, 40, 6 and 2, at 1 player and at 4 players.
- **Health fill:** visible over the player and shrinking with HP. On 0.1.54 it was invisible at every HP.
- **35 HP tick:** still at the 35 HP position.
- **Diamond:** under 35 HP, a white octahedron above the bar's right end, readable by shape. On 0.1.54 it was a few-pixel sliver right of the tick.
- **Charge bar:** shown above the player while charging (R2).
- **Revive bar:** shown while a player holds X next to a downed teammate. It was missing from the 0.1.54 revive frames.
- **Cause, for reference:** see `docs/automation/muse-week/DECISIONS.md`, the entry "2026-11-30 G1 follow-up: resident bar tags vs the boss branch".

### Tests carried over from the 97f16fd3 brief
This build contains the same code.
1. **A1R+A2 shadows:** tall-caster clipping, boss diagonal striping, grazing acne, contact-shadow attachment.
   - `kShadowMaxHeight` is now 10.5; the tallest caster is the backdrop wall top at 10.0.
   - The receiver bias is now `0.0015 + 0.0019 * min(tan, 4.2)`, with a maximum of 0.00948.
2. **Golden intended-loss demo segment:** fight entry, telegraphs, charge-stack and aim-line readability, loss screen, and post-loss guidance into Worcester.
   - Path: the Market counter, then Challenge (7-8 hat-ups from item 0). Read P1's `>` row.
   - This campaign took its first loss long ago, so expect "You're cooked / The Golden Chicken is still too strong. Level up, then come back."
   - Chef Geno's guidance should end with "Press Confirm to explore Worcester".
   - The first-loss line needs a new game, so it needs Boss's word.
3. **Worcester walk:** Portland seam with the camera still for 70 s, pause, and area-leave; facade pop watch; Southbridge plaza stripe retest; Market traversal.
4. **Frame pacing:** logcat-only fight windows, entry and exit long frames, mid-fight p95/p99.
   - The 0.1.54 baseline at 4 players with telemetry off: mid-fight p99 ≤ 18.6 ms, and 1-2 frames of 50-110 ms per fight at entry and exit.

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
