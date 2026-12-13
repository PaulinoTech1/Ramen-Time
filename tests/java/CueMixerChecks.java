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
  // Throttle intervals (audio-depth-2: throw/dodge 50, ground
  // 150, all prop cues 80, so 12-player bursts coalesce; chat,
  // slurp, pop, gate stay event-paced and unthrottled).
  check(CueMixer.Kind.DAMAGE.throttleMs==100,"damage throttle 100ms");
  check(CueMixer.Kind.HIT.throttleMs==60,"hit throttle 60ms");
  check(CueMixer.Kind.RAIN.throttleMs==500,"rain throttle 500ms");
  check(CueMixer.Kind.PICKUP.throttleMs==100,"pickup throttle 100ms");
  check(CueMixer.Kind.PICKUP_FULL.throttleMs==300,"pickup-full throttle 300ms");
  check(CueMixer.Kind.EMPTY_THROW.throttleMs==250,"empty-throw throttle 250ms");
  check(CueMixer.Kind.CLUCK.throttleMs==500,"cluck throttle 500ms");
  check(CueMixer.Kind.PROP_GRAB.throttleMs==80,"prop-grab throttle 80ms");
  check(CueMixer.Kind.THROW.throttleMs==50&&CueMixer.Kind.DODGE.throttleMs==50,"throw/dodge throttle 50ms (12P burst coalesces)");
  check(CueMixer.Kind.GROUND_IMPACT.throttleMs==150,"ground impact throttle 150ms (shared landing)");
  for(CueMixer.Kind k:new CueMixer.Kind[]{CueMixer.Kind.PROP_SLAM,CueMixer.Kind.PROP_PIN,CueMixer.Kind.PROP_ROLL,CueMixer.Kind.PROP_BLAZE,CueMixer.Kind.PROP_LAUNCH,CueMixer.Kind.PROP_LANDING})
   check(k.throttleMs==80,k+" prop throttle 80ms matching grab");
  CueMixer.Kind[] unthrottled={CueMixer.Kind.CHAT,CueMixer.Kind.SLURP,CueMixer.Kind.POP,CueMixer.Kind.GATE,CueMixer.Kind.ARENA_CLUCK};
  for(CueMixer.Kind k:unthrottled) check(k.throttleMs==0,k+" stays unthrottled (event-paced)");
  CueMixer.Kind[] throttled={CueMixer.Kind.DAMAGE,CueMixer.Kind.HIT,CueMixer.Kind.RAIN,CueMixer.Kind.PICKUP,CueMixer.Kind.PICKUP_FULL,CueMixer.Kind.EMPTY_THROW,CueMixer.Kind.CLUCK,CueMixer.Kind.PROP_GRAB,CueMixer.Kind.THROW,CueMixer.Kind.DODGE,CueMixer.Kind.GROUND_IMPACT,CueMixer.Kind.PROP_SLAM,CueMixer.Kind.PLAYER_JOIN,CueMixer.Kind.PLAYER_LEAVE,CueMixer.Kind.PLAYER_DISCONNECT,CueMixer.Kind.UNLOCK,CueMixer.Kind.LOW_HP,CueMixer.Kind.SAVE_FAILED};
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
  for(int i=0;i<15;i++) q2.offer(CueMixer.Kind.GATE,0,0);
  check(q2.offer(CueMixer.Kind.HIT,0,0)==CueMixer.Offer.EVICTED,"hit evicts the lone pop");
  check(q2.snapshotKinds()[0]==CueMixer.Kind.GATE,"oldest lowest-priority entry evicted first");
  check(countKind(q2.snapshotKinds(),CueMixer.Kind.POP)==0,"pop gone after eviction");
  check(q2.offer(CueMixer.Kind.THROW,0,0)==CueMixer.Offer.DROPPED,"equal-priority throw dropped against gates");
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
  check(block[2]==333,"two-voice sum is gain-staged by 1.5 (500/1.5 rounds to 333)");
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
  // Audio-depth-2 party edges: seed silent, disconnect outranks
  // join outranks leave, reconnect reads as join, steady state null.
  check(CueMixer.partyCue(-1,0,0b111,0)==null,"first frame seeds the party masks silently");
  check(CueMixer.partyCue(0b001,0,0b011,0)==CueMixer.Kind.PLAYER_JOIN,"new joined slot cues join");
  check(CueMixer.partyCue(0b011,0,0b001,0b010)==CueMixer.Kind.PLAYER_DISCONNECT,"joined to reserved cues disconnect");
  check(CueMixer.partyCue(0b001,0b010,0b011,0)==CueMixer.Kind.PLAYER_JOIN,"reconnect cues join");
  check(CueMixer.partyCue(0b011,0,0b001,0)==CueMixer.Kind.PLAYER_LEAVE,"released slot cues leave");
  check(CueMixer.partyCue(0b001,0b010,0b001,0)==CueMixer.Kind.PLAYER_LEAVE,"released reservation cues leave");
  check(CueMixer.partyCue(0b011,0,0b101,0b010)==CueMixer.Kind.PLAYER_DISCONNECT,"disconnect outranks simultaneous join");
  check(CueMixer.partyCue(0b011,0,0b011,0)==null,"steady party cues nothing");
  check(CueMixer.Kind.PLAYER_JOIN.throttleMs==300&&CueMixer.Kind.PLAYER_LEAVE.throttleMs==300&&CueMixer.Kind.PLAYER_DISCONNECT.throttleMs==500,"party cue throttles bound connect storms");
  check(CueMixer.Kind.PLAYER_DISCONNECT.priority==3,"disconnect is combat priority (warning)");
  // Low-HP edge: crossing only, staying low silent, heal re-arms.
  check(CueMixer.lowHpEdge(0,0b010),"crossing below 35 HP cues");
  check(!CueMixer.lowHpEdge(0b010,0b010),"staying low does not retrigger");
  check(CueMixer.lowHpEdge(0b010,0b110),"a second player crossing cues again");
  check(!CueMixer.lowHpEdge(0b010,0),"healing back over the line is silent and re-arms");
  check(CueMixer.Kind.LOW_HP.throttleMs==2000&&CueMixer.Kind.LOW_HP.priority==3,"low-HP warning throttled 2s at combat priority");
  check(CueMixer.Kind.UNLOCK.throttleMs==500&&CueMixer.Kind.SAVE_FAILED.throttleMs==1000&&CueMixer.Kind.SAVE_FAILED.priority==3,"unlock/save-failed throttles pinned");
  // New recipes sound, are bounded, and join/leave differ.
  for(CueMixer.Kind k:new CueMixer.Kind[]{CueMixer.Kind.PLAYER_JOIN,CueMixer.Kind.PLAYER_LEAVE,CueMixer.Kind.PLAYER_DISCONNECT,CueMixer.Kind.UNLOCK,CueMixer.Kind.LOW_HP,CueMixer.Kind.SAVE_FAILED}) {
   short[] pcm=CueMixer.synth(k,0,0); int pk=0; for(short v:pcm) pk=Math.max(pk,Math.abs((int)v));
   check(pcm.length>1000&&pk>1000,k+" recipe sounds ("+pcm.length+" samples, peak "+pk+")");
  }
  check(!Arrays.equals(CueMixer.synth(CueMixer.Kind.PLAYER_JOIN,0,0),CueMixer.synth(CueMixer.Kind.PLAYER_LEAVE,0,0)),"join and leave recipes differ (rising vs falling)");
  // 12-player burst bound: simultaneous throws/dodges coalesce
  // through gate+queue to one pending cue each.
  for(CueMixer.Kind k:new CueMixer.Kind[]{CueMixer.Kind.THROW,CueMixer.Kind.DODGE,CueMixer.Kind.GROUND_IMPACT}) {
   CueMixer.Gate g=new CueMixer.Gate(); CueMixer.Queue qq=new CueMixer.Queue(); int queued=0;
   for(int i=0;i<12;i++) if(g.tryAcquire(k,10000)&&qq.offer(k,0,0)==CueMixer.Offer.ACCEPTED) queued++;
   check(queued==1,"12 simultaneous "+k+" offers queue exactly one cue");
  }
  // Gain staging: single voice identity, divisor table, and an
  // 8-voice identical stack no longer hard-clips a third of frames.
  check(CueMixer.gainDivisor(0)==1.0&&CueMixer.gainDivisor(1)==1.0,"gain divisor identity at zero/one voice");
  check(CueMixer.gainDivisor(2)==1.5&&CueMixer.gainDivisor(8)==4.5,"gain divisor grows 0.5 per extra voice");
  List<CueMixer.Voice> stack=new ArrayList<>();
  for(int i=0;i<8;i++) stack.add(new CueMixer.Voice(CueMixer.synth(CueMixer.Kind.POP,0,0),CueMixer.Kind.POP));
  short[] stackBlock=new short[661]; CueMixer.mixBlock(stackBlock,stack);
  int stackClipped=0,stackPeak=0; for(short v:stackBlock){stackPeak=Math.max(stackPeak,Math.abs((int)v)); if(v==Short.MAX_VALUE||v==Short.MIN_VALUE)stackClipped++;}
  check(stackClipped==0,"8-voice stack clips zero frames after gain staging (was 241/661)");
  check(stackPeak>13107,"8-voice stack still peaks above one pop (louder, not flattened)");
  // Wiring pins: every new cue has a GameActivity call site.
  String act=read("app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
  for(String call:new String[]{"cues.playPlayerJoin()","cues.playPlayerLeave()","cues.playPlayerDisconnect()","cues.playUnlock()","cues.playLowHp()","cues.playSaveFailed()"})
   check(act.contains(call),"GameActivity wires "+call);
  check(act.contains("CueMixer.partyCue(lastPartyJoinedMask"),"party cue derives from assignment masks");
  check(act.contains("Save failed; your progress may be lost."),"save failure keeps its toast visual twin");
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
  check(CueMixer.Kind.values().length==46,"46 cue kinds after the audit, audio-depth-2 and gate-locked appends");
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
  // Audio-depth-4: the text markers moved into CueMixer.TextCueEdges
  // (rising-edge dispatch); GameActivity keeps the play call sites.
  check(activity.contains("cues.playChefChime()") && mixer.contains("Press Confirm again to confirm the order"),"order arm wired to chef chime");
  check(activity.contains("cues.playLevelUp()") && mixer.contains("reached level"),"level-up banner wired");
  check(activity.contains("cues.playQuestComplete()") && mixer.contains("Quest complete:"),"quest-complete banner wired");
  check(activity.contains("cues.playMenuMove()") && activity.contains("cues.playMenuConfirm()") && activity.contains("cues.playMenuCancel()"),"menu move/confirm/cancel wired");
  System.out.println("CueMixerChecks: "+checks+" checks passed");
 }
}
