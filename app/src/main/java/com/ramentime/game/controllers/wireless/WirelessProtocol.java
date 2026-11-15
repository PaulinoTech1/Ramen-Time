package com.ramentime.game.controllers.wireless;

import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.NormalizedGamepad;
import com.ramentime.game.controllers.wireless.layout.LayoutFormat;
import com.ramentime.game.controllers.wireless.layout.LayoutJson;
import java.util.*;

/** Wire protocol v1 for browser phone controllers. Android-free: pure
 * java.util, JVM-tested like ControllerMapper. This class owns the wire
 * format, strict validation, and layout resolution. It owns no sockets,
 * no threads, and no game state; the server calls it from decoder
 * workers and the session manager owns the results.
 *
 * <p>Wire format (JSON text frames, UTF-8). Client to server:
 * <pre>
 * hello: {"v":1,"type":"hello","token":"&lt;32 hex&gt;","reclaim":"&lt;32 hex&gt;?","name":"...?"}
 * input: {"v":1,"type":"input","seq":N,"controls":[{"id":"stick-left","x":0.1,"y":-0.2},
 *                                                  {"id":"confirm-btn","pressed":true},
 *                                                  {"id":"dpad","x":0,"y":1},
 *                                                  {"id":"trigger-left","value":0.5}]}
 * ping:  {"v":1,"type":"ping"}
 * bye:   {"v":1,"type":"bye"}
 * </pre>
 * Server to client: {"type":"waiting"}, {"type":"welcome","session":"...","slot":N},
 * {"type":"denied","reason":"..."}, {"type":"error","reason":"..."}, {"type":"pong"}.
 *
 * <p>Validation is strict by design (threat model, audit section 6.8):
 * unknown fields are rejected, unknown control ids are rejected, duplicate
 * ids in one frame are rejected, all numbers are finite and range-checked,
 * and the message size is capped. A malformed message is dropped; a
 * structurally invalid message (bad JSON, wrong version, unknown type)
 * drops the connection. Dead zones and stick curves are client-side
 * responsibilities (the page applies the layout's deadZone/curve); the
 * server validates ranges only and never re-shapes values.
 *
 * <p>Control values are resolved through the ACTIVE layout (the same
 * layout.json the page renders): stick roles map to NormalizedGamepad
 * axes, buttons map to MappingProfile actions, dpad maps to hats,
 * triggers map to trigger axes. Analog input is never action-bound.
 * Later entries overwrite earlier ones for the same axis. */
public final class WirelessProtocol {
 private WirelessProtocol() {}
 public static final int PROTOCOL_VERSION = 1;
 /** Maximum wire message size in bytes. Matches the transport frame cap
  * (BoundedDraft maxFrameSize); the parser re-checks the reassembled
  * string as defense in depth. */
 public static final int MAX_MESSAGE_BYTES = 4096;
 public static final int MAX_NAME_CHARS = 24;

 /** A rejected message. {@link #fatal} means the connection must drop;
  * a non-fatal rejection drops only the message. */
 public static final class ProtocolException extends RuntimeException {
  private static final long serialVersionUID = 1L;
  public final boolean fatal;
  ProtocolException(String message, boolean fatal) { super(message); this.fatal = fatal; }
 }

 /** One parsed control value from an input frame. Exactly one value
  * shape is set, matching the control's layout type. */
 public static final class ControlInput {
  public String id;
  public double x, y; // stick + dpad
  public boolean pressed; // button
  public double value; // trigger
  public boolean hasX, hasY, hasPressed, hasValue; // presence, for shape checks
 }

 /** A parsed input frame: the validated control values plus the
  * sequence number. Sequence monotonicity is enforced by the session
  * manager (per-connection state), not here. */
 public static final class InputFrame {
  public long seq;
  public final List<ControlInput> controls = new ArrayList<>();
 }

 /** A parsed hello message. */
 public static final class Hello {
  public String token;
  public String reclaim; // null when absent
  public String name; // null when absent
 }

 /** A parsed wire message: exactly one of hello/input/ping/bye. */
 public static final class Message {
  public String type;
  public Hello hello;
  public InputFrame input;
 }

