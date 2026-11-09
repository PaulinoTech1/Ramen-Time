# Boss, audio, feedback and text update — 2026-11-08

Installed on the existing Pixel game: **0.1.2, version code 2**, package `com.ramentime.controllers`. Original signing certificate retained. Replacement installation succeeded; the pulled installed APK matches the candidate SHA-256. No New Game, uninstall, clear-data, package-identity change, new dependency or permission was introduced. The existing post-victory save continued, then the ramen counter opened. Final device state is paused at that counter.

APK: `artifacts/ramen-time-update-20261108-222635-065.apk`

SHA-256: `EF18BAD3E2F1D738A38AA1F82F588B778C6FE2443D40D2B8664ED6CE4A6B4AC7`

## Assessment and contract

High confidence: the installed APK's music paths were malformed, real projectile damage bypassed phase QTE interception, and ground impacts lacked a dedicated rumble signal. Each has a concrete repair and verification. Audio playback is now observed on the Pixel: the final app's MediaPlayer is started and unmuted, with stereo 44.1 kHz output; an earlier same-code observation also shows Vorbis decoding, looping and held audio focus. This is OS playback evidence, not an assertion that a human heard the speaker.

Medium confidence: the boss has more pressure and new counterplay without increased HP. The default skilled solo bot now loses where it previously won, and a passive bot dies sooner. Seed sweeps are mixed, however: the same Arena policy won 5/12 before and 6/12 after. These results do **not** establish a uniformly harder fight or a human win rate. Human acceptance of "extremely difficult but beatable" remains outstanding.

Rendering work is demonstrably reduced, but the exact cause and resolution of the reported phase-II lag are not established by an isolated device measurement. No FPS, thermal, frame-time speedup or physical-rumble claim is made.

| Assumption | Status | Impact if wrong | Validation |
|---|---|---|---|
| Starting equipment at level 1 must retain a winning route | Host witnessed | Unbeatable opening encounter | Full Session bot, normal combat/phase QTE input, no manual equipment upgrades: 6 victories in 12 seeds |
| Difficulty must come from mechanics, not more health | Verified in source/tests | HP sponge or lost compatibility | Per-phase HP remains 600 solo and the inherited 600+450 per additional player; damage values and hitboxes unchanged |
| Update must preserve the existing game and save | Partially verified | Separate app or progress loss | Same package/certificate, `adb install -r`, matching installed hash, original first-install date, continued prior victory/counter state; exhaustive historical-save verification not performed |
| Text changes should preserve authored content and numeric rules | Focused checks | Misleading prices/effects or lost dialogue | Pure Java checks cover prices/fullness, attack hints, metadata removal and unchanged safety wording; counter/pause screenshots inspected |

## Changes

**Audio packaging.** Windows aapt2 produced ZIP names such as `assets/music\hope-battle.ogg`; Android asks for `music/hope-battle.ogg`. The build now extracts generated resources and repacks them through `jar --no-compress`, producing slash paths and actual ZIP_STORED entries. Existing licensed music bytes are unchanged. `tools/VerifyApkMusic.java` verifies entry names, compression method 0 and exact source bytes before installation. Music open failures now log the selected asset and exception type. A short existing-PCM-system ground-impact cue was added; cue playback is closed with the Activity. Music still respects pause, focus and its mute preference; phone volume was not changed.

**Boss mechanics.** Approach times changed from 60/50/45 to 36/30/28 ticks, recovery from 75/60/60 to 48/42/42, and later phase-I flight from 90 to 48. Descent completes before the shorter approach ends. During limited windows in Approach/Flight, a threatening incoming egg can provoke one bounded sidestep per simulation tick. The boss cannot use that evasion in windup, execution or recovery; no invulnerability or enlarged HP pool was added. Flame breath visibly tracks during early windup and locks for the final half-second. The enraged Scream's execution now lasts long enough to reach its already-defined second pulse. Existing attack telegraphs, supplies, damage and health scaling remain.

**Phase QTEs.** Session previously tested zero HP before Arena resolved projectile damage. Arena then reset HP and started Transition in the same tick, so the next Session check missed the QTE. Session now recognizes that started transition too and freezes it until the cinematic resolves. Tests deplete HP with a real projectile in both phases, rather than only presetting zero before the frame. Existing successful-prompt ring exemptions and failure consequences remain.

**Impact feedback.** Landing, dive, teleport impact, thunderclap and transition-ring events emit a dedicated transient ground-impact bit for connected players, independent of whether they took damage. Java maps it to a two-part GroundSlam waveform. Ordinary throw/pickup feedback cannot immediately cancel that waveform. Existing enabled/intensity/reduced-feedback preferences still apply. This is standard Android controller vibration, not advanced DualSense trigger support; physical output requires owner confirmation.

**Phase-II rendering.** Warning rings now use one fixed-size annulus submission: 192 vertices and one draw/upload instead of 1,152 vertices and 32 draw/uploads. The ring's position, radius and visible thickness are retained. This applies to the burnt-egg and flame-zone rings as well as other arena rings. The existing NDK build now uses `-O2`; strict warnings, stack protection, RELRO/NOW, 16 KiB ELF alignment and debug symbols remain. No fast-math or weakened checks.

