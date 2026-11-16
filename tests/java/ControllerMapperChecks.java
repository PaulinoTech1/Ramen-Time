import com.ramentime.game.controllers.ControllerMapper;
import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.NormalizedGamepad;
import java.util.*;

public final class ControllerMapperChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 static void near(float got,float want) { checks++; if(Math.abs(got-want)>1e-5f) throw new AssertionError("check "+checks+": got "+got+" want "+want); }
 static final int[] DEFAULTS={96,97,98,99,100,101,102,103,104,105,107}; // 107: Lock on (R3), DualSense build 1
 static Map<Integer,Float> raw(Object... kv) { Map<Integer,Float> m=new HashMap<>(); for(int i=0;i<kv.length;i+=2) m.put((Integer)kv[i],((Number)kv[i+1]).floatValue()); return m; }
 static Map<Integer,ControllerMapper.AxisRange> ranges(Object... kv) { Map<Integer,ControllerMapper.AxisRange> m=new HashMap<>(); for(int i=0;i<kv.length;i+=2) m.put((Integer)kv[i],(ControllerMapper.AxisRange)kv[i+1]); return m; }
 static ControllerMapper.AxisRange stick() { return new ControllerMapper.AxisRange(-1,1,0); }
 static ControllerMapper.AxisRange trigger() { return new ControllerMapper.AxisRange(0,1,0); }
 public static void main(String[] args) {
  check(NormalizedGamepad.AXIS_X==0 && NormalizedGamepad.AXIS_Y==1 && NormalizedGamepad.AXIS_Z==11);
  check(NormalizedGamepad.AXIS_RX==12 && NormalizedGamepad.AXIS_RY==13 && NormalizedGamepad.AXIS_RZ==14);
  check(NormalizedGamepad.AXIS_HAT_X==15 && NormalizedGamepad.AXIS_HAT_Y==16);
  check(NormalizedGamepad.AXIS_LTRIGGER==17 && NormalizedGamepad.AXIS_RTRIGGER==18);
  check(NormalizedGamepad.AXIS_GAS==22 && NormalizedGamepad.AXIS_BRAKE==23);
  MappingProfile def=new MappingProfile(DEFAULTS);
  Map<Integer,ControllerMapper.AxisRange> sticks=ranges(0,stick(),1,stick(),11,stick(),14,stick());
  NormalizedGamepad g=ControllerMapper.map(raw(0,.5f),sticks,def,.2f);
  near(g.stickX,.375f);
  near(ControllerMapper.map(raw(0,.1f),sticks,def,.2f).stickX,0);
  near(ControllerMapper.map(raw(0,-.5f),sticks,def,.2f).stickX,-.375f);
  near(ControllerMapper.map(raw(0,1f),sticks,def,.2f).stickX,1);
  near(ControllerMapper.map(raw(0,-1f),sticks,def,.2f).stickX,-1);
  near(ControllerMapper.map(raw(0,Float.NaN),sticks,def,.2f).stickX,0);
  Map<Integer,ControllerMapper.AxisRange> flat=ranges(0,new ControllerMapper.AxisRange(-1,1,.3f));
  near(ControllerMapper.map(raw(0,.25f),flat,def,.2f).stickX,0);
  near(ControllerMapper.map(raw(0,.5f),flat,def,.2f).stickX,(.5f-.3f)/.7f);
  MappingProfile cal=new MappingProfile(DEFAULTS);
  cal.neutral[0]=.1f;
  near(ControllerMapper.map(raw(0,.6f),sticks,cal,.2f).stickX,.375f);
  MappingProfile inv=new MappingProfile(DEFAULTS);
  inv.invert[0]=true;
  near(ControllerMapper.map(raw(0,.5f),sticks,inv,.2f).stickX,-.375f);
  MappingProfile dz=new MappingProfile(DEFAULTS);
  dz.deadZone=.4f;
  near(ControllerMapper.map(raw(0,.5f),sticks,dz,.2f).stickX,(.5f-.4f)/.6f);
  Map<Integer,ControllerMapper.AxisRange> rxOnly=ranges(0,stick(),1,stick(),12,stick(),13,stick());
  NormalizedGamepad rx=ControllerMapper.map(raw(12,.5f,13,-.5f),rxOnly,def,.2f);
  near(rx.aimX,.375f); near(rx.aimY,-.375f);
  check(rx.aimXSource==12 && rx.aimYSource==13);
  Map<Integer,Float> rxMap=rx.toAxisMap();
  near(rxMap.get(11),.375f); near(rxMap.get(12),.375f); near(rxMap.get(14),-.375f); near(rxMap.get(13),-.375f);
  NormalizedGamepad both=ControllerMapper.map(raw(11,.8f,12,.2f),ranges(11,stick(),12,stick()),def,.2f);
  near(both.aimX,.75f);
  check(both.aimXSource==11 && !both.toAxisMap().containsKey(12));
  NormalizedGamepad none=ControllerMapper.map(Collections.emptyMap(),Collections.emptyMap(),def,.2f);
  check(none.stickX==0 && none.aimX==0 && none.triggerL==0 && none.aimXSource==-1 && none.triggerLSource==-1);
  Map<Integer,ControllerMapper.AxisRange> brakeGas=ranges(23,trigger(),22,trigger());
  NormalizedGamepad bg=ControllerMapper.map(raw(23,.5f,22,.25f),brakeGas,def,.2f);
  near(bg.triggerL,.5f); near(bg.triggerR,.25f);
  check(bg.triggerLSource==23 && bg.triggerRSource==22);
  Map<Integer,Float> bgMap=bg.toAxisMap();
  near(bgMap.get(17),.5f); near(bgMap.get(23),.5f); near(bgMap.get(18),.25f); near(bgMap.get(22),.25f);
  Map<Integer,ControllerMapper.AxisRange> wide=ranges(17,new ControllerMapper.AxisRange(0,255,0));
  near(ControllerMapper.map(raw(17,127.5f),wide,def,.2f).triggerL,.5f);
  Map<Integer,ControllerMapper.AxisRange> trig=ranges(17,trigger(),18,trigger());
  MappingProfile tdz=new MappingProfile(DEFAULTS);
  tdz.triggerDeadZone=.1f;
  near(ControllerMapper.map(raw(17,.05f),trig,tdz,.2f).triggerL,0);
  near(ControllerMapper.map(raw(17,.55f),trig,tdz,.2f).triggerL,.5f);
  near(ControllerMapper.map(raw(17,2f),trig,def,.2f).triggerL,1);
  Map<Integer,ControllerMapper.AxisRange> hats=ranges(15,stick(),16,stick());
  near(ControllerMapper.map(raw(15,.6f,16,-.6f),hats,def,.2f).hatX,1);
  near(ControllerMapper.map(raw(15,.6f,16,-.6f),hats,def,.2f).hatY,-1);
  near(ControllerMapper.map(raw(15,.5f),hats,def,.2f).hatX,0);
  near(ControllerMapper.map(raw(16,-.5f),hats,def,.2f).hatY,0);
  Map<Integer,ControllerMapper.AxisRange> zero=ranges(0,new ControllerMapper.AxisRange(0,0,0),17,new ControllerMapper.AxisRange(1,1,0));
  NormalizedGamepad z=ControllerMapper.map(raw(0,.5f,17,.5f),zero,def,.2f);
  check(z.stickX==0 && z.triggerL==0);
  System.out.println(checks+" controller mapper checks passed");
 }
}
