import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.wireless.layout.LayoutFormat;
import com.ramentime.game.controllers.wireless.layout.LayoutJson;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class LayoutFormatChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 static void near(double got,double want) { checks++; if(Math.abs(got-want)>1e-9) throw new AssertionError("check "+checks+": got "+got+" want "+want); }
 static void eq(String got,String want) { checks++; if(!got.equals(want)) throw new AssertionError("check "+checks+": got ["+got+"] want ["+want+"]"); }
 static void expectError(String code,String json) {
  checks++;
  try { LayoutFormat.parse(json); } catch(LayoutFormat.LayoutException e) { if(!code.equals(e.code)) throw new AssertionError("check "+checks+": got code "+e.code+" want "+code+" for "+json); return; }
  throw new AssertionError("check "+checks+": expected "+code+" for "+json);
 }
 static Path repoRoot() {
  Path p=Paths.get(System.getProperty("user.dir")).toAbsolutePath();
  for(int i=0;i<6;i++) {
   if(Files.isDirectory(p.resolve("tools/ramen-controller-studio/presets"))) return p;
   if(p.getParent()==null) break;
   p=p.getParent();
  }
  throw new AssertionError("repo root not found from user.dir="+System.getProperty("user.dir"));
 }
 static String read(String rel) {
  try { return new String(Files.readAllBytes(repoRoot().resolve(rel)),StandardCharsets.UTF_8); }
  catch(Exception e) { throw new AssertionError("cannot read "+rel+": "+e); }
 }
 static final String[] PRESETS={"standard-console","compact-phone","large-hands","small-hands","left-handed","accessibility","minimal-combat","custom"};
 static String minimal(String controlJson) { return "{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":["+controlJson+"]}"; }
 static String button(String extra) { return "{\"id\":\"b\",\"type\":\"button\",\"action\":\"Confirm\""+extra+"}"; }
 public static void main(String[] args) {
  // The action enumeration is MappingProfile.ACTIONS, exactly, in order.
  check(MappingProfile.ACTIONS.length==11);
  eq(String.join(",",MappingProfile.ACTIONS),"Confirm,Dodge,Collect,Soy sauce,Throw,Guard,Explore,Pause,Map,Charge,Lock on");
  // LayoutJson primitives.
  check(LayoutJson.parse("true").equals(Boolean.TRUE));
  check(LayoutJson.parse("null")==null);
  check(LayoutJson.parse("\"a\\n\\u0041\"").equals("a\nA"));
  check(LayoutJson.parse("[1,2.5,-3]").toString().equals("[1.0, 2.5, -3.0]"));
  eq(LayoutJson.number(1),"1");
  eq(LayoutJson.number(0.2),"0.2");
  eq(LayoutJson.number(-0.6),"-0.6");
  eq(LayoutJson.stringifyPretty(Collections.singletonMap("a",1.0)),"{\n  \"a\": 1\n}");
  // Every preset: parses, zero warnings, canonical bytes, round-trips.
  for(String preset:PRESETS) {
   String text=read("tools/ramen-controller-studio/presets/"+preset+".json");
   LayoutFormat.Layout layout=LayoutFormat.parse(text);
   check(layout.warnings.isEmpty());
   eq(LayoutFormat.serialize(layout)+"\n",text);
   LayoutFormat.Layout again=LayoutFormat.parse(LayoutFormat.serialize(layout));
   eq(LayoutFormat.serialize(again),LayoutFormat.serialize(layout));
  }
  // Preset coverage: six presets carry all eleven actions.
  for(String preset:new String[]{"standard-console","compact-phone","large-hands","small-hands","left-handed","accessibility"}) {
   LayoutFormat.Layout layout=LayoutFormat.parse(read("tools/ramen-controller-studio/presets/"+preset+".json"));
   Set<String> actions=new HashSet<>();
   for(LayoutFormat.Control c:layout.controls) if(c.type.equals("button")) actions.add(c.action);
   check(actions.size()==11);
  }
  // Shared fixture: Studio-exported, warning-free, full coverage, recorded edit present.
  String fixture=read("tests/java/fixtures/studio-layout-export-v1.json");
  LayoutFormat.Layout fx=LayoutFormat.parse(fixture);
  check(fx.warnings.isEmpty());
  eq(fx.name,"Studio Export Fixture");
  Set<String> actions=new HashSet<>(); Set<String> roles=new HashSet<>(); Set<String> sides=new HashSet<>(); boolean dpad=false; double stickDx=0;
  for(LayoutFormat.Control c:fx.controls) {
   if(c.type.equals("button")) actions.add(c.action);
   if(c.type.equals("stick")) roles.add(c.role);
   if(c.type.equals("trigger")) sides.add(c.side);
   if(c.type.equals("dpad")) dpad=true;
   if(c.id.equals("stick-left")) stickDx=c.dx;
  }
  check(actions.size()==11 && roles.size()==2 && sides.size()==2 && dpad);
  near(stickDx,0.095);
  // Expected parsed form pins the canonical serialization byte-for-byte.
  eq(LayoutFormat.serialize(fx)+"\n",read("tests/java/fixtures/studio-layout-export-v1.expected.json"));
  // Defaults: a minimal control gets every documented default.
  LayoutFormat.Layout min=LayoutFormat.parse(minimal("{\"id\":\"s\",\"type\":\"stick\",\"role\":\"move\"}"));
  LayoutFormat.Control s=min.controls.get(0);
  eq(s.anchor,"center"); near(s.dx,0); near(s.dy,0); near(s.w,.16); near(s.h,.30);
  near(s.rotation,0); near(s.opacity,1); eq(s.label,"Move stick"); check(s.visible); near(s.hitScale,1);
  near(s.deadZone,.2); eq(s.mode,"fixed"); eq(s.curve,"linear"); near(s.radius,.08);
  eq(min.orientation,"any");
  LayoutFormat.Layout minB=LayoutFormat.parse(minimal(button("")));
  check(minB.controls.get(0).label.equals("Confirm") && minB.controls.get(0).shape.equals("circle"));
  LayoutFormat.Layout minD=LayoutFormat.parse(minimal("{\"id\":\"d\",\"type\":\"dpad\"}"));
  check(minD.controls.get(0).diagonals && minD.controls.get(0).label.equals("D-pad"));
  LayoutFormat.Layout minT=LayoutFormat.parse(minimal("{\"id\":\"t\",\"type\":\"trigger\",\"side\":\"right\"}"));
  check(minT.controls.get(0).label.equals("Right trigger"));
  // Meta: recognized keys kept, unknown ignored with a warning, wrong type rejected.
  LayoutFormat.Layout meta=LayoutFormat.parse("{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"meta\":{\"author\":\"A\",\"bogus\":1},\"controls\":[{\"id\":\"b\",\"type\":\"button\",\"action\":\"Confirm\"}]}");
  check(meta.meta.get("author").equals("A") && meta.warnings.size()==1 && meta.warnings.get(0).code.equals("W_UNKNOWN_FIELD"));
  expectError("E_FIELD_TYPE","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"meta\":\"x\",\"controls\":[{\"id\":\"b\",\"type\":\"button\",\"action\":\"Confirm\"}]}");
  // Named errors: every code, exercised.
  expectError("E_JSON","{bad");
  expectError("E_JSON","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":[]} trailing");
  expectError("E_JSON","{\"a\":1,\"a\":2}");
  expectError("E_JSON","{\"format\":\"ramen-layout\",\"version\":1e999,\"name\":\"T\",\"controls\":[]}");
  StringBuilder deep=new StringBuilder();
  for(int i=0;i<40;i++) deep.append('[');
  expectError("E_JSON",deep.toString());
  StringBuilder big=new StringBuilder("{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"");
  for(int i=0;i<70000;i++) big.append('x');
  big.append("\",\"controls\":[]}");
  expectError("E_TOO_LARGE",big.toString());
  expectError("E_FORMAT","{\"version\":1,\"name\":\"T\",\"controls\":[{\"id\":\"b\",\"type\":\"button\",\"action\":\"Confirm\"}]}");
  expectError("E_FORMAT","{\"format\":\"other\",\"version\":1,\"name\":\"T\",\"controls\":[]}");
  expectError("E_FORMAT","[1,2]");
  expectError("E_VERSION","{\"format\":\"ramen-layout\",\"name\":\"T\",\"controls\":[]}");
  expectError("E_VERSION","{\"format\":\"ramen-layout\",\"version\":2,\"name\":\"T\",\"controls\":[]}");
  expectError("E_VERSION","{\"format\":\"ramen-layout\",\"version\":\"1\",\"name\":\"T\",\"controls\":[]}");
  expectError("E_NAME","{\"format\":\"ramen-layout\",\"version\":1,\"controls\":[]}");
  expectError("E_NAME","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"  \",\"controls\":[]}");
  expectError("E_NAME","{\"format\":\"ramen-layout\",\"version\":1,\"name\":7,\"controls\":[]}");
  expectError("E_ORIENTATION","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"orientation\":\"diagonal\",\"controls\":[{\"id\":\"b\",\"type\":\"button\",\"action\":\"Confirm\"}]}");
  expectError("E_CONTROLS","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\"}");
  expectError("E_CONTROLS","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":{}}");
  expectError("E_CONTROLS","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":[]}");
  StringBuilder many=new StringBuilder("{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":[");
  for(int i=0;i<65;i++) { if(i>0) many.append(','); many.append("{\"id\":\"b").append(i).append("\",\"type\":\"button\",\"action\":\"Confirm\"}"); }
  many.append("]}");
  expectError("E_CONTROLS",many.toString());
  expectError("E_CONTROL",minimal("\"nope\""));
  expectError("E_CONTROL_ID",minimal("{\"type\":\"button\",\"action\":\"Confirm\"}"));
  expectError("E_CONTROL_ID",minimal("{\"id\":\" \",\"type\":\"button\",\"action\":\"Confirm\"}"));
  expectError("E_CONTROL_ID","{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":[{\"id\":\"b\",\"type\":\"button\",\"action\":\"Confirm\"},{\"id\":\"b\",\"type\":\"button\",\"action\":\"Dodge\"}]}");
  expectError("E_CONTROL_TYPE",minimal("{\"id\":\"b\",\"action\":\"Confirm\"}"));
  expectError("E_CONTROL_TYPE",minimal("{\"id\":\"b\",\"type\":\"joystick\"}"));
  expectError("E_ACTION",minimal("{\"id\":\"b\",\"type\":\"button\"}"));
  expectError("E_ACTION",minimal("{\"id\":\"b\",\"type\":\"button\",\"action\":\"Jump\"}"));
  expectError("E_ROLE",minimal("{\"id\":\"s\",\"type\":\"stick\"}"));
  expectError("E_ROLE",minimal("{\"id\":\"s\",\"type\":\"stick\",\"role\":\"spin\"}"));
  expectError("E_SIDE",minimal("{\"id\":\"t\",\"type\":\"trigger\"}"));
  expectError("E_SIDE",minimal("{\"id\":\"t\",\"type\":\"trigger\",\"side\":\"middle\"}"));
  expectError("E_ANCHOR",minimal(button(",\"anchor\":\"middle-middle\"")));
  expectError("E_RANGE",minimal(button(",\"dx\":1.5")));
  expectError("E_RANGE",minimal(button(",\"w\":0")));
  expectError("E_RANGE",minimal(button(",\"h\":1.5")));
  expectError("E_RANGE",minimal(button(",\"opacity\":2")));
  expectError("E_RANGE",minimal(button(",\"rotation\":361")));
  expectError("E_RANGE",minimal(button(",\"hitScale\":0.4")));
  expectError("E_RANGE",minimal("{\"id\":\"s\",\"type\":\"stick\",\"role\":\"move\",\"deadZone\":0.95}"));
  expectError("E_RANGE",minimal("{\"id\":\"s\",\"type\":\"stick\",\"role\":\"move\",\"radius\":0.6}"));
  expectError("E_RANGE",minimal("{\"id\":\"s\",\"type\":\"stick\",\"role\":\"move\",\"mode\":\"wobbly\"}"));
  expectError("E_RANGE",minimal("{\"id\":\"s\",\"type\":\"stick\",\"role\":\"move\",\"curve\":\"bounce\"}"));
  expectError("E_RANGE",minimal(button(",\"shape\":\"star\"")));
  expectError("E_RANGE",minimal(button(",\"label\":\"abcdefghijklmnopqrstuvwxyz\"")));
  expectError("E_RANGE",minimal(button(",\"dx\":\"0\"")));
  expectError("E_FIELD_TYPE",minimal(button(",\"visible\":\"yes\"")));
  expectError("E_FIELD_TYPE",minimal(button(",\"label\":7")));
  expectError("E_FIELD_TYPE",minimal("{\"id\":\"d\",\"type\":\"dpad\",\"diagonals\":\"yes\"}"));
  // Warnings: unknown fields ignored, offscreen + overlap flagged, layout accepted.
  LayoutFormat.Layout warns=LayoutFormat.parse("{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"surprise\":1,\"controls\":[{\"id\":\"b\",\"type\":\"button\",\"action\":\"Confirm\",\"action2\":1}]}");
  check(warns.warnings.size()==2);
  LayoutFormat.Layout off=LayoutFormat.parse(minimal(button(",\"anchor\":\"top-left\",\"dx\":0,\"dy\":0")));
  check(off.warnings.size()==1 && off.warnings.get(0).code.equals("W_OFFSCREEN"));
  LayoutFormat.Layout over=LayoutFormat.parse("{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":[{\"id\":\"a\",\"type\":\"button\",\"action\":\"Confirm\"},{\"id\":\"b\",\"type\":\"button\",\"action\":\"Dodge\"}]}");
  check(over.warnings.size()==1 && over.warnings.get(0).code.equals("W_OVERLAP"));
  LayoutFormat.Layout hidden=LayoutFormat.parse("{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"T\",\"controls\":[{\"id\":\"a\",\"type\":\"button\",\"action\":\"Confirm\",\"visible\":false},{\"id\":\"b\",\"type\":\"button\",\"action\":\"Dodge\"}]}");
  check(hidden.warnings.isEmpty());
  // Rect math: anchors, offsets, pixels, hitboxes, rotation AABB.
  LayoutFormat.Control c=new LayoutFormat.Control();
  c.anchor="center"; c.dx=0; c.dy=0; c.w=.2; c.h=.4; c.hitScale=1; c.rotation=0;
  double[] r=LayoutFormat.rect(c);
  near(r[0],.4); near(r[1],.3); near(r[2],.6); near(r[3],.7);
  c.anchor="bottom-right"; c.dx=-.1; c.dy=-.2;
  r=LayoutFormat.rect(c);
  near(r[0],.8); near(r[1],.6); near(r[2],1.0); near(r[3],1.0);
  double[] px=LayoutFormat.rectPx(c,1000,500);
  near(px[0],800); near(px[1],300); near(px[2],1000); near(px[3],500);
  c.hitScale=2;
  double[] hit=LayoutFormat.hitRect(c);
  near(hit[0],.7); near(hit[1],.4); near(hit[2],1.1); near(hit[3],1.2);
  c.hitScale=1; c.rotation=90;
  hit=LayoutFormat.hitRect(c);
  near(hit[0],.7); near(hit[1],.7); near(hit[2],1.1); near(hit[3],.9);
  System.out.println(checks+" layout format checks passed");
 }
}
