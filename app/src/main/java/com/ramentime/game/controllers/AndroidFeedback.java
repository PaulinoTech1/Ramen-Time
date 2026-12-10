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
  if(p<0 || p>=Assignments.LIMIT || event==null) return;
  if(!globallyEnabled || !enabled[p] || !(global>0) || !(intensity[p]>0)) return;
  float scale=HapticRouter.scale(global,intensity[p],reduced);
  if(!(scale>0)) return; // non-finite or zero intensity: silence, not a faint buzz
  long nowMs=SystemClock.uptimeMillis();
  if(!HapticRouter.breaksSlam(event) && nowMs<slamUntil[p]) return; // urgent events break the slam window; routine events wait
  if(!HapticRouter.shouldPlay(lastEvent[p],lastPlayMs[p],event,nowMs)) return; // same-event repeats inside 90 ms read as one event, not a stutter
  try {
   Vibrator v=vibrator(p); if(v==null) { result[p]="UNSUPPORTED: no accessible controller vibrator"; return; }
   long[] timings; int[] amplitudes;
   if(v.hasAmplitudeControl()) { timings=HapticPatterns.timings(event); amplitudes=HapticPatterns.scaledAmplitudes(event,scale); }
   else { timings=HapticPatterns.scaledTimings(event,scale); amplitudes=HapticPatterns.amplitudes(event);
    for(int i=0;i<amplitudes.length;i++) if(amplitudes[i]>0) amplitudes[i]=VibrationEffect.DEFAULT_AMPLITUDE; }
   v.cancel(); v.vibrate(VibrationEffect.createWaveform(timings,amplitudes,-1));
   lastEvent[p]=event; lastPlayMs[p]=nowMs;
   if(event==Event.GroundSlam) slamUntil[p]=nowMs+260;
   result[p]="UNVERIFIED: request accepted; confirm physical output";
  } catch(RuntimeException e) { result[p]="UNVERIFIED: "+e.getClass().getSimpleName(); }
 }
 public void stop(int p) { if(p<0 || p>=Assignments.LIMIT) return; slamUntil[p]=0; lastEvent[p]=null; try { Vibrator v=vibrator(p); if(v!=null) v.cancel(); } catch(RuntimeException ignored) { result[p]="UNVERIFIED: cancellation failed"; } }
 public void stopAll() { for(int i=0;i<Assignments.LIMIT;i++) stop(i); }
}
