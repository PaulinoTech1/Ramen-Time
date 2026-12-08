# Ramen Time — Pixel 10 Pro XL Hardware Certification @ `58eddb6`

- **Date:** 2026-12-07 (16:39–17:25 local)
- **Build:** `main` @ `58eddb6`, side-by-side debug APK `com.ramentime.hwtest` `0.1.74-hwtest` (versionCode 74). The primary `com.ramentime.game` install was not touched; other Ramen Time packages were force-stopped before every launch (single-window rule).
- **Device:** Pixel 10 Pro XL (`mustang`), PowerVR D-Series DXT-48-1536, OpenGL ES 3.2 build 26.1@6967606, wireless ADB.
- **Display:** external HDMI `V156F1` 1920×1080@60, physical id `4639601891589404417`, logical `mDisplayId=24`.
- **Input:** two virtual USB HID gamepads (`HWCertPad1` 4660/16386, `HWCertPad2` 4660/16387) via `adb shell hid -`, plus one real Telink wireless keyboard/mouse receiver attached to the phone.
- **Evidence folder:** `docs/validation/hardware/2026-12-07-hwcert-58eddb6/` (screenshots, `logcat-*.txt`, `*.mp4` HDMI recordings, `frames-*` extracts, `tools/hwd.py` + `hwc.py` + `soak.py` driver).

All results below are **`PIXEL_DEVICE` / external 1080p HDMI**. Handheld was **NOT_RUN** (not requested).
Launches 1–2 were the default freeform desktop window; from Test 4 on, launches used `--windowingMode 1` (fullscreen).

## Summary

| # | Area | Result |
|---|---|---|
| 1 | Title screen and drawers | **PASS with defects** (D1–D3) |
| 2 | 5-step Practice Rooster warm-up | **PASS** (O1, O2 observations) |
| 3 | 20-Lesson Field Manual and moving target | **PARTIAL**: target and P2 colour flash PASS; hit callout and scoreboard **FAIL** (D4); rim tint **FAIL** (D5); P1 attribution NOT_VERIFIED |
| 4 | Opening Golden Chicken, stagger, Combat HUD | **PARTIAL**: Combat card present; bronze/gold rim **FAIL** (D6); stagger NOT_RUN (harness limit H1); boss-fight HUD layout **FAIL** (D7, owner-reported) |
| 5 | Tabbed counter hub and economy | **PASS with defect** (D8); broth unlock and Bowl Builder tip NOT_RUN |
| 6 | Living Worcester, traversal, stalls | **PARTIAL**: pets and gate crossing observed; scooter zoom, dust, arrow, Act banner, booths, R3 modifier NOT_VERIFIED / NOT_RUN |
| 7 | Performance, graphics, thermal | 60 Hz **PASS**; 0 crashes **PASS**; 0 `gl_error` **PASS**; `gc_count=0` **FAIL** (D9); 15-min soak **PASS** (log coverage caveat) |

## 1. Title screen and drawers (`ControllerActivity`)

| Check | Result | Evidence |
|---|---|---|
| Campaign banner, fresh | PASS: `Fresh Campaign · Start at 160 Green St, Worcester Public Market` | `t1-00-title-fresh.png` |
| Campaign banner, saved | PASS: `Saved Campaign · Act I: Lunch Rush on Green St · Day 1 · Bosses Defeated: 0` | `t1-14.xml` |
| Compact party status; no 12-row diagnostic wall at boot | PASS | `t1-02-p2-join.png` |
| P1 and P2 join via virtual USB HID (Cross) | PASS: `Co-op Party Ready (2 players)`, P1/P2 Ready | `t1-02-p2-join.png` |
| Co-op Party & Profiles open/close (Cross/Circle) | PASS: 12-player roster | `t1-04-coop-drawer-open.png` |
| Extras & Arcade (Boss Suite, Ramen Party) | PASS | `t1-09-extras-open.png` |
| Controller settings open/close | PASS: lists both HWCert pads and mappings | `t1-06-extras-open.png` (opened Controller settings) |
| Fullscreen title card | **FAIL** (D2) | `t4-02-title-fullscreen.png` |

