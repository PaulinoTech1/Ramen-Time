package com.ramentime.game.controllers;
import java.util.ArrayList;
import java.util.List;
/** Pure policy for Boss Suite best-times persistence (Batch S3, D-S2).
 * Best times persist in a NEW suite-only prefs file, never in a
 * campaign record and never through shouldPersist() (which is false
 * in suite mode by design). No new JNI carries the result: the
 * native results card ends with a machine-readable trailer (see
 * BossSuite::resultsText in gameplay/boss_suite.h), GameActivity
 * strips it before display, and this class parses it, keys it, and
 * builds the persisted best and delta lines that replace the
 * session-scoped native lines.
 *
 * Schema (file version 1, versioned per FILE, not per save format):
 * one best time per (row, tier): 20 rows (19 encounter rows plus
 * the S2 Opening row 14) times 3 tiers. A Maxed clear is not
 * comparable to a Fresh clear, so the tier is part of the key;
 * party size is NOT part of the persisted key (the session best
 * keeps it; the persisted best is the fastest clear on the row
 * and tier at any party size). Values are fight ticks, the
 * timer's native unit. Keys:
 *   best_&lt;row&gt;_&lt;tier&gt; : long ticks of the fastest victory, absent when none
 *   record_&lt;row&gt;_&lt;tier&gt; : "party:ticks" fingerprint of the run that
 *     set the best, so a recompute after rotation still reads
 *     "New best" for the record-setting run instead of "Tied"
 *   schema_version : int, always written with a record store
 * A first victory on a key stores it; a slower run or a tie never
 * overwrites; defeats never store. Corrupt input fails closed at
 * every entry point: a malformed trailer parses to null (nothing
 * persisted, trailer still stripped), a negative or unreadable
 * stored best reads as no best, and no method here throws on any
 * input. The campaign never reads this file: the only reader and
 * writer is GameActivity's suite results path.
 *
 * The native delta-line wordings stripped here are a contract with
 * BossSuite::resultsText; keep the four prefixes in
 * isNativeDeltaLine in sync with it. All time formatting reuses
 * FightHudPolicy.suiteTime; no new formatter exists.
 */
