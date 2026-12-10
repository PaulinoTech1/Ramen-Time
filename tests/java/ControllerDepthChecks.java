import com.ramentime.game.controllers.Assignments;
import com.ramentime.game.controllers.CalibrationWizard;
import com.ramentime.game.controllers.ControllerMapper;
import com.ramentime.game.controllers.ControllerRegistry;
import com.ramentime.game.controllers.DeviceRecord;
import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.NormalizedGamepad;
import com.ramentime.game.controllers.PadLabels;
import java.util.*;

/** Controller depth audit (2026-12-09): pad-family button naming,
 * dead-zone slider reach, bindable-key policy, reserved-slot honesty. */
public final class ControllerDepthChecks {
 static int checks;
 static void check(boolean pass,String what) { checks++; if(!pass) throw new AssertionError("check "+checks+": "+what); }
 static final int[] DEFAULTS={96,97,99,100,103,102,104,108,188,105,107};
 // Android KeyEvent gamepad codes: A96 B97 X99 Y100 L1 102 R1 103 L2 104 R2 105
 // THUMBL106 THUMBR107 START108 SELECT109 MODE110 BUTTON_1 188
 public static void main(String[] args) {
  // Pad family by vendor id: Sony 0x054C, Microsoft 0x045E, Nintendo 0x057E.
  check(PadLabels.family(0x054C)==PadLabels.Family.SONY,"sony vendor");
  check(PadLabels.family(0x045E)==PadLabels.Family.XBOX,"microsoft vendor");
  check(PadLabels.family(0x057E)==PadLabels.Family.NINTENDO,"nintendo vendor");
  check(PadLabels.family(0x1234)==PadLabels.Family.GENERIC,"unknown vendor generic");
  check(PadLabels.family(0)==PadLabels.Family.GENERIC,"zero vendor generic");
  // Sony naming unchanged from the shipped prompts.
  check(PadLabels.label(PadLabels.Family.SONY,96).equals("X"),"sony cross");
  check(PadLabels.label(PadLabels.Family.SONY,97).equals("Circle"),"sony circle");
  check(PadLabels.label(PadLabels.Family.SONY,99).equals("Square"),"sony square");
  check(PadLabels.label(PadLabels.Family.SONY,100).equals("Triangle"),"sony triangle");
  check(PadLabels.label(PadLabels.Family.SONY,102).equals("L1"),"sony l1");
  check(PadLabels.label(PadLabels.Family.SONY,105).equals("R2"),"sony r2");
  // Xbox: the bottom button is A, not X; Square/Circle/Triangle do not exist.
  check(PadLabels.label(PadLabels.Family.XBOX,96).equals("A"),"xbox a");
  check(PadLabels.label(PadLabels.Family.XBOX,97).equals("B"),"xbox b");
  check(PadLabels.label(PadLabels.Family.XBOX,99).equals("X"),"xbox x");
  check(PadLabels.label(PadLabels.Family.XBOX,100).equals("Y"),"xbox y");
  check(PadLabels.label(PadLabels.Family.XBOX,102).equals("LB"),"xbox lb");
  check(PadLabels.label(PadLabels.Family.XBOX,105).equals("RT"),"xbox rt");
  check(PadLabels.label(PadLabels.Family.XBOX,108).equals("Menu"),"xbox menu");
  check(PadLabels.label(PadLabels.Family.XBOX,109).equals("View"),"xbox view");
  // Nintendo Pro: labels sit swapped against Android position codes.
  check(PadLabels.label(PadLabels.Family.NINTENDO,96).equals("B"),"nintendo bottom b");
  check(PadLabels.label(PadLabels.Family.NINTENDO,97).equals("A"),"nintendo right a");
  check(PadLabels.label(PadLabels.Family.NINTENDO,99).equals("Y"),"nintendo left y");
  check(PadLabels.label(PadLabels.Family.NINTENDO,100).equals("X"),"nintendo top x");
  check(PadLabels.label(PadLabels.Family.NINTENDO,104).equals("ZL"),"nintendo zl");
  check(PadLabels.label(PadLabels.Family.NINTENDO,108).equals("+"),"nintendo plus");
  // Generic pads get Android letter naming, never PlayStation shapes.
  check(PadLabels.label(PadLabels.Family.GENERIC,96).equals("A"),"generic a");
  check(PadLabels.label(PadLabels.Family.GENERIC,99).equals("X"),"generic x");
  // Unknown keycodes fall back to a neutral name, never null/empty.
  check(!PadLabels.label(PadLabels.Family.XBOX,999).isEmpty(),"unknown key named");
  check(PadLabels.label(PadLabels.Family.SONY,188).equals("Button 1"),"button 1 named");

  // Dead zone: a fresh profile must not floor the global slider. The
  // profile dead zone is a calibrated per-device raise only; 0 = use global.
  MappingProfile fresh=new MappingProfile(DEFAULTS);
  check(fresh.deadZone==0f,"fresh profile dead zone defers to global");
  Map<Integer,ControllerMapper.AxisRange> sticks=new HashMap<>();
  sticks.put(0,new ControllerMapper.AxisRange(-1,1,0));
  Map<Integer,Float> raw=new HashMap<>(); raw.put(0,.15f);
  NormalizedGamepad g=ControllerMapper.map(raw,sticks,fresh,.1f);
  check(g.stickX>0,"slider at 10% lets a 15% deflection through");
  check(ControllerMapper.map(raw,sticks,fresh,.2f).stickX==0,"slider at 20% still gates 15%");
  MappingProfile calibrated=new MappingProfile(DEFAULTS);
  calibrated.deadZone=.3f;
  check(ControllerMapper.map(raw,sticks,calibrated,.1f).stickX==0,"calibrated raise still wins");

  // Bindable keys: gamepad buttons only. D-pad, MODE, and keyboard keys
  // must not be capturable as action bindings (nav would strand).
  check(MappingProfile.isBindableKey(96),"button a bindable");
  check(MappingProfile.isBindableKey(105),"r2 bindable");
  check(MappingProfile.isBindableKey(107),"r3 bindable");
  check(MappingProfile.isBindableKey(188),"button 1 bindable");
  check(!MappingProfile.isBindableKey(19),"dpad up not bindable");
  check(!MappingProfile.isBindableKey(110),"mode not bindable");
  check(!MappingProfile.isBindableKey(66),"enter not bindable");
  check(!MappingProfile.isBindableKey(0),"zero not bindable");

  // Reserved-slot honesty: the join path can name a still-reserved slot
  // for the same identity instead of silently taking a fresh one.
  Assignments a=new Assignments();
  check(a.join(10,"pad:1",true)==0,"first join slot 0");
  a.disconnect(10);
  check(a.reservedSlotFor("pad:1")==0,"reserved slot found");
  check(a.reservedSlotFor("pad:2")==-1,"unknown identity no reserved slot");
  check(a.reservedSlotFor(null)==-1,"null identity safe");
  int freshSlot=a.join(11,"pad:1",false); // ambiguous twin: fresh slot, fail-closed
  check(freshSlot==1,"ambiguous twin takes fresh slot");
  check(a.reservedSlotFor("pad:1")==0,"original reservation still named");

  // Depth 3: invalid devices/identities fail closed. -1 is the
  // disconnected marker, never a device that can join or hold a slot.
  Assignments inv=new Assignments();
  check(inv.join(10,"pad:1",true)==0,"depth3 join");
  inv.disconnect(10);
  check(inv.slot(-1)==-1,"disconnected marker holds no slot");
  check(inv.join(-1,"pad:1",true)==-1,"negative device cannot join");
  check(inv.join(50,null,true)==-1,"null identity cannot join");
  check(inv.join(50,"",true)==-1,"empty identity cannot join");
  check(!inv.reclaim(0,-1,"pad:1"),"negative device cannot reclaim");
  check(!inv.reclaim(0,51,null),"null identity cannot reclaim");
  inv.release(-1); inv.release(12);
  check(inv.reservedSlotFor("pad:1")==0,"invalid release calls change nothing");

  // Calibration capture obeys the same bindable-key policy as remap:
  // D-pad/MODE presses are refused honestly and do not advance.
  MappingProfile wizStart=new MappingProfile(DEFAULTS);
  wizStart.deadZone=Float.NaN;
  CalibrationWizard wiz=new CalibrationWizard(wizStart);
  Map<Integer,Float> rest=new HashMap<>(); rest.put(0,2f); rest.put(1,2f); rest.put(11,0f); rest.put(14,0f);
  check(wiz.feedAxes(rest) && wiz.next(),"wizard left stick");
  Map<Integer,Float> restAim=new HashMap<>(); restAim.put(0,0f); restAim.put(1,0f); restAim.put(11,2f); restAim.put(14,2f);
  check(wiz.feedAxes(restAim) && wiz.next(),"wizard right stick");
  check(wiz.feedAxes(rest) && wiz.next(),"wizard triggers");
  check("Confirm".equals(wiz.currentButtonAction()),"wizard at Confirm");
  check(!wiz.feedKey(19) && "Confirm".equals(wiz.currentButtonAction()),"wizard refuses D-pad");
  check(wiz.status().contains("cannot be bound"),"wizard refusal is honest");
  check(!wiz.feedKey(110) && "Confirm".equals(wiz.currentButtonAction()),"wizard refuses MODE");
  check(wiz.feedKey(96),"wizard accepts gamepad button");
  while(wiz.currentButtonAction()!=null) wiz.skipButton();
  check(wiz.next() && wiz.next() && wiz.result()!=null,"wizard completes");
  check(Float.isFinite(wiz.result().deadZone) && wiz.result().neutral[0]==1f,"wizard result sanitized");

  // Non-finite calibration values never propagate NaN into input.
  MappingProfile nanProfile=new MappingProfile(DEFAULTS);
  nanProfile.deadZone=Float.NaN; nanProfile.neutral[0]=Float.NaN; nanProfile.triggerDeadZone=Float.NaN;
  Map<Integer,ControllerMapper.AxisRange> axes=new HashMap<>();
  axes.put(0,new ControllerMapper.AxisRange(-1,1,Float.NaN));
  axes.put(18,new ControllerMapper.AxisRange(0,1,0));
  Map<Integer,Float> half=new HashMap<>(); half.put(0,.5f); half.put(18,.5f);
  NormalizedGamepad ng=ControllerMapper.map(half,axes,nanProfile,Float.NaN);
  check(Float.isFinite(ng.stickX) && ng.stickX>0,"NaN dead zones do not kill stick");
  check(ng.triggerR==.5f,"NaN trigger dead zone reads as none");

  // MODE has a printed name on every family, never "Button 110".
  check(PadLabels.label(PadLabels.Family.SONY,110).equals("PS"),"sony PS button");
  check(PadLabels.label(PadLabels.Family.XBOX,110).equals("Xbox"),"xbox button");
  check(PadLabels.label(PadLabels.Family.NINTENDO,110).equals("Home"),"nintendo home");
  check(PadLabels.label(PadLabels.Family.GENERIC,110).equals("Mode"),"generic mode");

  // Registry seats count only real slots 0..11.
  ControllerRegistry reg=new ControllerRegistry();
  DeviceRecord seated=new DeviceRecord(1,"pad",1,2,"a"); seated.slot=11;
  DeviceRecord bogus=new DeviceRecord(2,"pad",1,3,"b"); bogus.slot=99;
  reg.synchronize(Arrays.asList(seated,bogus));
  check(reg.joinedCount()==1,"out-of-range slot holds no seat");
  System.out.println("ControllerDepthChecks: "+checks+" checks PASS");
 }
}
