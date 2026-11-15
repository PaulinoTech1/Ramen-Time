# RAMEN QA LAB: one-tap on-device checks (validation system P5)

Tier 4 of the validation system: a menu inside the game that runs
bounded, on-demand checks against the live device build and records
the results on the device. This document is the design contract:
where the menu lives, what each check proves, what bounds it, and
what it deliberately does not do. It implements the Tier 4 row of
the P0 audit (no QA menu, no scripted sequences, no test abort
policy existed) and the P0 manifest draft's status rules. The
Pixel is a production personal device first and a test device
second; every rule below follows from that.

## 1. Hard rules (from the directive, non-negotiable)

- The Lab runs ONLY on an explicit tap. Nothing runs on launch,
  in the background, on a timer, or on any automatic trigger.
  There is no opt-in toggle because there is nothing to toggle:
  the Lab is inert until tapped, structurally, not by a flag.
  No code path reaches the check runner except the tap handlers.
- NEVER wake/unlock the Pixel, NEVER launch tests automatically,
  NO background polling, NO security-setting changes, NO
  battery-optimization exemption, NO wake locks, NEVER interfere
  with calls, messages, or other apps.
- NEVER touch the player's save/checkpoint data. Every check
  runs against scratch state (a heap Session the check builds
  and discards) or against render-only state; no check calls a
  restore path, writes a prefs file holding campaign data, or
  reads the live Session. The render check flips one render
  integer and restores it (see §4). The Lab writes exactly one
  thing: its own result files under its own directory.
- NO results leave the device through this code: no network, no
  share intent, no MediaStore, no backup flag. Retrieval is
  Boss's explicit `adb pull` of the app-specific directory.
  There is NO export path in this milestone; export/viewer work
  beyond the on-screen panel is a separate Boss-gated decision.
- NO Pixel contact of any kind was made to build this milestone.
  Device validation is Boss's hand on a build he installs.
- A check failure must NEVER affect gameplay: the runner catches
  every failure mode, the store never throws, a check that
  cannot complete reports TIMEOUT or ERROR with the reason, and
  the render check restores the scene even when cancelled or
  timed out.
- No input content, no personal data, no identifiers. Result
  records carry check outcomes, hashes, counts, and build/model
  labels only. No serial, no ANDROID_ID, no account, no save
  content, no input data.

## 2. Where the menu lives (decision + justification)

The Lab is a pause-menu panel in GameActivity: Pause > Settings >
row 6 "RAMEN QA LAB" > panel 5. One tap from Settings opens it;
one tap on a check row runs that check; one tap on STOP (or
Circle/Dodge while a check runs) cancels it. A "MENU: QA LAB"
button in the touch action bar opens the panel directly, the
same pattern as the Settings/Character/Quests buttons; running
checks needs a controller, the same as the rest of the game
(touch-only play is not supported, C8).

Why GameActivity and not the ControllerActivity diagnostics
area: every check needs the loaded native simulation (replay
and codec checks step a scratch Session through the real
`Session::step` and the real save codecs) or the live GL
context (the render check). ControllerActivity is the launcher:
it loads neither the native library nor a GL surface, and
giving it a second native init path would risk session-state
confusion for no benefit. The Lab is in-game only, by design:
it cannot run from the lobby, and it cannot run while the game
is not the foreground activity.

Why a settings row and not a pause-menu entry: the pause menu
entries are game actions (Resume, Character, Bowl Builder,
Quest Journal, World Map, Settings, Controller Options, Return,
Restart). The Lab is a diagnostics tool, not a game action; it
belongs with the other device-facing settings (telemetry row 5
is the precedent). The panel numbering follows the existing
scheme: panel 5 is the first free number (0 menu, 1 character,
2 quests, 3 settings, 4 controllers).

Voice: panel 5 speaks like the settings panel (the selected
row plus its footnote) through the same single voice, via the
existing `pauseSpeakable` choke point. Check outcomes are
spoken as the selected row's value changes, the same way the
telemetry row speaks ON/OFF.

## 3. Checks offered (what each proves, and its bounds)

Three checks ship. Each is bounded, cancellable between phases
or in its poll loop, and reports one of PASS / FAIL /
CANCELLED / TIMEOUT / ERROR with evidence. A check that cannot
run honestly reports why; it never fakes a result.

### 3.1 Replay determinism (check id `replay`)

What it proves: the device build's simulation is deterministic
for the checked-in golden replay. The Lab reads
`assets/replays/opening_fight_600.replay` (a byte-identical
copy of `tests/replays/opening_fight_600.replay`, pinned
identical by the host suite), parses it with the strict P2
parser, and runs it TWICE through `verifyReplay` on scratch
Sessions. PASS requires: the parse succeeds, the recorded seed
verifies against the constructed initial state (a mismatch
refuses the run, per P2), the arena invariant holds after every
step of both runs, all checkpoints are present in both runs,
and the two runs' checkpoint hashes are identical.

