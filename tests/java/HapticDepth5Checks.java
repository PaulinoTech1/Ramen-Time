package com.ramentime.game.controllers;

import java.util.EnumSet;

/** Haptics depth 5 checks: corrupt inputs fail closed instead of
 * producing a lying shape or a stuck-stiff trigger. A negative
 * event word (corrupt float snapshot slot cast to int) resolved
 * to GroundSlam, two negative intensity settings multiplied to a
 * positive scale, null events threw in the pattern table, and a
 * corrupt trigger feel (negative, or ramp nibbles outside 1..8)
 * encoded as maximum resistance in every zone. JVM, no Android. */
public final class HapticDepth5Checks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }

 public static void main(String[] args) {
  // Corrupt event words: bits 0..24 are allocated, bit 31 never
  // is, so a negative word is corrupt, not a ground slam. The
  // masked-impact replay must not fire off one either.
  check(HapticRouter.resolve(-1)==null);
  check(HapticRouter.resolve(Integer.MIN_VALUE)==null);
  check(HapticRouter.resolve(-32768)==null);
  check(!HapticRouter.maskedImpact(-1));
  check(HapticRouter.maskedImpactDelayMs(-1)==0);
  // Documented words resolve exactly as before.
  check(HapticRouter.resolve(32768)==Feedback.Event.GroundSlam);
  check(HapticRouter.resolve(1)==Feedback.Event.EggPickup);
  check(HapticRouter.resolve(0)==null);

  // Intensity scale: corrupt negative settings are silence.
  // Two negatives used to multiply back to a positive scale.
  check(HapticRouter.scale(-.5f,-.5f,false)==0f);
  check(HapticRouter.scale(-1f,1f,false)==0f);
  check(HapticRouter.scale(1f,-1f,false)==0f);
  check(HapticRouter.scale(0f,1f,false)==0f);
  check(HapticRouter.scale(.5f,.5f,false)==.25f);
  check(HapticRouter.scale(2f,2f,false)==1f);

  // Null event: silence (empty waveform), never a throw and
  // never the PlayerDamage default shape.
  check(HapticPatterns.timings(null).length==0);
  check(HapticPatterns.amplitudes(null).length==0);
  check(HapticPatterns.durationMs(null)==0);
  check(HapticPatterns.scaledTimings(null,.5f).length==0);
  check(HapticPatterns.scaledAmplitudes(null,.5f).length==0);

  // Trigger feels: only 0..255 continuous and ramps with both
  // strengths in 1..8, hi >= lo, are valid. Everything else is
  // corrupt and encodes as effect off, never maximum stiffness.
  check(TriggerFeelPolicy.validFeel(0));
  check(TriggerFeelPolicy.validFeel(255));
  check(TriggerFeelPolicy.validFeel(TriggerFeelPolicy.ramp(1,8)));
  check(TriggerFeelPolicy.validFeel(TriggerFeelPolicy.ramp(5,8)));
  check(!TriggerFeelPolicy.validFeel(-1));
  check(!TriggerFeelPolicy.validFeel(256));       // ramp lo=0 hi=0
  check(!TriggerFeelPolicy.validFeel(511));       // ramp lo=15 hi=15
  check(!TriggerFeelPolicy.validFeel(0x162));     // hi < lo: lightens with depth
  check(!TriggerFeelPolicy.validFeel(0x129));     // hi=9 past strength max
  check(!TriggerFeelPolicy.validFeel(0x108));     // lo=0
  check(!TriggerFeelPolicy.validFeel(512));
  check(!TriggerFeelPolicy.isRamp(-1));
  check(!TriggerFeelPolicy.isRamp(511));
  check(TriggerFeelPolicy.isRamp(TriggerFeelPolicy.ramp(1,8)));
  for(int z=0;z<TriggerFeelPolicy.ZONES;z++) {
   check(TriggerFeelPolicy.zoneStrength(-1,z)==0);
   check(TriggerFeelPolicy.zoneStrength(511,z)==0);
   check(TriggerFeelPolicy.zoneStrength(0x162,z)==0);
  }
  // Encoded reports: corrupt feels are mode 0 (off) on both
  // transports; valid feels encode as before.
  byte[] usb=TriggerReport.usb(-1,511);
  check(usb[11]==0 && usb[22]==0);
  byte[] usbRamp=TriggerReport.usb(200,TriggerFeelPolicy.ramp(1,8));
  check(usbRamp[11]==1 && (usbRamp[13]&0xff)==200);
  check(usbRamp[22]==0x21);
  byte[] bt=TriggerReport.bluetooth(0,0x162,0x129);
  check(bt[13]==0 && bt[24]==0);
  // Relay round-trip of a corrupt message still encodes off.
  byte[] msg=TriggerReport.relayMessage(-1,511);
  byte[] relayed=TriggerReport.bluetooth(0,TriggerReport.relayRight(msg),TriggerReport.relayLeft(msg));
  check(relayed[13]==0 && relayed[24]==0);

  // Producer census unchanged (depth 4): 31 events, 25
  // reachable, the same 6 dead pending the snapshot decision.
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
  System.out.println("HapticDepth5 checks="+checks+" PASS");
 }
}
