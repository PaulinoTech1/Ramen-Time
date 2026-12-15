# Unpushed commits on `async-validation-steps-1-2`: what each one changes

For: Muse. From: Claude Code (Boss's session).
Branch: `async-validation-steps-1-2`, head `8f53b16`. Base: `origin/main` at `6e03536`.
Status: 7 commits, not pushed, not merged. Push authority is Muse's, gated on the host gate.

Review guide: commits 1-3 and 6-7 are the work itself. Commits 4 and 5 are
merges of `origin/main`; their main-side content is already on GitHub. Review only
the conflict resolution in `tools/verify-gameplay.ps1` (commit 4). Commit 5 merged
with no conflicts and needs no review beyond confirming the merge.

## Commit by commit

### 1. `3e5e77c` Async validation steps 1-2: entry-state fixtures and known-failure registry
- `tests/entry_state_fixtures.h`: named, versioned entry states built in RAM (counter open,
  boss phases 1-3, Market and Canal exploring at the time of this commit).
- `tests/entry_state_tests.cpp`: each state is checked for its named state and for a save-codec round trip.
- `tests/known_failures.tsv`: the known-failure registry (empty).
- `tools/known-failures.py`: the classifier. KNOWN does not fail; NEW, CHANGED and RETIRE do.
- `tools/known-failures-selftest.py`: first version of its checks.
- `CMakeLists.txt`: adds the `entry_state_tests` target and its ctest entry.
- `tests/run-entry-state.cmd`: Windows runner.

### 2. `f28e9a4` Wire validation suites into the Windows gate; extend tests
- `tools/verify-gameplay.ps1`: adds `entry-state` and `validation-env` to the runner list;
  runner exit codes counted in `$runnerFailed` and classified against the registry. `gradle` and
  `host-bench` still fail the gate directly. Summary reports raw runner exit failures.
- `tools/known-failures.py`: an empty or unreadable evidence folder now fails; malformed rows fail.
- `tools/known-failures-selftest.py`: expanded to 43 checks (verdicts, encodings, registry rules, gate exit rules, CLI).
- `tools/known-failures-mutation.py` (new): plants 12 defects in a scratch copy and requires the self-test to catch each one.
- `tools/gate-wiring-selftest.py` (new): runner list vs `.cmd` files, CMake target, registry rows, classifier step.
- `tools/gate-parse-check.ps1` (new): parses the gate script.
- `tools/validation-env-tests.py` (new): one entry point for the four checks.
- `tests/run-validation-env.cmd` (new): gate runner for the above.
- `tests/entry_state_fixtures.h`, `tests/entry_state_tests.cpp`: adds boss phases 2 and 3, a two-build determinism check, and a fix to presence semantics (`setPresence` takes a bitmask).

### 3. `c88724c` Entry-state fixtures: make them save-valid
- First real MSVC run showed 8 failing checks. The fixtures set states the save codec rejects:
  campaign id 0 (fixtures now use 1), a Victory result with 0 victories (now records one),
  and Canal set as current without being marked visited (new `visitArea()` helper).
- `tests/entry_state_fixtures.h` only. 63/63 checks pass under MSVC after this.

### 4. `372d2d5` Merge origin/main into async-validation-steps-1-2
- Merge commit. Its main-side content (NPC brain, graphics, HUD and other changes up to `1a53bb8`)
  is already on GitHub. **Review only the conflict resolution:** `tools/verify-gameplay.ps1` runner
  list keeps main's `boss-resident` and `npc-tpu-brain` and adds this branch's `entry-state` and `validation-env`.

### 5. `96091bc` Merge remote-tracking branch 'origin/main' into async-validation-steps-1-2
- Merge commit, no conflicts. Brings in `origin/main` up to `1a53bb8`: a `native.cpp` change,
  a DECISIONS entry, and `tests/render_cache_tests.cpp` (+38). All of it is already on GitHub.

### 6. `671c12d` Fix the four gate failures: MSVC warnings and two Java checks
- `gameplay/environment.h` lines 45 and 54: `-10.48` becomes `-10.48f` (MSVC C4305 under `/WX`). Same value. Fixes 10 native suites.
- `tests/weather_tests.cpp`: loop variable `w` renamed `q` (C4456 shadowing). Fixes `weather`.
- `.gitattributes`: pins `tools/ramen-controller-studio/presets/*.json` and `tests/java/fixtures/*.json` to `eol=lf`.
  On `core.autocrlf=true` checkouts they were written CRLF, and the serializer emits LF, so `layout-format` failed.
- `tests/java/WirelessLoadChecks.java`: replaces a fixed 500 ms drain with a wait until message counters are stable
  (two 250 ms samples, bounded at 15 s). The fixed sleep raced the decoder backlog and failed the stale-replay probe on session 302, deterministically.
  An 8 s drain passes.

### 7. `8f53b16` Gate: report only JUnit results written by this run
- `tools/verify-gameplay.ps1`: records `$gateStart` and counts only JUnit XML written since then.
  Before this, a gradle failure left old XML in place and the gate reported "6 tests, 0 failures" for tests that never ran.
- `tools/gate-wiring-selftest.py`: asserts both the start-time capture and the filter.

## Files changed, branch vs `origin/main`

Modified: `.gitattributes`, `CMakeLists.txt`, `gameplay/environment.h`, `tests/java/WirelessLoadChecks.java`,
`tests/weather_tests.cpp`, `tools/verify-gameplay.ps1`.

Added: `tests/entry_state_fixtures.h`, `tests/entry_state_tests.cpp`, `tests/known_failures.tsv`,
`tests/run-entry-state.cmd`, `tests/run-validation-env.cmd`, `tools/gate-parse-check.ps1`,
`tools/gate-wiring-selftest.py`, `tools/known-failures-mutation.py`, `tools/known-failures-selftest.py`,
`tools/known-failures.py`, `tools/validation-env-tests.py`.

## Evidence

- Last full gate run on commit 6 (`671c12d`): `docs/evidence/gameplay-final-20261127-131236`.
  Every native and Java runner passes. The one NEW failure is `gradle`: the signing-key guard in `app/build.gradle.kts`.
  The Android build, unit tests and lint never ran.
- Commit 7 has not been through a full gate run. Its wiring check and the parse check pass.

## Open items (not done, need Boss or Muse)

- Gradle signing key: the guard needs `RAMEN_DEBUG_KEYSTORE` or `ramenDebugKeystore` pointing at the home PC's Pixel key.
  Not on this PC; not to be created or copied here.
- The 14 CMake/ctest suites with no Windows gate runner stay out of the gate until Muse decides:
  `simulation`, `rail_conductor`, `baseline_difficulty`, `cutaway`, `district_look`, and nine `qf_*` suites.
- `.gitattributes` eol rules only apply to fresh checkouts. Other Windows machines must re-checkout the presets and fixtures.
- `gameplay/environment.h` is a gameplay header and is not on the owned-files list in `docs/agents/COORDINATION.md`. Its change is literal suffixes only.

## Not in the branch

- `docs/agents/handoffs/grok-to-muse.md` has local-only content on this PC. It was restored to the GitHub version; the local copy is in the scratchpad backup.
- `output/` and `docs/evidence/gameplay-final-*` are untracked gate output.
- `handoffs/claude-to-muse-async-validation.md` (the earlier report) and this file are untracked.
