# Ramen Time feature-coverage manifest (validation system P4)

The per-feature, per-context validation status table. Landed by P4
from the P0 manifest draft (workspace-side, base 41571e8a), plus the
P2/P3/P4 features; extended by P5 (F34, the QA Lab). This document is the manifest of record; the
draft is superseded by it. Statuses are evidence, not opinion: a
status moves only when the evidence named below exists, on a stated
build, in a stated context.

## 1. Statuses (distinct meanings, no silent promotion)

| Status | Meaning | Who/what may set it |
|---|---|---|
| NOT EXERCISED | No evidence the feature ran in the stated context since the entry was created or reset. The default for every feature on every new build until evidence arrives. | Default only. |
| EXERCISED | The feature ran: an execution trace, log line, screenshot, or test run proves the code path executed in the stated context. Says NOTHING about correctness or performance. | Automated evidence or a human-recorded observation with an evidence path. |
| INSTRUMENTED | EXERCISED plus relevant measurements were collected for this feature in this context (metric list per feature class in §3). Says NOTHING about whether the measurements are good. | Automated evidence only: a metrics record naming the feature, the context, and the values. |
| VALIDATED | INSTRUMENTED plus every applicable assertion/acceptance criterion for this feature passed in this context, on a stated build, with the evidence retained. Host-validated is not device-validated. | Automated gate (host/emulator) or a recorded device acceptance run. Never by encounter alone. |
| FAILED | An applicable assertion or acceptance criterion failed in this context on a stated build, with the failure log retained. FAILED overrides every other status for that build+context until a new passing run supersedes it. | Automated gate or recorded device run. A failure must name the criterion, the build, and the log. |

Rules:

1. Statuses are per (feature, context, build). Contexts: HOST,
   EMULATOR, PIXEL. A feature may be VALIDATED on HOST and NOT
   EXERCISED on PIXEL at the same time; the table shows all three
   columns, never a single blended status.
2. EXERCISED never implies INSTRUMENTED; INSTRUMENTED never
   implies VALIDATED. Promotion requires the evidence in §3.
