package com.ramentime.game.controllers;

import java.util.zip.CRC32;

/**
 * DualSense output reports carrying adaptive-trigger effects only (no rumble,
 * audio or LED flags). Each trigger takes a TriggerFeelPolicy feel:
 *  - 0: mode 0, effect off;
 *  - 1..255: mode 1, continuous resistance [mode, start, force];
 *  - a ramp: mode 0x21, position feedback over 10 zones of travel. Bytes 1..2
 *    are the active-zone mask (little-endian, bit 0 = top of travel); bytes
 *    3..6 pack each zone's strength minus 1 in 3 bits (zone i at bit 3*i,
 *    little-endian); bytes 7..10 are zero. The pad stiffens the trigger by
 *    position on its own.
 *
 * USB: report 2, 48 bytes, the report ID at byte 0; R2 block at 11, L2 at 22.
 * Bluetooth: report 0x31, 78 bytes: ID, seq tag, 0x10 tag, then the same
 * 47-byte common block (USB report minus its ID), and a little-endian CRC-32
 * over 0xA2 plus bytes 0..73 at 74..77. Mode 1 verified by feel on the owner's
 * pad (Pixel 10 Pro XL, 2026-12-07) over both transports.
 */
public final class TriggerReport {
 private TriggerReport() {}
 static final int USB_LENGTH=48, BT_LENGTH=78, EFFECT_LENGTH=11, MODE_POSITION=0x21;
 private static final int RIGHT_FLAG=4, LEFT_FLAG=8, RIGHT_BLOCK=10, LEFT_BLOCK=21; // block offsets inside the common block

 /** Bench report used by TriggerActivity: the low 0x30 force from 0x60. */
 public static byte[] create(boolean left, boolean right, boolean enabled) {
  byte[] report=new byte[USB_LENGTH]; report[0]=2;
  report[1]=(byte)((right?RIGHT_FLAG:0)|(left?LEFT_FLAG:0));
  if(right) continuous(report,1+RIGHT_BLOCK,0x60,enabled?0x30:0);
  if(left) continuous(report,1+LEFT_BLOCK,0x60,enabled?0x30:0);
  return report;
 }

 /** R2 only over USB (L2 untouched). */
 public static byte[] rightResistance(int start,int force) {
  byte[] report=new byte[USB_LENGTH]; report[0]=2; report[1]=RIGHT_FLAG;
  continuous(report,1+RIGHT_BLOCK,start,force);
  return report;
 }

 /** Both triggers over USB; each argument is a TriggerFeelPolicy feel. */
 public static byte[] usb(int rightFeel,int leftFeel) {
  byte[] report=new byte[USB_LENGTH]; report[0]=2; report[1]=RIGHT_FLAG|LEFT_FLAG;
  effect(report,1+RIGHT_BLOCK,rightFeel);
  effect(report,1+LEFT_BLOCK,leftFeel);
  return report;
 }

 /** Both triggers over Bluetooth (report 0x31); each argument is a TriggerFeelPolicy feel. */
 public static byte[] bluetooth(int seq,int rightFeel,int leftFeel) {
  byte[] report=new byte[BT_LENGTH];
  report[0]=0x31; report[1]=(byte)((seq&15)<<4); report[2]=0x10;
  report[3]=RIGHT_FLAG|LEFT_FLAG;
  effect(report,3+RIGHT_BLOCK,rightFeel);
  effect(report,3+LEFT_BLOCK,leftFeel);
  long crc=bluetoothCrc(report);
  for(int i=0;i<4;i++) report[74+i]=(byte)(crc>>(8*i));
  return report;
 }

