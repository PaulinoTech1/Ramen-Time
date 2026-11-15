package com.ramentime.game.controllers;
/** Pure JSON builders for the QA Lab result records (validation
 * system P5): one qa_run header plus one qa_result per check run.
 * Schema v1, one JSON object per line, written to the qa/
 * directory via the P4 store mechanism. No Android APIs:
 * probe-tested on a plain JVM. String escaping reuses
 * TelemetryRecords.escape (the same minimal escaper); labels
 * identify the BUILD and the DEVICE MODEL only. No serial, no
 * ANDROID_ID, no account, no input content, no save content, no
 * personal data of any kind. The commit field is always null:
 * the build does not embed its commit (the P4 provenance rule);
 * the operator supplies it when reading the records. */
final class QaLabRecords {
 private QaLabRecords() {}
 /** Run header: one line per check run, written with its result
  * in a single append, so every result is attributable even if
  * files rotate. unixMs is wall time at run start. */
 static String qaRun(String packageName,String versionName,int versionCode,String model,int sdkInt,String abi,String checkId,long unixMs) {
  return "{\"v\":"+QaLabPolicy.SCHEMA_VERSION+",\"kind\":\"qa_run\",\"seq\":0"
   +",\"package\":\""+TelemetryRecords.escape(packageName)+"\",\"version_name\":\""+TelemetryRecords.escape(versionName)+"\",\"version_code\":"+versionCode
   +",\"model\":\""+TelemetryRecords.escape(model)+"\",\"sdk\":"+sdkInt+",\"abi\":\""+TelemetryRecords.escape(abi)+"\",\"commit\":null"
   +",\"check\":\""+TelemetryRecords.escape(checkId)+"\",\"unix_ms\":"+unixMs+"}";
 }
 /** One check result. seq counts results from activity creation
  * (per-launch, not global: files rotate and launches restart
  * the count; append order + the qa_run header identify a run).
  * detail is the evidence string (checkpoint hashes, the
  * per-record table, or draws/error/scene); it is escaped, never
  * truncated: the store's byte cap bounds the file, not the
  * record. */
 static String qaResult(long seq,String checkId,String outcome,long startedMs,long finishedMs,long durationMs,String detail) {
  return "{\"v\":"+QaLabPolicy.SCHEMA_VERSION+",\"kind\":\"qa_result\",\"seq\":"+seq
   +",\"check\":\""+TelemetryRecords.escape(checkId)+"\",\"outcome\":\""+TelemetryRecords.escape(outcome)+"\""
   +",\"started_ms\":"+startedMs+",\"finished_ms\":"+finishedMs+",\"duration_ms\":"+durationMs
   +",\"detail\":\""+TelemetryRecords.escape(detail)+"\"}";
 }
}
