package com.ramentime.game.controllers;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
/** Run directly on the host; verifies the passive-telemetry policy,
 * record JSON, and bounded file store without Android mocks. Pins:
 * the opt-in default (OFF), the schema version shared with native
 * code, exact record strings, JSON escaping, NaN-to-null headroom,
 * rotation + retention + oldest-first deletion, sequence continuity
 * across store instances, and the fail-closed append contract. The
 * native drain, the GameActivity wiring, and on-device behavior are
 * verified by the host suite, the Gradle build, and device runs. */
public final class TelemetryChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static String read(File file) throws Exception { return new String(Files.readAllBytes(file.toPath()),StandardCharsets.UTF_8); }
 public static void main(String[] args) throws Exception {
  // Policy: opt-in, off by default, own prefs file, bounded retention.
  check(TelemetryPolicy.SCHEMA_VERSION==1,"schema version is 1 (shared with native + summary script)");
  check(!TelemetryPolicy.DEFAULT_ENABLED,"telemetry defaults OFF");
  check(TelemetryPolicy.PREFS.equals("telemetry"),"opt-in lives in its own telemetry prefs file");
  check(TelemetryPolicy.KEY_ENABLED.equals("enabled"),"opt-in key is enabled");
  check(TelemetryPolicy.DIR_NAME.equals("telemetry"),"store directory is telemetry");
  check(TelemetryPolicy.MAX_FILES==8,"retention keeps at most 8 files");
  check(TelemetryPolicy.MAX_BYTES_PER_FILE==65536L,"retention caps files at 64 KiB");
  check(!TelemetryPolicy.shouldRecord(false),"shouldRecord is false when disabled");
  check(TelemetryPolicy.shouldRecord(true),"shouldRecord is true when enabled");
  // Session header: exact schema string, commit always null.
  String header=TelemetryRecords.sessionHeader("com.ramentime.controllers","0.1.20",20,"Pixel 10 Pro XL",37,"arm64-v8a",1792400000000L);
  check(header.equals("{\"v\":1,\"kind\":\"session\",\"seq\":0,\"package\":\"com.ramentime.controllers\",\"version_name\":\"0.1.20\",\"version_code\":20,\"model\":\"Pixel 10 Pro XL\",\"sdk\":37,\"abi\":\"arm64-v8a\",\"commit\":null,\"unix_ms\":1792400000000}"),"session header is exactly the pinned schema string");
  // Escaping: quotes, backslashes, and control characters.
  check(TelemetryRecords.escape("a\"b\\c\nd").equals("a\\\"b\\\\c\\u000ad"),"escape handles quote, backslash, newline");
  check(TelemetryRecords.escape(null).equals(""),"escape of null is empty");
  check(TelemetryRecords.escape("plain").equals("plain"),"escape leaves plain text alone");
  String escaped=TelemetryRecords.sessionHeader("p","v\"1",1,"M\"odel\\X",37,"arm64-v8a",0L);
  check(escaped.contains("\"version_name\":\"v\\\"1\""),"version quote is escaped in the header");
  check(escaped.contains("\"model\":\"M\\\"odel\\\\X\""),"model quote and backslash are escaped in the header");
  // Timing window: exact schema string, %.6f doubles.
  String timing=TelemetryRecords.timingWindow(3,600,16.667,17.5,18.25,33.0,0.5,0.75,1.0,2,4,1792400001000L);
  check(timing.equals("{\"v\":1,\"kind\":\"timing_window\",\"seq\":3,\"samples\":600,\"callback_p50_ms\":16.667000,\"callback_p95_ms\":17.500000,\"callback_p99_ms\":18.250000,\"callback_max_ms\":33.000000,\"submission_p50_ms\":0.500000,\"submission_p95_ms\":0.750000,\"submission_p99_ms\":1.000000,\"boss_state\":2,\"players\":4,\"unix_ms\":1792400001000}"),"timing window is exactly the pinned schema string");
  // Thermal: normal values, and NaN headroom serializes as null.
  String thermal=TelemetryRecords.thermal(7,2,0.5f,60,900,1792400002000L);
  check(thermal.equals("{\"v\":1,\"kind\":\"thermal\",\"seq\":7,\"status\":2,\"headroom\":0.500000,\"fps_cap\":60,\"height_cap\":900,\"unix_ms\":1792400002000}"),"thermal record is exactly the pinned schema string");
  String thermalNaN=TelemetryRecords.thermal(8,0,Float.NaN,60,900,0L);
  check(thermalNaN.contains("\"headroom\":null"),"NaN headroom serializes as JSON null, never NaN");
  check(!thermalNaN.contains("NaN"),"no NaN token appears anywhere in the thermal record");
  // Store constructor validation (fail fast on programmer error).
  boolean threw=false;
  try { new TelemetryStore(null,8,65536L); } catch(IllegalArgumentException expected) { threw=true; }
  check(threw,"null directory throws");
  threw=false;
  try { new TelemetryStore(new File("x"),0,65536L); } catch(IllegalArgumentException expected) { threw=true; }
  check(threw,"maxFiles 0 throws");
  threw=false;
  try { new TelemetryStore(new File("x"),8,512L); } catch(IllegalArgumentException expected) { threw=true; }
  check(threw,"tiny byte cap throws");
  // Store: append writes, null/empty are no-op success, no failure flag.
  Path temp=Files.createTempDirectory("telemetry-checks");
  File dir=temp.toFile();
  TelemetryStore store=new TelemetryStore(dir,8,65536L);
  check(store.append(null),"append null is a no-op success");
  check(store.append(""),"append empty is a no-op success");
  check(store.fileCount()==0,"no-op appends create no files");
  check(store.append("{\"v\":1}\n"),"append succeeds");
  check(!store.failed(),"no failure flag after a good append");
  check(store.fileCount()==1,"one file after the first append");
  File first=new File(dir,"telemetry-000001.jsonl");
  check(first.isFile(),"first file is telemetry-000001.jsonl");
  check(read(first).equals("{\"v\":1}\n"),"first file holds the appended line");
  check(store.append("{\"v\":1,\"kind\":\"thermal\"}\n"),"second append succeeds");
  check(read(first).equals("{\"v\":1}\n{\"v\":1,\"kind\":\"thermal\"}\n"),"second line appends to the same file");
  // Store: rotation at the byte cap, oldest-first retention, sequence continuity.
  Path temp2=Files.createTempDirectory("telemetry-checks2");
  File dir2=temp2.toFile();
  TelemetryStore small=new TelemetryStore(dir2,2,1024L);
  String line="{\"v\":1,\"pad\":\""+("x".repeat(200))+"\"}\n"; // ~215 bytes
  for(int i=0;i<5;i++) check(small.append(line),"rotation append "+i+" succeeds");
  check(small.fileCount()==2,"rotation keeps at most maxFiles files");
  check(new File(dir2,"telemetry-000001.jsonl").isFile(),"first rotation file exists");
  check(new File(dir2,"telemetry-000002.jsonl").isFile(),"second rotation file exists");
  for(int i=0;i<4;i++) check(small.append(line),"retention append "+i+" succeeds");
  // 9 lines * 217 bytes: file 1 holds 4, file 2 holds 4, the 9th line
  // rolls file 3 and retention deletes file 1 (the oldest).
  check(small.fileCount()==2,"retention still holds after the third roll");
  check(!new File(dir2,"telemetry-000001.jsonl").exists(),"oldest file was deleted on retention roll");
  check(new File(dir2,"telemetry-000003.jsonl").isFile(),"sequence continues to 000003");
  // A new store instance over the same directory continues the sequence.
  TelemetryStore reopened=new TelemetryStore(dir2,2,1024L);
  check(reopened.append(line),"reopened store appends");
  check(reopened.fileCount()==2,"reopened store respects retention");
  // Stray files are ignored, never deleted.
  Files.write(new File(dir2,"notes.txt").toPath(),"keep me".getBytes(StandardCharsets.UTF_8));
  check(reopened.append(line),"append with a stray file present succeeds");
  check(new File(dir2,"notes.txt").isFile(),"stray file is never deleted");
  // Fail-closed: a directory that cannot be created fails the append
  // without throwing and sets the failed flag.
  File blocker=Files.createTempFile("telemetry-blocker","").toFile();
  TelemetryStore broken=new TelemetryStore(new File(blocker,"child"),8,65536L);
  check(!broken.append("{\"v\":1}\n"),"append to an uncreatable directory returns false");
  check(broken.failed(),"failed flag is set after an I/O failure");
  check(!broken.append("{\"v\":1}\n"),"repeat append after failure still returns false, never throws");
  System.out.println("TelemetryChecks: "+checks+" checks passed");
 }
}