3. A status never carries forward across builds automatically. A
   new build resets every feature to NOT EXERCISED in every
   context until fresh evidence arrives, except where §4 allows
   carry-forward (PROPOSED, not implemented, needs Boss's word).
4. FAILED is sticky per build: cleared only by a new passing run
   on a new build (or the same build after a documented
   environment fix, with the cause recorded). Never cleared by
   deleting the record.
5. Color must never be the only indicator. Statuses render as text
   labels plus distinct shapes/symbols in any dashboard (P10).

## 2. Feature table

Statuses below are as of the P5 push unless an evidence column says
otherwise. HOST population for F01-F30 from gate evidence is P8
work (consolidated reports); P4/P5 populate exactly two rows honestly
(F33, F34, their pushes' gates) and leave the rest NOT EXERCISED rather
than back-filling claims no report supports. EMULATOR/PIXEL
columns stay NOT EXERCISED until P3/P4 evidence runs exist.

| ID | Feature | HOST | EMULATOR | PIXEL | Evidence / note |
|---|---|---|---|---|---|
| F01 | Native regression gate | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | P8 populates from gate reports. |
| F02 | Save-record integrity + migration | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL needs migration on a real save (Boss's hand, backed-up save). |
| F03 | JNI frame contract 132/139 | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | EMULATOR needs the arm64/x86_64 follow-up (P3 gap). |
| F04 | Opening Golden fight (3 phases) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for feel/telegraphs. |
| F05 | Regional boss fights (14 seals) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for feel/visibility. |
| F06 | Pig bosses + Susano | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | Susano cinematics are data-only; wiring is NOT EXERCISED. |
| F07 | QTE system (2.5 s mash, +30% windows) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for cue readability/feel. |
| F08 | Tutorial (12 lessons) + join-on-any-button | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for controller join. |
| F09 | Pause menu readability + scroll policy | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for glass readability. |
| F10 | Fight HUD 40% cap + compact party line | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for real heights. |
| F11 | Text focus (one surface at a time) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for readability. |
| F12 | Voice (on-device TTS, one voice) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | EMULATOR cannot validate voice quality. |
| F13 | NPC scheduler (60/30/10/2 Hz + event) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for frame cost under load. |
| F14 | NPC mesh cache (64) + LOD culling | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for no popping/blanks, frame cost. |
| F15 | NPC separation + interaction selection | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for feel, selection cycling. |
| F16 | Render cache (district cache, neighbor vista) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | Telemetry rules R1/R4 suggest INSTRUMENTED on PIXEL; criteria check owed. |
| F17 | Shadow-buffer upload dedup (Finding 2) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | Telemetry rule R1 suggests INSTRUMENTED on PIXEL; upload-halving comparison owed. |
| F18 | Anime models + breathing | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for appearance, frame cost. |
| F19 | Golden graphics (health bar, farewell, telegraphs) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for readability, no swap pop. |
| F20 | Kuru Kuru counter + logo | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for logo undistorted, fallback red. |
| F21 | 12-player controller engine | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL + hardware (hub, feel, rumble). |
| F22 | Calibration wizard + activity | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL + DualSense (full flow). |
| F23 | Disconnect fairness (D1/D2/D3/D4/D5/D7) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for reclaim flow, map close. |
| F24 | Wireless controllers (Milestone B) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL + phones. INSTRUMENTED unreachable for latency until an RTT backend lands. |
| F25 | Controller Studio + layout format v1 | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | Real browser rendering UNVERIFIED. |
| F26 | Upscaler Milestone 1 (GPU mode, policies) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for modes, resolution, thermal tiers. |
| F27 | Thermal + render budget | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | Telemetry rule R3 suggests INSTRUMENTED on PIXEL; criteria check owed. |
| F28 | Boss-gate guards | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for travel blocking feel. |
| F29 | Cooking / restaurant / quests / narrative | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for readability, flow. |
| F30 | Post-defeat guidance + world-building errand | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | PIXEL for clue clarity on glass. |
| F31 | Deterministic replay (RAMENREPLAY v1) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | P8 populates from gate reports. |
| F32 | Emulator automation (disposable AVD + smoke) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | Smoke PASS 9/9 exists (P3 evidence); EMULATOR status promotion is P8 work, not back-filled here. |
| F33 | Passive Pixel telemetry (P4) | VALIDATED | NOT EXERCISED | NOT EXERCISED | HOST: telemetry suite (56 checks) + TelemetryChecks green on the P4 gate (telemetry-gate-ps5.log, telemetry-java-ps5.log); checksum 2629 held. PIXEL: device evidence owed (telemetry-design.md §8). |
| F34 | One-tap QA Lab (P5) | VALIDATED | NOT EXERCISED | NOT EXERCISED | HOST: qa_lab suite (47 checks) + QaLabChecks green on the P5 gate (qa-lab-gate-ps5.log, qa-lab-java-ps5.log); checksum 2629 held. PIXEL: device evidence owed (qa-lab-design.md §8). Batch class D: acceptance needs explicit device interaction. |

## 3. Evidence required per status (per feature class)

- **Simulation/logic (F01-F08, F13-F15, F23, F28-F29, F31):**
  EXERCISED = suite run or device log showing the path ran.
  INSTRUMENTED = suite run with counts/timings, or
  profiler/FrameTiming output naming the scenario. VALIDATED =
  all applicable suites green on the stated build (HOST) or the
  device checklist items checked with evidence paths (PIXEL).
- **Rendering (F16-F20, F26):** EXERCISED = scene rendered (host
  probe, emulator screenshot, device screenshot). INSTRUMENTED =
  FrameStats/FrameTiming/GpuClock output for the scene. VALIDATED
  = host geometry pins green (HOST) or device screenshots + frame
  metrics meeting the criteria (PIXEL). A screenshot alone never
  VALIDATES gameplay correctness.
- **Input/hardware (F21-F25):** EXERCISED = input flowed through
  the path (virtual or real). INSTRUMENTED = input/latency/
  round-trip measurements recorded. VALIDATED = virtual suite
  green (HOST) or the physical checklist passed on stated
  hardware (PIXEL + named controllers/phones).
- **Policy (F09-F12, F27, F33):** EXERCISED = the policy code ran.
  INSTRUMENTED = policy decisions logged with inputs.
  VALIDATED = JVM/policy checks green (HOST) or on-glass behavior
  matching the policy (PIXEL).

## 4. Carry-forward rule (PROPOSED, not implemented)

VALIDATED on HOST carries forward to a new build only if: (a) the
new build differs from the validated build solely in files outside
the feature's dependency closure (the files the feature's suites
compile, as listed in CMakeLists.txt / the .cmd runner / the
Gradle source set), and (b) the full gate ran green on the new
build. The carry-forward is recorded with both SHAs. PIXEL
VALIDATED never carries forward automatically: a new build resets
PIXEL statuses to NOT EXERCISED until fresh device evidence
arrives, except where Boss explicitly waives re-validation for a
stated build pair. EMULATOR VALIDATED follows the HOST rule with
the emulator image + APK as part of the closure. This rule is
PROPOSED: it must not be implemented without Boss's word.

## 5. Batch classification rubric (A-E, summary)

Every integrated batch gets exactly one classification: the
HIGHEST (most hardware-dependent) category any of its changed
features requires. A batch is never classified below the highest
category of its contents. A: host sufficient. B: emulator
required. C: passive Pixel observations required. D: explicit
real-device interaction required. E: external hardware required.
Downgrading a hardware-dependent test to declare completion is
prohibited; the rubric, not the author, decides. Worked examples
are in the P0 manifest draft. The P4 batch classifies C: its
acceptance needs passive Pixel observations (telemetry-design.md
§8), even though its host gate is green.
