package com.ramentime.game.controllers;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;
/** Run directly on the host; verifies the RAMEN QA LAB policy,
 * record JSON, run state machine, verdict derivation, and the
 * prefixed file store without Android mocks. Pins: the check
 * roster and bounds, exact record strings (commit always null),
 * one-run-at-a-time + cancel + generation discipline, replay
 * determinism verdicts (run-vs-run agreement decides; the golden
 * comparison is evidence only, never the verdict), codec and
 * render verdicts, prefix-isolated rotation (a qa store never
 * touches telemetry files), and the fail-closed store contract.
 * The native checks, the GameActivity wiring, and on-device
 * behavior are verified by the host suite, the Gradle build, and
 * device runs. */
public final class QaLabChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static String read(File file) throws Exception { return new String(Files.readAllBytes(file.toPath()),StandardCharsets.UTF_8); }
 public static void main(String[] args) throws Exception {
  // Policy: schema, storage, roster, bounds, the one safe scene.
  check(QaLabPolicy.SCHEMA_VERSION==1,"record schema version is 1");
  check(QaLabPolicy.DIR_NAME.equals("qa"),"store directory is qa, separate from telemetry");
  check(QaLabPolicy.FILE_PREFIX.equals("qa"),"store filename prefix is qa");
  check(QaLabPolicy.MAX_FILES==8,"retention keeps at most 8 files");
  check(QaLabPolicy.MAX_BYTES_PER_FILE==65536L,"retention caps files at 64 KiB");
  check(QaLabPolicy.CHECKS.length==3,"exactly three checks ship");
  check(QaLabPolicy.CHECK_REPLAY.equals("replay") && QaLabPolicy.CHECK_CODEC.equals("codec") && QaLabPolicy.CHECK_RENDER.equals("render"),"check ids are replay, codec, render");
  check(QaLabPolicy.NAMES.length==3 && QaLabPolicy.NOTES.length==3,"names and notes cover every check");
  for(String note:QaLabPolicy.NOTES) check(note!=null && !note.isEmpty(),"every check has a spoken footnote");
  check(QaLabPolicy.isCheck("replay") && QaLabPolicy.isCheck("codec") && QaLabPolicy.isCheck("render"),"isCheck accepts the roster");
  check(!QaLabPolicy.isCheck("lifecycle") && !QaLabPolicy.isCheck("") && !QaLabPolicy.isCheck(null),"isCheck rejects anything else");
  check(QaLabPolicy.isOutcome("PASS") && QaLabPolicy.isOutcome("FAIL") && QaLabPolicy.isOutcome("CANCELLED") && QaLabPolicy.isOutcome("TIMEOUT") && QaLabPolicy.isOutcome("ERROR"),"all five outcomes are recognized");
  check(!QaLabPolicy.isOutcome("VALIDATED") && !QaLabPolicy.isOutcome("EXERCISED"),"manifest statuses are not Lab outcomes");
  check(QaLabPolicy.REPLAY_ASSET_PATH.equals("replays/opening_fight_600.replay"),"replay asset path is pinned");
  check(QaLabPolicy.RENDER_DEADLINE_MS==2000L && QaLabPolicy.RENDER_POLL_MS==50L,"render poll bound is 2000 ms at 50 ms intervals");
  check(QaLabPolicy.RENDER_PROBE_SCENE==1,"the Lab may select probe scene 1 only");
  // Records: exact schema strings, commit always null.
  String run=QaLabRecords.qaRun("com.ramentime.game","0.1.21",21,"Pixel 10 Pro XL",37,"arm64-v8a","replay",1792400000000L);
  check(run.equals("{\"v\":1,\"kind\":\"qa_run\",\"seq\":0,\"package\":\"com.ramentime.game\",\"version_name\":\"0.1.21\",\"version_code\":21,\"model\":\"Pixel 10 Pro XL\",\"sdk\":37,\"abi\":\"arm64-v8a\",\"commit\":null,\"check\":\"replay\",\"unix_ms\":1792400000000}"),"qa_run is exactly the pinned schema string");
  String result=QaLabRecords.qaResult(4,"codec","PASS",1000,1250,250,"passed=86;failed=0");
  check(result.equals("{\"v\":1,\"kind\":\"qa_result\",\"seq\":4,\"check\":\"codec\",\"outcome\":\"PASS\",\"started_ms\":1000,\"finished_ms\":1250,\"duration_ms\":250,\"detail\":\"passed=86;failed=0\"}"),"qa_result is exactly the pinned schema string");
  String escaped=QaLabRecords.qaResult(1,"replay","ERROR",0,1,1,"a\"b\\c");
  check(escaped.contains("\"detail\":\"a\\\"b\\\\c\""),"detail quotes and backslashes are escaped");
  check(!escaped.contains("1792400000000"),"no stray fields appear in the result record");
  // Runner lifecycle: one run at a time, cancel, generation, stale finish.
  QaLabRunner runner=new QaLabRunner();
  check(!runner.isRunning(),"runner starts idle");
  check(runner.start("replay"),"starting a check succeeds");
  check(runner.isRunning() && "replay".equals(runner.runningCheck()),"the running check is recorded");
  check(!runner.start("codec"),"a second run cannot start while one is running");
  check(!runner.cancelRequested(),"cancel is not requested yet");
  runner.cancel();
  check(runner.cancelRequested(),"cancel is sticky");
  runner.cancel();
  check(runner.cancelRequested(),"cancel is idempotent");
  int generation=runner.generation();
  runner.finish("codec","PASS","wrong check");
  check(runner.isRunning(),"finishing a check that is not running is a no-op");
  runner.finish("replay","CANCELLED","CANCELLED");
  check(!runner.isRunning() && !runner.cancelRequested(),"finish clears the running state and the cancel flag");
  check("CANCELLED".equals(runner.lastOutcome("replay")),"last outcome is recorded");
  check("CANCELLED".equals(runner.lastSummary("replay")),"last summary is recorded");
  check(runner.lastOutcome("codec")==null,"other checks keep no outcome");
  check(runner.start("codec"),"a new run starts after finish");
  check(runner.generation()==generation+1,"generation increments per start");
  runner.finish("codec","PASS","PASS: ok");
  check(!runner.start("bogus"),"starting an unknown check id fails");
  check(!runner.isRunning(),"a rejected start leaves the runner idle");
  // Result-line parsing.
  Map<String,String> fields=QaLabRunner.parseResultLine("ok=1;ticks=600;hashes=1,2,3;error=");
  check(fields.size()==4 && "1".equals(fields.get("ok")) && "600".equals(fields.get("ticks")) && "1,2,3".equals(fields.get("hashes")) && "".equals(fields.get("error")),"all fields parse, including an empty value");
  check(QaLabRunner.parseResultLine(null).isEmpty() && QaLabRunner.parseResultLine("").isEmpty(),"null and empty lines parse to empty maps");
  check(QaLabRunner.parseResultLine("ok=1;garbage;detail=a=b").get("detail").equals("a=b"),"parts without '=' are ignored and values split on the first '=' only");
  // Replay verdicts: agreement decides; the golden comparison is evidence.
  String golden="ok=1;error=;ticks=600;checkpoints=2;hashes=111,222;golden=111,222";
  QaLabRunner.Verdict agree=QaLabRunner.replayVerdict(golden,golden);
  check(QaLabPolicy.PASS.equals(agree.outcome),"identical runs pass");
  check(agree.summary.contains("2/2 golden match") && !agree.summary.contains("cross-toolchain"),"a full golden match needs no caveat");
  check(agree.detail.contains("golden_matches=2") && agree.detail.contains("runs_agree=true"),"the detail records the golden comparison");
  String divergentGolden="ok=1;error=;ticks=600;checkpoints=2;hashes=111,999;golden=111,222";
  QaLabRunner.Verdict crossToolchain=QaLabRunner.replayVerdict(divergentGolden,divergentGolden);
  check(QaLabPolicy.PASS.equals(crossToolchain.outcome),"runs that agree with each other pass even when the golden diverges (cross-toolchain evidence only)");
  check(crossToolchain.summary.contains("1/2 golden match") && crossToolchain.summary.contains("cross-toolchain evidence only"),"a golden divergence is caveated in the summary");
  QaLabRunner.Verdict diverged=QaLabRunner.replayVerdict(golden,"ok=1;error=;ticks=600;checkpoints=2;hashes=111,333;golden=111,222");
  check(QaLabPolicy.FAIL.equals(diverged.outcome),"runs that disagree with each other fail");
  check(diverged.summary.contains("checkpoint 2"),"the divergence names the first differing checkpoint");
  QaLabRunner.Verdict runError=QaLabRunner.replayVerdict("ok=0;error=seed mismatch;ticks=600;checkpoints=0;hashes=;golden=111,222",golden);
  check(QaLabPolicy.FAIL.equals(runError.outcome) && runError.summary.contains("seed mismatch"),"a failed single run fails with its error");
  check(QaLabPolicy.ERROR.equals(QaLabRunner.replayVerdict("garbage",golden).outcome),"an unparseable run is ERROR, never a silent pass");
  check(QaLabPolicy.ERROR.equals(QaLabRunner.replayVerdict(golden,"ok=1;error=;ticks=600;checkpoints=1;hashes=111;golden=111,222").outcome),"a checkpoint-count disagreement is ERROR");
  // Codec verdicts.
  QaLabRunner.Verdict codecPass=QaLabRunner.codecVerdict("ok=1;passed=86;failed=0;hash_match=1;error=;detail=arena:ok;");
  check(QaLabPolicy.PASS.equals(codecPass.outcome) && codecPass.summary.contains("86"),"a clean codec run passes with its record count");
  QaLabRunner.Verdict codecFail=QaLabRunner.codecVerdict("ok=0;passed=83;failed=3;hash_match=0;error=;detail=campaign:load-fail;");
  check(QaLabPolicy.FAIL.equals(codecFail.outcome) && codecFail.detail.contains("campaign:load-fail"),"a failing codec run fails with the per-record detail");
  check(QaLabPolicy.ERROR.equals(QaLabRunner.codecVerdict("").outcome),"an empty codec result is ERROR");
  // Render verdicts.
  check(QaLabPolicy.PASS.equals(QaLabRunner.renderVerdict(true,42,0,0).outcome),"a captured frame with draws, no GL error, and a restored scene passes");
  check(QaLabPolicy.TIMEOUT.equals(QaLabRunner.renderVerdict(false,0,0,1).outcome),"no capture is TIMEOUT even when the scene is unrestored");
  check(QaLabPolicy.FAIL.equals(QaLabRunner.renderVerdict(true,0,0,0).outcome),"a captured frame with no draws fails");
  check(QaLabPolicy.FAIL.equals(QaLabRunner.renderVerdict(true,42,1280,0).outcome),"a GL error fails");
  check(QaLabPolicy.FAIL.equals(QaLabRunner.renderVerdict(true,42,0,1).outcome),"an unrestored scene fails");
  // Store constructor validation for the prefix overload.
  boolean threw=false;
  try { new TelemetryStore(new File("x"),8,65536L,null); } catch(IllegalArgumentException expected) { threw=true; }
  check(threw,"null prefix throws");
  threw=false;
  try { new TelemetryStore(new File("x"),8,65536L,""); } catch(IllegalArgumentException expected) { threw=true; }
  check(threw,"empty prefix throws");
  // Store with the qa prefix: rotation is prefix-isolated.
  Path temp=Files.createTempDirectory("qalab-checks");
  File dir=temp.toFile();
  Files.write(new File(dir,"telemetry-000001.jsonl").toPath(),"planted telemetry\n".getBytes(StandardCharsets.UTF_8));
  Files.write(new File(dir,"unrelated.txt").toPath(),"leave me alone\n".getBytes(StandardCharsets.UTF_8));
  TelemetryStore store=new TelemetryStore(dir,2,1024L,QaLabPolicy.FILE_PREFIX);
  check(store.fileCount()==0,"a qa store counts no files before its first append, ignoring planted files");
  StringBuilder bigBuilder=new StringBuilder();
  for(int i=0;i<600;i++) bigBuilder.append('x');
  bigBuilder.append('\n');
  String big=bigBuilder.toString();
  check(store.append(big),"first append succeeds");
  check(new File(dir,"qa-000001.jsonl").exists(),"the first file uses the qa prefix");
  check(store.append(big),"second append rolls");
  check(new File(dir,"qa-000002.jsonl").exists(),"the second file rolls on the byte cap");
  check(store.append(big),"third append rolls and deletes the oldest qa file");
  check(store.fileCount()==2,"retention keeps at most 2 qa files");
  check(!new File(dir,"qa-000001.jsonl").exists() && new File(dir,"qa-000003.jsonl").exists(),"the oldest qa file is deleted, never the newest");
  check(new File(dir,"telemetry-000001.jsonl").exists(),"a qa store never deletes telemetry files");
  check(read(new File(dir,"telemetry-000001.jsonl")).equals("planted telemetry\n"),"the planted telemetry file is untouched");
  check(new File(dir,"unrelated.txt").exists(),"unrelated files are untouched");
  check(!store.failed(),"no failure flag after clean rotation");
  // The old constructor still writes telemetry-prefixed files.
  Path temp2=Files.createTempDirectory("telemetry-prefix-checks");
  TelemetryStore legacy=new TelemetryStore(temp2.toFile(),8,65536L);
  check(legacy.append("line\n"),"legacy append succeeds");
  check(new File(temp2.toFile(),"telemetry-000001.jsonl").exists(),"the old constructor keeps the telemetry prefix");
  // Voice: panel 5 speaks the selected row plus its footnotes.
  String menu="RAMEN QA LAB (D-pad: move | Press X: run | Circle: back)\n"
   +">> Replay determinism: PASS\n"
   +"   Save-codec round-trip: Not run yet\n"
   +"   Render probe (scene 1): Not run yet\n"
   +"   Back: return to Settings\n"
   +"   Runs the golden replay twice on scratch state. Pass\n"
   +"   means the two runs agree.\n";
  String spoken=VoicePolicy.pauseSpeakable(menu,5);
  check(spoken.equals("Replay determinism: PASS\nRuns the golden replay twice on scratch state. Pass\nmeans the two runs agree."),"panel 5 speaks the selected row plus its footnote lines, skipping the other rows");
  String withSummary="RAMEN QA LAB (D-pad: move | Press X: run | Circle: back)\n"
   +">> Replay determinism: PASS\n"
   +"   Save-codec round-trip: Not run yet\n"
   +"   Render probe (scene 1): Not run yet\n"
   +"   Back: return to Settings\n"
   +"   PASS: 2 runs agree (10 checkpoints, 10/10 golden match)\n";
  check(VoicePolicy.pauseSpeakable(withSummary,5).equals("Replay determinism: PASS\nPASS: 2 runs agree (10 checkpoints, 10/10 golden match)"),"a summary line containing ': ' still speaks on panel 5");
  String stopRow="RAMEN QA LAB (D-pad: move | Press X: run | Circle: back)\n"
   +"   Replay determinism: RUNNING...\n"
   +"   Save-codec round-trip: Not run yet\n"
   +"   Render probe (scene 1): Not run yet\n"
   +">> STOP: cancel the running check\n";
  check(VoicePolicy.pauseSpeakable(stopRow,5).equals("STOP: cancel the running check"),"the STOP row speaks alone");
  String noSelection="RAMEN QA LAB (D-pad: move | Press X: run | Circle: back)\n"
   +"   Replay determinism: Not run yet\n";
  check(VoicePolicy.pauseSpeakable(noSelection,5).equals(""),"panel 5 with no selected row speaks nothing");
  System.out.println("QaLabChecks: "+checks+" checks passed");
 }
}
