# Device-evidence backlog (validation system P10)

The structured record of every piece of device evidence owed for this
game: what check to run, on what device, what artifact it must
produce, and whether that artifact exists yet. The backlog is the
INPUT-side tracker. The consolidated report (`tools/consolidated-report.py`,
P8) is the OUTPUT-side aggregator: it consumes evidence files and
assesses features. The backlog records where evidence lives and what
is still owed; it never assesses a feature and never writes the
coverage manifest. Promotion of a manifest status stays a human
criteria check per `docs/validation/coverage-manifest.md`.

The Pixel is a production personal device first and a test device
second. Nothing in this milestone contacts it: the backlog is a
record, the tool is a record-keeper, and every check is Boss's hand
on a build he installs.

## 1. The file

`docs/validation/device-backlog.json` is the record: one object with
`backlog_version` (1) and `items`, an array of item objects. It is
edited through `tools/device-backlog.py` only; hand edits risk the
invariants the tool enforces (unique ids, known statuses/classes,
EVIDENCED only with a record, BLOCKED only with a reason). The JSON
is the source of truth; the Markdown rendering (`render` command) is
a generated snapshot, never edited by hand.

At ship time the backlog holds 160 items, all NOT_EVIDENCED: 6 class
B, 18 class C, 122 class D, 14 class E. Counts move as evidence is
recorded; run `summary` for current numbers, never copy them from
this doc.

## 2. Item schema

| Field | Meaning |
|---|---|
| `id` | Stable id, `DEV-NNN`. Never reused; new items take the next number. |
| `milestone` | The feature/milestone the check belongs to (grouping label). |
| `feature` | Closest coverage-manifest feature id (F01-F34), or empty when no single feature applies. Advisory grouping, not a suite-to-feature mapping. |
| `source_id` | The stable reference in the source doc (checklist number, design-doc section, arena id), or empty. |
| `title` | One-line name of the check. |
| `check` | The exact check: device, build, steps, what to observe. |
| `device` | The device/build context the check runs in. |
| `evidence` | The artifact expected (screenshot, logcat capture, adb-pulled file, measured numbers, written observation). |
| `class` | B, C, D, or E per the P0 rubric (§4). |
| `status` | NOT_EVIDENCED, EVIDENCED, or BLOCKED (§3). |
| `source` | The doc the check was transcribed from. |
| `blocked_by` | What gates the check (a build, a decision, hardware), or empty. A stated gate is not a BLOCKED status (§3). |
| `blocked_reason` | Non-empty exactly when status is BLOCKED. |
| `evidence_record` | The latest recorded evidence, or null. Fields: `evidence_path`, `evidence_sha256`, `commit` (40-char hex SHA of the build), `device`, `outcome`, `notes`, `recorded_at_utc`, `recorded_by`. |
| `evidence_history` | Prior evidence records for the item, oldest first. Re-marking moves the old record here; nothing is deleted. |

## 3. Statuses (distinct meanings, no silent promotion)

| Status | Meaning | Who/what may set it |
|---|---|---|
| NOT_EVIDENCED | No artifact has been recorded for this item. The default for every item until evidence arrives. | Default only, and `unblock`. |
| EVIDENCED | A real artifact exists, recorded with its path + SHA-256, the build commit, and the device identity. Says that evidence EXISTS; it does not say the check passed. The `outcome` field records what was observed (including a failure). | `mark` only, with all three provenance inputs. |
| BLOCKED | The check cannot run, for the stated reason. | `block` only, with a reason. Never on an item that already has evidence (a flag must not hide a record). |

Rules:

1. EVERY item starts NOT_EVIDENCED. Inventing, synthesizing, or
   backdating evidence is forbidden: no item moves without a real
   artifact file that exists at mark time.
2. `blocked_by` is a stated gate (a future build, an open decision,
   hardware not yet present), not a status. An item with a gate
   stays NOT_EVIDENCED until its evidence exists; BLOCKED is
   reserved for an operator judgment that the check cannot run,
   with the reason recorded.
3. Evidence is per build: the record names the commit it came
   from. A new build does not erase an old record (it moves to
   `evidence_history` on re-mark), but an old record never claims
   anything about a new build.
4. EVIDENCED never implies a manifest status. A recorded artifact
   is input to the criteria check; the manifest moves only when
   that check passes, by a human hand.
5. Statuses render as text labels plus symbols (`[ ]`, `[x]`,
   `[!]`) in every tool output. The symbol is never the sole
   indicator (manifest rule 5); no color is used at all.

## 4. Classes (P0 rubric, summary)

B: emulator required (a real Android runtime, no Pixel-specific
behavior). C: passive Pixel observations required (measurements
during normal play, no scripted interaction). D: explicit
real-device interaction required (a human driving the Pixel: feel,
readability, flows). E: external hardware required (hub +
controllers, multiple phones, iPhone Safari). The rubric, not the
author, decides; a batch is never classified below the highest
category of its contents. The full rubric with worked examples is
in the P0 manifest draft and `coverage-manifest.md` §5.

The backlog covers B/C/D/E. Class A (host sufficient) has no place
here: host evidence lives in gate reports, not in a device backlog.
The B items are the emulator follow-ups that gate device claims
(GameActivity on the emulator, the replay bridge, permission-flow
driving, the optional second emulator host, Studio in a real
browser); they are included because the backlog tracks owed
validation evidence, and those follow-ups are owed.

