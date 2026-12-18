package com.ramentime.game.controllers;
import android.content.Context;
import android.media.*;
import android.os.*;
import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicBoolean;
/**
 * Synthesized short sound cues, no audio assets: each NPC has a distinct blip
 * (pitch + length come from the C++ bubble model via GameActivity.chatCue()),
 * plus a bubble pop and an eating slurp. Everything is generated PCM, so the
 * game stays offline and asset-free. Errors yield silence, like the music
 * controller: gameplay never depends on a cue playing.
 *
 * Playback runs on a dedicated audio thread (2026-11-28 trace fix): the old
 * per-cue static AudioTrack was built on the main thread, and its
 * synchronous audioserver binder calls stalled UI-paced rendering for
 * 29-213 ms under multi-pad input. Now callers only pass the CueMixer
 * throttle gate and offer to its bounded queue; synthesis, the single
 * long-lived MODE_STREAM track, and every AudioTrack call happen on the
 * audio thread. GameActivity focus/pause gating at the call sites is
 * unchanged, and render pacing (renderTick/requestRender) is untouched.
 */
final class CuePlayer {
 private final Object lock=new Object();
 private final CueMixer.Gate gate=new CueMixer.Gate();
 private final CueMixer.Queue queue=new CueMixer.Queue();
 private final HandlerThread thread;
 private final Handler audio;
 private AudioManager audioManager=null; // assigned in the constructor; null until then so the teardown lambda captures definitely-assigned fields
 private AudioDeviceCallback routeCallback=null;
 private int[] routeKey=new int[0];
 private int underrunSteps;
 private int lastUnderrunCount;
 private final AtomicBoolean closeOnce=new AtomicBoolean();
 private volatile boolean closed;
 // Audio-thread confined: track, voices, block, running.
 private AudioTrack track;
 private final ArrayList<CueMixer.Voice> voices=new ArrayList<>();
 private final short[] block=new short[CueMixer.BLOCK_FRAMES];
 private boolean running;
 private final Runnable pump=new Runnable() {
  @Override public void run() {
   if(closed || running) return;
   running=true;
   try {
    CueMixer.startPending(queue,voices);
    if(voices.isEmpty()) { pauseTrack(); running=false; return; }
    if(!ensureTrack()) { voices.clear(); running=false; if(queue.size()>0) audio.postDelayed(this,250); return; }
    CueMixer.mixBlock(block,voices);
    if(!writeBlock()) { releaseTrack(); voices.clear(); running=false; if(queue.size()>0) audio.postDelayed(this,250); return; }
    if(noteUnderruns()) releaseTrack(); // starved on this route: rebuild larger next block, voices keep their place
   } catch(RuntimeException ignored) { releaseTrack(); voices.clear(); running=false; return; }
   if(!voices.isEmpty() || queue.size()>0) { running=false; audio.post(this); }
   else { pauseTrack(); running=false; }
  }
 };
 private final Runnable teardown=() -> {
  if(audioManager!=null && routeCallback!=null) { try { audioManager.unregisterAudioDeviceCallback(routeCallback); } catch(RuntimeException ignored) {} }
  voices.clear(); releaseTrack();
 };
 CuePlayer(Context context) {
  thread=new HandlerThread("ramen-cues",android.os.Process.THREAD_PRIORITY_AUDIO);
  thread.start();
  audio=new Handler(thread.getLooper());
  AudioManager manager=null;
  if(context!=null) { try { manager=(AudioManager)context.getSystemService(Context.AUDIO_SERVICE); } catch(RuntimeException ignored) { manager=null; } }
  audioManager=manager;
  routeKey=sinkIds();
  routeCallback=new AudioDeviceCallback() {
   @Override public void onAudioDevicesAdded(AudioDeviceInfo[] addedDevices) { onRouteChanged(); }
   @Override public void onAudioDevicesRemoved(AudioDeviceInfo[] removedDevices) { onRouteChanged(); }
  };
  if(audioManager!=null) { try { audioManager.registerAudioDeviceCallback(routeCallback,audio); } catch(RuntimeException ignored) {} }
 }
 /** Sink device ids for the route policy; a failed query keeps the last known route. */
 private int[] sinkIds() {
  if(audioManager==null) return routeKey;
  try {
   AudioDeviceInfo[] devices=audioManager.getDevices(AudioManager.GET_DEVICES_OUTPUTS);
   int count=0;
   for(AudioDeviceInfo device:devices) if(device.isSink()) count++;
   int[] ids=new int[count];
   int at=0;
   for(AudioDeviceInfo device:devices) if(device.isSink()) ids[at++]=device.getId();
   return ids;
  } catch(RuntimeException ignored) { return routeKey; }
 }
 /** Route change on the audio thread: a track built for the old route is released so the
  * next block renegotiates buffer and sample rate for the new route (external output). */
 private void onRouteChanged() {
  if(closed) return;
  int[] next=sinkIds();
  if(AudioRoutePolicy.shouldRebuildCueTrack(track!=null,routeKey,next)) {
   releaseTrack();
   routeKey=next;
   if(!voices.isEmpty() || queue.size()>0) audio.post(pump);
  } else routeKey=next;
 }
 void playDamage() { offer(CueMixer.Kind.DAMAGE,0,0); }
 /** Sharp bright crack when a player's egg connects with a boss (Batch B/A6): distinct from the damage sweep (lower, longer) and the pop. Throttled so 12 players cannot stack cues. */
 void playHit() { offer(CueMixer.Kind.HIT,0,0); }

