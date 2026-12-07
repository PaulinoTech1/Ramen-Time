package com.ramentime.game.controllers;

/** USB report ID included at byte 0. No rumble/audio/LED flags are enabled. */
public final class TriggerReport {
 private TriggerReport() {}
 public static byte[] create(boolean left, boolean right, boolean enabled) {
  byte[] report=new byte[48]; report[0]=2;
  report[1]=(byte)((right?4:0)|(left?8:0));
  if(right) effect(report,11,enabled);
  if(left) effect(report,22,enabled);
  return report;
 }
 /** R2 continuous resistance for gameplay (USB output report 2). force 0 turns
  * the effect off; 1..255 resists from the given start position (0 = top of
  * travel). Only the right-trigger valid flag is set, so L2 is untouched. */
 public static byte[] rightResistance(int start,int force) {
  byte[] report=new byte[48]; report[0]=2; report[1]=4;
  int f=Math.max(0,Math.min(255,force));
  if(f==0) return report; // mode 0 at offset 11: effect off
  report[11]=1; report[12]=(byte)Math.max(0,Math.min(255,start)); report[13]=(byte)f;
  return report;
 }
 private static void effect(byte[] report,int offset,boolean enabled) {
  // Legacy continuous resistance mode: start 0x60, low force 0x30.
  // Source: nondebug/dualsense explorer mode 1, start and force parameters.
  report[offset]=(byte)(enabled?1:0);
  if(enabled) { report[offset+1]=0x60; report[offset+2]=0x30; }
 }
}
