# Offsite Pixel test: HWTest 0.1.123-batch (HW-1b)

This branch lets the device test run on whichever PC has the Pixel. It holds:
- the exact test APK;
- the five act checkpoints;
- the virtual-pad tooling.

It contains **no source code**. The source is commit `79de85c7` on branch `integration/batch-2026-12-17` (base `main` 483e8fad plus PRs #375–#380). The full provenance is in `provenance/build-readiness.txt`.

- Built on PS5KILLER on 2026-12-17.
- Pushed at the owner's request: "the device is not local, update the github for offsite testing".
- Nothing has been installed yet.

Plan: `docs/superpowers/plans/2026-12-16-finished-product.md` (on `main`). Read section 0.1 (hard rules) and Appendix B (device procedure) first. Status: `docs/validation/finish-status.md` on `main`, plus PR #384 if it is not merged yet.

## Before you start

- **The owner's "go":** a device session needs the owner's "go" in chat that day (DEC-5).
- **Use this APK. Do not rebuild.** The `com.ramentime.hwtest` on the Pixel (0.1.122) is signed with PS5KILLER's key (`6c323ad9…ac617`), and this APK is signed with the same key.
  - A build from another PC has a different key, and `adb install -r` will fail.
  - Do not uninstall to get round that. Stop and ask the owner.
- **Never touch `com.ramentime.game`:** no install, no clear, no uninstall, no New Game. It is the owner's install (0.1.119, Private space user 10).

## Files

| Path | What it is |
|---|---|
| `apk/com.ramentime.hwtest-0.1.123-batch.apk` | The APK (SHA-256 `37c7f114…65b3`) |
| `checkpoints/<act>/market-campaign.xml` | The act checkpoints from main 5288ad52 (Task 2.2); SHA-256s in provenance |
| `pads/` | Virtual-pad tooling: `rtpadd.py` daemon, `rtpad.py` client, `lc.sh` lifecycle helper, `tap.sh`, `step.sh`, `prompts.sh`, crop helpers. Copy it to `C:\Users\Public\ramen-time-evidence\ramen-time-hw1b-0.1.123\pads\` (the scripts expect that folder and its `shots\` sibling). adb is found at `%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe`. |
| `SHA256SUMS` | Hash of every file; check with `sha256sum -c SHA256SUMS` |

The commands below use `tools/perf/capture.sh` and `tools/load-m3-checkpoint.py`. Both come from a checkout of `main` (483e8fad or newer). Always run capture with `RAMEN_PACKAGE=com.ramentime.hwtest`.

## Preflight (Appendix B.1–B.3)

1. **Device:** `adb devices -l` shows the Pixel 10 Pro XL, serial `58270DLCQ004Q8` (or its wireless name).
2. **Installed hwtest:** run `adb shell dumpsys package com.ramentime.hwtest | grep -E "versionCode|versionName"`.
   - Expected: `0.1.122-prs352-360`, code 122.
   - Expected `base.apk` SHA-256: `2b4af76f9293e2b4fe1bdba9747e3dfb937f0d09a30ae9983b0b30e3384d5f80`.
   - If anything else is installed, stop and ask the owner.
3. **Thermal:** `adb shell dumpsys thermalservice | grep "Thermal Status"` must be 0 or 1.
4. **Single window:** force-stop every other `com.ramentime.*` package.
5. **Back up hwtest data:** `adb exec-out run-as com.ramentime.hwtest tar -cf - . > hwtest-before-0.1.123.tar`. Check that the tar is not empty.
6. **Install:** `adb install -r apk/com.ramentime.hwtest-0.1.123-batch.apk`.
   - Then `dumpsys package` must show versionCode 123 and versionName `0.1.123-batch`.
   - If you get `INSTALL_FAILED_UPDATE_INCOMPATIBLE`, stop. Do not uninstall.
7. **Load a checkpoint:** `python tools/load-m3-checkpoint.py --serial <serial> --package com.ramentime.hwtest --checkpoints <this branch>/checkpoints --act <act>`. Then launch and choose Continue, Slot 1.

## Rows to run

Input is VIRTUAL-PAD (one pad, `rtpadd.py` plus `rtpad.py`) unless a row says otherwise. Label every result with PIXEL-HANDHELD and the input used. A result you did not see is `NOT_RUN`, never `PASS`.

| Row | Fix | Setup and steps | Pass when |
|---|---|---|---|
| T2 | #376 | Load `03-seal-07`. Run `RAMEN_PACKAGE=com.ramentime.hwtest bash tools/perf/capture.sh hw1b-fight 900 probe 8`, then `python tools/perf/summarise.py` on the log. | The log has `RamenPerf` lines (HW-1 had none). Then judge DEC-6 on those windows: GC in at most 25% of windows, and no `callback_ms` max above 50. |
| Soak | (re-run) | Load `03-seal-07`. Run `RAMEN_PACKAGE=com.ramentime.hwtest bash tools/perf/capture.sh hw1b-explore 900 live`. **No screenshots, no UI dumps, and no adb input during the 900 s.** Log thermal every 60 s. | DEC-2: every 600-frame window has `callbackHz` of at least 59.5, and none is under 30. Thermal stays at 1 or below. Settles whether HW-1's single 289 ms frame came from the screenshot check. |
| D18 | #380 | Find Sal on Portland Street and press Confirm while her line shows "more (1/2)". Then go to Chef Hannah at the Conservatory door (Elm Park), whose line shows "more (1/3)". | Sal pages 1/2 → 2/2, and on the last page Confirm talks again. Hannah pages through every page with no second bowl, and on the last page Confirm orders. After Glassbeak is beaten, Confirm orders the district bowl. The rematch shop menu is Guard + Confirm; that is expected, not a fail. |
| L2 | (blocked by D18 in HW-1) | Open a shop or counter menu with an item selected. Press Home, wait 10 s, `adb shell am kill com.ramentime.hwtest`, relaunch, Continue. `pads/lc.sh home-kill` and `lc.sh launch`/`cont` do the kill and relaunch. | No menu is stuck open, the party can walk, and the save is intact (same seals and area). |
| L3 | (blocked by D18 in HW-1) | Start cooking and hold the heat, then the same Home / 10 s / `am kill` / relaunch / Continue. | The same as L2. |
| D16 | #378 | Load `01-after-opening`, Continue. Walk east into the Canal District to the pressure house. Check the GATE LOCKED banner shows at the locked gate, then press Confirm to enter the Kettle Warden's shop. Walk back out. | There is no red GATE LOCKED banner inside the shop, and it comes back outside at the locked gate. |
| D9 | #377 | Load `02-seal-03`. Launch with `--ez perfProfile true`. Fight the Rail Conductor at Union Station twice. Collect the `RamenPerf` lines (`adb logcat -s RamenPerf`); fight windows have `bossState` 0–3 or 5. | DEC-6: GC in at most 25% of fight windows, and no fight window's `callback_ms` max above 50 ms. HW-1 had GC in 16/20 windows and maxes of 78.7, 109.9 and 62.0 ms. If it still fails, D9 stays a P2 known issue. Note: `perfProfile` itself adds profiler text to the fight HUD, so compare with the T2 probe numbers. |
| D19 | #379 | Load `02-seal-03`. Start the Rail Conductor fight (that is how the game learns his name), then run `lc.sh home-kill`, `launch`, `cont`, and read the quest line. Then run `lc.sh force`, relaunch, Continue, and read it again. | Both reads say "The Rail Conductor holds a seal at Union Station". HW-1's second read fell back to "A seal holder waits at Union Station". |

Also watch for these:
- **D17:** the New game slot dialog ignores the first Confirm. Note whether it happens and how often.
- **D3:** the save-aware New game warning in the lobby.

## Stop rules

Stop the session if any of these happens:
- the thermal status reaches 2 or higher;
- the app crashes (save `adb logcat -d` to the evidence folder);
- the phone is unreachable for more than 10 minutes;
- anything about `com.ramentime.game` changes.

At the end, unregister the pad, stop the daemon, and leave the phone on its home screen.

## Report back

1. Write `docs/validation/hardware/<date>-HW-1b/report.md` with the B.5 template, with screenshots next to it and no APKs.
2. Commit it on a branch `finish/3.2-hw1b-report` made from fresh `game/main`.
3. Open a PR. The owner merges; never merge it yourself.
4. Put the PASS, FAIL or NOT_RUN result for each row above in the PR body, so the status file (#384) can move D16, D18 and D19 to DONE and record D9 against DEC-6.

After the run is reported, ask the owner before deleting this branch: it holds an 81 MB blob.
