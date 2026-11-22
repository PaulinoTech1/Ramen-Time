import com.ramentime.game.controllers.ControllerRegistry;
import com.ramentime.game.controllers.DeviceRecord;
import java.util.*;

public final class ControllerRegistryChecks {
 static int checks;
 static void check(boolean pass) { checks++; if (!pass) throw new AssertionError("check " + checks); }
 static DeviceRecord rec(int id, String descriptor) {
  DeviceRecord r = new DeviceRecord(id, "Pad" + id, 0x54c, 0xce6, descriptor);
  r.sources = 0x501;
  r.setAxes(new int[]{0, 1, 11, 14});
  return r;
 }
 static DeviceRecord rec(int id) { return rec(id, "desc" + id); }
 static ArrayList<DeviceRecord> devices(int... ids) {
  ArrayList<DeviceRecord> list = new ArrayList<>();
  for (int id : ids) list.add(rec(id));
  return list;
 }
 static ArrayList<DeviceRecord> range(int first, int last) {
  ArrayList<DeviceRecord> list = new ArrayList<>();
  for (int id = first; id <= last; id++) list.add(rec(id));
  return list;
 }
 public static void main(String[] args) {
  check(ControllerRegistry.CAPACITY == 12);

  // 0 devices: empty registry, safe reads.
  ControllerRegistry r = new ControllerRegistry();
  r.synchronize(new ArrayList<DeviceRecord>());
  check(r.size() == 0 && !r.isFull() && r.rejected().isEmpty());
  check(r.recordAt(0) == null && r.recordAt(-1) == null && r.recordAt(12) == null);
  check(r.findByDeviceId(1) == null && r.findByIdentity("1356:3302:desc1") == null && r.findByIdentity(null) == null);
  check(r.rejectionReason(1) == null);

  // 1 device: identity scheme, defaults, axes, lookups.
  r.synchronize(devices(1));
  check(r.size() == 1 && !r.isFull());
  DeviceRecord one = r.findByDeviceId(1);
  check(one != null && one.identity.equals("1356:3302:desc1") && one.slot == -1 && one.mappingProfile.equals("default"));
  check(one.lastInputMillis == 0 && !one.ambiguous && one.unregisteredReason == null && one.connected);
  check(one.axes.length == 4 && one.axes[0] == 0 && one.axes[3] == 14);
  check(r.recordAt(0) == one && r.recordAt(1) == null);
  check(r.findByIdentity("1356:3302:desc1") == one);

  // 2, 4, 8 devices.
  r.synchronize(devices(1, 2));
  check(r.size() == 2 && r.rejected().isEmpty());
  r.synchronize(devices(1, 2, 3, 4));
  check(r.size() == 4 && r.rejected().isEmpty());
  r.synchronize(range(1, 8));
  check(r.size() == 8 && r.rejected().isEmpty());

  // 12 devices: full, nothing rejected.
  r.synchronize(range(1, 12));
  check(r.size() == 12 && r.isFull() && r.rejected().isEmpty());

  // 13th device: rejected, visible with the reason, never overwrites a slot.
  r.synchronize(range(1, 13));
  check(r.size() == 12 && r.isFull() && r.rejected().size() == 1);
  check(r.rejected().get(0).deviceId == 13 && ControllerRegistry.REASON_FULL.equals(r.rejected().get(0).unregisteredReason));
  check(ControllerRegistry.REASON_FULL.equals(r.rejectionReason(13)) && r.rejectionReason(1) == null);
  check(r.findByDeviceId(13) == null);
  for (int i = 1; i <= 12; i++) check(r.findByDeviceId(i) != null);

  // 20 devices: 12 registered, 8 rejected, all with the reason.
  r.synchronize(range(1, 20));
  check(r.size() == 12 && r.rejected().size() == 8);
  for (int i = 13; i <= 20; i++) check(ControllerRegistry.REASON_FULL.equals(r.rejectionReason(i)));

  // Disconnect frees capacity: the rejected device becomes eligible next refresh.
  ArrayList<DeviceRecord> freed = new ArrayList<>();
  for (int i = 1; i <= 20; i++) if (i != 5) freed.add(rec(i));
  r.synchronize(freed);
  check(r.size() == 12 && r.findByDeviceId(13) != null && r.findByDeviceId(5) == null);
  check(r.rejected().size() == 7 && r.rejectionReason(13) == null);

  // C1 seat rule: joinedCount counts seats held, not records. Unjoined
  // devices hold no seat however full the registry is; a joined device
  // counts wherever the registry lists it, registered or rejected.
  ControllerRegistry seats = new ControllerRegistry();
  seats.synchronize(range(1, 13));
  check(seats.joinedCount() == 0);
  ArrayList<DeviceRecord> half = range(1, 13);
  for (int i = 0; i < 6; i++) half.get(i).slot = i;
  seats.synchronize(half);
  check(seats.joinedCount() == 6);
  ArrayList<DeviceRecord> full = range(1, 13);
  for (int i = 0; i < 12; i++) full.get(i).slot = i;
  seats.synchronize(full);
  check(seats.joinedCount() == 12);
  // The 13th record is joined but registry-rejected (V4b shape): its
  // seat still counts, from the rejected list.
  ArrayList<DeviceRecord> pushed = range(1, 13);
  pushed.get(12).slot = 0;
  seats.synchronize(pushed);
  check(seats.rejected().size() == 1 && seats.rejected().get(0).deviceId == 13);
  check(seats.joinedCount() == 1);
  // A disconnect drops the seat with the record.
  seats.synchronize(range(1, 12));
  check(seats.joinedCount() == 0);

  // Duplicate Android ids in one observation list: first wins, no duplicate record.
  ControllerRegistry dup = new ControllerRegistry();
  ArrayList<DeviceRecord> dups = new ArrayList<>();
  dups.add(rec(5, "descA"));
  dups.add(rec(5, "descB"));
  dup.synchronize(dups);
  check(dup.size() == 1 && dup.findByDeviceId(5).descriptor.equals("descA"));

  // Identical name + VID/PID but distinct descriptors: not ambiguous.
  ControllerRegistry idem = new ControllerRegistry();
  DeviceRecord a = new DeviceRecord(1, "Same Pad", 0x54c, 0xce6, "descA");
  DeviceRecord b = new DeviceRecord(2, "Same Pad", 0x54c, 0xce6, "descB");
  idem.synchronize(new ArrayList<>(Arrays.asList(a, b)));
  check(idem.size() == 2 && !idem.findByDeviceId(1).ambiguous && !idem.findByDeviceId(2).ambiguous);

  // Same descriptor pair: both flagged ambiguous; flag clears when one leaves.
  DeviceRecord c = new DeviceRecord(3, "Same Pad", 0x54c, 0xce6, "descA");
  idem.synchronize(new ArrayList<>(Arrays.asList(a, b, c)));
  check(idem.findByDeviceId(1).ambiguous && idem.findByDeviceId(3).ambiguous && !idem.findByDeviceId(2).ambiguous);
  idem.synchronize(new ArrayList<>(Arrays.asList(a, b)));
  check(!idem.findByDeviceId(1).ambiguous && idem.findByDeviceId(3) == null);

  // Reconnect under a new Android id, same identity: record reused, state carried.
  ControllerRegistry re = new ControllerRegistry();
  re.synchronize(devices(1));
  re.noteInput(1, 1000);
  re.findByDeviceId(1).mappingProfile = "custom";
  re.synchronize(new ArrayList<>(Arrays.asList(rec(7, "desc1"))));
  check(re.size() == 1 && re.findByDeviceId(7) != null && re.findByDeviceId(1) == null);
  check(re.findByDeviceId(7).lastInputMillis == 1000 && re.findByDeviceId(7).mappingProfile.equals("custom"));
  check(re.findByDeviceId(7).identity.equals("1356:3302:desc1"));

  // Two stale records share one identity: no carry-over, no silent alias.
  ControllerRegistry amb = new ControllerRegistry();
  amb.synchronize(new ArrayList<>(Arrays.asList(rec(1, "twin"), rec(2, "twin"))));
  amb.noteInput(1, 500);
  amb.noteInput(2, 600);
  amb.synchronize(new ArrayList<>(Arrays.asList(rec(9, "twin"))));
  check(amb.size() == 1 && amb.findByDeviceId(9) != null);
  check(amb.findByDeviceId(9).lastInputMillis == 0);

  // Device id reused by a different physical device: fresh state.
  ControllerRegistry reuse = new ControllerRegistry();
  reuse.synchronize(devices(1));
  reuse.noteInput(1, 700);
  reuse.synchronize(new ArrayList<>(Arrays.asList(rec(1, "other"))));
  check(reuse.findByDeviceId(1).lastInputMillis == 0);
  check(reuse.findByDeviceId(1).identity.equals("1356:3302:other"));

  // noteInput: no-op for unregistered ids; timestamp survives synchronize.
  ControllerRegistry notes = new ControllerRegistry();
  notes.noteInput(42, 123);
  check(notes.size() == 0);
  notes.synchronize(devices(3));
  notes.noteInput(3, 2000);
  notes.synchronize(devices(3));
  check(notes.findByDeviceId(3).lastInputMillis == 2000);
  notes.noteInput(3, 3000);
  check(notes.findByDeviceId(3).lastInputMillis == 3000);

  // Rapid add/remove sequences: size tracks the detected set exactly.
  ControllerRegistry rapid = new ControllerRegistry();
  for (int round = 0; round < 20; round++) {
   rapid.synchronize(range(1, round % 13));
   check(rapid.size() == Math.min(12, round % 13));
  }
  rapid.synchronize(new ArrayList<DeviceRecord>());
  check(rapid.size() == 0 && rapid.rejected().isEmpty());

  // Observation fields (slot, capabilities, sources) reach the record.
  ControllerRegistry caps = new ControllerRegistry();
  DeviceRecord cap = rec(4);
  cap.slot = 2; cap.hasVibrator = true; cap.hasAmplitudeControl = true; cap.sources = 0x501;
  caps.synchronize(new ArrayList<>(Arrays.asList(cap)));
  DeviceRecord got = caps.findByDeviceId(4);
  check(got.slot == 2 && got.hasVibrator && got.hasAmplitudeControl && got.sources == 0x501);

  // Ambiguity counts rejected devices too: a twin beyond capacity still flags its match.
  ControllerRegistry mix = new ControllerRegistry();
  ArrayList<DeviceRecord> mixed = range(1, 12);
  mixed.add(rec(13, "desc1"));
  mix.synchronize(mixed);
  check(mix.findByDeviceId(1).ambiguous);
  check(mix.rejected().get(0).ambiguous);

  // Null handling: null list empties the registry; null entries are skipped.
  ControllerRegistry nil = new ControllerRegistry();
  nil.synchronize(null);
  check(nil.size() == 0);
  ArrayList<DeviceRecord> withNull = new ArrayList<>();
  withNull.add(null);
  withNull.add(rec(1));
  withNull.add(null);
  nil.synchronize(withNull);
  check(nil.size() == 1 && nil.findByDeviceId(1) != null);

  // Null guards and axis sorting on the record itself.
  DeviceRecord guarded = new DeviceRecord(9, null, 1, 2, null);
  check(guarded.name.equals("") && guarded.descriptor.equals("") && guarded.identity.equals("1:2:"));
  check(guarded.axes.length == 0);
  guarded.setAxes(null);
  check(guarded.axes.length == 0);
  guarded.setAxes(new int[]{14, 0, 11});
  check(guarded.axes[0] == 0 && guarded.axes[1] == 11 && guarded.axes[2] == 14);

  // Copy constructor duplicates state without aliasing the axes array.
  DeviceRecord orig = rec(8);
  orig.slot = 1; orig.lastInputMillis = 42; orig.mappingProfile = "custom"; orig.ambiguous = true;
  DeviceRecord copy = new DeviceRecord(orig);
  check(copy.deviceId == 8 && copy.slot == 1 && copy.lastInputMillis == 42 && copy.mappingProfile.equals("custom") && copy.ambiguous);
  check(copy.axes != orig.axes && copy.axes.length == orig.axes.length);
  copy.slot = 3;
  check(orig.slot == 1);

  System.out.println(checks + " registry checks passed");
 }
}
