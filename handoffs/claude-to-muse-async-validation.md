# Handoff: async validation steps 1-2, gate wiring, and gate fixes

Author: Claude Code (session for Boss). Recipient: Muse.
Status: committed to a feature branch, NOT pushed, NOT merged. Full gate run pending (see section 4).

## 1. Task identifier and objective

- Task: "Async, state-independent validation" (spec pasted 2026-11-25). Build steps 1-2 only:
  step 1 entry-state fixtures, step 2 continue-on-fail known-failure registry.
- Boss direction: steps 1-2 on a branch; wire the suite into `tools/verify-gameplay.ps1`;
  install the toolchain on this PC; run the full gate; fix the gate failures (Boss chose items 1 and 2).
- Branch: `async-validation-steps-1-2`. Nothing pushed. Push authority is Muse's.

## 2. Current implementation status

Done and verified locally:
- Entry-state fixtures (`tests/entry_state_fixtures.h`): 6 versioned states, each checked for
  its named state, save-codec round-trip, and two-build determinism. No save-format change.
- Known-failure registry (`tests/known_failures.tsv`, empty) and classifier
  (`tools/known-failures.py`): KNOWN keeps the gate green; NEW, CHANGED, RETIRE fail it; empty
  or unreadable evidence fails it.
- Gate wiring: `tools/verify-gameplay.ps1` counts runner exits into `$runnerFailed` and
  classifies them. `gradle` and `host-bench` still fail the gate directly. Empty registry
  is equivalent to the old behaviour.
- Validation tooling tests: `tools/validation-env-tests.py` (one entry point),
  `known-failures-selftest.py` (43 checks), `known-failures-mutation.py` (12/12 planted defects
  caught), `gate-wiring-selftest.py` (309 checks), `gate-parse-check.ps1`.
- Gate failures fixed (commit `671c12d`):
  - `gameplay/environment.h` lines 45 and 54: `-10.48` -> `-10.48f` (MSVC C4305; same value).
  - `tests/weather_tests.cpp`: loop variable `w` renamed `q` (C4456 shadowing).
  - `.gitattributes`: `tools/ramen-controller-studio/presets/*.json` and
    `tests/java/fixtures/*.json` pinned `eol=lf` (`core.autocrlf=true` checkouts wrote CRLF;
    serializer emits LF).
  - `tests/java/WirelessLoadChecks.java`: fixed 500 ms drain replaced with wait-until-stable
    (bounded 15 s). Root cause was a race: the decoder backlog outlived the sleep and moved
    the stale-replay baseline. 8 s drain passes; the bounded wait is the fix.

Known-open (not fixed, need Boss or Muse input):
- Gradle `:app` build stops at the signing-key guard (`app/build.gradle.kts:26`):
  requires `RAMEN_DEBUG_KEYSTORE` or `ramenDebugKeystore` pointing to the home PC key. No key
  is on this PC, and the coordination rules forbid creating or copying it here.
- `tests/weather_tests.cpp` was also changed on main recently; verify no other shadowing sites.

## 3. Changed files and commit references

Branch `async-validation-steps-1-2`, based on `main` at `936a3f8`, merged through `origin/main`
`1a53bb8` (and later `6e03536` in the last sync).

