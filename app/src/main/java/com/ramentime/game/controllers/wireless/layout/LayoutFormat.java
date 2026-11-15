package com.ramentime.game.controllers.wireless.layout;

import com.ramentime.game.controllers.MappingProfile;
import java.util.*;

/** Controller layout format v1: parser, validator, and canonical
 * serializer. Android-free: pure java.util, JVM-tested like
 * ControllerMapper. This is the AUTHORITATIVE implementation of
 * docs/wireless/layout-format-v1.md; the Studio's JavaScript model mirrors
 * these rules and error codes, and disagreements resolve in favor of this
 * class. A layout is data: control positions and bindings only. It changes
 * no gameplay behavior and no input-manager behavior.
 *
 * Error model: fatal problems throw {@link LayoutException} carrying a named
 * code (E_*). Advisory problems are collected as {@link Warning}s on the
 * parsed layout (W_*). The action set is read from
 * {@link MappingProfile#ACTIONS} directly, so it can never drift from code.
 * Unknown fields are ignored with a warning (forward compatibility). */
public final class LayoutFormat {
 public static final String FORMAT_ID="ramen-layout";
 public static final int VERSION=1;
 public static final int MAX_INPUT_BYTES=65536;
 public static final int MAX_CONTROLS=64;
 public static final int MAX_NAME=64;
 public static final int MAX_ID=32;
 public static final int MAX_LABEL=24;

 public static final String[] TYPES={"stick","button","dpad","trigger"};
 public static final String[] ANCHORS={"top-left","top-center","top-right","center-left","center","center-right","bottom-left","bottom-center","bottom-right"};
 public static final String[] ORIENTATIONS={"landscape","portrait","any"};
 public static final String[] STICK_ROLES={"move","aim"};
 public static final String[] STICK_MODES={"fixed","floating"};
 public static final String[] STICK_CURVES={"linear","ease"};
 public static final String[] BUTTON_SHAPES={"circle","rounded-rect"};
 public static final String[] TRIGGER_SIDES={"left","right"};

 /** Fatal validation failure with a named error code (see the format doc). */
 public static final class LayoutException extends RuntimeException {
  private static final long serialVersionUID=1L;
  public final String code;
  LayoutException(String code,String message) { super(code+": "+message); this.code=code; }
  LayoutException(String code,String message,String where) { super(code+": "+where+": "+message); this.code=code; }
 }

 /** Advisory problem: the layout is accepted, the warning is reported. */
 public static final class Warning {
  public final String code;
  public final String message;
  Warning(String code,String message) { this.code=code; this.message=message; }
  @Override public String toString() { return code+": "+message; }
 }

 /** One parsed control. All fields are set by parse(): defaults applied,
  * label derived when absent. Mutable only during parsing; treat parsed
  * layouts as read-only. */
 public static final class Control {
  public String id;
  public String type;
  public String anchor="center";
  public double dx=0, dy=0;
  public double w, h;
  public double rotation=0;
  public double opacity=1;
  public String label;
  public boolean visible=true;
  public double hitScale=1;
  // stick
  public String role;
  public double deadZone=.2;
  public String mode="fixed";
  public String curve="linear";
  public double radius=.08;
  // button
  public String action;
  public String shape="circle";
  // dpad
  public boolean diagonals=true;
  // trigger
  public String side;
 }

 /** One parsed layout. */
 public static final class Layout {
  public String name;
  public String orientation="any";
  public final Map<String,String> meta=new LinkedHashMap<>();
  public final List<Control> controls=new ArrayList<>();
  public final List<Warning> warnings=new ArrayList<>();
 }

