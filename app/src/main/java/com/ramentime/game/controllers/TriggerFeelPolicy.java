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
 * R2 throw charge (owner request 2026-12-08: "the charge shot with R2 should
 * increase in resistance the more it is pushed down"):
 *  - no live fight, or paused: off, so menus and the world feel normal;
 *  - live fight, not charging: a light ramp (IDLE_LO..IDLE_HI);
 *  - charging: the bottom of travel is always the maximum (8) and the top
 *    rises with the charge, CHARGE_LO_MIN at the start to CHARGE_LO_FULL at
 *    full charge, so every press stiffens with depth and the whole pull gets
 *    heavier as the shot charges. Few distinct values, so writes stay rare.
 */
final class TriggerFeelPolicy {
 private TriggerFeelPolicy() {}
 static final int MAX=0xFF, RAMP=0x100, ZONES=10, STRENGTH_MAX=8;
 static final int IDLE_LO=1, IDLE_HI=4, CHARGE_LO_MIN=2, CHARGE_LO_FULL=6;
 static final int SONY=0x054c, DUALSENSE=0x0ce6, DUALSENSE_EDGE=0x0df2;
 /** USB/Bluetooth identity of a DualSense or DualSense Edge. */
 static boolean isDualSense(int vendor,int product) { return vendor==SONY && (product==DUALSENSE || product==DUALSENSE_EDGE); }

 /** A depth ramp from strength lo at the top to hi at the bottom (each clamped to 1..8, hi >= lo). */
 static int ramp(int lo,int hi) {
  int l=Math.max(1,Math.min(STRENGTH_MAX,lo)), h=Math.max(l,Math.min(STRENGTH_MAX,hi));
  return RAMP|(l<<4)|h;
 }
 static boolean isRamp(int feel) { return (feel&RAMP)!=0; }
 /** Strength 1..8 of zone 0 (top of travel) to 9 (bottom) of a ramp feel. */
 static int zoneStrength(int feel,int zone) {
  int lo=(feel>>4)&15, hi=feel&15, z=Math.max(0,Math.min(ZONES-1,zone));
  return lo+Math.round((hi-lo)*z/(float)(ZONES-1));
 }

 /** L2 "incoming attack" feel: a firm brace in fights, maximum while the boss
  * telegraphs, heavy while the attack executes. bossState is snapshot slot 122
  * (BossState: Approach 0, Telegraph 1, Execute 2, ...). */
 static final int LEFT_IDLE=0x40, LEFT_EXECUTE=0xB0, BOSS_TELEGRAPH=1, BOSS_EXECUTE=2;
 static int leftForce(boolean liveFight,boolean paused,int bossState) {
  if(!liveFight || paused) return 0;
  if(bossState==BOSS_TELEGRAPH) return MAX;
  if(bossState==BOSS_EXECUTE) return LEFT_EXECUTE;
  return LEFT_IDLE;
 }

 /** R2 feel from the DualSense player's throw charge (snapshot slot p*10+6, 0..1). */
 static int rightFeel(boolean liveFight,boolean paused,float charge) {
  if(!liveFight || paused) return 0;
  if(!(charge>0f)) return ramp(IDLE_LO,IDLE_HI);
  float c=Math.min(1f,charge);
  int lo=CHARGE_LO_MIN+(int)Math.floor(c*(CHARGE_LO_FULL-CHARGE_LO_MIN));
  return ramp(lo,STRENGTH_MAX);
 }
}
