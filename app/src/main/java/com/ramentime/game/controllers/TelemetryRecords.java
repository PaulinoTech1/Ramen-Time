package com.ramentime.game.controllers;
import java.util.Locale;
/** Pure JSON builders for the Java-owned telemetry record kinds
 * (validation system P4): session headers, FrameTiming windows, and
 * thermal samples. The native frame-window kind is built by
 * gameplay/telemetry.h; both sides emit schema v1 with the same
 * field order conventions, and tools/telemetry-summary.py parses
 * both. No Android APIs: probe-tested on a plain JVM.
 *
 * Labels carried by the session header identify the BUILD and the
 * DEVICE MODEL only (package, version, model, SDK, ABI). No serial,
 * no ANDROID_ID, no account, no input content, no personal data of
 * any kind. The commit field is always null: the build does not
 * embed its commit, and the design doc states the provenance
 * procedure instead of inventing a value. */
final class TelemetryRecords {
 private TelemetryRecords() {}
 /** Minimal JSON string escaping: quote, backslash, and control
  * characters. Model names and version strings are the only
  * free-form inputs; everything else is numeric or a fixed token. */
 static String escape(String value) {
  if(value==null) return "";
  StringBuilder out=new StringBuilder(value.length()+2);
  for(int i=0;i<value.length();i++) {
   char c=value.charAt(i);
   if(c=='"') out.append("\\\"");
   else if(c=='\\') out.append("\\\\");
   else if(c<0x20) out.append(String.format(Locale.ROOT,"\\u%04x",(int)c));
   else out.append(c);
  }
  return out.toString();
 }
 private static String number(double value) {
  if(!Double.isFinite(value)) return "null";
  return String.format(Locale.ROOT,"%.6f",value);
 }
 /** Session header: one line, written when recording starts (toggle
  * ON, or launch with a persisted opt-in). unixMs is wall time at
  * session start; window records carry no wall clock of their own
  * and are ordered by append order + per-kind sequence. */
 static String sessionHeader(String packageName,String versionName,int versionCode,String model,int sdkInt,String abi,long unixMs) {
  return "{\"v\":"+TelemetryPolicy.SCHEMA_VERSION+",\"kind\":\"session\",\"seq\":0"
   +",\"package\":\""+escape(packageName)+"\",\"version_name\":\""+escape(versionName)+"\",\"version_code\":"+versionCode
   +",\"model\":\""+escape(model)+"\",\"sdk\":"+sdkInt+",\"abi\":\""+escape(abi)+"\",\"commit\":null,\"unix_ms\":"+unixMs+"}";
 }
 /** One FrameTiming 600-callback window. Percentiles are callback
  * intervals and JNI submission durations in milliseconds: CPU wall
  * time, NOT presented frame time and NOT GPU time. bossState and
  * players are the snapshot context at window completion, the same
  * values the RamenPerf log line carries. */
 static String timingWindow(long seq,int samples,double callbackP50,double callbackP95,double callbackP99,double callbackMax,double submissionP50,double submissionP95,double submissionP99,int bossState,int players,long unixMs) {
  return "{\"v\":"+TelemetryPolicy.SCHEMA_VERSION+",\"kind\":\"timing_window\",\"seq\":"+seq+",\"samples\":"+samples
   +",\"callback_p50_ms\":"+number(callbackP50)+",\"callback_p95_ms\":"+number(callbackP95)+",\"callback_p99_ms\":"+number(callbackP99)+",\"callback_max_ms\":"+number(callbackMax)
   +",\"submission_p50_ms\":"+number(submissionP50)+",\"submission_p95_ms\":"+number(submissionP95)+",\"submission_p99_ms\":"+number(submissionP99)
   +",\"boss_state\":"+bossState+",\"players\":"+players+",\"unix_ms\":"+unixMs+"}";
 }
 /** One thermal sample: the existing 10-second sampler tick or a
  * thermal-status change. headroom is Float.NaN below SDK 30 and
  * serializes as JSON null, never NaN (which is not valid JSON).
  * fpsCap/heightCap are the RenderBudget levels in effect, so a
  * record shows what the renderer was allowed, not just the heat. */
 static String thermal(long seq,int status,float headroom,int fpsCap,int heightCap,long unixMs) {
  return "{\"v\":"+TelemetryPolicy.SCHEMA_VERSION+",\"kind\":\"thermal\",\"seq\":"+seq+",\"status\":"+status
   +",\"headroom\":"+number(headroom)+",\"fps_cap\":"+fpsCap+",\"height_cap\":"+heightCap+",\"unix_ms\":"+unixMs+"}";
 }
}
