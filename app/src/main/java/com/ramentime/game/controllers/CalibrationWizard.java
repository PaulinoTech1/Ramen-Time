package com.ramentime.game.controllers;

import java.util.*;

/** Calibration wizard (Stage D), Android-free, API-level only: no Activity
 * hosts it in Phase E (the UI is a follow-up; the wizard runs outside
 * GameActivity per the Stage A audit). Fed raw axis samples and key codes;
 * the caller drives step transitions with next(). The working profile is
 * a COPY: cancel() discards it and the prior profile is untouched.
 * Overlaps are ALWAYS rejected (no deliberate-override path). Inversion
 * is a profile flag set via API, never auto-detected. The trigger step
 * calibrates the rest floor only; the trigger range comes from the
 * device's MotionRange, and no full-press gate is imposed at API level
 * (the UI layer shows a live meter). The trigger rest floor assumes the
 * standard [0,1] trigger ranges; exotic ranges fail soft to a small or
 * zero dead zone (today's behavior), never to a stuck trigger. The D-pad step is a presence check
 * and stores nothing; the neutral step warns, never fails. */
public final class CalibrationWizard {
 public enum Step { LEFT_STICK,RIGHT_STICK,TRIGGERS,BUTTONS,DPAD,NEUTRAL,DONE }
 private final MappingProfile working;
 private Step step=Step.LEFT_STICK;
 private boolean cancelled=false;
 private String status="";
 private int buttonIndex=0;
 private boolean dpadSeen=false,neutralWarned=false;
 private final ArrayList<Float> samplesX=new ArrayList<>(),samplesY=new ArrayList<>(),samplesAimX=new ArrayList<>(),samplesAimY=new ArrayList<>(),samplesTrigL=new ArrayList<>(),samplesTrigR=new ArrayList<>();
 public CalibrationWizard(MappingProfile start) {
  if(start==null) throw new IllegalArgumentException("CalibrationWizard needs a starting profile");
  working=start.copy();
 }
 public Step step() { return step; }
 public String status() { return status; }
 public boolean dpadSeen() { return dpadSeen; }
 public boolean neutralWarned() { return neutralWarned; }
 /** Feed one raw axis sample (axis id -> raw value). Returns false when
  * the sample was rejected (ambiguity: another stick moving during a
  * stick step). Rejected samples are never accumulated. */
 public boolean feedAxes(Map<Integer,Float> raw) {
  if(cancelled || step==Step.DONE || step==Step.BUTTONS || raw==null) return true;
  float x=finite(raw.get(NormalizedGamepad.AXIS_X)),y=finite(raw.get(NormalizedGamepad.AXIS_Y));
  float ax=finite(raw.get(NormalizedGamepad.AXIS_Z)),ay=finite(raw.get(NormalizedGamepad.AXIS_RZ));
  if(!raw.containsKey(NormalizedGamepad.AXIS_Z)) ax=finite(raw.get(NormalizedGamepad.AXIS_RX));
  if(!raw.containsKey(NormalizedGamepad.AXIS_RZ)) ay=finite(raw.get(NormalizedGamepad.AXIS_RY));
  float tl=triggerRaw(raw,NormalizedGamepad.AXIS_LTRIGGER,NormalizedGamepad.AXIS_BRAKE);
  float tr=triggerRaw(raw,NormalizedGamepad.AXIS_RTRIGGER,NormalizedGamepad.AXIS_GAS);
  float hx=finite(raw.get(NormalizedGamepad.AXIS_HAT_X)),hy=finite(raw.get(NormalizedGamepad.AXIS_HAT_Y));
  if(step==Step.LEFT_STICK && (Math.abs(ax)>.5f || Math.abs(ay)>.5f)) { status="Move one stick at a time"; return false; }
  if(step==Step.RIGHT_STICK && (Math.abs(x)>.5f || Math.abs(y)>.5f)) { status="Move one stick at a time"; return false; }
  // Bounded storage: a step left open under a motion-event stream must
  // not grow without limit; 4096 samples pin mean/deviation far past need.
  if(step==Step.LEFT_STICK) { if(samplesX.size()<4096) { samplesX.add(x); samplesY.add(y); } }
  else if(step==Step.RIGHT_STICK) { if(samplesAimX.size()<4096) { samplesAimX.add(ax); samplesAimY.add(ay); } }
  else if(step==Step.TRIGGERS) { if(samplesTrigL.size()<4096) { samplesTrigL.add(tl); samplesTrigR.add(tr); } }
  else if(step==Step.DPAD) { if(Math.abs(hx)>.5f || Math.abs(hy)>.5f) dpadSeen=true; }
  else if(step==Step.NEUTRAL) { neutralWarned=Math.abs(x)>.3f || Math.abs(y)>.3f || Math.abs(ax)>.3f || Math.abs(ay)>.3f; } // latest rest sample decides; recentering clears the warning
  status="";
  return true;
 }
 private static float finite(Float v) { return v==null || !Float.isFinite(v)?0:v; }
 private static float triggerRaw(Map<Integer,Float> raw,int primary,int fallback) {
  if(raw.containsKey(primary)) return finite(raw.get(primary));
  return finite(raw.get(fallback));
 }
 /** Bind the current button-step action to a key. Overlaps are rejected
  * (returns false, stays on the action). On success advances to the next
  * action; after the last action advances to DPAD. */
 public boolean feedKey(int keyCode) {
  if(cancelled || step!=Step.BUTTONS) return false;
  String action=MappingProfile.ACTIONS[buttonIndex];
  if(!MappingProfile.isBindableKey(keyCode)) { status=keyCode+" cannot be bound (menu/system button). Press a gamepad button for "+action+"."; return false; }
  if(!working.bind(action,keyCode)) { status=keyCode+" is already bound to "+working.actionFor(keyCode); return false; }
  status="";
  buttonIndex++;
  if(buttonIndex>=MappingProfile.ACTIONS.length) step=Step.DPAD;
  return true;
 }
 /** Skip the current button-step action (keeps its working binding). */
 public boolean skipButton() {
  if(cancelled || step!=Step.BUTTONS) return false;
  buttonIndex++;
  if(buttonIndex>=MappingProfile.ACTIONS.length) step=Step.DPAD;
  return true;
 }
 public String currentButtonAction() { return step==Step.BUTTONS?MappingProfile.ACTIONS[buttonIndex]:null; }
 /** Complete the current step. Stick/trigger steps need at least one
  * accepted sample; other steps always advance. Returns false when the
  * step cannot complete yet (stays on the step). */
 public boolean next() {
  if(cancelled || step==Step.DONE || step==Step.BUTTONS) return false;
  if(step==Step.LEFT_STICK) {
   if(samplesX.isEmpty()) { status="No samples yet"; return false; }
   working.neutral[0]=clamp(mean(samplesX),-1,1); working.neutral[1]=clamp(mean(samplesY),-1,1);
   working.deadZone=Math.max(sanitizedDeadZone(),clamp(maxDeviation(samplesX,working.neutral[0],samplesY,working.neutral[1]),.05f,.5f));
   step=Step.RIGHT_STICK;
  } else if(step==Step.RIGHT_STICK) {
   if(samplesAimX.isEmpty()) { status="No samples yet"; return false; }
   working.neutral[2]=clamp(mean(samplesAimX),-1,1); working.neutral[3]=clamp(mean(samplesAimY),-1,1);
   working.deadZone=Math.max(sanitizedDeadZone(),clamp(maxDeviation(samplesAimX,working.neutral[2],samplesAimY,working.neutral[3]),.05f,.5f));
   step=Step.TRIGGERS;
  } else if(step==Step.TRIGGERS) {
   if(samplesTrigL.isEmpty()) { status="No samples yet"; return false; }
   working.triggerDeadZone=clamp(Math.max(maxValue(samplesTrigL),maxValue(samplesTrigR))+.05f,0,.5f);
   step=Step.BUTTONS;
  } else if(step==Step.DPAD) {
   step=Step.NEUTRAL;
  } else if(step==Step.NEUTRAL) {
   if(neutralWarned) status="Sticks were not centered at rest; neutrals kept from the stick steps";
   step=Step.DONE;
  }
  return true;
 }
 /** Discard the working copy. result() is null forever after. */
 public void cancel() { cancelled=true; }
 /** The calibrated profile once DONE, else null. Null after cancel(). */
 public MappingProfile result() { return !cancelled && step==Step.DONE?working:null; }
 private static float mean(ArrayList<Float> s) { float t=0; for(float v:s) t+=v; return t/s.size(); }
 private static float maxDeviation(ArrayList<Float> a,float ma,ArrayList<Float> b,float mb) { float m=0; for(float v:a) m=Math.max(m,Math.abs(v-ma)); for(float v:b) m=Math.max(m,Math.abs(v-mb)); return m; }
 private static float maxValue(ArrayList<Float> s) { float m=0; for(float v:s) m=Math.max(m,v); return m; }
 private static float clamp(float v,float lo,float hi) { return Math.max(lo,Math.min(hi,v)); }
 private float sanitizedDeadZone() { return Float.isFinite(working.deadZone)?clamp(working.deadZone,0,.9f):0; }
}
