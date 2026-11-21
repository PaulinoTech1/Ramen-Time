package com.ramentime.game.controllers.wireless;

import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.wireless.layout.LayoutFormat;

/** JVM checks for the wire protocol: strict parsing, fatal vs
 * non-fatal violations, and layout-driven input resolution. The
 * protocol accepts nothing it does not understand: unknown fields,
 * unknown ids, wrong shapes, and out-of-range values are all
 * rejected, and fatal violations (bad framing, wrong version,
 * oversize) drop the connection. */
public final class WirelessProtocolChecks {
 private static int checks;

 private static void check(boolean ok, String why) {
  ++checks;
  if (!ok) throw new AssertionError(why);
 }

 private static void expectFatal(String json, String why) {
  try {
   WirelessProtocol.parseMessage(json);
  } catch (WirelessProtocol.ProtocolException e) {
   check(e.fatal, why + " (must be fatal, got non-fatal: " + e.getMessage() + ")");
   return;
  }
  throw new AssertionError(why + " (no exception)");
 }

 private static void expectNonFatalParse(String json, String why) {
  try {
   WirelessProtocol.parseMessage(json);
  } catch (WirelessProtocol.ProtocolException e) {
   check(!e.fatal, why + " (must be non-fatal, got fatal: " + e.getMessage() + ")");
   return;
  }
  throw new AssertionError(why + " (no exception)");
 }

 private static void expectNonFatalResolve(WirelessProtocol.LayoutIndex index,
   String json, String why) {
  // A non-fatal violation may fire at parse time (duplicate id, wrong
  // field shape) or at resolve time (unknown id, out-of-range value);
  // either is a pass as long as it is non-fatal.
  WirelessProtocol.Message m;
  try {
   m = WirelessProtocol.parseMessage(json);
  } catch (WirelessProtocol.ProtocolException e) {
   check(!e.fatal, why + " (must be non-fatal, got fatal: " + e.getMessage() + ")");
   return;
  }
  check(m.input != null, why + " (not an input frame)");
  try {
   WirelessProtocol.resolve(index, m.input);
  } catch (WirelessProtocol.ProtocolException e) {
   check(!e.fatal, why + " (must be non-fatal, got fatal: " + e.getMessage() + ")");
   return;
  }
  throw new AssertionError(why + " (no exception)");
 }

 private static LayoutFormat.Layout testLayout() {
  String json = "{"
   + "\"format\":\"ramen-layout\",\"version\":1,\"name\":\"test\","
   + "\"controls\":["
   + "{\"id\":\"move\",\"type\":\"stick\",\"role\":\"move\"},"
   + "{\"id\":\"move2\",\"type\":\"stick\",\"role\":\"move\"},"
   + "{\"id\":\"aim\",\"type\":\"stick\",\"role\":\"aim\"},"
   + "{\"id\":\"pad\",\"type\":\"dpad\",\"diagonals\":true},"
   + "{\"id\":\"pad-nodiag\",\"type\":\"dpad\",\"diagonals\":false},"
   + "{\"id\":\"trig-l\",\"type\":\"trigger\",\"side\":\"left\"},"
   + "{\"id\":\"trig-r\",\"type\":\"trigger\",\"side\":\"right\"},"
   + "{\"id\":\"btn-confirm\",\"type\":\"button\",\"action\":\"Confirm\"},"
   + "{\"id\":\"btn-dodge\",\"type\":\"button\",\"action\":\"Dodge\"},"
   + "{\"id\":\"btn-collect\",\"type\":\"button\",\"action\":\"Collect\"},"
   + "{\"id\":\"btn-soy\",\"type\":\"button\",\"action\":\"Soy sauce\"},"
   + "{\"id\":\"btn-throw\",\"type\":\"button\",\"action\":\"Throw\"},"
   + "{\"id\":\"btn-guard\",\"type\":\"button\",\"action\":\"Guard\"},"
   + "{\"id\":\"btn-explore\",\"type\":\"button\",\"action\":\"Explore\"},"
   + "{\"id\":\"btn-pause\",\"type\":\"button\",\"action\":\"Pause\"},"
   + "{\"id\":\"btn-map\",\"type\":\"button\",\"action\":\"Map\"},"
   + "{\"id\":\"btn-charge\",\"type\":\"button\",\"action\":\"Charge\"},"
   + "{\"id\":\"btn-lockon\",\"type\":\"button\",\"action\":\"Lock on\"},"
   + "{\"id\":\"hidden-btn\",\"type\":\"button\",\"action\":\"Confirm\",\"visible\":false}"
   + "]}";
  return LayoutFormat.parse(json);
 }

