package com.ramentime.game.controllers;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
/** Bounded append-only telemetry file store (validation system P4).
 * Plain java.io: probe-tested on a plain JVM with temp directories.
 * Files live under one app-specific directory, named
 * telemetry-000001.jsonl, one JSON object per line. Retention is
 * enforced on roll: a new file starts when the current file would
 * exceed the byte cap, and the oldest file is deleted when a roll
 * would exceed the file cap. A full store drops the OLDEST data,
 * never the newest, and never blocks the caller.
 *
 * Fail-closed: append() never throws. Any I/O failure sets the
 * failed flag and returns false; the caller (GameActivity) ignores
 * the result, so a storage failure can never affect gameplay. The
 * constructor validates its bounds and throws IllegalArgumentException
 * on programmer error; GameActivity constructs inside try/catch like
 * the music/voice initializers.
 *
 * The filename prefix is a constructor parameter (P5): the telemetry
 * store uses "telemetry" and the QA Lab store uses "qa", each in
 * its own directory, sharing the mechanism, rotation, and
 * fail-closed contract. A store only ever manages files with its
 * own prefix, so the two stores can never delete each other's
 * files even if pointed at the same directory. */
final class TelemetryStore {
 private final File dir;
 private final int maxFiles;
 private final long maxBytesPerFile;
 private final String prefix;
 private File current;
 private long currentBytes;
 private boolean failed;
 TelemetryStore(File dir,int maxFiles,long maxBytesPerFile) {
  this(dir,maxFiles,maxBytesPerFile,"telemetry");
 }
 TelemetryStore(File dir,int maxFiles,long maxBytesPerFile,String prefix) {
  if(dir==null) throw new IllegalArgumentException("Telemetry directory is required");
  if(maxFiles<1) throw new IllegalArgumentException("maxFiles must be >= 1");
  if(maxBytesPerFile<1024) throw new IllegalArgumentException("maxBytesPerFile must be >= 1024");
  if(prefix==null || prefix.isEmpty()) throw new IllegalArgumentException("Filename prefix is required");
  this.dir=dir; this.maxFiles=maxFiles; this.maxBytesPerFile=maxBytesPerFile; this.prefix=prefix;
 }
 synchronized boolean failed() { return failed; }
 /** Number of managed &lt;prefix&gt;-*.jsonl files in the directory. */
 synchronized int fileCount() { return managedFiles().size(); }
 /** Appends lines (already newline-terminated JSON). Null or empty
  * input is a no-op success. Returns false on any failure; never
  * throws. */
 synchronized boolean append(String lines) {
  if(lines==null || lines.isEmpty()) return true;
  try {
   byte[] bytes=lines.getBytes(StandardCharsets.UTF_8);
   if(current==null || currentBytes+bytes.length>maxBytesPerFile) if(!roll()) return false;
   try(FileOutputStream out=new FileOutputStream(current,true)) { out.write(bytes); }
   currentBytes+=bytes.length;
   return true;
  } catch(RuntimeException | IOException failure) { failed=true; return false; }
 }
 private boolean roll() {
  try {
   if(!dir.exists() && !dir.mkdirs()) { failed=true; return false; }
   if(!dir.isDirectory()) { failed=true; return false; }
   List<File> files=managedFiles();
   int nextSeq=1;
   for(File file:files) nextSeq=Math.max(nextSeq,sequenceOf(file.getName())+1);
   while(files.size()>=maxFiles) {
    File oldest=files.remove(0);
    if(!oldest.delete()) { failed=true; return false; }
   }
   current=new File(dir,String.format(prefix+"-%06d.jsonl",nextSeq));
   if(!current.createNewFile()) { failed=true; current=null; return false; }
   currentBytes=0;
   return true;
  } catch(RuntimeException | IOException failure) { failed=true; current=null; return false; }
 }
 /** Managed files, oldest first (by sequence number). Unparsable
  * names in the directory are ignored, never deleted: the store
  * only ever removes files it could have created. */
 private List<File> managedFiles() {
  List<File> files=new ArrayList<>();
  File[] listed=dir.listFiles();
  if(listed!=null) for(File file:listed) if(file.isFile() && sequenceOf(file.getName())>=0) files.add(file);
  Collections.sort(files,(a,b)->Integer.compare(sequenceOf(a.getName()),sequenceOf(b.getName())));
  return files;
 }
 private int sequenceOf(String name) {
  if(name==null || !name.startsWith(prefix+"-") || !name.endsWith(".jsonl")) return -1;
  try { return Integer.parseInt(name.substring(prefix.length()+1,name.length()-".jsonl".length())); }
  catch(NumberFormatException ignored) { return -1; }
 }
}
