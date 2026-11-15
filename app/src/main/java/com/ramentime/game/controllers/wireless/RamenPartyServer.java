package com.ramentime.game.controllers.wireless;

import android.util.Log;
import com.ramentime.game.controllers.wireless.layout.LayoutJson;
import java.io.IOException;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import org.java_websocket.WebSocket;
import org.java_websocket.drafts.Draft;
import org.java_websocket.framing.CloseFrame;
import org.java_websocket.handshake.ClientHandshake;
import org.java_websocket.server.WebSocketServer;

/** The party server: a Java-WebSocket backend on loopback plus the
 * front proxy on the public port, plus the session manager and the
 * sweeper. Android glue is limited to android.util.Log; everything
 * else is plain Java SE + Java-WebSocket.
 *
 * <p>Shipped configuration (the 5-point proof runs against exactly
 * this): proxy (mitigation C) in front, BoundedDraft (mitigation A)
 * with maxFrameSize 4096 and a 4096-byte reassembled-message cap,
 * 2 decoder workers, the library's connection-lost checker DISABLED
 * (setConnectionLostTimeout(0)) so the manager's app-level idle sweep
 * is the single close path and no double-close race exists.
 *
 * <p>Logging: Java-WebSocket logs through slf4j, and no binding ships
 * (documented NOP decision, see docs/wireless/protocol-v1.md), so the
 * library itself is silent. This server logs every connection
 * lifecycle event via android.util.Log directly: no observability is
 * lost. Tokens are never logged.
 *
 * <p>Threading: decoder workers call the backend callbacks
 * concurrently across connections; the manager serializes all state.
 * Replies are sent after manager calls return, never under the manager
 * lock. The sweeper thread runs the idle/expiry sweep and closes
 * sockets whose sessions ended. */
public final class RamenPartyServer {
 private static final String TAG = "RamenParty";
 /** Per-frame payload cap handed to the library (decode-time check). */
 public static final int MAX_FRAME_SIZE = 4096;
 /** Reassembled-message cap handed to BoundedDraft. */
 public static final int MAX_MESSAGE_BYTES = 4096;
 /** Decoder workers: enough for 12 concurrent controllers without
  * oversubscribing the phone. */
 public static final int DECODER_WORKERS = 2;
 /** Sweeper interval. */
 public static final long SWEEP_INTERVAL_MS = 1000L;
 /** A handshake that never produces a hello is closed after 10s. */
 public static final long HELLO_TIMEOUT_MS = 10_000L;

 private final InetAddress bindAddress;
 private final int publicPort;
 private final WirelessSessionManager manager;
 private final WirelessProtocol.LayoutIndex layoutIndex;
 private final Map<String, byte[]> assets;
 private final Map<String, String> contentTypes;
 private final Map<WebSocket, Long> openTimes = new ConcurrentHashMap<>();
 private final CountDownLatch backendStarted = new CountDownLatch(1);
 private volatile Exception backendStartError;
 private volatile Backend backend;
 private volatile WirelessProxy proxy;
 private volatile Thread sweeperThread;
 private volatile boolean running = false;
 private volatile long startedMs = 0;
 private volatile String problem = null;
 private volatile WirelessDiagnostics.ServerState state =
  WirelessDiagnostics.ServerState.OFF;

 public RamenPartyServer(InetAddress bindAddress, int publicPort,
   WirelessSessionManager manager, WirelessProtocol.LayoutIndex layoutIndex,
   Map<String, byte[]> assets, Map<String, String> contentTypes) {
  if (bindAddress == null || manager == null || layoutIndex == null
   || assets == null || contentTypes == null) {
   throw new IllegalArgumentException("party server needs address, manager, layout, assets");
  }
  this.bindAddress = bindAddress;
  this.publicPort = publicPort;
  this.manager = manager;
  this.layoutIndex = layoutIndex;
  this.assets = new LinkedHashMap<>(assets);
  this.contentTypes = new LinkedHashMap<>(contentTypes);
 }