 /** Pop + the speaker's blip, played when a conversation bubble opens. */
 void playChatCue(int hz,int ms) {
  if(hz<=0 || ms<=0) return;
  offer(CueMixer.Kind.CHAT,hz,ms);
 }
 /** Descending sweep for eating a bowl at the counter. */
 void playSlurp() { offer(CueMixer.Kind.SLURP,0,0); }
 /** Single short pop, e.g. a bubble closing. */
 void playPop() { offer(CueMixer.Kind.POP,0,0); }
 /** A single low impact cue for the shared landing, not one per player. */
 void playGroundImpact() { offer(CueMixer.Kind.GROUND_IMPACT,0,0); }
 void playThrow() { offer(CueMixer.Kind.THROW,0,0); }
 void playDodge() { offer(CueMixer.Kind.DODGE,0,0); }
 void playGate() { offer(CueMixer.Kind.GATE,0,0); }
 void playRain() { offer(CueMixer.Kind.RAIN,0,0); }
 /** Rising load blip when a pickup grants eggs (Dynamic Combat Evolution Stage B): a short upward sweep, distinct from the hit crack (higher, two-tone), the damage sweep (lower, longer), and the pop (a single short tone). Throttled so simultaneous pickups cannot stack cues; the grant itself is gated per player by the 15-tick refill gate. */
 void playPickup() { offer(CueMixer.Kind.PICKUP,0,0); }
 /** Low double-tap when the pickup button is pressed at the egg cap (Dynamic Combat Evolution Stage B): two low thumps with a silence gap, distinct from the ground impact (a single long sweep) and the damage sweep. Throttled so Square mashing at the cap cannot flood. */
 void playPickupFull() { offer(CueMixer.Kind.PICKUP_FULL,0,0); }
 /** Short dry click when throwing with no egg (Dynamic Combat Evolution Stage B): a brief falling sweep, distinct from the rising pickup sweep and the hit crack. Throttled so repeated empty throws cannot flood. */
 void playEmptyThrow() { offer(CueMixer.Kind.EMPTY_THROW,0,0); }
 /** Menacing boss cluck: three low descending chirps with gaps, throttled
  * so overlapping triggers never stack. Procedural like every other cue;
  * cues have no mute control of their own (the MUSIC+VOICE mute covers
  * music and the reading voice, stated on the button and in Settings).
  * This is the boss's idle-window SOUND, distinct from the Cluck attack,
  * the Cluck-attack damage haptic, and Feedback.Event.Cluck. */
 void playCluck() { offer(CueMixer.Kind.CLUCK,0,0); }
 /** The Phase 3 Arena Cluck boom: the loud cluck (CueMixer.arenaCluckPcm). */
 void playArenaCluck() { offer(CueMixer.Kind.ARENA_CLUCK,0,0); }

