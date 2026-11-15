package com.ramentime.game.controllers.wireless;

import com.ramentime.game.controllers.Assignments;
import com.ramentime.game.controllers.JoinGate;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.*;
import java.util.function.BooleanSupplier;

/** Session + token state machine and slot binding for wireless
 * controllers. Android-free and thread-safe: every public method holds
 * the manager monitor, because decoder-worker callbacks are concurrent
 * across connections (measured threading model: one selector thread plus
 * a decoder-worker pool). The manager performs no I/O and holds no
 * socket references: it returns decisions as value objects and the
 * server acts on them after the call returns, so no socket write ever
 * happens under the manager lock. Lock order: manager, then slot table;
 * the table never calls back.
 *
 * <p>Tokens (threat model, audit section 6.8):
 * <ul>
 * <li>Party token: 128-bit random, one per party, carried in the QR URL.
 * It authenticates a phone to the PARTY only; it never grants a slot.
 * LAN HTTP is not confidential, so a leaked party token is bounded by
 * the host-approval control, not by secrecy.</li>
 * <li>Session token: 128-bit random, issued per approved connection.
 * It reclaims the slot after a disconnect. It never migrates to a
 * second live connection.</li>
 * <li>Slot identity: a separate 64-bit random value, never a credential.
 * It reserves the slot in Assignments. It is deliberately not the
 * token, so a future merge with the physical Assignments instance can
 * never leak a credential into intents or saved state.</li>
 * </ul>
 *
 * <p>Slot binding goes through {@link Assignments} + {@link JoinGate}
 * with the same 12-slot cap and 13th rejection as the physical path.
 * Synthetic device ids come from a reserved high range
 * ({@link #WIRELESS_DEVICE_BASE}); they are keys inside this manager's
 * Assignments instance only and are never looked up by publish() (the
 * slot table is slot-keyed). Capacity accounting: this manager counts
 * wireless sessions against the 12 cap. Cross-domain unification with
 * the physical Assignments instance lands in Milestone D, when the
 * GameActivity seam opens; the allocator is constructor-injected so D
 * swaps it with one line. The fightActive signal is likewise injected
 * and unwired (always false) until D; the deferral logic itself is
 * implemented and tested here.
 *
 * <p>States: PENDING (hello accepted, awaiting host approval),
 * DEFERRED (approved but a fight is active; queued in the JoinGate),
 * ACTIVE (slot bound, input flowing), DISCONNECTED (socket gone, slot
 * reserved, reclaimable by session token), ENDED (released or expired).
 */
public final class WirelessSessionManager {
 /** Reserved synthetic device-id range for wireless connections.
  * Framework-assigned ids are small; this base cannot collide. */
 public static final int WIRELESS_DEVICE_BASE = 0x40000000;
 /** Pending approvals expire after 60s without a host decision. */
 public static final long PENDING_EXPIRY_MS = 60_000L;
 /** Disconnected sessions stay reclaimable for 120s. */
 public static final long RECLAIM_WINDOW_MS = 120_000L;
 /** Active sessions idle for 10s (no input, no ping) are disconnected. */
 public static final long IDLE_TIMEOUT_MS = 10_000L;
 /** At most 12 sessions may await approval at once. */
 public static final int MAX_PENDING = 12;
 /** Per-connection input rate: 120/s sustained, burst 30. */
 public static final double INPUT_RATE_PER_SEC = 120.0;
 public static final double INPUT_BURST = 30.0;
 /** Global new-connection rate: 30/min sustained. */
 public static final double GLOBAL_CONNECT_PER_MIN = 30.0;

 public enum SessionState { PENDING, DEFERRED, ACTIVE, DISCONNECTED, ENDED }

 /** Slot allocator: the seam Milestone D swaps for the shared instance. */
 public interface SlotAllocator {
  /** Bind an identity to a slot; -1 when all 12 are reserved. */
  int allocate(String identity, int syntheticDeviceId);
  /** Mark a slot's device gone, keeping the identity reserved. Must
   * be called on every disconnect: reclaim() refuses a slot whose
   * device is still bound. */
  void disconnect(int syntheticDeviceId);
  /** Re-attach an identity to its reserved slot. */
  boolean reclaim(int slot, String identity, int syntheticDeviceId);
  /** Release a slot reservation. */
  void release(int slot);
  /** Reserved slot count (connected + disconnected). */
  int usedSlots();
 }

