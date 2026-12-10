package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.EnumSet;
/** Audio depth pass 5 checks (depth 4 landed as PR #179). Pins the
 * pet chime wiring (the last dead kind with a clean text edge),
 * audible-aware text edges (a banner that appears while paused,
 * unfocused, or under video cues on return instead of being
 * consumed silently), identical-request coalescing for unthrottled
 * kinds (a 12-pad menu-confirm burst queues one cue, distinct chat
 * pitches still queue separately), and bounded chat synthesis.
 * Run by tests/run-java-checks.cmd. */
public final class AudioDepth5Checks {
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
  // Pet chime: every street-pet line variant cues once on
  // appearance; the cooldown refusal and the prompt do not.
  CueMixer.TextCueEdges pet=new CueMixer.TextCueEdges();
  check(pet.updateWorld("You pet Miso the Tabby. Purring softly in the Worcester breeze! (+5 HP)").contains(CueMixer.Kind.PET_CHIME),"pet line cues the pet chime");
  check(pet.updateWorld("You pet Miso the Tabby. Purring softly in the Worcester breeze! (+5 HP)\nClock 12:01").isEmpty(),"standing pet line does not re-chime");
  check(pet.updateWorld("Guide: explore.").isEmpty(),"pet line departure re-arms silently");
  check(pet.updateWorld("Miso the Tabby wakes, recognizes you, and leans into the petting before settling again.").contains(CueMixer.Kind.PET_CHIME),"night pet line cues the pet chime");
  pet.updateWorld("Guide.");
  check(pet.updateWorld("Biscuit the Corgi remembers your last visit and trots right over!").contains(CueMixer.Kind.PET_CHIME),"returning pet line cues the pet chime");
  pet.updateWorld("Guide.");
  check(!pet.updateWorld("Give Miso some space before petting again.").contains(CueMixer.Kind.PET_CHIME),"cooldown refusal does not chime");
  check(!pet.updateWorld("Press Confirm to pet Miso.").contains(CueMixer.Kind.PET_CHIME),"pet prompt does not chime");
  // Audible-aware edges: inaudible updates consume nothing, so a
  // banner still standing on return cues then; a banner that came
  // and left while inaudible stays silent.
  CueMixer.TextCueEdges held=new CueMixer.TextCueEdges();
  check(held.updateWorld("Quest complete: Solo Bowl.",false).isEmpty(),"inaudible quest banner cues nothing yet");
  check(held.updateWorld("Quest complete: Solo Bowl.\nClock 12:01",false).isEmpty(),"still inaudible, still held");
  check(held.updateWorld("Quest complete: Solo Bowl.\nClock 12:02",true).equals(EnumSet.of(CueMixer.Kind.QUEST_COMPLETE)),"standing banner cues on return to audible");
  check(held.updateWorld("Quest complete: Solo Bowl.\nClock 12:03",true).isEmpty(),"cued banner does not repeat");
  CueMixer.TextCueEdges missed=new CueMixer.TextCueEdges();
  missed.updateWorld("Now entering Canal.",false);
  check(missed.updateWorld("Guide: explore.",true).isEmpty(),"banner that left while inaudible never cues stale");
  CueMixer.TextCueEdges chatHeld=new CueMixer.TextCueEdges();
  chatHeld.updateWorld("CONVERSATION | MIRA | #fff | started by P1\n[Warm] Hello.",false);
  check(chatHeld.updateWorld("CONVERSATION | MIRA | #fff | started by P1\n[Warm] Hello.",true).contains(CueMixer.Kind.CHAT),"held conversation blips on return");
  CueMixer.TextCueEdges counter=new CueMixer.TextCueEdges();
  check(!counter.updateCounter("Ate the Solo Bowl.",false),"inaudible slurp held");
  check(counter.updateCounter("Ate the Solo Bowl.",true),"standing counter line slurps on return");
  check(!counter.updateCounter("Ate the Solo Bowl.",true),"slurp does not repeat");
  // Identical unthrottled requests coalesce; distinct parameters
  // (chat pitch, boss index) still queue separately.
  CueMixer.Queue queue=new CueMixer.Queue();
  check(queue.offer(CueMixer.Kind.MENU_CONFIRM,0,0)==CueMixer.Offer.ACCEPTED,"first menu confirm queues");
  check(queue.offer(CueMixer.Kind.MENU_CONFIRM,0,0)==CueMixer.Offer.COALESCED,"identical pending menu confirm coalesces");
  check(queue.size()==1,"burst queues one confirm");
  check(queue.offer(CueMixer.Kind.MENU_CANCEL,0,0)==CueMixer.Offer.ACCEPTED,"different kind still queues");
  check(queue.offer(CueMixer.Kind.CHAT,660,90)==CueMixer.Offer.ACCEPTED,"first chat pitch queues");
  check(queue.offer(CueMixer.Kind.CHAT,880,90)==CueMixer.Offer.ACCEPTED,"second speaker pitch queues separately");
  check(queue.offer(CueMixer.Kind.CHAT,660,90)==CueMixer.Offer.ACCEPTED,"identical chat request keeps established queueing");
  check(queue.offer(CueMixer.Kind.BOSS_CUE,3,0)==CueMixer.Offer.ACCEPTED,"boss cue queues");
  check(queue.offer(CueMixer.Kind.BOSS_CUE,7,0)==CueMixer.Offer.COALESCED,"throttled boss cue coalesces by kind");
  queue.poll();
  check(queue.offer(CueMixer.Kind.MENU_CONFIRM,0,0)==CueMixer.Offer.ACCEPTED,"confirm queues again once the pending copy starts");
  // Bounded chat synthesis: a corrupt packed cue cannot allocate
  // an unbounded PCM buffer or sound outside the audible band.
  int maxChat=CueMixer.synth(CueMixer.Kind.CHAT,660,500).length;
  check(CueMixer.synth(CueMixer.Kind.CHAT,660,60000).length<=maxChat,"chat duration clamps");
  check(CueMixer.synth(CueMixer.Kind.CHAT,0,0).length>0,"zero chat parameters still synthesize a bounded blip");
  check(CueMixer.synth(CueMixer.Kind.CHAT,-500,-5).length<=maxChat,"negative chat parameters clamp");
  // Producer census: 42 of 45 kinds have a GameActivity caller;
  // POP, RAIN, SCOOTER_BELL stay recorded dead (no clean edge:
  // conversation departure also fires on surface switch, rain and
  // scooter mount have no banner marker).
  String activity=read("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("cues.playPetChime()"),"GameActivity dispatches the pet chime");
  check(activity.contains("textCueEdges.updateWorld(worldContent,CueMixer.gameplayCueAudible(focused,paused,videoActive))"),"world edges are audible-aware at the call site");
  check(activity.contains("textCueEdges.updateCounter(counterContent,CueMixer.gameplayCueAudible(focused,paused,videoActive))"),"counter edge is audible-aware at the call site");
  check(!activity.contains("cues.playPop()")&&!activity.contains("cues.playRain()")&&!activity.contains("cues.playScooterBell()"),"recorded dead kinds stay unwired");
  System.out.println("AudioDepth5Checks: "+checks+" checks passed");
 }
}
