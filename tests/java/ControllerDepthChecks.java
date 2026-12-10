import com.ramentime.game.controllers.Assignments;
import com.ramentime.game.controllers.ControllerMapper;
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
  System.out.println("ControllerDepthChecks: "+checks+" checks PASS");
 }
}
