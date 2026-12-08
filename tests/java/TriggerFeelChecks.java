package com.ramentime.game.controllers;

/** DualSense R2/L2 gameplay resistance: R2 depth ramp, L2 forces, report bytes, relay protocol. */
public final class TriggerFeelChecks {
 private static int checks;
 private static void check(boolean ok,String what) { checks++; if(!ok) throw new AssertionError(what); }
 public static void main(String[] args) {
  // R2 builds with the throw charge (owner feel pass 2026-12-08): slack until a
  // charge starts, then a uniform force climbing to the maximum at full charge.
  check(TriggerFeelPolicy.rightFeel(false,false,0.5f)==0,"no live fight is off");
  check(TriggerFeelPolicy.rightFeel(true,true,0.5f)==0,"paused is off");
  check(TriggerFeelPolicy.rightFeel(false,true,1f)==0,"paused without a fight is off");
  check(TriggerFeelPolicy.rightFeel(true,false,0f)==0,"not charging is slack, not stiff the whole time");
  check(TriggerFeelPolicy.rightFeel(true,false,Float.NaN)==0,"NaN charge reads as not charging");
  check(TriggerFeelPolicy.rightFeel(true,false,-1f)==0,"negative charge reads as not charging");
  check(TriggerFeelPolicy.rightFeel(true,false,0.001f)==TriggerFeelPolicy.CHARGE_START,"a fresh charge starts light, at CHARGE_START");
  check(TriggerFeelPolicy.CHARGE_START<=0x30,"the charge starts no firmer than the 0x30 bench feel");
  check(TriggerFeelPolicy.rightFeel(true,false,1f)==255,"full charge is the maximum force");
  check(TriggerFeelPolicy.rightFeel(true,false,2f)==255,"over-full charge stays at the maximum");
  java.util.Set<Integer> distinct=new java.util.HashSet<>();
  int last=0;
  for(int i=1;i<=100;i++) {
   int f=TriggerFeelPolicy.rightFeel(true,false,i/100f); distinct.add(f);
   check(!TriggerFeelPolicy.isRamp(f),"R2 is a uniform force, not a depth ramp ("+i+"%)");
   check(f>=last,"R2 never weakens as the charge grows ("+i+"%)");
   check(f%8==0 || f==255,"forces are quantized to 8 ("+i+"%)");
   last=f;
  }
  check(TriggerFeelPolicy.rightFeel(true,false,0.5f)-TriggerFeelPolicy.rightFeel(true,false,0.01f)>=0x60,"half a charge is clearly heavier than its start");
  check(TriggerFeelPolicy.rightFeel(true,false,0.99f)-TriggerFeelPolicy.rightFeel(true,false,0.5f)>=0x60,"a nearly full charge is clearly heavier than half");
  check(distinct.size()>=20,"the climb has many steps, so it feels continuous ("+distinct.size()+")");
  // L2 builds with depth: a ramp light at the top to the maximum at the bottom,
  // its top heavier while the boss telegraphs or executes.
  check(TriggerFeelPolicy.leftFeel(false,false,1,0L)==0,"L2 is off outside a live fight");
  check(TriggerFeelPolicy.leftFeel(true,true,1,0L)==0,"L2 is off while paused");
  for(int st=0;st<=6;st++) {
   int f=TriggerFeelPolicy.leftFeel(true,false,st,0L);
   check(TriggerFeelPolicy.isRamp(f),"L2 is a depth ramp in fights ("+st+")");
   for(int z=1;z<TriggerFeelPolicy.ZONES;z++) check(TriggerFeelPolicy.zoneStrength(f,z)>=TriggerFeelPolicy.zoneStrength(f,z-1),"L2 never lightens deeper (state "+st+", zone "+z+")");
   check(TriggerFeelPolicy.zoneStrength(f,9)==TriggerFeelPolicy.STRENGTH_MAX,"L2 bottoms out at the maximum ("+st+")");
   check(TriggerFeelPolicy.zoneStrength(f,0)<TriggerFeelPolicy.zoneStrength(f,9),"L2 is stiffer at the bottom than the top ("+st+")");
  }
  int calm=TriggerFeelPolicy.leftFeel(true,false,0,0L), tele=TriggerFeelPolicy.leftFeel(true,false,1,0L), exec=TriggerFeelPolicy.leftFeel(true,false,2,0L);
  check(TriggerFeelPolicy.zoneStrength(calm,0)==1,"calm L2 starts at the lightest strength");
  for(int z=0;z<TriggerFeelPolicy.ZONES;z++) check(TriggerFeelPolicy.zoneStrength(tele,z)>=TriggerFeelPolicy.zoneStrength(exec,z) && TriggerFeelPolicy.zoneStrength(exec,z)>=TriggerFeelPolicy.zoneStrength(calm,z),"telegraph >= execute >= calm at every depth (zone "+z+")");
  check(TriggerFeelPolicy.zoneStrength(tele,0)>TriggerFeelPolicy.zoneStrength(calm,0)+2,"a telegraph is clearly heavier at the top");
  for(int st=3;st<=6;st++) check(TriggerFeelPolicy.leftFeel(true,false,st,0L)==calm,"other boss states are calm ("+st+")");
  // L2 pulses while held: a beat (the ramp above) then a softer rest, repeating;
  // both phases still stiffen with depth, and pulses quicken on a telegraph.
  for(int st=0;st<=2;st++) {
   int period=st==1?TriggerFeelPolicy.TELEGRAPH_PERIOD_MS:TriggerFeelPolicy.PULSE_PERIOD_MS, beat=st==1?TriggerFeelPolicy.TELEGRAPH_BEAT_MS:TriggerFeelPolicy.PULSE_BEAT_MS;
   int strong=TriggerFeelPolicy.leftFeel(true,false,st,0L), soft=TriggerFeelPolicy.leftFeel(true,false,st,(long)beat);
   check(strong!=soft,"L2 alternates between a beat and a rest ("+st+")");
   check(TriggerFeelPolicy.isRamp(soft),"the rest is still a depth ramp ("+st+")");
   for(int z=1;z<TriggerFeelPolicy.ZONES;z++) check(TriggerFeelPolicy.zoneStrength(soft,z)>=TriggerFeelPolicy.zoneStrength(soft,z-1),"the rest never lightens deeper ("+st+", zone "+z+")");
   check(TriggerFeelPolicy.zoneStrength(soft,0)<TriggerFeelPolicy.zoneStrength(soft,9),"the rest still stiffens with depth ("+st+")");
   for(int z=0;z<TriggerFeelPolicy.ZONES;z++) check(TriggerFeelPolicy.zoneStrength(strong,z)>=TriggerFeelPolicy.zoneStrength(soft,z),"a beat is never lighter than the rest ("+st+", zone "+z+")");
   check(TriggerFeelPolicy.zoneStrength(strong,9)-TriggerFeelPolicy.zoneStrength(soft,9)>=4,"the beat is clearly felt at the bottom ("+st+")");
   int beats=0, prev=-1;
   for(long t=0;t<3L*period;t+=33) { int f=TriggerFeelPolicy.leftFeel(true,false,st,t); if(f==strong && prev!=strong) beats++; prev=f; } // the 33 ms trigger worker
   check(beats==3,"one beat per period at the worker's 33 ms tick ("+st+": "+beats+")");
   check(TriggerFeelPolicy.leftFeel(true,false,st,(long)period)==strong && TriggerFeelPolicy.leftFeel(true,false,st,(long)period+beat-1)==strong && TriggerFeelPolicy.leftFeel(true,false,st,(long)period+beat)==soft,"the beat repeats every period ("+st+")");
   check(beat>=2*33,"every beat spans at least two worker ticks ("+st+")");
  }
  check(TriggerFeelPolicy.TELEGRAPH_PERIOD_MS<TriggerFeelPolicy.PULSE_PERIOD_MS,"pulses quicken on a telegraph");
  check(TriggerFeelPolicy.leftFeel(true,false,0,-1L)==TriggerFeelPolicy.leftFeel(true,false,0,TriggerFeelPolicy.PULSE_PERIOD_MS-1L),"a negative clock wraps like any other time");
  check(TriggerFeelPolicy.leftFeel(true,true,1,0L)==0 && TriggerFeelPolicy.leftFeel(false,false,0,0L)==0,"no pulse when paused or out of a fight");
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
  byte[] rampBt=TriggerReport.bluetooth(3,TriggerFeelPolicy.ramp(1,8),0x40);
  for(int i=0;i<11;i++) check(rampBt[13+i]==rampUsb[11+i],"BT R2 ramp block equals the USB block ("+i+")");
  check(rampBt[24]==1 && (rampBt[26]&0xff)==0x40,"a continuous L2 beside a ramp keeps mode 1");
  long rampCrc=TriggerReport.bluetoothCrc(rampBt);
  check(((rampBt[74]&0xffL)|((rampBt[75]&0xffL)<<8)|((rampBt[76]&0xffL)<<16)|((rampBt[77]&0xffL)<<24))==rampCrc,"BT ramp report carries its CRC");
  // Relay protocol 2: 4-byte messages round-trip every feel; new socket name.
  check(TriggerReport.RELAY_MESSAGE_LENGTH==4 && TriggerReport.relayMessage(0,0).length==4,"relay messages are 4 bytes");
  // Loopback TCP transport (SELinux refuses apps a shell-owned Unix socket):
  // the relay finds the caller's uid from the client end of the connection.
  check(TriggerReport.RELAY_PORT==0xB87F,"relay port 47231 (B87F in /proc/net)");
  String tcp="  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
   +"   0: 00000000:1ED4 00000000:0000 0A 00000000:00000000 00:00000000 00000000 10642        0 3604158 1 0000000000000000 100 0 0 10 0\n"
   +"   1: 0100007F:B87F 0100007F:B3A2 01 00000000:00000000 00:00000000 00000000  2000        0 9000001 1 0000000000000000 20 4 30 10 -1\n"
   +"   2: 0100007F:B3A2 0100007F:B87F 01 00000000:00000000 00:00000000 00000000 10652        0 9000002 1 0000000000000000 20 4 30 10 -1\n";
  check(TriggerReport.loopbackClientUid(tcp,0xB3A2,TriggerReport.RELAY_PORT)==10652,"the client end's uid, not the relay's own end (2000)");
  check(TriggerReport.loopbackClientUid(tcp,0xB3A3,TriggerReport.RELAY_PORT)==-1,"an unknown client port is -1");
  check(TriggerReport.loopbackClientUid(tcp,0x1ED4,0)==10642,"listening rows parse too");
  String tcp6="  sl  local_address                         remote_address                        st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
   +"   0: 0000000000000000FFFF00000100007F:C001 0000000000000000FFFF00000100007F:B87F 01 00000000:00000000 00:00000000 00000000 10652        0 9000003 1 0000000000000000 20 4 30 10 -1\n";
  check(TriggerReport.loopbackClientUid(tcp6,0xC001,TriggerReport.RELAY_PORT)==10652,"IPv4-mapped tcp6 rows parse");
  check(TriggerReport.loopbackClientUid(null,1,2)==-1 && TriggerReport.loopbackClientUid("",1,2)==-1 && TriggerReport.loopbackClientUid("garbage\n1: x y\n",1,2)==-1,"empty or malformed tables are -1");
  int[] feels={0,1,0x40,255,TriggerFeelPolicy.ramp(1,4),TriggerFeelPolicy.ramp(1,8),TriggerFeelPolicy.ramp(8,8)};
  for(int r:feels) for(int l:feels) { byte[] m=TriggerReport.relayMessage(r,l); check(TriggerReport.relayRight(m)==r && TriggerReport.relayLeft(m)==l,"relay round trip "+r+"/"+l); }
  System.out.println("TriggerFeelChecks: "+checks+" checks passed");
 }
 /** The USB report body (without its ID) is the Bluetooth common block. */
 private static final int USB_COMMON=47;
 private static byte both2(int i) { return TriggerReport.usb(255,64)[1+i]; }
}
