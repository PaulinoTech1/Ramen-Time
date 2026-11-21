package com.ramentime.game.controllers;

import java.util.*;

/** Per-device versioned mapping profiles (Stage C/D), Android-free.
 * Resolution: device profile -> global profile -> built-in defaults (the
 * global profile IS the defaults unless legacy keys migrated into it).
 * Device profiles are complete (all 11 actions, seeded from the current
 * resolution at creation) and isolated: editing one never touches another.
 *
 * Persistence contract (the grep gate): the ONLY keys this store writes
 * are {@code v2.profile.<identity>} strings. The legacy unversioned
 * action-name keys (ints, the pre-Stage-C global remap map) are NEVER
 * written and stay readable forever as the global fallback. A malformed
 * v2 record is dropped: that device falls back to the global profile.
 * The store is stateful and single-threaded (Activity main thread). */
public final class ProfileStore {
 public static final String PREFIX="v2.profile.";
 private final int[] defaults;
 private MappingProfile global;
 private final Map<String,MappingProfile> devices=new HashMap<>();
 public ProfileStore(int[] defaultKeys) {
  if(defaultKeys==null || defaultKeys.length!=MappingProfile.ACTIONS.length) throw new IllegalArgumentException("ProfileStore needs "+MappingProfile.ACTIONS.length+" default keys");
  defaults=Arrays.copyOf(defaultKeys,defaultKeys.length);
  global=new MappingProfile(defaults);
 }
 /** Load from a prefs snapshot (SharedPreferences.getAll shape: keys to
  * Integer/Float/Boolean/String). Legacy action-name ints seed the
  * global profile (repaired: the old map had no overlap prevention, so
  * legacy data may hold duplicates). v2.profile.* strings parse into
  * device profiles; malformed records are dropped. Unknown keys ignored. */
 public void loadFrom(Map<String,?> entries) {
  global=new MappingProfile(defaults);
  devices.clear();
  if(entries==null) return;
  for(int i=0;i<MappingProfile.ACTIONS.length;i++) {
   Object v=entries.get(MappingProfile.ACTIONS[i]);
   if(v instanceof Integer) global.setRaw(i,(Integer)v);
  }
  global.repair();
  for(Map.Entry<String,?> e:entries.entrySet()) {
   String key=e.getKey();
   if(key==null || !key.startsWith(PREFIX)) continue;
   String identity=key.substring(PREFIX.length());
   if(identity.isEmpty()) continue;
   Object v=e.getValue();
   if(!(v instanceof String)) continue;
   MappingProfile p=MappingProfile.parse((String)v,defaults);
   if(p!=null) devices.put(identity,p);
  }
 }
 public MappingProfile global() { return global; }
 /** Resolve the profile for an identity: device profile, else global.
  * Never null. The returned profile is live store state: callers that
  * mutate it must persist via entriesToSave or the single-key write. */
 public MappingProfile resolve(String identity) {
  if(identity!=null) { MappingProfile p=devices.get(identity); if(p!=null) return p; }
  return global;
 }
 /** The device profile, creating it (seeded from the current resolution)
  * when absent. Used by the binding flow and the calibration wizard. */
 public MappingProfile profileFor(String identity) {
  if(identity==null) throw new IllegalArgumentException("profileFor needs an identity");
  MappingProfile p=devices.get(identity);
  if(p==null) { p=resolve(identity).copy(); devices.put(identity,p); }
  return p;
 }
 public boolean hasDeviceProfile(String identity) { return identity!=null && devices.containsKey(identity); }
 public void setDeviceProfile(String identity,MappingProfile profile) {
  if(identity==null || profile==null) throw new IllegalArgumentException("setDeviceProfile needs an identity and a profile");
  devices.put(identity,profile);
 }
 /** The full v2 write set: one entry per device profile. The caller
  * persists these (single-key apply at bind time, or bulk). Never
  * includes legacy keys. */
 public Map<String,String> entriesToSave() {
  Map<String,String> out=new HashMap<>();
  for(Map.Entry<String,MappingProfile> e:devices.entrySet()) out.put(PREFIX+e.getKey(),e.getValue().serialize());
  return out;
 }
}