final class BossSuiteTimes {
 static final String PREFS_NAME="boss-suite-times";
 static final int SCHEMA_VERSION=1;
 static final String KEY_SCHEMA="schema_version";
 static final int ROW_COUNT=20;
 static final int TIER_COUNT=3;
 static final String TRAILER_PREFIX="suite-result ";
 static String bestKey(int row,int tier) { return "best_"+row+"_"+tier; }
 static String recordKey(int row,int tier) { return "record_"+row+"_"+tier; }
 static boolean validRow(int row) { return row>=0 && row<ROW_COUNT; }
 static boolean validTier(int tier) { return tier>=0 && tier<TIER_COUNT; }
 /** One parsed results trailer. The constructor assigns only;
  * validation lives in parseTrailer, the single entry point. */
 static final class Result {
  final int row;
  final int tier;
  final int party;
  final long ticks;
  final boolean victory;
  final int attempts;
  Result(int row,int tier,int party,long ticks,boolean victory,int attempts) {
   this.row=row; this.tier=tier; this.party=party; this.ticks=ticks; this.victory=victory; this.attempts=attempts;
  }
 }
 /** The record-run fingerprint stored beside a best time. */
 static String fingerprint(Result r) { return r.party+":"+r.ticks; }
 /** The per-result identity GameActivity latches on: the frame loop
  * re-polls the suite text every 10 frames, so the prefs read,
  * compute, and write run once per new result, not once per poll. */
 static String resultKey(Result r) {
  return r.row+"/"+r.tier+"/"+r.party+"/"+r.ticks+"/"+(r.victory?1:0)+"/"+r.attempts;
 }
 /** Parse the results trailer. Strict: every field present exactly
  * once, integer values, in-range values. Anything else returns
  * null and persists nothing. */
 static Result parseTrailer(String text) {
  if(text==null || text.indexOf(TRAILER_PREFIX)<0) return null;
  for(String line:text.split("\n",-1)) {
   if(!line.startsWith(TRAILER_PREFIX)) continue;
   String body=line.substring(TRAILER_PREFIX.length()).trim();
   if(body.isEmpty()) return null;
   String[] parts=body.split(" ");
   Long row=null,tier=null,party=null,ticks=null,victory=null,attempts=null;
   for(String part:parts) {
    int eq=part.indexOf('=');
    if(eq<=0 || eq==part.length()-1) return null;
    String key=part.substring(0,eq);
    long value;
    try { value=Long.parseLong(part.substring(eq+1)); } catch(NumberFormatException bad) { return null; }
    if(key.equals("row")) { if(row!=null) return null; row=value; }
    else if(key.equals("tier")) { if(tier!=null) return null; tier=value; }
    else if(key.equals("party")) { if(party!=null) return null; party=value; }
    else if(key.equals("ticks")) { if(ticks!=null) return null; ticks=value; }
    else if(key.equals("victory")) { if(victory!=null) return null; victory=value; }
    else if(key.equals("attempts")) { if(attempts!=null) return null; attempts=value; }
    else return null;
   }
   if(row==null || tier==null || party==null || ticks==null || victory==null || attempts==null) return null;
   if(!validRow(row.intValue()) || !validTier(tier.intValue())) return null;
   if(party<1 || party>12 || ticks<0 || (victory!=0 && victory!=1) || attempts<0) return null;
   return new Result(row.intValue(),tier.intValue(),party.intValue(),ticks, victory==1,attempts.intValue());
  }
  return null;
 }
 /** Remove every trailer line. Text without a trailer returns
  * unchanged (same object); a malformed trailer line is still
  * stripped, so machine text never renders. */
 static String stripTrailer(String text) {
  if(text==null) return "";
  if(text.indexOf(TRAILER_PREFIX)<0) return text;
  List<String> kept=new ArrayList<>();
  for(String line:text.split("\n",-1)) if(!line.startsWith(TRAILER_PREFIX)) kept.add(line);
  return String.join("\n",kept);
 }
 private static Long saneBest(Long best) { return best!=null && best>=0?best:null; }
 /** True when this result must overwrite the stored best: a
  * victory that beats the stored best, or the first victory on a
  * key with no stored best. Defeats, slower runs, and ties never
  * store. */
 static boolean shouldStore(Result r,Long priorBest) {
  if(r==null || !r.victory) return false;
  Long sane=saneBest(priorBest);
  return sane==null || r.ticks<sane;
 }
 /** Format ticks through the shared suite formatter, clamped to
  * the int range it takes. No new formatter. */
 static String formatTicks(long ticks) {
  if(ticks<0) ticks=0;
  if(ticks>Integer.MAX_VALUE) ticks=Integer.MAX_VALUE;
  return FightHudPolicy.suiteTime((int)ticks);
 }
 /** The persisted best line. Null (or corrupt) means no victory
  * has ever been stored on the key. */
 static String bestLine(Long effectiveBest) {
  Long sane=saneBest(effectiveBest);
  if(sane==null) return "No victory yet";
  return "Best: "+formatTicks(sane);
 }
 /** The persisted delta line for a victory, or null (defeats carry
  * no delta: survival time is not comparable to a victory time).
  * The record fingerprint distinguishes the run that set the best
  * (rotation recompute: still "New best") from a later tie. */
 static String deltaLine(Result r,Long priorBest,String recordFingerprint) {
  if(r==null || !r.victory) return null;
  Long sane=saneBest(priorBest);
  if(sane==null) return "First victory";
  if(r.ticks<sane) return "New best, ahead by "+formatTicks(sane-r.ticks);
  if(r.ticks==sane) return fingerprint(r).equals(recordFingerprint)?"New best":"Tied with best";
  return "Behind best by "+formatTicks(r.ticks-sane);
 }
 /** True when the line is one of the four native session delta
  * wordings. Contract with BossSuite::resultsText: keep the four
  * prefixes in sync with it. */
 static boolean isNativeDeltaLine(String line) {
  if(line==null) return false;
  return line.equals("First victory this session") || line.startsWith("New best this session, ahead by ") || line.equals("Tied with the session best") || line.startsWith("Behind the session best by ");
 }
 /** Build the displayed results card: strip the trailer, replace
  * the native session best line (plus the native session delta
  * line when present) with the persisted best and delta lines, so
  * the displayed card never mixes session and persisted numbers.
  * Text without a parseable trailer passes through with only the
  * trailer stripped; text without the native best line gains the
  * persisted lines before the hints line, or appended at the end.
  * Never throws; null input yields the empty string. */
 static String augment(String text,Long priorBest,String recordFingerprint) {
  if(text==null) return "";
  Result parsed=parseTrailer(text);
  if(parsed==null) return stripTrailer(text);
  Long sane=saneBest(priorBest);
  Long effective=sane;
  if(parsed.victory && (effective==null || parsed.ticks<effective)) effective=parsed.ticks;
  String best=bestLine(effective);
  String delta=deltaLine(parsed,sane,recordFingerprint);
  String[] lines=stripTrailer(text).split("\n",-1);
  int bestAt=-1;
  for(int i=0;i<lines.length;i++) {
   if(lines[i].startsWith("Best this session: ") || lines[i].equals("No victory yet this session")) { bestAt=i; break; }
  }
  List<String> kept=new ArrayList<>();
  if(bestAt>=0) {
   for(int i=0;i<lines.length;i++) {
    if(i==bestAt) {
     kept.add(best);
     if(delta!=null) kept.add(delta);
    } else if(i==bestAt+1 && isNativeDeltaLine(lines[i])) {
     // Dropped: replaced by the persisted delta line above.
    } else kept.add(lines[i]);
   }
  } else {
   int hintsAt=-1;
   for(int i=0;i<lines.length;i++) if(lines[i].startsWith("Press {Confirm}: retry")) { hintsAt=i; break; }
   for(int i=0;i<lines.length;i++) {
    if(i==hintsAt) { kept.add(best); if(delta!=null) kept.add(delta); }
    kept.add(lines[i]);
   }
   if(hintsAt<0) { kept.add(best); if(delta!=null) kept.add(delta); }
  }
  return String.join("\n",kept);
 }
}
