# Ramen Time Overhaul — Baseline Audit & Implementation Status

**Pinned starting commit**: `PaulinoTech1/Ramen-Time` `main` @ `32890c9946b1bc31bd272e05bf91421da90e6a97`

## Workstation integration scope

The ZIP was applied to the existing local Ramen Time development checkout. The implementation status below came with the archive. Its policy and unit-test results cover less than the live feature descriptions suggest.

- The active renderer consumes the arena dressing table and the supplied egg-scatter conditions. Arena collision, encounter-specific audio cues and roster-based lane scaling still need gameplay wiring. The Golden Chicken entrance still has its original scatter call.
- The Practice Rooster state is available in `Session`, but the existing tutorial path does not start or tick it. The dialogue policy is available to the app, but the Android HUD does not call it.
- Exploration calls the regroup action. It repositions walkers directly. Revive cover, egg sharing and teammate attack bonuses have helper implementations and still need live combat integration.
- This slice adds no connected-city route or traversal overhaul. The Brine relocation is a targeted gate-clearance change.

## Phase 0 Baseline Findings & Fixes
- **Known Lake East Gate / Brine Matriarch Overlap**: `QuinsigamondLake` east gate `(6,0)` overlapped `kLakeShallows` `(5,2)` (`d^2 = 5.0 < 9.0`). Fixed by relocating `kLakeShallows` to `(3.2, 4.2)` (`d^2 = 25.48 > 9.6`), keeping Lake <-> Shrewsbury Street open and `kGateGuards` consistent.
- **Egg Scatter Audit (`native.cpp`)**: `drawRegionalFight()` previously called `drawEggScatter(1)` unconditionally on all regional, pig, rematch, and Susano fights, and the campaign Golden Chicken fight also drew floor scatter. Centralized all scatter decisions in `gameplay/egg_scatter_policy.h` (`EncounterKind::OpeningTutorial` is now the sole floor-egg-scatter encounter; all other 19 boss fights use readable themed supply racks).

## Implemented Overhaul Slices (Phases 1–4 Code)
1. **Egg Scatter Encounter Rule** (`gameplay/egg_scatter_policy.h`, `app/src/main/cpp/native.cpp`): Single-source-of-truth `encounterUsesFloorEggScatter()` + themed supply labels for all 19 bosses.
2. **Playable Tutorial Boss — Practice Rooster** (`gameplay/tutorial_boss.h`, `gameplay/session.h`): 5-step guided onboarding (`MoveAndFace`, `CollectAndThrow`, `ReadTelegraph`, `HelpOrRecover`, `WinAndContinue`) working for 1–12 players, with quick retry, 1s Charge/R2 skip, and progress isolated from Golden Chicken victory and regional seals.
3. **19 Distinct Boss Arena Venues** (`gameplay/boss_arenas.h`, `app/src/main/cpp/native.cpp`): Unique `ArenaShape`, color/trim/hazard palettes, 4 authored architectural landmarks/lanes per boss, unique learnable audio cue IDs, and 1/4/12-player safe-lane scaling (`arenaSafeLaneScale`).
4. **Social Co-op Actions & Town Regroup** (`gameplay/coop_actions.h`, `gameplay/session.h`):
   - *Help Up & Cover*: deterministic nearest downed target + 90-tick protective cover window.
   - *Share a Supply*: deliberate `Guard + Interact` egg hand-off to needy teammates.
   - *Set Up a Teammate*: dodging a strike opens a 90-tick `+25%` damage window for teammates.
   - *Town Regroup*: `Guard + Dodge` in exploration gathers separated teammates smoothly to the leader.
5. **Liquid-Glass Speech Policy** (`LiquidGlassDialoguePolicy.java`, `tests/java/LiquidGlassDialogueChecks.java`): Floating translucent panel extending `GlassTextStylePolicy`, WCAG >= 4.5:1 contrast verified over both black and snow white (`>= 7.0:1` high-contrast mode), 240ms speaker-change pulse (0ms in reduced motion), cheap no-blur fallback, and combat-safe priority/repeat-suppression queueing.

## Verification Status (Honest Separation)
- **Host C++ Automated Tests (PASSED in Linux sandbox)**: `overhaul_contract_tests`, `worcester_wave2_tests`, `open_world_gate_boss_tests`, `gate_transition_tests`, `kettle_world_tests`, `scooter_tests`, `camera_tests`, `voice_tests`.
- **Host JVM Checks (Pending workstation run — `javac` not installed in sandbox)**: `LiquidGlassDialogueChecks` and `VoicePolicyChecks`.
- **Android APK Build & Physical Pixel 10 Pro XL Verification (Pending workstation + device)**: Run `tools/build-controller-diagnostics.ps1 -IncludeNative` in a separate worktree, capture first-contact screenshots/video for the tutorial, arenas, multi-district route, and liquid-glass dialogue over bright snow, and record 1/4/12-player 60 FPS thermal/frame-pacing metrics.