 /** Resolved logical input: the 8-axis NormalizedGamepad plus the 10
  * MappingProfile action states (MappingProfile.ACTIONS order). This is
  * the same logical model the physical path produces; the slot table
  * turns it into the publish() stride. */
 public static final class InputState {
  public final NormalizedGamepad pad = new NormalizedGamepad();
  public final boolean[] actions = new boolean[MappingProfile.ACTIONS.length];
  public long seq;
 }

 /** An id index over a parsed layout, built once per layout. */
 public static final class LayoutIndex {
  public final LayoutFormat.Layout layout;
  public final Map<String, LayoutFormat.Control> byId = new LinkedHashMap<>();
  private LayoutIndex(LayoutFormat.Layout layout) {
   this.layout = layout;
   for (LayoutFormat.Control c : layout.controls) byId.put(c.id, c);
  }
  public static LayoutIndex of(LayoutFormat.Layout layout) {
   if (layout == null) throw new IllegalArgumentException("layout is null");
   return new LayoutIndex(layout);
  }
 }

 private static boolean isHex32(String s) {
  if (s == null || s.length() != 32) return false;
  for (int i = 0; i < s.length(); i++) {
   char c = s.charAt(i);
   if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
  }
  return true;
 }

 private static void checkFields(Map<String, Object> obj, Set<String> allowed, String what) {
  for (String key : obj.keySet()) {
   if (!allowed.contains(key)) throw new ProtocolException("unknown field \"" + key + "\" in " + what, false);
  }
 }

 private static String reqString(Map<String, Object> obj, String field, String what) {
  Object v = obj.get(field);
  if (!(v instanceof String)) throw new ProtocolException(what + " requires string field \"" + field + "\"", false);
  return (String) v;
 }

 private static double reqNumber(Map<String, Object> obj, String field, String what) {
  Object v = obj.get(field);
  if (!(v instanceof Double)) throw new ProtocolException(what + " requires numeric field \"" + field + "\"", false);
  return (Double) v;
 }

 private static boolean reqBool(Map<String, Object> obj, String field, String what) {
  Object v = obj.get(field);
  if (!(v instanceof Boolean)) throw new ProtocolException(what + " requires boolean field \"" + field + "\"", false);
  return (Boolean) v;
 }

 private static void range(double v, double lo, double hi, String what) {
  if (!Double.isFinite(v) || v < lo || v > hi) {
   throw new ProtocolException(what + " out of range [" + lo + ", " + hi + "]: " + v, false);
  }
 }

