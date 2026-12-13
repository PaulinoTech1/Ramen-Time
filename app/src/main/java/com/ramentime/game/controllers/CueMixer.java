package com.ramentime.game.controllers;
import java.util.ArrayList;
import java.util.List;
/** Android-free core for the synthesized sound cues: cue kinds with
 * their throttle intervals and queue priorities, the bounded pending
 * queue, the PCM recipes, and the summing mixer. CuePlayer owns the
 * Android side (one streaming AudioTrack on a dedicated audio
 * thread); everything testable without android.jar lives here so
 * tests/java/CueMixerChecks.java can pin it on the PC.
 *
 * Why this exists (2026-11-28 trace): the old CuePlayer built a
 * MODE_STATIC AudioTrack per cue on the main thread. Under a 4-pad
 * mash every long frame (46-226 ms) had the UI thread blocked in a
 * synchronous audioserver binder call (29-213 ms) while the GL
 * thread slept, because rendering is paced from the UI thread. The
 * fix keeps synthesis and playback off the calling thread: callers
 * only pass the throttle gate and offer to the bounded queue, and
 * the audio thread synthesizes and mixes into one long-lived
 * MODE_STREAM track. SoundPool cannot load raw synthesized PCM
 * without files or resources, so the streaming mixer is the
 * smallest design that preserves the asset-free cues.
 *
 * Queue policy (bounded, never blocks the caller): at most
 * CAPACITY cues wait to start. A throttled kind already pending
 * coalesces (the duplicate offer is dropped; the throttle already
 * bounds its rate, so a second pending copy is stale). When the
 * queue is full, an incoming cue evicts the oldest lowest-priority
 * pending cue only if its own priority is strictly higher;
 * otherwise the incoming cue is dropped. At most MAX_VOICES cues
 * sound at once; the rest wait in the queue. CAPACITY 16 covers a
 * 12-player simultaneous burst plus margin; beyond that a cue
 * would start stale, so dropping it preserves latency. */
