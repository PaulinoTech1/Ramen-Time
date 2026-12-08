# Tutorial refinement and certified-defect fixes (refinement-prep-2026-12-07)

- **Date:** 2026-12-07
- **Base:** `game/main` @ `42f9655`
- **Work:** Started by the Antigravity agent (Gemini). Claude finished verification and the build gates after that session ended mid-build.
- **Owner's request:** the companions skip through the tutorial too quickly; each step must be spoken aloud, crediting the character who does it; skipping must stay possible, but only through a button the player won't press by accident; move the game closer to a finished product.

## What changed

### Tutorial (Practice Rooster warm-up and the 20-lesson Moves Practice)
- **Companions can't advance the tutorial.** During either tutorial, NPC crew (Theo, Wren) get zeroed input and are excluded from the presence mask that completes steps. They stand by as spectators. Only human players' moves, throws, dodges and guards count (`session.h`, `tutorial_boss.h`, `moves_tutorial.h`).
- **Steps can't chain past in one frame.**
  - Each Practice Rooster step has a 35-tick minimum dwell.
  - Every step requires releasing the button and pressing it fresh.
  - Step 1 needs about 0.65 m of real walking.
  - Step 3 needs an actual dodge during the rattle. It no longer completes when the wind-up simply ends (observation O1).
  - Steps 2 and 5 need an egg that actually hits, not just any R1 press (O2).
  - Step 4 needs Guard held for 20 ticks, or a real revive.
  - In Moves Practice, card lessons advance only on a fresh Confirm (`interact`). An R1 throw (`fire`) carried over from a live lesson no longer skips the next card.
- **Spoken steps with attribution.**
  - The Practice Rooster narrates its own steps ("Practice Rooster: Step 2 of 5. …").
  - Moves Practice is narrated as "Coach: …" with its own TTS pitch.
  - Each spoken step and HUD card begins by crediting who finished the last one, e.g. "June (P1) completed Step 2: Grab and Throw!" or "… skipped Lesson 3: Aim."
  - Speech is keyed to step changes rather than timers, so a line isn't cut off and restarted mid-sentence (`voice_text.h`, `VoicePolicy.java`).
- **Deliberate skip.** Skipping a step or lesson now takes Guard (L1) + Explore/Aim (L2) held together for 1.5 s, starting from a fresh press of both.
  - This replaces "hold Charge/R2 for 1 s", which collided with charging a throw.
  - In Moves Practice it replaces "hold Confirm for 2 s".
  - The HUD shows "Hold {Guard} + {Explore} to skip warm-up" and a "Skipping…" state while the hold is in progress.
- Exploration can't be opened while a tutorial or the Ajitama Toss is running ("Finish moves practice first.").

### Defects from the 58eddb6 hardware certification
| Defect | Fix |
|---|---|
| D1 Drawer close loses focus | Closing Co-op or Extras returns focus to that drawer's own button (`ControllerActivity.java`). |
| D2 Title not full-screen (partial) | The lobby re-applies immersive mode whenever it regains window focus. The grey lower third is not addressed. |
| D3 Misleading New game / Continue | *Continue game* is hidden when there's no save, and focus starts on *New game*. |
| D4 Target-hit callout never shown | The Moves-Practice HUD now uses `fieldManualHudText()`, which adds "P2 (Theo) HIT THE TARGET!" and a per-player scoreboard. The JNI hit cue stays active for the banner's whole lifetime instead of a single tick. |
| D5 Rim accent tint not visible | The hit accent colour is kept for 900 ms instead of being overwritten on the next HUD refresh. |
| D6 Combat rim colour | The stagger cue now stays true for the whole stagger (the chime still fires once, on the rising edge), so the rim turns gold for its full duration. The bronze stroke is also slightly thicker. |
| D8 D-pad doesn't switch counter tabs | Menu controls gained a horizontal axis (hat or D-pad keys), so D-pad Left/Right moves the counter tabs. |
| D9 GC during play (partial) | Per-frame JNI strings are cached (`cachedJString`) instead of allocated every frame. `gc_count` has not been re-measured on device. |
| D11 Double focus marker (likely) | `HudText` now collapses one or more *leading* `>` markers into a single `›`. The certified case read `› > UI Scale`; whether this removes it depends on how the Settings row is built, so confirm on device. |
| O3 Keyboard receiver counted as a pad | `Controllers.gamepad()` ignores keyboard/mouse receivers that have no stick axes or gamepad buttons. |

D7 was already fixed in `e256d95`. D10 (ghost backdrop) was not changed.

## Gates (host, MSVC Release, run by Claude 2026-12-07)
- New `tutorial_refinement_tests`: **34/34**. Covers companion isolation, anti-chain pacing, multi-player attribution and the L1+L2 skip.
- `moves_tutorial` 433, `voice` 6,418, `overhaul_contract` 111, `aaa_wave2_contract` and `complete_game_cohesion` ALL PASSED.
- `party_text_sweep`: PASS (611 unit checks + 1,422 count-1 strings, 0 group-address violations, 0 token leaks). The session ended with 16 "together" violations in solo tutorial text; the agent's last edits fixed them, and this run confirms it.
- `profile_bench`: `HOST_BENCH_CHECKSUM=3329`, unchanged.
- **Full suite:** 282/319 pass, 37 fail. `main` @ `42f9655`, built and run the same way, fails **the identical 37** (281/318). Their failure output matches line for line apart from one timing line, so there are **0 new regressions**.
- Java host checks: all 22 suites pass.
- Android: `assembleDebug` arm64 with `-Werror` succeeds. Side-by-side build `com.ramentime.hwtest` `0.1.79-refine` (versionCode 79). **Not installed.**

## Not verified on device
None of this has been run on the Pixel yet: TTS delivery and pacing, the L1+L2 skip on a real DualSense, the D1–D11 visual fixes, or `gc_count` (D9). The next step is the round 2 hardware handoff (`handoffs/pixel_hardware_testing_handoff.md`) on this build, plus a solo and a Crew-ON pass through the Practice Rooster and Moves Practice.
