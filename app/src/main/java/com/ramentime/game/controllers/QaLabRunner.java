package com.ramentime.game.controllers;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.Map;
/** Pure QA Lab run state + verdict derivation (validation system
 * P5). No Android APIs: probe-tested on a plain JVM. This class
 * owns the run lifecycle (one check at a time, explicit cancel,
 * a generation counter so a stale worker thread cannot overwrite
 * a newer panel state), the parsing of the native single-line
 * result strings, and the derivation of outcomes from parsed
 * results. It never touches the store, the UI, or JNI: the
 * Activity drives it. Verdict rules:
 *
 * <ul>
 * <li>Replay PASS requires both single runs to complete (parse
 * ok, seed verified, invariants held) with identical checkpoint
 * hashes. The golden comparison is EVIDENCE, never the verdict:
 * the golden hashes are same-toolchain (g++/MSVC) and the device
 * build is NDK clang, whose agreement is unmeasured.</li>
 * <li>Codec PASS requires the native ok flag: every record
 * round-tripped byte-identical, the whole-session hash matched,
 * and every corruption probe was rejected.</li>
 * <li>Render PASS requires a capture within the poll deadline,
 * a positive draw delta, a clear GL error flag, and the probe
 * scene reading back 0 after restoration.</li>
 * </ul>
 * A malformed native result is ERROR, never a silent pass; a
 * run that never completes is TIMEOUT (render poll) or ERROR,
 * decided by the caller, never by this class guessing. */
