package com.ramentime.game.controllers;

/**
 * Pause-screen controller battery line (owner request, 2026-12-08), e.g.
 *   "Controllers: P1 DualSense 80% | P2 DualSense 15% LOW (charging)"
 * Pure formatting, no Android types, so tests/java can check it. The game
 * reads InputDevice.getBatteryState() (Android 12+) for each assigned player
 * and passes the values here; pads that report no battery are left out, and
 * the line is empty when none report.
 */
final class ControllerBatteryText {
 // android.hardware.BatteryState status codes.
 static final int STATUS_UNKNOWN=1, STATUS_CHARGING=2, STATUS_DISCHARGING=3, STATUS_NOT_CHARGING=4, STATUS_FULL=5;
 static final int LOW_PERCENT=20;
 private ControllerBatteryText() { }

 /** Percent 0..100 from a BatteryState capacity (0..1, NaN when unknown); -1 when unknown. */
 static int percent(float capacity) {
  if(!Float.isFinite(capacity) || capacity<0f) return -1;
  return Math.round(Math.min(1f,capacity)*100f);
 }

 /** Short pad name: the DualSense family by USB ids, else the device name cut to 18 chars. */
 static String padName(int vendor,int product,String deviceName) {
  if(vendor==TriggerFeelPolicy.SONY && product==TriggerFeelPolicy.DUALSENSE_EDGE) return "DualSense Edge";
  if(TriggerFeelPolicy.isDualSense(vendor,product)) return "DualSense";
  String n=deviceName==null?"":deviceName.trim();
  if(n.isEmpty()) return "Controller";
  return n.length()<=18?n:n.substring(0,17)+"…";
 }

 /** One player's entry, or "" when the pad reports neither a level nor a charging state. */
 static String entry(int player,String name,int percent,int status) {
  if(player<0 || player>=12) return "";
  percent=Math.min(100,percent);
  boolean charging=status==STATUS_CHARGING, full=status==STATUS_FULL;
  if(percent<0 && !charging && !full) return "";
  StringBuilder s=new StringBuilder("P").append(player+1).append(' ').append(name).append(' ');
  if(percent>=0) s.append(percent).append('%'); else s.append(full?"full":"battery");
  if(percent>=0 && percent<=LOW_PERCENT && !charging) s.append(" LOW");
  if(charging) s.append(" (charging)"); else if(full && percent>=0) s.append(" (full)");
  return s.toString();
 }

 /** The pause line from per-player entries ("" entries skipped); "" when nothing reports. */
 static String line(String... entries) {
  StringBuilder s=new StringBuilder();
  for(String e:entries) { if(e==null || e.isEmpty()) continue; s.append(s.length()==0?"Controllers: ":" | ").append(e); }
  return s.toString();
 }
}