final class CueMixer {
 private CueMixer() {}
 static final int RATE=22050;
 static final int CAPACITY=16;
 static final int MAX_VOICES=8;
 static final int BLOCK_FRAMES=256;
 /** Cue kinds. throttleMs 0 means unthrottled. Audio-depth-2:
  * throw/dodge (50 ms), ground impact (150 ms), and every prop
  * cue (80 ms, matching grab) are throttled so a 12-player burst
  * coalesces to one cue instead of queueing twelve; chat, slurp,
  * pop, and gate stay unthrottled because their events are
  * already paced by conversation/counter/travel flow.
  * Priority orders queue eviction only: 3 combat feedback, 2
  * gameplay feedback, 1 ambient/UI, 0 rain. */
 enum Kind {
  DAMAGE(100,3), HIT(60,3), CHAT(0,1), SLURP(0,1), POP(0,1),
  GROUND_IMPACT(150,3), THROW(50,2), DODGE(50,2), GATE(0,2), RAIN(500,0),
  PICKUP(100,2), PICKUP_FULL(300,2), EMPTY_THROW(250,2), CLUCK(500,3),
  PROP_GRAB(80,2), PROP_SLAM(80,2), PROP_PIN(80,2), PROP_ROLL(80,2),
  PROP_BLAZE(80,2), PROP_LAUNCH(80,2), PROP_LANDING(80,2),
  BOSS_CUE(450,2), PET_CHIME(300,1), CHEF_CHIME(350,1), SCOOTER_BELL(350,1), REVIVE_CHIME(300,3),
  TARGET_HIT(40,3), STAGGER_CHIME(250,3),
  ARENA_CLUCK(0,3), // appended (Boss 2026-12-08): the Phase 3 boom; unthrottled, one per attack
  // Appended 2026-12-09 (audio cue audit): events that were silent
  // or whose recipe existed but was never wired. Ordinals of the
  // kinds above are unchanged. Critical kinds are throttled so a
  // 12-player burst cannot stack them; menu kinds are ambient
  // priority so combat feedback always evicts them first.
  CHARGE_READY(150,2), POISON(400,3), PHASE_CHIME(0,3),
  VICTORY(0,3), DEFEAT(0,3), LEVEL_UP(0,2), QUEST_COMPLETE(0,2),
  MENU_MOVE(40,1), MENU_CONFIRM(0,1), MENU_CANCEL(0,1),
  // Appended audio-depth-2 (2026-12-09): party/save/unlock/warning
  // events whose edges are Java-visible (assignment masks, autosave
  // result, banner text, snapshot HP), so no snapshot/JNI change.
  // Every one has a visual twin: join/leave notice and lobby rows,
  // DISCONNECTED party token, unlock banner line, low-HP party
  // token and diamond, save-failure toast. Nothing is audio-only.
  PLAYER_JOIN(300,2), PLAYER_LEAVE(300,2), PLAYER_DISCONNECT(500,3),
  UNLOCK(500,2), LOW_HP(2000,3), SAVE_FAILED(1000,3),
  // Appended 2026-12-13 (Boss play-test: a gate lock needs a clear
  // announcement): the GATE LOCKED banner's sound, on the native
  // [LOCKED GATE] marker. Throttled so pacing at a gate edge does
  // not chatter; the banner is its visual twin.
  GATE_LOCKED(1500,2);
  final int throttleMs;
  final int priority;
  Kind(int throttleMs,int priority) { this.throttleMs=throttleMs; this.priority=priority; }
 }
 /** Per-kind throttle gate. The caller supplies the clock reading
  * (SystemClock.uptimeMillis on device) so checks can drive it
  * deterministically. Semantics match the old fields: last starts
  * at 0 and an offer inside the interval is refused without
  * moving the timestamp. Not thread-safe; CuePlayer serializes
  * gate and queue offers under one lock. */
 static final class Gate {
  private final long[] last=new long[Kind.values().length];
  private final boolean[] seen=new boolean[Kind.values().length];
  boolean tryAcquire(Kind kind,long nowMs) {
   if(!wouldPass(kind,nowMs)) return false;
   commit(kind,nowMs);
   return true;
  }
  /** Peek without consuming the interval (audio-depth-4): the
   * dispatch path checks the gate, offers to the queue, and only
   * commits when the cue actually queued. A cue dropped by a full
   * queue (or coalesced into a pending copy) no longer burns its
   * throttle, so a LOW_HP or SAVE_FAILED warning lost to a burst
   * can still sound on the next edge inside the interval. */
  boolean wouldPass(Kind kind,long nowMs) {
   if(kind==null) return false; // corrupt kind never passes (audio-depth-6)
   if(kind.throttleMs<=0) return true;
   int i=kind.ordinal();
   // First offer always passes: last[] starts at 0, and a clock
   // reading inside the throttle interval after boot (uptime)
   // must not swallow the first warning cue.
   return !seen[i] || nowMs-last[i]>=kind.throttleMs;
  }
  void commit(Kind kind,long nowMs) {
   if(kind==null || kind.throttleMs<=0) return;
   int i=kind.ordinal();
   seen[i]=true;
   last[i]=nowMs;
  }
 }
 enum Offer { ACCEPTED, COALESCED, DROPPED, EVICTED, THROTTLED }
 static final class Request {
  final Kind kind;
  final int hz;
  final int ms;
  Request(Kind kind,int hz,int ms) { this.kind=kind; this.hz=hz; this.ms=ms; }
 }
 /** Bounded pending-cue queue; see the class policy. Offers never
  * synthesize and never block: synthesis happens only when the
  * audio thread starts voices from polled requests. Methods are
  * synchronized because caller threads offer while the audio
  * thread polls; every critical section is a few list operations. */
 static final class Queue {
  private final ArrayList<Request> pending=new ArrayList<>();
  synchronized Offer offer(Kind kind,int hz,int ms) {
   if(kind==null) return Offer.DROPPED; // corrupt kind queues nothing (audio-depth-6)
   // Throttled kinds coalesce by kind. The unthrottled menu
   // confirm/cancel coalesce an identical pending request
   // (audio-depth-5), so a 12-pad confirm burst in pause queues
   // one cue instead of stacking twelve; every other kind keeps
   // the established duplicate-queueing semantics.
   for(Request r:pending) {
    if(r.kind!=kind) continue;
    if(kind.throttleMs>0) return Offer.COALESCED;
    if((kind==Kind.MENU_CONFIRM||kind==Kind.MENU_CANCEL) && r.hz==hz && r.ms==ms) return Offer.COALESCED;
   }
   if(pending.size()<CAPACITY) { pending.add(new Request(kind,hz,ms)); return Offer.ACCEPTED; }
   int lowest=0;
   for(int i=1;i<pending.size();i++) if(pending.get(i).kind.priority<pending.get(lowest).kind.priority) lowest=i;
   if(kind.priority<=pending.get(lowest).kind.priority) return Offer.DROPPED;
   pending.remove(lowest);
   pending.add(new Request(kind,hz,ms));
   return Offer.EVICTED;
  }
  synchronized Request poll() { return pending.isEmpty()?null:pending.remove(0); }
  synchronized int size() { return pending.size(); }
  synchronized void clear() { pending.clear(); }
  synchronized Kind[] snapshotKinds() {
   Kind[] out=new Kind[pending.size()];
   for(int i=0;i<out.length;i++) out[i]=pending.get(i).kind;
   return out;
  }
 }
 static final class Voice {
  final short[] pcm;
  final Kind kind;
  int pos;
  Voice(short[] pcm,Kind kind) { this.pcm=pcm; this.kind=kind; }
  boolean finished() { return pos>=pcm.length; }
 }
 /** The one dispatch seam (audio-depth-4): gate peek, queue offer,
  * gate commit only when the cue queued (ACCEPTED or EVICTED).
  * THROTTLED, COALESCED, and DROPPED offers consume no throttle.
  * Caller serializes under its lock, as CuePlayer does. */
 static Offer offerGated(Gate gate,Queue queue,Kind kind,int hz,int ms,long nowMs) {
  if(!gate.wouldPass(kind,nowMs)) return Offer.THROTTLED;
  Offer result=queue.offer(kind,hz,ms);
  if(result==Offer.ACCEPTED || result==Offer.EVICTED) gate.commit(kind,nowMs);
  return result;
 }
 /** Gameplay cues sound only while the game is focused, unpaused,
  * and not under a video surface (audio-depth-4): the world and
  * counter text cues and the victory cue previously skipped parts
  * of this gate, so a chat blip, slurp, or victory rise could
  * play over pause, an unfocused window, or a video. Party and
  * save-failed cues keep their documented wider gates (joins and
  * drops matter in pause); menu cues are the pause surface. */
 static boolean gameplayCueAudible(boolean focused,boolean paused,boolean videoActive) {
  return focused && !paused && !videoActive;
 }
 /** Rising-edge detection for the text-carried cue markers
  * (audio-depth-4). The old dispatch fired whenever the whole
  * HUD label changed while a marker was present, so a quest,
  * level-up, unlock, order-arm, or conversation banner that
  * stayed on screen re-cued on every clock or guide change.
  * Each marker now cues once when it appears and re-arms when
  * it leaves. GATE joins here: the arrival banner ("Now
  * entering <district>.") is the Java-visible travel edge the
  * gate recipe always lacked; the banner is its visual twin.
  * Markers are the exact strings the native surfaces emit.
  * Audio-depth-5: the street-pet line joins (PET_CHIME was the
  * last dead kind with a clean text edge; POP/RAIN/SCOOTER_BELL
  * stay recorded dead, no clean marker), and updates are
  * audible-aware: an inaudible update (paused, unfocused, video)
  * consumes nothing, so a banner still standing on return cues
  * then, while one that came and left inaudibly never cues
  * stale. */
 static final class TextCueEdges {
  private boolean chef,level,quest,unlock,gate,slurp,pet,locked;
  private String chatKey="";
  java.util.EnumSet<Kind> updateWorld(String world) { return updateWorld(world,true); }
  java.util.EnumSet<Kind> updateWorld(String world,boolean audible) {
   java.util.EnumSet<Kind> out=java.util.EnumSet.noneOf(Kind.class);
   if(!audible) return out;
   if(world==null) world="";
   // A conversation cues per bubble: the header line names the
   // speaker, so a direct swap to another speaker re-cues while
   // clock/guide changes under the same bubble do not.
   String nowChatKey="";
   if(world.startsWith("CONVERSATION")) {
    int nl=world.indexOf('\n');
    nowChatKey=nl>=0?world.substring(0,nl):world;
   }
   boolean nowChef=world.contains("Press Confirm again to confirm the order");
   boolean nowLevel=world.contains("reached level");
   boolean nowQuest=world.contains("Quest complete:");
   boolean nowUnlock=world.contains("Unlocked:");
   boolean nowGate=world.contains("Now entering ");
   boolean nowLocked=world.contains(GateLockBanner.MARKER);
   boolean nowPet=world.contains("You pet ")||world.contains("leans into the petting")||world.contains("remembers your last visit and ");
   if(!nowChatKey.isEmpty()&&!nowChatKey.equals(chatKey)) out.add(Kind.CHAT);
   if(nowChef&&!chef) out.add(Kind.CHEF_CHIME);
   if(nowLevel&&!level) out.add(Kind.LEVEL_UP);
   if(nowQuest&&!quest) out.add(Kind.QUEST_COMPLETE);
   if(nowUnlock&&!unlock) out.add(Kind.UNLOCK);
   if(nowGate&&!gate) out.add(Kind.GATE);
   if(nowLocked&&!locked) out.add(Kind.GATE_LOCKED);
   if(nowPet&&!pet) out.add(Kind.PET_CHIME);
   chatKey=nowChatKey; chef=nowChef; level=nowLevel; quest=nowQuest; unlock=nowUnlock; gate=nowGate; pet=nowPet; locked=nowLocked;
   return out;
  }
  boolean updateCounter(String counter) { return updateCounter(counter,true); }
  boolean updateCounter(String counter,boolean audible) {
   if(!audible) return false;
   boolean now=counter!=null && counter.contains("Ate ");
   boolean fire=now&&!slurp;
   slurp=now;
   return fire;
  }
 }
 /** Starts voices from the queue until MAX_VOICES sound or the
  * queue empties. This is the only synthesis point, so a caller
  * thread that merely offers never pays for PCM generation. */
 static void startPending(Queue queue,List<Voice> voices) {
  while(voices.size()<MAX_VOICES) {
   Request r=queue.poll();
   if(r==null) return;
   short[] pcm=synth(r.kind,r.hz,r.ms);
   if(pcm.length>0) voices.add(new Voice(pcm,r.kind));
  }
 }
 static short clip(int v) { return (short)Math.max(Short.MIN_VALUE,Math.min(Short.MAX_VALUE,v)); }
 /** Mixes one block: each frame sums the sounding voices and
  * clips to the PCM16 range, so stacked cues saturate instead of
  * wrapping. Finished voices are removed. Fills every frame of
  * out, silence when no voice sounds. */
 /** Gain staging divisor for n sounding voices: 1 at one voice
  * (single-cue PCM unchanged), then +0.5 per extra voice, so an
  * 8-voice stack peaks near 1.8x a single cue instead of hard
  * clipping a third of its frames (measured pre-fix: 8 identical
  * pops clipped 241 of 661 frames). Stacks still read louder
  * than one cue; they just stop saturating. */
 static double gainDivisor(int sounding) { return sounding<=1?1.0:1.0+0.5*(sounding-1); }
 static void mixBlock(short[] out,List<Voice> voices) {
  // A corrupt null voice/PCM drops alone (audio-depth-6); it must
  // not throw on the audio thread and clear every sounding cue.
  for(int i=voices.size()-1;i>=0;i--) if(voices.get(i)==null || voices.get(i).pcm==null) voices.remove(i);
  int sounding=0;
  for(Voice v:voices) if(v.pos<v.pcm.length) sounding++;
  double divisor=gainDivisor(sounding);
  for(int f=0;f<out.length;f++) {
   int sum=0;
   for(Voice v:voices) if(v.pos<v.pcm.length) sum+=v.pcm[v.pos];
   out[f]=clip((int)Math.round(sum/divisor));
   for(Voice v:voices) if(v.pos<v.pcm.length) v.pos++;
  }
  for(int i=voices.size()-1;i>=0;i--) if(voices.get(i).finished()) voices.remove(i);
 }
 static int frames(int ms) { return Math.max(1,ms*RATE/1000); }
 /** The cue recipes, byte-identical PCM to the pre-mixer
  * CuePlayer: same tone/sweep/noise/mix/concat generation, moved
  * here unchanged so the audio thread can run them. */
 static short[] synth(Kind kind,int hz,int ms) {
  if(kind==null) return new short[0]; // corrupt kind is silence (audio-depth-6)
  switch(kind) {
   case DAMAGE: return sweep(420,90,120);
   case HIT: return concat(tone(2000,25),tone(1400,35));
   // Chat pitch/length come from the packed native cue; clamp so
   // a corrupt value cannot allocate unbounded PCM on the audio
   // thread or sound outside the audible band (audio-depth-5).
   case CHAT: return concat(pop(),tone(Math.max(50,Math.min(4000,hz)),Math.max(10,Math.min(500,ms))));
   case SLURP: return sweep(800,300,250);
   case POP: return pop();
   case GROUND_IMPACT: return sweep(100,35,180);
   case THROW: return sweep(720,380,70);
   case DODGE: return sweep(880,1400,60);
   case GATE: return sweep(240,70,160);
   case RAIN: return tone(160,50);
   case PICKUP: return sweep(600,1200,70);
   case PICKUP_FULL: return concat(tone(200,35),concat(silence(30),tone(200,35)));
   case EMPTY_THROW: return sweep(900,500,40);
   case CLUCK: {
    short[] chirp=concat(sweep(700,200,70),silence(40));
    return concat(concat(chirp,chirp),sweep(650,180,90));
   }
   case ARENA_CLUCK: return arenaCluckPcm();
   case PROP_GRAB: return mix(sweep(260,620,140),noise(140,.25));
   case PROP_SLAM: return concat(mix(mix(tone(523,260),tone(784,200)),sweep(130,40,260)),mix(noise(220,.6),sweep(90,40,220)));
   case PROP_PIN: return concat(noise(150,.7),mix(sweep(150,45,260),noise(200,.4)));
   case PROP_ROLL: return concat(mix(sweep(85,65,320),noise(320,.2)),mix(sweep(140,40,200),noise(120,.5)));
   case PROP_BLAZE: return concat(sweep(380,1300,130),mix(noise(300,.45),sweep(240,120,300)));
   case PROP_LAUNCH: return concat(sweep(300,900,90),mix(noise(260,.65),sweep(200,45,240)));
   case PROP_LANDING: return mix(sweep(95,28,360),noise(300,.55));
   case BOSS_CUE: return bossSignaturePcm(hz);
   case PET_CHIME: return concat(sweep(720,1080,55),sweep(980,1240,45));
   case CHEF_CHIME: return concat(tone(523,60),tone(659,80));
   case SCOOTER_BELL: return concat(tone(1760,45),concat(silence(25),tone(2093,70)));
   case REVIVE_CHIME: return concat(tone(440,55),concat(tone(554,55),tone(659,90)));
   case TARGET_HIT: return targetHitPcm(hz!=0);
   case STAGGER_CHIME: return staggerChimePcm();
   case CHARGE_READY: return sweep(660,990,90); // full charge: rising, distinct from pickup (600-1200) and throw (falling)
   case POISON: return concat(tone(330,60),tone(311,90)); // sour semitone drop: a warning, not damage (falling sweep)
   case PHASE_CHIME: return concat(tone(392,70),concat(tone(523,70),tone(784,140))); // boss phase change: three rising steps
   case VICTORY: return concat(tone(523,80),concat(tone(659,80),concat(tone(784,80),tone(1046,220)))); // four-note rise
   case DEFEAT: return concat(tone(392,140),concat(tone(330,140),tone(262,320))); // three-note fall, longest cue
   case LEVEL_UP: return concat(tone(587,60),concat(tone(880,60),tone(1174,140)));
   case QUEST_COMPLETE: return concat(tone(784,60),concat(tone(1046,60),tone(1318,160)));
   case MENU_MOVE: return tone(740,25);
   case MENU_CONFIRM: return concat(tone(660,35),tone(990,55)); // rises: accepted
   case MENU_CANCEL: return concat(tone(660,35),tone(440,55)); // falls: backed out
   case PLAYER_JOIN: return concat(tone(523,60),tone(784,90));
   case PLAYER_LEAVE: return concat(tone(784,60),tone(523,90));
   case PLAYER_DISCONNECT: return concat(tone(220,70),concat(silence(40),tone(220,70)));
   case UNLOCK: return concat(tone(659,55),concat(tone(880,55),tone(1318,110)));
   case LOW_HP: return concat(tone(440,60),concat(silence(50),tone(440,60)));
   case SAVE_FAILED: return sweep(300,140,180);
   case GATE_LOCKED: return concat(mix(tone(196,110),noise(110,.2)),concat(silence(45),mix(tone(147,200),noise(200,.2)))); // two low thuds: a shut door, lower than every chime
   default: return new short[0];
  }
 }
 /** Party-state cue edge from assignment masks (joined = identity
  * with a live device, disconnected = identity reserved without
  * one). prevJoined < 0 is the unseeded first frame: no cue, so
  * restoring a party at launch stays silent. A fresh disconnect
  * outranks a simultaneous join, which outranks a leave (slot
  * released); reconnect (disconnected to joined) reads as a join.
  * One cue per transition frame; the 300-500 ms kind throttles
  * bound a 12-pad connect/disconnect storm. */
 static Kind partyCue(int prevJoined,int prevDisconnected,int joined,int disconnected) {
  if(prevJoined<0) return null;
  if((disconnected&~prevDisconnected)!=0) return Kind.PLAYER_DISCONNECT;
  if((joined&~prevJoined)!=0) return Kind.PLAYER_JOIN;
  if(((prevJoined|prevDisconnected)&~(joined|disconnected))!=0) return Kind.PLAYER_LEAVE;
  return null;
 }
 /** True when a player newly enters the low-HP mask (below the
  * 35 HP diamond threshold in a live fight). Staying low does
  * not retrigger; healing back over the line re-arms the edge.
  * The 2 s kind throttle bounds multi-player crossings. */
 static boolean lowHpEdge(int prevMask,int mask) { return (mask&~prevMask)!=0; }
 /** The hardened opening fight's Phase 3 Arena Cluck (Boss 2026-12-08):
  * the menacing cluck's chirps at double amplitude (mixed with
  * themselves, clamped) over a long low thump, so it reads as the
  * loud one. Played instead of the ambient cluck when the cluck bit
  * arrives on the boom frame (see arenaCluckBoom). */
 static short[] arenaCluckPcm() {
  short[] chirp=concat(sweep(620,170,90),silence(30));
  short[] clucks=concat(concat(chirp,chirp),sweep(560,140,160));
  return mix(mix(clucks,clucks),sweep(110,38,420));
 }
 /** Boss state Execute (BossState ordinal 2) and attack ArenaCluck
  * (BossAttack 29, appended 2026-12-08): snapshot[122] and [123]. */
 static final int BOSS_STATE_EXECUTE=2, ATTACK_ARENA_CLUCK=29;
 /** True when the cluck sound bit belongs to the Arena Cluck boom,
  * not the idle-time ambient cluck (which only fires in Flight,
  * Approach or Recovery, never Execute). */
 static boolean arenaCluckBoom(int bossState,int bossAttack) { return bossState==BOSS_STATE_EXECUTE && bossAttack==ATTACK_ARENA_CLUCK; }
 /** AAA Slice 1.4: 19 distinct zero-asset PCM signature cues matching boss_arenas.h signatureCueId order. */
 static short[] bossSignaturePcm(int bossIndex) {
  switch(bossIndex) {
   case 0: return mix(noise(220,.45),sweep(640,320,180)); // KettleWarden: steam vent hiss
   case 1: return concat(tone(880,45),tone(660,70)); // CensusHen: audit stamp bell
   case 2: return mix(tone(1046,120),tone(1568,120)); // Glassbeak: prism chime
   case 3: return concat(tone(587,90),tone(740,140)); // RailConductor: station whistle
   case 4: return sweep(220,245,240); // BrineMatriarch: regatta horn
   case 5: return concat(noise(40,.5),tone(1320,35)); // ChalkComb: chalk snap
   case 6: return mix(tone(310,140),noise(110,.35)); // LatticeBantam: gantry clang
   case 7: return mix(noise(260,.4),sweep(420,180,240)); // BlizzardBroody: wind gust
   case 8: return mix(noise(160,.3),sweep(260,390,120)); // OrchardHen: root rustle
   case 9: return mix(noise(200,.35),sweep(180,360,180)); // ChimneyRooster: flue draft
   case 10: return mix(tone(440,260),tone(880,180)); // Bellringer: bell toll
   case 11: return concat(noise(55,.25),concat(silence(45),tone(784,65))); // ArchivistChick: page echo
   case 12: return concat(tone(1174,50),concat(silence(25),tone(1174,70))); // BrothBroker: market bell
   case 13: return sweep(340,980,170); // LanternFowl: lantern flare
   case 14: return concat(sweep(760,320,85),sweep(680,240,110)); // GoldenChicken: golden crow
   case 15: return mix(noise(220,.42),sweep(150,95,180)); // ChashuEmperor: braise sizzle
   case 16: return sweep(120,70,220); // TonkotsuTitan: vessel pulse
   case 17: return concat(tone(988,65),tone(1318,95)); // TruffleTyrant: cloche lift
   case 18: return mix(tone(220,280),mix(tone(330,240),sweep(440,880,260))); // SusanoChicken: susano resonance
   default: return new short[0]; // corrupt boss index fabricates no signature (audio-depth-6)
  }
 }
 /** AAA Wave 2 Slice 6: Crisp harmonic ping when a thrown egg hits the tutorial target. */
 static short[] targetHitPcm(boolean charged) {
  return charged ? concat(tone(880, 45), tone(1320, 85)) : tone(740, 65);
 }
 /** AAA Wave 2 Slice 7: Rising golden chime when a boss enters Stagger! */
 static short[] staggerChimePcm() {
  return concat(tone(523, 55), concat(tone(659, 55), tone(1046, 120)));
 }
 private static short[] noise(int ms,double level) {
  int n=Math.max(1,ms*RATE/1000); short[] out=new short[n]; long seed=0x5DEECE66DL+ms;
  for(int i=0;i<n;i++) { seed=(seed*0x5DEECE66DL+0xBL)&((1L<<48)-1); double r=((seed>>>17)/(double)(1L<<31))*2-1; double env=Math.min(1.0,i/(0.003*RATE))*Math.pow(1.0-(double)i/n,1.6); out[i]=(short)(r*env*level*0.4*Short.MAX_VALUE); }
  return out;
 }
 private static short[] mix(short[] a,short[] b) {
  short[] out=new short[Math.max(a.length,b.length)];
  for(int i=0;i<out.length;i++) { int v=(i<a.length?a[i]:0)+(i<b.length?b[i]:0); out[i]=(short)Math.max(Short.MIN_VALUE,Math.min(Short.MAX_VALUE,v)); }
  return out;
 }
 private static short[] silence(int ms) { return new short[Math.max(1,ms*RATE/1000)]; }
 private static short[] pop() { return tone(1200,30); }
 private static short[] tone(int hz,int ms) {
  int n=Math.max(1,ms*RATE/1000); short[] out=new short[n];
  for(int i=0;i<n;i++) {
   double t=(double)i/RATE;
   double env=Math.min(1.0,i/(0.005*RATE))*(1.0-(double)i/n); // 5ms attack, linear decay
   out[i]=(short)(Math.sin(2*Math.PI*hz*t)*env*0.4*Short.MAX_VALUE);
  }
  return out;
 }
 private static short[] sweep(int fromHz,int toHz,int ms) {
  int n=Math.max(1,ms*RATE/1000); short[] out=new short[n]; double phase=0;
  for(int i=0;i<n;i++) {
   double frac=(double)i/n, hz=fromHz+(toHz-fromHz)*frac;
   phase+=2*Math.PI*hz/RATE;
   double env=Math.min(1.0,i/(0.01*RATE))*(1.0-frac*0.7);
   out[i]=(short)(Math.sin(phase)*env*0.4*Short.MAX_VALUE);
  }
  return out;
 }
 private static short[] concat(short[] a,short[] b) {
  short[] out=new short[a.length+b.length];
  System.arraycopy(a,0,out,0,a.length); System.arraycopy(b,0,out,a.length,b.length);
  return out;
 }
}
