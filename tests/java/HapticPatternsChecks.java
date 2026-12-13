package com.ramentime.game.controllers;

import java.util.*;

/** Haptics depth 2 checks: every Feedback.Event has its own
 * waveform shape (distinct meanings feel distinct), phase-change,
 * cured, and teleport-hit bits resolve to their own events instead
 * of the pickup default, and urgent events break the GroundSlam
 * suppression window. JVM, no Android. */
public final class HapticPatternsChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }

 public static void main(String[] args) {
  // Every event has a pattern: equal-length timings/amplitudes,
  // positive total duration, at least one on-segment, amplitudes
  // in 0..255, and no trailing off-segment.
  Feedback.Event[] events=Feedback.Event.values();
  check(events.length==32); // 29 + GuardBlock/PartyDefeated from the haptics audit union + HungerGrowl
  for(Feedback.Event e:events) {
   long[] t=HapticPatterns.timings(e); int[] a=HapticPatterns.amplitudes(e);
   check(t!=null && a!=null && t.length==a.length && t.length>0);
   long total=0; boolean anyOn=false;
   for(int i=0;i<t.length;i++) { check(t[i]>0); check(a[i]>=0 && a[i]<=255); total+=t[i]; if(a[i]>0) anyOn=true; }
   check(anyOn); check(total<=900);
   check(a[a.length-1]>0);
   // Fresh copies: mutating a returned array cannot poison the table.
   t[0]=9999; a[0]=1;
   check(HapticPatterns.timings(e)[0]!=9999);
  }
  // Pairwise distinct shapes: no two meanings share a waveform.
  for(int i=0;i<events.length;i++) for(int j=i+1;j<events.length;j++) {
   boolean same=Arrays.equals(HapticPatterns.timings(events[i]),HapticPatterns.timings(events[j]))
     && Arrays.equals(HapticPatterns.amplitudes(events[i]),HapticPatterns.amplitudes(events[j]));
   check(!same);
  }
  check(Arrays.equals(HapticPatterns.timings(Feedback.Event.HungerGrowl),new long[]{120,60,40,60,160}));
  // The collisions this pass fixes, named.
  check(!Arrays.equals(HapticPatterns.timings(Feedback.Event.Dodge),HapticPatterns.timings(Feedback.Event.ChargeReady))
     || !Arrays.equals(HapticPatterns.amplitudes(Feedback.Event.Dodge),HapticPatterns.amplitudes(Feedback.Event.ChargeReady)));
  check(!Arrays.equals(HapticPatterns.amplitudes(Feedback.Event.EggThrow),HapticPatterns.amplitudes(Feedback.Event.EggImpact)));
  check(!Arrays.equals(HapticPatterns.timings(Feedback.Event.Revived),HapticPatterns.timings(Feedback.Event.BossDefeated)));
  check(!Arrays.equals(HapticPatterns.timings(Feedback.Event.PlayerDamage),HapticPatterns.timings(Feedback.Event.Cluck)));
  check(!Arrays.equals(HapticPatterns.timings(Feedback.Event.PlayerDamage),HapticPatterns.timings(Feedback.Event.PhoenixScream)));
  check(!Arrays.equals(HapticPatterns.timings(Feedback.Event.PlayerDamage),HapticPatterns.timings(Feedback.Event.PlayerThrown)));
  // Phase-change, cured, teleport-hit resolve to their own events,
  // still the lowest tier: any documented higher bit beats them,
  // and they beat the pickup bit and unknown bits.
  check(HapticRouter.resolve(2048)==Feedback.Event.PhaseChange);
  check(HapticRouter.resolve(16384)==Feedback.Event.Cured);
  check(HapticRouter.resolve(1024)==Feedback.Event.TeleportHit);
  check(HapticRouter.resolve(2048|1)==Feedback.Event.PhaseChange);
  check(HapticRouter.resolve(16384|1)==Feedback.Event.Cured);
  check(HapticRouter.resolve(1024|1)==Feedback.Event.TeleportHit);
  check(HapticRouter.resolve(2048|16384)==Feedback.Event.PhaseChange);
  check(HapticRouter.resolve(16384|1024)==Feedback.Event.Cured);
  check(HapticRouter.resolve(2048|32)==Feedback.Event.PlayerDamage);
  check(HapticRouter.resolve(16384|8)==Feedback.Event.Dodge);
  check(HapticRouter.resolve(1024|16)==Feedback.Event.ChargeReady);
  check(HapticRouter.resolve(2048|65536)==Feedback.Event.PhaseChange);
  check(HapticRouter.resolve(1<<24)==Feedback.Event.GuardBlock); // guard-block bit from the haptics audit union
  check(HapticRouter.resolve(1<<25)==null); // unknown bits fail closed (haptics depth 4)
  // GroundSlam suppression: urgent meanings break through, routine
  // ones wait out the window, a second slam always plays.
  check(HapticRouter.breaksSlam(Feedback.Event.GroundSlam));
  check(HapticRouter.breaksSlam(Feedback.Event.PlayerDamage));
  check(HapticRouter.breaksSlam(Feedback.Event.PlayerThrown));
  check(HapticRouter.breaksSlam(Feedback.Event.Revived));
  check(HapticRouter.breaksSlam(Feedback.Event.BossDefeated));
  check(!HapticRouter.breaksSlam(Feedback.Event.EggPickup));
  check(!HapticRouter.breaksSlam(Feedback.Event.EggThrow));
  check(!HapticRouter.breaksSlam(Feedback.Event.Dodge));
  check(!HapticRouter.breaksSlam(Feedback.Event.ChargeReady));
  check(!HapticRouter.breaksSlam(null));
  System.out.println("HapticPatterns checks="+checks+" PASS");
 }
}
