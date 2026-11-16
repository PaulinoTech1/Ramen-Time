# Consolidated validation reports (P8, validation system)

One consolidated report per commit, assembled from the evidence the
earlier validation phases already produce. `tools/consolidated-report.py`
is a pure consumer: it runs no gate, no test, no build, and no device
interaction. It reads evidence files, cross-checks them, and emits one
JSON report plus one human-readable Markdown rendering. It implements
the consolidated batch-report format proposed in the P0 manifest draft
(§3), with the status rules of `docs/validation/coverage-manifest.md`
enforced mechanically. The Pixel is a production personal device first
and a test device second; this tool never contacts it.

## 1. Inputs (all already-produced evidence; at least one required)

| Flag | Producer | Format consumed |
|---|---|---|
| `--gate-report` | `tools/gate-report.py` (P1/P2) | Gate-report JSON v1 or v2, incl. the v2 `replay` section. Host gate, Java, NDK, replay. |
| `--telemetry-summary` | `tools/telemetry-summary.py` (P4) | Telemetry summary JSON. Raw `.jsonl` is NOT re-parsed; the summary tool owns that. |
| `--qa` (repeatable) | RAMEN QA LAB (P5) | `qa-*.jsonl` files or a directory holding them. Parsed here: no QA summary tool ships in P5, and P8 owns consuming these records. |
| `--emulator-evidence` (repeatable) | P3 smoke runs | `emulator-evidence.json`, or an evidence directory holding one (e.g. `docs/evidence/<label>/`). |
| `--manifest` | The repo | `docs/validation/coverage-manifest.md`, defaulted from `--tree`. READ ONLY. This tool never writes it. |

Every consumed file is pinned in the report by path + SHA-256, the same
practice as `gate-report.py`. Reports live workspace-side (evidence
dirs), not in the repo; the generator writes only the files named by
`--out` / `--markdown` and nothing into the tree.

Other flags: `--commit` (full SHA; defaults to the tree's
`.github-sync.json` `base_commit`, exactly like `gate-report.py`; never
typed from memory), `--classification` (A-E, the batch rubric from the
manifest doc §5; unstated when omitted), `--features` (comma list of
manifest feature IDs the batch touches; unknown IDs fail loudly),
`--pixel-commit` (operator-supplied provenance for QA Lab records, whose
`commit` field is null by design), `--tree` (defaults to the repo root).

## 2. Commit provenance (read before running)

Evidence belongs to exactly one build. The report FAILS when any
supplied evidence provably names a different commit than the report
commit: a gate report, an emulator manifest, a telemetry summary with
an explicit SHA, or a `--pixel-commit` that disagrees. Evidence from
another build must never silently attach to this commit.

Two honest states are warnings, never failures: telemetry provenance
UNSTATED (the operator did not pass `--commit` to
`telemetry-summary.py`) and QA Lab provenance UNSTATED (no
`--pixel-commit` passed). Both are recorded in `integration_risks`.

Workflow subtlety, stated plainly: a gate report generated BEFORE a
push names the parent commit (the sync file names the base at gate
time). A consolidated report for the pushed commit must either pass
`--commit` matching the gate report's commit (reporting the gated
tree) or regenerate the gate report after the push. Never mix a
pre-push gate report with a post-push commit and call it one report.

## 3. Output schema (report_version 1)

Top level: `report_version`, `generator`, `generated_at_utc`,
`commit`, `commit_source`, `classification`, `features_touched`,
`verdict` (PASS/FAIL), `failures` (human-readable, empty iff PASS),
`release_classification` (VALIDATED / HARDWARE VALIDATION PENDING /
FAILED), `host`, `emulator`, `pixel` (`passive`, `interactive`),
`performance`, `features`, `manifest`, `regressions_detected`,
`hardware_tests_pending`, `integration_risks`,
`next_automated_action`.

- `host`: the gate report's verdict, suite counts, failing suites,
  checksum object (printed/expected/asserted/ok), log pins, and the
  Java/NDK/replay section results verbatim. With no gate report, every
  host subsection reads NOT RUN.
- `emulator`: one entry per manifest (AVD, image, emulator version,
  APK SHA-256, commit + `commit_matches_report`, phases, evidence
  paths). With no manifests, result NOT RUN. The section carries the
  standing caveat: generic x86_64 emulator evidence proves Android
  integration only, never Pixel performance, thermals, TPU, or feel.
