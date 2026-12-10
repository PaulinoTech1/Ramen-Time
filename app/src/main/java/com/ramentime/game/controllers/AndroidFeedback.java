package com.ramentime.game.controllers;
import android.os.*;
import android.view.InputDevice;

public final class AndroidFeedback implements Feedback {
 private final Assignments assignments;
 public final boolean[] enabled=new boolean[Assignments.LIMIT];
 public final float[] intensity=new float[Assignments.LIMIT];
 public float global=.5f;
 public boolean globallyEnabled=true;
 public boolean reduced=false;
 public final String[] result=new String[Assignments.LIMIT];
 private final long[] slamUntil=new long[Assignments.LIMIT];
 private final Event[] lastEvent=new Event[Assignments.LIMIT];
 private final long[] lastPlayMs=new long[Assignments.LIMIT];
 public AndroidFeedback(Assignments a) { assignments=a; java.util.Arrays.fill(enabled,true); java.util.Arrays.fill(intensity,.5f); java.util.Arrays.fill(result,"UNVERIFIED"); }
 @SuppressWarnings("deprecation")
 private Vibrator vibrator(int p) {
  if(p<0 || p>=Assignments.LIMIT || assignments.devices[p]<0) return null;
  InputDevice d=InputDevice.getDevice(assignments.devices[p]); if(d==null) return null;
  if(Build.VERSION.SDK_INT>=31) {
   VibratorManager m=d.getVibratorManager();
   int[] ids=m.getVibratorIds();
   for(int id:ids) { Vibrator v=m.getVibrator(id); if(v.hasVibrator()) return v; }
   return null;
  }
  Vibrator v=d.getVibrator(); return v.hasVibrator()?v:null;
 }
 public boolean supportsRumble(int p) { try { return vibrator(p)!=null; } catch(RuntimeException e) { return false; } }
 public void play(int p,Event event) {
  if(p<0 || p>=Assignments.LIMIT) return;
  if(!globallyEnabled || !enabled[p] || global<=0 || intensity[p]<=0) return;
  long nowMs=SystemClock.uptimeMillis();
  if(event!=Event.GroundSlam && nowMs<slamUntil[p]) return;
  if(!HapticRouter.shouldPlay(lastEvent[p],lastPlayMs[p],event,nowMs)) return; // same-event repeats inside 90 ms read as one event, not a stutter
  try {
   Vibrator v=vibrator(p); if(v==null) { result[p]="UNSUPPORTED: no accessible controller vibrator"; return; }
   long[] timings; int[] amplitudes;
   switch(event) {
    case GroundSlam: timings=new long[]{75,35,150}; amplitudes=new int[]{255,0,200}; break;
    // Living Arena prop moves: one unmistakable shape per prop (UNVERIFIED until felt on a controller).
    case PropMove: timings=new long[]{35}; amplitudes=new int[]{110}; break;                                         // the grab
    case PropSlam: timings=new long[]{40,30,220}; amplitudes=new int[]{150,0,255}; break;                             // stockpot: heave, then the slam
    case PropPin: timings=new long[]{50,30,50,30,170}; amplitudes=new int[]{200,0,200,0,255}; break;                  // awning: rip, rip, crash
    case PropRoll: timings=new long[]{30,20,30,20,30,20,130}; amplitudes=new int[]{110,0,150,0,190,0,255}; break;     // barrel: rumbling roll into the hit
    case PropBlaze: timings=new long[]{90,30,250}; amplitudes=new int[]{240,0,110}; break;                            // lantern: the swing, then the burn
    case PropLaunch: timings=new long[]{50,25,200}; amplitudes=new int[]{255,0,180}; break;                           // debris: launch and crash
    case PropLanding: timings=new long[]{130,60,90}; amplitudes=new int[]{255,0,140}; break;                          // the Chicken's thrown prop lands
    case Dodge: case ChargeReady: timings=new long[]{25}; amplitudes=new int[]{70}; break;
    // Stage B: the pickup gets its own light double-tap, distinct
    // from the single-blip Dodge/ChargeReady and the heavier
    // throw/impact thump. The default-tier bits (teleport-hit,
    // phase-change, cured, unknown) share it, as they shared the
    // old blip; the feel is UNVERIFIED until felt on a controller.
    case EggPickup: timings=new long[]{25,40,25}; amplitudes=new int[]{70,0,70}; break;
    case EggThrow: case EggImpact: case TeleportArrival: timings=new long[]{60}; amplitudes=new int[]{130}; break;
    case ElectricExplosion: case PoisonWarning: timings=new long[]{50,60,50,60,50}; amplitudes=new int[]{180,0,180,0,180}; break;
    case PoisonPeck: timings=new long[]{90,80,40,100,40}; amplitudes=new int[]{230,0,80,0,80}; break;
    case FireDamage: timings=new long[]{300}; amplitudes=new int[]{90}; break;
    case PlayerGrabbed: timings=new long[]{100,100,100}; amplitudes=new int[]{70,120,180}; break;
    case Revived: case BossDefeated: timings=new long[]{90,80,90,80,180}; amplitudes=new int[]{140,0,180,0,220}; break;
    case DomainExpansion: timings=new long[]{60,250,100,100,100,180}; amplitudes=new int[]{100,0,80,130,180,255}; break;
    case GuardBlock: timings=new long[]{45,30,45}; amplitudes=new int[]{190,0,190}; break; // firm double-thunk: the block held (UNVERIFIED until felt)
    case PartyDefeated: timings=new long[]{160,70,220}; amplitudes=new int[]{170,0,110}; break; // descending, unlike the rising BossDefeated (UNVERIFIED until felt)
    default: timings=new long[]{140}; amplitudes=new int[]{230};
   }
   float scale=HapticRouter.scale(global,intensity[p],reduced);
   for(int i=0;i<amplitudes.length;i++) if(amplitudes[i]>0) {
    if(v.hasAmplitudeControl()) amplitudes[i]=Math.max(1,Math.round(amplitudes[i]*scale));
    else { amplitudes[i]=VibrationEffect.DEFAULT_AMPLITUDE; timings[i]=Math.max(1,Math.round(timings[i]*scale)); }
   }
   v.cancel(); v.vibrate(VibrationEffect.createWaveform(timings,amplitudes,-1));
   lastEvent[p]=event; lastPlayMs[p]=nowMs;
   if(event==Event.GroundSlam) slamUntil[p]=nowMs+260;
   result[p]="UNVERIFIED: request accepted; confirm physical output";
  } catch(RuntimeException e) { result[p]="UNVERIFIED: "+e.getClass().getSimpleName(); }
 }
 public void stop(int p) { if(p<0 || p>=Assignments.LIMIT) return; slamUntil[p]=0; lastEvent[p]=null; try { Vibrator v=vibrator(p); if(v!=null) v.cancel(); } catch(RuntimeException ignored) { result[p]="UNVERIFIED: cancellation failed"; } }
 public void stopAll() { for(int i=0;i<Assignments.LIMIT;i++) stop(i); }
}
