package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
/** Audio depth pass 6 checks. Pins corrupt-input fail-closed in
 * the mixer (a corrupt boss index fabricated the Susano signature,
 * a null kind queued and then threw on the audio thread clearing
 * every voice, a null voice threw in mixBlock) and the held-edge
 * dispatch in GameActivity: party, low-HP, stagger, boss-signature,
 * tutorial-hit, victory/defeat, and counter-slurp edges advance
 * only when they can sound, extending the depth-5 audible-aware
 * text edges to every cue edge. A cue that lands while paused,
 * unfocused, or under video cues on return if its state still
 * stands, and never cues stale if it left meanwhile.
 * Run by tests/run-java-checks.cmd. */
public final class AudioDepth6Checks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static Path repoRoot() {
  Path p=Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  for(int i=0;i<6;i++) {
   if(Files.isDirectory(p.resolve("tools/ramen-controller-studio/presets"))) return p;
   if(p.getParent()==null) break;
   p=p.getParent();
  }
  throw new AssertionError("repo root not found from user.dir="+System.getProperty("user.dir"));
 }
 private static String read(String rel) {
  try { return new String(Files.readAllBytes(repoRoot().resolve(rel)),StandardCharsets.UTF_8); }
  catch(Exception e) { throw new AssertionError("cannot read "+rel+": "+e); }
 }
 public static void main(String[] args) {
  // Boss signatures: 19 authored indices sound, corrupt indices
  // are silence instead of fabricating Susano (index 18).
  for(int i=0;i<19;i++) check(CueMixer.synth(CueMixer.Kind.BOSS_CUE,i,0).length>0,"boss signature "+i+" sounds");
  check(CueMixer.synth(CueMixer.Kind.BOSS_CUE,19,0).length==0,"boss index 19 is silence, not Susano");
  check(CueMixer.synth(CueMixer.Kind.BOSS_CUE,-1,0).length==0,"boss index -1 is silence");
  check(CueMixer.synth(CueMixer.Kind.BOSS_CUE,Integer.MAX_VALUE,0).length==0,"boss index MAX is silence");
  // Null kind fails closed at every seam.
  check(CueMixer.synth(null,0,0).length==0,"null kind synthesizes silence");
  CueMixer.Queue queue=new CueMixer.Queue();
  check(queue.offer(null,0,0)==CueMixer.Offer.DROPPED,"null kind queues nothing");
  check(queue.size()==0,"null kind left the queue empty");
  CueMixer.Gate gate=new CueMixer.Gate();
  check(!gate.wouldPass(null,1000),"null kind never passes the gate");
  gate.commit(null,1000);
  check(CueMixer.offerGated(gate,queue,null,0,0,1000)==CueMixer.Offer.THROTTLED,"null kind gated offer throttles");
  check(queue.size()==0,"gated null offer queued nothing");
  // A corrupt null voice/PCM drops alone; sounding cues survive.
  List<CueMixer.Voice> voices=new ArrayList<>();
  voices.add(null);
  voices.add(new CueMixer.Voice(null,CueMixer.Kind.POP));
  voices.add(new CueMixer.Voice(CueMixer.synth(CueMixer.Kind.POP,0,0),CueMixer.Kind.POP));
  short[] out=new short[CueMixer.BLOCK_FRAMES];
  CueMixer.mixBlock(out,voices);
  check(voices.size()==1 && voices.get(0).kind==CueMixer.Kind.POP,"corrupt voices drop, real voice survives the block");
  boolean sounded=false;
  for(short s:out) if(s!=0) sounded=true;
  check(sounded,"surviving voice still sounds");
  // Held edges at the GameActivity dispatch sites (source pins,
  // GameActivity is host-uncompiled): each edge state advances
  // only under its audible gate.
  String activity=read("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("if(focused && !videoActive) { lastPartyJoinedMask=joinedMask; lastPartyDisconnectedMask=disconnectedMask; }"),"party masks advance only when the party cue can sound");
  check(activity.contains("if(focused&&!paused&&!videoActive) lastLowHpMask=lowMask;"),"low-HP mask advances only when audible");
  check(activity.contains("if(focused && !paused && !videoActive) lastStaggerCue=staggerNow;"),"stagger edge held while inaudible");
  check(activity.contains("if(focused && !paused && !videoActive) lastBossCueCode=bossCue;"),"boss signature edge held while inaudible");
  check(activity.contains("if(focused && !paused && !videoActive) lastTutorialHitCue=hitCue;"),"tutorial hit edge held while inaudible");
  check(activity.contains("runResult!=lastRunResult && (runResult==0 || (focused&&!paused&&!videoActive))"),"victory/defeat edge held while inaudible, stale no-result still advances");
  check(activity.contains("if(textCueEdges.updateCounter(counterContent,CueMixer.gameplayCueAudible(focused,paused,videoActive)) && cues!=null) cues.playSlurp(); lastCounterContent=counterContent;"),"slurp edge evaluated every counter frame, not only on label change");
  // Producer census unchanged: 42 of 45 kinds dispatched, the
  // recorded dead three stay unwired.
  check(CueMixer.Kind.values().length==45,"45 cue kinds");
  check(!activity.contains("cues.playPop()")&&!activity.contains("cues.playRain()")&&!activity.contains("cues.playScooterBell()"),"recorded dead kinds stay unwired");
  System.out.println("AudioDepth6Checks: "+checks+" checks passed");
 }
}