 /** Start the party: generate the party token, bind the loopback
  * backend, bind the public proxy, start the sweeper. Throws
  * IOException when either bind fails (caller reports
  * {@link WirelessDiagnostics#BIND_FAILED}). Idempotent: starting a
  * running server is a no-op. */
 public synchronized void start() throws IOException {
  if (running) return;
  problem = null;
  state = WirelessDiagnostics.ServerState.STARTING;
  manager.startParty();
  List<Draft> drafts = new ArrayList<>();
  drafts.add(new BoundedDraft(MAX_FRAME_SIZE, MAX_MESSAGE_BYTES));
  backend = new Backend(new InetSocketAddress("127.0.0.1", 0), drafts);
  backend.setConnectionLostTimeout(0);
  backend.setDaemon(true);
  backend.start();
  boolean bound;
  try {
   bound = backendStarted.await(5, TimeUnit.SECONDS);
  } catch (InterruptedException e) {
   Thread.currentThread().interrupt();
   stopBackendQuietly();
   state = WirelessDiagnostics.ServerState.FAILED;
   problem = WirelessDiagnostics.BIND_FAILED;
   throw new IOException("interrupted while starting backend", e);
  }
  if (!bound || backendStartError != null) {
   stopBackendQuietly();
   state = WirelessDiagnostics.ServerState.FAILED;
   problem = WirelessDiagnostics.BIND_FAILED;
   throw new IOException("backend bind failed", backendStartError);
  }
  int backendPort = backend.getPort();
  try {
   proxy = new WirelessProxy(bindAddress, publicPort, backendPort, assets, contentTypes);
  } catch (IOException e) {
   stopBackendQuietly();
   state = WirelessDiagnostics.ServerState.FAILED;
   problem = WirelessDiagnostics.BIND_FAILED;
   throw e;
  }
  proxy.start();
  startedMs = System.currentTimeMillis();
  running = true;
  state = WirelessDiagnostics.ServerState.RUNNING;
  sweeperThread = new Thread(this::sweepLoop, "ramen-party-sweeper");
  sweeperThread.setDaemon(true);
  sweeperThread.start();
  Log.i(TAG, "party started on " + bindAddress.getHostAddress() + ":" + publicPort
   + " (backend 127.0.0.1:" + backendPort + ")");
 }

 /** End the party: stop the sweeper, proxy, and backend, and clear all
  * sessions, slots, and tokens. Idempotent. */
 public synchronized void stop() {
  if (!running && state == WirelessDiagnostics.ServerState.OFF) return;
  running = false;
  state = WirelessDiagnostics.ServerState.OFF;
  if (sweeperThread != null) {
   sweeperThread.interrupt();
   sweeperThread = null;
  }
  if (proxy != null) {
   proxy.stop();
   proxy = null;
  }
  stopBackendQuietly();
  manager.endParty();
  openTimes.clear();
  Log.i(TAG, "party stopped");
 }

 private void stopBackendQuietly() {
  if (backend == null) return;
  try {
   backend.stop(1000);
  } catch (InterruptedException e) {
   Thread.currentThread().interrupt();
  }
  backend = null;
 }

 public boolean isRunning() {
  return running;
 }

 public WirelessSessionManager manager() {
  return manager;
 }

 public WirelessProxy proxy() {
  return proxy;
 }

 public String partyToken() {
  return manager.partyToken();
 }

 public String boundHost() {
  return bindAddress.getHostAddress();
 }

 public int publicPort() {
  return publicPort;
 }

 /** Loopback backend port, for the proof harness and diagnostics.
  * Public: the backend binds 127.0.0.1 only, so the port number is
  * not a secret; the loopback bind is the security property.
  * Returns -1 when the server is not running. */
 public int backendPort() {
  Backend b = backend;
  return b == null ? -1 : b.getPort();
 }

 /** Diagnostics snapshot for the host UI. */
 public WirelessDiagnostics.Snapshot snapshot() {
  String currentProblem = problem;
  if (currentProblem == null && state == WirelessDiagnostics.ServerState.RUNNING
   && WirelessDiagnostics.isolationSuspected(
    manager.snapshot(state, null, boundHost(), publicPort, startedMs),
    System.currentTimeMillis(), 30_000L)) {
   currentProblem = WirelessDiagnostics.CLIENT_ISOLATION;
  }
  return manager.snapshot(state, currentProblem, boundHost(), publicPort, startedMs);
 }

 private void sweepLoop() {
  while (running) {
   try {
    Thread.sleep(SWEEP_INTERVAL_MS);
   } catch (InterruptedException e) {
    return;
   }
   try {
    manager.sweep();
    closeStaleSockets();
   } catch (RuntimeException e) {
    Log.e(TAG, "sweeper error", e);
   }
  }
 }

