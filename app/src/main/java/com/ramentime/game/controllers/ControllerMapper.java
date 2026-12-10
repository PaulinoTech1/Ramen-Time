package com.ramentime.game.controllers;

import java.util.*;

/** Axis normalization (Stage C), Android-free. Input: the raw axis values
 * from one MotionEvent plus the device's MotionRange descriptors, the
 * resolving MappingProfile, and the global dead zone. Output: the
 * logical NormalizedGamepad. No Paddleboat; no device-specific tables.
 *
 * Fallbacks are PRESENCE-based and deterministic (no dynamic switching
 * mid-session): aim prefers Z/RZ, else RX/RY; triggers prefer
 * LTRIGGER/RTRIGGER, else BRAKE/GAS. The choice is fixed per event by
 * which axes the device DECLARES (the ranges map), so a pad that reports
 * both Z and RX always uses Z.
 *
 * Bit-identical rule: with a default profile (neutral 0, no inversion,
 * profile dead zone equal to the global) the stick/trigger math is
 * exactly the pre-Stage-C motion() math. Hats are the one deliberate
 * change: quantized to -1/0/+1 at 0.5 (hats are digital; the old stick
 * path rescaled partial hat values that real hardware never reports). */
public final class ControllerMapper {
 /** A MotionRange descriptor, Android-free. */
 public static final class AxisRange {
  public final float min,max,flat;
  public AxisRange(float min,float max,float flat) { this.min=min; this.max=max; this.flat=flat; }
 }
 private ControllerMapper() {}
 public static NormalizedGamepad map(Map<Integer,Float> raw,Map<Integer,AxisRange> ranges,MappingProfile profile,float globalDeadZone) {
  NormalizedGamepad out=new NormalizedGamepad();
  if(raw==null) raw=Collections.emptyMap();
  if(ranges==null) ranges=Collections.emptyMap();
  if(profile==null) throw new IllegalArgumentException("ControllerMapper.map needs a profile");
  out.stickX=stick(raw,ranges,NormalizedGamepad.AXIS_X,profile,0,globalDeadZone);
  out.stickY=stick(raw,ranges,NormalizedGamepad.AXIS_Y,profile,1,globalDeadZone);
  int ax=pick(ranges,NormalizedGamepad.AXIS_Z,NormalizedGamepad.AXIS_RX);
  int ay=pick(ranges,NormalizedGamepad.AXIS_RZ,NormalizedGamepad.AXIS_RY);
  out.aimXSource=ax; out.aimYSource=ay;
  out.aimX=ax>=0?stick(raw,ranges,ax,profile,2,globalDeadZone):0;
  out.aimY=ay>=0?stick(raw,ranges,ay,profile,3,globalDeadZone):0;
  out.hatX=hat(raw.get(NormalizedGamepad.AXIS_HAT_X));
  out.hatY=hat(raw.get(NormalizedGamepad.AXIS_HAT_Y));
  int tl=pick(ranges,NormalizedGamepad.AXIS_LTRIGGER,NormalizedGamepad.AXIS_BRAKE);
  int tr=pick(ranges,NormalizedGamepad.AXIS_RTRIGGER,NormalizedGamepad.AXIS_GAS);
  out.triggerLSource=tl; out.triggerRSource=tr;
  out.triggerL=tl>=0?trigger(raw,ranges,tl,profile):0;
  out.triggerR=tr>=0?trigger(raw,ranges,tr,profile):0;
  return out;
 }
 private static int pick(Map<Integer,AxisRange> ranges,int primary,int fallback) {
  if(ranges.containsKey(primary)) return primary;
  if(ranges.containsKey(fallback)) return fallback;
  return -1;
 }
 private static float finite(Float v) { return v==null || !Float.isFinite(v)?0:v; }
 private static float boundedDeadZone(float v) { return Float.isFinite(v)?Math.max(0,Math.min(.9f,v)):0; }
 private static float stick(Map<Integer,Float> raw,Map<Integer,AxisRange> ranges,int axis,MappingProfile profile,int cal,float globalDeadZone) {
  AxisRange r=ranges.get(axis);
  if(r==null) return 0;
  float extent=Math.max(Math.abs(r.min),Math.abs(r.max));
  if(!Float.isFinite(extent) || extent<=0) return 0;
  float neutral=Float.isFinite(profile.neutral[cal])?Math.max(-1,Math.min(1,profile.neutral[cal])):0;
  float value=(finite(raw.get(axis))-neutral)/extent;
  float flat=Float.isFinite(r.flat)?Math.max(0,r.flat/extent):0;
  float dz=Math.max(boundedDeadZone(globalDeadZone),Math.max(boundedDeadZone(profile.deadZone),Math.min(.9f,flat)));
  if(Math.abs(value)<=dz) return 0;
  value=Math.copySign((Math.abs(value)-dz)/Math.max(.001f,1-dz),value);
  if(profile.invert[cal]) value=-value;
  return Math.max(-1,Math.min(1,value));
 }
 private static float hat(Float v) {
  float f=finite(v);
  return f>.5f?1:f<-.5f?-1:0;
 }
 private static float trigger(Map<Integer,Float> raw,Map<Integer,AxisRange> ranges,int axis,MappingProfile profile) {
  AxisRange r=ranges.get(axis);
  if(r==null) return 0;
  float range=r.max-r.min;
  if(!Float.isFinite(range) || range<=0 || !Float.isFinite(r.min)) return 0;
  float value=Math.max(0,Math.min(1,(finite(raw.get(axis))-r.min)/range));
  float dz=Float.isFinite(profile.triggerDeadZone)?Math.max(0,Math.min(.5f,profile.triggerDeadZone)):0;
  if(dz<=0) return value;
  if(value<=dz) return 0;
  return Math.max(0,Math.min(1,(value-dz)/Math.max(.001f,1-dz)));
 }
}
