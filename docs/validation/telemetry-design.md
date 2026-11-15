# Passive Pixel telemetry (validation system P4)

Tier 3 of the validation system: bounded, opt-in measurement
collection during normal play on Boss's Pixel. This document is the
design contract: what is recorded, where it lives, what bounds it,
what it costs, and what it deliberately does not do. It implements
the Tier 3 row of the P0 audit (§3 gap 3: persistence, retention,
coverage, and overhead measurement were all absent) and the P0
manifest draft's status rules. The Pixel is a production personal
device first and a test device second; every rule below follows
from that.

## 1. Hard rules (from the directive, non-negotiable)

- Telemetry is OPT-IN and DISABLED BY DEFAULT. Recording starts
  only after an explicit user toggle in the Settings panel. A
  persisted opt-in resumes on the next launch (the reading-voice
  toggle precedent); the default governs first run and any
  unreadable prefs value.
- NEVER wake/unlock the Pixel, NEVER launch tests automatically, NO
  background polling, NO security-setting changes, NO battery-
  optimization exemption, NO wake locks, NEVER interfere with
  calls, messages, or other apps.
- NO telemetry leaves the device through this code: no network, no
  share intent, no MediaStore, no backup flag. Retrieval is Boss's
  explicit `adb pull` of the app-specific directory (the RT_2 build
  is debuggable). There is NO export path in this milestone; the
  export mechanism is a separate Boss-gated decision.
- NO Pixel contact of any kind was made to build this milestone.
  Device validation is Boss's hand on a build he installs.
- Telemetry failure must NEVER affect gameplay: the store never
  throws, the drain never blocks, a full ring drops the oldest
  record, and every Java call site is guarded and exception-safe.
- No input content, no personal data, no identifiers. Records carry
  frame/thermal measurements and build/model labels only. No
  serial, no ANDROID_ID, no account, no location, no keystroke or
  touch data, no save content.

## 2. What is recorded

Three record kinds, one JSON object per line, schema v1. Field
meanings use the source collectors' own honest labels; nothing here
claims presented frame time, GPU execution time, or FPS.

| Kind | Built by | Contents |
|---|---|---|
| `session` | Java, once per recording start | Build/model labels: package, version name/code, device model, SDK, ABI, `commit: null`, wall start time. |
| `frame_window` | Native, one per completed FrameStats 120-sample window | Samples (120), graphics mode/scene, surface size, Profiler scenario, CPU callback-interval mean/p95/p99/max, GPU span mean + sample count (-1/0 when no sample completed), per-frame draws/uploads/upload-bytes means. |
| `timing_window` | Java, one per completed FrameTiming 600-callback window | Samples (600), callback-interval p50/p95/p99/max, JNI submission p50/p95/p99, boss state + player count at completion, wall time. |
| `thermal` | Java, on the existing 10 s sampler tick + thermal-status changes | Thermal status, headroom (null below SDK 30), RenderBudget fps/height caps in effect, wall time. |

What is NOT recorded: profiler counters (the `profileJson` output
stays logcat-only; a profile-snapshot kind is a future extension,
not this milestone), per-frame raw samples (only window summaries),
input data, save data, or anything from the wireless path.

Sequences are PER KIND, not global: frame-window sequences count
from process start (the native ring is a process-lifetime global);
timing/thermal sequences count from GameActivity creation. Gaps are
normal (ring overflow drops, process death, file rotation).
Duplicates indicate a bug and are flagged by the summary tool.
Frame windows carry no wall clock; their order is append order +
sequence, bounded by the surrounding Java records' wall times.

The `commit` field is always null. The build does not embed its
commit (the PC trees have no usable git history for embedding), and
inventing one would be worse than stating the gap. Build
provenance is established by the operator: `telemetry-summary.py
--commit <SHA>` records the SHA of the build the records came from,
and a summary without it says UNSTATED.

## 3. Architecture (builds on what exists, recreates nothing)

