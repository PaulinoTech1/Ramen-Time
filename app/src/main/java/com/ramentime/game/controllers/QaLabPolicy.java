package com.ramentime.game.controllers;
/** Pure RAMEN QA LAB policy (validation system P5). No Android
 * APIs: probe-tested on a plain JVM like TelemetryPolicy. This class
 * owns the decisions that must never drift: the Lab runs only on an
 * explicit tap (there is no toggle because there is nothing to
 * toggle: no code path reaches the runner except the tap handlers),
 * checks run against scratch state and never touch the player's
 * save, results stay in app-specific storage under a bounded
 * retention cap, and nothing here exports anything. The Lab records
 * OUTCOMES, never manifest statuses: a Lab PASS on the Pixel is
 * evidence a human or P8 may use toward INSTRUMENTED or VALIDATED
 * per the manifest criteria check, never itself a promotion. See
 * docs/validation/qa-lab-design.md. */
final class QaLabPolicy {
 /** Record schema version for the qa_run / qa_result JSON lines.
  * The native result lines are key=value text, not JSON; this
  * version covers the Java-built JSON only. Readers reject
  * unknown versions. */
 static final int SCHEMA_VERSION=1;
 /** App-specific storage subdirectory under getFilesDir(). A
  * separate directory from telemetry/ keeps telemetry-summary.py
  * from ever seeing QA records and keeps QA retention
  * independent; the store mechanism, JSON conventions, and caps
  * are the P4 shapes. Retrieval is Boss's explicit adb pull. */
 static final String DIR_NAME="qa";
 /** Filename prefix for the store (qa-000001.jsonl). */
 static final String FILE_PREFIX="qa";
 /** Retention bound: at most 8 result files. The store deletes
  * the oldest file when a roll would exceed this count. */
 static final int MAX_FILES=8;
 /** Retention bound: at most 64 KiB per file. */
 static final long MAX_BYTES_PER_FILE=65536L;
 /** Check ids, in panel order. */
 static final String CHECK_REPLAY="replay";
 static final String CHECK_CODEC="codec";
 static final String CHECK_RENDER="render";
 static final String[] CHECKS={CHECK_REPLAY,CHECK_CODEC,CHECK_RENDER};
 /** Panel display names, in CHECKS order. */
 static final String[] NAMES={"Replay determinism","Save-codec round-trip","Render probe (scene 1)"};
 /** Footnotes spoken with the selected row, in CHECKS order. Each
  * states what the check proves and its honest boundary. */
 static final String[] NOTES={
  "Runs the golden replay twice on scratch state. Pass means the two runs agree. The golden comparison is recorded, not asserted.",
  "Round-trips all 43 save records on scratch state and probes corruption rejection. Never reads the player's records.",
  "Renders one frame of the render-only probe fixture and checks draw submission and the GL error flag. Restores the scene."};
 /** Outcomes. A check that cannot complete reports TIMEOUT or
  * ERROR with the reason; it never fakes a result. */
 static final String PASS="PASS";
 static final String FAIL="FAIL";
 static final String CANCELLED="CANCELLED";
 static final String TIMEOUT="TIMEOUT";
 static final String ERROR="ERROR";
 /** The golden replay asset, read on tap. A byte-identical copy
  * of tests/replays/opening_fight_600.replay, pinned identical
  * by the host suite. */
 static final String REPLAY_ASSET_PATH="replays/opening_fight_600.replay";
 /** Render-probe poll bound: the capture must complete within
  * 2,000 ms, polled every 50 ms. Cancellation is checked every
  * poll iteration. */
 static final long RENDER_DEADLINE_MS=2000L;
 static final long RENDER_POLL_MS=50L;
 /** The ONLY probe scene the Lab may select. Scene 1 draws local
  * temporaries and never touches the Session; scenes 2-15 call
  * graphicsFixture, which REPLACES the live Session. The scene
  * number is a constant, never a parameter. */
 static final int RENDER_PROBE_SCENE=1;
 static boolean isCheck(String id) { return CHECK_REPLAY.equals(id) || CHECK_CODEC.equals(id) || CHECK_RENDER.equals(id); }
 static boolean isOutcome(String outcome) { return PASS.equals(outcome) || FAIL.equals(outcome) || CANCELLED.equals(outcome) || TIMEOUT.equals(outcome) || ERROR.equals(outcome); }
}