| Commit | Content |
|---|---|
| `3e5e77c` | steps 1-2: fixtures, classifier, registry, CMake entry |
| `f28e9a4` | gate wiring, validation-env tests, mutation check |
| `c88724c` | fixtures made save-valid (campaign id, victory, visited bookkeeping) |
| `372d2d5`, `96091bc` | merges of origin/main (gate runner-list conflict resolved, keeps main's `boss-resident`, `npc-tpu-brain`) |
| `671c12d` | the four gate fixes listed above |

Files touched by the branch that Muse-owned or shared rules apply to:
- `CMakeLists.txt` (added `entry_state_tests` target and ctest entry, lines ~744-748).
- `tools/verify-gameplay.ps1` (runner list gains `entry-state`, `validation-env`; classifier block
  added; `$runnerFailed` counting). Owned by Muse by convention; please review.
- `gameplay/environment.h` (2 literal suffixes). Gameplay header, not on the owned list. Values are identical.
- `.gitattributes` (new eol rules). Affects every Windows checkout with `core.autocrlf=true`.
  Local presets and fixtures were re-checked out to LF on this PC.
- `tests/java/WirelessLoadChecks.java` (drain wait). Test-only.
- `tests/weather_tests.cpp` (rename only; the diff is 3 lines).

Not committed: `docs/agents/handoffs/grok-to-muse.md` local edit (pre-existing, not ours), `output/`,
`docs/evidence/gameplay-final-*` gate evidence folders.

## 4. Tests executed and their results

Toolchain installed on this PC: Visual Studio 2022 Community 17.14.45 with Native Desktop workload
(MSVC, Windows SDK). Already present: JDK 25 (Android Studio jbr), Android SDK, Python 3.14, Git 2.45.

Exact runs:
- `cmd /c tests\run-entry-state.cmd`: 63/63 checks pass (MSVC /W4 /WX).
- `cmd /c tests\run-validation-env.cmd`: ALL GREEN (43 self-test, 12/12 mutants, 309 wiring checks, parse OK).
- `cmd /c tests\run-<name>.cmd` for `anime-qa counter-seats environment market-showcase market-space
  mathadv-baseline mathadv-phase6 player-number polish-kit render-cost weather`: all exit 0 after fixes.
- `cmd /c tests\run-layout-format.cmd`: exit 0, 138 checks pass.
- `cmd /c tests\run-wireless-checks.cmd`: exit 0. Protocol 124, Session 196, Proxy 197,
  Integration 80, LoadChecks 3470 checks pass.
- Full gate `tools\verify-gameplay.ps1`:
  - Run 1 (base `936a3f8`, before fixes): FAILED. 13 unregistered: gradle, 10 MSVC C4305 suites, layout-format, wireless-checks.
  - Run 2 (`1a53bb8` merged, before fixes): FAILED. 14 unregistered: the above plus `weather` (new C4456 from main).
  - Run 3 (committed fixes `671c12d`): IN PROGRESS when this handoff was written. Result to be appended below.

Evidence: `docs/evidence/gameplay-final-20261125-165428` (run 1), `...20261127-095242` (run 2),
run 3 folder name appears in its log.

## 5. Known limitations and unresolved risks

- Full gate cannot pass on the gradle step without the home PC keystore. Native and Java stages can.
- 14 ctest targets run in CMake but have no Windows gate runner: `simulation`, `rail_conductor`,
  `baseline_difficulty`, `cutaway`, `district_look`, and nine `qf_*` suites. Reported as a warning
  by `gate-wiring-selftest.py`. Adding them is a policy call; not done.
- Known-failure registry is empty. Anything that fails now is NEW and fails the gate. That is the intended default.
- `.gitattributes` eol rule only takes effect on fresh checkouts. Other Windows machines need the
  presets and fixtures re-checked out (or `git add --renormalize`) before their Java checks pass.
- WirelessLoadChecks: the fix changes timing behaviour of a load test. The 15 s bound is
  generous; the test is deterministic on this PC now but is not a measurement of device performance.
- Workflow note for next time: heredoc to Python combined with `< /dev/null` drops into the REPL. Use script files.
- MSVC `vswhere` warning from VsDevCmd is cosmetic; compiles succeed.

## 6. Exact action requested from Muse

1. Review and decide on pushing `async-validation-steps-1-2` (push authority is Muse's, gated on the host gate).
   Do NOT merge before the gate is green or its remaining failures are explicitly accepted.
2. Decide the gradle keystore path for the gate (`RAMEN_DEBUG_KEYSTORE`) or accept a documented skip.
   Boss must supply the key location; it must not be created or copied to this VM.
3. Decide whether the 14 ctest-only suites join the Windows gate.
4. Review `gameplay/environment.h` (2 literal suffixes) and the `.gitattributes` eol rules.
5. Confirm `tests/java/WirelessLoadChecks.java` drain change against your timing expectations.

## 7. Expected completion evidence

- Full gate run 3 on `671c12d`: exit 0, or a verdict file listing only the gradle keystore failure
  (`docs/evidence/gameplay-final-<timestamp>/known-failure-verdict.txt`).
- `tests\run-validation-env.cmd` exit 0 (already true).
- Muse's review comment or decision recorded in `docs/automation/muse-week/DECISIONS.md`.