final class QaLabRunner {
 /** One derived verdict: the outcome, the full evidence detail
  * for the result record, and the one-line summary for the
  * panel. */
 static final class Verdict {
  final String outcome;
  final String detail;
  final String summary;
  Verdict(String outcome,String detail,String summary) { this.outcome=outcome; this.detail=detail; this.summary=summary; }
 }
 private String running;
 private boolean cancelRequested;
 private int generation;
 private final Map<String,String> lastOutcome=new HashMap<>();
 private final Map<String,String> lastSummary=new HashMap<>();
 /** Starts a run. Returns false (and changes nothing) when a run
  * is already in progress or the id is not a check. */
 synchronized boolean start(String checkId) {
  if(running!=null || !QaLabPolicy.isCheck(checkId)) return false;
  running=checkId; cancelRequested=false; generation++;
  return true;
 }
 /** Requests cancellation. Idempotent; the worker checks it
  * between phases and in the render poll loop. */
 synchronized void cancel() { cancelRequested=true; }
 synchronized boolean isRunning() { return running!=null; }
 synchronized boolean cancelRequested() { return cancelRequested; }
 synchronized String runningCheck() { return running; }
 synchronized int generation() { return generation; }
 /** Records the finished run's outcome + summary and clears the
  * running state. A finish for a check that is not running is a
  * no-op (a stale worker finishing after a newer run started). */
 synchronized void finish(String checkId,String outcome,String summary) {
  if(checkId==null || !checkId.equals(running)) return;
  lastOutcome.put(checkId,outcome); lastSummary.put(checkId,summary);
  running=null; cancelRequested=false;
 }
 synchronized String lastOutcome(String checkId) { return lastOutcome.get(checkId); }
 synchronized String lastSummary(String checkId) { return lastSummary.get(checkId); }
 /** Parses one native result line ("k=v;k=v;...") into an
  * insertion-ordered map. Parts without '=' are ignored; a null
  * or empty line parses to an empty map. Values never contain
  * ';' (the native side sanitizes them). */
 static Map<String,String> parseResultLine(String line) {
  Map<String,String> fields=new LinkedHashMap<>();
  if(line==null || line.isEmpty()) return fields;
  for(String part:line.split(";",-1)) {
   int eq=part.indexOf('=');
   if(eq>0) fields.put(part.substring(0,eq),part.substring(eq+1));
  }
  return fields;
 }
 private static String[] splitList(String value) {
  if(value==null || value.isEmpty()) return new String[0];
  return value.split(",",-1);
 }
 static Verdict replayVerdict(String run1,String run2) {
  Map<String,String> first=parseResultLine(run1);
  Map<String,String> second=parseResultLine(run2);
  if(!first.containsKey("ok") || !second.containsKey("ok"))
   return new Verdict(QaLabPolicy.ERROR,"runs unparseable","ERROR: native result unparseable");
  if(!"1".equals(first.get("ok")))
   return new Verdict(QaLabPolicy.FAIL,"run1 error: "+first.getOrDefault("error","?"),"FAIL: run 1 failed: "+first.getOrDefault("error","?"));
  if(!"1".equals(second.get("ok")))
   return new Verdict(QaLabPolicy.FAIL,"run2 error: "+second.getOrDefault("error","?"),"FAIL: run 2 failed: "+second.getOrDefault("error","?"));
  String[] hashes1=splitList(first.get("hashes"));
  String[] hashes2=splitList(second.get("hashes"));
  String[] golden=splitList(first.get("golden"));
  if(hashes1.length==0 || hashes1.length!=hashes2.length || hashes1.length!=golden.length)
   return new Verdict(QaLabPolicy.ERROR,"checkpoint counts disagree: run1="+hashes1.length+" run2="+hashes2.length+" golden="+golden.length,"ERROR: checkpoint counts disagree");
  int firstDivergent=-1;
  for(int i=0;i<hashes1.length;i++) if(!hashes1[i].equals(hashes2[i])) { firstDivergent=i; break; }
  int goldenMatches=0;
  for(int i=0;i<hashes1.length;i++) if(hashes1[i].equals(golden[i])) goldenMatches++;
  String detail="ticks="+first.getOrDefault("ticks","?")+";checkpoints="+hashes1.length+";hashes="+first.getOrDefault("hashes","")+";golden="+first.getOrDefault("golden","")+";golden_matches="+goldenMatches+";runs_agree="+(firstDivergent<0);
  if(firstDivergent>=0)
   return new Verdict(QaLabPolicy.FAIL,detail,"FAIL: runs diverged at checkpoint "+(firstDivergent+1));
  String summary="PASS: 2 runs agree ("+hashes1.length+" checkpoints, "+goldenMatches+"/"+hashes1.length+" golden match)";
  if(goldenMatches<hashes1.length) summary+="; golden comparison is cross-toolchain evidence only";
  return new Verdict(QaLabPolicy.PASS,detail,summary);
 }
 static Verdict codecVerdict(String line) {
  Map<String,String> fields=parseResultLine(line);
  if(!fields.containsKey("ok"))
   return new Verdict(QaLabPolicy.ERROR,"result unparseable","ERROR: native result unparseable");
  String detail="passed="+fields.getOrDefault("passed","?")+";failed="+fields.getOrDefault("failed","?")+";hash_match="+fields.getOrDefault("hash_match","?")+";error="+fields.getOrDefault("error","")+";detail="+fields.getOrDefault("detail","");
  if(!"1".equals(fields.get("ok")))
   return new Verdict(QaLabPolicy.FAIL,detail,"FAIL: passed="+fields.getOrDefault("passed","?")+" failed="+fields.getOrDefault("failed","?")+" hash_match="+fields.getOrDefault("hash_match","?"));
  return new Verdict(QaLabPolicy.PASS,detail,"PASS: "+fields.getOrDefault("passed","?")+" records round-tripped, hash match");
 }
 static Verdict renderVerdict(boolean captured,long drawsDelta,int glError,int sceneAfter) {
  String detail="captured="+captured+";draws="+drawsDelta+";gl_error="+glError+";scene="+sceneAfter;
  if(!captured)
   return new Verdict(QaLabPolicy.TIMEOUT,detail,"TIMEOUT: no frame captured in "+QaLabPolicy.RENDER_DEADLINE_MS+" ms");
  if(drawsDelta<=0)
   return new Verdict(QaLabPolicy.FAIL,detail,"FAIL: no draw submission in the probe frame");
  if(glError!=0)
   return new Verdict(QaLabPolicy.FAIL,detail,"FAIL: GL error "+glError+" in the probe frame");
  if(sceneAfter!=0)
   return new Verdict(QaLabPolicy.FAIL,detail,"FAIL: probe scene not restored ("+sceneAfter+")");
  return new Verdict(QaLabPolicy.PASS,detail,"PASS: 1 frame, "+drawsDelta+" draws, no GL error");
 }
}
