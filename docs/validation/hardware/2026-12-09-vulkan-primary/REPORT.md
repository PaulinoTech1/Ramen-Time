# Vulkan-primary hardware test: Pixel 10 Pro XL, external HDMI monitor (2026-12-09)

Build: `0.1.81-vulkan-ringfix` (branch `vulkan-primary`, PR #31) installed as `com.ramentime.game`, replacing `0.1.78-main-cb0ef2f`.
Display: HDMI 1920×1080 at 60 Hz. The game window was maximized on the external display.
Phone: charging and actively cooled. Temperatures were not recorded, at the owner's request. A thermal-status safety stop was armed and never fired.
Input: a virtual USB HID pad (`hid -`), not a human. Script: `hwtest.py`.

## Result
- **Vulkan runs the game on the Pixel at a steady 60 fps.** That covers the Boss Suite Susano fight (5 min), a campaign district walk (2.5 min), and background/resume. SurfaceFlinger saw no dropped or janky frames in any phase.
- **The first attempt crashed.** 0.1.80 hit SIGSEGV on the first frame of the Susano fight (`trial-0.1.80-crash/`). Two ring-drawing fast paths, in `drawRegionalFight` and `drawDomainShow`, called the GLES instanced box path directly under Vulkan. Fixed in `6466354`; 0.1.81 ran every phase without a crash.
- **Vulkan costs about 2–2.5× the CPU of OpenGL ES for the same frames**, all of it on the render thread. Details below.
- **Brick and stone surface detail is missing under Vulkan.** At the same campaign spot (`vk-campaign-030s.png` vs `gl-campaign-030s.png`), GLES draws brick courses and stone texture on the Portland Street buildings and plinths. Vulkan draws them as flat colour. The geometry, characters, NPCs, trees and shadows match.

## System usage (means over each phase; samples every 5 s)
| | Vulkan fight | GLES fight | Vulkan walk | GLES walk |
|---|---|---|---|---|
| Length | 300 s | 300 s | 150 s | 150 s |
| Presented fps (SurfaceFlinger) | 62.3 | 62.5 | 62.5 | 62.5 |
| Dropped / janky frames | 0 / 0 of 17,977 | 0 / 0 of 18,093 | 0 / 0 of 9,031 | 0 / 0 of 9,030 |
| System CPU busy, all 8 cores | 42.2% (max 47.1) | 39.9% (max 43.7) | 37.5% | 34.7% |
| Game process CPU, % of one core | **68.2%** (max 78) | **30.4%** (max 39) | **49.8%** | **24.2%** |
| Render thread | RamenRender 41–79% | GLThread 11–21% | RamenRender 23–48% | GLThread 13–14% |
| Native frame submit p50 / p95 / p99 (ms) | **13.5 / 17.0 / 18.9** | 2.5 / 4.0 / 5.3 | **14.3 / 16.5 / 18.1** | 1.6 / 2.3 / 3.3 |
| Frame interval p95 / p99 / max (ms) | 21.9 / 24.5 / 33.8 | 17.5 / 18.2 / 20.9 | 18.2 / 24.2 / 26.5 | 17.2 / 17.6 / 20.1 |
| Prime core (cpu7) busy / avg clock | 56% / 1783 MHz | 16% / 741 MHz | 43% / 1851 MHz | 17% / 784 MHz |
| GPU avg clock (time-weighted) / time at max | 401 MHz / 0% | 402 MHz / 0% | 401 MHz / 0% | 400 MHz / 0% |
| PSS start → end | 228 → 244 MB | 232 → 264 MB | 206 → 215 MB | 198 → 205 MB |
| Graphics memory | 135 MB | 134 MB | 134 MB | 130 MB |
| Native heap start → end | 29 → 43 MB | 31 → 54 MB | 19 → 27 MB | 19 → 23 MB |

Notes:
- **The GPU is not the limit on either backend.** It averaged about 400 MHz of a 1094 MHz maximum and never reached its top clock.
- **The Vulkan cost is on the CPU.** About 14 ms of each 16.7 ms frame is spent in the native frame call on the render thread. The scheduler moves that thread to the prime core and clocks it more than twice as high as under GLES. 60 fps still holds, but with about 2–3 ms of headroom, against about 14 ms on GLES. The Vulkan fight's worst frame interval was 33.8 ms (a skipped vsync), though SurfaceFlinger reported no janky frames.
- The 13.5 ms submit time may partly be waiting (fence or swapchain acquire) rather than computing. The render thread's 41–79% CPU share shows most of it is real work. A simpleperf profile of RamenRender would say where it goes.
- PSS grows in every phase, under both backends (native heap +4 to +23 MB over 2.5–5 min). That is not Vulkan-specific. A longer soak would show whether it levels off.

## Lifecycle (Vulkan)
During the Susano fight: HOME on the external display, 8 s in the background, then back through the game's taskbar icon, as a person would. The same process (pid 23310) resumed the fight at stage 2 and kept drawing on Vulkan. No fallback or error lines were logged (`vk-lifecycle-*.png`, `vk-lifecycle.json`).

## Harness notes
- `debug.ramen.vulkan_backend=0` had been left set on the phone by earlier testing. It forced GLES until it was cleared. The script now sets it per phase and leaves it cleared, so the default (Vulkan) applies.
- The script deletes `shared_prefs/renderer.xml` before each phase, so its own force-stops never trip the crash guard.
- **Discarded runs.** Continue opens on the pause menu. The first campaign runs only moved the stick, so they measured a paused game (2 fps, about 1% CPU) and were discarded. The re-run presses X to Resume first.
- **The owner's save was preserved.** It was backed up before the install (`Documents\Ramen Time Save Backups\com.ramentime.game-0.1.78-2026-12-09.tar`) and restored after the uninstall and again after testing. The restored `market-campaign.xml` matches the backup (MD5 `0585e144…`).

## Files
`hwtest.py`; per phase `<phase>.json` (all samples, memory, thread tops, timestats, RamenPerf windows), `<phase>-logcat.txt` and screenshots; `run.log`; `trial-0.1.80-crash/` (the SIGSEGV report from the first attempt).
