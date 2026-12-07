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
  System.out.println("TriggerFeelChecks: "+checks+" checks passed");
 }
}