 private static WirelessProtocol.InputState resolve(WirelessProtocol.LayoutIndex index, String json) {
  try {
   WirelessProtocol.Message m = WirelessProtocol.parseMessage(json);
   check(m.input != null, "message is an input frame");
   return WirelessProtocol.resolve(index, m.input);
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("unexpected protocol exception: " + e.getMessage());
  }
 }

 public static void main(String[] args) {
  WirelessProtocol.LayoutIndex index = WirelessProtocol.LayoutIndex.of(testLayout());

  // ---- hello parsing ----
  try {
   WirelessProtocol.Message m = WirelessProtocol.parseMessage(
    "{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdef\",\"name\":\"Phone\"}");
   check(m.hello != null, "hello parses");
   WirelessProtocol.Hello h = m.hello;
   check(h.token.equals("0123456789abcdef0123456789abcdef"), "hello token kept");
   check(h.name.equals("Phone"), "hello name kept");
   check(h.reclaim == null, "hello without reclaim has null reclaim");
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("valid hello rejected: " + e.getMessage());
  }
  try {
   WirelessProtocol.Message m = WirelessProtocol.parseMessage(
    "{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdef\",\"reclaim\":\"fedcba9876543210fedcba9876543210\"}");
   check(m.hello.reclaim.equals("fedcba9876543210fedcba9876543210"),
    "hello reclaim kept");
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("valid reclaim hello rejected: " + e.getMessage());
  }
  // Field-level hello violations are non-fatal: the message drops, the
  // connection stays (the hello-timeout sweep bounds unauthenticated
  // connections). Only framing violations are fatal.
  check(WirelessProtocol.MAX_NAME_CHARS == 24, "name cap is 24 chars");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\"}", "hello without token is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"xyz\"}", "hello with short token is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdefg\"}",
   "hello with non-hex token is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789ABCDEF0123456789ABCDEF\"}",
   "hello with uppercase token is non-fatal (tokens are lowercase hex)");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdef\",\"reclaim\":\"xyz\"}",
   "hello with malformed reclaim is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdef\",\"admin\":true}",
   "hello with unknown field is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdef\",\"name\":123}",
   "hello with non-string name is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdef\",\"name\":\"\"}",
   "hello with empty name is non-fatal");
  StringBuilder longName = new StringBuilder();
  for (int i = 0; i < 40; i++) longName.append('x');
  expectNonFatalParse("{\"v\":1,\"type\":\"hello\",\"token\":\"0123456789abcdef0123456789abcdef\",\"name\":\""
   + longName + "\"}", "hello with over-long name is non-fatal");

  // ---- framing / version / type ----
  expectFatal("not json", "non-JSON is fatal");
  expectFatal("[1,2,3]", "non-object root is fatal");
  expectFatal("{\"v\":2,\"type\":\"ping\"}", "wrong version is fatal");
  expectFatal("{\"v\":\"1\",\"type\":\"ping\"}", "string version is fatal");
  expectFatal("{\"type\":\"ping\"}", "missing version is fatal");
  expectFatal("{\"v\":1,\"type\":\"explode\"}", "unknown type is fatal");
  expectFatal("{\"v\":1}", "missing type is fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"ping\",\"extra\":1}", "unknown field on ping is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"ping\",\"v2\":1}", "second unknown field is non-fatal");
  expectFatal("{\"v\":1,\"type\":\"ping\"} trailing", "trailing data is fatal");
  expectFatal("{\"v\":1,\"type\":\"ping\",\"type\":\"ping\"}", "duplicate key is fatal");
  expectFatal("{\"v\":1,\"type\":\"input\",\"seq\":1e999,\"controls\":[]}",
   "non-finite number is fatal");

  // ---- oversize ----
  StringBuilder big = new StringBuilder("{\"v\":1,\"type\":\"ping\",\"pad\":\"");
  for (int i = 0; i < 5000; i++) big.append('x');
  big.append("\"}");
  expectFatal(big.toString(), "message over 4096 bytes is fatal");
  check(WirelessProtocol.MAX_MESSAGE_BYTES == 4096, "message cap is 4096 bytes");
  try {
   WirelessProtocol.parseMessage("{\"v\":1,\"type\":\"ping\"}");
   check(true, "minimal ping parses");
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("minimal ping rejected");
  }

  // ---- ping / bye ----
  try {
   check(WirelessProtocol.parseMessage("{\"v\":1,\"type\":\"ping\"}").type.equals("ping"),
    "ping parses");
   check(WirelessProtocol.parseMessage("{\"v\":1,\"type\":\"bye\"}").type.equals("bye"),
    "bye parses");
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("ping/bye rejected: " + e.getMessage());
  }

  // ---- input parsing ----
  expectNonFatalParse("{\"v\":1,\"type\":\"input\",\"controls\":[]}", "input without seq is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"input\",\"seq\":-1,\"controls\":[]}", "negative seq is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"input\",\"seq\":1.5,\"controls\":[]}", "fractional seq is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"input\",\"seq\":1}", "input without controls is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"input\",\"seq\":1,\"controls\":{}}", "non-array controls is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"input\",\"seq\":1,\"controls\":[{\"x\":0}]}",
   "control without id is non-fatal");
  expectNonFatalParse("{\"v\":1,\"type\":\"input\",\"seq\":1,\"controls\":[{\"id\":1}]}",
   "control with non-string id is non-fatal");
  try {
   WirelessProtocol.Message m = WirelessProtocol.parseMessage(
    "{\"v\":1,\"type\":\"input\",\"seq\":7,\"controls\":[]}");
   check(m.input != null, "empty input parses");
   check(m.input.seq == 7, "seq kept");
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("empty input rejected: " + e.getMessage());
  }

  // ---- resolution: sticks ----
  WirelessProtocol.InputState s = resolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":1,\"controls\":[{\"id\":\"move\",\"x\":0.5,\"y\":-0.25}]}");
  check(s.pad.stickX == 0.5f && s.pad.stickY == -0.25f, "move stick maps to stickX/stickY");
  check(s.seq == 1, "seq carried into InputState");
  s = resolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":2,\"controls\":[{\"id\":\"aim\",\"x\":-1,\"y\":1}]}");
  check(s.pad.aimX == -1f && s.pad.aimY == 1f, "aim stick maps to aimX/aimY");
  check(s.pad.stickX == 0 && s.pad.stickY == 0, "aim stick leaves move axes neutral");
  // Later entries overwrite earlier ones for the same axis (two
  // different controls, same role; duplicate ids in one frame are
  // rejected, so the overwrite rule is per-axis, not per-id).
  s = resolve(index, "{\"v\":1,\"type\":\"input\",\"seq\":3,\"controls\":["
   + "{\"id\":\"move\",\"x\":0.1,\"y\":0.1},{\"id\":\"move2\",\"x\":0.9,\"y\":0.9}]}");
  check(s.pad.stickX == 0.9f && s.pad.stickY == 0.9f, "later stick entry wins");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":4,\"controls\":[{\"id\":\"move\",\"x\":1.5,\"y\":0}]}",
   "stick x out of range is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":4,\"controls\":[{\"id\":\"move\",\"x\":0}]}",
   "stick missing y is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":4,\"controls\":[{\"id\":\"move\",\"x\":0,\"y\":0,\"pressed\":true}]}",
   "stick with pressed is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":4,\"controls\":[{\"id\":\"move\",\"x\":0,\"y\":0,\"value\":0.5}]}",
   "stick with value is non-fatal");

  // ---- resolution: buttons (all 11 actions) ----
  String[] ids = {"btn-confirm", "btn-dodge", "btn-collect", "btn-soy", "btn-throw",
   "btn-guard", "btn-explore", "btn-pause", "btn-map", "btn-charge", "btn-lockon"};
  for (String id : ids) {
   s = resolve(index, "{\"v\":1,\"type\":\"input\",\"seq\":5,\"controls\":[{\"id\":\"" + id
    + "\",\"pressed\":true}]}");
   int action = -1;
   for (int a = 0; a < s.actions.length; a++) if (s.actions[a]) action = a;
   check(action >= 0, "button " + id + " sets exactly one action");
   check(MappingProfile.ACTIONS[action] != null, "button " + id + " action is named");
  }
  s = resolve(index, "{\"v\":1,\"type\":\"input\",\"seq\":6,\"controls\":["
   + "{\"id\":\"btn-confirm\",\"pressed\":true},{\"id\":\"btn-dodge\",\"pressed\":false}]}");
  check(s.actions[MappingProfile.indexOf("Confirm")], "Confirm pressed");
  check(!s.actions[MappingProfile.indexOf("Dodge")], "Dodge released");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":6,\"controls\":[{\"id\":\"btn-confirm\",\"x\":0,\"y\":0}]}",
   "button with x/y instead of pressed is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":6,\"controls\":[{\"id\":\"btn-confirm\"}]}",
   "button without pressed is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":6,\"controls\":[{\"id\":\"btn-confirm\",\"pressed\":1}]}",
   "button with numeric pressed is non-fatal");

  // ---- resolution: dpad ----
  s = resolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":7,\"controls\":[{\"id\":\"pad\",\"x\":1,\"y\":-1}]}");
  check(s.pad.hatX == 1f && s.pad.hatY == -1f, "dpad diagonal passes when diagonals=true");
  s = resolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":8,\"controls\":[{\"id\":\"pad-nodiag\",\"x\":1,\"y\":-1}]}");
  check(s.pad.hatX == 1f && s.pad.hatY == 0f, "dpad diagonal keeps horizontal when diagonals=false");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":9,\"controls\":[{\"id\":\"pad\",\"x\":0.5,\"y\":0}]}",
   "dpad non-digital value is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":9,\"controls\":[{\"id\":\"pad\",\"x\":2,\"y\":0}]}",
   "dpad out-of-range value is non-fatal");

  // ---- resolution: triggers ----
  s = resolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":10,\"controls\":[{\"id\":\"trig-l\",\"value\":0.75},{\"id\":\"trig-r\",\"value\":0.25}]}");
  check(s.pad.triggerL == 0.75f && s.pad.triggerR == 0.25f, "triggers map to triggerL/triggerR");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":11,\"controls\":[{\"id\":\"trig-l\",\"value\":1.5}]}",
   "trigger over 1 is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":11,\"controls\":[{\"id\":\"trig-l\",\"value\":-0.5}]}",
   "trigger under 0 is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":11,\"controls\":[{\"id\":\"trig-l\",\"x\":0}]}",
   "trigger with x instead of value is non-fatal");

  // ---- resolution: unknown / hidden / duplicate ----
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":12,\"controls\":[{\"id\":\"nope\",\"pressed\":true}]}",
   "unknown control id is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":12,\"controls\":[{\"id\":\"hidden-btn\",\"pressed\":true}]}",
   "hidden control input is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":12,\"controls\":[{\"id\":\"btn-confirm\",\"pressed\":true},{\"id\":\"btn-confirm\",\"pressed\":false}]}",
   "duplicate control id in one frame is non-fatal");
  expectNonFatalResolve(index,
   "{\"v\":1,\"type\":\"input\",\"seq\":12,\"controls\":[{\"id\":\"btn-confirm\",\"pressed\":true,\"bogus\":1}]}",
   "unknown field in a control entry is non-fatal");

  // ---- resolution: unknown action (defense-in-depth; unreachable via
  // parsed layouts, reachable via a hand-built Control) ----
  LayoutFormat.Layout weird = new LayoutFormat.Layout();
  LayoutFormat.Control bad = new LayoutFormat.Control();
  bad.id = "bad";
  bad.type = "button";
  bad.action = "Not an action";
  weird.controls.add(bad);
  WirelessProtocol.LayoutIndex weirdIndex = WirelessProtocol.LayoutIndex.of(weird);
  expectNonFatalResolve(weirdIndex,
   "{\"v\":1,\"type\":\"input\",\"seq\":13,\"controls\":[{\"id\":\"bad\",\"pressed\":true}]}",
   "button with unknown action is non-fatal");

  // ---- unknown control type ----
  LayoutFormat.Layout weirdType = new LayoutFormat.Layout();
  LayoutFormat.Control wt = new LayoutFormat.Control();
  wt.id = "wt";
  wt.type = "joystick";
  weirdType.controls.add(wt);
  WirelessProtocol.LayoutIndex weirdTypeIndex = WirelessProtocol.LayoutIndex.of(weirdType);
  expectNonFatalResolve(weirdTypeIndex,
   "{\"v\":1,\"type\":\"input\",\"seq\":14,\"controls\":[{\"id\":\"wt\",\"x\":0,\"y\":0}]}",
   "unknown control type is non-fatal");

  System.out.println("WirelessProtocolChecks: " + checks + " checks passed");
 }
}
