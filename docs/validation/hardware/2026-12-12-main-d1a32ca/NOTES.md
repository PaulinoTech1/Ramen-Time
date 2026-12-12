# Hardware playthrough: main d1a32ca2 (2026-12-12 morning, Pixel 10 Pro XL + HDMI V156F1)

Build: RT_2 0.1.88-d1a32ca (versionCode 88), installed with `adb install -r`. Gradle BUILD SUCCESSFUL; 8/8 JVM unit tests passed.
Host gate: 515/517 passed, bench checksum 3521.
- `draw_result` fails because of a test bug: `drawnAt` points at a local in `drawBuilt` that is dead when it's read (MSVC reads size 0).
- `balance_depth5` fails consistently: "mixed parties lose only to Golden in the 4-seed subset" (mixed4 won 72/76, golden 0).

Input: virtual Xbox-style HID pad (`pad_session.py --serve`, then `pad_session.py "pads 1; press 1 A; stick 1 x y dur; shot name.png"`).

## Route played (new game, Slot 1, crew on)
Intro, then the Market and a shoyu order at Kuru Kuru. Scripted loss to the Golden Chicken (expected). West gate to Portland Street, south gate to Southbridge Street. Miss Ramen errand (5 exterior looks, 5 tour beats; +50 XP each). Square back to the Market, then the fortune-teller scene ("Not now" on Go at 2:13 AM). Opened the counter, then Pause and the Bowl Builder (viewed, nothing changed).

## Findings
- Portland Street south gate: the party sat on "NEAR GATE" until lined up with the arch centre (outside the trigger disc).
- Two characters named June: P1's June and "JUNE (the cook)" in miss_ramen_interior.h.
- The Miss Ramen interior is text only, and the text panel covers the play area.
- No Bowl Builder entry on the counter menu: with a controller it is reachable only through Pause.
- The Pause screen says "Press Square to open the counter" while the counter is already open.
- The party was off screen during the fortune-teller scene.
- The counter text is dense.
- Tester error: an extra A at Miss Ramen ordered a #812 bowl (8 to 4 tickets).
- External display showed only the logo: a stuck Android desktop-mode "Resize veil". Fixed by maximising the task (`am task resize`) and using the caption maximise button.

## Performance (perf.log, 155 windows)
About 60 Hz (min 57.96). Spikes: 228 ms at load, 94 ms at fight start. No errors. GC in 39/154 sampled windows (D9 still open).
