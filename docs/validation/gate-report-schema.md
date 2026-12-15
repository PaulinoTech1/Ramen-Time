# Gate-report schema (P1 + P2 replay, validation system)

`tools/gate-report.py` consumes already-run gate outputs and emits one
machine-readable JSON report per push. It never runs, modifies, or wraps
any gate. This document is the report's contract: field meanings, parsing
rules, exit codes, and honesty rules. It implements the host section of the
consolidated batch-report format in the P0 validation manifest draft; the
emulator and Pixel sections exist in the output as explicit `NOT RUN` /
`NOT TESTED ON DEVICE` until P3/P4 own those evidence paths.

## Invocation

```sh
python3 tools/gate-report.py --gate-log <ctest log> \
    [--java-log <log>] --ndk-log <log> [--replay-log <log>] \
    [--tree <repo root>] [--commit <verified live ref>] \
    [--expected-checksum 3521] [--out gate-report.json]
```

- `--gate-log` is required. The log must come from a completed gate run on
  the exact tree being reported.
- `--java-log` / `--replay-log` are optional. Omit them when the gate
  did not run; the report records `ABSENT`, never a claim.
- `--ndk-log` is REQUIRED before landing (Boss decision 2026-12-15,
  after host-green main `b92064ac` proved not Pixel-buildable:
  `-Wmisleading-indentation` in `gameplay/shop_interior_visit.h`).
  Run `python3 tools/ndk-compile-leg.py --log gate-ndk.log` (the PC
  gate `tools\run-host-gate.cmd` runs it automatically). An absent,
  unavailable, or probe-less NDK log fails the report;
  `--allow-absent-ndk` records an explicit `ABSENT-WAIVED` waiver,
  never a pass. The
  replay log is the replay suite's stdout; it is often the gate log
  itself, since the `replay` suite prints its `REPLAY*` lines to stdout
  and ctest captures them.
- `--tree` defaults to the repo root (the parent of `tools/`). The suite
  universe comes from `<tree>/CMakeLists.txt` and the commit from
  `<tree>/.github-sync.json` unless `--commit` is given.
- `--commit` must be the full SHA of the live ref, verified via the GitHub
  API immediately before the report is generated. It is never typed from
  memory and never defaulted. When omitted, the commit comes from the
  tree's `.github-sync.json` `base_commit`; when that file is absent or
  unparseable, the report fails.
- Reports live workspace-side (evidence dirs), not in the repo. The
  generator writes only the file named by `--out`; it writes nothing into
  the tree.

## Output fields

| Field | Meaning |
|---|---|
| `report_version` | Schema version (`2`). A breaking change bumps this. Version 2 adds the top-level `replay` section; version 1 reports have no `replay` key. |
| `generator` | Generator name + version that produced the report. |
| `generated_at_utc` | ISO-8601 UTC timestamp of report generation (not of the gate run). |
| `commit` | Full SHA of the reported tree, or `null` when it could not be determined (a failure). |
| `commit_source` | `sync-file` or `cli-verified-live-ref`. |
| `tree` | Absolute path of the tree the suite universe was read from. |
| `verdict` | `PASS` or `FAIL`. `PASS` requires zero failures (see below). |
| `failures` | Human-readable failure reasons. Empty if and only if `verdict` is `PASS`. |
| `host.gate.suites_total` | Count of `add_test` entries in `CMakeLists.txt`. Sourced from CMake, never docs. |
| `host.gate.suites_passed` | Suites whose every ctest observation was `Passed`. |
| `host.gate.suites` | Per-suite object: `result` (`PASS`, `FAIL`, `MISSING`, `UNEXPECTED`) + the verbatim `observations` list from the log. |
| `host.gate.ctest_summary` | The parsed `N% tests passed, M tests failed out of T` line, or `null` when the log has none. Cross-checked against the per-suite parse; disagreement fails the report. |
| `host.gate.checksum` | `printed` (the parsed value, a list when inconsistent, `null` when missing), `expected`, `asserted` (always `true`: the generator always asserts), `ok`. |
| `host.gate.log` / `log_sha256` | The consumed gate log path + SHA-256, so the evidence is pinned. |
| `host.gate.cmake_lists` / `cmake_lists_sha256` | The `CMakeLists.txt` the suite universe came from, pinned the same way. |
| `host.java` | `result` (`PASS`, `FAIL`, `UNPARSEABLE`, `ABSENT`, `LOG MISSING`), `log`, `log_sha256`, `reason`, and the parsed marker evidence. |
| `host.ndk` | Same shape; `clang_exits`, `probe_exits`, `probe_control` (`OK`, `VACUOUS`, `ABSENT`). |
| `replay` | Top-level replay evidence (new in v2; never retrofitted into `host.gate`). `result` (`PASS`, `FAIL`, `UNPARSEABLE`, `ABSENT`, `LOG MISSING`), `log`, `log_sha256`, `reason`, and `replays`: one object per verified replay with `name`, `ticks`, `checkpoints` (each `tick`, `expected`, `observed`, `result`), `passed`, `failed`, `result`, `reason`, and `first_divergent_tick` (the first `FAIL` checkpoint tick, or `null`). |
| `emulator` | Always `NOT RUN` from this generator. |
| `pixel.passive` / `pixel.interactive` | Always `NOT OBSERVED` / `NOT TESTED ON DEVICE` from this generator. |