 /** Parse + validate one wire message. Throws ProtocolException on any
  * violation. Fatal violations (bad JSON, wrong version, unknown type,
  * oversize) must drop the connection; the rest drop only the message. */
 @SuppressWarnings("unchecked")
 public static Message parseMessage(String text) {
  if (text == null) throw new ProtocolException("null message", true);
  if (text.getBytes(java.nio.charset.StandardCharsets.UTF_8).length > MAX_MESSAGE_BYTES) {
   throw new ProtocolException("message exceeds " + MAX_MESSAGE_BYTES + " bytes", true);
  }
  Object root;
  try {
   root = LayoutJson.parse(text);
  } catch (LayoutJson.ParseException e) {
   throw new ProtocolException("malformed JSON: " + e.getMessage(), true);
  }
  if (!(root instanceof Map)) throw new ProtocolException("top level must be a JSON object", true);
  Map<String, Object> obj = (Map<String, Object>) root;
  Object v = obj.get("v");
  if (!(v instanceof Double) || ((Double) v) != PROTOCOL_VERSION) {
   throw new ProtocolException("unsupported protocol version (must be " + PROTOCOL_VERSION + ")", true);
  }
  Object t = obj.get("type");
  if (!(t instanceof String)) throw new ProtocolException("missing string field \"type\"", true);
  String type = (String) t;
  Message m = new Message();
  m.type = type;
  switch (type) {
   case "hello": {
    checkFields(obj, new HashSet<>(Arrays.asList("v", "type", "token", "reclaim", "name")), "hello");
    Hello h = new Hello();
    h.token = reqString(obj, "token", "hello");
    if (!isHex32(h.token)) throw new ProtocolException("hello token must be 32 lowercase hex chars", false);
    if (obj.containsKey("reclaim")) {
     h.reclaim = reqString(obj, "reclaim", "hello");
     if (!isHex32(h.reclaim)) throw new ProtocolException("hello reclaim must be 32 lowercase hex chars", false);
    }
    if (obj.containsKey("name")) {
     h.name = reqString(obj, "name", "hello");
     if (h.name.isEmpty() || h.name.length() > MAX_NAME_CHARS) {
      throw new ProtocolException("hello name must be 1-" + MAX_NAME_CHARS + " characters", false);
     }
     for (int i = 0; i < h.name.length(); i++) {
      if (h.name.charAt(i) < 0x20) throw new ProtocolException("hello name has control characters", false);
     }
    }
    m.hello = h;
    return m;
   }
   case "input": {
    checkFields(obj, new HashSet<>(Arrays.asList("v", "type", "seq", "controls")), "input");
    double seq = reqNumber(obj, "seq", "input");
    if (seq != Math.rint(seq) || seq < 0 || seq >= 2147483648.0) {
     throw new ProtocolException("input seq must be an integer in [0, 2^31)", false);
    }
    Object cs = obj.get("controls");
    if (!(cs instanceof List)) throw new ProtocolException("input requires array field \"controls\"", false);
    List<Object> list = (List<Object>) cs;
    if (list.size() > LayoutFormat.MAX_CONTROLS) {
     throw new ProtocolException("input has too many controls", false);
    }
    InputFrame f = new InputFrame();
    f.seq = (long) seq;
    Set<String> seen = new HashSet<>();
    for (int i = 0; i < list.size(); i++) {
     Object entry = list.get(i);
     if (!(entry instanceof Map)) throw new ProtocolException("controls[" + i + "] must be an object", false);
     Map<String, Object> e = (Map<String, Object>) entry;
     ControlInput ci = new ControlInput();
     ci.id = reqString(e, "id", "controls[" + i + "]");
     if (!seen.add(ci.id)) throw new ProtocolException("duplicate control id \"" + ci.id + "\"", false);
     // Value shape is checked against the layout at resolve time (the
     // parser does not know the layout); here only field names are
     // constrained to the known value shapes.
     checkFields(e, new HashSet<>(Arrays.asList("id", "x", "y", "pressed", "value")), "controls[" + i + "]");
     if (e.containsKey("x")) { ci.x = reqNumber(e, "x", "controls[" + i + "]"); ci.hasX = true; }
     if (e.containsKey("y")) { ci.y = reqNumber(e, "y", "controls[" + i + "]"); ci.hasY = true; }
     if (e.containsKey("pressed")) { ci.pressed = reqBool(e, "pressed", "controls[" + i + "]"); ci.hasPressed = true; }
     if (e.containsKey("value")) { ci.value = reqNumber(e, "value", "controls[" + i + "]"); ci.hasValue = true; }
     f.controls.add(ci);
    }
    m.input = f;
    return m;
   }
   case "ping": {
    checkFields(obj, new HashSet<>(Arrays.asList("v", "type")), "ping");
    return m;
   }
   case "bye": {
    checkFields(obj, new HashSet<>(Arrays.asList("v", "type")), "bye");
    return m;
   }
   default:
    throw new ProtocolException("unknown message type \"" + type + "\"", true);
  }
 }

