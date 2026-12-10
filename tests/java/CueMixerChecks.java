package com.ramentime.game.controllers;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
/** PC checks for the cue streaming-mixer core (2026-11-28 trace
 * fix). Pins the dispatch seam (offers never synthesize; synthesis
 * happens only when the audio thread starts voices), the preserved
 * throttle intervals, the bounded queue and overflow policy, the
 * mixer clipping bounds, the exact recipe lengths, and the
 * source-level invariant that no per-cue AudioTrack remains.
 * Run by tests/run-java-checks.cmd. */
public final class CueMixerChecks {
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
 private static int count(String text,String needle) {
  int n=0,at=0;
  while((at=text.indexOf(needle,at))>=0) { n++; at+=needle.length(); }
  return n;
 }
 private static int countKind(CueMixer.Kind[] kinds,CueMixer.Kind kind) {
  int n=0;
  for(CueMixer.Kind k:kinds) if(k==kind) n++;
  return n;
 }
 public static void main(String[] args) {
  // Throttle intervals preserved exactly (damage 100, hit 60,
  // rain 500, pickup 100, pickup-full 300, empty-throw 250,
  // cluck 500, prop-grab 80; every other kind unthrottled).
  check(CueMixer.Kind.DAMAGE.throttleMs==100,"damage throttle 100ms");
  check(CueMixer.Kind.HIT.throttleMs==60,"hit throttle 60ms");
  check(CueMixer.Kind.RAIN.throttleMs==500,"rain throttle 500ms");
  check(CueMixer.Kind.PICKUP.throttleMs==100,"pickup throttle 100ms");
  check(CueMixer.Kind.PICKUP_FULL.throttleMs==300,"pickup-full throttle 300ms");
  check(CueMixer.Kind.EMPTY_THROW.throttleMs==250,"empty-throw throttle 250ms");
  check(CueMixer.Kind.CLUCK.throttleMs==500,"cluck throttle 500ms");
  check(CueMixer.Kind.PROP_GRAB.throttleMs==80,"prop-grab throttle 80ms");
  CueMixer.Kind[] unthrottled={CueMixer.Kind.CHAT,CueMixer.Kind.SLURP,CueMixer.Kind.POP,CueMixer.Kind.GROUND_IMPACT,CueMixer.Kind.THROW,CueMixer.Kind.DODGE,CueMixer.Kind.GATE,CueMixer.Kind.PROP_SLAM,CueMixer.Kind.PROP_PIN,CueMixer.Kind.PROP_ROLL,CueMixer.Kind.PROP_BLAZE,CueMixer.Kind.PROP_LAUNCH,CueMixer.Kind.PROP_LANDING};
  for(CueMixer.Kind k:unthrottled) check(k.throttleMs==0,k+" stays unthrottled");
  CueMixer.Kind[] throttled={CueMixer.Kind.DAMAGE,CueMixer.Kind.HIT,CueMixer.Kind.RAIN,CueMixer.Kind.PICKUP,CueMixer.Kind.PICKUP_FULL,CueMixer.Kind.EMPTY_THROW,CueMixer.Kind.CLUCK,CueMixer.Kind.PROP_GRAB};
  for(CueMixer.Kind k:throttled) {
   CueMixer.Gate gate=new CueMixer.Gate();
   check(gate.tryAcquire(k,1000),k+" first acquire passes");
   check(!gate.tryAcquire(k,1000+k.throttleMs-1),k+" inside interval refused");
   check(gate.tryAcquire(k,1000+k.throttleMs),k+" at interval passes (refusal did not move the timestamp)");
   check(!gate.tryAcquire(k,1000+k.throttleMs),k+" immediate repeat refused");
  }
  for(CueMixer.Kind k:unthrottled) {
   CueMixer.Gate gate=new CueMixer.Gate();
   check(gate.tryAcquire(k,5000)&&gate.tryAcquire(k,5000),k+" unthrottled repeat passes");
  }
  // Queue bound: capacity 16, overflow drops equal/lower priority.
  check(CueMixer.CAPACITY==16,"queue capacity 16");
  CueMixer.Queue q=new CueMixer.Queue();
  for(int i=0;i<16;i++) check(q.offer(CueMixer.Kind.POP,0,0)==CueMixer.Offer.ACCEPTED,"pop "+i+" accepted under capacity");
  check(q.size()==16,"queue holds 16");
  check(q.offer(CueMixer.Kind.POP,0,0)==CueMixer.Offer.DROPPED,"17th equal-priority pop dropped");
  check(q.offer(CueMixer.Kind.RAIN,0,0)==CueMixer.Offer.DROPPED,"lower-priority rain dropped when full");
  check(q.size()==16,"drops do not grow the queue");
  // Eviction: strictly higher priority evicts the oldest lowest.
  check(q.offer(CueMixer.Kind.DAMAGE,0,0)==CueMixer.Offer.EVICTED,"critical damage evicts when full");
  check(q.size()==16,"eviction keeps the bound");
  check(countKind(q.snapshotKinds(),CueMixer.Kind.POP)==15,"one pop evicted");
  check(countKind(q.snapshotKinds(),CueMixer.Kind.DAMAGE)==1,"damage queued after eviction");
  CueMixer.Queue q2=new CueMixer.Queue();
  q2.offer(CueMixer.Kind.POP,0,0);
  for(int i=0;i<15;i++) q2.offer(CueMixer.Kind.THROW,0,0);
  check(q2.offer(CueMixer.Kind.HIT,0,0)==CueMixer.Offer.EVICTED,"hit evicts the lone pop");
  check(q2.snapshotKinds()[0]==CueMixer.Kind.THROW,"oldest lowest-priority entry evicted first");
  check(countKind(q2.snapshotKinds(),CueMixer.Kind.POP)==0,"pop gone after eviction");
  check(q2.offer(CueMixer.Kind.GATE,0,0)==CueMixer.Offer.DROPPED,"equal-priority gate dropped against throws");
  // Coalesce: a throttled kind already pending absorbs duplicates;
  // unthrottled kinds never coalesce.
  CueMixer.Queue q3=new CueMixer.Queue();
  check(q3.offer(CueMixer.Kind.DAMAGE,0,0)==CueMixer.Offer.ACCEPTED,"first damage accepted");
  check(q3.offer(CueMixer.Kind.DAMAGE,0,0)==CueMixer.Offer.COALESCED,"pending damage coalesces");
  check(q3.size()==1,"coalesce does not grow the queue");
  check(q3.offer(CueMixer.Kind.CHAT,440,100)==CueMixer.Offer.ACCEPTED,"first chat accepted");
  check(q3.offer(CueMixer.Kind.CHAT,660,80)==CueMixer.Offer.ACCEPTED,"second chat accepted (unthrottled, distinct blip)");
  check(q3.poll().kind==CueMixer.Kind.DAMAGE,"fifo polls damage first");
  check(q3.offer(CueMixer.Kind.DAMAGE,0,0)==CueMixer.Offer.ACCEPTED,"damage accepted again after poll");
  CueMixer.Queue q4=new CueMixer.Queue();
  q4.offer(CueMixer.Kind.THROW,0,0); q4.offer(CueMixer.Kind.DODGE,0,0); q4.offer(CueMixer.Kind.GATE,0,0);
  check(q4.poll().kind==CueMixer.Kind.THROW&&q4.poll().kind==CueMixer.Kind.DODGE&&q4.poll().kind==CueMixer.Kind.GATE,"fifo order preserved");
  check(q4.poll()==null,"empty queue polls null");
  // Flood: the bound holds under sustained offers.
  CueMixer.Queue q5=new CueMixer.Queue();
  CueMixer.Kind[] flood={CueMixer.Kind.POP,CueMixer.Kind.THROW,CueMixer.Kind.DAMAGE,CueMixer.Kind.RAIN,CueMixer.Kind.HIT};
  for(int i=0;i<200;i++) { q5.offer(flood[i%flood.length],0,0); check(q5.size()<=16,"flood offer "+i+" respects the bound"); }
  check(q5.size()==16,"flood fills to capacity and stops");
  q5.clear();
  check(q5.size()==0&&q5.poll()==null,"clear drops every pending cue (close policy core)");
  // Dispatch seam: offers store requests only; synthesis happens
  // in startPending (the audio-thread step), never at offer time.
  CueMixer.Queue q6=new CueMixer.Queue();
  List<CueMixer.Voice> voices=new ArrayList<>();
  q6.offer(CueMixer.Kind.DAMAGE,0,0); q6.offer(CueMixer.Kind.HIT,0,0); q6.offer(CueMixer.Kind.POP,0,0);
  check(voices.isEmpty(),"offers alone start no voices (no synthesis on the calling thread)");
  CueMixer.startPending(q6,voices);
  check(voices.size()==3,"startPending starts the three queued cues");
  check(voices.get(0).kind==CueMixer.Kind.DAMAGE&&voices.get(0).pcm.length==2646,"damage voice is the 120ms sweep (2646 samples)");
  check(voices.get(1).kind==CueMixer.Kind.HIT&&voices.get(1).pcm.length==1322,"hit voice is tone25+tone35 (1322 samples)");
  check(voices.get(2).kind==CueMixer.Kind.POP&&voices.get(2).pcm.length==661,"pop voice is the 30ms tone (661 samples)");
  check(q6.size()==0,"startPending drains the queue under the voice cap");
  // Voice cap: at most MAX_VOICES sound; the rest wait.
  check(CueMixer.MAX_VOICES==8,"voice cap 8");
  CueMixer.Queue q7=new CueMixer.Queue();
  for(int i=0;i<16;i++) q7.offer(CueMixer.Kind.POP,0,0);
  List<CueMixer.Voice> capped=new ArrayList<>();
  CueMixer.startPending(q7,capped);
  check(capped.size()==8&&q7.size()==8,"voice cap holds 8 sounding, 8 waiting");
  // Recipe lengths pin the preserved PCM generation.
  check(CueMixer.synth(CueMixer.Kind.CHAT,440,100).length==2866,"chat is pop+100ms tone (2866 samples)");
  check(CueMixer.synth(CueMixer.Kind.PICKUP_FULL,0,0).length==2203,"pickup-full is tone+silence+tone (2203 samples)");
  check(CueMixer.synth(CueMixer.Kind.CLUCK,0,0).length==6834,"cluck is two chirps plus tail (6834 samples)");
  // Hardened opening fight (Boss 2026-12-08): the Arena Cluck boom is
  // the LOUD cluck: longer than the ambient cluck, peak amplitude well
  // above it, unthrottled, combat priority, and routed only on the
  // Execute frame of BossAttack 29.
  short[] loud=CueMixer.synth(CueMixer.Kind.ARENA_CLUCK,0,0), quiet=CueMixer.synth(CueMixer.Kind.CLUCK,0,0);
  int loudPeak=0,quietPeak=0; for(short v:loud) loudPeak=Math.max(loudPeak,Math.abs((int)v)); for(short v:quiet) quietPeak=Math.max(quietPeak,Math.abs((int)v));
  check(loud.length>=quiet.length && loud.length==9261,"arena cluck is the 420ms thump under the clucks (9261 samples)");
  check(loudPeak>=quietPeak*3/2,"arena cluck peaks at least 1.5x the ambient cluck ("+loudPeak+" vs "+quietPeak+")");
  check(CueMixer.Kind.ARENA_CLUCK.throttleMs==0 && CueMixer.Kind.ARENA_CLUCK.priority==3,"arena cluck is unthrottled combat priority");
  check(CueMixer.Kind.ARENA_CLUCK.ordinal()==28,"arena cluck keeps ordinal 28 (later kinds append after it)");
  check(CueMixer.arenaCluckBoom(2,29),"Execute + ArenaCluck routes the loud cue");
  check(!CueMixer.arenaCluckBoom(1,29) && !CueMixer.arenaCluckBoom(0,29) && !CueMixer.arenaCluckBoom(3,29) && !CueMixer.arenaCluckBoom(5,29),"the windup and idle states never route the loud cue");
  check(!CueMixer.arenaCluckBoom(2,0) && !CueMixer.arenaCluckBoom(2,23) && !CueMixer.arenaCluckBoom(2,28),"other attacks keep the ambient cluck");
  String activity=read("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  check(activity.contains("CueMixer.arenaCluckBoom((int)snapshot[122],(int)snapshot[123])") && activity.contains("cues.playArenaCluck()"),"GameActivity routes the boom frame to the loud cue");
  check(CueMixer.synth(CueMixer.Kind.PROP_LANDING,0,0).length==7938,"prop landing is the 360ms mix (7938 samples)");
  check(CueMixer.synth(CueMixer.Kind.RAIN,0,0).length==1102,"rain is the 50ms tone (1102 samples)");
  short[] damage=CueMixer.synth(CueMixer.Kind.DAMAGE,0,0);
  check(damage[0]==0,"sweep attack starts at zero");
  int peak=0;
  for(short s:damage) peak=Math.max(peak,Math.abs((int)s));
  check(peak>0&&peak<=Short.MAX_VALUE,"damage sweep sounds within PCM16 bounds");
  check(Arrays.equals(CueMixer.synth(CueMixer.Kind.PROP_SLAM,0,0),CueMixer.synth(CueMixer.Kind.PROP_SLAM,0,0)),"noise recipes are deterministic");
  check(CueMixer.frames(120)==2646&&CueMixer.frames(1)==22&&CueMixer.frames(0)==1,"frame counts match the recipe formula");
  // Mixer clipping: sums saturate, never wrap.
  check(CueMixer.clip(40000)==Short.MAX_VALUE,"clip saturates high");
  check(CueMixer.clip(-40000)==Short.MIN_VALUE,"clip saturates low");
  check(CueMixer.clip(123)==123&&CueMixer.clip(-123)==-123,"clip is identity in range");
  check(CueMixer.clip(Short.MAX_VALUE)==Short.MAX_VALUE&&CueMixer.clip(Short.MIN_VALUE)==Short.MIN_VALUE,"clip keeps the endpoints");
  List<CueMixer.Voice> two=new ArrayList<>();
  two.add(new CueMixer.Voice(new short[]{30000,-30000,1000},CueMixer.Kind.POP));
  two.add(new CueMixer.Voice(new short[]{30000,-30000,-500},CueMixer.Kind.POP));
  short[] block=new short[3];
  CueMixer.mixBlock(block,two);
  check(block[0]==Short.MAX_VALUE,"two loud voices clip high instead of wrapping");
  check(block[1]==Short.MIN_VALUE,"two loud voices clip low instead of wrapping");
  check(block[2]==500,"in-range sum passes through");
  check(two.isEmpty(),"finished voices are removed");
  List<CueMixer.Voice> one=new ArrayList<>();
  one.add(new CueMixer.Voice(new short[]{10,20,30},CueMixer.Kind.POP));
  short[] part=new short[2];
  CueMixer.mixBlock(part,one);
  check(part[0]==10&&part[1]==20&&one.size()==1&&one.get(0).pos==2,"voice advances across blocks");
  CueMixer.mixBlock(part,one);
  check(part[0]==30&&part[1]==0&&one.isEmpty(),"voice tail pads with silence and finishes");
  short[] silent=new short[4];
  CueMixer.mixBlock(silent,new ArrayList<>());
  check(silent[0]==0&&silent[3]==0,"no voices mixes silence");
  // Source invariants: one streaming track on the audio thread,
  // no per-cue track, no main-looper playback, Android-free core.
  String player=read("app/src/main/java/com/ramentime/game/controllers/CuePlayer.java");
  check(!player.contains("MODE_STATIC"),"no MODE_STATIC per-cue track remains");
  check(count(player,"new AudioTrack.Builder")==1,"exactly one AudioTrack construction site");
  check(player.contains("MODE_STREAM"),"the one track streams");
  check(player.contains("HandlerThread"),"playback owns a dedicated audio thread");
  check(!player.contains("Looper.getMainLooper"),"no main-looper playback path remains");
  check(!player.contains("synth("),"CuePlayer never synthesizes on the calling thread");
  check(player.contains("CueMixer.startPending"),"synthesis is dispatched to the audio path");
  check(player.contains("quitSafely"),"close quits the audio thread");
  String mixer=read("app/src/main/java/com/ramentime/game/controllers/CueMixer.java");
  check(!mixer.contains("import android"),"the mixer core stays Android-free");
  check(count(mixer,"AudioTrack.Builder")==0,"the core builds no tracks");
  // Audio cue audit 2026-12-09: charge-ready, poison, phase,
  // victory, defeat, level-up, quest-complete, and menu kinds were
  // silent; revive and chef chimes existed but were never called.
  check(CueMixer.Kind.values().length==39,"39 cue kinds after the audit append");
  check(CueMixer.Kind.CHARGE_READY.throttleMs==150 && CueMixer.Kind.CHARGE_READY.priority==2,"charge-ready throttled gameplay priority");
  check(CueMixer.Kind.POISON.throttleMs==400 && CueMixer.Kind.POISON.priority==3,"poison throttled combat priority");
  check(CueMixer.Kind.PHASE_CHIME.priority==3 && CueMixer.Kind.VICTORY.priority==3 && CueMixer.Kind.DEFEAT.priority==3,"phase/victory/defeat combat priority");
  check(CueMixer.Kind.MENU_MOVE.throttleMs==40 && CueMixer.Kind.MENU_MOVE.priority==1 && CueMixer.Kind.MENU_CONFIRM.priority==1 && CueMixer.Kind.MENU_CANCEL.priority==1,"menu kinds ambient priority, move throttled");
  check(CueMixer.synth(CueMixer.Kind.CHARGE_READY,0,0).length==1984,"charge-ready is the 90ms rising sweep");
  check(CueMixer.synth(CueMixer.Kind.POISON,0,0).length==3307,"poison is the 60+90ms sour drop");
  check(CueMixer.synth(CueMixer.Kind.PHASE_CHIME,0,0).length==6173,"phase chime is 70+70+140ms");
  check(CueMixer.synth(CueMixer.Kind.VICTORY,0,0).length==10143,"victory is the four-note rise");
  check(CueMixer.synth(CueMixer.Kind.DEFEAT,0,0).length==13230,"defeat is the three-note fall");
  check(CueMixer.synth(CueMixer.Kind.LEVEL_UP,0,0).length==5733,"level-up is 60+60+140ms");
  check(CueMixer.synth(CueMixer.Kind.QUEST_COMPLETE,0,0).length==6174,"quest complete is 60+60+160ms");
  check(CueMixer.synth(CueMixer.Kind.MENU_MOVE,0,0).length==551,"menu move is the 25ms tick");
  check(CueMixer.synth(CueMixer.Kind.MENU_CONFIRM,0,0).length==1983 && CueMixer.synth(CueMixer.Kind.MENU_CANCEL,0,0).length==1983,"menu confirm/cancel share length, differ in pitch direction");
  // Distinctness: every non-parameterized recipe is byte-distinct
  // from every other, so no two events sound identical. CHAT,
  // BOSS_CUE, and TARGET_HIT take parameters and are checked apart.
  java.util.List<CueMixer.Kind> plain=new ArrayList<>();
  for(CueMixer.Kind k:CueMixer.Kind.values()) if(k!=CueMixer.Kind.CHAT && k!=CueMixer.Kind.BOSS_CUE && k!=CueMixer.Kind.TARGET_HIT) plain.add(k);
  for(int i=0;i<plain.size();i++) for(int j=i+1;j<plain.size();j++)
   check(!Arrays.equals(CueMixer.synth(plain.get(i),0,0),CueMixer.synth(plain.get(j),0,0)),plain.get(i)+" and "+plain.get(j)+" sound distinct");
  for(int a=0;a<19;a++) for(int b=a+1;b<19;b++)
   check(!Arrays.equals(CueMixer.bossSignaturePcm(a),CueMixer.bossSignaturePcm(b)),"boss signatures "+a+" and "+b+" distinct");
  check(!Arrays.equals(CueMixer.targetHitPcm(true),CueMixer.targetHitPcm(false)),"charged and plain target hits distinct");
  // 12-player spam bound: twelve simultaneous offers of a throttled
  // critical kind pass the gate once; the queue bound still holds
  // under a mixed 12-player burst of every kind at once.
  CueMixer.Gate spamGate=new CueMixer.Gate(); int passed=0;
  for(int i=0;i<12;i++) if(spamGate.tryAcquire(CueMixer.Kind.POISON,10000)) passed++;
  check(passed==1,"12 simultaneous poison offers pass the gate once");
  CueMixer.Queue burst=new CueMixer.Queue();
  for(int p=0;p<12;p++) for(CueMixer.Kind k:CueMixer.Kind.values()) { burst.offer(k,0,0); check(burst.size()<=CueMixer.CAPACITY,"burst respects queue bound"); }
  // Wiring: the previously silent events reach CuePlayer from
  // GameActivity (source-level, like the arena-cluck pin above).
  check(activity.contains("cues.playChargeReady()") && activity.contains("(impactEvents&16)!=0"),"charge-ready bit 16 wired");
  check(activity.contains("cues.playReviveChime()") && activity.contains("(impactEvents&(128|256))!=0"),"revive bits 128|256 wired to the chime");
  check(activity.contains("cues.playPhaseChime()") && activity.contains("(impactEvents&2048)!=0"),"phase bit 2048 wired");
  check(activity.contains("cues.playPoison()") && activity.contains("(impactEvents&4096)!=0"),"poison bit 4096 wired");
  check(activity.contains("cues.playVictory()") && activity.contains("cues.playDefeat()"),"victory/defeat result edges wired");
  check(activity.contains("cues.playChefChime()") && activity.contains("Press Confirm again to confirm the order"),"order arm wired to chef chime");
  check(activity.contains("cues.playLevelUp()") && activity.contains("reached level"),"level-up banner wired");
  check(activity.contains("cues.playQuestComplete()") && activity.contains("Quest complete:"),"quest-complete banner wired");
  check(activity.contains("cues.playMenuMove()") && activity.contains("cues.playMenuConfirm()") && activity.contains("cues.playMenuCancel()"),"menu move/confirm/cancel wired");
  System.out.println("CueMixerChecks: "+checks+" checks passed");
 }
}