## Parsing rules

### ctest log

- Per-suite lines match `N/T Test #i: <name> .... Passed|Failed|Timeout|
  Skipped|Not Run`, with the `***` prefix ctest prints for non-pass
  verdicts. A suite fails if ANY observation is not `Passed`, even if a
  later observation passed (no fail-then-pass masking).
- The `The following tests FAILED:` section is parsed as a cross-check; a
  name listed there fails even if the per-suite parse missed it.
- A suite in `CMakeLists.txt` with no observation is `MISSING` (fail). A
  suite observed but not in `CMakeLists.txt` is `UNEXPECTED` (fail: the log
  does not match the tree). Duplicate `add_test` names fail before parsing.
- The summary line, when present, must agree: total equals the CMake count,
  failed equals 0, and the passed count equals the CMake count.

### Checksum (the hard assertion)

- `HOST_BENCH_CHECKSUM=<digits>` is parsed from the gate log. All
  occurrences must exist, agree, and equal `--expected-checksum` (default
  `3521`, re-baselined 3329 -> 3521 with Boss ack 2026-12-09 for the
  gate-transition batch; see docs/agents/DECISIONS.md).
- Missing, unparseable, inconsistent, or moved: the report fails, the
  failure names the expected and printed values, and the exit code is
  nonzero. A missing checksum is a failure, never a pass.
- Changing `--expected-checksum` is a re-baseline. It needs Boss's word
  with bisect evidence, recorded in `DECISIONS.md`, exactly like any other
  baseline move. The default in the script changes only in the same push
  that records that approval. Nothing in this generator re-baselines on its
  own.

### Java log (exact marker set)

- `FAIL` when any failure marker appears: a javac error line
  (`*.java:<line>: error:`), `BUILD FAILED`, or `FAILURE:`.
- Otherwise `PASS` when a terminal `GATES_OK` marker line is present (the
  established worker convention, e.g. `JAVA_GATES_OK`), or when both
  `controllers compile: OK` and at least one check-pass line
  (`<n> checks passed` or `checks=<n> PASS`) are present.
- Otherwise `UNPARSEABLE`, which fails the report. A log format this
  parser does not recognize must extend the parser deliberately, with the
  new markers documented here; it must never be hand-waved into a pass.
- Check evidence lines are recorded verbatim. No total is synthesized:
  the check classes use different formats and may overlap.

### NDK log (exact marker set)

- `PASS` requires `NATIVE_CLANG_EXIT=0` from
  `tools/ndk-compile-leg.py`, which syntax-compiles every
  `add_library(ramentime SHARED ...)` source with the pinned NDK r29
  clang++ `--target=aarch64-linux-android29 -std=c++20 -Wall -Wextra
  -Werror -fsyntax-only`. Any nonzero exit is `FAIL`.
- `NDK_LEG_RESULT=UNAVAILABLE` (pinned NDK clang++ not found) is
  `UNAVAILABLE` and fails the report distinctly; it is never a pass.
- `NATIVE_PROBE_EXIT` is the negative control: the
  misleading-indentation probe must be rejected (recorded as
  `probe_control: OK`). A probe exit of 0 is `VACUOUS` and fails the
  report: the check may not have run at all. An absent probe marker
  also fails; the required leg always emits one.
- No `NATIVE_CLANG_EXIT` marker means `UNPARSEABLE`, which fails the
  report.

### Replay log (exact marker set)

