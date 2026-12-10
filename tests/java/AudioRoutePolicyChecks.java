package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
/** External-audio route policy checks (Boss device finding 2026-12-01): the cue cushion is
 * derived in time and aligned to blocks, a sink-set change rebuilds only a player that has
 * negotiated the old route, underruns grow the cushion one capped step at a time, and the
 * Android players actually wire the policy (audio-priority thread, device callbacks). */
public final class AudioRoutePolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static Path repoRoot() {
  Path p=Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  while(p!=null && !Files.exists(p.resolve("app/src/main/java/com/ramentime/game/controllers/CuePlayer.java"))) p=p.getParent();
  if(p==null) throw new AssertionError("repo root not found from "+System.getProperty("user.dir"));
  return p;
 }
 private static String read(Path root,String relative) throws Exception {
  return new String(Files.readAllBytes(root.resolve(relative)),StandardCharsets.UTF_8);
 }
 public static void main(String[] args) throws Exception {
  int rate=CueMixer.RATE, block=CueMixer.BLOCK_FRAMES;
  check(block*1000/rate==11,"one cue block is about 11.6 ms at 22050 Hz");
  check(AudioRoutePolicy.cueBufferBytes(0,rate,block,2,0)==4608,"a failed minimum query falls back to the 100 ms cushion");
  check(AudioRoutePolicy.cueBufferBytes(2048,rate,block,2,0)==4608,"the old four-block buffer grows to the cushion");
  check(AudioRoutePolicy.cueBufferBytes(4096,rate,block,2,0)==4608,"a minimum under the cushion still gets the cushion");
  check(AudioRoutePolicy.cueBufferBytes(8192,rate,block,2,0)==8192,"a larger external-route minimum wins");
  check(AudioRoutePolicy.cueBufferBytes(8200,rate,block,2,0)==8704,"the minimum aligns up to whole blocks");
  check(AudioRoutePolicy.cueBufferBytes(2048,rate,block,2,1)==9216,"one underrun step doubles the cushion");
  check(AudioRoutePolicy.cueBufferBytes(2048,rate,block,2,9)==18432,"underrun steps cap at two doublings");
  check(AudioRoutePolicy.nextUnderrunSteps(0,0)==0,"no underruns keeps the step");
  check(AudioRoutePolicy.nextUnderrunSteps(0,3)==1,"new underruns add one step");
  check(AudioRoutePolicy.nextUnderrunSteps(2,5)==2,"the step cap holds");
  int[] speaker={1}, external={2}, both={1,2}, bothReordered={2,1,2};
  check(AudioRoutePolicy.sameRoute(both,bothReordered),"route identity ignores order and duplicates");
  check(!AudioRoutePolicy.sameRoute(speaker,external),"speaker and external routes differ");
  check(AudioRoutePolicy.sameRoute(null,new int[0]),"a null snapshot reads as no sinks");
  check(AudioRoutePolicy.shouldRebuildCueTrack(true,speaker,external),"a live cue track rebuilds on a route switch");
  check(!AudioRoutePolicy.shouldRebuildCueTrack(false,speaker,external),"no cue track means nothing stale to rebuild");
  check(!AudioRoutePolicy.shouldRebuildCueTrack(true,both,bothReordered),"the same sink set rebuilds nothing");
  check(AudioRoutePolicy.shouldRebuildMusic(true,true,speaker,external),"a prepared music player rebuilds on a route switch");
  check(!AudioRoutePolicy.shouldRebuildMusic(true,false,speaker,external),"a preparing music player negotiates the new route itself");
  check(!AudioRoutePolicy.shouldRebuildMusic(false,true,speaker,external),"no music player rebuilds nothing");
  check(AudioRoutePolicy.resumePositionMs(45000,60000)==45000,"the loop position survives a rebuild");
  check(AudioRoutePolicy.resumePositionMs(65000,60000)==5000,"the resume position wraps inside the loop");
  check(AudioRoutePolicy.resumePositionMs(45000,0)==0,"an unknown duration restarts the loop");
  check(AudioRoutePolicy.resumePositionMs(-5,60000)==0,"a negative position restarts the loop");
  // Audio depth 3: a failed player has nothing to rebuild, so a route
  // change is its one retry; every other cell stays silent.
  check(AudioRoutePolicy.shouldRetryMusicAfterRoute(true,true,true,false,speaker,external),"a failed selection retries on a route switch");
  check(!AudioRoutePolicy.shouldRetryMusicAfterRoute(false,true,true,false,speaker,external),"a healthy player does not retry");
  check(!AudioRoutePolicy.shouldRetryMusicAfterRoute(true,false,true,false,speaker,external),"silence selected means nothing to retry");
  check(!AudioRoutePolicy.shouldRetryMusicAfterRoute(true,true,false,false,speaker,external),"an inactive game does not retry");
  check(!AudioRoutePolicy.shouldRetryMusicAfterRoute(true,true,true,true,speaker,external),"a muted game does not retry");
  check(!AudioRoutePolicy.shouldRetryMusicAfterRoute(true,true,true,false,both,bothReordered),"the same sink set is not new evidence");
  Path root=repoRoot();
  String cue=read(root,"app/src/main/java/com/ramentime/game/controllers/CuePlayer.java");
  check(cue.contains("Process.THREAD_PRIORITY_AUDIO"),"the cue pump runs at audio thread priority");
  check(cue.contains("AudioRoutePolicy.cueBufferBytes"),"the cue buffer comes from the route policy");
  check(cue.contains("registerAudioDeviceCallback"),"the cue player watches route changes");
  check(cue.contains("getUnderrunCount"),"the cue player observes underruns");
  check(cue.contains("AudioRoutePolicy.shouldRebuildCueTrack"),"the cue rebuild decision comes from the policy");
  String music=read(root,"app/src/main/java/com/ramentime/game/controllers/MusicController.java");
  check(music.contains("registerAudioDeviceCallback"),"the music controller watches route changes");
  check(music.contains("AudioRoutePolicy.shouldRebuildMusic"),"the music rebuild decision comes from the policy");
  check(music.contains("AudioRoutePolicy.resumePositionMs"),"the music rebuild resumes at the loop position");
  check(music.contains("AudioRoutePolicy.shouldRetryMusicAfterRoute"),"the failed-music retry decision comes from the policy");
  System.out.println("AudioRoutePolicy checks="+checks+" PASS");
 }
}