```
FrameStats window (gl_stats.h, existing)
  -> sink hook (new, 1 null check per completed window)
  -> TelemetryRing (gameplay/telemetry.h, new, 64 records)
  -> telemetryDrain() JNI (new, additive; 132/139 contract untouched)
  -> TelemetryStore (new, append-only files)
FrameTiming window + thermal sampler (existing Java collectors)
  -> TelemetryRecords JSON builders (new, pure)
  -> TelemetryStore (same store)
```

- The recorder samples nothing: it summarizes windows the existing
  instrumentation already aggregates. Profiler, FrameStats,
  FrameTiming, GpuClock, and the thermal sampler are unchanged in
  behavior; the only production-code changes are the FrameStats
  sink hook, the `profiler.enabled || telemetry` gates on the
  gpuClock/frameStats calls (so telemetry works with PROFILE off),
  and the additive JNI pair.
- The sink is re-armed after every `frameStats={}` reset
  (`refreshFrameStatsSink`, called from `initialize()`,
  `configureProfile`, and `configureTelemetry`), so toggling
  PROFILE never silently stops telemetry windows. The first window
  after enabling may include frames rendered before the toggle;
  the record is still a truthful summary of 120 consecutive frames.
- The drain cadence reuses existing events: the 600-callback
  FrameTiming window boundary (~10 s at 60 Hz) and `onPause` (final
  drain). No new timer, no polling thread. Process death loses at
  most one ring (64 windows, ~2 minutes of play).