The replay suite (`tests/replay_tests.cpp`, via `gameplay/replay.h`
`formatReplayLog`) prints one block per verified replay on stdout:

```text
REPLAY name=opening_fight_600 ticks=600 checkpoints=10 passed=10 failed=0
REPLAY_CHECKPOINT tick=60 expected=3231965190 observed=3231965190 result=PASS
...
REPLAY_RESULT result=PASS reason=ok
```

- One block is exactly one header, zero or more checkpoint lines in
  strictly increasing tick order, and exactly one result line, in that
  order. A log may hold several blocks (one per suite run); every block
  must be well-formed and passing for the section to pass.
- The header counts are cross-checked against the checkpoint lines:
  the checkpoint count, the passed count, and the failed count must all
  agree. A `PASS` result with any failed checkpoint, or a `FAIL` result
  with no failed checkpoint (and at least one checkpoint), is
  `UNPARSEABLE`.
- A zero-checkpoint `FAIL` block is failure evidence: the run was refused
  before stepping (seed mismatch or an invalid replay file), and its
  reason is recorded. A zero-checkpoint `PASS` block is impossible and
  `UNPARSEABLE`.
- A well-formed block with a `FAIL` result is `FAIL`, and the section
  reason names the replay and its first divergent tick (or "before
  stepping" when the run was refused). A supplied log with no `REPLAY`
  lines at all is `UNPARSEABLE`: the caller claimed replay evidence, and
  an empty log is not evidence.
- The replay section never weakens the checksum assertion and never
  retrofits fields into `host.gate`. The replay file format, the hash
  definition, and the determinism scope are specified in
  `docs/validation/replay-format.md`.

### Absent gates

A gate that did not run is `ABSENT` with the reason `not run`. For Java
and replay, absence is not a failure of the report: whether those gates
were required is a property of the batch. The NDK compile leg is the
exception: required before every landing since 2026-12-15, because
gameplay headers reach the Pixel build through `native.cpp` whether or
not a batch calls itself native. Absence is never rendered as a pass.

## Exit code and failure output

- Exit `0` if and only if `verdict` is `PASS`.
- Exit `1` otherwise. Every failure is printed to stderr prefixed with
  `GATE-REPORT FAILURE:`, and the JSON report is still written, so a
  failure is itself machine-readable.
- A checksum move prints the expected and printed values and names the
  re-baseline rule. It must be unmistakable in a log tail.

## Honesty rules (non-negotiable)

1. Every reported success corresponds to an executed test named in a
   parsed log. Nothing is inferred from a file's existence, a doc claim,
   or a previous run.
2. Host evidence never implies device behavior. The emulator and Pixel
   sections stay `NOT RUN` / `NOT TESTED ON DEVICE` until their own
   evidence paths exist.
3. A screenshot, a log line, or a passing host suite never validates
   gameplay correctness on the Pixel. The format has no field that would
   let it.
4. The generator reads logs and `CMakeLists.txt` only. It runs no build,
   no test, no git command, and no network call. If a log is missing, the
   report says so and fails; it never regenerates the evidence.

## Example report (abridged)

```json
{
  "report_version": 2,
  "generator": "gate-report.py 2.0",
  "commit": "b9e78a2930b8d662cc2024e84d8f204978d4defd",
  "commit_source": "sync-file",
  "verdict": "PASS",
  "failures": [],
  "host": {
    "gate": {
      "suites_total": 225,
      "suites_passed": 225,
      "checksum": {"printed": 3521, "expected": 3521, "asserted": true, "ok": true}
    },
    "java": {"result": "ABSENT", "reason": "java gate not run"},
    "ndk": {"result": "PASS", "probe_control": "OK"}
  },
  "replay": {
    "result": "PASS",
    "replays": [{"name": "opening_fight_600", "ticks": 600, "passed": 10, "failed": 0, "first_divergent_tick": null}]
  },
  "emulator": {"result": "NOT RUN"},
  "pixel": {"passive": {"result": "NOT OBSERVED"}, "interactive": {"result": "NOT TESTED ON DEVICE"}}
}
```

## P2 replay section (implemented)

The reserved P2 section shipped as specified: a new top-level `replay`
section with a `report_version` bump (1 to 2). It does not retrofit fields
into `host.gate`, and it does not weaken any assertion in this document.
The replay harness itself lives outside this generator, which stays a pure
log consumer; the replay file format and hash definition are specified in
`docs/validation/replay-format.md`.
