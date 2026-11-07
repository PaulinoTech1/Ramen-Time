# Golden Chicken Nightmare overhaul: Pixel playtest checklist

Date prepared: 2026-11-07. Host state: overhaul done, full 25-suite host
regression green, nothing pushed. All changes are local in
`~/workspace/ramen-time` on the Linux VM; the Windows/Codex build machine
does not have them yet.

## Step 0 first: get the overhaul onto the build machine

The local copy has no `.git` directory, so there is nothing to pull on
Windows as-is. Pick one before building:

- **A. Push on Boss's word** (GitHub API push from the VM, main branch,
  base commit `d3daa9b1`), then pull on Windows and build, or
- **B. Copy the changed files to Windows by hand** (boss logic
  `gameplay/bosses/golden_chicken.h`, `gameplay/arena.h`,
  `gameplay/checkpoint.h`, `native.cpp`, `GameActivity.java`,
  `tests/baseline_difficulty.cpp`, new `tests/nightmare_tests.cpp`,
  CMakeLists + verify wiring, `docs/nightmare-calibration.md`,
  `tools/build-and-test.sh`).

Do not playtest the old APK and call it the overhaul: the pre-overhaul
build is the fight Boss already beat on the first attempt.

## Build (Windows, per docs/build.md)

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
.\gradlew.bat :app:assembleDebug --console=plain
```

Install `app/build/outputs/apk/debug/app-debug.apk` on the Pixel 10 Pro XL.
Wired DualSense controller(s) as usual; solo first, then 4P if controllers
are available.

## Bot baselines to compare against (host only, docs/nightmare-calibration.md)

- Skilled solo bot: WIN in 46.8s, 63 damage taken, 50% egg hit rate.
- Passive solo bot (stands, throws, never moves): DEFEAT in P1 at 23.0s.
- Skilled 4P bot: WIN in 41.4s, 0 deaths, HP 1950/phase.
- Pre-overhaul skilled solo bot: WIN in 46.1s, 25 damage, 91.8% hit rate.

Expectation from the host work: a first human attempt will almost
certainly end in defeat, and a practiced human win will take longer than
the bot's 47s (imperfect aim, hesitation, learning the new attacks). The
bot's 2.5-4 min duration target was NOT met and was corrected in the
calibration doc (no healing, 100 HP, so a 150+ damage win is impossible);
judge the fight on feel and fairness, not on hitting 2.5 minutes.

## Record per attempt

- Attempt #: __  Players: __  Result: win / loss, phase reached: __
- Fight time: __  Damage taken (approx): __  Eggs left at end: __
- FPS / stutter / thermal feel: __  Crashes or freezes: __
- Which attack killed you, if any: __

## What to look for, attack by attack

- **P1 Orbit:** 4 orbiters block eggs for 2s. Does waiting it out feel
  fair, or is the DPS blackout too punishing solo?
- **P1 Thunderclap:** ring then delayed pulse. Is the delayed pulse
  readable after the first hit?
- **P1 Scramble:** 4 marked crosses, impact at 30 ticks. Can you clear
  the marks in time on foot?
- **P1 Royal Peck:** only after 120 ticks lingering in range. Does
  keep-moving actually avoid it?
- **P2 Feint:** fake silhouettes chain into a real Scream/Fire. Do the
  fakes read as fakes, or does it feel like a lie with no counter?
- **P2 teleport chains (max 2) and ash hazards (8 dmg / 30 ticks):**
  can you track the boss after a chain?
- **P2 False Phoenix:** does the fake-out read clearly?
- **P3 Pinball Peck / Terrible Geometry:** ricochet contact, can
  self-stun. Does the rebound telegraph read before the peck lands?
- **P3 Floor Frenzy (4 marching rings) / Spiral Peck:** can you step
  out of the marching/circling zones while still throwing?
- **Transitions:** explicit 90-tick Transition state, ring burst 25
  damage on exactly the completion tick. **Fairness edge:** the ring can
  hit a player mid-revive or stunned at the burst (stunned players
  cannot leave it). Note every time this happens.
- **Target rotation / combos:** does the boss stop focusing one player?
  Do combos feel like a pattern to learn, or random punishment?
- **Poison:** lethal, no solo cure by design. Note any run where poison,
  not an attack, ends it.

## Verdict prompts (answer after 3-5 attempts)

- Beatability: could a highly skilled unupgraded solo player win with
  starting equipment and chicken-supplied eggs only? Yes / No / unsure.
- Fairness: every death had a visible telegraph and a counter you could
  have used? Which death did not?
- Difficulty vs pre-overhaul (first-attempt win): too hard / about
  right / still too easy?
- One change to make first: __

## After playtesting

Report the per-attempt records and the verdict prompts back to
Constantine. The next host tuning pass starts from those, not from
another bot run. The complete-game directive (Milestones 0-20) starts
only on Boss's word, and Domain Expansion (Milestone 20) is still locked
in the repo docs; building it needs an explicit override decision.