 /** Close sockets whose session ended (idle timeout, expiry) and
  * sockets that never sent a hello. The session stays reclaimable;
  * only the socket dies. */
 private void closeStaleSockets() {
  Backend b = backend;
  if (b == null) return;
  long now = System.currentTimeMillis();
  for (WebSocket conn : b.getConnections()) {
   WirelessSessionManager.Session s = manager.sessionFor(conn);
   if (s != null && s.state == WirelessSessionManager.SessionState.DISCONNECTED) {
    Log.i(TAG, "closing stale socket for disconnected session " + s.id);
    conn.close(CloseFrame.GOING_AWAY, "idle timeout");
   } else if (s == null) {
    Long opened = openTimes.get(conn);
    if (opened != null && now - opened >= HELLO_TIMEOUT_MS) {
     Log.i(TAG, "closing socket with no hello after " + HELLO_TIMEOUT_MS + "ms");
     conn.close(CloseFrame.POLICY_VALIDATION, "no hello");
    }
   }
  }
 }

 /** Close one connection's socket from the host UI (remove/reject).
  * The manager call happens first; this finds the socket by session. */
 public void closeSessionSocket(int sessionId) {
  WebSocket conn = connectionFor(sessionId);
  if (conn != null) conn.close(CloseFrame.NORMAL, "removed by host");
 }

 /** Host approves a pending session: bind the slot, then send the
  * welcome (or the deferred notice, or the full rejection) on the
  * connection. The manager decides; the server notifies. */
 public WirelessSessionManager.ApproveResult approveSession(int sessionId) {
  WirelessSessionManager.ApproveResult r = manager.approve(sessionId);
  notifyApproved(r);
  return r;
 }

 /** Host rejects a pending session: send denied, drop the connection,
  * end the session. */
 public boolean rejectSession(int sessionId) {
  WebSocket conn = connectionFor(sessionId);
  boolean ok = manager.reject(sessionId);
  if (conn != null) {
   Map<String, Object> denied = messageMap("denied");
   denied.put("reason", WirelessDiagnostics.PAIRING_DENIED);
   sendJson(conn, denied);
   conn.close(CloseFrame.POLICY_VALIDATION, WirelessDiagnostics.PAIRING_DENIED);
  }
  return ok;
 }

 /** Host removes a session: end it, release the slot, drop the
  * connection. */
 public boolean removeSession(int sessionId) {
  WebSocket conn = connectionFor(sessionId);
  boolean ok = manager.remove(sessionId);
  if (conn != null) conn.close(CloseFrame.NORMAL, "removed by host");
  return ok;
 }

 /** Promote deferred sessions (fight-end edge, Milestone D) and notify
  * each connection of its outcome. */
 public void drainDeferredSessions() {
  for (WirelessSessionManager.ApproveResult r : manager.drainDeferred()) {
   notifyApproved(r);
  }
 }

 private void notifyApproved(WirelessSessionManager.ApproveResult r) {
  if (r.kind == WirelessSessionManager.ApproveResult.Kind.NOT_PENDING) return;
  WebSocket conn = connectionFor(r.sessionId);
  if (conn == null) return;
  switch (r.kind) {
   case WELCOMED: {
    Map<String, Object> welcome = messageMap("welcome");
    welcome.put("session", r.sessionToken);
    welcome.put("slot", (double) r.slot);
    sendJson(conn, welcome);
    break;
   }
   case DEFERRED: {
    Map<String, Object> waiting = messageMap("waiting");
    waiting.put("reason", "fight in progress");
    sendJson(conn, waiting);
    break;
   }
   case REJECTED_FULL: {
    Map<String, Object> denied = messageMap("denied");
    denied.put("reason", "Party is full");
    sendJson(conn, denied);
    conn.close(CloseFrame.POLICY_VALIDATION, "Party is full");
    break;
   }
   default:
    break;
  }
 }

 private WebSocket connectionFor(int sessionId) {
  Backend b = backend;
  if (b == null) return null;
  for (WebSocket conn : b.getConnections()) {
   WirelessSessionManager.Session s = manager.sessionFor(conn);
   if (s != null && s.id == sessionId) return conn;
  }
  return null;
 }

 private static Map<String, Object> messageMap(String type) {
  Map<String, Object> m = new LinkedHashMap<>();
  m.put("v", 1.0);
  m.put("type", type);
  return m;
 }

 private static void sendJson(WebSocket conn, Map<String, Object> message) {
  if (conn.isOpen()) conn.send(LayoutJson.stringify(message));
 }

 /** The loopback backend. All callbacks run on library threads. */
 private final class Backend extends WebSocketServer {
  Backend(InetSocketAddress address, List<Draft> drafts) {
   super(address, DECODER_WORKERS, drafts);
  }