 private static boolean in(String[] set,String v) { for(String s:set) if(s.equals(v)) return true; return false; }
 private static double num(Object v,String code,String where,String field) {
  if(!(v instanceof Double)) throw new LayoutException(code,where,field+" must be a number");
  double d=(Double)v;
  if(!Double.isFinite(d)) throw new LayoutException(code,where,field+" must be finite");
  return d;
 }
 private static double ranged(Object v,double lo,double hi,boolean loExclusive,String where,String field) {
  double d=num(v,"E_RANGE",where,field);
  if((loExclusive?d<=lo:d<lo)||d>hi) throw new LayoutException("E_RANGE",where,field+" out of range ["+(loExclusive?"(": "[")+lo+", "+hi+"]: "+d);
  return d;
 }
 private static String str(Object v,String code,String where,String field) {
  if(!(v instanceof String)) throw new LayoutException(code,where,field+" must be a string");
  return (String)v;
 }
 private static boolean bool(Object v,String where,String field) {
  if(!(v instanceof Boolean)) throw new LayoutException("E_FIELD_TYPE",where,field+" must be a boolean");
  return (Boolean)v;
 }
 private static void defaultSize(Control c) {
  switch(c.type) {
   case "stick": c.w=.16; c.h=.30; break;
   case "button": c.w=.07; c.h=.13; break;
   case "dpad": c.w=.14; c.h=.26; break;
   default: c.w=.10; c.h=.08; break; // trigger
  }
 }
 private static void defaultLabel(Control c) {
  switch(c.type) {
   case "stick": c.label="move".equals(c.role)?"Move stick":"Aim stick"; break;
   case "button": c.label=c.action; break;
   case "dpad": c.label="D-pad"; break;
   default: c.label="left".equals(c.side)?"Left trigger":"Right trigger"; break;
  }
 }

 private static final Set<String> LAYOUT_FIELDS=new HashSet<>(Arrays.asList("format","version","name","orientation","meta","controls"));
 private static final Set<String> META_FIELDS=new HashSet<>(Arrays.asList("author","description","created","source"));
 private static final Set<String> COMMON_FIELDS=new HashSet<>(Arrays.asList("id","type","anchor","dx","dy","w","h","rotation","opacity","label","visible","hitScale"));
 private static final Set<String> STICK_FIELDS=new HashSet<>(Arrays.asList("role","deadZone","mode","curve","radius"));
 private static final Set<String> BUTTON_FIELDS=new HashSet<>(Arrays.asList("action","shape"));
 private static final Set<String> DPAD_FIELDS=new HashSet<>(Arrays.asList("diagonals"));
 private static final Set<String> TRIGGER_FIELDS=new HashSet<>(Arrays.asList("side"));

 /** Parse + validate a layout document. Throws LayoutException (named code)
  * on any fatal problem. Warnings land on the returned layout. The
  * unchecked casts below are guarded by instanceof checks on the JSON
  * graph nodes, whose value types are fixed by LayoutJson. */
 @SuppressWarnings("unchecked")
 public static Layout parse(String json) {
  if(json==null) throw new LayoutException("E_JSON","null input");
  if(json.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>MAX_INPUT_BYTES) throw new LayoutException("E_TOO_LARGE","input exceeds "+MAX_INPUT_BYTES+" bytes");
  Object root;
  try { root=LayoutJson.parse(json); } catch(LayoutJson.ParseException e) { throw new LayoutException("E_JSON",e.getMessage()); }
  if(!(root instanceof Map)) throw new LayoutException("E_FORMAT","top level must be a JSON object");
  Map<String,Object> obj=(Map<String,Object>)root;
  Layout layout=new Layout();
  for(String key:obj.keySet()) if(!LAYOUT_FIELDS.contains(key)) layout.warnings.add(new Warning("W_UNKNOWN_FIELD","unknown top-level field \""+key+"\" ignored"));
  Object format=obj.get("format");
  if(format==null) throw new LayoutException("E_FORMAT","missing \"format\"");
  if(!FORMAT_ID.equals(format)) throw new LayoutException("E_FORMAT","format must be \""+FORMAT_ID+"\"");
  Object version=obj.get("version");
  if(version==null) throw new LayoutException("E_VERSION","missing \"version\"");
  if(!(version instanceof Double)||((Double)version)!=VERSION) throw new LayoutException("E_VERSION","version must be integer "+VERSION);
  Object name=obj.get("name");
  if(name==null) throw new LayoutException("E_NAME","missing \"name\"");
  layout.name=str(name,"E_NAME","layout","name");
  if(layout.name.trim().isEmpty()||layout.name.length()>MAX_NAME) throw new LayoutException("E_NAME","name must be 1-"+MAX_NAME+" non-blank characters");
  if(obj.containsKey("orientation")) {
   layout.orientation=str(obj.get("orientation"),"E_ORIENTATION","layout","orientation");
   if(!in(ORIENTATIONS,layout.orientation)) throw new LayoutException("E_ORIENTATION","orientation must be landscape, portrait, or any");
  }
  if(obj.containsKey("meta")) {
   Object meta=obj.get("meta");
   if(!(meta instanceof Map)) throw new LayoutException("E_FIELD_TYPE","layout","meta must be an object");
   for(Map.Entry<String,Object> e:((Map<String,Object>)meta).entrySet()) {
    if(!META_FIELDS.contains(e.getKey())) { layout.warnings.add(new Warning("W_UNKNOWN_FIELD","unknown meta field \""+e.getKey()+"\" ignored")); continue; }
    layout.meta.put(e.getKey(),str(e.getValue(),"E_FIELD_TYPE","meta",e.getKey()));
   }
  }
  Object controls=obj.get("controls");
  if(controls==null) throw new LayoutException("E_CONTROLS","missing \"controls\"");
  if(!(controls instanceof List)) throw new LayoutException("E_CONTROLS","controls must be an array");
  List<Object> list=(List<Object>)controls;
  if(list.isEmpty()) throw new LayoutException("E_CONTROLS","controls must not be empty");
  if(list.size()>MAX_CONTROLS) throw new LayoutException("E_CONTROLS","at most "+MAX_CONTROLS+" controls");
  Set<String> ids=new HashSet<>();
  for(int i=0;i<list.size();i++) {
   Object entry=list.get(i);
   if(!(entry instanceof Map)) throw new LayoutException("E_CONTROL","controls["+i+"] must be an object");
   layout.controls.add(parseControl((Map<String,Object>)entry,i,layout,ids));
  }
  warnGeometry(layout);
  return layout;
 }

