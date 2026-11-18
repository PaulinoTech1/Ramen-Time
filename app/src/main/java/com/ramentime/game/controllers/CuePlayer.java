package com.ramentime.game.controllers;
import android.media.*;
import android.os.*;
/**
 * Synthesized short sound cues, no audio assets: each NPC has a distinct blip
 * (pitch + length come from the C++ bubble model via GameActivity.chatCue()),
 * plus a bubble pop and an eating slurp. Everything is generated PCM, so the
 * game stays offline and asset-free. Errors yield silence, like the music
 * controller: gameplay never depends on a cue playing.
 */
final class CuePlayer {
 private static final int RATE=22050;
 private final Handler handler=new Handler(Looper.getMainLooper());
 private boolean closed;
 private long damageAt;
 private long rainAt;
 private long cluckAt;
 private long hitAt;
 private long pickupAt;
 private long pickupFullAt;
 private long emptyAt;
 void playDamage() { long now=SystemClock.uptimeMillis(); if(now-damageAt<100) return; damageAt=now; play(sweep(420,90,120)); }
 /** Sharp bright crack when a player's egg connects with a boss (Batch B/A6): distinct from the damage sweep (lower, longer) and the pop. Throttled so 12 players cannot stack tracks. */
 void playHit() { long now=SystemClock.uptimeMillis(); if(now-hitAt<60) return; hitAt=now; play(concat(tone(2000,25),tone(1400,35))); }

 /** Pop + the speaker's blip, played when a conversation bubble opens. */
 void playChatCue(int hz,int ms) {
  if(hz<=0 || ms<=0) return;
  play(concat(pop(),tone(hz,ms)));
 }
 /** Descending sweep for eating a bowl at the counter. */
 void playSlurp() { play(sweep(800,300,250)); }
 /** Single short pop, e.g. a bubble closing. */
 void playPop() { play(pop()); }
 /** A single low impact cue for the shared landing, not one per player. */
 void playGroundImpact() { play(sweep(100,35,180)); }
 void playThrow() { play(sweep(720,380,70)); }
 void playDodge() { play(sweep(880,1400,60)); }
 void playGate() { play(sweep(240,70,160)); }
 void playRain() { long now=SystemClock.uptimeMillis(); if(now-rainAt<500) return; rainAt=now; play(tone(160,50)); }
 /** Rising load blip when a pickup grants eggs (Dynamic Combat Evolution Stage B): a short upward sweep, distinct from the hit crack (higher, two-tone), the damage sweep (lower, longer), and the pop (a single short tone). Throttled so simultaneous pickups cannot stack tracks; the grant itself is gated per player by the 15-tick refill gate. */
 void playPickup() { long now=SystemClock.uptimeMillis(); if(now-pickupAt<100) return; pickupAt=now; play(sweep(600,1200,70)); }
 /** Low double-tap when the pickup button is pressed at the egg cap (Dynamic Combat Evolution Stage B): two low thumps with a silence gap, distinct from the ground impact (a single long sweep) and the damage sweep. Throttled so Square mashing at the cap cannot flood. */
 void playPickupFull() { long now=SystemClock.uptimeMillis(); if(now-pickupFullAt<300) return; pickupFullAt=now; play(concat(tone(200,35),concat(silence(30),tone(200,35)))); }
 /** Short dry click when throwing with no egg (Dynamic Combat Evolution Stage B): a brief falling sweep, distinct from the rising pickup sweep and the hit crack. Throttled so repeated empty throws cannot flood. */
 void playEmptyThrow() { long now=SystemClock.uptimeMillis(); if(now-emptyAt<250) return; emptyAt=now; play(sweep(900,500,40)); }
 /** Menacing boss cluck: three low descending chirps with gaps, throttled
  * so overlapping triggers never stack. Procedural like every other cue;
  * no mute (cues have no mute control; the music mute covers music only).
  * This is the boss's idle-window SOUND, distinct from the Cluck attack,
  * the Cluck-attack damage haptic, and Feedback.Event.Cluck. */
 void playCluck() {
  long now=SystemClock.uptimeMillis(); if(now-cluckAt<500) return; cluckAt=now;
  short[] chirp=concat(sweep(700,200,70),silence(40));
  play(concat(concat(chirp,chirp),sweep(650,180,90)));
 }

