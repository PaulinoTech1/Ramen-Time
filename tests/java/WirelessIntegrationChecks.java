package com.ramentime.game.controllers.wireless;

import com.ramentime.game.controllers.Assignments;
import com.ramentime.game.controllers.JoinGate;
import com.ramentime.game.controllers.MappingProfile;
import com.ramentime.game.controllers.wireless.layout.LayoutFormat;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.HashSet;
import java.util.Set;

/** THE single integration test (Milestone B owns it): a Studio-
 * generated layout (the shared fixture, produced by the Studio's own
 * export path) yields valid inputs accepted by the network controller
 * AND the existing game-input manager. The chain under test:
 * fixture bytes -> E validator -> canonical form -> wire messages
 * built from the fixture's control ids -> protocol resolution ->
 * session manager + slot table -> the exact 11-float publish() stride
 * the game-input manager consumes, plus the collect bitmask bit.
 *
 * <p>The fixture lives at tests/java/fixtures/studio-layout-export-v1.json
 * with its canonical expected form beside it. The test locates them by
 * walking up from the working directory, so it runs from the repo root
 * or any subdirectory. */
public final class WirelessIntegrationChecks {
 private static int checks;

 private static void check(boolean ok, String why) {
  ++checks;
  if (!ok) throw new AssertionError(why);
 }

 private static File findRepoFile(String relative) {
  File dir = new File(System.getProperty("user.dir")).getAbsoluteFile();
  while (dir != null) {
   File f = new File(dir, relative);
   if (f.isFile()) return f;
   dir = dir.getParentFile();
  }
  throw new AssertionError("could not locate " + relative + " above " + System.getProperty("user.dir"));
 }

