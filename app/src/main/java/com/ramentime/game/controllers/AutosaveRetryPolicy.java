package com.ramentime.game.controllers;

/** Autosave retry policy (save robustness depth 2, 2026-12-09).
 *
 * Android persists the campaign when the native progress revision
 * changes. The old wiring advanced the saved-revision watermark even
 * when the commit failed, so a failed autosave was never retried
 * until some later change happened to bump the revision again, or
 * the app was backgrounded. A crash in between lost the change the
 * autosave had just tried and failed to write.
 *
 * This policy keeps the watermark honest: a revision is only marked
 * saved after a successful commit, and a failure schedules a retry
 * with capped exponential backoff so a persistently failing store
 * is not hammered every frame. Pure and Android-free so the PC
 * checks can pin it. */
public final class AutosaveRetryPolicy {
 private AutosaveRetryPolicy() {}

 /** First retry delay after a failed commit, in milliseconds. */
 public static final long FIRST_RETRY_MS=2000L;
 /** Backoff ceiling: a failing store is retried at most this often. */
 public static final long MAX_RETRY_MS=30000L;

 /** Save attempt outcomes (save depth pass 2). A refused save
  * (mid-fight/cinematic, Boss design: saving only outside fights)
  * wrote nothing, so it must not advance the saved-revision
  * watermark: the old wiring treated refusal as success, so a seal
  * earned mid-fight was marked saved and no autosave ran after the
  * fight until some later change bumped the revision. Refusal is
  * not a failure either: no backoff, no warning; the next frame
  * retries and the save lands as soon as the fight ends. */
 public static final int SAVED=0;
 public static final int REFUSED=1;
 public static final int FAILED=2;

 /** Classify one persist attempt. Refusal wins over the boolean:
  * persistFight reports refusal through its reason channel. */
 public static int outcome(boolean stored,String refusalReason) {
  if(refusalReason!=null) return REFUSED;
  return stored?SAVED:FAILED;
 }

 /** Only a real commit advances the saved-revision watermark. */
 public static boolean advancesWatermark(int outcome) { return outcome==SAVED; }

 /** Only a real commit failure counts toward backoff/warning. */
 public static boolean countsAsFailure(int outcome) { return outcome==FAILED; }

 /** True when an autosave attempt is due: the live revision differs
  * from the last successfully saved revision and any failure
  * backoff has elapsed. */
 public static boolean due(int revision,int savedRevision,long nowMs,long nextRetryMs) {
  return revision!=savedRevision && nowMs>=nextRetryMs;
 }

 /** When the next retry may run after the given number of
  * consecutive failures (1 for the first failure). Doubles from
  * FIRST_RETRY_MS, capped at MAX_RETRY_MS. */
 public static long nextRetryAfterFailure(long nowMs,int consecutiveFailures) {
  int doublings=Math.max(0,Math.min(consecutiveFailures-1,5));
  long delay=Math.min(MAX_RETRY_MS,FIRST_RETRY_MS<<doublings);
  return nowMs+delay;
 }

 /** The saved-revision watermark at the end of a restore (D19). The
  * Continue placement moves the revision, so the first frame after
  * Continue writes the restored state to the slot. When the restore
  * rejected a record (restoreNotices is set), the live session holds
  * defaults for it: the watermark then follows the live revision, so
  * the slot keeps the original record until the next real change or
  * onPause, as before D19. */
 public static int watermarkAfterRestore(int restoredWatermark,int liveRevision,boolean recordRejected) { return recordRejected?liveRevision:restoredWatermark; }
}
