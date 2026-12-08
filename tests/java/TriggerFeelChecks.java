package com.ramentime.game.controllers;

/** DualSense R2/L2 gameplay resistance: R2 depth ramp, L2 forces, report bytes, relay protocol. */
public final class TriggerFeelChecks {
 private static int checks;
 private static void check(boolean ok,String what) { checks++; if(!ok) throw new AssertionError(what); }
 public static void main(String[] args) {
  // R2 depth ramp (owner request 2026-12-08): off outside live fights and while paused.
  check(TriggerFeelPolicy.rightFeel(false,false,0.5f)==0,"no live fight is off");
  check(TriggerFeelPolicy.rightFeel(true,true,0.5f)==0,"paused is off");
  check(TriggerFeelPolicy.rightFeel(false,true,1f)==0,"paused without a fight is off");
  // Idle in a fight: a light ramp, still stiffer at the bottom than the top.
  int idle=TriggerFeelPolicy.rightFeel(true,false,0f);
  check(TriggerFeelPolicy.isRamp(idle),"idle in a fight is a depth ramp");
  check(TriggerFeelPolicy.zoneStrength(idle,0)==TriggerFeelPolicy.IDLE_LO && TriggerFeelPolicy.zoneStrength(idle,9)==TriggerFeelPolicy.IDLE_HI,"idle runs IDLE_LO at the top to IDLE_HI at the bottom");
  check(TriggerFeelPolicy.rightFeel(true,false,Float.NaN)==idle,"NaN charge reads as idle");
  check(TriggerFeelPolicy.rightFeel(true,false,-1f)==idle,"negative charge reads as idle");
  check(TriggerFeelPolicy.rightFeel(true,false,2f)==TriggerFeelPolicy.rightFeel(true,false,1f),"over-full charge is full charge");
  // Charging: resistance increases the more R2 is pushed down, at every charge level,
  // and the whole pull gets heavier as the shot charges.
  java.util.Set<Integer> distinct=new java.util.HashSet<>();
  int lastTop=0;
  for(int i=1;i<=100;i++) {
   float c=i/100f; int f=TriggerFeelPolicy.rightFeel(true,false,c); distinct.add(f);
   check(TriggerFeelPolicy.isRamp(f),"charging is a depth ramp ("+i+"%)");
   for(int z=1;z<TriggerFeelPolicy.ZONES;z++) check(TriggerFeelPolicy.zoneStrength(f,z)>=TriggerFeelPolicy.zoneStrength(f,z-1),"deeper is never lighter ("+i+"%, zone "+z+")");
   int top=TriggerFeelPolicy.zoneStrength(f,0), bottom=TriggerFeelPolicy.zoneStrength(f,9);
   check(bottom==TriggerFeelPolicy.STRENGTH_MAX,"the bottom of a charging pull is the maximum ("+i+"%)");
   check(top<bottom,"the bottom is stiffer than the top ("+i+"%)");
   check(top>=lastTop,"the top never lightens as the charge grows ("+i+"%)");
   for(int z=0;z<TriggerFeelPolicy.ZONES;z++) check(TriggerFeelPolicy.zoneStrength(f,z)>=TriggerFeelPolicy.zoneStrength(idle,z),"charging is never lighter than idle ("+i+"%, zone "+z+")");
   lastTop=top;
  }
  check(TriggerFeelPolicy.zoneStrength(TriggerFeelPolicy.rightFeel(true,false,0.01f),0)==TriggerFeelPolicy.CHARGE_LO_MIN,"a fresh charge starts at CHARGE_LO_MIN at the top");
  check(TriggerFeelPolicy.zoneStrength(TriggerFeelPolicy.rightFeel(true,false,1f),0)==TriggerFeelPolicy.CHARGE_LO_FULL,"full charge is CHARGE_LO_FULL at the top");
  check(distinct.size()<=TriggerFeelPolicy.CHARGE_LO_FULL-TriggerFeelPolicy.CHARGE_LO_MIN+1,"few distinct charging feels keep trigger writes rare ("+distinct.size()+")");
  // Ramp helper: clamps, never inverts, never collides with a continuous force.
  check(TriggerFeelPolicy.ramp(0,99)==TriggerFeelPolicy.ramp(1,8),"ramp strengths clamp to 1..8");
  check(TriggerFeelPolicy.zoneStrength(TriggerFeelPolicy.ramp(6,2),9)==6,"a ramp never gets lighter with depth");
  for(int f=0;f<=255;f++) check(!TriggerFeelPolicy.isRamp(f),"continuous forces are not ramps ("+f+")");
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
  // Mode 0x21 position-feedback bytes. Expected values computed independently
  // (zone i strength s_i, packed (s_i-1)<<3i little-endian; ramp 1..8 is
  // strengths 1,2,3,3,4,5,6,6,7,8).
  byte[] rampUsb=TriggerReport.usb(TriggerFeelPolicy.ramp(1,8),0);
  check(rampUsb.length==48 && rampUsb[1]==12,"ramp USB report keeps both valid flags");
  check((rampUsb[11]&0xff)==0x21,"R2 ramp is mode 0x21");
  check((rampUsb[12]&0xff)==0xFF && (rampUsb[13]&0xff)==0x03,"all 10 zones active (mask 0x3FF, little-endian)");
  check((rampUsb[14]&0xff)==0x88 && (rampUsb[15]&0xff)==0x34 && (rampUsb[16]&0xff)==0xB6 && (rampUsb[17]&0xff)==0x3E,"ramp 1..8 zone strengths pack to 88 34 B6 3E");
  for(int i=18;i<22;i++) check(rampUsb[i]==0,"ramp bytes 7..10 are zero ("+i+")");
  for(int i=22;i<33;i++) check(rampUsb[i]==0,"L2 off beside an R2 ramp ("+i+")");
  byte[] idleUsb=TriggerReport.usb(TriggerFeelPolicy.ramp(1,4),0);
  check((idleUsb[14]&0xff)==0x40 && (idleUsb[15]&0xff)==0x12 && (idleUsb[16]&0xff)==0x49 && (idleUsb[17]&0xff)==0x1B,"ramp 1..4 zone strengths pack to 40 12 49 1B");
  byte[] fullUsb=TriggerReport.usb(TriggerFeelPolicy.ramp(6,8),0);
  check((fullUsb[14]&0xff)==0x6D && (fullUsb[15]&0xff)==0x6D && (fullUsb[16]&0xff)==0xFB && (fullUsb[17]&0xff)==0x3F,"ramp 6..8 zone strengths pack to 6D 6D FB 3F");
  for(int f:new int[]{TriggerFeelPolicy.ramp(1,4),TriggerFeelPolicy.ramp(2,8),TriggerFeelPolicy.ramp(6,8)}) {
   byte[] u=TriggerReport.usb(f,0);
   long packed=(u[14]&0xffL)|((u[15]&0xffL)<<8)|((u[16]&0xffL)<<16)|((u[17]&0xffL)<<24);
   for(int z=0;z<10;z++) check(((packed>>(3*z))&7)+1==TriggerFeelPolicy.zoneStrength(f,z),"zone "+z+" decodes to its strength");
  }
  // The ramp rides the Bluetooth report unchanged, under a valid CRC.
  byte[] rampBt=TriggerReport.bluetooth(3,TriggerFeelPolicy.ramp(1,8),TriggerFeelPolicy.LEFT_IDLE);
  for(int i=0;i<11;i++) check(rampBt[13+i]==rampUsb[11+i],"BT R2 ramp block equals the USB block ("+i+")");
  check(rampBt[24]==1 && (rampBt[26]&0xff)==TriggerFeelPolicy.LEFT_IDLE,"BT L2 stays continuous beside an R2 ramp");
  long rampCrc=TriggerReport.bluetoothCrc(rampBt);
  check(((rampBt[74]&0xffL)|((rampBt[75]&0xffL)<<8)|((rampBt[76]&0xffL)<<16)|((rampBt[77]&0xffL)<<24))==rampCrc,"BT ramp report carries its CRC");
  // Relay protocol 2: 4-byte messages round-trip every feel; new socket name.
  check(TriggerReport.RELAY_MESSAGE_LENGTH==4 && TriggerReport.relayMessage(0,0).length==4,"relay messages are 4 bytes");
  check(TriggerReport.RELAY_SOCKET.equals("ramen_dualsense_triggers_v2"),"protocol 2 uses its own socket, not the 2-byte one");
  int[] feels={0,1,TriggerFeelPolicy.LEFT_IDLE,255,TriggerFeelPolicy.ramp(1,4),TriggerFeelPolicy.ramp(1,8),TriggerFeelPolicy.ramp(8,8)};
  for(int r:feels) for(int l:feels) { byte[] m=TriggerReport.relayMessage(r,l); check(TriggerReport.relayRight(m)==r && TriggerReport.relayLeft(m)==l,"relay round trip "+r+"/"+l); }
  System.out.println("TriggerFeelChecks: "+checks+" checks passed");
 }
 /** The USB report body (without its ID) is the Bluetooth common block. */
 private static final int USB_COMMON=47;
 private static byte both2(int i) { return TriggerReport.usb(255,64)[1+i]; }
}