 public static void main(String[] args) throws Exception {
  // ---- 1. Fixture parses through the E validator, warning-free ----
  File fixtureFile = findRepoFile("tests/java/fixtures/studio-layout-export-v1.json");
  File expectedFile = findRepoFile("tests/java/fixtures/studio-layout-export-v1.expected.json");
  String fixtureText = new String(Files.readAllBytes(fixtureFile.toPath()), StandardCharsets.UTF_8);
  LayoutFormat.Layout layout = LayoutFormat.parse(fixtureText);
  check(layout.controls.size() == 16, "fixture has 16 controls, got " + layout.controls.size());
  check(layout.warnings.isEmpty(),
   "fixture parses with zero warnings, got " + layout.warnings.size()
   + (layout.warnings.isEmpty() ? "" : ": " + layout.warnings.get(0).message));
  check("Studio Export Fixture".equals(layout.name), "fixture name is Studio Export Fixture");

  // Every control id is unique, every button action is one of the eleven.
  Set<String> ids = new HashSet<>();
  Set<String> actions = new HashSet<>();
  int sticks = 0, buttons = 0, dpads = 0, triggers = 0;
  for (LayoutFormat.Control c : layout.controls) {
   check(ids.add(c.id), "control id is unique: " + c.id);
   switch (c.type) {
    case "stick":
     sticks++;
     check("move".equals(c.role) || "aim".equals(c.role), "stick role is move/aim: " + c.id);
     break;
    case "button":
     buttons++;
     check(MappingProfile.indexOf(c.action) >= 0, "button action is a real action: " + c.action);
     actions.add(c.action);
     break;
    case "dpad":
     dpads++;
     break;
    case "trigger":
     triggers++;
     check("left".equals(c.side) || "right".equals(c.side), "trigger side is left/right: " + c.id);
     break;
    default:
     throw new AssertionError("unknown control type in fixture: " + c.type);
   }
  }
  check(sticks == 2 && buttons == 11 && dpads == 1 && triggers == 2,
   "fixture shape is 2 sticks + 11 buttons + 1 dpad + 2 triggers");
  check(actions.size() == MappingProfile.ACTIONS.length,
   "fixture buttons cover all 11 actions, got " + actions.size());
  for (String action : MappingProfile.ACTIONS) {
   check(actions.contains(action), "fixture covers action: " + action);
  }

  // ---- 2. Canonical form byte-equals the expected file ----
  // The expected file is serialize() output plus the conventional
  // single trailing newline of a text file. Assert exactly that.
  String serialized = LayoutFormat.serialize(layout);
  String expected = new String(Files.readAllBytes(expectedFile.toPath()), StandardCharsets.UTF_8);
  check(expected.endsWith("\n") && !expected.endsWith("\n\n"),
   "expected file ends with exactly one newline");
  check(expected.substring(0, expected.length() - 1).equals(serialized),
   "serialize(parse(fixture)) byte-equals the expected canonical form");
  // Round-trip stability: parsing the canonical form reproduces it.
  LayoutFormat.Layout reparsed = LayoutFormat.parse(serialized);
  check(LayoutFormat.serialize(reparsed).equals(serialized),
   "canonical form is a fixed point of parse+serialize");

  // ---- 3. Wire messages from fixture ids resolve to game inputs ----
  WirelessProtocol.LayoutIndex index = WirelessProtocol.LayoutIndex.of(layout);
  // One full-state frame touching every control type. Ids come from the
  // fixture itself (looked up, never hardcoded), so a fixture change
  // that renames a control fails loudly here instead of silently.
  String moveId = null, aimId = null, dpadId = null, trigL = null, trigR = null;
  String confirmId = null, throwId = null, dodgeId = null, collectId = null,
   guardId = null, chargeId = null;
  for (LayoutFormat.Control c : layout.controls) {
   if ("stick".equals(c.type) && "move".equals(c.role)) moveId = c.id;
   if ("stick".equals(c.type) && "aim".equals(c.role)) aimId = c.id;
   if ("dpad".equals(c.type)) dpadId = c.id;
   if ("trigger".equals(c.type) && "left".equals(c.side)) trigL = c.id;
   if ("trigger".equals(c.type) && "right".equals(c.side)) trigR = c.id;
   if ("button".equals(c.type) && "Confirm".equals(c.action)) confirmId = c.id;
   if ("button".equals(c.type) && "Throw".equals(c.action)) throwId = c.id;
   if ("button".equals(c.type) && "Dodge".equals(c.action)) dodgeId = c.id;
   if ("button".equals(c.type) && "Collect".equals(c.action)) collectId = c.id;
   if ("button".equals(c.type) && "Guard".equals(c.action)) guardId = c.id;
   if ("button".equals(c.type) && "Charge".equals(c.action)) chargeId = c.id;
  }
  check(moveId != null && aimId != null && dpadId != null && trigL != null && trigR != null,
   "fixture has move/aim sticks, dpad, and both triggers");
  check(confirmId != null && throwId != null && dodgeId != null && collectId != null
   && guardId != null && chargeId != null, "fixture has the six stride-driving buttons");
  String frameJson = "{\"v\":1,\"type\":\"input\",\"seq\":1,\"controls\":["
   + "{\"id\":\"" + moveId + "\",\"x\":0.6,\"y\":-0.8},"
   + "{\"id\":\"" + aimId + "\",\"x\":-0.3,\"y\":0.4},"
   + "{\"id\":\"" + dpadId + "\",\"x\":1,\"y\":0},"
   + "{\"id\":\"" + trigL + "\",\"value\":0.9},"
   + "{\"id\":\"" + trigR + "\",\"value\":0.1},"
   + "{\"id\":\"" + confirmId + "\",\"pressed\":true},"
   + "{\"id\":\"" + throwId + "\",\"pressed\":true},"
   + "{\"id\":\"" + dodgeId + "\",\"pressed\":false},"
   + "{\"id\":\"" + collectId + "\",\"pressed\":true},"
   + "{\"id\":\"" + guardId + "\",\"pressed\":true},"
   + "{\"id\":\"" + chargeId + "\",\"pressed\":true}]}";
  WirelessProtocol.InputState state;
  try {
   WirelessProtocol.Message m = WirelessProtocol.parseMessage(frameJson);
   check(m.input != null, "fixture frame parses as input");
   state = WirelessProtocol.resolve(index, m.input);
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("fixture frame rejected: " + e.getMessage());
  }
  check(state.pad.stickX == 0.6f && state.pad.stickY == -0.8f,
   "move stick resolves to stickX/stickY");
  check(state.pad.aimX == -0.3f && state.pad.aimY == 0.4f, "aim stick resolves to aimX/aimY");
  check(state.pad.hatX == 1f && state.pad.hatY == 0f, "dpad resolves to hatX/hatY");
  check(state.pad.triggerL == 0.9f && state.pad.triggerR == 0.1f,
   "triggers resolve to triggerL/triggerR");
  check(state.actions[MappingProfile.indexOf("Confirm")], "Confirm resolves");
  check(state.actions[MappingProfile.indexOf("Throw")], "Throw resolves");
  check(!state.actions[MappingProfile.indexOf("Dodge")], "Dodge resolves released");
  check(state.actions[MappingProfile.indexOf("Collect")], "Collect resolves");
  check(state.actions[MappingProfile.indexOf("Guard")], "Guard resolves");
  check(state.actions[MappingProfile.indexOf("Charge")], "Charge resolves");

  // ---- 4. The session manager accepts the frame; the slot table
  // emits the exact publish() stride ----
  WirelessSessionManager.AssignmentAllocator alloc =
   new WirelessSessionManager.AssignmentAllocator(new Assignments(), new JoinGate(), () -> false);
  WirelessSlotTable table = new WirelessSlotTable();
  WirelessSessionManager manager = new WirelessSessionManager(alloc, table,
   System::currentTimeMillis);
  String party = manager.startParty();
  Object conn = new Object();
  WirelessProtocol.Hello hello = new WirelessProtocol.Hello();
  hello.token = party;
  hello.name = "Integration Phone";
  WirelessSessionManager.HelloResult w = manager.onHello(conn, hello);
  check(w.kind == WirelessSessionManager.HelloResult.Kind.WAITING, "integration hello waits");
  WirelessSessionManager.ApproveResult a = manager.approve(w.sessionId);
  check(a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED, "integration hello approved");
  WirelessProtocol.InputFrame frame;
  try {
   frame = WirelessProtocol.parseMessage(frameJson).input;
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("integration frame rejected at parse: " + e.getMessage());
  }
  WirelessSessionManager.InputResult r = manager.onInput(conn, frame, index);
  check(r.kind == WirelessSessionManager.InputResult.Kind.APPLIED,
   "integration frame applies through the session manager");
  float[] stride = new float[11];
  boolean collect = table.writeStride(a.slot, stride);
  // publish() stride: x, z, aimX, aimZ, fire, connected, dodge, charge,
  // cancel, interact, guard. Collect rides the bitmask, not the stride.
  check(stride[0] == 0.6f && stride[1] == -0.8f, "stride[0..1] carry the move stick");
  check(stride[2] == -0.3f && stride[3] == 0.4f, "stride[2..3] carry the aim stick");
  check(stride[4] == 1f, "stride[4] fire set (Throw rising edge)");
  check(stride[5] == 1f, "stride[5] connected set");
  check(stride[6] == 0f, "stride[6] dodge clear (Dodge released)");
  check(stride[7] == 1f, "stride[7] charge held");
  check(stride[8] == 0f, "stride[8] cancel clear");
  check(stride[9] == 1f, "stride[9] interact held (Confirm)");
  check(stride[10] == 1f, "stride[10] guard held");
  check(collect, "collect bit set (Collect rising edge)");
  // The publish() stride is 11 floats (writeStride requires float[11]);
  // 12 slots of it total 132 floats. That is NOT the JNI frame contract:
  // the JNI input is 12 x 13 = 156 floats (kFrameInputSize,
  // gameplay/jni_contract.h; GameActivity STRIDE=13, indices 11 lockToggle
  // and 12 aimHold). This check pins the publish-stride arithmetic only.
  check(stride.length * Assignments.LIMIT == 132, "12 publish strides total 132 floats (JNI frame is 12x13=156)");

  // ---- 5. The served layout (single source with the page) parses ----
  File servedFile = findRepoFile("app/src/main/assets/controller/layout.json");
  String servedText = new String(Files.readAllBytes(servedFile.toPath()), StandardCharsets.UTF_8);
  LayoutFormat.Layout served = LayoutFormat.parse(servedText);
  check(served.controls.size() == 16, "served layout has 16 controls");
  check(served.warnings.isEmpty(), "served layout parses with zero warnings");
  Set<String> servedActions = new HashSet<>();
  for (LayoutFormat.Control c : served.controls) {
   if ("button".equals(c.type)) servedActions.add(c.action);
  }
  check(servedActions.size() == MappingProfile.ACTIONS.length,
   "served layout covers all 11 actions");

  System.out.println("WirelessIntegrationChecks: " + checks + " checks passed");
 }
}