 /** Default allocator: Assignments + JoinGate over a private Assignments
  * instance. The fightActive supplier drives JoinGate deferral. */
 public static final class AssignmentAllocator implements SlotAllocator {
  private final Assignments assignments;
  private final JoinGate gate;
  private final BooleanSupplier fightActive;
  public AssignmentAllocator(Assignments assignments, JoinGate gate, BooleanSupplier fightActive) {
   this.assignments = assignments;
   this.gate = gate;
   this.fightActive = fightActive;
  }
  public JoinGate.Verdict gate(int syntheticDeviceId) {
   return gate.evaluate(syntheticDeviceId, null, fightActive.getAsBoolean());
  }
  public void defer(int syntheticDeviceId, String identity) {
   gate.defer(syntheticDeviceId, identity);
  }
  public java.util.Map<Integer, String> drainGate() {
   return gate.drain();
  }
  @Override public int allocate(String identity, int syntheticDeviceId) {
   return assignments.join(syntheticDeviceId, identity, true);
  }
  @Override public void disconnect(int syntheticDeviceId) {
   assignments.disconnect(syntheticDeviceId);
  }
  @Override public boolean reclaim(int slot, String identity, int syntheticDeviceId) {
   return assignments.reclaim(slot, syntheticDeviceId, identity);
  }
  @Override public void release(int slot) {
   assignments.release(slot);
  }
  @Override public int usedSlots() {
   int n = 0;
   for (String idn : assignments.identities) if (idn != null) n++;
   return n;
  }
 }

 /** One session. Fields are manager-private; the UI reads views. */
 public static final class Session {
  public final int id;
  public final String identity;
  public String sessionToken;
  public SessionState state;
  public int slot = -1;
  public Object connectionKey;
  public int syntheticDeviceId = -1;
  public String name;
  public long createdMs;
  public long lastActivityMs;
  public long messages;
  public long dropped;
  public WirelessRateLimiter inputLimiter;
  Session(int id, String identity) {
   this.id = id;
   this.identity = identity;
  }
 }

 /** Host-facing view of a session awaiting approval. No tokens. */
 public static final class PendingView {
  public int sessionId;
  public String name;
  public long waitingMs;
 }

 /** Outcome of onHello. */
 public static final class HelloResult {
  public enum Kind { WAITING, WELCOMED, DENIED }
  public Kind kind;
  public int sessionId = -1;
  public int slot = -1;
  public String sessionToken;
  public String reason;
 }

 /** Outcome of approve. */
 public static final class ApproveResult {
  public enum Kind { WELCOMED, DEFERRED, REJECTED_FULL, NOT_PENDING }
  public Kind kind;
  public int sessionId = -1;
  public int slot = -1;
  public String sessionToken;
 }

 /** Outcome of onInput. */
 public static final class InputResult {
  public enum Kind { APPLIED, STALE, DROPPED, UNKNOWN_SESSION, RATE_LIMITED }
  public Kind kind;
  public String reason;
 }

 private final SlotAllocator allocator;
 private final WirelessSlotTable slotTable;
 private final SecureRandom random = new SecureRandom();
 private final Map<Integer, Session> sessions = new LinkedHashMap<>();
 private final Map<Object, Integer> byConnection = new HashMap<>();
 private final WirelessRateLimiter globalConnectLimiter;
 private final WirelessRateLimiter.Clock clock;
 private int nextSessionId = 1;
 private int nextDeviceSeq = 0;
 private String partyToken;
 private boolean partyRunning = false;
 private long handshakesCompleted = 0;
 private long connectionsRejected = 0;
 private long authFailures = 0;

 public WirelessSessionManager(SlotAllocator allocator, WirelessSlotTable slotTable,
   WirelessRateLimiter.Clock clock) {
  this(allocator, slotTable, clock, GLOBAL_CONNECT_PER_MIN, GLOBAL_CONNECT_PER_MIN);
 }

