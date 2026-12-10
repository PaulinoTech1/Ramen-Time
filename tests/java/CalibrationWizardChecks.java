import com.ramentime.game.controllers.CalibrationWizard;
import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.NormalizedGamepad;
import java.util.*;

public final class CalibrationWizardChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 static final int[] DEFAULTS={96,97,98,99,100,101,102,103,104,105,107}; // 107: Lock on (R3), DualSense build 1
 static Map<Integer,Float> sample(float x,float y,float ax,float ay,float tl,float tr,float hx,float hy) {
  Map<Integer,Float> m=new HashMap<>();
  m.put(NormalizedGamepad.AXIS_X,x); m.put(NormalizedGamepad.AXIS_Y,y);
  m.put(NormalizedGamepad.AXIS_Z,ax); m.put(NormalizedGamepad.AXIS_RZ,ay);
  m.put(NormalizedGamepad.AXIS_LTRIGGER,tl); m.put(NormalizedGamepad.AXIS_RTRIGGER,tr);
  m.put(NormalizedGamepad.AXIS_HAT_X,hx); m.put(NormalizedGamepad.AXIS_HAT_Y,hy);
  return m;
 }
 public static void main(String[] args) {
  MappingProfile start=new MappingProfile(DEFAULTS);
  CalibrationWizard w=new CalibrationWizard(start);
  check(w.step()==CalibrationWizard.Step.LEFT_STICK);
  check(w.result()==null);
  check(!w.next());
  check(!w.feedKey(200));
  check(w.currentButtonAction()==null);
  check(!w.feedAxes(sample(0,0,.8f,0,0,0,0,0)));
  check(w.status().equals("Move one stick at a time"));
  check(!w.next());
  check(w.feedAxes(sample(.1f,-.05f,0,0,0,0,0,0)));
  check(w.feedAxes(sample(.1f,-.05f,0,0,0,0,0,0)));
  check(w.feedAxes(sample(.1f,-.05f,0,0,0,0,0,0)));
  check(w.next() && w.step()==CalibrationWizard.Step.RIGHT_STICK);
  check(!w.feedAxes(sample(.8f,0,0,0,0,0,0,0)));
  check(w.feedAxes(sample(0,0,.02f,.03f,0,0,0,0)));
  check(w.feedAxes(sample(0,0,.02f,.03f,0,0,0,0)));
  check(w.next() && w.step()==CalibrationWizard.Step.TRIGGERS);
  check(w.feedAxes(sample(0,0,0,0,.02f,.01f,0,0)));
  check(w.next() && w.step()==CalibrationWizard.Step.BUTTONS);
  check(w.currentButtonAction().equals("Confirm"));
  check(w.feedKey(200) && w.currentButtonAction().equals("Dodge"));
  check(!w.feedKey(200) && w.currentButtonAction().equals("Dodge"));
  check(w.skipButton() && w.currentButtonAction().equals("Collect"));
  for(int i=2;i<MappingProfile.ACTIONS.length;i++) check(w.feedKey(188+i)); // BUTTON_3.. bindable capture keys
  check(w.step()==CalibrationWizard.Step.DPAD);
  check(!w.dpadSeen());
  check(w.feedAxes(sample(0,0,0,0,0,0,1,0)));
  check(w.dpadSeen());
  check(w.next() && w.step()==CalibrationWizard.Step.NEUTRAL);
  check(!w.neutralWarned());
  check(w.feedAxes(sample(0,0,0,0,0,0,0,0)));
  check(w.next() && w.step()==CalibrationWizard.Step.DONE);
  MappingProfile done=w.result();
  check(done!=null);
  check(Math.abs(done.neutral[0]-.1f)<1e-6f && Math.abs(done.neutral[1]+.05f)<1e-6f);
  check(Math.abs(done.neutral[2]-.02f)<1e-6f && Math.abs(done.neutral[3]-.03f)<1e-6f);
  check(done.deadZone>=.05f);
  check(Math.abs(done.triggerDeadZone-.07f)<1e-6f);
  check(done.binding("Confirm")==200 && done.binding("Dodge")==97 && done.binding("Collect")==190);
  check(start.neutral[0]==0 && start.binding("Confirm")==96);
  check(w.feedAxes(sample(0,0,0,0,0,0,0,0)));
  check(!w.feedKey(1) && !w.next());
  CalibrationWizard warn=new CalibrationWizard(start);
  warn.feedAxes(sample(0,0,0,0,0,0,0,0)); warn.next();
  warn.feedAxes(sample(0,0,0,0,0,0,0,0)); warn.next();
  warn.feedAxes(sample(0,0,0,0,.6f,.6f,0,0)); warn.next();
  for(int i=0;i<MappingProfile.ACTIONS.length;i++) warn.skipButton();
  warn.next();
  warn.feedAxes(sample(.5f,0,0,0,0,0,0,0));
  check(warn.neutralWarned());
  check(warn.next() && warn.step()==CalibrationWizard.Step.DONE && warn.result()!=null);
  check(warn.result().triggerDeadZone==.5f);
  CalibrationWizard cx=new CalibrationWizard(start);
  cx.feedAxes(sample(0,0,0,0,0,0,0,0)); cx.next();
  cx.cancel();
  check(cx.result()==null && !cx.next() && !cx.feedKey(1));
  MappingProfile inverted=new MappingProfile(DEFAULTS);
  inverted.invert[0]=true; inverted.invert[3]=true;
  CalibrationWizard inv=new CalibrationWizard(inverted);
  inv.feedAxes(sample(0,0,0,0,0,0,0,0)); inv.next();
  inv.feedAxes(sample(0,0,0,0,0,0,0,0)); inv.next();
  inv.feedAxes(sample(0,0,0,0,0,0,0,0)); inv.next();
  for(int i=0;i<MappingProfile.ACTIONS.length;i++) inv.skipButton();
  inv.next(); inv.next();
  check(inv.result()!=null && inv.result().invert[0] && !inv.result().invert[1] && !inv.result().invert[2] && inv.result().invert[3]);
  check(inverted.invert[0] && inverted.invert[3]);
  System.out.println(checks+" calibration wizard checks passed");
 }
}
