package com.ramentime.game.controllers;

import java.util.*;

/** The normalized logical gamepad (Stage C): 8 logical axes from whatever
 * physical axes the device reports. Android-free: the AXIS_* ids below
 * MIRROR the Android MotionEvent constants (stable since API 12); the
 * production read path uses the real MotionEvent constants, and the
 * checks pin these values. toAxisMap() writes each logical value under
 * its CANONICAL key (Z/RZ/LTRIGGER/RTRIGGER) and under the SOURCE key
 * that produced it, so existing readers (publish(), triggerValue()) work
 * unchanged on Xbox-style pads that report RX/RY/BRAKE/GAS instead. */
public final class NormalizedGamepad {
 public static final int AXIS_X=0,AXIS_Y=1,AXIS_Z=11,AXIS_RX=12,AXIS_RY=13,AXIS_RZ=14,AXIS_HAT_X=15,AXIS_HAT_Y=16,AXIS_LTRIGGER=17,AXIS_RTRIGGER=18,AXIS_GAS=22,AXIS_BRAKE=23;
 public float stickX,stickY,aimX,aimY,hatX,hatY,triggerL,triggerR;
 public boolean connected=true; // a mapped event came from a live device
 public int aimXSource=-1,aimYSource=-1,triggerLSource=-1,triggerRSource=-1; // the physical axis that produced each fallback value, or -1
 /** The axes-map view: canonical keys always present, source aliases
  * added when the source differs from the canonical key. Sticks and hats
  * have no fallback, so they appear under their own keys only. */
 public Map<Integer,Float> toAxisMap() {
  // Corrupt fields sanitize here (controller depth 5): a NaN stick would
  // poison publish(), and a corrupt source alias could overwrite another
  // canonical axis. Aliases are accepted only for the fallback axes the
  // mapper can actually pick.
  Map<Integer,Float> m=new TreeMap<>();
  m.put(AXIS_X,axis(stickX)); m.put(AXIS_Y,axis(stickY));
  m.put(AXIS_Z,axis(aimX)); m.put(AXIS_RZ,axis(aimY));
  if(aimXSource==AXIS_RX) m.put(aimXSource,axis(aimX));
  if(aimYSource==AXIS_RY) m.put(aimYSource,axis(aimY));
  m.put(AXIS_HAT_X,axis(hatX)); m.put(AXIS_HAT_Y,axis(hatY));
  m.put(AXIS_LTRIGGER,trigger(triggerL)); m.put(AXIS_RTRIGGER,trigger(triggerR));
  if(triggerLSource==AXIS_BRAKE) m.put(triggerLSource,trigger(triggerL));
  if(triggerRSource==AXIS_GAS) m.put(triggerRSource,trigger(triggerR));
  return m;
 }
 private static float axis(float v) { return Float.isFinite(v)?Math.max(-1,Math.min(1,v)):0; }
 private static float trigger(float v) { return Float.isFinite(v)?Math.max(0,Math.min(1,v)):0; }
}