 /** Full constructor: the global connection limit is injectable so
  * the proof harness can raise it (its 50 attack cycles would
  * otherwise exhaust the production burst and measure the limiter
  * instead of the frame caps). Production always uses the 3-arg
  * constructor; the production default (burst 30, 30/min) is pinned
  * by WirelessSessionChecks. Raising the limit makes the proof's
  * responsiveness criterion stricter, not weaker: churn is uncapped.
  * @param globalConnectBurst connection-burst capacity
  * @param globalConnectPerMin sustained new connections per minute */
 public WirelessSessionManager(SlotAllocator allocator, WirelessSlotTable slotTable,
   WirelessRateLimiter.Clock clock, double globalConnectBurst, double globalConnectPerMin) {
  if (allocator == null || slotTable == null || clock == null) {
   throw new IllegalArgumentException("session manager needs allocator, slot table, clock");
  }
  this.allocator = allocator;
  this.slotTable = slotTable;
  this.clock = clock;
  this.globalConnectLimiter = new WirelessRateLimiter(globalConnectBurst,
   globalConnectPerMin / 60.0, clock);
 }

 /** Convenience constructor: private Assignments + JoinGate, system clock. */
 public WirelessSessionManager() {
  this(new AssignmentAllocator(new Assignments(), new JoinGate(), () -> false),
   new WirelessSlotTable(), System::currentTimeMillis);
 }

 public WirelessSlotTable slotTable() {
  return slotTable;
 }

 private String newToken() {
  byte[] bytes = new byte[16];
  random.nextBytes(bytes);
  StringBuilder s = new StringBuilder(32);
  for (byte b : bytes) s.append(Character.forDigit((b >> 4) & 0xF, 16)).append(Character.forDigit(b & 0xF, 16));
  return s.toString();
 }

 private String newIdentity() {
  byte[] bytes = new byte[8];
  random.nextBytes(bytes);
  StringBuilder s = new StringBuilder("wireless:");
  for (byte b : bytes) s.append(Character.forDigit((b >> 4) & 0xF, 16)).append(Character.forDigit(b & 0xF, 16));
  return s.toString();
 }

 private static boolean tokenEquals(String a, String b) {
  if (a == null || b == null) return false;
  return MessageDigest.isEqual(a.getBytes(java.nio.charset.StandardCharsets.UTF_8),
   b.getBytes(java.nio.charset.StandardCharsets.UTF_8));
 }

 /** Start a party: generate the party token, clear prior state. The
  * caller publishes the token in the QR URL. */
 public synchronized String startParty() {
  endPartyLocked();
  partyToken = newToken();
  partyRunning = true;
  return partyToken;
 }

 /** The current party token, or null when no party runs. */
 public synchronized String partyToken() {
  return partyToken;
 }

 public synchronized boolean partyRunning() {
  return partyRunning;
 }

 /** End the party: close every session, release every slot, clear all
  * tokens. No listener, socket, or token lingers. */
 public synchronized void endParty() {
  endPartyLocked();
 }

 private void endPartyLocked() {
  for (Session s : sessions.values()) {
   if (s.slot >= 0) {
    allocator.release(s.slot);
    slotTable.release(s.slot);
   }
   s.state = SessionState.ENDED;
  }
  sessions.clear();
  byConnection.clear();
  partyToken = null;
  partyRunning = false;
 }

 /** Global connection-rate check, called on every new socket before
  * the handshake is read. False means the connection is dropped. */
 public synchronized boolean noteConnection() {
  boolean ok = globalConnectLimiter.tryAcquire();
  if (!ok) connectionsRejected++;
  return ok;
 }