## 2. Practice Rooster warm-up (Phase 1.2)

PASS. On Arrival Page 1 (`New here? Press Circle for moves practice`), Circle launches the live 3D Practice Rooster, not the manual (`t2-01`, `t2-02`).
Observed: real walking; egg pickup from the glowing rack; HP 180→150→115→0; HUD `Step 1/5`→`5/5` (`t2-04`, `t2-07-throw-a`, `t2-08`, `t2-09`); orange telegraph zone during Step 3. Completion returns to Arrival Page 2 (`t2-11`).
- Eggs in flight: seen in Test 3 recordings (`t3c-p1-hits.mp4`), not in this step's still screenshots.
- Hit flash in the hitting player's slot colour: NOT_VERIFIED here (still capture too slow; the step-5 recording failed due to a harness path bug). Verified in Test 3 for P2.

## 3. 20-Lesson Field Manual and moving target (Wave 2 Slice 6)

- Pause → Settings → `20-Lesson Field Manual` opens Lesson 1 of 20: PASS (`t3-03`).
- Moving practice target: PASS. Tracked x positions 1192 → 1242 → 928 → 1298 px, with depth change, over 3 s (`t3-04-target-*.png`).
- P2 hit: plate and ring flash in **P2 orange**: PASS (`frames-t3/hit-zoom.jpg`, `t3b-hits-lesson7.mp4` frames ~90–150 and 510–570).
- `"P2 HIT THE TARGET!"` + scoreboard: **FAIL** (D4).
- Liquid-Glass rim accent tint on hit: **FAIL** (D5). Rim colour sampled every frame stays constant.
- P1 attribution: NOT_VERIFIED. 9 P1 throws all missed the moving target (`t3c-p1-hits.mp4`).

## 4. Opening Golden Chicken, stagger, Combat HUD (Wave 2 Slice 7 + Phase 6)

- Combat Tactical HUD: compact dark card, top centre, with phase bar (`Phase 1 · 962/1050`), party line and `P2 hit!` / `P3 hit!` callouts: PASS (`t4-12-fight-a.png`, `frames-t4/sheet-fight.jpg`).
- Bronze rim / bright-gold-on-stagger rim: **FAIL** (D6).
- 150-tick stagger window, stars, +30 %, chime: **NOT_RUN** (H1).
- Revive-cover rings and downed markers: observed (`sheet-fight.jpg` frames 144–720). Broth Flow and co-op setup +25 %: NOT_VERIFIED.
- The opening fight is a scripted loss. The party wiped in about 12 s (`t4-golden-chicken-fight.mp4`), then Chef Geno's "You're cooked" scene played (`t4-14`).

## 5. Tabbed Kuru Kuru counter hub and unified economy (Phases 2–3)

- Hub mode card with `TABS (Left/Right): [ORDER] EAT & TRAY KITCHEN & REGULARS HEAD OUT & ACTION`: PASS (`t5-02`).
- **Left stick** Left/Right jumps across all 4 tabs and wraps both ways (Order → Eat Ajitama → Cook a bowl → Leave counter → Order; Left from ORDER → Leave counter): PASS. **D-pad does not switch tabs**: D8.
- Ramen Passport readout `0/10 shops sampled`: PASS.
- Unified economy: `+2 Noodle Tickets from fresh house broth!` after the first cook (`t6-00-market.png`); tickets 8 → 10 persisted across relaunch (`soak-start.png`): PASS.
- One-time Counter Tip: NOT_OBSERVED (no tip text seen on first post-fight visit).
- Cooking broth unlock (2/4 cooks) and Bowl Builder tip: NOT_RUN. The heat-band minigame (80–95) could not be held reliably with timed HID pulses: doneness reached about 69 %, and one run overshot to 93 heat with 64 % scorch.

## 6. Living Worcester, traversal, diegetic stalls (Waves 1–2 + Phases 4–5)