**Game text.** `GameHudView` provides a compact card with distinct title/body hierarchy, boss health bar, party readouts, readable selection styling and a visible Pause/Resume control. Combat copy gives an attack and short counter; recovery explicitly suggests attacking. Pause menus no longer repeat the full combat dump. The counter shows each food's ticket cost and fullness separately, with a Cook section for the original dialogue. Dialogue metadata is hidden from presentation; authored speech and safety wording remain. Decorative fictional phone/address text is omitted from the counter banner. Longer panels still scroll. Touch actions use readable case and contrast. The lobby leads with Continue/New Game and puts hardware diagnostics under Controller settings. The same installed app is labeled Ramen Time.

## Files

- Gameplay: `gameplay/bosses/golden_chicken.h`, `gameplay/arena.h`, `gameplay/session.h`, new `gameplay/telegraph_ring.h`.
- Android: `app/src/main/cpp/native.cpp`; controllers Java files `Feedback`, `AndroidFeedback`, `MusicController`, `CuePlayer`, `GameActivity`, `ControllerActivity`, new `HudText` and `GameHudView`; the compatibility manifest's application label.
- Build: `tools/build-controller-diagnostics.ps1`, `tools/build-native-direct.ps1`, `tools/prepare-pixel-update.ps1`, new `tools/VerifyApkMusic.java`.
- Tests/wiring: `tests/phase_cinematic_tests.cpp`, `tests/baseline_difficulty.cpp`, new `tests/boss_feedback_tests.cpp`, `tests/run-boss-feedback.cmd`, `tests/java/HudTextChecks.java`, `CMakeLists.txt`, `tools/verify-gameplay.ps1`.

No save schema was changed. New feedback flags and presentation views are transient. Existing keys and app-private storage are retained. Source backups are local under `.tools/boss-feedback-backup`; the original source directory outside this workspace was not edited.

## Verification

Passed: direct SDK/NDK APK build, Java compilation targeting 17, ARM64 `-Wall -Wextra -Werror` compilation/linking, zip alignment/signature, existing signer/package/version checks, both exact uncompressed music assets and **156/156 JNI bindings**. Final `adb install -r` returned Success; pulled installed hash matches. Installed first-install date remains 2026-11-06 23:36:07, and package enumeration shows only the original Ramen Time package.

Passed under MSVC C++20 `/W4 /WX /O2`: **12 focused suites** — boss_feedback (204 checks), boss, phoenix, poltriumph, nightmare, phase_cinematic (75 checks), fourth_egg, qte, cinematic, checkpoint, session_integration and progression. The real-projectile phase regression failed before the repair and passed after. The registered boss-feedback runner and PowerShell syntax checks also pass.

Passed: **30 standalone Java presentation checks** for copy, bounds, party recognition, recovery advice, food price/fullness values and safety wording. The APK music verifier checks actual ZIP method 0, rather than equating a zero compression level with ZIP_STORED.

Difficulty evidence: corrected default Arena baseline before retuning won in 46.8 seconds with 63 damage; final default policy loses in 40.1 seconds. Passive solo defeat moves from 23.0 to 17.5 seconds. The broader identical-seed Arena sweep changes from 5/12 to 6/12 wins, so no aggregate win-rate increase in difficulty is claimed. A separately compiled full Session witness, with starting loadout and live successful QTE inputs, wins 6/12; every winning witness asserts that both transition cinematics triggered. These are deterministic simulation results, not human or Pixel playthrough results.

Important measurement correction: the old baseline allocated six BossState counters for seven enum states. Transition indexing wrote out of bounds and corrupted adjacent telemetry. The array is now seven entries. Only the corrected pre-change log is used for comparisons; earlier hit-rate figures from the faulty counter layout must not be reused.

Pixel checks: Continue loaded the saved post-victory state, market/counter navigation worked, new pause/lobby/counter text was visually inspected, and final music playback is started/unmuted/stereo 44.1 kHz for the app PID. Final pause was verified by a fresh UI dump and screenshot. No new campaign, purchase or fight restart was selected. Earlier animated UI dumps could not become idle; screenshots and subsequent fresh paused dumps were used instead of treating stale XML as proof.

Initial resolved failures are retained in evidence: missing checkpoint include in the new regression's first compilation; Windows PowerShell ZIP assembly loading; and a normalization attempt that produced deflate entries rather than ZIP_STORED. The package guard rejected the latter before installation. No compiler checks or tests were disabled.

Not run: full Gradle/lint/JVM suite, exhaustive repository regression, sustained or isolated phase-II device performance benchmark, complete human playthrough, all dialogue/quest screens, accessibility audit, all controller configurations or physical rumble/audio acceptance. Save crash durability and every historical record were not independently verified. The old APKs are retained; they are not a private-save backup.

## Evidence and next test

Build: `docs/evidence/pixel-update-20261108-222635-065`. Tests, comparisons, installed hash, audio state and screenshots: `docs/evidence/boss-feedback`. The final screenshot pair is `final-counter-readable.png` / `final-left-paused.png`.

Next owner test: rematch the first boss using the existing campaign. Check that each ground impact can be felt, both phase prompts appear, flame/burnt-egg attacks remain smooth, the boss's dodges leave punish windows, and the short HUD cues are useful during combat. Human difficulty and the reported lag remain acceptance items, not closed claims.