 /** Handle a hello message on a connection. The connection must not
  * already have a session. Returns WAITING (host must approve),
  * WELCOMED (reclaim), or DENIED (server drops the connection). */
 public synchronized HelloResult onHello(Object connectionKey, WirelessProtocol.Hello hello) {
  HelloResult r = new HelloResult();
  long now = clock.nowMs();
  if (!partyRunning || connectionKey == null || byConnection.containsKey(connectionKey)) {
   r.kind = HelloResult.Kind.DENIED;
   r.reason = WirelessDiagnostics.PAIRING_DENIED;
   return r;
  }
  if (!tokenEquals(hello.token, partyToken)) {
   authFailures++;
   r.kind = HelloResult.Kind.DENIED;
   r.reason = WirelessDiagnostics.PAIRING_DENIED;
   return r;
  }
  if (hello.reclaim != null) {
   // Reclaim: the session token must name a DISCONNECTED session.
   for (Session s : sessions.values()) {
    if (s.state == SessionState.DISCONNECTED && tokenEquals(hello.reclaim, s.sessionToken)) {
     int deviceId = WIRELESS_DEVICE_BASE + (nextDeviceSeq++);
     if (!allocator.reclaim(s.slot, s.identity, deviceId)) {
      r.kind = HelloResult.Kind.DENIED;
      r.reason = WirelessDiagnostics.PAIRING_DENIED;
      return r;
     }
     s.syntheticDeviceId = deviceId;
     s.connectionKey = connectionKey;
     s.state = SessionState.ACTIVE;
     s.lastActivityMs = now;
     s.inputLimiter = new WirelessRateLimiter(INPUT_BURST, INPUT_RATE_PER_SEC, clock);
     byConnection.put(connectionKey, s.id);
     slotTable.prepareReclaim(s.slot);
     slotTable.markConnected(s.slot);
     handshakesCompleted++;
     r.kind = HelloResult.Kind.WELCOMED;
     r.sessionId = s.id;
     r.slot = s.slot;
     r.sessionToken = s.sessionToken;
     return r;
    }
   }
   authFailures++;
   r.kind = HelloResult.Kind.DENIED;
   r.reason = WirelessDiagnostics.PAIRING_DENIED;
   return r;
  }
  int pending = 0;
  for (Session s : sessions.values()) if (s.state == SessionState.PENDING || s.state == SessionState.DEFERRED) pending++;
  if (pending >= MAX_PENDING) {
   r.kind = HelloResult.Kind.DENIED;
   r.reason = "Party is full";
   return r;
  }
  Session s = new Session(nextSessionId++, newIdentity());
  s.state = SessionState.PENDING;
  s.connectionKey = connectionKey;
  s.name = hello.name;
  s.createdMs = now;
  s.lastActivityMs = now;
  s.inputLimiter = new WirelessRateLimiter(INPUT_BURST, INPUT_RATE_PER_SEC, clock);
  sessions.put(s.id, s);
  byConnection.put(connectionKey, s.id);
  handshakesCompleted++;
  r.kind = HelloResult.Kind.WAITING;
  r.sessionId = s.id;
  return r;
 }

 /** Host approves a pending session: bind a slot (or defer during a
  * fight, or reject when full). Only PENDING sessions can approve. */
 public synchronized ApproveResult approve(int sessionId) {
  ApproveResult r = new ApproveResult();
  r.sessionId = sessionId;
  Session s = sessions.get(sessionId);
  if (s == null || s.state != SessionState.PENDING) {
   r.kind = ApproveResult.Kind.NOT_PENDING;
   return r;
  }
  int deviceId = WIRELESS_DEVICE_BASE + (nextDeviceSeq++);
  if (allocator instanceof AssignmentAllocator) {
   JoinGate.Verdict verdict = ((AssignmentAllocator) allocator).gate(deviceId);
   if (verdict == JoinGate.Verdict.DEFERRED_FIGHT) {
    ((AssignmentAllocator) allocator).defer(deviceId, s.identity);
    s.state = SessionState.DEFERRED;
    s.syntheticDeviceId = deviceId;
    r.kind = ApproveResult.Kind.DEFERRED;
    return r;
   }
  }
  int slot = allocator.allocate(s.identity, deviceId);
  if (slot < 0) {
   sessions.remove(s.id);
   byConnection.remove(s.connectionKey);
   s.state = SessionState.ENDED;
   r.kind = ApproveResult.Kind.REJECTED_FULL;
   return r;
  }
  s.slot = slot;
  s.syntheticDeviceId = deviceId;
  s.sessionToken = newToken();
  s.state = SessionState.ACTIVE;
  s.lastActivityMs = clock.nowMs();
  slotTable.markConnected(slot);
  r.kind = ApproveResult.Kind.WELCOMED;
  r.slot = slot;
  r.sessionToken = s.sessionToken;
  return r;
 }

