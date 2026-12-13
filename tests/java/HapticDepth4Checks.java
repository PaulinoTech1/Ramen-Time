package com.ramentime.game.controllers;

import java.util.EnumSet;

/** Haptics depth 4 checks: a routine event cannot truncate an
 * urgent waveform already playing, the masked-impact replay waits
 * out the winning event instead of a fixed 150 ms, unknown event
 * bits fail closed instead of feeling like a pickup, fixed-
 * amplitude scaling keeps the waveform shape (pauses scale too),
 * and the producer census pins exactly which events have no bit.
 * JVM, no Android. */
public final class HapticDepth4Checks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }

 public static void main(String[] args) {
  // Temporal priority: AndroidFeedback cancels the playing
  // waveform on every play, so a pickup one frame after the
  // victory fanfare used to cut the fanfare to 16 ms. Edge
  // outcomes are protected for their whole pattern; harm is
  // protected from routine events for the repeat window.
  long fanfare=HapticPatterns.durationMs(Feedback.Event.BossDefeated);
  check(fanfare==740);
  check(!HapticRouter.shouldPlay(Feedback.Event.BossDefeated,1000,Feedback.Event.EggPickup,1016));
  check(!HapticRouter.shouldPlay(Feedback.Event.BossDefeated,1000,Feedback.Event.EggThrow,1000+fanfare-1));
  check(HapticRouter.shouldPlay(Feedback.Event.BossDefeated,1000,Feedback.Event.EggPickup,1000+fanfare));
  check(!HapticRouter.shouldPlay(Feedback.Event.PartyDefeated,1000,Feedback.Event.Dodge,1100));
  check(!HapticRouter.shouldPlay(Feedback.Event.Revived,1000,Feedback.Event.EggPickup,1400));
  check(!HapticRouter.shouldPlay(Feedback.Event.PhaseChange,1000,Feedback.Event.PlayerDamage,1100));
  check(!HapticRouter.shouldPlay(Feedback.Event.BossDefeated,1000,Feedback.Event.PlayerDamage,1100));
  // Harm vs routine: the damage thump keeps its first 90 ms.
  check(!HapticRouter.shouldPlay(Feedback.Event.PlayerDamage,1000,Feedback.Event.EggPickup,1016));
  check(!HapticRouter.shouldPlay(Feedback.Event.PlayerDamage,1000,Feedback.Event.Dodge,1089));
  check(HapticRouter.shouldPlay(Feedback.Event.PlayerDamage,1000,Feedback.Event.Dodge,1090));
  // Equal or higher tier still interrupts at once, and the
  // same-event repeat rule is unchanged.
  check(HapticRouter.shouldPlay(Feedback.Event.EggPickup,1000,Feedback.Event.PlayerDamage,1001));
  check(HapticRouter.shouldPlay(Feedback.Event.PlayerDamage,1000,Feedback.Event.Cluck,1001));
  check(HapticRouter.shouldPlay(Feedback.Event.PlayerDamage,1000,Feedback.Event.BossDefeated,1001));
  check(HapticRouter.shouldPlay(Feedback.Event.EggPickup,1000,Feedback.Event.EggThrow,1001));
  check(!HapticRouter.shouldPlay(Feedback.Event.EggImpact,1000,Feedback.Event.EggImpact,1089));
  check(HapticRouter.shouldPlay(Feedback.Event.BossDefeated,1000,Feedback.Event.BossDefeated,1001));

  // Masked-impact replay delay: the replay lands after the
  // winning waveform ends, not at a fixed 150 ms inside it
  // (where the slam window swallowed it or it truncated the
  // winner). No mask, no delay.
  check(HapticRouter.maskedImpactDelayMs(4)==0);
  check(HapticRouter.maskedImpactDelayMs(0)==0);
  check(HapticRouter.maskedImpactDelayMs(32768|4)==HapticPatterns.durationMs(Feedback.Event.GroundSlam));
  check(HapticRouter.maskedImpactDelayMs(8192|4)==HapticPatterns.durationMs(Feedback.Event.PlayerThrown));
  check(HapticRouter.maskedImpactDelayMs(32|4)==HapticPatterns.durationMs(Feedback.Event.PlayerDamage));
  check(HapticRouter.maskedImpactDelayMs(65536|4)==0); // sound-only cluck never masks

  // Unknown bits fail closed: bit 25 is the first unallocated
  // bit, and an unknown-only word must not feel like a pickup.
  // A documented bit beside an unknown one still resolves.
  check(HapticRouter.resolve(1<<25)==null);
  check(HapticRouter.resolve(65536|(1<<25))==null);
  check(HapticRouter.resolve(1|(1<<25))==Feedback.Event.EggPickup);
  check(HapticRouter.resolve(32|(1<<25))==Feedback.Event.PlayerDamage);
  check(!HapticRouter.maskedImpact(4|(1<<25)));

  // Fixed-amplitude scaling: pauses scale with the pulses, so
  // the shape survives at low intensity instead of becoming
  // mostly silence. Amplitude scaling keeps pauses at zero and
  // a zero/non-finite scale is silence, never a faint buzz.
  long[] t=HapticPatterns.scaledTimings(Feedback.Event.Revived,.25f);
  check(t.length==5 && t[0]==23 && t[1]==20 && t[2]==23 && t[3]==20 && t[4]==45);
  long[] full=HapticPatterns.scaledTimings(Feedback.Event.Revived,1f);
  check(full[0]==90 && full[1]==80 && full[4]==180);
  int[] a=HapticPatterns.scaledAmplitudes(Feedback.Event.Revived,.5f);
  check(a.length==5 && a[0]==70 && a[1]==0 && a[2]==90 && a[3]==0 && a[4]==110);
  int[] silent=HapticPatterns.scaledAmplitudes(Feedback.Event.Revived,0f);
  for(int v:silent) check(v==0);
  int[] nan=HapticPatterns.scaledAmplitudes(Feedback.Event.Revived,Float.NaN);
  for(int v:nan) check(v==0);
  // Every event: timings and amplitudes line up, duration is
  // their sum, and scaled shapes keep segment counts.
  for(Feedback.Event e:Feedback.Event.values()) {
   long[] raw=HapticPatterns.timings(e); int[] amps=HapticPatterns.amplitudes(e);
   check(raw.length==amps.length);
   long sum=0; for(long v:raw) sum+=v;
   check(HapticPatterns.durationMs(e)==sum && sum>0);
   check(HapticPatterns.scaledTimings(e,.5f).length==raw.length);
   check(HapticPatterns.scaledAmplitudes(e,.5f).length==amps.length);
  }

  // Producer census: bits 0..24 are fully allocated and travel
  // to Java as a float snapshot slot, so wiring the six events
  // below needs a snapshot-widening decision from Boss (recorded
  // depth 3, not implemented). Boss/Party defeat arrive on the
  // progress edge, not a bit. This census pins the exact set so
  // a new dead event or a silently wired one is caught.
  EnumSet<Feedback.Event> reachable=EnumSet.noneOf(Feedback.Event.class);
  for(int bit=0;bit<=24;bit++) {
   Feedback.Event e=HapticRouter.resolve(1<<bit);
   if(e!=null) reachable.add(e);
  }
  reachable.add(Feedback.Event.BossDefeated);
  reachable.add(Feedback.Event.PartyDefeated);
  reachable.add(Feedback.Event.HungerGrowl); // delivered by its own takeHungerGrowls mask, not the events float
  EnumSet<Feedback.Event> dead=EnumSet.allOf(Feedback.Event.class);
  dead.removeAll(reachable);
  check(Feedback.Event.values().length==32);
  check(reachable.size()==26);
  check(dead.equals(EnumSet.of(Feedback.Event.ElectricExplosion,Feedback.Event.FireDamage,
   Feedback.Event.TeleportArrival,Feedback.Event.PlayerGrabbed,
   Feedback.Event.PoisonWarning,Feedback.Event.DomainExpansion)));
  // Nothing haptic-only among the wired set: every reachable
  // event is also a breaksSlam harm/edge or a routine action
  // with a visual/audio twin in GameActivity; the census above
  // is the denominator. Trigger curves stay bounded (depth 3
  // pins monotonicity; here the off states).
  check(TriggerFeelPolicy.rightFeel(true,false,0f)==0);
  check(TriggerFeelPolicy.leftFeel(false,false,TriggerFeelPolicy.BOSS_TELEGRAPH,0)==0);
  System.out.println("HapticDepth4 checks="+checks+" PASS");
 }
}
