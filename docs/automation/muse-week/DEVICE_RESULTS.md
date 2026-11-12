# DEVICE_RESULTS.md — Operation Seven-Day Autonomous Development

Android device evidence. Classify each target as physical or emulator. Do not report emulator measurements as physical Pixel performance.

## Targets

- **Physical Pixel 10 Pro XL (Boss's personal phone):** Serial 58270DLCQ004Q8. Connected via Wi-Fi adb to home PC (ps5killer, 100.73.67.109). Apps: `com.ramentime.controllers` v0.1.26 (Boss's original, home-key signed, untouched, label "Ramen Time"); `com.ramentime.game` v0.1.20 (NPC-detail build, muse-build signed, label RT_2). Sunday playtests are Boss's hand. Do not require it for routine development.
- **Emulator (Pixel 10 Pro XL profile):** BLOCKED. See BLOCKERS.md. No AVD created yet.

## Device evidence

- (No device runs yet this week. Add screenshots, logcat excerpts, and results here.)

## 2026-11-11 ~07:56 EST — Android toolchain verification (home PC)
- Android Studio installed at C:\Program Files\Android\Android Studio (jbr/ present, java.exe verified).
- adb (standalone platform-tools in muse-build Temp) sees both devices: Pixel 58270DLCQ004Q8 (Wi-Fi adb) and emulator-5554.
- Emulator classification (verified earlier): generic sdk_gphone16k_x86_64, SDK 37 (Android 17), x86_64 ABI, NOT a Pixel 10 Pro XL profile. Weekday functional testing only.
- Pixel classification: physical Pixel 10 Pro XL, real device. Sunday playtests are Boss's.
- Gradle build BLOCKED from muse-build account on home PC: SDK lives under C:\Users\PS5Killer\AppData\Local\Android\Sdk, muse-build cannot read PS5Killer's folders (Access denied, same limitation as work PC dalex). Work PC (full SDK, staged build, Gradle) remains the build host when reachable; currently unreachable (powered off / deep sleep).

## 2026-11-12 ~06:23-06:29 EST — Hardware pass on installed RT_2 (Nov 10 build), STOPPED EARLY (Boss took the phone)
- Build: com.ramentime.game v0.1.20 (20), Nov 10 build. Predates ALL Nov 11 work. Original com.ramentime.controllers v0.1.26 verified untouched; nothing installed/uninstalled/reset.
- Launcher activity (verified from resolver table, NOT guessed): com.ramentime.game/.controllers.ControllerActivity. The .GameActivity component guess was wrong; use ControllerActivity for future passes.
- Save: Continue loaded into a PAUSED Golden Chicken opening fight at the Market, Phase I, 567/600 HP. Pause menu: "Next: Take the east gate to the Canal District."
- VERIFIED: boss-fight health bar. After Resume + Interact (P1 June joined, 90 HP), live-fight shot shows the top HUD boss bar ("The Golden Chicken, Phase I, 567/600") AND June's green in-world health bar. Evidence: ~/workspace/rt2-after-interact-2026-11-12.png; clean pre-join boss bar: ~/workspace/rt2-bossfight-healthbar-2026-11-12.png.
- NOT VERIFIED: exploration health bar hidden (one distant ambiguous shot, small green mark unidentified). NOT CAPTURED: Geno/Dev/Vance/Priya/Ben/Kelley couple. NOT MEASURED: frame times (no gfxinfo/RamenProbe captured).
- UNEXPLAINED TRANSITION (honest unknown): after Pick Up Eggs + 5 right-half taps, the scene changed to an exploration-like NPC view. Five taps cannot plausibly deal 567 HP across 3 phases; no crash in logcat. Mechanism unverified; needs a re-run with attention to the transition.
- Thermal (short session ~6 min, NOT a soak): battery 33%, 26.9 C, discharging, health good; virtual skin ~28.8 C, SoC ~30.1 C, no throttling.
- Logcat: no FATAL/AndroidRuntime/game death in the 150-line + 400-line windows checked (limited windows, not a full-session clean bill). One unrelated system-service TransactionTooLargeException.
- Pass stopped per the hard limit when Boss took the phone (~06:27-06:29, foreground switched to chat, message being composed). No input driven after; the one chat-UI screenshot was deleted. Game process alive in background (pid 25377).
- Screenshots kept: rt2-lobby, rt2-continue, rt2-exploration (misnamed, boss fight + volume overlay), rt2-bossfight-healthbar, rt2-fight-joined, rt2-after-interact, rt2-fight-throws (all ~/workspace/rt2-*-2026-11-12.png).
- Remaining for a future pass (when Boss sets the phone down): re-enter from Continue, determine the fight-to-exploration transition, exploration no-health-bar shot at readable range, Geno/Dev/Vance/Priya/Ben + Kelley couple shots, frame times + longer thermal soak.

