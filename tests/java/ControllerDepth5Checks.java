package com.ramentime.game.controllers;
import java.util.*;
public final class ControllerDepth5Checks {
 static int checks;
 static void check(boolean pass,String name){checks++;if(!pass)throw new AssertionError(name+" check "+checks);}
 public static void main(String[] args){
  // Registry seats are slots, not records: a carried-forward stale record
  // duplicating a live slot must not over-count seats and refuse a join.
  ControllerRegistry r=new ControllerRegistry();
  List<DeviceRecord> seen=new ArrayList<>();
  for(int i=0;i<12;i++){DeviceRecord d=new DeviceRecord(100+i,"Pad"+i,1,2,"d"+i);d.slot=i<11?i:0;seen.add(d);} // slot 0 twice, slot 11 free
  r.synchronize(seen);
  check(r.joinedCount()==11,"duplicate slot counts once, got "+r.joinedCount());
  check(new JoinGate().evaluate(999,r,false)==JoinGate.Verdict.ALLOWED,"free seat join allowed");
  // Negative device ids are the disconnected sentinel, never a record.
  ControllerRegistry r2=new ControllerRegistry();
  r2.synchronize(List.of(new DeviceRecord(-1,"Ghost",1,2,"g"),new DeviceRecord(5,"Pad",1,2,"p")));
  check(r2.size()==1&&r2.findByDeviceId(-1)==null,"negative device id not registered");
  r2.noteInput(-1,123);check(r2.findByDeviceId(5).lastInputMillis==0,"negative noteInput no-op");
  // Corrupt trigger feels never become maximum resistance. Haptics
  // depth 5 tightened the clamp to fail closed: a malformed ramp is
  // not a ramp at all (strength 0 in every zone) and encodes as
  // effect off, not as the clamped strength 1.
  check(TriggerFeelPolicy.zoneStrength(0x100,0)==0,"empty ramp is not a ramp");
  check(TriggerFeelPolicy.zoneStrength(0x100,9)==0,"empty ramp reads no strength");
  check(TriggerFeelPolicy.zoneStrength(0x1F0,0)==0,"oversize lo is not a ramp");
  check(TriggerFeelPolicy.zoneStrength(0x108,9)==0,"zero lo is not a ramp");
  check(TriggerFeelPolicy.zoneStrength(TriggerFeelPolicy.ramp(0,9),0)==1,"ramp() still clamps its own inputs");
  byte[] usb=TriggerReport.usb(0x300,0x100);
  check(usb[11]==0&&usb[12]==0&&usb[13]==0,"corrupt ramp encodes effect off, never strength 8");
  check(TriggerReport.relayRight(TriggerReport.relayMessage(0x300,0))==0x100,"relay masks corrupt feel");
  // Normalized axes sanitize and aliases never overwrite canonical axes.
  NormalizedGamepad g=new NormalizedGamepad();
  g.stickX=Float.NaN;g.stickY=2f;g.aimX=.5f;g.aimY=-.25f;g.aimXSource=NormalizedGamepad.AXIS_RZ;
  g.triggerL=.75f;g.triggerR=.1f;g.triggerLSource=NormalizedGamepad.AXIS_RTRIGGER;g.hatX=Float.POSITIVE_INFINITY;
  Map<Integer,Float> m=g.toAxisMap();
  check(m.get(NormalizedGamepad.AXIS_X)==0f,"NaN stick zero");
  check(m.get(NormalizedGamepad.AXIS_Y)==1f,"stick clamped");
  check(m.get(NormalizedGamepad.AXIS_RZ)==-.25f,"aim alias cannot overwrite aimY");
  check(m.get(NormalizedGamepad.AXIS_RTRIGGER)==.1f,"trigger alias cannot overwrite triggerR");
  check(m.get(NormalizedGamepad.AXIS_HAT_X)==0f,"infinite hat zero");
  NormalizedGamepad g2=new NormalizedGamepad();g2.aimX=.5f;g2.aimXSource=NormalizedGamepad.AXIS_RX;g2.triggerR=2f;
  check(g2.toAxisMap().get(NormalizedGamepad.AXIS_RX)==.5f,"valid alias kept");
  check(g2.toAxisMap().get(NormalizedGamepad.AXIS_RTRIGGER)==1f,"trigger clamped");
  // Glyph labels and status wrap fail closed on corrupt text.
  check(PromptLabels.glyphFor("DODGE!",97,"  ").text().equals("○ Button"),"blank glyph label named");
  StringBuilder many=new StringBuilder();for(int i=1;i<=13;i++){if(i>1)many.append(' ');many.append('P').append(i).append(" WAIT");}
  check(PromptLabels.wrapStatus(many.toString()).equals(many.toString()),"13-player status unchanged");
  check(PromptLabels.wrapStatus("P1 WAIT P1 DONE").equals("P1 WAIT P1 DONE"),"duplicate status unchanged");
  check(PromptLabels.wrapStatus("P1 WAIT P2 DONE P3 WAIT P4 DONE P5 WAIT").contains("\n"),"valid status wraps");
  System.out.println("ControllerDepth5Checks "+checks+" checks");
 }
}
