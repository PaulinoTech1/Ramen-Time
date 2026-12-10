import com.ramentime.game.controllers.MappingProfile;
import java.util.*;

public final class MappingProfileChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 static final int[] DEFAULTS={96,97,98,99,100,101,102,103,104,105,107};
 public static void main(String[] args) {
  // DualSense build 1: "Lock on" (default R3, keycode 107) is appended as the 11th action.
  check(MappingProfile.ACTIONS.length==11 && MappingProfile.indexOf("Lock on")==10);
  // legacy 10-key profile loads with Lock on defaulted
  MappingProfile legacy=MappingProfile.parse("MP1;96,200,98,99,100,101,102,103,104,105;0.2;0.0,0.0,0.0,0.0;0,0,0,0;0.0",DEFAULTS);
  check(legacy!=null && legacy.binding("Lock on")==107 && legacy.binding("Dodge")==200 && legacy.binding("Charge")==105);
  // R3 already bound leaves Lock on unbound
  MappingProfile taken=MappingProfile.parse("MP1;96,97,98,99,100,101,102,103,107,105;0.2;0.0,0.0,0.0,0.0;0,0,0,0;0.0",DEFAULTS);
  check(taken!=null && taken.binding("Map")==107 && taken.binding("Lock on")==0);
  check(taken.actionFor(0)==null); // review finding: an unbound action (0, KEYCODE_UNKNOWN) never matches a button
  MappingProfile p=new MappingProfile(DEFAULTS);
  for(int i=0;i<MappingProfile.ACTIONS.length;i++) check(p.binding(MappingProfile.ACTIONS[i])==DEFAULTS[i]);
  check(!p.hasOverlap() && !p.repaired);
  check(p.bindingAt(0)==96);
  check(MappingProfile.indexOf("Confirm")==0 && MappingProfile.indexOf("Charge")==9 && MappingProfile.indexOf("Nope")==-1);
  check(p.actionFor(96).equals("Confirm") && p.actionFor(999)==null);
  check(p.bind("Dodge",200) && p.binding("Dodge")==200);
  check(!p.bind("Collect",200) && p.binding("Collect")==98);
  check(p.bind("Dodge",200) && p.binding("Dodge")==200);
  check(!p.bind("Nope",1));
  boolean threw=false;
  try { p.binding("Nope"); } catch(IllegalArgumentException e) { threw=true; }
  check(threw);
  p.deadZone=.3f; p.neutral[0]=.1f; p.neutral[3]=-.2f; p.invert[1]=true; p.triggerDeadZone=.15f;
  String text=p.serialize();
  MappingProfile q=MappingProfile.parse(text,DEFAULTS);
  check(q!=null && !q.repaired);
  check(q.binding("Dodge")==200 && q.binding("Collect")==98);
  check(q.deadZone==.3f && q.neutral[0]==.1f && q.neutral[3]==-.2f && q.invert[1] && !q.invert[0] && q.triggerDeadZone==.15f);
  check(q.serialize().equals(text));
  check(MappingProfile.parse(null,DEFAULTS)==null);
  check(MappingProfile.parse("",DEFAULTS)==null);
  check(MappingProfile.parse("MP2;96,97,98,99,100,101,102,103,104,105;0.2;0,0,0,0;0,0,0,0;0",DEFAULTS)==null);
  check(MappingProfile.parse("MP1;96,97;0.2;0,0,0,0;0,0,0,0;0",DEFAULTS)==null);
  check(MappingProfile.parse("MP1;96,97,98,99,100,101,102,103,104,105;0.2;0,0,0,0;0,0,0,0",DEFAULTS)==null);
  check(MappingProfile.parse("MP1;96,xx,98,99,100,101,102,103,104,105;0.2;0,0,0,0;0,0,0,0;0",DEFAULTS)==null);
  check(MappingProfile.parse("MP1;96,97,98,99,100,101,102,103,104,105;0.2;0,0,0,0;0,0,0,2;0",DEFAULTS)==null);
  check(MappingProfile.parse("MP1;96,97,98,99,100,101,102,103,104,105;zz;0,0,0,0;0,0,0,0;0",DEFAULTS)==null);
  MappingProfile extra=MappingProfile.parse(text+";future-field",DEFAULTS);
  check(extra!=null && extra.binding("Dodge")==200);
  MappingProfile dup=MappingProfile.parse("MP1;96,96,98,99,100,101,102,103,104,105;0.2;0,0,0,0;0,0,0,0;0",DEFAULTS);
  check(dup!=null && dup.repaired && dup.binding("Confirm")==96 && dup.binding("Dodge")==97 && !dup.hasOverlap());
  MappingProfile cal=MappingProfile.parse("MP1;96,97,98,99,100,101,102,103,104,105;5;2,0,0,0;0,0,0,0;9",DEFAULTS);
  check(cal!=null && cal.repaired && cal.deadZone==0f && cal.neutral[0]==0 && cal.triggerDeadZone==0);
  MappingProfile nan=MappingProfile.parse("MP1;96,97,98,99,100,101,102,103,104,105;NaN;0,0,0,0;0,0,0,0;0",DEFAULTS);
  check(nan!=null && nan.repaired && nan.deadZone==0f); // repaired dead zone defers to the global slider
  MappingProfile c=p.copy();
  c.bind("Confirm",300); c.neutral[0]=.9f;
  check(p.binding("Confirm")==96 && p.neutral[0]==.1f);
  check(p.toString().equals("{Confirm=96, Dodge=200, Collect=98, Soy sauce=99, Throw=100, Guard=101, Explore=102, Pause=103, Map=104, Charge=105, Lock on=107}"));
  System.out.println(checks+" mapping profile checks passed");
 }
}
