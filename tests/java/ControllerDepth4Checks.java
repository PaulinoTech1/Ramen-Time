package com.ramentime.game.controllers;
import java.util.*;
public final class ControllerDepth4Checks {
 static int checks;
 static void check(boolean pass,String name){checks++;if(!pass)throw new AssertionError(name+" check "+checks);}
 static final int[] DEFAULTS={96,97,99,100,103,102,104,108,188,105,107};
 public static void main(String[] args){
  // Stored/menu/system/keyboard bindings must not strand actions.
  MappingProfile p=new MappingProfile(DEFAULTS);
  check(!p.bind("Confirm",19)&&p.binding("Confirm")==96,"dpad bind rejected");
  check(!p.bind("Confirm",110)&&p.binding("Confirm")==96,"mode bind rejected");
  check(!p.bind("Confirm",29)&&p.binding("Confirm")==96,"keyboard bind rejected");
  check(!p.bind("Confirm",-1)&&p.binding("Confirm")==96,"negative bind rejected");
  check(!p.bind("Confirm",0)&&p.binding("Confirm")==96,"unbound bind rejected");
  check(p.bind("Confirm",200)&&p.binding("Confirm")==200,"button16-range bind kept");
  MappingProfile stored=MappingProfile.parse("MP1;19,110,29,-4,103,102,104,108,188,105,107;0;0,0,0,0;0,0,0,0;0",DEFAULTS);
  check(stored!=null&&stored.repaired,"invalid stored repaired flag");
  check(stored.binding("Confirm")==96&&stored.binding("Dodge")==97&&stored.binding("Collect")==99&&stored.binding("Soy sauce")==100,"invalid stored repaired to defaults");
  check(new MappingProfile(DEFAULTS).bindingAt(-1)==0&&new MappingProfile(DEFAULTS).bindingAt(11)==0,"bindingAt bounds");
  // Deferred joins fail closed and stay bounded at seat count.
  JoinGate g=new JoinGate();
  check(!g.defer(-1,"id")&&g.pendingCount()==0,"negative defer rejected");
  check(!g.defer(1,null)&&g.pendingCount()==0,"null identity defer rejected");
  check(!g.defer(1,"  ")&&g.pendingCount()==0,"blank identity defer rejected");
  for(int i=0;i<12;i++)check(g.defer(100+i,"id"+i),"defer seat "+i);
  check(!g.defer(999,"overflow")&&g.pendingCount()==12,"defer cap 12");
  check(g.defer(100,"id0-updated")&&g.pendingCount()==12,"defer dedupe at cap");
  // Blank identities never take or reclaim a slot.
  Assignments a=new Assignments();
  check(a.join(7,"  ",true)==-1&&a.slot(7)==-1,"blank join rejected");
  check(a.join(7,"pad",true)==0,"real join");
  a.disconnect(7);
  check(!a.reclaim(0,8,"  ")&&a.devices[0]==-1,"blank reclaim rejected");
  check(a.reservedSlotFor("  ")==-1,"blank reserved lookup");
  // Calibration sample storage bounded; neutral warning follows latest rest sample.
  CalibrationWizard w=new CalibrationWizard(new MappingProfile(DEFAULTS));
  Map<Integer,Float> sample=new HashMap<>();sample.put(0,0f);sample.put(1,0f);
  for(int i=0;i<20000;i++)w.feedAxes(sample);
  try{java.lang.reflect.Field f=CalibrationWizard.class.getDeclaredField("samplesX");f.setAccessible(true);check(((java.util.List<?>)f.get(w)).size()<=4096,"samples bounded");}catch(Exception e){throw new AssertionError(e);}
  check(w.next(),"stick step completes after bounded samples");
  CalibrationWizard w2=new CalibrationWizard(new MappingProfile(DEFAULTS));
  w2.feedAxes(sample);w2.next();w2.feedAxes(sample);w2.next();w2.feedAxes(sample);w2.next();
  while(w2.step()==CalibrationWizard.Step.BUTTONS)w2.skipButton();
  w2.next(); // DPAD -> NEUTRAL
  Map<Integer,Float> off=new HashMap<>();off.put(0,.9f);off.put(1,0f);
  w2.feedAxes(off);check(w2.neutralWarned(),"off-center neutral warns");
  w2.feedAxes(sample);check(!w2.neutralWarned(),"recentered neutral clears warning");
  // Battery text never invents a level.
  check(ControllerBatteryText.percent(Float.POSITIVE_INFINITY)==-1,"infinite capacity unknown");
  check(ControllerBatteryText.entry(0,"Pad",150,3).contains("100%"),"percent clamped");
  check(ControllerBatteryText.entry(12,"Pad",50,3).isEmpty(),"player bounds");
  check(ControllerBatteryText.entry(-1,"Pad",50,3).isEmpty(),"player lower bounds");
  // Trigger zone reads only ramps.
  check(TriggerFeelPolicy.zoneStrength(200,5)==0,"non-ramp zone zero");
  check(TriggerFeelPolicy.zoneStrength(TriggerFeelPolicy.ramp(1,8),9)==8,"ramp bottom zone");
  System.out.println("ControllerDepth4Checks "+checks+" checks");
 }
}
