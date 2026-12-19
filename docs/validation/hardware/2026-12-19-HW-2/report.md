# HW-2 — 2026-12-19

Hardware validation on the Pixel 10 Pro XL (`58270DLCQ004Q8`, Tensor G5, Android 17) across handheld (`Display #0`, `1080×2404`) and external monitor (`Display #5`, `V156F1`, `1920×1080` at `60.0 Hz`), including bug fixes landed on `main` during the session.

- **Device:** Pixel 10 Pro XL (`mustang`, Tensor G5, Android 17), connected via Wireless Debugging (`adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp`).
- **Build:** `com.ramentime.hwtest` `0.1.132-main-ffec13f` (`versionCode=132`), APK SHA-256 `53403cdfd561deca515fe23d32e695562b38426fa46da2eec2b4e75ec0694f79` (pulled `base.apk` verified byte-exact on device).
- **Commit:** `main` `ffec13f2` (built atop PRs #487–#498 and session fixes `7d16737d`, `91fdf241`, `ffec13f2`).
- **Input Devices (`dumpsys input` during HDMI run):** `Device 155: Logitech Wireless Receiver Mouse`, `Device 3: synaptics_tcm_touch`, `Device 2: gpio_keys` (earlier in the session `Device 149: DualSense Wireless Controller` `0005:054C:0CE6` Bluetooth and `Device 147/148: Telink Wireless Receiver` `0003:248A:8208` USB were enumerated; no DualSense was paired during the final HDMI run).
- **Thermal:** `Thermal Status: 0` at start and end of every run.
- **Crashes:** None (`0` `AndroidRuntime:E` / `libc:F` lines across all runs).

## Fixes Landed and Verified During Session

1. **Android NDK CMake build (`CMakeLists.txt`):** Moved 12 host test targets inside `if(ANDROID) ... else() ... endif()` so Android NDK builds do not fail `-Werror,-Wunused-function` on host test helpers.
2. **Cutscene black screen (`GameActivity.java`):** Matched `videoView` (`TextureView`) elevation (`16dp`) to `videoBackdrop` so `videoBackdrop` no longer renders in front of `TextureView`.
3. **Tutorial R3 lock-on & step counting (`gameplay/moves_tutorial.h`, `tests/moves_tutorial_tests.cpp`):** Added `TutorialLesson::LockOn` to `kOpeningPracticeLessons` (9 drills) and unified `stepAttributionLine()` and `tutorialHudText()` via `lessonNumber()` so step counts match (`1`–`9`).
4. **Golden Chicken arena props (`app/src/main/cpp/native.cpp`):** Matched `st.hz` (`0.3f` / `0.4f`) so the 4 `GoldenRacks` render via `composedRackParts` instead of 4 solid yellow blocks, and composed `ShopInteriorKind::TicketMachine` into a multi-part kiosk instead of a plain gray slab in the upper-left quadrant (visually verified via `screencap`).
5. **Screen hue / translucency (`GameActivity.java`, `LiquidGlassDialoguePolicy.java`):** Set `GameActivity` window format to `PixelFormat.OPAQUE` and deepened `liveFight` (`0xE0120E0C`) and `DIALOGUE_FILL_ARGB` (`0xE8121010`).
6. **NPC dialogue persisting into boss fights (`gameplay/session.h`, `GameActivity.java`):** Added `clearNpcDialogueOnFightStart()` (clearing `npcDialogueBanner`, `npcDialogueSpeech`, `npcDialoguePending`, `chats`, and all 8 paged monologues) on fight entry and stopped in-progress Android TTS (`voice.stop()`) on transition into a live fight.
7. **Predictive back & lint/API guards (`GameActivity.java`, `BtTriggerRelay.java`):** Registered `OnBackInvokedCallback` on API 33+ (`this::handleBackPress`, verified with `KEYCODE_BACK` inside `GameActivity`), added explicit `SecurityException` handling and `@SuppressLint("MissingPermission")` on `BtTriggerRelay.send()`, and guarded `AttributionSource.Builder` with API 31+. `:app:lintDebug` and `:app:testDebugUnitTest` pass with `0` errors.
8. **One-shot quest reminders, alternate cues, and WooBox TTS (`gameplay/session.h`, `gameplay/voice_text.h`, `GameHudView.java`, `GameActivity.java`):** Added `questReminderSpokenKey` so each quest objective speaks once (on objective change or explicit recall, never re-speaking past NPCs or across districts), surfaced `Quest:` lines in `GameHudView`'s `questCard`, added a one-shot `Feedback.Event.ChargeReady` haptic pulse on new quest lines, and called `markNpcDialogue(ambientText)` on WooBox inspection.

## Validation Results (`0.1.132-main-ffec13f`)

| Check | Display | Result | Key Metrics |
|---|---|---|---|
| **Checkpoint Sweep (5/5)** | Handheld (`#0`) | **PASS** | `01-after-opening` (`370 ms`), `02-seal-03` (`331 ms`), `03-seal-07` (`329 ms`), `04-seal-14` (`335 ms`), `05-before-susano` (`338 ms`) all resumed `GameActivity`, `0` crashes. |
| **Live Explore (`01-after-opening`, 30 s)** | Handheld (`#0`) | **PASS** | `1920` frames (`16` windows, `target=1802x900`), `callbackHz min 59.99` (`p50 16.673 ms`, `p95 17.606 ms`, `max 21.23 ms`), `sim_ms mean 0.05`, `scene_cpu_ms mean 1.35`, `native allocations 0.0`, `alloc_bytes_per_frame mean 2331`, `GC` `0/2` sampled windows, `Thermal Status: 0 -> 0`, `errors: 0`. |
| **8-player Fight Soak (`probe8`, 180 s)** | Handheld (`#0`) | **PASS** | `10920` frames (`91` windows, `18` callback windows, `target=1802x900`), `callbackHz min 59.98` (`p50 16.697 ms`, `p95 17.992 ms`, `p99 20.461 ms`, `max 25.2 ms`), `sim_ms mean 0.04`, `scene_cpu_ms mean 2.91`, `native allocations 0.0`, `alloc_bytes_per_frame mean 2263`, `GC` in `3/17` sampled windows (`17.6%` <= `25%` DEC-6 bar), `Thermal Status: 0 -> 0`, `errors: 0`. |
| **HDMI Explore (`02-seal-03`) & Back Key** | External (`#5`, `1920×1080`) | **PASS** | Cold launch `372 ms`, fullscreen `1920×1080` verified via `screencap` (Worcester Common + `questCard` visual cue), `KEYCODE_BACK` toggled pause cleanly, `0` crashes. |
| **HDMI 8-player Fight Probe (`probe8`, 60 s)** | External (`#5`, `1920×1080`) | **PASS** | `3720` frames (`31` windows, `6` callback windows, `target=1802x900`), `callbackHz min 59.98` (`p50 16.68 ms`, `p95 17.771 ms`, `p99 18.827 ms`, `max 22.358 ms`), `sim_ms mean 0.04`, `scene_cpu_ms mean 3.05`, `native allocations 0.0`, `alloc_bytes_per_frame mean 2346`, `GC` in `1/5` sampled windows (`20%` <= `25%` bar), `Thermal Status: 0 -> 0`, `errors: 0`. |

## Unverified / Remaining for Owner

- **Interactive DualSense / 2-player wired+wireless playtest:** No DualSense controllers were paired/enumerated in `dumpsys input` during the final HDMI run (`0.1.132`), so physical 2-player DualSense triggers and disconnect/reconnect remain for manual verification.
- **Interactive cutscene & WooBox TTS listening check:** Cutscene video visibility (`TextureView` above `videoBackdrop`) and WooBox/quest TTS pacing were verified by code/build/lint and live UI/perf runs, and are ready for live ear/eye confirmation on the Pixel.
