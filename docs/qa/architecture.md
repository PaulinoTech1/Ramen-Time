# Quality Fortress: Architecture

RAMEN TIME QUALITY FORTRESS is the unified QA runner for Ramen Time. It does
not replace the existing regression suites; it runs them, adds cross-system
tests, and reports honestly about what host testing can and cannot prove.

## Layout

```text
tests/quality_fortress/   QF test binaries (qf_*.cpp, one per vertical-slice test)
tools/qa/run-host-tests.py  the runner: builds, runs QF suites, runs static
                            audits, writes JSON + Markdown reports
docs/qa/architecture.md     this file
docs/qa/test-matrix.md      interaction matrix + priority combinations
docs/qa/performance-checkpoints.md  PERF-01..20 status
docs/qa/accessibility.md    audit categories + open findings
docs/qa/known-limitations.md  what host testing cannot prove
docs/qa/release-criteria.md   gates (P0/P1, conditional perf gate)
docs/qa/reports/            dated run reports (JSON + Markdown)
```

Existing infrastructure is reused, not duplicated:

- Tests are CMake executables registered with `add_test`, same as the 93
  existing suites. The runner uses `ctest -R 'qf_'`.
- The existing `Profiler` (gameplay/profiler.h) is the only profiler. QF
  extends its use; it does not create a second one. Profiler metrics are
  callback intervals and CPU wall scopes, never presented FPS.
- `FrameTiming` (Java) measures callback intervals and JNI submission spans.
  Those are not display presentation.
- `tools/build-and-test.sh` remains the full-regression gate. The QF runner
  calls it only with `--full`.

## Categories

CORRECTNESS, INTEGRATION, PROPERTY_BASED, FUZZ, CONCURRENCY, LIFECYCLE,
ACCESSIBILITY, PERFORMANCE, ENDURANCE, DEVICE. Each category reports
independently. A missing device never reports hardware tests as passed: the
device section is BLOCKED_DEVICE_UNAVAILABLE.

## Honesty rules (nonnegotiable)

- Never report a measurement that was not observed. Unavailable is `null`.
- Never substitute callback rate for FPS, or host sim time for device time.
- A synthetic fixture is labeled SYNTHETIC_TEST_SCENARIO. It is not evidence
  that the state is reachable through legitimate play.
- A test that pins a known defect fails (or records an open finding) until
  the defect is fixed. Findings are listed in the report, not hidden.
- The runner exits non-zero when any QF suite or non-exempt audit fails.

## Thread ownership (audit, QF-07)

- Android UI thread: views, buttons, `publish()` input packets (under
  `inputLock`), pause state, controller assignment.
- GLSurfaceView render thread: `GameActivity_frame` (JNI), `session.step`
  under `arenaMutex`, GL draws.
- Native simulation: runs only on the render thread, inside the JNI frame
  call. No second simulation thread exists.
- Save operations: `persistFight()` on pause; SharedPreferences `apply()` is
  asynchronous. Interruption durability is device-unmeasured.
- Audio callbacks and controller listeners run on their own threads and must
  not touch simulation state directly.

Known race surfaces: shared input arrays (UI writes `pending[]` under
`inputLock`; the render thread copies them in the JNI call), pending UI
actions after a menu closes (guarded by the `paused`/`focused` checks on
every button), and controller reassignment while input is in flight
(`cancelControls()` on pause, focus loss, and disconnect).
