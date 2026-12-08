package com.ramentime.game.controllers;

/** DualSense R2 gameplay resistance: force curve and USB report bytes. */
public final class TriggerFeelChecks {
 private static int checks;
 private static void check(boolean ok,String what) { checks++; if(!ok) throw new AssertionError(what); }
 public static void main(String[] args) {
  // Off outside live fights and while paused.
  check(TriggerFeelPolicy.rightForce(false,false,0.5f)==0,"no live fight is off");
  check(TriggerFeelPolicy.rightForce(true,true,0.5f)==0,"paused is off");
  check(TriggerFeelPolicy.rightForce(false,true,1f)==0,"paused without a fight is off");
  // Loaded baseline, steep exaggerated ramp, max at full charge.
  check(TriggerFeelPolicy.rightForce(true,false,0f)==TriggerFeelPolicy.IDLE,"idle in a fight is the firm baseline");
  check(TriggerFeelPolicy.rightForce(true,false,Float.NaN)==TriggerFeelPolicy.IDLE,"NaN charge reads as idle");
  check(TriggerFeelPolicy.rightForce(true,false,-1f)==TriggerFeelPolicy.IDLE,"negative charge reads as idle");
  check(TriggerFeelPolicy.rightForce(true,false,0.01f)>=TriggerFeelPolicy.CHARGE_MIN-8,"charging jumps straight to a heavy pull");
  check(TriggerFeelPolicy.rightForce(true,false,1f)==255,"full charge is the maximum force");
  check(TriggerFeelPolicy.rightForce(true,false,2f)==255,"over-full charge stays at the maximum");
  int last=0;
  for(int i=1;i<100;i++) { int f=TriggerFeelPolicy.rightForce(true,false,i/100f); check(f>=last,"the ramp never weakens as charge grows ("+i+"%)"); check(f%8==0,"forces are quantized to 8"); check(f>TriggerFeelPolicy.IDLE,"charging is always firmer than idle"); last=f; }
  check(TriggerFeelPolicy.IDLE>0x30,"the baseline is firmer than the 0x30 bench test the owner felt");
  // Report bytes: USB report 2, right-trigger flag only, mode 1 at offset 11.
  byte[] on=TriggerReport.rightResistance(0,200);
  check(on.length==48 && on[0]==2,"48-byte USB output report 2");
  check(on[1]==4,"only the right-trigger valid flag is set");
  check(on[11]==1 && on[12]==0 && (on[13]&0xff)==200,"continuous resistance from the top at force 200");
  for(int i=22;i<33;i++) check(on[i]==0,"L2 effect bytes stay zero");
  byte[] off=TriggerReport.rightResistance(0,0);
  check(off[1]==4 && off[11]==0 && off[13]==0,"force 0 sends effect-off for R2");
  check((TriggerReport.rightResistance(-5,999)[13]&0xff)==255 && TriggerReport.rightResistance(-5,999)[12]==0,"start and force clamp to 0..255");
  check(TriggerFeelPolicy.isDualSense(0x054c,0x0ce6) && TriggerFeelPolicy.isDualSense(0x054c,0x0df2),"DualSense and DualSense Edge are recognized");
  check(!TriggerFeelPolicy.isDualSense(0x054c,0x09cc) && !TriggerFeelPolicy.isDualSense(0x1234,0x0ce6),"other pads are not");
  // L2 incoming-attack feel.
  check(TriggerFeelPolicy.leftForce(false,false,1)==0,"L2 is off outside a live fight");
  check(TriggerFeelPolicy.leftForce(true,true,1)==0,"L2 is off while paused");
  check(TriggerFeelPolicy.leftForce(true,false,0)==TriggerFeelPolicy.LEFT_IDLE,"L2 braces while the boss approaches");
  check(TriggerFeelPolicy.leftForce(true,false,1)==255,"L2 slams to max on a telegraph");
  check(TriggerFeelPolicy.leftForce(true,false,2)==TriggerFeelPolicy.LEFT_EXECUTE,"L2 stays heavy while the attack executes");
  for(int st=3;st<=6;st++) check(TriggerFeelPolicy.leftForce(true,false,st)==TriggerFeelPolicy.LEFT_IDLE,"other boss states brace ("+st+")");
  check(TriggerFeelPolicy.LEFT_IDLE<TriggerFeelPolicy.LEFT_EXECUTE && TriggerFeelPolicy.LEFT_EXECUTE<255,"telegraph > execute > brace");
  // USB, both triggers.
  byte[] both=TriggerReport.usb(200,100);
  check(both.length==48 && both[0]==2 && both[1]==12,"USB both-trigger report sets both valid flags");
  check(both[11]==1 && both[12]==0 && (both[13]&0xff)==200,"USB R2 block");
  check(both[22]==1 && both[23]==0 && (both[24]&0xff)==100,"USB L2 block");
  byte[] bothOff=TriggerReport.usb(0,0);
  check(bothOff[1]==12 && bothOff[11]==0 && bothOff[22]==0,"USB off turns both effects off");
  // Bluetooth report 0x31 (layout the owner felt on 2026-12-07).
  byte[] bt=TriggerReport.bluetooth(17,255,64);
  check(bt.length==78 && (bt[0]&0xff)==0x31 && (bt[1]&0xff)==0x10 && (bt[2]&0xff)==0x10,"BT header: id 0x31, seq 1 (17 & 15) in the high nibble, tag 0x10");
  check(bt[3]==12,"BT valid_flag0 sets both trigger flags");
  check(bt[13]==1 && bt[14]==0 && (bt[15]&0xff)==255,"BT R2 block at common+10");
  check(bt[24]==1 && bt[25]==0 && (bt[26]&0xff)==64,"BT L2 block at common+21");
  for(int i=0;i<USB_COMMON;i++) check(bt[3+i]==both2(i),"BT common block equals the USB body for the same forces ("+i+")");
  long crc=TriggerReport.bluetoothCrc(bt);
  long stored=(bt[74]&0xffL)|((bt[75]&0xffL)<<8)|((bt[76]&0xffL)<<16)|((bt[77]&0xffL)<<24);
  check(stored==crc,"BT CRC-32 is stored little-endian at 74..77");
  java.util.zip.CRC32 ref=new java.util.zip.CRC32(); ref.update(new byte[]{(byte)0xA2}); ref.update(bt,0,74);
  check(ref.getValue()==crc,"BT CRC seeds with 0xA2 and covers bytes 0..73");
  byte[] bt2=TriggerReport.bluetooth(18,255,64);
  check(bt2[74]!=bt[74] || bt2[75]!=bt[75] || bt2[76]!=bt[76] || bt2[77]!=bt[77],"a new sequence number changes the CRC");
  System.out.println("TriggerFeelChecks: "+checks+" checks passed");
 }
 /** The USB report body (without its ID) is the Bluetooth common block. */
 private static final int USB_COMMON=47;
 private static byte both2(int i) { return TriggerReport.usb(255,64)[1+i]; }
}
