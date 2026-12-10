package com.ramentime.game.controllers;

import java.util.*;

/** One controller's button bindings + stick/trigger calibration (Stage C/D).
 * Android-free: keycodes are opaque ints; the Android layer supplies the
 * KeyEvent defaults. A profile is COMPLETE: all 11 actions always bound.
 * Overlap prevention: two actions never share a keycode (bind() rejects).
 * Serialization is strict: a structurally malformed record is dropped
 * wholesale (parse returns null); per-field semantic faults (duplicate
 * bindings, out-of-range calibration) are repaired to defaults and flagged
 * in {@link #repaired}. Canonical form: fixed field order, Float.toString. */
public final class MappingProfile {
 // "Lock on" (R3) appended by DualSense build 1, 2026-11-16. New actions are only ever APPENDED:
 // parse() loads a legacy record one action short by filling the newest binding from its default.
 public static final String[] ACTIONS={"Confirm","Dodge","Collect","Soy sauce","Throw","Guard","Explore","Pause","Map","Charge","Lock on"};
 public static final int FORMAT_VERSION=1;
 private static final String PREFIX="MP1";
 public final int[] defaults;
 private final int[] bindings=new int[ACTIONS.length];
 public float deadZone=0f; // 0 = defer to the global slider; calibration raises it per device (a .2 default floored the slider: lowering it below 20% did nothing on any pad)
 public final float[] neutral=new float[4]; // stick X/Y, aim X/Y, in RAW axis units (wizard-measured rest)
 public final boolean[] invert=new boolean[4]; // stick X/Y, aim X/Y; a profile flag via API, never auto-detected
 public float triggerDeadZone=0f; // trigger rest floor; 0 preserves the pre-Stage-C trigger math exactly
 public boolean repaired=false; // set by parse/repair when a field was repaired to its default
 public MappingProfile(int[] defaultKeys) {
  if(defaultKeys==null || defaultKeys.length!=ACTIONS.length) throw new IllegalArgumentException("MappingProfile needs "+ACTIONS.length+" default keys");
  defaults=Arrays.copyOf(defaultKeys,defaultKeys.length);
  System.arraycopy(defaults,0,bindings,0,bindings.length);
 }
 public static int indexOf(String action) { for(int i=0;i<ACTIONS.length;i++) if(ACTIONS[i].equals(action)) return i; return -1; }
 public int binding(String action) { int i=indexOf(action); if(i<0) throw new IllegalArgumentException("unknown action: "+action); return bindings[i]; }
 public int bindingAt(int index) { return index<0||index>=bindings.length?0:bindings[index]; }
 public String actionFor(int keyCode) { if(keyCode==0) return null; for(int i=0;i<ACTIONS.length;i++) if(bindings[i]==keyCode) return ACTIONS[i]; return null; } // 0 = unbound, never a button
 /** Bindable capture keys: gamepad buttons only (BUTTON_A..SELECT,
  * BUTTON_1..16). D-pad keys drive menu navigation and MODE is the
  * system button; capturing either as an action binding strands the
  * menus, and keyboard keys are not pad buttons. Keycode values mirror
  * KeyEvent, Android-free like PromptLabels. */
 public static boolean isBindableKey(int keyCode) {
  return (keyCode>=96 && keyCode<=109 && keyCode!=98 && keyCode!=101) || (keyCode>=188 && keyCode<=203);
 }
 /** A stored binding that can ever fire from a pad: 0 (unbound), the
  * gamepad button range (legacy BUTTON_C/Z included, they predate the
  * capture policy), or BUTTON_1..16. D-pad, MODE, keyboard, negative,
  * and out-of-range codes strand the action and are repaired away. */
 public static boolean isValidBindingKey(int keyCode) {
  return keyCode==0 || (keyCode>=96 && keyCode<=109) || (keyCode>=188 && keyCode<=203);
 }
 public boolean hasOverlap() { for(int i=0;i<bindings.length;i++) for(int j=i+1;j<bindings.length;j++) if(bindings[i]==bindings[j]) return true; return false; }
 /** Bind an action. Rejects a keycode already bound to a DIFFERENT action
  * (keeps the old binding); binding the same key to the same action is a
  * no-op success. Unknown actions are rejected. */
 public boolean bind(String action,int keyCode) {
  int i=indexOf(action); if(i<0 || keyCode==0 || !isValidBindingKey(keyCode)) return false;
  if(bindings[i]==keyCode) return true;
  for(int j=0;j<bindings.length;j++) if(j!=i && bindings[j]==keyCode) return false;
  bindings[i]=keyCode; return true;
 }
 /** Raw set, for migration/load paths only: bypasses overlap prevention.
  * Callers must repair() afterwards. */
 void setRaw(int index,int keyCode) { bindings[index]=keyCode; }
 /** Repair semantic faults in place: duplicate bindings (first action
  * wins, later duplicates reset to their default), non-finite or
  * out-of-range dead zones ([0,.9]), non-finite or out-of-range neutrals
  * ([-1,1]), trigger dead zone ([0,.5]). Returns true if anything changed. */
 public boolean repair() {
  boolean changed=false;
  Set<Integer> seen=new HashSet<>();
  // A later duplicate takes its default when that key is free, else goes unbound (0): resetting to a
  // taken default would leave the overlap in place (review finding: legacy R3 binding vs Lock on).
  for(int i=0;i<bindings.length;i++) {
   if(!isValidBindingKey(bindings[i])) {
    boolean defaultTaken=false; for(int j=0;j<bindings.length;j++) if(j!=i && bindings[j]==defaults[i]) defaultTaken=true;
    bindings[i]=isValidBindingKey(defaults[i]) && defaults[i]!=0 && !defaultTaken?defaults[i]:0;
    if(bindings[i]!=0) seen.add(bindings[i]); changed=true; continue;
   }
   if(bindings[i]==0 || seen.add(bindings[i])) continue;
   boolean defaultTaken=false; for(int j=0;j<bindings.length;j++) if(j!=i && bindings[j]==defaults[i]) defaultTaken=true;
   bindings[i]=defaultTaken?0:defaults[i]; if(bindings[i]!=0) seen.add(bindings[i]); changed=true;
  }
  if(!Float.isFinite(deadZone) || deadZone<0 || deadZone>.9f) { deadZone=0; changed=true; }
  for(int i=0;i<neutral.length;i++) if(!Float.isFinite(neutral[i]) || neutral[i]<-1 || neutral[i]>1) { neutral[i]=0; changed=true; }
  if(!Float.isFinite(triggerDeadZone) || triggerDeadZone<0 || triggerDeadZone>.5f) { triggerDeadZone=0; changed=true; }
  if(changed) repaired=true;
  return changed;
 }
 public MappingProfile copy() {
  MappingProfile c=new MappingProfile(defaults);
  System.arraycopy(bindings,0,c.bindings,0,bindings.length);
  c.deadZone=deadZone; System.arraycopy(neutral,0,c.neutral,0,neutral.length); System.arraycopy(invert,0,c.invert,0,invert.length);
  c.triggerDeadZone=triggerDeadZone; c.repaired=repaired;
  return c;
 }
 public String serialize() {
  StringBuilder s=new StringBuilder(PREFIX);
  s.append(';'); for(int i=0;i<bindings.length;i++) { if(i>0) s.append(','); s.append(bindings[i]); }
  s.append(';').append(Float.toString(deadZone));
  s.append(';'); for(int i=0;i<neutral.length;i++) { if(i>0) s.append(','); s.append(Float.toString(neutral[i])); }
  s.append(';'); for(int i=0;i<invert.length;i++) { if(i>0) s.append(','); s.append(invert[i]?'1':'0'); }
  s.append(';').append(Float.toString(triggerDeadZone));
  return s.toString();
 }
 /** Parse a serialized profile. Null on structural failure (null/empty
  * text, wrong version, wrong field count, unparseable numbers). Unknown
  * trailing fields are ignored. Semantic faults are repaired (see
  * repair()) and flagged on the returned profile. */
 public static MappingProfile parse(String text,int[] defaultKeys) {
  if(text==null || text.isEmpty()) return null;
  String[] fields=text.split(";",-1);
  if(fields.length<6 || !PREFIX.equals(fields[0])) return null;
  MappingProfile p=new MappingProfile(defaultKeys);
  try {
   String[] keys=fields[1].split(",",-1);
   final boolean legacy=keys.length==ACTIONS.length-1; // saved before "Lock on" existed
   if(keys.length!=ACTIONS.length && !legacy) return null;
   for(int i=0;i<keys.length;i++) p.bindings[i]=Integer.parseInt(keys[i]);
   if(legacy) { // the new action takes its default only when that key is free; a player's own binding is never displaced
    final int last=ACTIONS.length-1; boolean taken=false;
    for(int i=0;i<last;i++) taken|=p.bindings[i]==p.defaults[last];
    p.bindings[last]=taken?0:p.defaults[last];
   }
   p.deadZone=Float.parseFloat(fields[2]);
   String[] neutrals=fields[3].split(",",-1);
   if(neutrals.length!=4) return null;
   for(int i=0;i<4;i++) p.neutral[i]=Float.parseFloat(neutrals[i]);
   String[] inv=fields[4].split(",",-1);
   if(inv.length!=4) return null;
   for(int i=0;i<4;i++) { if(inv[i].equals("1")) p.invert[i]=true; else if(inv[i].equals("0")) p.invert[i]=false; else return null; }
   p.triggerDeadZone=Float.parseFloat(fields[5]);
  } catch(NumberFormatException e) { return null; }
  p.repair();
  return p;
 }
 @Override public String toString() {
  StringBuilder s=new StringBuilder("{");
  for(int i=0;i<ACTIONS.length;i++) { if(i>0) s.append(", "); s.append(ACTIONS[i]).append('=').append(bindings[i]); }
  return s.append('}').toString();
 }
}