 /** Game-to-relay protocol (BtTriggerLink to BtTriggerRelay). Protocol 2
  * (2026-12-08) carries depth-ramp feels; the socket name and the Shizuku
  * service version follow it, so a relay left running from an older install is
  * never handed messages it would misread. A message is 4 bytes: [right feel
  * high, right feel low, left feel high, left feel low]; feels are 0..0x1FF.
  *
  * Transport: TCP on 127.0.0.1:RELAY_PORT. An abstract Unix socket owned by the
  * shell domain is refused to apps by SELinux (avc denied connectto
  * untrusted_app -> shell, Pixel 10 Pro XL 2026-12-08), so loopback TCP is
  * used; the relay checks the caller's uid through /proc/net/tcp{,6}. */
 static final int RELAY_PROTOCOL=2, RELAY_MESSAGE_LENGTH=4, RELAY_PORT=47231;

 /** The uid owning the client end of a loopback TCP connection to serverPort
  * from clientPort, read from /proc/net/tcp or tcp6 text; -1 if absent. */
 static int loopbackClientUid(String procNet,int clientPort,int serverPort) {
  if(procNet==null) return -1;
  for(String line:procNet.split("\n")) {
   String[] f=line.trim().split("\\s+");
   if(f.length<8 || !f[0].endsWith(":")) continue;
   int local=port(f[1]), remote=port(f[2]);
   if(local==clientPort && remote==serverPort) { try { return Integer.parseInt(f[7]); } catch(NumberFormatException e) { return -1; } }
  }
  return -1;
 }
 private static int port(String addressColonPort) {
  int c=addressColonPort.lastIndexOf(':');
  if(c<0) return -1;
  try { return Integer.parseInt(addressColonPort.substring(c+1),16); } catch(NumberFormatException e) { return -1; }
 }
 static byte[] relayMessage(int rightFeel,int leftFeel) { return new byte[]{(byte)((rightFeel>>8)&1),(byte)rightFeel,(byte)((leftFeel>>8)&1),(byte)leftFeel}; }
 static int relayRight(byte[] m) { return ((m[0]&1)<<8)|(m[1]&0xff); }
 static int relayLeft(byte[] m) { return ((m[2]&1)<<8)|(m[3]&0xff); }

 /** CRC-32 the pad checks: seed byte 0xA2 (HID DATA|OUTPUT) then bytes 0..73. */
 static long bluetoothCrc(byte[] report) {
  CRC32 crc=new CRC32(); crc.update(0xA2); crc.update(report,0,74); return crc.getValue();
 }

 /** Writes one 11-byte trigger effect block for a feel. A
  * corrupt feel (haptics depth 5) encodes as effect off,
  * never as maximum resistance. */
 private static void effect(byte[] report,int offset,int feel) {
  if(!TriggerFeelPolicy.validFeel(feel)) { continuous(report,offset,0,0); return; }
  if(TriggerFeelPolicy.isRamp(feel)) positionRamp(report,offset,feel&0x1FF); // corrupt high bits never widen the ramp
  else continuous(report,offset,0,feel);
 }

 /** Mode 0x21: every zone active, zone i at its ramp strength (1..8 stored as 0..7). */
 private static void positionRamp(byte[] report,int offset,int feel) {
  int active=0; long strengths=0;
  for(int zone=0;zone<TriggerFeelPolicy.ZONES;zone++) {
   active|=1<<zone;
   strengths|=(long)((TriggerFeelPolicy.zoneStrength(feel,zone)-1)&7)<<(3*zone);
  }
  report[offset]=(byte)MODE_POSITION;
  report[offset+1]=(byte)active; report[offset+2]=(byte)(active>>8);
  for(int i=0;i<4;i++) report[offset+3+i]=(byte)(strengths>>(8*i));
  for(int i=7;i<EFFECT_LENGTH;i++) report[offset+i]=0;
 }

 private static void continuous(byte[] report,int offset,int start,int force) {
  int f=Math.max(0,Math.min(255,force));
  if(f==0) { report[offset]=0; report[offset+1]=0; report[offset+2]=0; return; } // mode 0: off
  report[offset]=1; report[offset+1]=(byte)Math.max(0,Math.min(255,start)); report[offset+2]=(byte)f;
 }
}