  @Override
  public void onStart() {
   backendStarted.countDown();
  }

  @Override
  public void onOpen(WebSocket conn, ClientHandshake handshake) {
   openTimes.put(conn, System.currentTimeMillis());
   Log.i(TAG, "connection opened (loopback)");
   if (!manager.noteConnection()) {
    Log.w(TAG, "connection rejected: global rate limit");
    conn.close(CloseFrame.POLICY_VALIDATION, "rate limited");
   }
  }

  @Override
  public void onClose(WebSocket conn, int code, String reason, boolean remote) {
   openTimes.remove(conn);
   WirelessSessionManager.Session s = manager.sessionFor(conn);
   manager.onDisconnect(conn);
   Log.i(TAG, "connection closed code=" + code + " reason=" + reason
    + (s == null ? "" : " session=" + s.id));
  }

  @Override
  public void onMessage(WebSocket conn, String message) {
   WirelessProtocol.Message parsed;
   try {
    parsed = WirelessProtocol.parseMessage(message);
   } catch (WirelessProtocol.ProtocolException e) {
    if (e.fatal) {
     Log.w(TAG, "fatal protocol violation: " + e.getMessage());
     conn.close(e.getMessage().contains("exceeds") ? CloseFrame.TOOBIG
      : CloseFrame.PROTOCOL_ERROR, e.getMessage());
    } else {
     sendError(conn, e.getMessage());
    }
    return;
   }
   switch (parsed.type) {
    case "hello":
     handleHello(conn, parsed.hello);
     break;
    case "input":
     handleInput(conn, parsed.input);
     break;
    case "ping":
     if (manager.onPing(conn)) {
      sendJson(conn, messageMap("pong"));
     } else {
      conn.close(CloseFrame.PROTOCOL_ERROR, "ping before hello");
     }
     break;
    case "bye":
     conn.close(CloseFrame.NORMAL, "bye");
     break;
    default:
     conn.close(CloseFrame.PROTOCOL_ERROR, "unknown message type");
     break;
   }
  }

  @Override
  public void onMessage(WebSocket conn, ByteBuffer bytes) {
   // Binary frames are not part of the protocol.
   conn.close(CloseFrame.REFUSE, "binary frames not supported");
  }

  @Override
  public void onError(WebSocket conn, Exception ex) {
   if (conn == null) {
    // Server-level error. During startup this is the bind failure.
    if (backendStarted.getCount() > 0) {
     backendStartError = ex;
     backendStarted.countDown();
    }
    Log.e(TAG, "server error", ex);
   } else {
    Log.e(TAG, "connection error", ex);
   }
  }

  private void handleHello(WebSocket conn, WirelessProtocol.Hello hello) {
   if (manager.sessionFor(conn) != null) {
    conn.close(CloseFrame.PROTOCOL_ERROR, "duplicate hello");
    return;
   }
   WirelessSessionManager.HelloResult r = manager.onHello(conn, hello);
   switch (r.kind) {
    case WAITING:
     Log.i(TAG, "hello accepted, awaiting host approval, session=" + r.sessionId);
     sendJson(conn, messageMap("waiting"));
     break;
    case WELCOMED:
     Log.i(TAG, "session reclaimed, session=" + r.sessionId + " slot=" + r.slot);
     Map<String, Object> welcome = messageMap("welcome");
     welcome.put("session", r.sessionToken);
     welcome.put("slot", (double) r.slot);
     sendJson(conn, welcome);
     break;
    case DENIED:
     Log.w(TAG, "hello denied: " + r.reason);
     Map<String, Object> denied = messageMap("denied");
     denied.put("reason", r.reason);
     sendJson(conn, denied);
     conn.close(CloseFrame.POLICY_VALIDATION, r.reason);
     break;
   }
  }

  private void handleInput(WebSocket conn, WirelessProtocol.InputFrame frame) {
   WirelessSessionManager.InputResult r = manager.onInput(conn, frame, layoutIndex);
   switch (r.kind) {
    case APPLIED:
    case STALE:
     break; // benign: no reply, the page does not wait for one
    case DROPPED:
    case RATE_LIMITED:
     sendError(conn, r.reason);
     break;
    case UNKNOWN_SESSION:
     conn.close(CloseFrame.PROTOCOL_ERROR, "input before approval");
     break;
   }
  }

  private void sendError(WebSocket conn, String reason) {
   Map<String, Object> error = messageMap("error");
   error.put("reason", reason);
   sendJson(conn, error);
  }
 }
}