 /** Promote deferred sessions after a fight ends. Milestone D calls
  * this at the fight-end edge; in B the fight signal is unwired, so
  * nothing is ever deferred and this is a tested no-op path. Each
  * result carries its session id; the server notifies the connection.
  * Sessions that find the party full are ended (REJECTED_FULL). */
 public synchronized List<ApproveResult> drainDeferred() {
  List<ApproveResult> results = new ArrayList<>();
  if (!(allocator instanceof AssignmentAllocator)) return results;
  java.util.Map<Integer, String> released = ((AssignmentAllocator) allocator).drainGate();
  if (released.isEmpty()) return results;
  for (Session s : new ArrayList<>(sessions.values())) {
   if (s.state != SessionState.DEFERRED) continue;
   if (!released.containsKey(s.syntheticDeviceId)) continue;
   ApproveResult r = new ApproveResult();
   r.sessionId = s.id;
   int slot = allocator.allocate(s.identity, s.syntheticDeviceId);
   if (slot < 0) {
    sessions.remove(s.id);
    byConnection.remove(s.connectionKey);
    s.state = SessionState.ENDED;
    r.kind = ApproveResult.Kind.REJECTED_FULL;
    results.add(r);
    continue;
   }
   s.slot = slot;
   s.sessionToken = newToken();
   s.state = SessionState.ACTIVE;
   s.lastActivityMs = clock.nowMs();
   slotTable.markConnected(slot);
   r.kind = ApproveResult.Kind.WELCOMED;
   r.slot = slot;
   r.sessionToken = s.sessionToken;
   results.add(r);
  }
  return results;
 }

 /** Host rejects a pending session. The server sends denied and drops
  * the connection. */
 public synchronized boolean reject(int sessionId) {
  Session s = sessions.get(sessionId);
  if (s == null || (s.state != SessionState.PENDING && s.state != SessionState.DEFERRED)) return false;
  sessions.remove(s.id);
  byConnection.remove(s.connectionKey);
  s.state = SessionState.ENDED;
  return true;
 }

 /** Host removes an active session: release the slot, end the session.
  * The server drops the connection. */
 public synchronized boolean remove(int sessionId) {
  Session s = sessions.get(sessionId);
  if (s == null) return false;
  if (s.slot >= 0) {
   allocator.release(s.slot);
   slotTable.release(s.slot);
  }
  sessions.remove(s.id);
  byConnection.remove(s.connectionKey);
  s.state = SessionState.ENDED;
  return true;
 }

 /** Handle an input frame: rate limit, resolve through the layout,
  * apply to the slot table. Only ACTIVE sessions may send input. */
 public synchronized InputResult onInput(Object connectionKey, WirelessProtocol.InputFrame frame,
   WirelessProtocol.LayoutIndex index) {
  InputResult r = new InputResult();
  Integer id = byConnection.get(connectionKey);
  Session s = id == null ? null : sessions.get(id);
  if (s == null || s.state != SessionState.ACTIVE) {
   r.kind = InputResult.Kind.UNKNOWN_SESSION;
   r.reason = "no active session for this connection";
   return r;
  }
  if (!s.inputLimiter.tryAcquire()) {
   s.dropped++;
   r.kind = InputResult.Kind.RATE_LIMITED;
   r.reason = "input rate exceeded";
   return r;
  }
  WirelessProtocol.InputState state;
  try {
   state = WirelessProtocol.resolve(index, frame);
  } catch (WirelessProtocol.ProtocolException e) {
   s.dropped++;
   r.kind = InputResult.Kind.DROPPED;
   r.reason = e.getMessage();
   return r;
  }
  long lastSeq = slotTable.snapshot(s.slot).lastSeq;
  if (frame.seq <= lastSeq) {
   r.kind = InputResult.Kind.STALE;
   r.reason = "stale sequence number";
   return r;
  }
  slotTable.applyInput(s.slot, state, clock.nowMs());
  s.messages++;
  s.lastActivityMs = clock.nowMs();
  r.kind = InputResult.Kind.APPLIED;
  return r;
 }

 /** Heartbeat: refresh activity for a known session. */
 public synchronized boolean onPing(Object connectionKey) {
  Integer id = byConnection.get(connectionKey);
  Session s = id == null ? null : sessions.get(id);
  if (s == null || s.state == SessionState.ENDED) return false;
  s.lastActivityMs = clock.nowMs();
  return true;
 }

