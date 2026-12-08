package com.ramentime.game.controllers;

/**
 * Exaggerated R2 throw-charge feel (owner request 2026-12-07: "make it more
 * exaggerated"). Pure function of fight state and the player's charge
 * (snapshot slot p*10+6, 0..1), so it is unit-checked off device.
 *
 *  - no live fight, or paused: off (0), so menus and the world feel normal;
 *  - live fight, not charging: a firm loaded baseline (IDLE);
 *  - charging: steep ramp from CHARGE_MIN to MAX, resisting from the top of
 *    travel, so the pull is felt from the first millimetre;
 *  - full charge: MAX, the strongest force the effect accepts.
 * Forces are quantized to 8 levels per 64 to keep USB writes rare.
 */
final class TriggerFeelPolicy {
 private TriggerFeelPolicy() {}
 static final int IDLE=0x50, CHARGE_MIN=0x90, MAX=0xFF;
 static final int SONY=0x054c, DUALSENSE=0x0ce6, DUALSENSE_EDGE=0x0df2;
 /** USB/Bluetooth identity of a DualSense or DualSense Edge. */
 static boolean isDualSense(int vendor,int product) { return vendor==SONY && (product==DUALSENSE || product==DUALSENSE_EDGE); }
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
 static int rightForce(boolean liveFight,boolean paused,float charge) {
  if(!liveFight || paused) return 0;
  if(!(charge>0f)) return IDLE;
  if(charge>=1f) return MAX;
  int f=CHARGE_MIN+Math.round(charge*(MAX-CHARGE_MIN));
  return Math.min(MAX,(f/8)*8);
 }
}
