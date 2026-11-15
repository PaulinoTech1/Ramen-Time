package com.ramentime.game.controllers.wireless;

import com.ramentime.game.controllers.Assignments;
import com.ramentime.game.controllers.JoinGate;
import com.ramentime.game.controllers.wireless.layout.LayoutFormat;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;

/** JVM checks for the session manager, slot table, and rate limiter:
 * token discipline, host approval, the 12-slot cap with 13th rejection,
 * reclaim, disconnect reservation, sweeps, fight deferral, and the
 * concurrent-join smoke test. Time is a fake clock, so every timeout
 * is deterministic. */
public final class WirelessSessionChecks {
 private static int checks;

 private static void check(boolean ok, String why) {
  ++checks;
  if (!ok) throw new AssertionError(why);
 }

 /** Mutable clock for deterministic timeout tests. */
 private static final class FakeClock implements WirelessRateLimiter.Clock {
  long now = 1_000_000L;

  @Override public long nowMs() {
   return now;
  }

  void advance(long ms) {
   now += ms;
  }
 }

 private static final String TOKEN_A = "0123456789abcdef0123456789abcdef";
 private static final String TOKEN_B = "fedcba9876543210fedcba9876543210";

 private static WirelessProtocol.Hello hello(String token) {
  WirelessProtocol.Hello h = new WirelessProtocol.Hello();
  h.token = token;
  h.name = "Phone";
  return h;
 }

 private static WirelessProtocol.Hello helloReclaim(String token, String reclaim) {
  WirelessProtocol.Hello h = hello(token);
  h.reclaim = reclaim;
  return h;
 }

 private static WirelessProtocol.LayoutIndex testIndex() {
  String json = "{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"t\",\"controls\":["
   + "{\"id\":\"move\",\"type\":\"stick\",\"role\":\"move\"},"
   + "{\"id\":\"btn-throw\",\"type\":\"button\",\"action\":\"Throw\"},"
   + "{\"id\":\"btn-dodge\",\"type\":\"button\",\"action\":\"Dodge\"},"
   + "{\"id\":\"btn-collect\",\"type\":\"button\",\"action\":\"Collect\"},"
   + "{\"id\":\"btn-confirm\",\"type\":\"button\",\"action\":\"Confirm\"},"
   + "{\"id\":\"btn-charge\",\"type\":\"button\",\"action\":\"Charge\"},"
   + "{\"id\":\"btn-guard\",\"type\":\"button\",\"action\":\"Guard\"}]}";
  return WirelessProtocol.LayoutIndex.of(LayoutFormat.parse(json));
 }

 private static WirelessProtocol.InputFrame input(long seq, String controlsJson) {
  try {
   WirelessProtocol.Message m = WirelessProtocol.parseMessage(
    "{\"v\":1,\"type\":\"input\",\"seq\":" + seq + ",\"controls\":" + controlsJson + "}");
   return m.input;
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("test input failed to parse: " + e.getMessage());
  }
 }

 private static WirelessSessionManager manager(FakeClock clock, boolean[] fightActive) {
  WirelessSessionManager.AssignmentAllocator alloc =
   new WirelessSessionManager.AssignmentAllocator(new Assignments(), new JoinGate(),
    () -> fightActive[0]);
  return new WirelessSessionManager(alloc, new WirelessSlotTable(), clock);
 }

 private static boolean isHex32(String s) {
  if (s == null || s.length() != 32) return false;
  for (int i = 0; i < 32; i++) {
   char c = s.charAt(i);
   if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
  }
  return true;
 }

 public static void main(String[] args) throws Exception {
  WirelessProtocol.LayoutIndex index = testIndex();

  // ---- party token discipline ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   check(!m.partyRunning(), "party starts off");
   check(m.partyToken() == null, "no token before start");
   String t1 = m.startParty();
   check(m.partyRunning(), "party runs after start");
   check(isHex32(t1), "party token is 32 lowercase hex (128-bit)");
   String t2 = m.startParty();
   check(isHex32(t2) && !t1.equals(t2), "restart generates a fresh party token");
   m.endParty();
   check(!m.partyRunning() && m.partyToken() == null, "endParty clears the token");
  }