- `pixel.passive`: the telemetry summary's counts, sessions,
  scenarios, thermal histogram, torn-tail/duplicate flags, and
  `manifest_candidates` carried verbatim. With no summary, result
  NOT OBSERVED.
- `pixel.interactive`: every QA Lab run header + result (check,
  outcome, duration, evidence detail), file pins, pairing flags,
  torn-tail count, and the operator-supplied commit or UNSTATED.
  With no records, result NOT TESTED ON DEVICE.
- `performance`: MEASURED only when telemetry evidence exists, and
  then window summaries only (scenario counts, thermal histogram).
  No FPS, no presented-frame, and no GPU-execution claim is ever
  made. `comparisons` is always empty in v1: no baseline store
  exists, and comparisons require matched thermal/power conditions.
  With no telemetry, result NOT MEASURED.
- `features`: one row per manifest feature: the feature name, the
  manifest statuses (read, never written), and the per-context
  assessment (see §4).
- `manifest`: the manifest path + SHA-256 and the read-only note.
- `regressions_detected`: failing suites, divergent replays (with
  first divergent tick), failed emulator phases, failed QA checks.
  Empty when none.
- `hardware_tests_pending`: derived from the classification (see §5).
- `integration_risks`: provenance warnings, pairing flags, torn
  tails, duplicate sequences, and evidence gaps. Each names the risk.
- `next_automated_action`: derived text (fix failures; collect
  hardware evidence; or none outstanding).

The Markdown rendering (`--markdown`) carries the same fields and the
same honesty rules in one readable page, including the full feature
table and an explicit NO_ASSESSMENT note.

## 4. Status rules (the mechanical assessment rules)

The manifest's status vocabulary is NOT EXERCISED / EXERCISED /
INSTRUMENTED / VALIDATED / FAILED, per (feature, context, build),
with VALIDATED requiring assertions to pass, never mere encounter.
This tool derives assessments ONLY through the rules below. Every
other (feature, context) pair gets NO_ASSESSMENT, which is NOT a
manifest status: it means this report makes no claim about that
pair, and the manifest status stands unchanged. An assessment never
writes the manifest; a human applies the manifest's criteria check
before any manifest status moves.

| Rule | Feature/context | VALIDATED iff | FAILED iff | Otherwise |
|---|---|---|---|---|
| R-HOST-GATE | F01 / HOST | Gate verdict PASS and checksum asserted and ok | Gate verdict FAIL, or checksum not asserted-ok | NO_ASSESSMENT (no gate report) |
| R-HOST-REPLAY | F31 / HOST | Replay section PASS | Replay section FAIL, UNPARSEABLE, or LOG MISSING | NO_ASSESSMENT (replay ABSENT) |
| R-HOST-TELEMETRY | F33 / HOST | `telemetry` suite PASS and Java gate PASS | `telemetry` suite FAIL/MISSING/UNEXPECTED | EXERCISED (suite PASS, Java not evidenced); NO_ASSESSMENT (suite not in the gate universe) |
| R-HOST-QALAB | F34 / HOST | `qa_lab` suite PASS and Java gate PASS | `qa_lab` suite FAIL/MISSING/UNEXPECTED | EXERCISED / NO_ASSESSMENT, same shape as R-HOST-TELEMETRY |
| R-EMU-SMOKE | F32 / EMULATOR | Every supplied manifest PASS, all phases PASS, commit matches | Any manifest FAIL | NO_ASSESSMENT (no manifests, or commit mismatch) |
| R-PIXEL-TELEMETRY | F04/F05/F16/F17/F27 / PIXEL | Never by this rule | Never by this rule | NO_ASSESSMENT + `candidates` carried from the telemetry summary (INSTRUMENTED candidates with their rule + caveat; criteria check owed). F33 / PIXEL is EXERCISED when records > 0: the records prove the telemetry path executed on the Pixel. |
| R-PIXEL-QALAB | F31/F02/F16 / PIXEL | Never by this rule | Never by this rule | NO_ASSESSMENT + `lab_evidence` (check outcome + detail; criteria check owed). F34 / PIXEL is EXERCISED when any `qa_result` exists: the runs prove the Lab executed on the Pixel. |

Why the telemetry and QA Lab rules never set VALIDATED or FAILED:
the manifest doc and the P4/P5 design docs both reserve promotion
(and FAILED) to the criteria check. A Lab PASS on the Pixel is
evidence toward INSTRUMENTED or VALIDATED; a Lab FAIL is failure
evidence that fails THIS report (see §5) and lands in
`regressions_detected`, but it does not set the manifest FAILED
status. FAILED is sticky per the manifest rules and is set only by
the criteria check, never by this tool.