- Street pets: a dog roams and repositions near the party; `P2 (Theo): Press X to pet Mochi the calico cat` with the cat beside the party (`t6-08`): PASS (follow behaviour observed; return-visit recognition NOT_RUN).
- Waving chefs: chef NPCs present in the Market (`t5-01`). The wave animation was not specifically verified.
- West gate → Canal Ramen District (Green / Harding link): crossing **happened** during the soak's stick-only roaming (no Confirm in the soak script), which led into a Kettle Warden gate fight (`t7-user-kettle-warden-hud.png`). That supports `autoCrossOpenStreets`, but the crossing frame was not recorded. My earlier manual attempts at 17:07–17:08 did not cross: likely player positioning, not a confirmed defect.
- Scooter speed-camera zoom, wheel-kick dust, intent-coloured wayfinding arrow, dusk lanterns, Act I arrival banner: NOT_VERIFIED. The scooter did not visibly mount (HUD kept `WALKING`), and the arrival banner was not on screen when captured.
- Ajitama Toss booth, Sparring Mat, R3 Chef's Special: NOT_RUN (the R3 modifier needs a liberated boss spot; 0 bosses defeated).

## 7. Performance, graphics, thermal

Aggregate over **30 unique `RamenPerf` windows** (600 frames each), all on HDMI:

| Metric | Requirement | Measured | Result |
|---|---|---|---|
| callbackHz | ≥ 59.5 | min **59.49**, mean 59.94 (1 window below, during the opening fight) | PASS (marginal, 1/30) |
| callback_ms p50 | ≤ 16.7 ms | max **16.69 ms** | PASS |
| gc_count | 0 | **12 of 29** sampled windows had `gc_count=1` | **FAIL** (D9) |
| crashes | 0 | 0 `FATAL EXCEPTION` | PASS |
| gl_error | 0 | every `RamenGfx` line `gl_error=0` | PASS |
| Frame spikes | — | worst `max=109.75 ms` (opening fight 16:55:59); soak worst 22.5 ms | note |

Render target logs as `1600x900` (Render Quality: Balanced), upscaled to 1080p.

**15-minute sustained soak** (17:10:00–17:25:00, fullscreen + `perfProfile`, two pads roaming, scooter toggles, throws, one Kettle Warden fight):

| Point | Battery | Battery temp | Thermal status | VIRTUAL skin sensors |
|---|---|---|---|---|
| Start 17:09:59 | 65 % | 27.9 °C | 0 | 37.08 / 29.62 °C |
| Mid 17:17:32 | 62 % | 28.8 °C | 0 | 37.08 / 30.19 °C |
| End 17:25:00 | 60 % | 29.2 °C | 0 | 37.08 / 30.59 °C |

The end-of-soak `RamenPerf` windows (17:24:01–17:25:01): 59.98–60.00 Hz, p50 16.64–16.67 ms, max ≤ 22.5 ms. **Caveat:** the logcat ring buffer kept only the last ~60 s of perf windows, so start and mid `RamenPerf` windows for the soak are not on record; the thermal readings above are. Result: no thermal throttling (status 0 throughout), +1.3 °C battery over 15 min.

## Defects

**D1 (minor) — Drawer close loses focus.** Closing *Co-op Party & Profiles* or *Extras & Arcade* with Circle moves focus to *Continue game*; *Controller settings* keeps focus. Repro: title → D-pad to Co-op → Cross → Circle → focus is on Continue (`t1-05b`, `t1-10`).

**D2 (minor, visual) — Title not a full-screen card.** In fullscreen 1080p the dark panel ends at about y=670; the lower third is the default grey theme background, and the status bar stays visible (`t4-02-title-fullscreen.png`). In freeform windows the bottom of the window is also grey (`t1-00`).

**D3 (minor, copy) — Misleading "New game" warning.** On a fresh campaign, *New game* warns "Your saved campaign will be erased", and *Continue game* is offered (and starts a new run) with no save present (`t2-00b`).

