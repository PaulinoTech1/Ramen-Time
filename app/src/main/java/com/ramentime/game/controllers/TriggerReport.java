package com.ramentime.game.controllers;

import java.util.zip.CRC32;

/**
 * DualSense output reports carrying adaptive-trigger effects only (no rumble,
 * audio or LED flags). Effects use mode 1, continuous resistance: [mode, start,
 * force]; force 0 sends mode 0 (effect off) for that trigger.
 *
 * USB: report 2, 48 bytes, the report ID at byte 0; R2 block at 11, L2 at 22.
 * Bluetooth: report 0x31, 78 bytes: ID, seq tag, 0x10 tag, then the same
 * 47-byte common block (USB report minus its ID), and a little-endian CRC-32
 * over 0xA2 plus bytes 0..73 at 74..77. Verified by feel on the owner's pad
 * (Pixel 10 Pro XL, 2026-12-07) over both transports.
 */
public final class TriggerReport {
 private TriggerReport() {}
 static final int USB_LENGTH=48, BT_LENGTH=78;
 private static final int RIGHT_FLAG=4, LEFT_FLAG=8, RIGHT_BLOCK=10, LEFT_BLOCK=21; // block offsets inside the common block

 /** Bench report used by TriggerActivity: the low 0x30 force from 0x60. */
 public static byte[] create(boolean left, boolean right, boolean enabled) {
  byte[] report=new byte[USB_LENGTH]; report[0]=2;
  report[1]=(byte)((right?RIGHT_FLAG:0)|(left?LEFT_FLAG:0));
  if(right) effect(report,1+RIGHT_BLOCK,0x60,enabled?0x30:0);
  if(left) effect(report,1+LEFT_BLOCK,0x60,enabled?0x30:0);
  return report;
 }

 /** R2 only over USB (L2 untouched). */
 public static byte[] rightResistance(int start,int force) {
  byte[] report=new byte[USB_LENGTH]; report[0]=2; report[1]=RIGHT_FLAG;
  effect(report,1+RIGHT_BLOCK,start,force);
  return report;
 }

 /** Both triggers over USB, resisting from the top of travel. */
 public static byte[] usb(int rightForce,int leftForce) {
  byte[] report=new byte[USB_LENGTH]; report[0]=2; report[1]=RIGHT_FLAG|LEFT_FLAG;
  effect(report,1+RIGHT_BLOCK,0,rightForce);
  effect(report,1+LEFT_BLOCK,0,leftForce);
  return report;
 }

 /** Both triggers over Bluetooth (report 0x31), resisting from the top of travel. */
 public static byte[] bluetooth(int seq,int rightForce,int leftForce) {
  byte[] report=new byte[BT_LENGTH];
  report[0]=0x31; report[1]=(byte)((seq&15)<<4); report[2]=0x10;
  report[3]=RIGHT_FLAG|LEFT_FLAG;
  effect(report,3+RIGHT_BLOCK,0,rightForce);
  effect(report,3+LEFT_BLOCK,0,leftForce);
  long crc=bluetoothCrc(report);
  for(int i=0;i<4;i++) report[74+i]=(byte)(crc>>(8*i));
  return report;
 }

 /** CRC-32 the pad checks: seed byte 0xA2 (HID DATA|OUTPUT) then bytes 0..73. */
 static long bluetoothCrc(byte[] report) {
  CRC32 crc=new CRC32(); crc.update(0xA2); crc.update(report,0,74); return crc.getValue();
 }

 private static void effect(byte[] report,int offset,int start,int force) {
  int f=Math.max(0,Math.min(255,force));
  if(f==0) { report[offset]=0; report[offset+1]=0; report[offset+2]=0; return; } // mode 0: off
  report[offset]=1; report[offset+1]=(byte)Math.max(0,Math.min(255,start)); report[offset+2]=(byte)f;
 }
}