Why most features are NO_ASSESSMENT in v1: no suite-to-feature
mapping exists, and inventing one would let a passing gate claim
validation for features whose suites do not cover them. A mapping
is future work with its own review; until then, silence is the
honest value, and NO_ASSESSMENT says so explicitly instead of
implying NOT EXERCISED.

## 5. Verdict and release classification

`verdict` is FAIL when any of: the gate verdict is FAIL; the
checksum is not asserted-ok; any gate/java/ndk/replay section is
FAIL, UNPARSEABLE, or LOG MISSING; any emulator manifest or phase
is FAIL; any QA Lab outcome is FAIL, ERROR, or TIMEOUT (CANCELLED
is neutral: the human stopped the check, and it is listed
explicitly); or any evidence commit provably differs from the
report commit. Otherwise PASS. A report with no evidence at all is
refused (exit 2): a verdict over nothing would be a fabrication.

`release_classification` follows the P0 draft's rule 3: FAILED when
the verdict is FAIL; VALIDATED only when the classification is A
(host sufficient) and the verdict is PASS; otherwise HARDWARE
VALIDATION PENDING. A batch classified B/C/D/E is never
release-VALIDATED by host evidence alone. `hardware_tests_pending`
is derived from the classification: B needs emulator evidence, C
adds passive Pixel telemetry, D adds explicit device interaction
(QA Lab outcomes alone do not close class D: the human checklist
is owed), E adds external-hardware evidence (no hardware evidence
input exists in v1, so class E always stays pending). An unstated
classification stays pending with that reason stated.

## 6. Failure behavior (exit codes)

- Exit 0: verdict PASS.
- Exit 1: verdict FAIL. The JSON report is still written, so the
  failure is machine-readable; every failure is also printed to
  stderr prefixed `CONSOLIDATED-REPORT FAILURE:`.
- Exit 2: malformed input or unusable invocation. The error is
  printed to stderr prefixed `CONSOLIDATED-REPORT FAILURE:` and
  NO report file is written: nothing honest can be assembled from
  evidence that does not parse. Malformed means: invalid JSON,
  wrong schema version, missing required fields, unknown enum
  values, cross-check contradictions (emulator result vs phases,
  telemetry counts vs records), a manifest row with an unknown
  status, an unknown `--features` id, or an evidence path that
  yields no files. A supplied log/file that cannot be read is
  malformed, never ABSENT: the caller claimed evidence.

## 7. How to run

```sh
# Host-only report for the gated tree (gate report names its commit):
python3 tools/consolidated-report.py --gate-report <gate-report.json> \
    --classification A --out <report.json> --markdown <report.md>

# Full report: gate + telemetry + QA Lab + emulator, class C batch:
python3 tools/consolidated-report.py --commit <verified live ref> \
    --gate-report <gate-report.json> \
    --telemetry-summary <telemetry-summary.json> \
    --qa <qa-dir-from-adb-pull> --pixel-commit <SHA-of-installed-build> \
    --emulator-evidence docs/evidence/<label> \
    --classification C --features F16,F17 \
    --out <report.json> --markdown <report.md>

# Self-test (55 checks, fixtures only, no network/builds/device):
python3 tools/consolidated-report-selftest.py
```

The `--commit` value must be the full SHA verified via the GitHub
API immediately before the report is generated, or the tree's
`.github-sync.json` `base_commit` when `--commit` is omitted. See
§2 for the pre-push/post-push subtlety.

## 8. What was deliberately NOT built

- Manifest writes of any kind. Status promotion stays a human
  criteria check; this tool's assessments are advisory and labeled.
- A suite-to-feature mapping (see §4). Most features stay
  NO_ASSESSMENT until a reviewed mapping lands.
- Before/after performance comparisons and a baseline store. The
  performance section reports measured window summaries only.
- JUnit XML consumption (the P3 instrumentation evidence). The
  emulator section consumes `emulator-evidence.json` manifests
  only; instrumentation runs are not silently folded in.
- Raw telemetry `.jsonl` parsing. `telemetry-summary.py` owns
  that; this tool consumes its output.
- A dashboard or trend store (P10, last).
- Any change to save format, the JNI frame contract, canon,
  gameplay rules, test baselines, or the checksum expectation.
  No production code changed in this milestone at all: two new
  Python tools, this doc, and a DECISIONS entry.
