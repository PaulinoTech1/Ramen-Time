package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.EnumSet;
/** Audio depth pass 4 checks. Pins the dispatch seam (a dropped or
 * coalesced cue consumes no throttle), rising-edge text cues (a
 * banner cues once, not on every label change), the gameplay
 * audible gate, gate-cue wiring on the arrival banner, and music
 * retry on unmute/reactivate. Run by tests/run-java-checks.cmd. */
public final class AudioDepth4Checks {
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
  // Gate burn: a warning dropped by a full queue keeps its
  // throttle, so the next edge inside the interval still sounds.
  CueMixer.Gate gate=new CueMixer.Gate(); CueMixer.Queue full=new CueMixer.Queue();
  for(int i=0;i<CueMixer.CAPACITY;i++) full.offer(CueMixer.Kind.VICTORY,0,0);
  check(CueMixer.offerGated(gate,full,CueMixer.Kind.LOW_HP,0,0,10000)==CueMixer.Offer.DROPPED,"low-HP dropped against a full equal-priority queue");
  check(gate.wouldPass(CueMixer.Kind.LOW_HP,10500),"dropped low-HP did not burn its 2s throttle");
  full.poll();
  check(CueMixer.offerGated(gate,full,CueMixer.Kind.LOW_HP,0,0,10500)==CueMixer.Offer.ACCEPTED,"low-HP queues once space frees inside the interval");
  check(CueMixer.offerGated(gate,full,CueMixer.Kind.LOW_HP,0,0,11000)==CueMixer.Offer.THROTTLED,"queued low-HP commits the throttle");
  check(CueMixer.offerGated(gate,full,CueMixer.Kind.LOW_HP,0,0,12500)==CueMixer.Offer.COALESCED,"pending low-HP coalesces after the interval");
  check(gate.wouldPass(CueMixer.Kind.LOW_HP,12600),"coalesced offer did not move the throttle timestamp");
  // Eviction commits; unthrottled kinds always pass the seam.
  CueMixer.Gate gate2=new CueMixer.Gate(); CueMixer.Queue ambient=new CueMixer.Queue();
  for(int i=0;i<CueMixer.CAPACITY;i++) ambient.offer(CueMixer.Kind.POP,0,0);
  check(CueMixer.offerGated(gate2,ambient,CueMixer.Kind.SAVE_FAILED,0,0,20000)==CueMixer.Offer.EVICTED,"save-failed evicts ambient when full");
  check(!gate2.wouldPass(CueMixer.Kind.SAVE_FAILED,20500),"evicted-in save-failed commits its throttle");
  check(CueMixer.offerGated(gate2,ambient,CueMixer.Kind.GATE,0,0,20000)==CueMixer.Offer.EVICTED,"unthrottled gate cue passes the seam and evicts ambient");
  // tryAcquire semantics unchanged for existing callers/tests.
  CueMixer.Gate gate3=new CueMixer.Gate();
  check(gate3.tryAcquire(CueMixer.Kind.POISON,1000),"first acquire passes");
  check(!gate3.tryAcquire(CueMixer.Kind.POISON,1200),"inside interval refused");
  check(gate3.tryAcquire(CueMixer.Kind.POISON,1400),"at interval passes");
  // Text edges: each marker cues once on appearance, re-arms on
  // departure, and label churn under a standing banner is silent.
  CueMixer.TextCueEdges edges=new CueMixer.TextCueEdges();
  check(edges.updateWorld("Guide: head north.").isEmpty(),"plain guide cues nothing");
  check(edges.updateWorld("Quest complete: Solo Bowl.\nClock 10:00").equals(EnumSet.of(CueMixer.Kind.QUEST_COMPLETE)),"quest banner cues on appearance");
  check(edges.updateWorld("Quest complete: Solo Bowl.\nClock 10:01").isEmpty(),"standing quest banner does not re-cue on clock change");
  check(edges.updateWorld("Quest complete: Solo Bowl.\nGuide changed").isEmpty(),"standing quest banner does not re-cue on guide change");
  check(edges.updateWorld("Guide: head north.").isEmpty(),"banner departure is silent and re-arms");
  check(edges.updateWorld("Quest complete: Warmth for Two.").contains(CueMixer.Kind.QUEST_COMPLETE),"next quest banner cues again");
  CueMixer.TextCueEdges edges2=new CueMixer.TextCueEdges();
  EnumSet<CueMixer.Kind> both=edges2.updateWorld("P1 reached level 3 (+1 attribute point).\nUnlocked: Emperor Chashu for the Bowl Builder.");
  check(both.contains(CueMixer.Kind.LEVEL_UP)&&both.contains(CueMixer.Kind.UNLOCK),"level-up and unlock cue together on appearance");
  check(edges2.updateWorld("P1 reached level 3.\nUnlocked: Emperor Chashu.\nClock 11:00").isEmpty(),"standing level/unlock lines do not re-cue");
  check(edges2.updateWorld("Order armed inside Kuru Kuru. Press Confirm again to confirm the order, or walk away to cancel.").contains(CueMixer.Kind.CHEF_CHIME),"order arm cues the chef chime once");
  check(edges2.updateWorld("Order armed inside Kuru Kuru. Press Confirm again to confirm the order, or walk away to cancel.\nClock 11:01").isEmpty(),"standing order arm does not re-chime");
  // Gate cue: arrival banner is the travel edge.
  CueMixer.TextCueEdges edges3=new CueMixer.TextCueEdges();
  check(edges3.updateWorld("Now entering Portland Street.\nGuide: next gate east.").contains(CueMixer.Kind.GATE),"arrival banner cues the gate recipe");
  check(edges3.updateWorld("Now entering Portland Street.\nClock 12:00").isEmpty(),"standing arrival banner does not re-cue");
  check(edges3.updateWorld("Guide: explore.").isEmpty(),"leaving the banner re-arms silently");
  check(edges3.updateWorld("Act II  \u00b7  Now entering Canal.\nGuide.").contains(CueMixer.Kind.GATE),"act-prefixed arrival banner cues the gate recipe");
  // Chat: per bubble header, speaker swap re-cues, churn silent.
  CueMixer.TextCueEdges edges4=new CueMixer.TextCueEdges();
  check(edges4.updateWorld("CONVERSATION | MIRA | #fff | started by P1\n[Warm] Hello.").contains(CueMixer.Kind.CHAT),"conversation bubble cues the blip");
  check(edges4.updateWorld("CONVERSATION | MIRA | #fff | started by P1\n[Warm] Hello.\nClock 12:01").isEmpty(),"same bubble does not re-blip on churn");
  check(edges4.updateWorld("CONVERSATION | ELI | #fff | started by P1\n[Warm] Hi.").contains(CueMixer.Kind.CHAT),"speaker swap re-cues the blip");
  check(edges4.updateWorld("Guide.").isEmpty(),"conversation close is silent");
  check(edges4.updateWorld("CONVERSATION | ELI | #fff | started by P1\n[Warm] Hi again.").contains(CueMixer.Kind.CHAT),"reopened conversation cues again");
  check(edges4.updateWorld(null).isEmpty(),"null world text cues nothing");
  // Counter slurp edge.
  CueMixer.TextCueEdges edges5=new CueMixer.TextCueEdges();
  check(!edges5.updateCounter("Menu: Tonkotsu 12 tickets"),"menu alone does not slurp");
  check(edges5.updateCounter("Ate Tonkotsu. HP restored."),"eating cues the slurp");
  check(!edges5.updateCounter("Ate Tonkotsu. HP restored.\nTickets 40"),"standing ate line does not re-slurp");
  check(!edges5.updateCounter("Menu: Tonkotsu"),"leaving the ate line re-arms silently");
  check(edges5.updateCounter("Ate Miso."),"next bowl slurps again");
  check(!edges5.updateCounter(null),"null counter text does not slurp");
  // Audible gate truth table.
  check(CueMixer.gameplayCueAudible(true,false,false),"focused, unpaused, no video: audible");
  check(!CueMixer.gameplayCueAudible(false,false,false),"unfocused: silent");
  check(!CueMixer.gameplayCueAudible(true,true,false),"paused: silent");
  check(!CueMixer.gameplayCueAudible(true,false,true),"video surface: silent");
  check(!CueMixer.gameplayCueAudible(false,true,true),"all closed: silent");
  // Music retry on resume.
  check(AudioRoutePolicy.shouldRetryMusicOnResume(true,true,true,false),"failed music retries on unmute/reactivate");
  check(!AudioRoutePolicy.shouldRetryMusicOnResume(false,true,true,false),"healthy music needs no retry");
  check(!AudioRoutePolicy.shouldRetryMusicOnResume(true,false,true,false),"no selection, no retry");
  check(!AudioRoutePolicy.shouldRetryMusicOnResume(true,true,false,false),"inactive, no retry");
  check(!AudioRoutePolicy.shouldRetryMusicOnResume(true,true,true,true),"still muted, no retry");
  // Wiring pins.
  String activity=read("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("textCueEdges.updateWorld(worldContent,CueMixer.gameplayCueAudible(focused,paused,videoActive))"),"world cues derive from audible-aware rising edges (depth 5)");
  check(activity.contains("textCueEdges.updateCounter(counterContent,CueMixer.gameplayCueAudible(focused,paused,videoActive))"),"slurp derives from audible-aware rising edge (depth 5)");
  check(activity.contains("cues.playGate()"),"gate cue wired to the arrival banner");
  check(activity.contains("CueMixer.gameplayCueAudible(focused,paused,videoActive)"),"text cues honor the audible gate");
  check(activity.contains("runResult!=lastRunResult && (runResult==0 || (focused&&!paused&&!videoActive))"),"victory/defeat edge held while inaudible incl. video (depth 6; was consumed under video)");
  String player=read("app/src/main/java/com/ramentime/game/controllers/CuePlayer.java");
  check(player.contains("CueMixer.offerGated(gate,queue,kind,hz,ms"),"dispatch uses the gated seam");
  check(!player.contains("gate.tryAcquire"),"dispatch no longer burns throttle before queueing");
  String music=read("app/src/main/java/com/ramentime/game/controllers/MusicController.java");
  check(music.contains("shouldRetryMusicOnResume"),"music controller retries on resume");
  String voice=read("app/src/main/java/com/ramentime/game/controllers/VoiceSpeaker.java");
  check(voice.contains("pendingNarrator")&&voice.contains("speak(text,r,p,n)"),"pending voice line keeps rate, pitch, and narrator surface");
  // Dead-kind census: pop, rain, scooter still have no
  // Java-visible edge (recorded, not wired by string guessing).
  // Pet wired in depth 5 on the street-pet line marker.
  check(activity.contains("cues.playPetChime()"),"pet chime wired to the street-pet line (depth 5)");
  for(String dead:new String[]{"cues.playPop()","cues.playRain()","cues.playScooterBell()"})
   check(!activity.contains(dead),dead+" remains unwired pending a real edge");
  System.out.println("AudioDepth4Checks: "+checks+" checks passed");
 }
}