 private static Control parseControl(Map<String,Object> obj,int index,Layout layout,Set<String> ids) {
  String where="controls["+index+"]";
  Control c=new Control();
  Object id=obj.get("id");
  if(id==null) throw new LayoutException("E_CONTROL_ID",where,"missing \"id\"");
  c.id=str(id,"E_CONTROL_ID",where,"id");
  if(c.id.trim().isEmpty()||c.id.length()>MAX_ID) throw new LayoutException("E_CONTROL_ID",where,"id must be 1-"+MAX_ID+" non-blank characters");
  if(!ids.add(c.id)) throw new LayoutException("E_CONTROL_ID",where,"duplicate id \""+c.id+"\"");
  where="control \""+c.id+"\"";
  Object type=obj.get("type");
  if(type==null) throw new LayoutException("E_CONTROL_TYPE",where,"missing \"type\"");
  c.type=str(type,"E_CONTROL_TYPE",where,"type");
  if(!in(TYPES,c.type)) throw new LayoutException("E_CONTROL_TYPE",where,"unknown type \""+c.type+"\"");
  Set<String> known=new HashSet<>(COMMON_FIELDS);
  switch(c.type) {
   case "stick": known.addAll(STICK_FIELDS); break;
   case "button": known.addAll(BUTTON_FIELDS); break;
   case "dpad": known.addAll(DPAD_FIELDS); break;
   default: known.addAll(TRIGGER_FIELDS); break;
  }
  for(String key:obj.keySet()) if(!known.contains(key)) layout.warnings.add(new Warning("W_UNKNOWN_FIELD",where+": field \""+key+"\" does not apply to type \""+c.type+"\" and is ignored"));
  if(obj.containsKey("anchor")) {
   c.anchor=str(obj.get("anchor"),"E_ANCHOR",where,"anchor");
   if(!in(ANCHORS,c.anchor)) throw new LayoutException("E_ANCHOR",where,"unknown anchor \""+c.anchor+"\"");
  }
  if(obj.containsKey("dx")) c.dx=ranged(obj.get("dx"),-1,1,false,where,"dx");
  if(obj.containsKey("dy")) c.dy=ranged(obj.get("dy"),-1,1,false,where,"dy");
  defaultSize(c);
  if(obj.containsKey("w")) c.w=ranged(obj.get("w"),0,1,true,where,"w");
  if(obj.containsKey("h")) c.h=ranged(obj.get("h"),0,1,true,where,"h");
  if(obj.containsKey("rotation")) c.rotation=ranged(obj.get("rotation"),0,360,false,where,"rotation");
  if(obj.containsKey("opacity")) c.opacity=ranged(obj.get("opacity"),0,1,false,where,"opacity");
  if(obj.containsKey("visible")) c.visible=bool(obj.get("visible"),where,"visible");
  if(obj.containsKey("hitScale")) c.hitScale=ranged(obj.get("hitScale"),.5,2,false,where,"hitScale");
  if(obj.containsKey("label")) {
   c.label=str(obj.get("label"),"E_FIELD_TYPE",where,"label");
   if(c.label.length()>MAX_LABEL) throw new LayoutException("E_RANGE",where,"label must be at most "+MAX_LABEL+" characters");
  }
  switch(c.type) {
   case "stick": {
    Object role=obj.get("role");
    if(role==null) throw new LayoutException("E_ROLE",where,"stick requires \"role\"");
    c.role=str(role,"E_ROLE",where,"role");
    if(!in(STICK_ROLES,c.role)) throw new LayoutException("E_ROLE",where,"role must be move or aim");
    if(obj.containsKey("deadZone")) c.deadZone=ranged(obj.get("deadZone"),0,.9,false,where,"deadZone");
    if(obj.containsKey("mode")) {
     c.mode=str(obj.get("mode"),"E_RANGE",where,"mode");
     if(!in(STICK_MODES,c.mode)) throw new LayoutException("E_RANGE",where,"mode must be fixed or floating");
    }
    if(obj.containsKey("curve")) {
     c.curve=str(obj.get("curve"),"E_RANGE",where,"curve");
     if(!in(STICK_CURVES,c.curve)) throw new LayoutException("E_RANGE",where,"curve must be linear or ease");
    }
    if(obj.containsKey("radius")) c.radius=ranged(obj.get("radius"),0,.5,true,where,"radius");
    break;
   }
   case "button": {
    Object action=obj.get("action");
    if(action==null) throw new LayoutException("E_ACTION",where,"button requires \"action\"");
    c.action=str(action,"E_ACTION",where,"action");
    if(MappingProfile.indexOf(c.action)<0) throw new LayoutException("E_ACTION",where,"unknown action \""+c.action+"\" (must be one of the MappingProfile actions)");
    if(obj.containsKey("shape")) {
     c.shape=str(obj.get("shape"),"E_RANGE",where,"shape");
     if(!in(BUTTON_SHAPES,c.shape)) throw new LayoutException("E_RANGE",where,"shape must be circle or rounded-rect");
    }
    break;
   }
   case "dpad": {
    if(obj.containsKey("diagonals")) c.diagonals=bool(obj.get("diagonals"),where,"diagonals");
    break;
   }
   default: {
    Object side=obj.get("side");
    if(side==null) throw new LayoutException("E_SIDE",where,"trigger requires \"side\"");
    c.side=str(side,"E_SIDE",where,"side");
    if(!in(TRIGGER_SIDES,c.side)) throw new LayoutException("E_SIDE",where,"side must be left or right");
    break;
   }
  }
  if(c.label==null) defaultLabel(c);
  return c;
 }