 // Living Arena prop moves: heavier, noisier cues than any egg sound, one per prop.
 void playPropGrab() { offer(CueMixer.Kind.PROP_GRAB,0,0); }
 void playPropSlam() { offer(CueMixer.Kind.PROP_SLAM,0,0); } // stockpot: metal clang, broth splash
 void playPropPin() { offer(CueMixer.Kind.PROP_PIN,0,0); } // awning: canvas rip, crash
 void playPropRoll() { offer(CueMixer.Kind.PROP_ROLL,0,0); } // barrel: rumbling roll, wooden crack
 void playPropBlaze() { offer(CueMixer.Kind.PROP_BLAZE,0,0); } // lantern: swing, then fire
 void playPropLaunch() { offer(CueMixer.Kind.PROP_LAUNCH,0,0); } // debris: launch, crash
 void playPropLanding() { offer(CueMixer.Kind.PROP_LANDING,0,0); } // the Chicken's thrown prop lands
 void playBossSignatureCue(int bossIndex) { offer(CueMixer.Kind.BOSS_CUE,bossIndex,0); }
 void playPetChime() { offer(CueMixer.Kind.PET_CHIME,0,0); }
 void playChefChime() { offer(CueMixer.Kind.CHEF_CHIME,0,0); }
 void playScooterBell() { offer(CueMixer.Kind.SCOOTER_BELL,0,0); }
 void playReviveChime() { offer(CueMixer.Kind.REVIVE_CHIME,0,0); }
 void playTargetHit(boolean charged) { offer(CueMixer.Kind.TARGET_HIT,charged?1:0,0); }
 void playStaggerChime() { offer(CueMixer.Kind.STAGGER_CHIME,0,0); }
 // Audio cue audit 2026-12-09: charge-ready, poison, phase change,
 // victory, defeat, level-up, quest complete, and menu navigation
 // were silent; revive and chef chimes existed but were never called.
 void playChargeReady() { offer(CueMixer.Kind.CHARGE_READY,0,0); }
 void playPoison() { offer(CueMixer.Kind.POISON,0,0); }
 void playPhaseChime() { offer(CueMixer.Kind.PHASE_CHIME,0,0); }
 void playVictory() { offer(CueMixer.Kind.VICTORY,0,0); }
 void playDefeat() { offer(CueMixer.Kind.DEFEAT,0,0); }
 void playLevelUp() { offer(CueMixer.Kind.LEVEL_UP,0,0); }
 void playQuestComplete() { offer(CueMixer.Kind.QUEST_COMPLETE,0,0); }
 void playMenuMove() { offer(CueMixer.Kind.MENU_MOVE,0,0); }
 void playMenuConfirm() { offer(CueMixer.Kind.MENU_CONFIRM,0,0); }
 void playMenuCancel() { offer(CueMixer.Kind.MENU_CANCEL,0,0); }
 /** Party state (audio-depth-2): rising join, falling leave,
  * low double-tap disconnect. Visual twins: notice, lobby rows,
  * DISCONNECTED token. */
 void playPlayerJoin() { offer(CueMixer.Kind.PLAYER_JOIN,0,0); }
 void playPlayerLeave() { offer(CueMixer.Kind.PLAYER_LEAVE,0,0); }
 void playPlayerDisconnect() { offer(CueMixer.Kind.PLAYER_DISCONNECT,0,0); }
 /** Unlock banner chime; the banner line is the visual twin. */
 void playUnlock() { offer(CueMixer.Kind.UNLOCK,0,0); }
 /** Locked-gate thud; the GATE LOCKED banner is the visual twin. */
 void playGateLocked() { offer(CueMixer.Kind.GATE_LOCKED,0,0); }
 /** Low-HP warning double pulse; party token/diamond are twins. */
 void playLowHp() { offer(CueMixer.Kind.LOW_HP,0,0); }
 /** Autosave failure sweep; paired with the save-failure toast. */
 void playSaveFailed() { offer(CueMixer.Kind.SAVE_FAILED,0,0); }
 /** Caller-thread dispatch: throttle gate plus bounded-queue offer under
  * one short lock, then a Handler post. No synthesis and no AudioTrack
  * work runs here, so a cue can never stall the UI thread in audioserver. */
 private void offer(CueMixer.Kind kind,int hz,int ms) {
  if(closed) return;
  synchronized(lock) {
   if(closed) return;
   CueMixer.Offer result=CueMixer.offerGated(gate,queue,kind,hz,ms,SystemClock.uptimeMillis());
   if(result==CueMixer.Offer.THROTTLED || result==CueMixer.Offer.DROPPED || result==CueMixer.Offer.COALESCED) return;
  }
  audio.post(pump);
 }
 /** Builds the one streaming track on first use (audio thread only).
  * Returns false on any failure; the cue path then stays silent and the
  * next cue retries, matching the old errors-yield-silence contract. */
 private boolean ensureTrack() {
  if(track!=null) return true;
  try {
   int min=AudioTrack.getMinBufferSize(CueMixer.RATE,AudioFormat.CHANNEL_OUT_MONO,AudioFormat.ENCODING_PCM_16BIT);
   int bytes=AudioRoutePolicy.cueBufferBytes(min,CueMixer.RATE,CueMixer.BLOCK_FRAMES,2,underrunSteps);
   track=new AudioTrack.Builder()
    .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build())
    .setAudioFormat(new AudioFormat.Builder().setSampleRate(CueMixer.RATE).setEncoding(AudioFormat.ENCODING_PCM_16BIT).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
    .setBufferSizeInBytes(bytes).setTransferMode(AudioTrack.MODE_STREAM).build();
   if(track.getState()!=AudioTrack.STATE_INITIALIZED) { releaseTrack(); return false; }
   track.play();
   lastUnderrunCount=track.getUnderrunCount();
   routeKey=sinkIds();
   return true;
  } catch(RuntimeException ignored) { releaseTrack(); return false; }
 }
 private void pauseTrack() {
  if(track==null) return;
  try { if(track.getPlayState()==AudioTrack.PLAYSTATE_PLAYING) track.pause(); } catch(RuntimeException ignored) { releaseTrack(); }
 }
 /** Blocking write on the audio thread; the write paces the pump to real
  * time. Partial writes resume; a negative result drops the track. */
 private boolean writeBlock() {
  try {
   if(track.getPlayState()!=AudioTrack.PLAYSTATE_PLAYING) track.play();
   int off=0;
   while(off<block.length) {
    int wrote=track.write(block,off,block.length-off);
    if(wrote<=0 || closed) return false;
    off+=wrote;
   }
   return true;
  } catch(RuntimeException ignored) { return false; }
 }
 /** True when the track starved since the last block: the cushion grows one step and the
  * caller rebuilds the track at the larger size. */
 private boolean noteUnderruns() {
  if(track==null) return false;
  try {
   int count=track.getUnderrunCount();
   int delta=count-lastUnderrunCount;
   lastUnderrunCount=count;
   if(delta<=0) return false;
   underrunSteps=AudioRoutePolicy.nextUnderrunSteps(underrunSteps,delta);
   return true;
  } catch(RuntimeException ignored) { return false; }
 }
 private void releaseTrack() {
  if(track==null) return;
  try { track.stop(); } catch(RuntimeException ignored) {}
  try { track.release(); } catch(RuntimeException ignored) {}
  track=null;
  lastUnderrunCount=0;
 }
 /** Stops accepting cues, drops pending and sounding cues, releases the
  * track on the audio thread, and quits that thread. Idempotent and
  * binder-free on the calling thread: teardown is posted, never joined.
  * Called from GameActivity.onDestroy. */
 void close() {
  if(!closeOnce.compareAndSet(false,true)) return;
  closed=true;
  synchronized(lock) { queue.clear(); }
  audio.removeCallbacks(pump);
  audio.post(teardown);
  thread.quitSafely();
 }
}
