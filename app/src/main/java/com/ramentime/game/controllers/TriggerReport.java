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
 private static void effect(byte[] report,int offset,boolean enabled) {
  // Legacy continuous resistance mode: start 0x60, low force 0x30.
  // Source: nondebug/dualsense explorer mode 1, start and force parameters.
  report[offset]=(byte)(enabled?1:0);
  if(enabled) { report[offset+1]=0x60; report[offset+2]=0x30; }
 }
}
