# Hardware validation: main 88698bd1 (2026-12-12, Pixel 10 Pro XL + HDMI V156F1)

Build: RT_2 0.1.89-88698bd (versionCode 89), installed with `adb install -r` (save kept). Gradle BUILD SUCCESSFUL; 8/8 JVM unit tests passed. Host gate not run (stopped to free the CPU for the APK build).
Input: virtual Xbox-style HID pad (pad_session.py).

| Change | Result | Evidence |
|---|---|---|
| D18 lobby dialogs take pad Confirm/Back | PARTIAL. The A that opens the Continue dialog doesn't pick a slot; B cancels; A picks the highlighted row. BUG (reproduced 17:34): after a screen tap, the dialog opens with no row highlighted and A does nothing, every time (2 presses, 0 pixels changed). B still cancels. Cause: ControllerActivity.java:555 calls `list.setSelection(0)` when nothing is selected, but ListView ignores setSelection in touch mode, so every A sees INVALID_POSITION again. Likely fix: `list.requestFocusFromTouch()` before `setSelection(0)`. | a01-a07, d06-d07, e01, g03-g07 |
| D16 non-Sony button names | PASS with gaps. "Press X to return to the Market" and "Press A to talk to Sal" are correct. The gate line still says "press Confirm twice to order"; the map tip says "Press Button 1"; the return line appears twice in one panel. | b02, b03, c03 |
| Locked-gate line under arrival banner | INCONCLUSIVE. Only the short "story can wait" banner showed; it had faded by the time the party reached the guarded gate. Covered by the host test. | c02, c03 |
| Back-face culling (debug.ramen.cull_backfaces) | Off by default: rendering normal. On: no holes or missing faces in the Market (characters, block customers, stalls, walls). JNI submission p50 was 9-10 ms off and 1.35 ms on in the Market (not a controlled A/B). Property set back to 0 afterwards. | d01, d09-d12, perf.log, perf-cull-on.log |
| Culling controlled A/B (17:48-17:51) | Same save, Market spawn, party idle about 45 s per run. OFF: JNI submission p50 2.43-2.84 ms, p95 about 5.0-5.3 ms. ON: p50 1.57-1.70 ms, p95 2.0-2.3 ms. Both runs 60 Hz with callback p50 16.66 ms; no errors. Scene identical. The earlier 9-10 ms "off" reading was not caused by culling. Property restored to 0. | ab-cull-off.log, ab-cull-on.log, h13-ab-compare.png |
| Performance | 60 Hz in every window, no crashes or errors. GC in some windows (D9 still open). | perf.log, perf-cull-on.log |

## Unintended save changes (tester error)
Stray A presses meant for menus landed on Market story prompts:
- The Alleyway Chairman: completed, Ending Happy ("The Chairman accepts"). The prompt said the choice is final.
- The Restaurant at 2:13 AM: accepted ("Go at 2:13 AM").
- The Soft Soul shows complete (Ending Ambiguous). It's unclear whether this run caused it.
- In-game day advanced from Day 2 to Day 3.