 // Living Arena prop moves: heavier, noisier cues than any egg sound, one per prop.
 private long propAt;
 private boolean propThrottled() { long now=SystemClock.uptimeMillis(); if(now-propAt<80) return true; propAt=now; return false; }
 void playPropGrab() { if(propThrottled()) return; play(mix(sweep(260,620,140),noise(140,.25))); }
 void playPropSlam() { play(concat(mix(mix(tone(523,260),tone(784,200)),sweep(130,40,260)),mix(noise(220,.6),sweep(90,40,220)))); } // stockpot: metal clang, broth splash
 void playPropPin() { play(concat(noise(150,.7),mix(sweep(150,45,260),noise(200,.4)))); }                                       // awning: canvas rip, crash
 void playPropRoll() { play(concat(mix(sweep(85,65,320),noise(320,.2)),mix(sweep(140,40,200),noise(120,.5)))); }               // barrel: rumbling roll, wooden crack
 void playPropBlaze() { play(concat(sweep(380,1300,130),mix(noise(300,.45),sweep(240,120,300)))); }                             // lantern: swing, then fire
 void playPropLaunch() { play(concat(sweep(300,900,90),mix(noise(260,.65),sweep(200,45,240)))); }                              // debris: launch, crash
 void playPropLanding() { play(mix(sweep(95,28,360),noise(300,.55))); }                                                         // the Chicken's thrown prop lands
 private short[] noise(int ms,double level) {
  int n=Math.max(1,ms*RATE/1000); short[] out=new short[n]; long seed=0x5DEECE66DL+ms;
  for(int i=0;i<n;i++) { seed=(seed*0x5DEECE66DL+0xBL)&((1L<<48)-1); double r=((seed>>>17)/(double)(1L<<31))*2-1; double env=Math.min(1.0,i/(0.003*RATE))*Math.pow(1.0-(double)i/n,1.6); out[i]=(short)(r*env*level*0.4*Short.MAX_VALUE); }
  return out;
 }
 private short[] mix(short[] a,short[] b) {
  short[] out=new short[Math.max(a.length,b.length)];
  for(int i=0;i<out.length;i++) { int v=(i<a.length?a[i]:0)+(i<b.length?b[i]:0); out[i]=(short)Math.max(Short.MIN_VALUE,Math.min(Short.MAX_VALUE,v)); }
  return out;
 }
 private short[] silence(int ms) { return new short[Math.max(1,ms*RATE/1000)]; }

 private short[] pop() { return tone(1200,30); }
 private short[] tone(int hz,int ms) {
  int n=Math.max(1,ms*RATE/1000); short[] out=new short[n];
  for(int i=0;i<n;i++) {
   double t=(double)i/RATE;
   double env=Math.min(1.0,i/(0.005*RATE))*(1.0-(double)i/n); // 5ms attack, linear decay
   out[i]=(short)(Math.sin(2*Math.PI*hz*t)*env*0.4*Short.MAX_VALUE);
  }
  return out;
 }
 private short[] sweep(int fromHz,int toHz,int ms) {
  int n=Math.max(1,ms*RATE/1000); short[] out=new short[n]; double phase=0;
  for(int i=0;i<n;i++) {
   double frac=(double)i/n, hz=fromHz+(toHz-fromHz)*frac;
   phase+=2*Math.PI*hz/RATE;
   double env=Math.min(1.0,i/(0.01*RATE))*(1.0-frac*0.7);
   out[i]=(short)(Math.sin(phase)*env*0.4*Short.MAX_VALUE);
  }
  return out;
 }
 private short[] concat(short[] a,short[] b) {
  short[] out=new short[a.length+b.length];
  System.arraycopy(a,0,out,0,a.length); System.arraycopy(b,0,out,a.length,b.length);
  return out;
 }
 private void play(short[] pcm) {
  if(closed || pcm==null || pcm.length==0) return;
  try {
   AudioTrack track=new AudioTrack.Builder()
    .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build())
    .setAudioFormat(new AudioFormat.Builder().setSampleRate(RATE).setEncoding(AudioFormat.ENCODING_PCM_16BIT).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
    .setBufferSizeInBytes(pcm.length*2).setTransferMode(AudioTrack.MODE_STATIC).build();
   track.write(pcm,0,pcm.length);
   track.play();
   handler.postDelayed(() -> { try { track.stop(); track.release(); } catch(RuntimeException ignored) {} }, pcm.length*1000/RATE+50);
  } catch(RuntimeException ignored) { /* silence */ }
 }
 void close() { closed=true; }
}