 /** Anchor point in normalized coordinates. Returns {x, y}. */
 public static double[] anchorPoint(String anchor) {
  switch(anchor) {
   case "top-left": return new double[]{0,.0};
   case "top-center": return new double[]{.5,0};
   case "top-right": return new double[]{1,0};
   case "center-left": return new double[]{0,.5};
   case "center": return new double[]{.5,.5};
   case "center-right": return new double[]{1,.5};
   case "bottom-left": return new double[]{0,1};
   case "bottom-center": return new double[]{.5,1};
   default: return new double[]{1,1}; // bottom-right
  }
 }

 /** Visual rect in NORMALIZED coordinates: {left, top, right, bottom}.
  * Center = anchor point + (dx, dy); rect extends w/2, h/2 about the center. */
 public static double[] rect(Control c) {
  double[] a=anchorPoint(c.anchor);
  double cx=a[0]+c.dx, cy=a[1]+c.dy;
  return new double[]{cx-c.w/2,cy-c.h/2,cx+c.w/2,cy+c.h/2};
 }

 /** Visual rect in pixels for a viewport of the given size. */
 public static double[] rectPx(Control c,double viewportW,double viewportH) {
  double[] r=rect(c);
  return new double[]{r[0]*viewportW,r[1]*viewportH,r[2]*viewportW,r[3]*viewportH};
 }