**D4 (major) — Target-hit callout never shown.** `P2 HIT THE TARGET!` and the per-player scoreboard never appear on device, despite several confirmed P2 hits in Lessons 6 and 7 (`t3-p2-target-hits.mp4`, `t3b-hits-lesson7.mp4`: HUD text unchanged across 599 frames). Likely cause: `Session::tutorialTargetHitBanner()` (`gameplay/session.h:407`) has no caller; the callout is only written to `ambientText` (`session.h:5164`), which the Moves-Practice HUD does not show, and Lesson 6 completes on the same hit.

**D5 (minor) — Rim accent tint not visible.** The Liquid-Glass rim never tints on a target hit. The accent is set only on the tick where `lastTargetHitTicks==90` and is overwritten by the Dialogue-mode stroke on the next HUD refresh (`GameActivity.java:906` vs `:914`).

**D6 (minor, visual) — Combat card rim wrong colour.** The rim samples as neutral grey, about RGB(160,157,156), for the whole fight (frames 0–725 of `t4-golden-chicken-fight.mp4`). Expected bronze `#CCA86A28` (about RGB(138,89,37) composited), turning gold `#FFD24C` on stagger.

**D7 (major, UX) — Boss-fight HUD takes over the screen (reported by owner during the soak).** In the Kettle Warden fight (Canal Ramen District, reached via the Market west gate), the HUD is the tall, narrow, full-height exploration card: quest text, the full boss-mechanics paragraph, the street schematic, the gate list and tips. It covers the left fifth of the screen top to bottom and still overflows. Expected: a wide, short combat strip with minimal information (boss name and HP, phase, party status, one prompt), as the Golden Chicken fight's top-centre card does. Evidence: `t7-user-kettle-warden-hud.png` (captured just after the wipe). The same full-height text wall also appears during Market exploration (`t5-01`, `t6-02`).

**D8 (minor) — D-pad doesn't switch counter tabs.** D-pad Left/Right (both HID hat and `KEYCODE_DPAD_*`) does not move counter tabs, although the HUD reads "D-pad / left stick: choose". Only the left stick switches tabs. `stepCounterTabCursor()` (`gameplay/complete_game_cohesion.h:172`) has no caller; the tab change seen comes from the existing cursor logic.

**D9 (perf) — GC during play.** `gc_count=1` in 12 of 29 windows (alloc 1.8–29 KB/frame), which fails the `gc_count=0` criterion. Associated frame spikes reach 43–110 ms during the opening fight.

**D10 (minor, visual) — Ghost HUD backdrop.** A translucent backdrop strip extends from the HUD card down to about y≈1005 on the left of the screen even when the card is short (`t2-01`, `t4-03-street.png`, `t6-00-market.png`).

**D11 (nit) — Double focus marker in Settings.** The focused Settings row shows two markers: `› > UI Scale: Normal` (`t3-01-settings.png`).

## Observations (by design, flagged for review)

- **O1.** Practice Rooster Step 3 ("press Dodge when the Rooster rattles") also completes when the wind-up ends without a dodge (`gameplay/tutorial_boss.h`, `recoveryTicks>0`).
- **O2.** Steps 2 and 5 count any R1 press as a hit, so the boss loses HP even on a miss.
- **O3.** The Telink wireless keyboard/mouse receiver is counted as a registered gamepad (`registered: 3/12`).
- **O4.** HUD reading via `uiautomator` (~4 s per dump) let the scripted opening fight start and wipe the idle party on the first pass; the fight was re-run.

## Harness limitations

- **H1 — No analog triggers on the virtual pad.** With Charge mapped to R2, `GameActivity` reads the analog trigger axis (`GameActivity.java:1033`). The virtual HID descriptor has no trigger axis, so full-charge throws (and therefore stagger) could not be produced. Fix for the next run: add a Z/RZ or brake/gas axis to the descriptor.
- **H2 — Logcat buffer.** Enlarge the buffer (`adb logcat -G 16M`) or stream to file during soaks.
- **H3 — Input focus.** At 16:59 input focus moved to the phone's launcher (presumably a touch on the phone). Testing paused, resumed after owner confirmation, and every later burst checked focus.

## Device state after testing

`com.ramentime.hwtest` remains installed and was force-stopped. `screen_off_timeout` was already 1800000 and is unchanged. No `hid` processes are left on the device.