## 2026-11-12 ~06:48-06:59 EST — Resumed hardware pass (Nov 10 build), STOPPED EARLY (Boss took the phone, LinkedIn foreground)
- Entry: Continue loaded into a PAUSED Market EXPLORATION scene (pause menu "Next: Take the east gate to the Canal District."). The save NO LONGER loads the Golden Chicken fight; the morning transition persisted.
- TRANSITION MECHANISM (save decode, read-only run-as, market-campaign.xml written 06:31 EST): RTWORLD 6 exploring=1 area=Market (only Market visited); RTOPEN 4 stage=2=Fight line 9/9 entranceTicks 240/240 arrivalPage 3/3; RTARENA 5 still 567 HP Phase I; RTBOSS 1 all zeros; RTCLOCK 1 day 1 minuteOfDay 1106 = 18:26. Conclusion: morning inputs exited the opening fight into exploration WITHOUT winning (arena record untouched, zero defeats). Save now holds a contradictory state (opening Fight + stale arena + exploring=1); the game honors exploring. Exact tap-to-handler mapping NOT established (fight unreachable from this save). Code question queued: how the opening exits on input, and whether stale arena state can re-trigger.
- EXPLORATION HEALTH BAR: CONTRADICTED. Joined P1 June carries a green bar with black backing above her head in live exploration, visually identical to the verified fight bar (4x zoom settles it). "Health bar only in boss fights" (32f79171) does NOT hold in this build's exploration view on device. Morning fight-half verification stands. Code decision queued, not a re-shoot. Evidence: ~/workspace/rt2-playerbar-zoom-2026-11-12.png, ~/workspace/rt2-joinmove-2026-11-12.png.
- NPC CLOSE-UPS: NOT CAPTURED, clock-gated. At 18:26 every roster window has closed (all end by 18:00, hour strictly less than end). Clock runs 1 game-min per real second of foreground play; the 12:00-16:00 Day 2 all-present window needs ~18 min foreground play from 18:26. Market cook re-confirmed; 4 stationary unidentified figures + 2 wandering pedestrians observed; no Geno signature seen. Contact sheet: ~/workspace/rt2-market-figures-2026-11-12.png.
- FRAME TIMES (dumpsys gfxinfo, Market exploration, mostly static): 2743 frames, 3 janky (0.11%), p50 5 ms, p90 5 ms, p95 6 ms, p99 7 ms, 0 missed vsync, 3 frame-deadline missed, GPU p50 1 ms, p90/95/99 2 ms. Not a boss fight or dense scene.
- THERMAL SOAK: NOT DONE (~11 min foreground with pauses; no reading taken). Do not reuse the morning 26.9 C short-session reading as a soak result.
- LOGCAT: no FATAL/AndroidRuntime/ramentime lines in the 800-line window checked (limited, not a full-session clean bill).
- DRIVING NOTES: hold touch buttons (input swipe holds 1200-1500 ms) to move; quick taps barely move. Left-half swipe direction mapping unreliable; prefer buttons. Pause menu does NOT respond to touch (highlight stuck on Resume; only the Resume button works); Character screen + in-game clock unreachable by touch in this build (possibly the H3 gap G2 fixed; verify on the new build). Gate route: Market east to Canal, Canal east to Kelley. Canal targets Dev (-3,0), Vance (3,2), Priya (0,2). Kelley: Ana+Ben (0,0). Market: Geno (-3,4). Last verified frame: player west side (rt2-rightbtn-2026-11-12.png); 3 Right holds after it UNVERIFIED; re-verify position on entry.
- Stop: foreground switched to LinkedIn ~06:59; no input driven after; the LinkedIn screenshot was deleted from VM, phone, and PC temp. Game alive in background (pid 6429). Nothing installed/uninstalled/reset; controllers untouched; Spotify left paused; findme.wav left in place; no setting changed.
- Remaining for a future pass (needs another handover): re-verify position; advance clock to Day 2 12:00-16:00 via foreground play (verify via background-save clock read); capture Geno/Dev/Vance/Priya/Ana+Ben; 15+ min thermal soak; decide the exploration bar in code.