## 5. Workflow (Boss's hand, then the tool)

1. Pick an item: `python3 tools/device-backlog.py list
   --status NOT_EVIDENCED` (filter by `--class`, `--milestone`,
   or `--feature`). Read the full check with `show DEV-NNN`.
2. Run the check on the device, on a build Boss installed. No
   agent installs, wakes, unlocks, or drives the Pixel.
3. Retrieve the artifact: `adb pull` for on-device files
   (telemetry `telemetry-*.jsonl`, QA Lab `qa-*.jsonl`),
   screenshots, logcat captures. Keep the artifact in a
   workspace evidence dir; the backlog records its path, it
   does not hold the bytes.
4. Record it: `python3 tools/device-backlog.py mark DEV-NNN
   --evidence <path> --commit <verified live ref of the
   installed build> --device "<device identity>"
   [--outcome TEXT] [--notes TEXT]`. The tool refuses without
   all three provenance inputs, refuses a missing evidence
   file, and refuses a commit that is not a 40-char hex SHA.
   It hashes the artifact and writes the record atomically.
5. The consolidated report consumes the evidence: pass the
   telemetry summary, QA records, or emulator manifest to
   `tools/consolidated-report.py` as usual. The backlog and
   the report agree by construction: both name the commit and
   the evidence paths.
6. The backlog change reaches main through the normal push
   train (full gate, no force-push). The tool never pushes.

To flag an item that cannot run: `block DEV-NNN --reason TEXT`.
To clear the flag: `unblock DEV-NNN`. To see the whole backlog
as one readable page: `render [--out <file>]` (the file is
workspace-side; the tool writes only the file named).

## 6. Sources (where the items came from)

Every item names its source doc. The ship-time inventory was
transcribed from: the P0 audit (§2.10 device gaps) and manifest
draft (rubric + feature list); `telemetry-design.md` §8 (7
items); `qa-lab-design.md` §8 (8 items); `emulator-automation.md`
gaps (5 items); the Math Advantage reports (§7/§6/device-owed:
14 items, including the integration-gated Phase 1/boss/quantization
items); `FEEL_ALIVE_DEVICE_CHECKLIST.md` (F1-F40 + D18/D22/D24:
43 items); `ARENA_DISTINCTNESS_CHECKLIST.md` + the arena DECISIONS
entries (19 arenas + 2: 21 items); the Anime Worcester stage
entries in DECISIONS.md (13 items); the NPC milestone entries (5
items); `docs/voice.md` (11 items); the engine-round entries (2
items); the fight-text/text-bombardment entries (5 items); the
TPU Milestone 1 entry (1 item); the Kuru Kuru entries (2 items);
the G5/G6/G8 entry (1 item); the CalibrationActivity entry (1
item); the disconnect-fix entry (2 items); the pause-fix entry
(1 item); the post-defeat entry (1 item); the QTE/tutorial-fix
entry (1 item); the wireless audit milestone criteria (13 items);
the Stage H record (2 items); the F02 manifest note (1 item).

Two source texts were corrected at transcription time, and the
corrections are stated in the items themselves: the Feel Alive
checklist's 90-tick mash window predates the 2.5 s (150-tick) fix
(item DEV-045, F11), and its 30 FPS floor predates the confirmed
60 FPS target (item DEV-076, D22). No other source claim was
altered.

## 7. Deliberately NOT in the backlog

- PC-side checks (checklist D7, D26): gate/PC work, not device
  evidence. They live in the gate-dispatch record, not here.
- The D25 25-NPC merge interaction step: superseded (the merge
  landed as Batches 1+2); the live 25-NPC device items are the
  mesh-cache/scheduler items above.
- TPU Milestone 2/3 device evidence: no model, backend, or
  harness exists yet (Milestone 0 is NOT READY); items are added
  when those milestones land, not before.
- The Ramen Party crash repro/logcat: a bug investigation tracked
  by the crash audit, not a validation check; it is not a
  backlog item.
- Product decisions (Golden phase-2 legacy pop, charge-stack
  design, NPC density): decisions are not evidence. Items gated
  on a decision name it in `blocked_by`.
- A dashboard or trend store: the `render` output and `summary`
  counts are the P10 view. No second status store is built; the
  JSON file is the only record.

## 8. How to run

```sh
# Validate the backlog file:
python3 tools/device-backlog.py validate

# Current counts:
python3 tools/device-backlog.py summary

# Everything still owed in class E:
python3 tools/device-backlog.py list --status NOT_EVIDENCED --class E

# One item in full:
python3 tools/device-backlog.py show DEV-001

# Record evidence (all three provenance inputs required):
python3 tools/device-backlog.py mark DEV-001 \
    --evidence ~/workspace/evidence/telemetry-session-1.jsonl \
    --commit <verified live ref> --device "Pixel 10 Pro XL" \
    --outcome "PASS" --notes "bounded session, 4 minutes"

# Readable snapshot (workspace-side):
python3 tools/device-backlog.py render --out ~/workspace/device-backlog.md

# Self-test (63 checks, fixtures only, no network/builds/device):
python3 tools/device-backlog-selftest.py
```

`--backlog <path>` overrides the backlog file for every command
(the self-test uses temp files this way). Exit codes: 0 success;
1 refusal/usage error; 2 malformed backlog (nothing written).
