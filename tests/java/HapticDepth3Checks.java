package com.ramentime.game.controllers;

/** Haptics depth 3 checks: harm variants and edge outcomes break
 * the GroundSlam window, non-finite intensity fails closed, and
 * the DualSense trigger curves stay monotonic and bounded.
 * JVM, no Android. */
public final class HapticDepth3Checks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }

 public static void main(String[] args) {
  // A guarded hit resolves to GuardBlock, not PlayerDamage, so if
  // GuardBlock cannot break the slam window the whole hit is
  // swallowed. Same for the other harm variants that outrank plain
  // damage in resolve(), and for edge outcomes fired exactly once.
  check(HapticRouter.breaksSlam(Feedback.Event.GuardBlock));
  check(HapticRouter.breaksSlam(Feedback.Event.Cluck));
  check(HapticRouter.breaksSlam(Feedback.Event.PhoenixScream));
  check(HapticRouter.breaksSlam(Feedback.Event.PoisonPeck));
  check(HapticRouter.breaksSlam(Feedback.Event.PartyDefeated));
  check(HapticRouter.breaksSlam(Feedback.Event.PhaseChange));
  check(HapticRouter.breaksSlam(Feedback.Event.FireDamage));
  check(HapticRouter.breaksSlam(Feedback.Event.ElectricExplosion));
  check(HapticRouter.breaksSlam(Feedback.Event.PlayerGrabbed));
  check(HapticRouter.breaksSlam(Feedback.Event.DomainExpansion));
  // Routine meanings still wait out the window.
  check(!HapticRouter.breaksSlam(Feedback.Event.EggPickup));
  check(!HapticRouter.breaksSlam(Feedback.Event.EggThrow));
  check(!HapticRouter.breaksSlam(Feedback.Event.EggImpact));
  check(!HapticRouter.breaksSlam(Feedback.Event.Dodge));
  check(!HapticRouter.breaksSlam(Feedback.Event.ChargeReady));
  check(!HapticRouter.breaksSlam(Feedback.Event.PropMove));
  check(!HapticRouter.breaksSlam(Feedback.Event.Cured));
  check(!HapticRouter.breaksSlam(null));

  // Non-finite intensity settings fail closed (silence), never a
  // NaN waveform amplitude.
  check(HapticRouter.scale(Float.NaN,.5f,false)==0f);
  check(HapticRouter.scale(.5f,Float.NaN,false)==0f);
  check(HapticRouter.scale(Float.POSITIVE_INFINITY,.5f,false)==0f);
  check(HapticRouter.scale(.5f,Float.POSITIVE_INFINITY,false)==0f);
  check(HapticRouter.scale(.5f,.5f,false)==.25f);

  // Trigger curves: R2 force is monotonic in charge and bounded;
  // L2 ramp zones stiffen with depth and telegraph beats outrank
  // execute beats, which outrank idle beats.
  int prev=0;
  for(int i=0;i<=100;i++) { int f=TriggerFeelPolicy.rightFeel(true,false,i/100f); check(f>=prev && f<=255); prev=f; }
  check(TriggerFeelPolicy.rightFeel(true,false,Float.NaN)==0);
  for(int lo=1;lo<=8;lo++) for(int hi=lo;hi<=8;hi++) {
   int feel=TriggerFeelPolicy.ramp(lo,hi); int pz=0;
   for(int z=0;z<TriggerFeelPolicy.ZONES;z++) { int zs=TriggerFeelPolicy.zoneStrength(feel,z); check(zs>=pz && zs>=1 && zs<=8); pz=zs; }
  }
  check(TriggerFeelPolicy.leftFeel(true,false,TriggerFeelPolicy.BOSS_TELEGRAPH,0)
      !=TriggerFeelPolicy.leftFeel(true,false,TriggerFeelPolicy.BOSS_EXECUTE,0));
  check(TriggerFeelPolicy.leftFeel(false,false,TriggerFeelPolicy.BOSS_TELEGRAPH,0)==0);
  check(TriggerFeelPolicy.leftFeel(true,true,TriggerFeelPolicy.BOSS_TELEGRAPH,0)==0);
  check(TriggerFeelPolicy.isDualSense(TriggerFeelPolicy.SONY,TriggerFeelPolicy.DUALSENSE));
  check(TriggerFeelPolicy.isDualSense(TriggerFeelPolicy.SONY,TriggerFeelPolicy.DUALSENSE_EDGE));
  check(!TriggerFeelPolicy.isDualSense(0x045e,0x02ea)); // Xbox pad: rumble only, no trigger effect
  System.out.println("HapticDepth3 checks="+checks+" PASS");
 }
}
