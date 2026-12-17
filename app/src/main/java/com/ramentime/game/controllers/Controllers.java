package com.ramentime.game.controllers;

import android.content.*;
import android.hardware.input.InputManager;
import android.view.*;
import java.util.*;

/** Event-driven; all methods called on the Activity main thread. */
public final class Controllers implements InputManager.InputDeviceListener {
 public final Assignments assignments=new Assignments();
 public final AndroidFeedback feedback=new AndroidFeedback(assignments);
 public final ControllerRegistry registry=new ControllerRegistry();
 public final ProfileStore profiles; // per-device versioned mapping profiles (Stage C/D); the global profile is the legacy-key migration
 public final JoinGate joinGate=new JoinGate(); // B-M3 + boss-deferral gate for new joins (Phase E)
 public volatile boolean fightActive=false; // written per frame by GameActivity (GL thread), read on the main thread; the lobby never sets it, so joins are never deferred there
 public boolean reducedMotion=false; // cinematic camera: reduced motion (M5; the Settings toggle is M11)
 public boolean longerPrompts=false;
 public final Map<Integer,InputDevice> connected=new TreeMap<>();
 public final Map<Integer,Map<Integer,Float>> axes=new HashMap<>();
 public final Set<String> ambiguous=new HashSet<>();
 public final String[] latest=new String[Assignments.LIMIT];
 public float deadZone=.2f;
 public int reclaim=-1;
 public String binding=null;
 public String notice="Press Confirm on a controller to join.";
 private final InputManager input;
 private final Runnable changed;
 private final SharedPreferences prefs;
 private final Map<String,boolean[]> vibratorCaps=new HashMap<>(); // identity -> {hasVibrator, hasAmplitudeControl}: the Binder vibrator lookup is cached (G-028 B-M2); pruned to the live enumeration in refresh(), invalidated for a device id on onInputDeviceChanged (G-033 L-C1)
 private final Set<String> vibratorLogWarned=new HashSet<>(); // identities whose first vibrator-lookup failure was already logged (G-033 L-C3); pruned with vibratorCaps
 public static final int[] DEFAULT_KEYS={KeyEvent.KEYCODE_BUTTON_A,KeyEvent.KEYCODE_BUTTON_B,KeyEvent.KEYCODE_BUTTON_X,KeyEvent.KEYCODE_BUTTON_Y,KeyEvent.KEYCODE_BUTTON_R1,KeyEvent.KEYCODE_BUTTON_L1,KeyEvent.KEYCODE_BUTTON_L2,KeyEvent.KEYCODE_BUTTON_START,KeyEvent.KEYCODE_BUTTON_1,KeyEvent.KEYCODE_BUTTON_R2,KeyEvent.KEYCODE_BUTTON_THUMBR}; // THUMBR: "Lock on" (R3), DualSense build 1
 public Controllers(Context c,Runnable changed) {
  this.changed=changed; input=c.getSystemService(InputManager.class); prefs=c.getSharedPreferences("controllers",0);
  Arrays.fill(latest,"No input");
  profiles=new ProfileStore(DEFAULT_KEYS);
  profiles.loadFrom(prefs.getAll());
  loadSettings();
 }
 /** The resolving profile for a device: its per-device profile, else the
  * global profile. Device -1 (or a vanished device) resolves to global:
  * HUD labels use -1, so they show the global bindings until Phase F. */
 public MappingProfile profileForDevice(int deviceId) {
  if(deviceId>=0) { InputDevice d=InputDevice.getDevice(deviceId); if(d!=null) { try { return profiles.resolve(identity(d)); } catch(RuntimeException ignored) { /* fall through to global */ } } }
  return profiles.global();
 }
 public int keyCodeFor(int deviceId,String action) { return profileForDevice(deviceId).binding(action); }
 /** The Dodge key for a key event on a device (F3): the profile's
  * Dodge binding, or the physical Circle button when Circle is otherwise
  * unbound on that pad (see PauseMenu.isBackKey). It is the predicate
  * for the UI back sites AND for the gameplay dodge site, where Circle's
  * default meaning is Dodge, so it must never strand on a remapped or
  * repaired profile. */
 public boolean isBackKey(int deviceId,int keyCode) { return PauseMenu.isBackKey(keyCode,keyCodeFor(deviceId,"Dodge"),KeyEvent.KEYCODE_BUTTON_B,profileForDevice(deviceId).actionFor(KeyEvent.KEYCODE_BUTTON_B)==null); }
 public MappingProfile globalProfile() { return profiles.global(); }
 /** The pad family prompts should name buttons for: the first assigned
  * pad, else the first connected pad, else Sony (the target pad the
  * authored prompts assume). One shared label set per screen; per-slot
  * QTE prompts resolve through their own slot in GameActivity. */
 public PadLabels.Family padFamily() {
  for(int id:assignments.devices) if(id>=0) { InputDevice d=InputDevice.getDevice(id); if(d!=null) return PadLabels.family(d.getVendorId()); }
  for(InputDevice d:connected.values()) return PadLabels.family(d.getVendorId());
  return PadLabels.Family.SONY;
 }
 public PadLabels.Family padFamilyForDevice(int deviceId) {
  InputDevice d=deviceId>=0?InputDevice.getDevice(deviceId):null;
  return d!=null?PadLabels.family(d.getVendorId()):padFamily();
 }
 /** Re-read mapping profiles from prefs. The lobby calls this on resume
  * so a calibration saved by CalibrationActivity takes effect without
  * an app restart; the binding flow persists immediately, so a reload
  * never discards unsaved state. Assignments and settings untouched. */
 public void reloadProfiles() { profiles.loadFrom(prefs.getAll()); }
 /** Drain boss-deferred joins (called on the main thread when the fight
  * ends). Each queued device is re-checked (B-M3 + current fight state)
  * and must still be connected; a device whose fight restarted is
  * re-queued, a registry-full device is dropped. */
 public void drainDeferredJoins() {
  for(Map.Entry<Integer,String> e:joinGate.drain().entrySet()) {
   int id=e.getKey(); String idn=e.getValue();
   if(!connected.containsKey(id) || assignments.slot(id)>=0) continue;
   JoinGate.Verdict verdict=joinGate.evaluate(id,registry,fightActive);
   if(verdict==JoinGate.Verdict.REJECTED_FULL) { notice="Registry full: deferred join dropped"; continue; }
   if(verdict==JoinGate.Verdict.DEFERRED_FIGHT) { joinGate.defer(id,idn); continue; }
   int p=assignments.join(id,idn,!ambiguous.contains(idn));
   notice=p<0?"All twelve slots reserved; release a slot explicitly":"Player "+(p+1)+" joined";
  }
  changed.run();
 }
 private static float bounded(float value,float fallback) { return Float.isFinite(value)?Math.max(0,Math.min(1,value)):fallback; }
 public void loadSettings() {
  deadZone=Math.min(.9f,bounded(prefs.getFloat("v1.deadZone",.2f),.2f));
  feedback.global=bounded(prefs.getFloat("v1.global",.5f),.5f); feedback.globallyEnabled=prefs.getBoolean("v1.globalEnabled",true); feedback.reduced=prefs.getBoolean("v1.reduced",false);
  reducedMotion=prefs.getBoolean("v1.reducedMotion",false);
  longerPrompts=prefs.getBoolean("v1.longerPrompts",false);
  for(int p=0;p<Assignments.LIMIT;p++) { feedback.enabled[p]=prefs.getBoolean("v1.enabled"+p,true); feedback.intensity[p]=bounded(prefs.getFloat("v1.intensity"+p,.5f),.5f); }
 }
 public void saveSettings() {
  SharedPreferences.Editor edit=prefs.edit().putFloat("v1.deadZone",deadZone).putFloat("v1.global",feedback.global).putBoolean("v1.globalEnabled",feedback.globallyEnabled).putBoolean("v1.reduced",feedback.reduced).putBoolean("v1.reducedMotion",reducedMotion).putBoolean("v1.longerPrompts",longerPrompts);
  for(int p=0;p<Assignments.LIMIT;p++) edit.putBoolean("v1.enabled"+p,feedback.enabled[p]).putFloat("v1.intensity"+p,feedback.intensity[p]); edit.apply();
 }
 /** O3 fix: exclude composite wireless keyboard/mouse USB receivers (e.g., Telink dongles)
  * that advertise a spurious gamepad usage page without real joystick axes or gamepad button sets,
  * while keeping all physical controllers and virtual USB HID test gamepads. */
 public static boolean isGamepadCandidate(boolean isVirtual,boolean hasGamepadOrJoystickSource,boolean alphabeticKeyboard,boolean hasMouseSource,boolean hasStickAxes,boolean hasGamepadButtons) {
  if(isVirtual || !hasGamepadOrJoystickSource) return false;
  if(alphabeticKeyboard && (!hasStickAxes || hasMouseSource)) return false;
  return hasStickAxes || hasGamepadButtons;
 }
 public static boolean gamepad(InputDevice d) {
  if(d==null) return false;
  boolean src=d.supportsSource(InputDevice.SOURCE_GAMEPAD) || d.supportsSource(InputDevice.SOURCE_JOYSTICK);
  if(!src || d.isVirtual()) return false;
  boolean alphaKb=d.getKeyboardType()==InputDevice.KEYBOARD_TYPE_ALPHABETIC;
  boolean mouse=d.supportsSource(InputDevice.SOURCE_MOUSE);
  boolean sticks=d.getMotionRange(MotionEvent.AXIS_X,InputDevice.SOURCE_JOYSTICK)!=null
   || d.getMotionRange(MotionEvent.AXIS_Y,InputDevice.SOURCE_JOYSTICK)!=null
   || d.getMotionRange(MotionEvent.AXIS_HAT_X,InputDevice.SOURCE_JOYSTICK)!=null;
  boolean[] keys=d.hasKeys(KeyEvent.KEYCODE_BUTTON_A,KeyEvent.KEYCODE_BUTTON_B,KeyEvent.KEYCODE_BUTTON_X,KeyEvent.KEYCODE_BUTTON_Y,KeyEvent.KEYCODE_BUTTON_START);
  int keyCount=0;
  if(keys!=null) for(boolean k:keys) if(k) keyCount++;
  return isGamepadCandidate(false,true,alphaKb,mouse,sticks,keyCount>=2);
 }
 public static String identity(InputDevice d) { return d.getVendorId()+":"+d.getProductId()+":"+d.getDescriptor(); }
 public void start() { input.registerInputDeviceListener(this,null); refresh(); }
 public void close() { saveSettings(); feedback.stopAll(); input.unregisterInputDeviceListener(this); clearInput(); }
 public void clearInput() { axes.clear(); Arrays.fill(latest,"Input cleared (focus/pause/disconnect)"); changed.run(); }
 private void refresh() {
  for(int p=0;p<Assignments.LIMIT;p++) {
   int id=assignments.devices[p]; InputDevice d=InputDevice.getDevice(id);
   if(id>=0 && (d==null || !identity(d).equals(assignments.identities[p]))) {
    feedback.stop(p); assignments.disconnect(id); axes.remove(id); latest[p]="Disconnected; reserved";
    notice="P"+(p+1)+" disconnected; slot reserved. Reconnect the same controller and press Confirm, or reclaim from Controller Options.";
   }
  }
  Set<Integer> ids=new HashSet<>();
  for(int id:InputDevice.getDeviceIds()) { InputDevice d=InputDevice.getDevice(id); if(gamepad(d)) { ids.add(id); connected.put(id,d); } }
  for(int id:new ArrayList<>(connected.keySet())) if(!ids.contains(id)) { int p=assignments.slot(id); if(p>=0) { feedback.stop(p); latest[p]="DISCONNECTED, controls disabled"; notice="P"+(p+1)+" disconnected; slot reserved. Reconnect the same controller and press Confirm, or reclaim from Controller Options."; } assignments.disconnect(id); axes.remove(id); connected.remove(id); }
  Map<String,Integer> counts=new HashMap<>();
  for(InputDevice d:connected.values()) counts.merge(identity(d),1,Integer::sum);
  // D7: ambiguity is a live-enumeration property, recomputed on every
  // refresh, matching the registry's own recomputed ambiguous flag. The
  // old add-only accumulation pinned an identity ambiguous forever after
  // one twin sighting, so a solo twin could never unique-restore again
  // without an explicit reclaim. Fail-closed is preserved: refresh()
  // runs immediately before every join decision in key(), so a twin
  // still connected re-flags the identity before any join is decided.
  ambiguous.clear();
  counts.forEach((key,count)->{ if(count>1) ambiguous.add(key); });
  vibratorCaps.keySet().retainAll(counts.keySet()); // drop cached caps for devices that left the enumeration
  vibratorLogWarned.retainAll(counts.keySet()); // a reconnected device logs its first lookup failure again
  if(reclaim>=0 && (reclaim>=Assignments.LIMIT || assignments.devices[reclaim]>=0 || assignments.identities[reclaim]==null)) reclaim=-1; // stale arm never fires on a later pad
  axes.keySet().retainAll(connected.keySet()); // motion from a vanished/unenumerated id must not leak axes entries
  syncRegistry();
  changed.run();
 }
 /** Observer-only: rebuild the 12-device registry snapshot from enumeration.
  * Reads connected/assignments; changes no join, reclaim, or disconnect state.
  * Never throws: a failed device record is carried forward from the previous
  * snapshot (Grok G-033 L-C2), and a synchronize failure leaves the previous
  * snapshot in place, so refresh() always reaches changed.run() (G-028 B-M2). */
 private void syncRegistry() {
  ArrayList<DeviceRecord> seen=new ArrayList<>();
  for(InputDevice d:connected.values()) {
   try { seen.add(recordFor(d)); } catch(RuntimeException ignored) {
    // A device whose record failed to build is carried forward from the
    // previous snapshot: omitting it would drop its carried fields and
    // free its slot, letting a 13th device take it. Only devices in this
    // refresh's live enumeration can be carried; truly-disconnected
    // devices never reach this loop, and a device that was never
    // registered has no record to carry. Rejected-list (REASON_FULL)
    // devices are dropped the same way: findByDeviceId searches only
    // registered records, so a rejected device has no record to carry
    // either (Grok G-037 L-C2 note).
    DeviceRecord prev=registry.findByDeviceId(d.getId());
    if(prev!=null) seen.add(new DeviceRecord(prev));
   }
  }
  try { registry.synchronize(seen); } catch(RuntimeException ignored) { /* keep the previous snapshot */ }
 }
 /** Adapter: InputDevice to Android-free DeviceRecord. Never touches the phone vibrator. */
 @SuppressWarnings("deprecation")
 private DeviceRecord recordFor(InputDevice d) {
  DeviceRecord r=new DeviceRecord(d.getId(),d.getName(),d.getVendorId(),d.getProductId(),d.getDescriptor());
  r.sources=d.getSources();
  int[] found=new int[d.getMotionRanges().size()]; int n=0;
  for(InputDevice.MotionRange range:d.getMotionRanges()) found[n++]=range.getAxis();
  r.setAxes(Arrays.copyOf(found,n));
  r.slot=assignments.slot(d.getId());
  // Vibration capability is looked up once per identity and cached
  // (G-028 B-M2); a failed lookup is NOT cached, so a transient Binder
  // failure retries on the next refresh instead of sticking the device
  // as vibrationless. The cache is dropped for a device whose
  // InputDevice changed (G-033 L-C1): capability can appear after
  // first enumeration, so it is not treated as fixed for the
  // connection's lifetime. A failed lookup logs once per identity
  // (G-033 L-C3): without it, hasVibrator=false is indistinguishable
  // from "no vibrator" in field reports. The log line carries
  // vendor:product alone, never the descriptor (G-037 A-C4).
  String key=identity(d);
  String shortKey=d.getVendorId()+":"+d.getProductId();
  boolean[] caps=vibratorCaps.get(key);
  if(caps==null) {
   caps=new boolean[2];
   boolean ok=false;
   try {
    if(android.os.Build.VERSION.SDK_INT>=31) {
     android.os.VibratorManager m=d.getVibratorManager();
     for(int id:m.getVibratorIds()) { android.os.Vibrator v=m.getVibrator(id); if(v.hasVibrator()) { caps[0]=true; caps[1]=v.hasAmplitudeControl(); break; } }
    } else {
     android.os.Vibrator v=d.getVibrator();
     if(v.hasVibrator()) { caps[0]=true; caps[1]=v.hasAmplitudeControl(); }
    }
    ok=true;
   } catch(RuntimeException ignored) { caps[0]=false; caps[1]=false; if(vibratorLogWarned.add(key)) android.util.Log.w("Controllers","vibrator lookup failed for "+shortKey); }
   if(ok) vibratorCaps.put(key,caps);
  }
  r.hasVibrator=caps[0]; r.hasAmplitudeControl=caps[1];
  return r;
 }
 @Override public void onInputDeviceAdded(int id) { refresh(); }
 @Override public void onInputDeviceChanged(int id) {
  // A changed device may have gained vibration capability (a Bluetooth
  // pad whose force-feedback node appears after first enumeration), so
  // the cached caps for its identity are dropped and re-looked-up on
  // the next refresh (Grok G-033 L-C1). The device can vanish between
  // the callback and the lookup, so a null device is a no-op. The
  // identity lookup is guarded (Grok G-037 A-C4): a throw there must
  // not skip the refresh() and changed.run() below.
  InputDevice d=InputDevice.getDevice(id);
  if(d!=null) { try { vibratorCaps.remove(identity(d)); } catch(RuntimeException ignored) { /* keep the cached caps */ } }
  int p=assignments.slot(id); if(p>=0) feedback.stop(p); axes.remove(id); refresh();
 }
 @Override public void onInputDeviceRemoved(int id) { refresh(); }
 /** Arm an explicit reclaim for a reserved-disconnected slot (N-4,
  * G-065): only a slot with a reserved identity and no live device can
  * be armed. Arming a held or never-reserved slot is a no-op that
  * reports why, so a stale click after a completed reclaim cannot
  * re-arm it: the lobby runs controllers.key() AND the focused
  * button's click for one X press, and without this guard the click
  * re-arms the reclaim the key press just completed. Both arming sites
  * (the lobby reclaim button, the pause-menu Controller Options panel)
  * call this instead of assigning reclaim directly. */
 public boolean armReclaim(int player) {
  if(player<0 || player>=Assignments.LIMIT) { notice="No such slot"; return false; }
  if(assignments.devices[player]>=0) { notice="P"+(player+1)+" is already held"; return false; }
  if(assignments.identities[player]==null) { notice="P"+(player+1)+" has no reserved identity"; return false; }
  reclaim=player; notice="Awaiting explicit reclaim for P"+(player+1); return true;
 }
 public boolean key(KeyEvent e) {
  InputDevice d=InputDevice.getDevice(e.getDeviceId()); if(!gamepad(d)) return false;
  connected.put(d.getId(),d);
  registry.noteInput(d.getId(),System.currentTimeMillis());
  int p=assignments.slot(d.getId());
  if(e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0) {
   if(binding!=null) {
    // Per-device binding (Stage C): the PRESSING device's profile gets
    // the binding, with overlap prevention; persisted as one v2 key.
    // The legacy unversioned keys are never written.
    if(!MappingProfile.isBindableKey(e.getKeyCode())) { notice=KeyEvent.keyCodeToString(e.getKeyCode())+" cannot be bound (menu/system button). Press a gamepad button for "+binding+", or tap REMAP BUTTON ACTION again to cancel."; }
    else {
     String idn=identity(d); MappingProfile profile=profiles.profileFor(idn);
     if(profile.bind(binding,e.getKeyCode())) { prefs.edit().putString(ProfileStore.PREFIX+idn,profile.serialize()).apply(); notice="Bound "+binding+" to "+PadLabels.label(PadLabels.family(d.getVendorId()),e.getKeyCode())+" on this controller"; }
     else notice=PadLabels.label(PadLabels.family(d.getVendorId()),e.getKeyCode())+" is already bound to "+profile.actionFor(e.getKeyCode())+" on this controller";
     binding=null;
    }
   }
   // Join on any mapped action press (tutorial-entry fix, 2026-11-15):
   // the Confirm-only trigger silently dropped every other button from
   // an unassigned controller, including Dodge (Circle), the button the
   // tutorial offer names. A prompt naming a button must work for a
   // controller that has not joined yet. JoinGate policy (full/defer)
   // is unchanged, and an armed reclaim still answers to Confirm only.
   else if(p<0 && (e.getKeyCode()==keyCodeFor(d.getId(),"Confirm") || (reclaim<0 && profileForDevice(d.getId()).actionFor(e.getKeyCode())!=null))) {
    if(reclaim>=0) { notice=assignments.reclaim(reclaim,d.getId(),identity(d))?"Slot reclaimed":"Reclaim rejected: identity mismatch or slot occupied"; reclaim=-1; }
    else {
     // B-M3 + boss deferral (Phase E): the gate applies to NEW joins
     // only, never to reclaims above. Refresh first (G-047 A-E2): a
     // 13th pad's Confirm can arrive before the InputDeviceListener
     // refresh, and the gate's seat count must come from the live
     // enumeration. A stale snapshot can over-count seats (a slot
     // released from the lobby UI leaves the registry's slot field
     // set until the next synchronize) and refuse a legitimate join,
     // or under-count them; synchronizing first makes the verdict
     // read the current occupancy instead of the last listener pass.
     refresh();
     JoinGate.Verdict verdict=joinGate.evaluate(d.getId(),registry,fightActive);
     if(verdict==JoinGate.Verdict.REJECTED_FULL) notice="Registry full: this controller cannot join until a slot frees";
     else if(verdict==JoinGate.Verdict.DEFERRED_FIGHT) { joinGate.defer(d.getId(),identity(d)); notice="Join deferred until the fight ends"; }
     else {
      boolean unique=!ambiguous.contains(identity(d));
      int reserved=assignments.reservedSlotFor(identity(d));
      p=assignments.join(d.getId(),identity(d),unique);
      if(p<0) notice="All twelve slots reserved; release a slot explicitly";
      else if(unique && reserved==p) notice="Player "+(p+1)+" reconnected; slot restored";
      else if(reserved>=0) notice="Player "+(p+1)+" joined as a new slot; P"+(reserved+1)+" is still reserved for this controller identity. Reclaim it from Controller Options if this is that pad.";
      else notice="Player "+(p+1)+" joined";
     }
    }
   }
  }
  p=assignments.slot(d.getId());
  if(p>=0) latest[p]=KeyEvent.keyCodeToString(e.getKeyCode())+" scan="+e.getScanCode()+" "+(e.getAction()==KeyEvent.ACTION_DOWN?"DOWN":"UP");
  changed.run(); return true;
 }
 private InputDevice motionDevice; private String motionIdentity; // D9: the device whose ranges and identity motionRanges/motionIdentity hold
 private final Map<Integer,Float> motionRaw=new TreeMap<>(); private final Map<Integer,ControllerMapper.AxisRange> motionRanges=new HashMap<>();
 public boolean motion(MotionEvent e) {
  if(!e.isFromSource(InputDevice.SOURCE_JOYSTICK)) return false;
  InputDevice d=InputDevice.getDevice(e.getDeviceId()); if(d==null || (d!=motionDevice && !gamepad(d))) return false; // D9: motionDevice already passed gamepad() as this same snapshot, so its per-event key query (a Binder call plus two arrays) is skipped
  // Stage C normalization: raw values + range descriptors go to the
  // Android-free mapper; the stored map carries the logical axes with
  // fallback aliases (Z/RZ/LTRIGGER/RTRIGGER canonical keys), so
  // publish() and triggerValue() read unchanged.
  // D9 (fight allocations): an InputDevice is an immutable snapshot, so its axis set, ranges and
  // identity are built once per device object; each event only overwrites the raw values (same
  // keys, same iteration order, so the maps hold exactly what fresh maps would).
  Map<Integer,Float> raw=motionRaw;
  Map<Integer,ControllerMapper.AxisRange> ranges=motionRanges;
  if(d!=motionDevice) {
   motionDevice=null; raw.clear(); ranges.clear(); // a throw below leaves no device cached, so the next event rebuilds
   motionIdentity=identity(d);
   for(InputDevice.MotionRange range:d.getMotionRanges()) if((range.getSource() & InputDevice.SOURCE_CLASS_JOYSTICK)!=0) ranges.put(range.getAxis(),new ControllerMapper.AxisRange(range.getMin(),range.getMax(),range.getFlat()));
   motionDevice=d; // set last: only a complete rebuild is cached
  }
  for(InputDevice.MotionRange range:d.getMotionRanges()) if((range.getSource() & InputDevice.SOURCE_CLASS_JOYSTICK)!=0) {
   float value=e.getAxisValue(range.getAxis());
   if(!Float.isFinite(value)) value=0;
   raw.put(range.getAxis(),value);
  }
  if(connected.containsKey(d.getId()) || assignments.slot(d.getId())>=0) axes.put(d.getId(),ControllerMapper.map(raw,ranges,profiles.resolve(motionIdentity),deadZone).toAxisMap());
  registry.noteInput(d.getId(),System.currentTimeMillis());
  int p=assignments.slot(d.getId()); if(p>=0) latest[p]="Motion event received; normalized axes below";
  changed.run(); return true;
 }
}
