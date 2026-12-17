package com.ramentime.game.controllers;
/** PC checks for the autosave retry policy (save robustness depth 2,
 * 2026-12-09). Pins: no attempt when the revision is already saved,
 * an attempt when it moved, no retry inside the backoff window, a
 * retry once it elapses, and the capped doubling schedule. */
public final class AutosaveRetryChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Already saved: never due, whatever the clock says.
  check(!AutosaveRetryPolicy.due(7,7,100000L,0L),"saved revision is not due");
  check(!AutosaveRetryPolicy.due(0,0,0L,0L),"fresh session at revision 0 is not due");
  // Moved revision with no backoff pending: due immediately.
  check(AutosaveRetryPolicy.due(8,7,1000L,0L),"moved revision is due");
  check(AutosaveRetryPolicy.due(8,7,1000L,1000L),"due at the exact retry instant");
  // Inside the backoff window: not due, even though unsaved.
  check(!AutosaveRetryPolicy.due(8,7,2999L,3000L),"backoff window suppresses the retry");
  check(AutosaveRetryPolicy.due(8,7,3000L,3000L),"retry runs once the window elapses");
  // A further revision move during backoff still waits for the window:
  // one commit writes the whole campaign, so one retry covers both.
  check(!AutosaveRetryPolicy.due(9,7,2999L,3000L),"newer revision still waits out the backoff");
  // Schedule: 2s, 4s, 8s, 16s, then capped at 30s forever.
  check(AutosaveRetryPolicy.nextRetryAfterFailure(1000L,1)==3000L,"first failure retries in 2s");
  check(AutosaveRetryPolicy.nextRetryAfterFailure(1000L,2)==5000L,"second failure retries in 4s");
  check(AutosaveRetryPolicy.nextRetryAfterFailure(1000L,3)==9000L,"third failure retries in 8s");
  check(AutosaveRetryPolicy.nextRetryAfterFailure(1000L,4)==17000L,"fourth failure retries in 16s");
  check(AutosaveRetryPolicy.nextRetryAfterFailure(1000L,5)==31000L,"fifth failure hits the 30s cap");
  check(AutosaveRetryPolicy.nextRetryAfterFailure(1000L,50)==31000L,"cap holds for a long failure streak");
  check(AutosaveRetryPolicy.nextRetryAfterFailure(1000L,0)==3000L,"zero failures reads as the first");
  // Outcome classification (save depth pass 2): a refused mid-fight
  // save wrote nothing, so it neither advances the watermark nor
  // counts as a failure; the retry stays due immediately.
  check(AutosaveRetryPolicy.outcome(true,null)==AutosaveRetryPolicy.SAVED,"stored commit is saved");
  check(AutosaveRetryPolicy.outcome(false,null)==AutosaveRetryPolicy.FAILED,"failed commit is failed");
  check(AutosaveRetryPolicy.outcome(true,"Cannot save during a fight.")==AutosaveRetryPolicy.REFUSED,"refusal wins over the boolean");
  check(AutosaveRetryPolicy.advancesWatermark(AutosaveRetryPolicy.SAVED),"saved advances the watermark");
  check(!AutosaveRetryPolicy.advancesWatermark(AutosaveRetryPolicy.REFUSED),"refused never advances the watermark");
  check(!AutosaveRetryPolicy.advancesWatermark(AutosaveRetryPolicy.FAILED),"failed never advances the watermark");
  check(AutosaveRetryPolicy.countsAsFailure(AutosaveRetryPolicy.FAILED),"failed counts toward backoff");
  check(!AutosaveRetryPolicy.countsAsFailure(AutosaveRetryPolicy.REFUSED),"refused is not a failure");
  check(!AutosaveRetryPolicy.countsAsFailure(AutosaveRetryPolicy.SAVED),"saved is not a failure");
  check(AutosaveRetryPolicy.due(8,7,1000L,0L),"refused revision stays due for the post-fight retry");
  // D19: a clean Continue keeps the restored watermark, so the
  // placement bump makes the first frame save; a rejected record
  // follows the live revision, so defaults never overwrite the slot
  // before the next real change.
  check(AutosaveRetryPolicy.watermarkAfterRestore(4,5,false)==4,"clean Continue keeps the restored watermark");
  check(AutosaveRetryPolicy.due(5,AutosaveRetryPolicy.watermarkAfterRestore(4,5,false),0L,0L),"clean Continue saves on the first frame");
  check(AutosaveRetryPolicy.watermarkAfterRestore(4,5,true)==5,"rejected record follows the live revision");
  check(!AutosaveRetryPolicy.due(5,AutosaveRetryPolicy.watermarkAfterRestore(4,5,true),0L,0L),"rejected record: no first-frame save");
  check(AutosaveRetryPolicy.due(6,AutosaveRetryPolicy.watermarkAfterRestore(4,5,true),0L,0L),"rejected record: the next real change still saves");
  System.out.println("AutosaveRetryChecks: "+checks+" checks passed");
 }
}