 /** Resolve a validated input frame through the active layout into the
  * logical input model. Throws ProtocolException (non-fatal) when a
  * control id is unknown, hidden, or carries the wrong value shape. */
 public static InputState resolve(LayoutIndex index, InputFrame frame) {
  InputState out = new InputState();
  out.seq = frame.seq;
  out.pad.aimXSource = -1;
  out.pad.aimYSource = -1;
  out.pad.triggerLSource = -1;
  out.pad.triggerRSource = -1;
  for (ControlInput ci : frame.controls) {
   LayoutFormat.Control c = index.byId.get(ci.id);
   if (c == null) throw new ProtocolException("unknown control id \"" + ci.id + "\"", false);
   if (!c.visible) throw new ProtocolException("control \"" + ci.id + "\" is hidden", false);
   switch (c.type) {
    case "stick": {
     if (!ci.hasX || !ci.hasY || ci.hasPressed || ci.hasValue) {
      throw new ProtocolException("stick \"" + ci.id + "\" requires exactly x and y", false);
     }
     range(ci.x, -1, 1, "stick \"" + ci.id + "\" x");
     range(ci.y, -1, 1, "stick \"" + ci.id + "\" y");
     if ("move".equals(c.role)) {
      out.pad.stickX = (float) ci.x;
      out.pad.stickY = (float) ci.y;
     } else {
      out.pad.aimX = (float) ci.x;
      out.pad.aimY = (float) ci.y;
     }
     break;
    }
    case "button": {
     if (!ci.hasPressed || ci.hasX || ci.hasY || ci.hasValue) {
      throw new ProtocolException("button \"" + ci.id + "\" requires exactly pressed", false);
     }
     int action = MappingProfile.indexOf(c.action);
     if (action < 0) throw new ProtocolException("button \"" + ci.id + "\" has unknown action", false);
     out.actions[action] = ci.pressed;
     break;
    }
    case "dpad": {
     if (!ci.hasX || !ci.hasY || ci.hasPressed || ci.hasValue) {
      throw new ProtocolException("dpad \"" + ci.id + "\" requires exactly x and y", false);
     }
     // D-pad values are digital: -1, 0, or 1 only.
     if (!((ci.x == -1 || ci.x == 0 || ci.x == 1) && (ci.y == -1 || ci.y == 0 || ci.y == 1))) {
      throw new ProtocolException("dpad \"" + ci.id + "\" values must be -1, 0, or 1", false);
     }
     double x = ci.x, y = ci.y;
     if (!c.diagonals && x != 0 && y != 0) y = 0; // diagonals off: horizontal wins
     out.pad.hatX = (float) x;
     out.pad.hatY = (float) y;
     break;
    }
    case "trigger": {
     if (!ci.hasValue || ci.hasX || ci.hasY || ci.hasPressed) {
      throw new ProtocolException("trigger \"" + ci.id + "\" requires exactly value", false);
     }
     range(ci.value, 0, 1, "trigger \"" + ci.id + "\" value");
     if ("left".equals(c.side)) out.pad.triggerL = (float) ci.value;
     else out.pad.triggerR = (float) ci.value;
     break;
    }
    default:
     throw new ProtocolException("control \"" + ci.id + "\" has unknown type", false);
   }
  }
  return out;
 }

 // ---- server-to-client messages (compact, deterministic key order) ----

 private static String build(Map<String, Object> fields) {
  return LayoutJson.stringify(fields);
 }

 public static String waiting() {
  Map<String, Object> m = new LinkedHashMap<>();
  m.put("v", 1.0);
  m.put("type", "waiting");
  return build(m);
 }

 /** Waiting with a human-readable reason (e.g. fight in progress). */
 public static String waitingReason(String reason) {
  Map<String, Object> m = new LinkedHashMap<>();
  m.put("v", 1.0);
  m.put("type", "waiting");
  m.put("reason", reason);
  return build(m);
 }

 public static String welcome(String sessionToken, int slot) {
  Map<String, Object> m = new LinkedHashMap<>();
  m.put("v", 1.0);
  m.put("type", "welcome");
  m.put("session", sessionToken);
  m.put("slot", (double) slot);
  return build(m);
 }

 public static String denied(String reason) {
  Map<String, Object> m = new LinkedHashMap<>();
  m.put("v", 1.0);
  m.put("type", "denied");
  m.put("reason", reason);
  return build(m);
 }

 public static String error(String reason) {
  Map<String, Object> m = new LinkedHashMap<>();
  m.put("v", 1.0);
  m.put("type", "error");
  m.put("reason", reason);
  return build(m);
 }

 public static String pong() {
  Map<String, Object> m = new LinkedHashMap<>();
  m.put("v", 1.0);
  m.put("type", "pong");
  return build(m);
 }
}
