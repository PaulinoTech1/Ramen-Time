package com.ramentime.game.controllers;
/** Pure passive-telemetry policy (validation system P4). No Android
 * APIs: probe-tested on a plain JVM like VoicePolicy. This class owns
 * the decisions that must never drift: telemetry is opt-in and OFF
 * by default, the opt-in lives in its own settings prefs file (never
 * the checkpoint format), records stay in app-specific storage under
 * a bounded retention cap, and nothing here exports anything. The
 * export mechanism is a separate Boss-gated decision; there is no
 * export path in this milestone. See
 * docs/validation/telemetry-design.md. */
final class TelemetryPolicy {
 /** Record schema version, shared with gameplay/telemetry.h and
  * tools/telemetry-summary.py. Bump all three together, never one
  * alone. Readers reject unknown versions. */
 static final int SCHEMA_VERSION=1;
 /** Settings prefs file holding the opt-in. Separate from the
  * checkpoint prefs ("arena-checkpoint"/"market-campaign"), the
  * roster prefs ("profiles"), and the display prefs ("display"):
  * the opt-in is a device setting, not campaign state, and a New
  * Game wipe must never silently re-enable or disable it. */
 static final String PREFS="telemetry";
 static final String KEY_ENABLED="enabled";
 /** Default: OFF. Recording starts only after an explicit user
  * toggle in the Settings panel. A persisted opt-in resumes on the
  * next launch (same precedent as the reading-voice toggle); the
  * default governs first run and any unreadable prefs value. */
 static final boolean DEFAULT_ENABLED=false;
 /** App-specific storage subdirectory under getFilesDir(). Records
  * never leave the device through this code: no network, no share
  * intent, no MediaStore, no backup flag. Retrieval is Boss's
  * explicit adb pull of the app-specific directory. */
 static final String DIR_NAME="telemetry";
 /** Retention bound: at most 8 session files. The store deletes the
  * oldest file when a roll would exceed this count. */
 static final int MAX_FILES=8;
 /** Retention bound: at most 64 KiB per file. At ~350 bytes per
  * record line this holds ~180 records per file, ~24 minutes of
  * 10-second windows per file, ~3 hours across all 8 files. */
 static final long MAX_BYTES_PER_FILE=65536L;
 static boolean shouldRecord(boolean enabled) { return enabled; }
}