 /** A socket closed (or errored): ACTIVE becomes DISCONNECTED with the
  * slot reserved; PENDING/DEFERRED sessions end. */
 public synchronized void onDisconnect(Object connectionKey) {
  Integer id = byConnection.remove(connectionKey);
  if (id == null) return;
  Session s = sessions.get(id);
  if (s == null) return;
  if (s.state == SessionState.ACTIVE) {
   s.state = SessionState.DISCONNECTED;
   s.connectionKey = null;
   allocator.disconnect(s.syntheticDeviceId);
   slotTable.markDisconnected(s.slot);
  } else if (s.state == SessionState.PENDING || s.state == SessionState.DEFERRED) {
   sessions.remove(s.id);
   s.state = SessionState.ENDED;
  }
 }

 /** Periodic sweep: expire pending approvals, reclaim windows, and
  * idle active sessions. Called by the server's sweeper thread. */
 public synchronized void sweep() {
  long now = clock.nowMs();
  List<Integer> end = new ArrayList<>();
  for (Session s : sessions.values()) {
   if (s.state == SessionState.PENDING && now - s.createdMs >= PENDING_EXPIRY_MS) {
    end.add(s.id);
   } else if (s.state == SessionState.DEFERRED && now - s.createdMs >= PENDING_EXPIRY_MS) {
    end.add(s.id);
   } else if (s.state == SessionState.DISCONNECTED && now - s.lastActivityMs >= RECLAIM_WINDOW_MS) {
    if (s.slot >= 0) {
     allocator.release(s.slot);
     slotTable.release(s.slot);
    }
    end.add(s.id);
   } else if (s.state == SessionState.ACTIVE && now - s.lastActivityMs >= IDLE_TIMEOUT_MS) {
    s.state = SessionState.DISCONNECTED;
    s.connectionKey = null;
    allocator.disconnect(s.syntheticDeviceId);
    slotTable.markDisconnected(s.slot);
    // The socket is closed by the server when it notices the session
    // is gone; the session stays reclaimable for the window above.
   }
  }
  for (int id : end) {
   Session s = sessions.remove(id);
   if (s != null) {
    byConnection.remove(s.connectionKey);
    s.state = SessionState.ENDED;
   }
  }
 }

 /** Sessions awaiting a host decision, oldest first. */
 public synchronized List<PendingView> pendingApprovals() {
  List<PendingView> out = new ArrayList<>();
  long now = clock.nowMs();
  for (Session s : sessions.values()) {
   if (s.state == SessionState.PENDING || s.state == SessionState.DEFERRED) {
    PendingView v = new PendingView();
    v.sessionId = s.id;
    v.name = s.name;
    v.waitingMs = now - s.createdMs;
    out.add(v);
   }
  }
  return out;
 }

 /** Session ids for ACTIVE sessions (for the server to close sockets
  * whose sessions the sweep disconnected). */
 public synchronized List<Session> activeSessions() {
  List<Session> out = new ArrayList<>();
  for (Session s : sessions.values()) if (s.state == SessionState.ACTIVE) out.add(s);
  return out;
 }

 /** Find a session by its connection key (for the server's close path). */
 public synchronized Session sessionFor(Object connectionKey) {
  Integer id = byConnection.get(connectionKey);
  return id == null ? null : sessions.get(id);
 }

 /** Diagnostics snapshot. No tokens, no addresses. */
 public synchronized WirelessDiagnostics.Snapshot snapshot(WirelessDiagnostics.ServerState state,
   String problem, String boundAddress, int port, long startedMs) {
  WirelessDiagnostics.Snapshot snap = new WirelessDiagnostics.Snapshot();
  snap.state = state;
  snap.problem = problem;
  snap.boundAddress = boundAddress;
  snap.port = port;
  snap.startedMs = startedMs;
  snap.handshakesCompleted = handshakesCompleted;
  snap.connectionsRejected = connectionsRejected;
  snap.authFailures = authFailures;
  for (Session s : sessions.values()) {
   if (s.state == SessionState.ACTIVE) snap.activeSessions++;
   if (s.state == SessionState.PENDING || s.state == SessionState.DEFERRED) snap.pendingApprovals++;
   WirelessDiagnostics.ConnectionView v = new WirelessDiagnostics.ConnectionView();
   v.sessionId = s.id;
   v.slot = s.slot;
   v.state = s.state.name();
   v.name = s.name == null ? "" : s.name;
   v.lastInputMs = s.lastActivityMs;
   v.messages = s.messages;
   v.dropped = s.dropped;
   snap.connections.add(v);
  }
  return snap;
 }
}