- The opt-in toggle is Settings panel row 5 ("Passive telemetry:
  ON/OFF"), with a two-line footnote stating the on-device-only
  rule. The toggle persists in its own `telemetry` prefs file
  (never the checkpoint format); a New Game wipe never touches it.
  The row speaks through the existing pause-menu voice path (row +
  footnote, same as the Cast Gameplay row).
- The legacy MainActivity path is untouched: telemetry is
  GameActivity-only, the same boundary as the voice milestone.

## 4. Storage + retention bounds

- Directory: `<getFilesDir()>/telemetry/` (app-specific storage).
- Files: `telemetry-000001.jsonl`, one JSON object per line.
  Each GameActivity launch starts a new file on its first append.
- Caps: 8 files max, 64 KiB per file (TelemetryPolicy constants,
  pinned by JVM checks). At ~350 bytes per record line: ~180
  records per file, ~24 minutes of 10-second windows per file,
  ~3 hours across all 8 files.
- Rotation: a new file starts when the current file would exceed
  the byte cap; the oldest file is deleted when a roll would
  exceed the file cap. A full store drops the OLDEST data, never
  the newest, and never blocks. Stray files in the directory are
  ignored, never deleted. A torn final line (write interrupted by
  process death) is counted by the summary tool, never repaired.

## 5. Overhead: what was measured, what is owed

HOST MICRO-BENCHMARK (telemetry_tests, g++ -O2, this VM; printed
by the suite, not asserted):

- Disabled push: below the measurement floor (<0.01 ns; the call
  compiles to no observable work). The disabled path is one branch
  in the ring plus one null check per completed FrameStats window.
- Enabled push: ~14 ns, paid once per 120 rendered frames.
- Drain + serialize 64 records: ~200 us, paid at most once per 600
  callbacks on the UI thread, never on the frame path.
- Drain size: 22,272 bytes for a full 64-record ring.

These numbers bound the RECORDER cost on host. They are NOT device
overhead claims. The honest on-device statement:

- When telemetry is OFF (the default), the only added cost is the
  `telemetryRing.isEnabled()` branch in the frame function and the
  `telemetryEnabled` branch at the FrameTiming/thermal call sites:
  unmeasurable by construction, and the off path does no I/O, no
  allocation, and no JNI.
- When telemetry is ON, the added cost is the existing profiler
  instrumentation (gpuClock + FrameStats accumulation, already
  paid whenever PROFILE is on) plus one ring push per 120 frames
  plus one file append per ~10 s. Whether that moves frame times
  on the Pixel is DEVICE-OWED: the A/B procedure is to play the
  same route twice (telemetry off, telemetry on) and compare the
  FrameTiming windows the telemetry itself records in the ON run
  against the RamenPerf log lines of the OFF run, under matched
  thermal conditions. The <1% CPU target is UNMEASURED until that
  run exists; this document does not claim it.

## 6. Coverage-manifest wiring

`docs/validation/coverage-manifest.md` holds the feature/status
table (from the P0 manifest draft, plus P2/P3/P4 features). Status
meanings are the draft's, unchanged: NOT EXERCISED / EXERCISED /
INSTRUMENTED / VALIDATED / FAILED, per (feature, context, build),
with VALIDATED requiring assertions to pass, never mere encounter.

`tools/telemetry-summary.py` consumes telemetry files and emits
INSTRUMENTED *candidates* under four mechanical rules. Candidates
are never promotions: promotion requires the criteria check in the
manifest doc, applied by a human or by P8 (consolidated reports).
The tool never writes the manifest.

| Rule | Evidence | Candidates | Caveat the criteria check must settle |
|---|---|---|---|
| R1 | Any `frame_window` | F16, F17 | Render-cost measurements exist; the upload-halving / cache criteria still need their before/after comparison. |
| R2 | `frame_window` with scenario `golden_chicken_four` | F04, F05 | 4-player live-fight rendering was measured. The scenario is presence-based, NOT boss identity: the record does not say which boss fought. |
| R3 | Any `thermal` | F27 | Thermal decisions logged with inputs (status, headroom, caps). |
| R4 | Any `timing_window` | F16 | Callback/submission measurements exist. |

Deliberately NOT suggested from telemetry: boss identity (F04/F05/
F06 need the boss named; records do not carry it), quest/narrative
correctness (F29: a render window does not evidence logic),
voice/audibility (F12), controller feel/hardware (F21-F25), or any
VALIDATED status. HOST population of the manifest for F01-F30 is
P8 work (from gate reports); P4 populates exactly one row honestly:
F33 HOST VALIDATED by this push's gate (see the manifest).

## 7. What was deliberately NOT built

- Export: no share, no upload, no in-app viewer. Retrieval is
  Boss's explicit `adb pull`. A QA Lab viewer is P5 work.
- Presented-frame timing: no backend exists (P0 audit §2.7); no
  record claims it.
- Profiler-counter snapshots: `profileJson` stays logcat-only.
- Per-frame raw samples: only window summaries are persisted.
- Wireless/RTT measurements: no backend exists (P0 audit §2.8).
- Dashboard/trend store: P10, last.
- Any change to save format, JNI frame contract, canon, gameplay
  rules, test baselines, or the checksum expectation.

## 8. Device evidence owed (Boss's hand)

1. Settings row 5 shows "Passive telemetry: OFF" on first run;
   toggling ON persists across relaunch; toggling OFF stops
   recording (no new files grow).
2. A bounded session (a few minutes of normal play, telemetry ON)
   produces `telemetry-*.jsonl` files under the app's files dir;
   `adb pull` retrieves them; `telemetry-summary.py` parses them
   with no malformed lines and plausible counts.
3. Frame windows keep flowing across PROFILE toggles (the sink
   re-arm); the first window after enabling is a truthful 120-frame
   summary.
4. Background + return: the final drain persisted the last ring;
   no records are lost beyond one ring on process death.
5. Overhead feel: no perceptible frame difference with telemetry
   ON during normal play; the A/B procedure in §5 run under
   matched thermal conditions for the <1% claim.
6. Thermal records appear on the 10 s cadence with fps/height caps
   matching the RenderBudget behavior; headroom is a number on the
   Pixel (SDK 37), not null.
7. No telemetry activity of any kind with the toggle OFF: no
   files created, no drain JNI traffic, no wakeups.