  // ---- hello / approve / reject ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   Object conn = new Object();
   WirelessSessionManager.HelloResult denied = m.onHello(conn, hello(TOKEN_A));
   check(denied.kind == WirelessSessionManager.HelloResult.Kind.DENIED,
    "hello with no party running is denied");
   String party = m.startParty();
   denied = m.onHello(conn, hello(TOKEN_A));
   check(denied.kind == WirelessSessionManager.HelloResult.Kind.DENIED,
    "hello with wrong party token is denied");
   check(denied.reason.equals(WirelessDiagnostics.PAIRING_DENIED),
    "denial reason is the exact diagnostics string");
   WirelessSessionManager.HelloResult waiting = m.onHello(conn, hello(party));
   check(waiting.kind == WirelessSessionManager.HelloResult.Kind.WAITING,
    "hello with the party token waits for approval");
   check(waiting.slot == -1 && waiting.sessionToken == null,
    "waiting grants no slot and no session token");
   WirelessSessionManager.HelloResult dup = m.onHello(conn, hello(party));
   check(dup.kind == WirelessSessionManager.HelloResult.Kind.DENIED,
    "second hello on one connection is denied");
   check(m.pendingApprovals().size() == 1, "one pending approval listed");
   check(m.pendingApprovals().get(0).sessionId == waiting.sessionId,
    "pending approval carries the session id");
   WirelessSessionManager.ApproveResult approved = m.approve(waiting.sessionId);
   check(approved.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED,
    "host approval welcomes");
   check(approved.slot == 0, "first approval takes slot 0");
   check(isHex32(approved.sessionToken), "session token is 32 lowercase hex");
   check(m.approve(waiting.sessionId).kind
    == WirelessSessionManager.ApproveResult.Kind.NOT_PENDING,
    "second approval is NOT_PENDING");
   check(m.pendingApprovals().isEmpty(), "no pendings after approval");
   // Reject path on a second connection.
   Object conn2 = new Object();
   WirelessSessionManager.HelloResult w2 = m.onHello(conn2, hello(party));
   check(m.reject(w2.sessionId), "host reject succeeds");
   check(!m.reject(w2.sessionId), "second reject fails");
   check(m.sessionFor(conn2) == null, "rejected session leaves no connection mapping");
  }

  // ---- 12 cap + 13th rejection ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   List<Object> conns = new ArrayList<>();
   Set<Integer> slots = new HashSet<>();
   for (int i = 0; i < 12; i++) {
    Object c = new Object();
    conns.add(c);
    WirelessSessionManager.HelloResult w = m.onHello(c, hello(party));
    check(w.kind == WirelessSessionManager.HelloResult.Kind.WAITING, "join " + i + " waits");
    WirelessSessionManager.ApproveResult a = m.approve(w.sessionId);
    check(a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED, "join " + i + " welcomed");
    check(slots.add(a.slot), "join " + i + " takes a distinct slot");
   }
   check(slots.size() == 12, "12 distinct slots bound");
   Object c13 = new Object();
   WirelessSessionManager.HelloResult w13 = m.onHello(c13, hello(party));
   check(w13.kind == WirelessSessionManager.HelloResult.Kind.WAITING,
    "13th hello waits (the cap binds at approval)");
   WirelessSessionManager.ApproveResult a13 = m.approve(w13.sessionId);
   check(a13.kind == WirelessSessionManager.ApproveResult.Kind.REJECTED_FULL,
    "13th approval is rejected full");
   check(m.sessionFor(c13) == null, "rejected-full session is removed");
  }

  // ---- pending cap ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   for (int i = 0; i < 12; i++) {
    WirelessSessionManager.HelloResult w = m.onHello(new Object(), hello(party));
    check(w.kind == WirelessSessionManager.HelloResult.Kind.WAITING, "pending " + i + " waits");
   }
   WirelessSessionManager.HelloResult over = m.onHello(new Object(), hello(party));
   check(over.kind == WirelessSessionManager.HelloResult.Kind.DENIED,
    "13th pending hello is denied (pending cap)");
  }

  // ---- disconnect reserves, reclaim restores ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   WirelessSessionManager.ApproveResult a = m.approve(w.sessionId);
   int slot = a.slot;
   String sessionToken = a.sessionToken;
   // Input flows, then the socket dies.
   WirelessSessionManager.InputResult r = m.onInput(conn, input(1, "[]"), index);
   check(r.kind == WirelessSessionManager.InputResult.Kind.APPLIED, "input applies while active");
   m.onDisconnect(conn);
   check(m.sessionFor(conn) == null, "disconnect clears the connection mapping");
   WirelessDiagnostics.Snapshot snap = m.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "192.0.2.1", 28763, clock.nowMs());
   check(snap.activeSessions == 0, "no active sessions after disconnect");
   // The slot is still reserved: a new join takes a different slot.
   Object conn2 = new Object();
   WirelessSessionManager.HelloResult w2 = m.onHello(conn2, hello(party));
   WirelessSessionManager.ApproveResult a2 = m.approve(w2.sessionId);
   check(a2.slot != slot, "reserved slot is not reused by a new join");
   // Reclaim with the wrong token fails; with the right token restores.
   Object conn3 = new Object();
   WirelessSessionManager.HelloResult bad = m.onHello(conn3, helloReclaim(party, TOKEN_B));
   check(bad.kind == WirelessSessionManager.HelloResult.Kind.DENIED,
    "reclaim with the wrong session token is denied");
   Object conn4 = new Object();
   WirelessSessionManager.HelloResult reclaimed = m.onHello(conn4, helloReclaim(party, sessionToken));
   check(reclaimed.kind == WirelessSessionManager.HelloResult.Kind.WELCOMED,
    "reclaim with the right session token is welcomed");
   check(reclaimed.slot == slot, "reclaim restores the same slot");
   check(reclaimed.sessionToken.equals(sessionToken), "reclaim keeps the session token");
   // A second live connection cannot steal the session.
   Object conn5 = new Object();
   WirelessSessionManager.HelloResult steal = m.onHello(conn5, helloReclaim(party, sessionToken));
   check(steal.kind == WirelessSessionManager.HelloResult.Kind.DENIED,
    "reclaim of an active session is denied");
   // The sequence window resets on reclaim: seq 1 applies again.
   WirelessSessionManager.InputResult r2 = m.onInput(conn4, input(1, "[]"), index);
   check(r2.kind == WirelessSessionManager.InputResult.Kind.APPLIED,
    "seq restarts at 1 after reclaim");
  }

  // ---- reclaim window expiry releases the slot ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   WirelessSessionManager.ApproveResult a = m.approve(w.sessionId);
   m.onDisconnect(conn);
   clock.advance(WirelessSessionManager.RECLAIM_WINDOW_MS + 1);
   m.sweep();
   WirelessSessionManager.HelloResult late = m.onHello(new Object(),
    helloReclaim(party, a.sessionToken));
   check(late.kind == WirelessSessionManager.HelloResult.Kind.DENIED,
    "reclaim after the window is denied");
   Object conn2 = new Object();
   WirelessSessionManager.HelloResult w2 = m.onHello(conn2, hello(party));
   WirelessSessionManager.ApproveResult a2 = m.approve(w2.sessionId);
   check(a2.slot == a.slot, "expired slot is reusable by a new join");
  }

  // ---- pending expiry + idle timeout ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   clock.advance(WirelessSessionManager.PENDING_EXPIRY_MS + 1);
   m.sweep();
   check(m.pendingApprovals().isEmpty(), "pending approval expires");
   check(m.approve(w.sessionId).kind == WirelessSessionManager.ApproveResult.Kind.NOT_PENDING,
    "expired pending cannot approve");
   // Idle active session disconnects (slot reserved, cancel pulse set).
   Object conn2 = new Object();
   WirelessSessionManager.HelloResult w2 = m.onHello(conn2, hello(party));
   WirelessSessionManager.ApproveResult a2 = m.approve(w2.sessionId);
   m.onInput(conn2, input(1, "[]"), index);
   clock.advance(WirelessSessionManager.IDLE_TIMEOUT_MS + 1);
   m.sweep();
   WirelessSlotTable.Slot slotView = m.slotTable().snapshot(a2.slot);
   check(!slotView.connected, "idle timeout marks the slot disconnected");
   check(slotView.pendingCancel, "idle timeout raises the cancel pulse");
   // A ping keeps a session alive.
   Object conn3 = new Object();
   WirelessSessionManager.HelloResult w3 = m.onHello(conn3, hello(party));
   WirelessSessionManager.ApproveResult a3 = m.approve(w3.sessionId);
   for (int i = 0; i < 5; i++) {
    clock.advance(WirelessSessionManager.IDLE_TIMEOUT_MS / 2);
    check(m.onPing(conn3), "ping refreshes activity");
    m.sweep();
   }
   check(m.slotTable().snapshot(a3.slot).connected, "pinged session survives sweeps");
   check(!m.onPing(new Object()), "ping from an unknown connection fails");
  }

  // ---- input: stale, gap, dropped, rate limit ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   WirelessSessionManager.InputResult early = m.onInput(conn, input(1, "[]"), index);
   check(early.kind == WirelessSessionManager.InputResult.Kind.UNKNOWN_SESSION,
    "input before approval is rejected");
   m.approve(w.sessionId);
   check(m.onInput(conn, input(1, "[]"), index).kind
    == WirelessSessionManager.InputResult.Kind.APPLIED, "seq 1 applies");
   check(m.onInput(conn, input(1, "[]"), index).kind
    == WirelessSessionManager.InputResult.Kind.STALE, "duplicate seq is stale");
   check(m.onInput(conn, input(5, "[]"), index).kind
    == WirelessSessionManager.InputResult.Kind.APPLIED, "gap seq applies (no rewind rule)");
   check(m.onInput(conn, input(3, "[]"), index).kind
    == WirelessSessionManager.InputResult.Kind.STALE, "older seq is stale");
   check(m.onInput(conn, input(6, "[{\"id\":\"nope\",\"pressed\":true}]"), index).kind
    == WirelessSessionManager.InputResult.Kind.DROPPED, "unknown control id is dropped");
   check(m.onInput(conn, input(7, "[]"), index).kind
    == WirelessSessionManager.InputResult.Kind.APPLIED, "dropped message does not poison the session");
  }
  {
   // Rate limit: burst 30, then limited; refill reopens.
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   m.approve(w.sessionId);
   int applied = 0;
   for (int i = 1; i <= 40; i++) {
    WirelessSessionManager.InputResult r = m.onInput(conn, input(i, "[]"), index);
    if (r.kind == WirelessSessionManager.InputResult.Kind.APPLIED) applied++;
    else check(r.kind == WirelessSessionManager.InputResult.Kind.RATE_LIMITED,
     "over-burst input is rate limited, not dropped");
   }
   check(applied == 30, "burst allows exactly 30 inputs, got " + applied);
   clock.advance(1000);
   check(m.onInput(conn, input(41, "[]"), index).kind
    == WirelessSessionManager.InputResult.Kind.APPLIED, "refill reopens input after 1s");
  }

  // ---- global connection rate ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   int allowed = 0;
   for (int i = 0; i < 35; i++) if (m.noteConnection()) allowed++;
   check(allowed == 30, "global limiter allows 30 connections, got " + allowed);
   clock.advance(2000);
   check(m.noteConnection(), "global limiter refills (30/min)");
  }

  // ---- fight deferral + drain ----
  {
   FakeClock clock = new FakeClock();
   boolean[] fight = {true};
   WirelessSessionManager m = manager(clock, fight);
   String party = m.startParty();
   Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   WirelessSessionManager.ApproveResult a = m.approve(w.sessionId);
   check(a.kind == WirelessSessionManager.ApproveResult.Kind.DEFERRED,
    "approval during a fight defers");
   check(a.slot == -1 && a.sessionToken == null, "deferred approval grants nothing yet");
   fight[0] = false;
   List<WirelessSessionManager.ApproveResult> drained = m.drainDeferred();
   check(drained.size() == 1, "drain promotes exactly one deferred session");
   check(drained.get(0).kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED,
    "drained session is welcomed");
   check(drained.get(0).slot == 0, "drained session takes slot 0");
   check(isHex32(drained.get(0).sessionToken), "drained session gets a session token");
   check(m.drainDeferred().isEmpty(), "second drain is empty");
  }

  // ---- slot table: stride, one-shots, cancel ----
  {
   WirelessSlotTable table = new WirelessSlotTable();
   WirelessProtocol.LayoutIndex idx = testIndex();
   // Press Throw + hold Confirm/Charge/Guard, move stick.
   WirelessProtocol.InputState state;
   try {
    state = WirelessProtocol.resolve(idx, input(1,
     "[{\"id\":\"move\",\"x\":0.5,\"y\":-0.5},{\"id\":\"btn-throw\",\"pressed\":true},"
     + "{\"id\":\"btn-confirm\",\"pressed\":true},{\"id\":\"btn-charge\",\"pressed\":true},"
     + "{\"id\":\"btn-guard\",\"pressed\":true}]"));
   } catch (WirelessProtocol.ProtocolException e) {
    throw new AssertionError("stride input rejected: " + e.getMessage());
   }
   table.applyInput(3, state, 1000L);
   float[] stride = new float[11];
   boolean collect = table.writeStride(3, stride);
   check(stride[0] == 0.5f && stride[1] == -0.5f, "stride carries stick axes");
   check(stride[4] == 1f, "stride fire set on Throw rising edge");
   check(stride[5] == 1f, "stride connected set");
   check(stride[6] == 0f, "stride dodge clear");
   check(stride[7] == 1f, "stride charge held");
   check(stride[8] == 0f, "stride cancel clear");
   check(stride[9] == 1f, "stride interact held (Confirm)");
   check(stride[10] == 1f, "stride guard held");
   check(!collect, "stride collect bit clear");
   // Release Throw within the same frame interval: the one-shot stays.
   try {
    state = WirelessProtocol.resolve(idx, input(2,
     "[{\"id\":\"btn-throw\",\"pressed\":false}]"));
   } catch (WirelessProtocol.ProtocolException e) {
    throw new AssertionError("release input rejected");
   }
   table.applyInput(3, state, 1001L);
   table.writeStride(3, stride);
   check(stride[4] == 1f, "one-shot survives a press+release within one interval (set-only)");
   table.clearOneShots(3);
   table.writeStride(3, stride);
   check(stride[4] == 0f, "frame copy clears the one-shot");
   // Collect rising edge sets the collect bit.
   try {
    state = WirelessProtocol.resolve(idx, input(3,
     "[{\"id\":\"btn-collect\",\"pressed\":true}]"));
   } catch (WirelessProtocol.ProtocolException e) {
    throw new AssertionError("collect input rejected");
   }
   table.applyInput(3, state, 1002L);
   check(table.writeStride(3, stride), "collect rising edge sets the collect bit");
   table.clearOneShots(3);
   check(!table.writeStride(3, stride), "frame copy clears the collect bit");
   // Dodge rising edge.
   try {
    state = WirelessProtocol.resolve(idx, input(4, "[{\"id\":\"btn-dodge\",\"pressed\":true}]"));
   } catch (WirelessProtocol.ProtocolException e) {
    throw new AssertionError("dodge input rejected");
   }
   table.applyInput(3, state, 1003L);
   table.writeStride(3, stride);
   check(stride[6] == 1f, "dodge rising edge sets the dodge slot");
   // Disconnect: zeroed pad, cancel pulse, connected clear.
   table.markDisconnected(3);
   table.writeStride(3, stride);
   check(stride[0] == 0f && stride[1] == 0f, "disconnect zeroes axes");
   check(stride[4] == 0f && stride[6] == 0f, "disconnect clears one-shots");
   check(stride[5] == 0f, "disconnect clears connected");
   check(stride[8] == 1f, "disconnect raises the cancel pulse");
   check(stride[9] == 0f && stride[10] == 0f, "disconnect clears held actions");
   table.clearCancel(3);
   table.writeStride(3, stride);
   check(stride[8] == 0f, "reader clears the cancel pulse");
   // Stale input is ignored.
   table.prepareReclaim(3);
   try {
    state = WirelessProtocol.resolve(idx, input(9, "[{\"id\":\"move\",\"x\":1,\"y\":0}]"));
   } catch (WirelessProtocol.ProtocolException e) {
    throw new AssertionError("reclaim input rejected");
   }
   table.applyInput(3, state, 1004L);
   try {
    state = WirelessProtocol.resolve(idx, input(9, "[{\"id\":\"move\",\"x\":-1,\"y\":0}]"));
   } catch (WirelessProtocol.ProtocolException e) {
    throw new AssertionError("stale input rejected");
   }
   table.applyInput(3, state, 1005L);
   table.writeStride(3, stride);
   check(stride[0] == 1f, "stale frame does not rewind the axes");
   // Slot bounds.
   boolean threw = false;
   try {
    table.applyInput(12, state, 1006L);
   } catch (IllegalArgumentException e) {
    threw = true;
   }
   check(threw, "slot 12 is rejected");
  }

  // ---- rate limiter unit behavior ----
  {
   FakeClock clock = new FakeClock();
   WirelessRateLimiter limiter = new WirelessRateLimiter(2, 10, clock);
   check(limiter.tryAcquire() && limiter.tryAcquire(), "burst of 2 acquired");
   check(!limiter.tryAcquire(), "third acquire denied at burst");
   clock.advance(100);
   check(limiter.tryAcquire(), "100ms refills 1 token at 10/s");
   check(!limiter.tryAcquire(), "no second token after 100ms");
   clock.advance(10000);
   check(limiter.tryAcquire() && limiter.tryAcquire(), "long idle refills to capacity");
   check(!limiter.tryAcquire(), "capacity caps the refill");
  }

  // ---- diagnostics snapshot ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   m.onHello(new Object(), hello("00000000000000000000000000000000"));
   Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   m.approve(w.sessionId);
   m.onHello(new Object(), hello(party));
   WirelessDiagnostics.Snapshot snap = m.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "192.0.2.1", 28763, clock.nowMs());
   check(snap.activeSessions == 1, "snapshot counts 1 active");
   check(snap.pendingApprovals == 1, "snapshot counts 1 pending");
   check(snap.authFailures == 1, "snapshot counts 1 auth failure");
   check(snap.handshakesCompleted == 2, "snapshot counts 2 completed hellos");
   check(snap.connections.size() == 2, "snapshot lists 2 connections");
   check(WirelessDiagnostics.isolationSuspected(snap, clock.nowMs() + 31000, 30000) == false,
    "isolation heuristic is false once handshakes completed");
   WirelessDiagnostics.Snapshot quiet = m.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "192.0.2.1", 28763, clock.nowMs());
   quiet.handshakesCompleted = 0;
   quiet.startedMs = clock.nowMs() - 31000;
   check(WirelessDiagnostics.isolationSuspected(quiet, clock.nowMs(), 30000),
    "isolation heuristic fires after 30s with zero handshakes");
  }

  // ---- end party clears everything ----
  {
   FakeClock clock = new FakeClock();
   WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   for (int i = 0; i < 3; i++) {
    Object c = new Object();
    WirelessSessionManager.HelloResult w = m.onHello(c, hello(party));
    m.approve(w.sessionId);
   }
   m.endParty();
   WirelessDiagnostics.Snapshot snap = m.snapshot(WirelessDiagnostics.ServerState.OFF,
    null, null, 0, 0);
   check(snap.connections.isEmpty(), "endParty clears all sessions");
   check(m.pendingApprovals().isEmpty(), "endParty clears pendings");
   String party2 = m.startParty();
   Object c = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(c, hello(party2));
   check(m.approve(w.sessionId).slot == 0, "fresh party reuses slot 0");
  }

  // ---- concurrent joins: 12 threads, exactly 12 slots ----
  {
   FakeClock clock = new FakeClock();
   final WirelessSessionManager m = manager(clock, new boolean[]{false});
   final String party = m.startParty();
   ExecutorService pool = Executors.newFixedThreadPool(12);
   final CountDownLatch ready = new CountDownLatch(12);
   final CountDownLatch go = new CountDownLatch(1);
   List<Future<Integer>> futures = new ArrayList<>();
   for (int i = 0; i < 12; i++) {
    futures.add(pool.submit(() -> {
     ready.countDown();
     go.await();
     Object c = new Object();
     WirelessSessionManager.HelloResult w = m.onHello(c, hello(party));
     if (w.kind != WirelessSessionManager.HelloResult.Kind.WAITING) return -1;
     WirelessSessionManager.ApproveResult a = m.approve(w.sessionId);
     return a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED ? a.slot : -2;
    }));
   }
   ready.await(5, TimeUnit.SECONDS);
   go.countDown();
   Set<Integer> slots = new HashSet<>();
   for (Future<Integer> f : futures) {
    int slot = f.get(10, TimeUnit.SECONDS);
    check(slot >= 0, "concurrent join gets a slot, got " + slot);
    check(slots.add(slot), "concurrent joins take distinct slots");
   }
   check(slots.size() == 12, "12 concurrent joins fill all 12 slots");
   pool.shutdown();
   check(pool.awaitTermination(5, TimeUnit.SECONDS), "join pool terminates");
  }
  {
   // Concurrent input hammer: 8 threads x 100 inputs on one session.
   FakeClock clock = new FakeClock();
   final WirelessSessionManager m = manager(clock, new boolean[]{false});
   String party = m.startParty();
   final Object conn = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(conn, hello(party));
   final WirelessSessionManager.ApproveResult a = m.approve(w.sessionId);
   // The rate limiter would throttle this; advance the clock per batch
   // is racy, so instead verify the slot table directly under
   // concurrency: 8 threads applying increasing sequences.
   final WirelessSlotTable table = m.slotTable();
   ExecutorService pool = Executors.newFixedThreadPool(8);
   final CountDownLatch go = new CountDownLatch(1);
   List<Future<?>> futures = new ArrayList<>();
   for (int t = 0; t < 8; t++) {
    final int threadId = t;
    futures.add(pool.submit(() -> {
     go.await();
     for (int i = 1; i <= 100; i++) {
      WirelessProtocol.InputState st = new WirelessProtocol.InputState();
      st.seq = threadId * 1000L + i;
      st.pad.stickX = threadId;
      table.applyInput(a.slot, st, 1000L + i);
     }
     return null;
    }));
   }
   go.countDown();
   for (Future<?> f : futures) f.get(10, TimeUnit.SECONDS);
   pool.shutdown();
   check(pool.awaitTermination(5, TimeUnit.SECONDS), "hammer pool terminates");
   WirelessSlotTable.Slot view = table.snapshot(a.slot);
   check(view.lastSeq >= 1 && view.lastSeq <= 7100, "hammer leaves a sane lastSeq: " + view.lastSeq);
   check(view.connected, "hammer leaves the slot connected");
  }

  // ---- default constructor smoke ----
  {
   WirelessSessionManager m = new WirelessSessionManager();
   String party = m.startParty();
   check(isHex32(party), "default-constructed manager issues a party token");
   Object c = new Object();
   WirelessSessionManager.HelloResult w = m.onHello(c, hello(party));
   check(w.kind == WirelessSessionManager.HelloResult.Kind.WAITING, "default manager waits");
   check(m.approve(w.sessionId).kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED,
    "default manager welcomes");
  }

  System.out.println("WirelessSessionChecks: " + checks + " checks passed");
 }
}
