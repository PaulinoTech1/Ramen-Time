package com.ramentime.game.controllers;

/** Checks for the pause-screen controller battery line (ControllerBatteryText). */
public final class ControllerBatteryChecks {
 private static int checks;
 private static void check(boolean ok,String what) { ++checks; if(!ok) throw new AssertionError(what); }
 public static void main(String[] args) {
  check(ControllerBatteryText.percent(0.8f)==80,"capacity 0.8 is 80%");
  check(ControllerBatteryText.percent(0.004f)==0,"tiny capacity rounds to 0%");
  check(ControllerBatteryText.percent(1.2f)==100,"capacity clamps at 100%");
  check(ControllerBatteryText.percent(Float.NaN)==-1,"NaN capacity is unknown");
  check(ControllerBatteryText.percent(-1f)==-1,"negative capacity is unknown");

  check(ControllerBatteryText.padName(0x054c,0x0ce6,"Wireless Controller").equals("DualSense"),"DualSense by USB ids");
  check(ControllerBatteryText.padName(0x054c,0x0df2,"Wireless Controller").equals("DualSense Edge"),"DualSense Edge by USB ids");
  check(ControllerBatteryText.padName(0x045e,0x0b13,"Xbox Wireless Controller").equals("Xbox Wireless Con…"),"other pads use a cut device name");
  check(ControllerBatteryText.padName(0x1234,0x5678,"  ").equals("Controller"),"blank name falls back");
  check(ControllerBatteryText.padName(0x1234,0x5678,null).equals("Controller"),"null name falls back");

  int D=ControllerBatteryText.STATUS_DISCHARGING,C=ControllerBatteryText.STATUS_CHARGING,F=ControllerBatteryText.STATUS_FULL,U=ControllerBatteryText.STATUS_UNKNOWN;
  check(ControllerBatteryText.entry(0,"DualSense",80,D).equals("P1 DualSense 80%"),"plain level");
  check(ControllerBatteryText.entry(1,"DualSense",20,D).equals("P2 DualSense 20% LOW"),"20% is low");
  check(ControllerBatteryText.entry(1,"DualSense",21,D).equals("P2 DualSense 21%"),"21% is not low");
  check(ControllerBatteryText.entry(2,"DualSense",15,C).equals("P3 DualSense 15% (charging)"),"charging is never flagged low");
  check(ControllerBatteryText.entry(0,"DualSense",100,F).equals("P1 DualSense 100% (full)"),"full");
  check(ControllerBatteryText.entry(0,"DualSense",-1,C).equals("P1 DualSense battery (charging)"),"charging with unknown level");
  check(ControllerBatteryText.entry(0,"DualSense",-1,F).equals("P1 DualSense full"),"full with unknown level");
  check(ControllerBatteryText.entry(0,"DualSense",-1,U).isEmpty(),"nothing known: no entry");
  check(ControllerBatteryText.entry(11,"DualSense",50,U).equals("P12 DualSense 50%"),"player 12 numbering");

  check(ControllerBatteryText.line().isEmpty(),"no pads: no line");
  check(ControllerBatteryText.line(null,"","").isEmpty(),"no reporting pads: no line");
  check(ControllerBatteryText.line("P1 DualSense 80%").equals("Controllers: P1 DualSense 80%"),"one pad");
  check(ControllerBatteryText.line("P1 DualSense 80%",null,"P3 DualSense 15% (charging)").equals("Controllers: P1 DualSense 80% | P3 DualSense 15% (charging)"),"gaps skipped, pads joined");
  System.out.println("ControllerBatteryChecks: "+checks+" checks passed");
 }
}
