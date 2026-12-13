package com.ramentime.game.controllers;

/** Android-free waveform table for Feedback events (haptics depth 2).
 * One shape per meaning: before this table lived inline in
 * AndroidFeedback, PlayerDamage, Cluck, PhoenixScream, and
 * PlayerThrown all fell through to one default thump, Dodge equalled
 * ChargeReady, EggThrow equalled EggImpact and TeleportArrival, and
 * Revived equalled BossDefeated, so distinct events felt identical.
 * The checks pin pairwise distinctness over every event, so a future
 * event cannot silently reuse a shape. Amplitudes are pre-scale;
 * AndroidFeedback applies the per-player intensity scale. Feel is
 * UNVERIFIED until felt on a controller; trigger curves are not
 * here and are unchanged. */
public final class HapticPatterns {
 private HapticPatterns() {}

 public static long[] timings(Feedback.Event event) {
  // Haptics depth 5: a null event is silence (empty waveform),
  // never a throw and never the PlayerDamage default shape.
  if(event==null) return new long[0];
  switch(event) {
   case GroundSlam: return new long[]{75,35,150};
   // Living Arena prop moves: one unmistakable shape per prop.
   case PropMove: return new long[]{35};                                            // the grab
   case PropSlam: return new long[]{40,30,220};                                     // stockpot: heave, then the slam
   case PropPin: return new long[]{50,30,50,30,170};                                // awning: rip, rip, crash
   case PropRoll: return new long[]{30,20,30,20,30,20,130};                         // barrel: rumbling roll into the hit
   case PropBlaze: return new long[]{90,30,250};                                    // lantern: the swing, then the burn
   case PropLaunch: return new long[]{50,25,200};                                   // debris: launch and crash
   case PropLanding: return new long[]{130,60,90};                                  // the Chicken's thrown prop lands
   case Dodge: return new long[]{25};                                               // one light blip: you moved
   case ChargeReady: return new long[]{20,30,45};                                   // rising double-tap: full charge
   case EggPickup: return new long[]{25,40,25};                                     // light double-tap
   case EggThrow: return new long[]{60};                                            // the throw leaves the hand
   case EggImpact: return new long[]{45,25,70};                                     // crack, then the splat
   case TeleportArrival: return new long[]{35,45,35,45,70};                         // blink, blink, land
   case HungerGrowl: return new long[]{120,60,40,60,160};                           // a low stomach rumble, soft
   case TeleportHit: return new long[]{40,30,40,30,90};                             // the teleport strike connects
   case ElectricExplosion: return new long[]{50,60,50,60,50};
   case PoisonWarning: return new long[]{60,90,60,90,60};                           // slower triple pulse than the explosion
   case PoisonPeck: return new long[]{90,80,40,100,40};
   case FireDamage: return new long[]{300};
   case PlayerGrabbed: return new long[]{100,100,100};
   case PlayerDamage: return new long[]{140};                                       // the plain hit thump
   case Cluck: return new long[]{60,50,60,50,120};                                  // cluck, cluck, the shove
   case PhoenixScream: return new long[]{200,60,200};                               // two long screams
   case PlayerThrown: return new long[]{80,40,160};                                 // grabbed, then the landing
   case PhaseChange: return new long[]{70,60,70,60,140};                            // the boss changes: rising triple
   case Cured: return new long[]{50,50,90};                                         // soft tap, then relief
   case Revived: return new long[]{90,80,90,80,180};                                // back on your feet
   case BossDefeated: return new long[]{90,70,90,70,90,70,260};                     // the fanfare: longer than a revive
   case GuardBlock: return new long[]{45,30,45};                                // firm double-thunk: the block held
   case PartyDefeated: return new long[]{160,70,220};                            // descending, unlike the rising BossDefeated
   case DomainExpansion: return new long[]{60,250,100,100,100,180};
   default: return new long[]{140};
  }
 }

 public static int[] amplitudes(Feedback.Event event) {
  if(event==null) return new int[0];
  switch(event) {
   case GroundSlam: return new int[]{255,0,200};
   case PropMove: return new int[]{110};
   case PropSlam: return new int[]{150,0,255};
   case PropPin: return new int[]{200,0,200,0,255};
   case PropRoll: return new int[]{110,0,150,0,190,0,255};
   case PropBlaze: return new int[]{240,0,110};
   case PropLaunch: return new int[]{255,0,180};
   case PropLanding: return new int[]{255,0,140};
   case Dodge: return new int[]{70};
   case ChargeReady: return new int[]{60,0,110};
   case EggPickup: return new int[]{70,0,70};
   case EggThrow: return new int[]{130};
   case EggImpact: return new int[]{180,0,120};
   case TeleportArrival: return new int[]{90,0,90,0,150};
   case HungerGrowl: return new int[]{70,0,45,0,85};
   case TeleportHit: return new int[]{220,0,160,0,220};
   case ElectricExplosion: return new int[]{180,0,180,0,180};
   case PoisonWarning: return new int[]{150,0,150,0,150};
   case PoisonPeck: return new int[]{230,0,80,0,80};
   case FireDamage: return new int[]{90};
   case PlayerGrabbed: return new int[]{70,120,180};
   case PlayerDamage: return new int[]{230};
   case Cluck: return new int[]{240,0,240,0,180};
   case PhoenixScream: return new int[]{255,0,200};
   case PlayerThrown: return new int[]{200,0,255};
   case PhaseChange: return new int[]{160,0,190,0,230};
   case Cured: return new int[]{100,0,150};
   case Revived: return new int[]{140,0,180,0,220};
   case BossDefeated: return new int[]{150,0,180,0,210,0,255};
   case GuardBlock: return new int[]{190,0,190};
   case PartyDefeated: return new int[]{170,0,110};
   case DomainExpansion: return new int[]{100,0,80,130,180,255};
   default: return new int[]{230};
  }
 }

 /** Total waveform length in ms; the router protects edge
  * outcomes for this long and delays masked-impact replays by
  * it (haptics depth 4). */
 public static long durationMs(Feedback.Event event) {
  long sum=0; for(long t:timings(event)) sum+=t; return sum;
 }

 private static float clampScale(float scale) {
  if(!Float.isFinite(scale) || scale<=0) return 0f;
  return Math.min(1f,scale);
 }

 /** Timings scaled for fixed-amplitude pads, which cannot scale
  * intensity and so scale duration instead. Every segment
  * scales, pauses included: scaling only the pulses turned a
  * low-intensity Revived into mostly silence and destroyed the
  * shape (haptics depth 4). */
 public static long[] scaledTimings(Feedback.Event event,float scale) {
  float s=clampScale(scale); long[] raw=timings(event); long[] out=new long[raw.length];
  for(int i=0;i<raw.length;i++) out[i]=Math.max(1,Math.round(raw[i]*s));
  return out;
 }

 /** Amplitudes scaled for amplitude-control pads. Pauses stay
  * zero; a zero or non-finite scale is silence (all zero),
  * never a faint buzz. */
 public static int[] scaledAmplitudes(Feedback.Event event,float scale) {
  float s=clampScale(scale); int[] raw=amplitudes(event); int[] out=new int[raw.length];
  for(int i=0;i<raw.length;i++) out[i]=raw[i]>0 && s>0?Math.max(1,Math.round(raw[i]*s)):0;
  return out;
 }
}