 /** Touch hitbox in normalized coordinates: visual rect scaled by hitScale
  * about its center, then replaced by its axis-aligned bounding box when
  * rotation is nonzero (rotation is visual only). */
 public static double[] hitRect(Control c) {
  double[] r=rect(c);
  double cx=(r[0]+r[2])/2, cy=(r[1]+r[3])/2;
  double hw=(r[2]-r[0])/2*c.hitScale, hh=(r[3]-r[1])/2*c.hitScale;
  if(c.rotation!=0) {
   double rad=Math.toRadians(c.rotation%180);
   double cos=Math.abs(Math.cos(rad)), sin=Math.abs(Math.sin(rad));
   double nhw=hw*cos+hh*sin, nhh=hw*sin+hh*cos;
   hw=nhw; hh=nhh;
  }
  return new double[]{cx-hw,cy-hh,cx+hw,cy+hh};
 }

 private static void warnGeometry(Layout layout) {
  List<Control> visible=new ArrayList<>();
  for(Control c:layout.controls) if(c.visible) visible.add(c);
  for(Control c:visible) {
   double[] r=rect(c);
   if(r[0]<0||r[1]<0||r[2]>1||r[3]>1) layout.warnings.add(new Warning("W_OFFSCREEN","control \""+c.id+"\" extends beyond the viewport"));
  }
  for(int i=0;i<visible.size();i++) for(int j=i+1;j<visible.size();j++) {
   double[] a=rect(visible.get(i)), b=rect(visible.get(j));
   if(a[0]<b[2]&&b[0]<a[2]&&a[1]<b[3]&&b[1]<a[3])
    layout.warnings.add(new Warning("W_OVERLAP","controls \""+visible.get(i).id+"\" and \""+visible.get(j).id+"\" overlap"));
  }
 }

 private static Map<String,Object> controlMap(Control c) {
  Map<String,Object> m=new LinkedHashMap<>();
  m.put("id",c.id);
  m.put("type",c.type);
  m.put("anchor",c.anchor);
  m.put("dx",c.dx);
  m.put("dy",c.dy);
  m.put("w",c.w);
  m.put("h",c.h);
  m.put("rotation",c.rotation);
  m.put("opacity",c.opacity);
  m.put("label",c.label);
  m.put("visible",c.visible);
  m.put("hitScale",c.hitScale);
  switch(c.type) {
   case "stick":
    m.put("role",c.role);
    m.put("deadZone",c.deadZone);
    m.put("mode",c.mode);
    m.put("curve",c.curve);
    m.put("radius",c.radius);
    break;
   case "button":
    m.put("action",c.action);
    m.put("shape",c.shape);
    break;
   case "dpad":
    m.put("diagonals",c.diagonals);
    break;
   default:
    m.put("side",c.side);
    break;
  }
  return m;
 }

 /** Canonical serialization: fixed key order, defaults applied, 2-space
  * pretty form. Deterministic: the same layout always serializes to the
  * same bytes. */
 public static String serialize(Layout layout) {
  Map<String,Object> root=new LinkedHashMap<>();
  root.put("format",FORMAT_ID);
  root.put("version",(double)VERSION);
  root.put("name",layout.name);
  root.put("orientation",layout.orientation);
  Map<String,Object> meta=new LinkedHashMap<>();
  for(String key:new String[]{"author","description","created","source"}) if(layout.meta.containsKey(key)) meta.put(key,layout.meta.get(key));
  root.put("meta",meta);
  List<Object> controls=new ArrayList<>();
  for(Control c:layout.controls) controls.add(controlMap(c));
  root.put("controls",controls);
  return LayoutJson.stringifyPretty(root);
 }
}
