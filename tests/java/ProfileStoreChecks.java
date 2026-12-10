import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.ProfileStore;
import java.util.*;

public final class ProfileStoreChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 static final int[] DEFAULTS={96,97,98,99,100,101,102,103,104,105,107}; // 107: Lock on (R3), DualSense build 1
 public static void main(String[] args) {
  ProfileStore s=new ProfileStore(DEFAULTS);
  check(s.resolve("nobody")==s.global());
  check(s.resolve(null)==s.global());
  check(s.global().binding("Confirm")==96);
  check(!s.hasDeviceProfile("nobody"));
  check(s.entriesToSave().isEmpty());
  Map<String,Object> entries=new HashMap<>();
  entries.put("Confirm",200);
  entries.put("Dodge",200);
  entries.put("v1.deadZone",.3f);
  entries.put("Map","not-an-int");
  s.loadFrom(entries);
  check(s.global().binding("Confirm")==200);
  check(s.global().binding("Dodge")==97);
  check(s.global().repaired);
  check(s.global().binding("Map")==104);
  MappingProfile dev=s.profileFor("1356:3302:desc1");
  check(s.hasDeviceProfile("1356:3302:desc1"));
  check(dev.binding("Confirm")==200);
  dev.bind("Confirm",201);
  check(s.global().binding("Confirm")==200);
  check(s.profileFor("1356:3302:desc1")==dev);
  MappingProfile other=s.profileFor("other");
  check(other.binding("Confirm")==200 && other!=dev);
  Map<String,String> saved=s.entriesToSave();
  check(saved.size()==2);
  for(String k:saved.keySet()) check(k.startsWith("v2.profile."));
  ProfileStore t=new ProfileStore(DEFAULTS);
  Map<String,Object> round=new HashMap<>();
  round.putAll(saved);
  round.put("v2.profile.broken","garbage");
  round.put("v2.profile.","MP1;96,97,98,99,100,101,102,103,104,105;0.2;0,0,0,0;0,0,0,0;0");
  round.put("v2.profile.nonstring",42);
  t.loadFrom(round);
  check(t.resolve("1356:3302:desc1").binding("Confirm")==201);
  check(t.resolve("broken")==t.global());
  check(!t.hasDeviceProfile("broken") && !t.hasDeviceProfile("") && !t.hasDeviceProfile("nonstring"));
  MappingProfile custom=new MappingProfile(DEFAULTS);
  custom.bind("Pause",203); // BUTTON_16: 250 is not a pad button and bind now rejects it
  t.setDeviceProfile("custom-id",custom);
  check(t.resolve("custom-id").binding("Pause")==203);
  check(t.entriesToSave().containsKey("v2.profile.custom-id"));
  // Review finding: legacy per-action prefs already using R3 (107) must not leave R3 bound twice.
  ProfileStore r3=new ProfileStore(DEFAULTS);
  Map<String,Object> legacyR3=new HashMap<>(); legacyR3.put("Map",107);
  r3.loadFrom(legacyR3);
  check(r3.global().binding("Map")==107 && r3.global().binding("Lock on")==0 && !r3.global().hasOverlap());
  System.out.println(checks+" profile store checks passed");
 }
}
