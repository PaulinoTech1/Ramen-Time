package com.ramentime.game.controllers;

/**
 * DualSense trigger feel for fights. Pure functions of fight state, unit-checked
 * off device.
 *
 * A trigger "feel" is one int:
 *  - 0: effect off;
 *  - 1..255: continuous resistance at that force from the top of travel (mode 1);
 *  - RAMP|(lo<<4)|hi: depth ramp (mode 0x21, 10 position zones), resistance
 *    rising from strength lo (1..8) at the top of travel to hi (1..8) at the
 *    bottom. The pad applies it by trigger position itself, so the deeper the
 *    pull the stiffer it gets, with no round trip through the game.
 *
 * Owner feel pass 2026-12-08 (on the pad, USB):
 *  - R2 builds with the THROW CHARGE: slack until a charge starts, then a
 *    uniform force that climbs with the charge, CHARGE_START at the first
 *    tick to MAX at full charge ("I want the feeling of that resistance
 *    increase with the charge of the throw"; a stiff R2 "the whole time" was
 *    rejected). Quantized to 8 levels per 64 to keep writes rare.
 *  - L2 builds with DEPTH: a depth ramp light at the top to the maximum at the
 *    bottom ("the L2 trigger should increase resistance as you push down").
 *    The boss warning stays: the ramp starts heavier while the boss telegraphs
 *    (and less so while the attack executes), still rising to the maximum.
 *    It also pulses while held (see leftFeel).
 *  - No live fight, or paused: both off, so menus and the world feel normal.
 */
final class TriggerFeelPolicy {
 private TriggerFeelPolicy() {}
 static final int MAX=0xFF, RAMP=0x100, ZONES=10, STRENGTH_MAX=8;
 static final int SONY=0x054c, DUALSENSE=0x0ce6, DUALSENSE_EDGE=0x0df2;
 /** USB/Bluetooth identity of a DualSense or DualSense Edge. */
 static boolean isDualSense(int vendor,int product) { return vendor==SONY && (product==DUALSENSE || product==DUALSENSE_EDGE); }

 /** A depth ramp from strength lo at the top to hi at the bottom (each clamped to 1..8, hi >= lo). */
 static int ramp(int lo,int hi) {
  int l=Math.max(1,Math.min(STRENGTH_MAX,lo)), h=Math.max(l,Math.min(STRENGTH_MAX,hi));
  return RAMP|(l<<4)|h;
 }
 /** True only for a well-formed depth ramp: RAMP bit set and
  * both strengths in 1..8 with hi >= lo. Haptics depth 5: a
  * corrupt feel (negative, nibbles past 8, hi < lo) used to
  * read as a ramp and encode as maximum stiffness in every
  * zone; it is not a ramp and encodes as effect off. */
 static boolean isRamp(int feel) {
  if((feel&RAMP)==0 || feel<0 || feel>0x1FF) return false;
  int lo=(feel>>4)&15, hi=feel&15;
  return lo>=1 && hi<=STRENGTH_MAX && hi>=lo;
 }
 /** A feel the pad may be handed: 0..255 continuous, or a
  * well-formed ramp. Anything else is corrupt. */
 static boolean validFeel(int feel) { return (feel>=0 && feel<=MAX) || isRamp(feel); }
 /** Strength 1..8 of zone 0 (top of travel) to 9 (bottom) of a ramp feel. */
 static int zoneStrength(int feel,int zone) {
  if(!isRamp(feel)) return 0;
  // Corrupt ramp nibbles clamp like ramp() (controller depth 5): an empty
  // ramp read strength 0, which the report encoded as (0-1)&7 = maximum.
  int lo=Math.max(1,Math.min(STRENGTH_MAX,(feel>>4)&15)), hi=Math.max(lo,Math.min(STRENGTH_MAX,feel&15)), z=Math.max(0,Math.min(ZONES-1,zone));
  return lo+Math.round((hi-lo)*z/(float)(ZONES-1));
 }

 /** L2: depth ramp in fights that PULSES while held (owner 2026-12-08: "have
  * the L2 button pulse while it is held down"). Each pulse period opens with a
  * beat (the full ramp, its top rising with the boss threat) and rests on a
  * softer ramp (LEFT_SOFT_HI at the bottom); both still stiffen with depth.
  * Resistance is felt only while L2 is pressed, so the beat is felt exactly
  * while it is held. Pulses quicken while the boss telegraphs.
  * bossState is snapshot slot 122 (BossState: Approach 0, Telegraph 1, Execute 2, ...);
  * nowMs is a monotonic clock (SystemClock.uptimeMillis). */
 static final int LEFT_IDLE_LO=1, LEFT_EXECUTE_LO=3, LEFT_TELEGRAPH_LO=5, LEFT_SOFT_HI=3, BOSS_TELEGRAPH=1, BOSS_EXECUTE=2;
 static final int PULSE_PERIOD_MS=360, PULSE_BEAT_MS=140, TELEGRAPH_PERIOD_MS=200, TELEGRAPH_BEAT_MS=90;
 static int leftFeel(boolean liveFight,boolean paused,int bossState,long nowMs) {
  if(!liveFight || paused) return 0;
  boolean telegraph=bossState==BOSS_TELEGRAPH;
  int period=telegraph?TELEGRAPH_PERIOD_MS:PULSE_PERIOD_MS, beat=telegraph?TELEGRAPH_BEAT_MS:PULSE_BEAT_MS;
  if(Math.floorMod(nowMs,(long)period)>=beat) return ramp(1,LEFT_SOFT_HI); // rest between beats
  if(telegraph) return ramp(LEFT_TELEGRAPH_LO,STRENGTH_MAX);
  if(bossState==BOSS_EXECUTE) return ramp(LEFT_EXECUTE_LO,STRENGTH_MAX);
  return ramp(LEFT_IDLE_LO,STRENGTH_MAX);
 }

 /** R2: slack until the DualSense player's throw charge (snapshot slot p*10+6,
  * 0..1) starts, then a force climbing with the charge to MAX at full charge. */
 static final int CHARGE_START=0x20;
 static int rightFeel(boolean liveFight,boolean paused,float charge) {
  if(!liveFight || paused || !(charge>0f)) return 0;
  if(charge>=1f) return MAX;
  int f=CHARGE_START+Math.round(charge*(MAX-CHARGE_START));
  return Math.max(CHARGE_START,Math.min(MAX,(f/8)*8));
 }
}