The result ALSO records the golden comparison (observed vs the
file's expected hashes, per checkpoint) as evidence fields.
That comparison is NOT part of PASS/FAIL: the P2 determinism
scope is same-toolchain only, the golden hashes were produced
by g++/MSVC, and the device build is NDK clang, whose float-text
agreement is UNMEASURED. A divergent golden comparison on
device is recorded evidence toward (or against) a future
toolchain-equivalence proof, never a check failure and never
a silent pass. The Lab asserts determinism (run vs run), not
cross-toolchain equality.

Bounds: the replay text is capped at 1 MiB, enforced natively
before parsing; the golden file is 181,638 bytes / 600 ticks.
Each single run is atomic (one JNI call, no mid-run cancel);
cancellation is checked between the two runs and before the
first. The double run is fast (host timing is printed by the
host suite, not asserted; device timing is recorded per run).

### 3.2 Save-codec round-trip (check id `codec`)

What it proves: the device build's save codecs round-trip.
The check builds two scratch states (a default-constructed
Session and a fresh-fight Session stepped 60 ticks on fixed
scripted inputs), serializes all 43 records of the P2 hash
surface with the existing save writers, loads each back into a
fresh scratch Session with the existing loaders, re-serializes,
and requires byte-identity per record plus whole-session hash
equality (`replayStateHash` before == after). It also probes
corruption rejection on three records (arena, quests, totality
wall): a flipped payload byte and an empty/garbage input must
be rejected by the loader (the hash header makes this
deterministic).

Two records need valid constructed values, because their
defaults have no valid record BY DESIGN, and the check pins
both rejections as probes before completing the states: an
unborn campaign (id 0) is rejected by `loadCampaign` (a
campaign record only exists once a campaign is born), and the
replay fixture's skipped-dialogue opening is rejected by
`loadOpeningState` (a real save can only reach the Fight stage
by playing through the dialogue). The scratch states are
completed with a campaign id (distinct per state, proving the
id itself round-trips) and `MarketOpening::afterOrder()` for
the fight state. Neither rejection is a defect; both are the
loaders doing their job, and both are pinned so a future
loosening shows up in the gate.

Coverage boundary, stated honestly: the two scratch states
exercise default values and fight values; non-default landmark
/ roster / narrative values are NOT manufactured on device.
Full rich-state codec coverage stays host-owned
(`save_integrity`, `save_migration`, `qf_save_fuzz`). The
device check proves the NDK toolchain's codec behavior on the
states it builds, nothing more. The regional projection is not
exercised (neither scratch state has a regional fight).

Bounds: one JNI call, atomic, no mid-run cancel; cancellation
is checked before starting. No file or prefs access of any
kind; the check never sees the player's records.

### 3.3 Render probe, scene 1 (check id `render`)

What it proves: one paused frame renders the render-only probe
fixture with real draw submission and no GL error. The check
sets probe scene 1 (the ONLY probe scene that is safe inside a
live game: it draws local temporaries and never touches the
Session), requests one frame, and captures the draw-count delta
and the GL error flag for that frame from inside the frame
function. PASS requires: the capture completed within the
2,000 ms poll deadline, the draw delta is positive, the GL
error flag is clear (stale errors are drained at the start of
the captured frame, so the flag belongs to this frame), and
the probe scene reads back 0 after restoration.

Scenes 2-15 are NEVER used by the Lab: `setGraphicsProbeScene`
for scenes >= 2 calls `graphicsFixture`, which REPLACES the
live Session (`s = Session{}`). They are safe only in a
dedicated probe launch (the `gfxProbe` intent path, which
never persists campaign state), never inside a live game. The
Lab has no code path that can select them: the scene number is
a constant, not a parameter.

Bounds: one frame, one 2,000 ms poll loop (50 ms interval),
cancellation checked every poll iteration. The scene restore
runs on every exit path (pass, fail, cancel, timeout) via the
GL-thread queue, and a final render request repaints the
normal scene. If the activity backgrounds mid-check, `onPause`
cancels the run; the restore is still queued.

### 3.4 Deliberately NOT checks (recorded, not faked)

- Lifecycle (rotation, background/restore): P3 emulator
  territory. An app cannot honestly script its own rotation or
  backgrounding from inside; the emulator smoke run owns this.
  NOT EXERCISED by the Lab, with this reason.
- Presented-frame timing / FPS: no backend exists (P0 audit
  §2.7). The Lab reports draw counts and GL errors, never FPS.
- Wireless latency / RTT: no backend exists (P0 audit §2.8).
- Probe scenes 2-15: destructive to the live session (§3.3).
- Live-save inspection: the Lab never reads the player's
  records. Save integrity on a real save is Boss's hand with a
  backed-up save (manifest F02, PIXEL column).
- Any check requiring external hardware (hub, controllers,
  phones): class E, human-driven, never scripted here.

## 4. Isolation argument (why the live game is safe)

- Replay and codec checks run on heap Sessions built inside
  the JNI call. They never reference the live `session` or
  `arena` globals, never call a save/restore JNI function, and
  never touch SharedPreferences, files, or the network. The
  JNI functions take `arenaMutex` conservatively (the same lock
  the frame pump holds), serializing the scratch work against
  paused renders; the scratch Sessions share no mutable state
  with the live sim, and the lock exists to guard against
  unknown shared state, not known sharing.
- The render check mutates exactly one integer
  (`graphicsProbeScene`), to the one value whose draw path is
  proven render-only, and restores it on every exit path. The
  capture block in the frame function only READS counters and
  the GL error flag; it changes no render state.
- The runner thread is a daemon thread owned by the Lab panel
  flow. It posts results back to the UI thread only through
  `runOnUiThread`, guarded by a generation counter so a stale
  run cannot overwrite a newer panel state. If the process
  dies mid-run, at most one result record is lost; campaign
  data is untouched by construction.
- The store (`TelemetryStore` with a `qa-` prefix) never
  throws, never blocks gameplay, and only ever deletes files
  it created. A storage failure sets the failed flag and the
  run still reports on screen.

## 5. Result recording (reuses the P4 store shapes)

Results live in `<getFilesDir()>/qa/` as `qa-000001.jsonl`,
one JSON object per line, schema v1, via the P4
`TelemetryStore` mechanism (append-only, rotation, oldest-first
deletion) with a filename-prefix parameter. Caps are the P4
caps: 8 files, 64 KiB per file. A separate directory (not the
telemetry directory) keeps `telemetry-summary.py` from ever
seeing QA records and keeps QA retention independent; the
format, rotation, and fail-closed contract are shared, not
duplicated. Two record kinds:

| Kind | Contents |
|---|---|
| `qa_run` | One per check run: build/model labels (same fields as the telemetry session header), the check id, `commit: null` (same provenance rule as P4: the build does not embed its commit; the operator supplies it). |
| `qa_result` | One per check run: check id, outcome (PASS/FAIL/CANCELLED/TIMEOUT/ERROR), wall start/finish, duration ms, and an evidence detail string (checkpoint hashes + golden comparison for replay; per-record table for codec; draws/error/scene for render). |

The Lab panel ALSO shows the last outcome per check on screen
(the panel IS the P5 viewer). The `.jsonl` files exist for
`adb pull` and for P8 (consolidated reports). No summary tool
ships in P5; P8 consumes these records.

Status vocabulary: the Lab records OUTCOMES, never manifest
statuses. It never writes `coverage-manifest.md`. A Lab PASS
on PIXEL is evidence a human or P8 may use toward INSTRUMENTED
or VALIDATED per the manifest's criteria check; it is never
itself a promotion. FAILED is sticky per the manifest rules
and is set only by the criteria check, not by the Lab.

## 6. What was deliberately NOT built

- Export: no share, no upload, no in-app result browser beyond
  the panel's last-outcome lines. Retrieval is `adb pull`.
- A QA summary/aggregation tool (P8 work).
- Presented-frame timing, wireless/RTT measurement, probe
  scenes 2-15, lifecycle scripting, live-save inspection (§3.4).
- Any change to save format, the JNI frame contract (132/139
  untouched; five additive JNI functions only), canon, gameplay
  rules, test baselines, or the checksum expectation.
- Any new storage format: the store mechanism, JSON conventions,
  and retention caps are the P4 shapes with a new directory and
  filename prefix, justified in §5.

## 7. Classification

This batch classifies D (explicit real-device interaction
required): its acceptance needs a human opening the Lab on the
Pixel, running each check, confirming the live save is
untouched, and confirming nothing runs unprompted. The host
gate being green does not validate the on-device behavior.

## 8. Device evidence owed (Boss's hand)

1. Settings row 6 reads "RAMEN QA LAB"; opening it shows the
   three checks plus Back, all "Not run yet" on first open.
2. Each check runs on one tap and reports an outcome on screen
   with a one-line evidence summary; the run takes seconds, not
   minutes; STOP cancels a running check and the panel shows
   CANCELLED.
3. The live save is untouched: after running all three checks,
   resume the game and confirm the campaign/fight state is
   exactly as paused (same area, same fight, same HP/eggs), and
   Continue after a background+return restores the same state.
4. Nothing runs unprompted: with the Lab never opened, no
   `qa/` directory appears and no result files exist; opening
   the panel without tapping a check creates no files.
5. The render check leaves the scene normal: after it runs,
   the game view behind the pause menu shows the normal scene,
   not the probe fixture.
6. `adb pull` of the app's `qa/` directory retrieves
   `qa-*.jsonl` files that parse as one JSON object per line
   with `qa_run` + `qa_result` pairs per run.
7. Voice: the Lab rows speak like settings rows (selected row
   plus its footnote); outcomes speak as the row value changes.
8. The replay check's golden comparison is recorded (match or
   divergent, with the checkpoint hashes); a divergence is
   evidence for the toolchain-equivalence question, not a
   failure to fix by re-baselining.
