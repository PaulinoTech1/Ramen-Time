package com.ramentime.game.controllers.wireless;

import com.ramentime.game.controllers.Assignments;
import com.ramentime.game.controllers.JoinGate;
import com.ramentime.game.controllers.wireless.layout.LayoutFormat;
import com.ramentime.game.controllers.wireless.layout.LayoutJson;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.net.SocketException;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.SecureRandom;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Base64;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Random;
import java.util.Set;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;

/** Validation P7, host-side portion: sustained-load harness for the
 * shipped Ramen Party wireless stack (proxy + BoundedDraft + session
 * manager + slot table), driven over loopback by raw-socket clients.
 * This EXTENDS the Milestone B 5-point proof, which covered single
 * attacks and short bursts; it does not duplicate it. What is new
 * here is sustained load + churn: hundreds of connect/disconnect
 * cycles, a 12-client message flood, concurrent abusive clients, the
 * sweeper under wall-clock time, a deterministic manager churn
 * sequence, and the production global connection limiter.
 *
 * <p>Everything runs on loopback on the host JVM. No device, no Wi-Fi,
 * no network beyond 127.0.0.1. Measured numbers are HOST numbers
 * (printed with the environment); they are never phone/Wi-Fi
 * performance. The physical portion (12 real phones, real Wi-Fi,
 * hotspot client cap, latency p95) remains device-owed and is tracked
 * in the P10 backlog. See docs/validation/wireless-load-harness.md.
 *
 * <p>Run via tests/run-wireless-checks.cmd (the Log stub + the pinned
 * jars are on the classpath, as in the proof harness). Exit 0 = all
 * checks pass; any failure throws AssertionError. */
public final class WirelessLoadChecks {
 private static int checks;

 private static void check(boolean ok, String why) {
  ++checks;
  if (!ok) throw new AssertionError(why);
 }

 // ---- load parameters (fixed: the harness is regression-runnable) ----
 static final int CHURN_CYCLES = 300;
 static final int FLOOD_CLIENTS = 12;
 static final long FLOOD_MS = 3000L;
 static final int ABUSE_THREADS = 8;
 static final long ABUSE_MS = 2000L;
 static final int ABUSE_MIN_CYCLES = 80;
 static final int MANAGER_CHURN_OPS = 300;
 static final long HEAP_BOUND_BYTES = 2L * 1024 * 1024;
 static final long HEAP_TOTAL_BOUND_BYTES = 4L * 1024 * 1024;

 static RamenPartyServer server;
 static WirelessSessionManager manager;
 static WirelessSessionManager.AssignmentAllocator alloc;
 static WirelessProxy proxy;
 static int proxyPort;
 static int backendPort;
 static LayoutFormat.Layout layout;
 static String stickId;
 static String buttonId;
 static long serverStartedMs;

 // ---- raw RFC 6455 client (same shape as the proof harness) ----
 static final class Raw {
  final Socket socket;
  final InputStream in;
  final OutputStream out;
  final SecureRandom random = new SecureRandom();

  Raw(String host, int port, int timeoutMs) throws IOException {
   socket = new Socket();
   socket.connect(new InetSocketAddress(host, port), 5000);
   socket.setSoTimeout(timeoutMs);
   in = socket.getInputStream();
   out = socket.getOutputStream();
  }

  void handshake(String origin) throws IOException {
   byte[] keyBytes = new byte[16];
   random.nextBytes(keyBytes);
   String key = Base64.getEncoder().encodeToString(keyBytes);
   StringBuilder req = new StringBuilder();
   req.append("GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\n");
   req.append("Connection: Upgrade\r\nSec-WebSocket-Key: ").append(key).append("\r\n");
   req.append("Sec-WebSocket-Version: 13\r\n");
   if (origin != null) req.append("Origin: ").append(origin).append("\r\n");
   req.append("\r\n");
   out.write(req.toString().getBytes(StandardCharsets.US_ASCII));
   out.flush();
   String head = readHttpHead(8192);
   if (!head.startsWith("HTTP/1.1 101")) {
    throw new IOException("handshake failed: " + head.split("\r\n")[0]);
   }
  }

  String readHttpHead(int cap) throws IOException {
   ByteArrayOutputStream buf = new ByteArrayOutputStream();
   int b;
   while ((b = in.read()) >= 0) {
    buf.write(b);
    if (buf.size() > cap) throw new IOException("http head over cap");
    byte[] a = buf.toByteArray();
    int n = a.length;
    if (n >= 4 && a[n - 4] == '\r' && a[n - 3] == '\n' && a[n - 2] == '\r' && a[n - 1] == '\n') break;
   }
   return new String(buf.toByteArray(), StandardCharsets.US_ASCII);
  }

  void sendFrame(boolean fin, int opcode, byte[] payload, boolean mask) throws IOException {
   ByteArrayOutputStream h = new ByteArrayOutputStream();
   h.write((fin ? 0x80 : 0x00) | opcode);
   int len = payload.length;
   int maskBit = mask ? 0x80 : 0x00;
   if (len < 126) {
    h.write(maskBit | len);
   } else if (len <= 0xFFFF) {
    h.write(maskBit | 126);
    h.write((len >>> 8) & 0xFF);
    h.write(len & 0xFF);
   } else {
    h.write(maskBit | 127);
    long llen = len;
    for (int i = 7; i >= 0; i--) h.write((int) ((llen >>> (8L * i)) & 0xFF));
   }
   byte[] maskKey = new byte[4];
   if (mask) {
    random.nextBytes(maskKey);
    h.write(maskKey);
   }
   out.write(h.toByteArray());
   if (mask) {
    byte[] masked = new byte[len];
    for (int i = 0; i < len; i++) masked[i] = (byte) (payload[i] ^ maskKey[i % 4]);
    out.write(masked);
   } else {
    out.write(payload);
   }
   out.flush();
  }

  void sendText(String text) throws IOException {
   sendFrame(true, 1, text.getBytes(StandardCharsets.UTF_8), true);
  }

  /** Read one frame. Returns int[] {opcode, fin, payload bytes...}, or
   * null on EOF. Throws SocketTimeoutException on timeout. */
  int[] readFrame() throws IOException {
   int b0 = in.read();
   if (b0 < 0) return null;
   int b1 = in.read();
   if (b1 < 0) return null;
   boolean fin = (b0 & 0x80) != 0;
   int opcode = b0 & 0x0F;
   long len = b1 & 0x7F;
   if (len == 126) {
    len = ((readByte() & 0xFF) << 8) | (readByte() & 0xFF);
   } else if (len == 127) {
    len = 0;
    for (int i = 0; i < 8; i++) len = (len << 8) | (readByte() & 0xFF);
   }
   if ((b1 & 0x80) != 0) {
    for (int i = 0; i < 4; i++) readByte();
   }
   if (len > 64 * 1024 * 1024) throw new IOException("absurd server frame length " + len);
   byte[] payload = readFully((int) len);
   if (payload == null) return null;
   int[] r = new int[2 + payload.length];
   r[0] = opcode;
   r[1] = fin ? 1 : 0;
   for (int i = 0; i < payload.length; i++) r[2 + i] = payload[i] & 0xFF;
   return r;
  }

  int readByte() throws IOException {
   int b = in.read();
   if (b < 0) throw new EOFException();
   return b;
  }

  byte[] readFully(int n) throws IOException {
   byte[] buf = new byte[n];
   int off = 0;
   while (off < n) {
    int r = in.read(buf, off, n - off);
    if (r < 0) return null;
    off += r;
   }
   return buf;
  }

  /** Read frames until a CLOSE or timeout/EOF. Returns the close code,
   * -1 on timeout, -2 on EOF/RST without a close frame. */
  int awaitClose(int timeoutMs) throws IOException {
   socket.setSoTimeout(timeoutMs);
   long deadline = System.currentTimeMillis() + timeoutMs;
   try {
    while (System.currentTimeMillis() < deadline) {
     int[] f;
     try {
      f = readFrame();
     } catch (SocketTimeoutException e) {
      return -1;
     } catch (SocketException e) {
      return -2;
     }
     if (f == null) return -2;
     if (f[0] == 8) {
      if (f.length >= 4) return ((f[2] << 8) | f[3]);
      return 0;
     }
    }
   } catch (SocketTimeoutException e) {
    return -1;
   } catch (SocketException e) {
    return -2;
   }
   return -1;
  }

  /** Read until a TEXT frame arrives; returns its payload, or null on
   * timeout, EOF, or a close frame. */
  String readText(int timeoutMs) throws IOException {
   socket.setSoTimeout(timeoutMs);
   long deadline = System.currentTimeMillis() + timeoutMs;
   try {
    while (System.currentTimeMillis() < deadline) {
     int[] f;
     try {
      f = readFrame();
     } catch (SocketTimeoutException e) {
      return null;
     }
     if (f == null) return null;
     if (f[0] == 8) return null;
     if (f[0] == 1) {
      byte[] payload = new byte[f.length - 2];
      for (int i = 0; i < payload.length; i++) payload[i] = (byte) f[2 + i];
      return new String(payload, StandardCharsets.UTF_8);
     }
    }
   } catch (SocketTimeoutException e) {
    return null;
   }
   return null;
  }

  void close() {
   try {
    socket.close();
   } catch (IOException ignored) {
   }
  }
 }

 static long usedHeap() {
  System.gc();
  try {
   Thread.sleep(300);
  } catch (InterruptedException ignored) {
  }
  System.gc();
  Runtime r = Runtime.getRuntime();
  return r.totalMemory() - r.freeMemory();
 }

 static String proxyOrigin() {
  return "http://127.0.0.1:" + proxyPort;
 }

 static WirelessDiagnostics.Snapshot snapshot() {
  return manager.snapshot(WirelessDiagnostics.ServerState.RUNNING, null,
   "127.0.0.1", proxyPort, serverStartedMs);
 }

 static WirelessSessionManager.ApproveResult approveNextPending(long timeoutMs)
  throws InterruptedException {
  long deadline = System.currentTimeMillis() + timeoutMs;
  while (System.currentTimeMillis() < deadline) {
   List<WirelessSessionManager.PendingView> pending = manager.pendingApprovals();
   if (!pending.isEmpty()) return server.approveSession(pending.get(0).sessionId);
   Thread.sleep(20);
  }
  return null;
 }

 /** Connect + handshake + hello, read "waiting", approve, read
  * "welcome". Returns the approved session's id, slot, and token. */
 static final class Approved {
  Raw raw;
  int sessionId;
  int slot;
  String sessionToken;
 }

 static Approved connectApproved(String name) throws Exception {
  Raw c = new Raw("127.0.0.1", proxyPort, 5000);
  try {
   c.handshake(proxyOrigin());
   c.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
    + "\",\"name\":\"" + name + "\"}");
   String waiting = c.readText(2000);
   check(waiting != null && waiting.contains("waiting"),
    name + ": hello did not yield waiting: " + waiting);
   WirelessSessionManager.ApproveResult a = approveNextPending(2000);
   check(a != null && a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED,
    name + ": approval failed");
   String welcome = c.readText(2000);
   check(welcome != null && welcome.contains("welcome"),
    name + ": approval did not yield welcome: " + welcome);
   Map<?, ?> msg = (Map<?, ?>) LayoutJson.parse(welcome);
   Approved out = new Approved();
   out.raw = c;
   out.sessionId = a.sessionId;
   out.slot = ((Double) msg.get("slot")).intValue();
   out.sessionToken = (String) msg.get("session");
   check(out.slot == a.slot, name + ": welcome slot matches the approve result");
   check(out.sessionToken != null && out.sessionToken.length() == 32,
    name + ": welcome carries a 32-hex session token");
   return out;
  } catch (Exception e) {
   c.close();
   throw e;
  }
 }

 static String inputJson(long seq, boolean pressed) {
  double x = 0.3 + (seq % 7) * 0.05;
  double y = -0.4 + (seq % 5) * 0.05;
  return "{\"v\":1,\"type\":\"input\",\"seq\":" + seq + ",\"controls\":[{\"id\":\"" + stickId
   + "\",\"x\":" + x + ",\"y\":" + y + "},{\"id\":\"" + buttonId
   + "\",\"pressed\":" + pressed + "}]}";
 }

 static File findRepoFile(String relative) {
  File dir = new File(System.getProperty("user.dir")).getAbsoluteFile();
  while (dir != null) {
   File f = new File(dir, relative);
   if (f.isFile()) return f;
   dir = dir.getParentFile();
  }
  return null;
 }

 static void printEnv() {
  System.out.println("LOAD-ENV java=" + System.getProperty("java.version")
   + " os=" + System.getProperty("os.name") + " cpus="
   + Runtime.getRuntime().availableProcessors());
 }

 public static void main(String[] args) throws Exception {
  printEnv();
  // ---- setup: real bundled assets + the served layout ----
  Map<String, byte[]> assets = new LinkedHashMap<>();
  String layoutText;
  File pageFile = findRepoFile("app/src/main/assets/controller/index.html");
  check(pageFile != null, "bundled controller assets found above the working directory");
  File base = pageFile.getParentFile();
  assets.put(WirelessProxy.PATH_PAGE, Files.readAllBytes(new File(base, "index.html").toPath()));
  assets.put(WirelessProxy.PATH_JS, Files.readAllBytes(new File(base, "controller.js").toPath()));
  assets.put(WirelessProxy.PATH_CSS, Files.readAllBytes(new File(base, "controller.css").toPath()));
  assets.put(WirelessProxy.PATH_LAYOUT, Files.readAllBytes(new File(base, "layout.json").toPath()));
  layoutText = new String(assets.get(WirelessProxy.PATH_LAYOUT), StandardCharsets.UTF_8);
  layout = LayoutFormat.parse(layoutText);
  for (LayoutFormat.Control c : layout.controls) {
   if (stickId == null && "stick".equals(c.type) && "move".equals(c.role)) stickId = c.id;
   if (buttonId == null && "button".equals(c.type)) buttonId = c.id;
  }
  check(stickId != null && buttonId != null, "served layout has a move stick and a button");
  WirelessProtocol.LayoutIndex index = WirelessProtocol.LayoutIndex.of(layout);
  Map<String, String> types = new LinkedHashMap<>();
  types.put(WirelessProxy.PATH_PAGE, "text/html; charset=utf-8");
  types.put(WirelessProxy.PATH_JS, "text/javascript; charset=utf-8");
  types.put(WirelessProxy.PATH_CSS, "text/css; charset=utf-8");
  types.put(WirelessProxy.PATH_LAYOUT, "application/json; charset=utf-8");
  // Raised global connection limit, as in the proof harness: the
  // churn phases open hundreds of connections and must measure the
  // stack, not the production limiter. The production limiter is
  // asserted separately against a second server (phase 7). The
  // production default stays pinned by WirelessSessionChecks.
  alloc = new WirelessSessionManager.AssignmentAllocator(
   new Assignments(), new JoinGate(), () -> false);
  manager = new WirelessSessionManager(
   alloc, new WirelessSlotTable(), System::currentTimeMillis, 100000.0, 100000.0);
  server = new RamenPartyServer(InetAddress.getByName("127.0.0.1"), 0, manager, index,
   assets, types);
  try {
   server.start();
  } catch (IOException e) {
   throw new AssertionError("server did not start: " + e);
  }
  proxy = server.proxy();
  proxyPort = proxy.publicPort();
  backendPort = server.backendPort();
  serverStartedMs = System.currentTimeMillis();
  check(backendPort > 0, "backend port known");
  System.out.println("LOAD-SETUP proxy 127.0.0.1:" + proxyPort
   + " backend 127.0.0.1:" + backendPort);

  long heap0 = usedHeap();
  try {
   phaseChurn();
   phaseProxyCap();
   phaseFlood();
   phaseAbuse();
   phaseSweeper();
   phaseManagerChurn();
   phaseProductionLimiter();
  } finally {
   server.stop();
  }
  long heap1 = usedHeap();
  long totalGrowth = heap1 - heap0;
  System.out.println("LOAD-MEASURE heap_total_growth_bytes=" + totalGrowth);
  check(totalGrowth < HEAP_TOTAL_BOUND_BYTES,
   "total heap growth " + totalGrowth + " < bound " + HEAP_TOTAL_BOUND_BYTES);
  System.out.println("WirelessLoadChecks: " + checks + " checks passed");
 }

 /** Phase-boundary reset. Disconnected sessions reserve their slot
  * identity for the 120s reclaim window, so a phase that approved
  * 12 clients leaves all 12 identities reserved and the next phase's
  * fresh identities would be REJECTED_FULL. That reservation is
  * correct production behavior (phase 5 asserts it); between phases
  * the harness starts a fresh party, which releases every
  * reservation and mints a fresh party token. (endParty alone would
  * leave the token null, so no new hello could join at all.)
  * Only valid once the previous phase's sockets are all closed and
  * settled: an ACTIVE session here is a harness bug. */
 static void resetParty(String phase) throws Exception {
  // Manager state lags socket close: onDisconnect runs on the
  // selector thread after the previous phase closed its sockets.
  // Settle first; a session still ACTIVE after 5s with a closed
  // socket is a leaked session and fails loudly below.
  for (int i = 0; i < 100; i++) {
   boolean anyActive = false;
   for (WirelessDiagnostics.ConnectionView v : snapshot().connections) {
    if ("ACTIVE".equals(v.state)) anyActive = true;
   }
   if (!anyActive) break;
   Thread.sleep(50);
  }
  for (WirelessDiagnostics.ConnectionView v : snapshot().connections) {
   check(!"ACTIVE".equals(v.state),
    phase + ": no live session may survive into a phase reset");
  }
  manager.startParty();
  check(alloc.usedSlots() == 0,
   phase + ": startParty frees every slot reservation");
  check(snapshot().connections.isEmpty(),
   phase + ": startParty clears every session");
 }

 /** Phase 1: 300 connect/handshake/hello/disconnect cycles through the
  * proxy. Asserts no leak: proxy connections drain to zero, pending
  * sessions end on disconnect, the slot table stays pristine, and the
  * server stays live. Measures sustained connections/sec. */
 static void phaseChurn() throws Exception {
  long handshakesBefore = snapshot().handshakesCompleted;
  long t0 = System.nanoTime();
  for (int i = 0; i < CHURN_CYCLES; i++) {
   Raw c = new Raw("127.0.0.1", proxyPort, 5000);
   c.handshake(proxyOrigin());
   c.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
    + "\",\"name\":\"churn\"}");
   String waiting = c.readText(2000);
   if (waiting == null || !waiting.contains("waiting")) {
    c.close();
    throw new AssertionError("churn cycle " + i + ": no waiting reply: " + waiting);
   }
   c.close();
  }
  long elapsedMs = (System.nanoTime() - t0) / 1000000;
  double perSec = CHURN_CYCLES * 1000.0 / Math.max(1, elapsedMs);
  System.out.println("LOAD-MEASURE churn_cycles=" + CHURN_CYCLES
   + " churn_ms=" + elapsedMs + " churn_per_sec=" + String.format("%.1f", perSec));
  // Settle: decoder threads process the closes asynchronously.
  long deadline = System.currentTimeMillis() + 5000;
  while (System.currentTimeMillis() < deadline) {
   if (proxy.wsConnections() == 0 && snapshot().connections.isEmpty()) break;
   Thread.sleep(50);
  }
  check(proxy.wsConnections() == 0,
   "churn: proxy connections drain to zero, got " + proxy.wsConnections());
  check(snapshot().connections.isEmpty(),
   "churn: no sessions linger after disconnects, got "
   + snapshot().connections.size());
  check(snapshot().handshakesCompleted - handshakesBefore == CHURN_CYCLES,
   "churn: every cycle completed a handshake");
  for (int slot = 0; slot < Assignments.LIMIT; slot++) {
   WirelessSlotTable.Slot s = manager.slotTable().snapshot(slot);
   check(!s.connected && s.lastSeq == -1,
    "churn: slot " + slot + " pristine (pending hellos never touch the table)");
  }
  // Server still live after churn.
  Raw probe = new Raw("127.0.0.1", proxyPort, 5000);
  probe.handshake(proxyOrigin());
  probe.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
   + "\",\"name\":\"probe\"}");
  String waiting = probe.readText(2000);
  probe.close();
  check(waiting != null && waiting.contains("waiting"), "churn: server live after 300 cycles");
  Thread.sleep(200); // let the probe's pending session end on disconnect
 }

 /** Phase 2: the 24-connection proxy cap. 24 held upgrades succeed;
  * the 25th gets 503; the cap counter records it; closing all 24
  * drains the count to zero. */
 static void phaseProxyCap() throws Exception {
  List<Raw> held = new ArrayList<>();
  try {
   for (int i = 0; i < WirelessProxy.MAX_CONNECTIONS; i++) {
    Raw c = new Raw("127.0.0.1", proxyPort, 5000);
    c.handshake(proxyOrigin());
    held.add(c);
   }
   check(proxy.wsConnections() == WirelessProxy.MAX_CONNECTIONS,
    "cap: 24 held upgrades counted, got " + proxy.wsConnections());
   long capBefore = proxy.connectionsClosedAtCap();
   Socket s = new Socket();
   s.connect(new InetSocketAddress("127.0.0.1", proxyPort), 2000);
   s.setSoTimeout(3000);
   byte[] keyBytes = new byte[16];
   new SecureRandom().nextBytes(keyBytes);
   String req = "GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\n"
    + "Connection: Upgrade\r\nSec-WebSocket-Key: "
    + Base64.getEncoder().encodeToString(keyBytes) + "\r\nSec-WebSocket-Version: 13\r\n"
    + "Origin: " + proxyOrigin() + "\r\n\r\n";
   s.getOutputStream().write(req.getBytes(StandardCharsets.US_ASCII));
   s.getOutputStream().flush();
   ByteArrayOutputStream buf = new ByteArrayOutputStream();
   int b;
   while ((b = s.getInputStream().read()) >= 0) {
    buf.write(b);
    byte[] a = buf.toByteArray();
    int n = a.length;
    if (n >= 4 && a[n - 4] == '\r' && a[n - 3] == '\n' && a[n - 2] == '\r' && a[n - 1] == '\n') break;
   }
   s.close();
   String head = new String(buf.toByteArray(), StandardCharsets.US_ASCII);
   check(head.startsWith("HTTP/1.1 503"),
    "cap: 25th upgrade gets 503, got: " + head.split("\r\n")[0]);
   check(proxy.connectionsClosedAtCap() == capBefore + 1,
    "cap: cap counter records exactly the 25th close");
   check(proxy.wsConnections() == WirelessProxy.MAX_CONNECTIONS,
    "cap: count stays 24 after the rejected 25th");
  } finally {
   for (Raw c : held) c.close();
  }
  long deadline = System.currentTimeMillis() + 5000;
  while (System.currentTimeMillis() < deadline && proxy.wsConnections() != 0) Thread.sleep(50);
  check(proxy.wsConnections() == 0, "cap: count drains to zero after all 24 close");
  System.out.println("LOAD-MEASURE proxy_cap_max=" + WirelessProxy.MAX_CONNECTIONS
   + " rejected_25th=503");
 }

 /** Phase 3: 12 approved clients flooding input for 3 seconds.
  * Asserts distinct slots, the per-connection rate limit engaging
  * (drops > 0, applied bounded by burst + refill), stale/duplicate
  * frames never applying, and monotonic per-slot sequences. A reader
  * thread per client drains error replies so socket buffers cannot
  * stall the server. Measures offered/applied/dropped + applied/sec. */
 /** Waits until every connection's applied-message count is unchanged across two
 *  250 ms samples. Bounded: a backlog that never drains fails the check. */
static WirelessDiagnostics.Snapshot awaitDrained() throws InterruptedException {
 long deadline = System.currentTimeMillis() + 15000;
 Map<Integer, Long> prev = null;
 while (true) {
  Thread.sleep(250);
  WirelessDiagnostics.Snapshot cur = snapshot();
  Map<Integer, Long> now = new HashMap<>();
  for (WirelessDiagnostics.ConnectionView v : cur.connections) now.put(v.sessionId, v.messages);
  if (prev != null && now.equals(prev)) return cur;
  if (System.currentTimeMillis() > deadline) throw new AssertionError("flood: backlog did not drain within 15 s");
  prev = now;
 }
}

static void phaseFlood() throws Exception {
  resetParty("flood");
  List<Approved> clients = new ArrayList<>();
  try {
   Set<Integer> slots = new HashSet<>();
   for (int i = 0; i < FLOOD_CLIENTS; i++) {
    Approved a = connectApproved("flood-" + i);
    clients.add(a);
    check(slots.add(a.slot), "flood: slots are distinct, duplicate slot " + a.slot);
   }
   check(slots.size() == FLOOD_CLIENTS, "flood: 12 distinct slots bound");
   long heapBefore = usedHeap();
   AtomicBoolean stop = new AtomicBoolean(false);
   AtomicLong offered = new AtomicLong(0);
   AtomicLong errorReplies = new AtomicLong(0);
   AtomicReference<Throwable> failure = new AtomicReference<>();
   List<Thread> senders = new ArrayList<>();
   List<Thread> readers = new ArrayList<>();
   CountDownLatch go = new CountDownLatch(1);
   for (Approved a : clients) {
    final Raw raw = a.raw;
    Thread reader = new Thread(() -> {
     try {
      raw.socket.setSoTimeout(200);
      while (!stop.get()) {
       int[] f;
       try {
        f = raw.readFrame();
       } catch (SocketTimeoutException e) {
        continue;
       }
       if (f == null) return;
       if (f[0] == 1) {
        byte[] payload = new byte[f.length - 2];
        for (int i = 0; i < payload.length; i++) payload[i] = (byte) f[2 + i];
        String text = new String(payload, StandardCharsets.UTF_8);
        if (text.contains("\"error\"")) errorReplies.incrementAndGet();
       }
      }
     } catch (IOException e) {
      if (!stop.get()) failure.compareAndSet(null, e);
     }
    });
    reader.setDaemon(true);
    readers.add(reader);
    Thread sender = new Thread(() -> {
     try {
      go.await();
      long seq = 1;
      long deadline = System.currentTimeMillis() + FLOOD_MS;
      while (System.currentTimeMillis() < deadline && !stop.get()) {
       raw.sendText(inputJson(seq, (seq % 2) == 0));
       offered.incrementAndGet();
       seq++;
      }
     } catch (Exception e) {
      failure.compareAndSet(null, e);
     }
    });
    sender.setDaemon(true);
    senders.add(sender);
   }
   for (Thread t : readers) t.start();
   for (Thread t : senders) t.start();
   long floodStartMs = System.currentTimeMillis();
   go.countDown();
   for (Thread t : senders) t.join(30000);
   long floodEndMs = System.currentTimeMillis();
   // Drain until the message counters stop moving: the decoder backlog can
   // outlast any fixed delay (a 500 ms sleep let frames land after the
   // baseline was taken, failing the stale-replay probe on session 302).
   WirelessDiagnostics.Snapshot snap = awaitDrained();
   stop.set(true);
   for (Thread t : readers) t.join(5000);
   check(failure.get() == null, "flood: no sender/reader thread failed: " + failure.get());
   Map<Integer, WirelessDiagnostics.ConnectionView> byId = new HashMap<>();
   for (WirelessDiagnostics.ConnectionView v : snap.connections) byId.put(v.sessionId, v);
   long appliedTotal = 0;
   long droppedTotal = 0;
   double elapsedSec = Math.max(0.1, (floodEndMs - floodStartMs + 500) / 1000.0);
   // Per-connection bound: burst 30 + 120/s refill + 120 slack for
   // refill during the drain window and scheduling jitter.
   long perClientBound = 30 + (long) Math.ceil(120.0 * elapsedSec) + 120;
   for (Approved a : clients) {
    WirelessDiagnostics.ConnectionView v = byId.get(a.sessionId);
    check(v != null, "flood: session " + a.sessionId + " still present");
    check(v.messages >= 100,
     "flood: session " + a.sessionId + " applied a real volume, got " + v.messages);
    check(v.messages <= perClientBound,
     "flood: session " + a.sessionId + " applied " + v.messages
     + " exceeds burst+refill bound " + perClientBound);
    check(v.dropped > 0,
     "flood: session " + a.sessionId + " hit the rate limit (dropped=" + v.dropped + ")");
    appliedTotal += v.messages;
    droppedTotal += v.dropped;
    WirelessSlotTable.Slot s = manager.slotTable().snapshot(a.slot);
    check(s.connected && s.lastSeq > 0,
     "flood: slot " + a.slot + " holds applied input (lastSeq=" + s.lastSeq + ")");
   }
   check(errorReplies.get() > 0,
    "flood: rate-limited frames produced error replies (" + errorReplies.get() + ")");
   double appliedPerSec = appliedTotal / elapsedSec;
   System.out.println("LOAD-MEASURE flood_offered=" + offered.get()
    + " flood_applied=" + appliedTotal + " flood_dropped=" + droppedTotal
    + " flood_error_replies=" + errorReplies.get()
    + " flood_applied_per_sec=" + String.format("%.1f", appliedPerSec)
    + " flood_elapsed_ms=" + (floodEndMs - floodStartMs));
   // Stale/duplicate probe: seq 1 and 2 are far below every slot's
   // lastSeq; re-sending them must change nothing.
   Map<Integer, Long> messagesBefore = new HashMap<>();
   Map<Integer, Long> seqBefore = new HashMap<>();
   for (Approved a : clients) {
    messagesBefore.put(a.sessionId, byId.get(a.sessionId).messages);
    seqBefore.put(a.slot, manager.slotTable().snapshot(a.slot).lastSeq);
    a.raw.sendText(inputJson(1, true));
    a.raw.sendText(inputJson(2, false));
   }
   Thread.sleep(500);
   WirelessDiagnostics.Snapshot snap2 = snapshot();
   Map<Integer, WirelessDiagnostics.ConnectionView> byId2 = new HashMap<>();
   for (WirelessDiagnostics.ConnectionView v : snap2.connections) byId2.put(v.sessionId, v);
   for (Approved a : clients) {
    check(byId2.get(a.sessionId).messages == messagesBefore.get(a.sessionId),
     "flood: stale replay added no applications on session " + a.sessionId);
    check(manager.slotTable().snapshot(a.slot).lastSeq == seqBefore.get(a.slot),
     "flood: stale replay did not rewind slot " + a.slot);
   }
   long heapAfter = usedHeap();
   long growth = heapAfter - heapBefore;
   System.out.println("LOAD-MEASURE flood_heap_growth_bytes=" + growth);
   check(growth < HEAP_BOUND_BYTES,
    "flood: heap growth " + growth + " < bound " + HEAP_BOUND_BYTES);
  } finally {
   for (Approved a : clients) a.raw.close();
  }
  // Settle: all 12 sessions become DISCONNECTED, slots stay reserved.
  long deadline = System.currentTimeMillis() + 5000;
  while (System.currentTimeMillis() < deadline) {
   WirelessDiagnostics.Snapshot s = snapshot();
   boolean allGone = true;
   for (WirelessDiagnostics.ConnectionView v : s.connections) {
    if ("ACTIVE".equals(v.state)) allGone = false;
   }
   if (allGone) break;
   Thread.sleep(50);
  }
  check(snapshot().activeSessions == 0, "flood: no ACTIVE sessions remain after close");
 }

 /** Phase 4: 8 concurrent abusive clients (alternating non-fin frames
  * and unmasked frames) through the proxy for a fixed 2s window,
  * while an approved control connection pings every 50ms. Asserts
  * every abusive cycle terminates with the right code family, the
  * violation counters match the observed kind counts exactly, the
  * heap stays bounded, and the control connection never times out
  * with p95 under 1s across at least 20 pongs. */
 static void phaseAbuse() throws Exception {
  resetParty("abuse");
  Approved control = connectApproved("control");
  try {
   long fragBefore = proxy.violationsFragmentation();
   long maskBefore = proxy.violationsUnmasked();
   long heapBefore = usedHeap();
   AtomicInteger terminated1009 = new AtomicInteger();
   AtomicInteger terminated1002 = new AtomicInteger();
   AtomicInteger terminatedRst = new AtomicInteger();
   AtomicInteger unterminated = new AtomicInteger();
   AtomicInteger fragCycles = new AtomicInteger();
   AtomicInteger maskCycles = new AtomicInteger();
   AtomicReference<Throwable> failure = new AtomicReference<>();
   AtomicBoolean stop = new AtomicBoolean(false);
   List<Long> rtts = Collections.synchronizedList(new ArrayList<Long>());
   AtomicInteger timeouts = new AtomicInteger();
   Thread controlThread = new Thread(() -> {
    try {
     while (!stop.get()) {
      long t0 = System.nanoTime();
      control.raw.sendText("{\"v\":1,\"type\":\"ping\"}");
      String pong = control.raw.readText(2000);
      long rttMs = (System.nanoTime() - t0) / 1000000;
      if (pong != null && pong.contains("pong")) rtts.add(rttMs);
      else timeouts.incrementAndGet();
      Thread.sleep(50);
     }
    } catch (Exception e) {
     failure.compareAndSet(null, e);
    }
   });
   controlThread.setDaemon(true);
   long abuseDeadline = System.currentTimeMillis() + ABUSE_MS;
   List<Thread> abusers = new ArrayList<>();
   for (int t = 0; t < ABUSE_THREADS; t++) {
    final int threadNo = t;
    Thread th = new Thread(() -> {
     try {
      int i = 0;
      while (System.currentTimeMillis() < abuseDeadline) {
       boolean fragment = ((threadNo + i) % 2) == 0;
       i++;
       Raw c = new Raw("127.0.0.1", proxyPort, 3000);
       try {
        c.handshake(proxyOrigin());
        byte[] payload = new byte[1024];
        Arrays.fill(payload, (byte) 'X');
        if (fragment) {
         c.sendFrame(false, 1, payload, true);
         fragCycles.incrementAndGet();
        } else {
         c.sendFrame(true, 1, payload, false);
         maskCycles.incrementAndGet();
        }
        int code = c.awaitClose(3000);
        if (code == 1009) terminated1009.incrementAndGet();
        else if (code == 1002) terminated1002.incrementAndGet();
        else if (code == -2) terminatedRst.incrementAndGet();
        else unterminated.incrementAndGet();
       } finally {
        c.close();
       }
      }
     } catch (Exception e) {
      failure.compareAndSet(null, e);
     }
    });
    th.setDaemon(true);
    abusers.add(th);
   }
   controlThread.start();
   for (Thread th : abusers) th.start();
   for (Thread th : abusers) th.join(60000);
   stop.set(true);
   controlThread.join(10000);
   check(failure.get() == null, "abuse: no worker thread failed: " + failure.get());
   int totalCycles = fragCycles.get() + maskCycles.get();
   check(totalCycles >= ABUSE_MIN_CYCLES,
    "abuse: sustained load happened, cycles=" + totalCycles);
   check(unterminated.get() == 0,
    "abuse: every abusive cycle terminated, unterminated=" + unterminated.get());
   check(proxy.violationsFragmentation() - fragBefore == fragCycles.get(),
    "abuse: frag counter +"
    + (proxy.violationsFragmentation() - fragBefore)
    + ", expected +" + fragCycles.get());
   check(proxy.violationsUnmasked() - maskBefore == maskCycles.get(),
    "abuse: unmasked counter +"
    + (proxy.violationsUnmasked() - maskBefore)
    + ", expected +" + maskCycles.get());
   check(timeouts.get() == 0,
    "abuse: control connection never timed out, timeouts=" + timeouts.get());
   List<Long> sorted = new ArrayList<>(rtts);
   Collections.sort(sorted);
   long p95 = sorted.isEmpty() ? -1
    : sorted.get(Math.max(0, (int) Math.ceil(sorted.size() * 0.95) - 1));
   System.out.println("LOAD-MEASURE abuse_cycles=" + totalCycles
    + " abuse_ms=" + ABUSE_MS
    + " closed1009=" + terminated1009.get() + " closed1002=" + terminated1002.get()
    + " rst=" + terminatedRst.get() + " control_pongs=" + sorted.size()
    + " control_p95_ms=" + p95);
   check(sorted.size() >= 20,
    "abuse: control gathered enough pongs under attack, got " + sorted.size());
   check(p95 >= 0 && p95 < 1000,
    "abuse: control p95 " + p95 + "ms under concurrent abuse");
   long heapAfter = usedHeap();
   long growth = heapAfter - heapBefore;
   System.out.println("LOAD-MEASURE abuse_heap_growth_bytes=" + growth);
   check(growth < HEAP_BOUND_BYTES,
    "abuse: heap growth " + growth + " < bound " + HEAP_BOUND_BYTES);
  } finally {
   control.raw.close();
  }
 }

 /** Phase 5: the sweeper under wall-clock time. One approved session
  * pings every 2s and must NEVER be swept; a second goes silent and
  * must be swept to DISCONNECTED with its socket closed; the swept
  * session reclaims the same slot. */
 static void phaseSweeper() throws Exception {
  resetParty("sweeper");
  Approved alive = connectApproved("sweep-alive");
  Approved idle = connectApproved("sweep-idle");
  try {
   AtomicReference<Throwable> failure = new AtomicReference<>();
   AtomicBoolean stopPing = new AtomicBoolean(false);
   AtomicInteger pongs = new AtomicInteger();
   Thread pinger = new Thread(() -> {
    try {
     while (!stopPing.get()) {
      alive.raw.sendText("{\"v\":1,\"type\":\"ping\"}");
      String pong = alive.raw.readText(2000);
      if (pong != null && pong.contains("pong")) pongs.incrementAndGet();
      Thread.sleep(2000);
     }
    } catch (Exception e) {
     failure.compareAndSet(null, e);
    }
   });
   pinger.setDaemon(true);
   pinger.start();
   // Poll for the idle session to be swept (idle timeout 10s + 1s
   // sweep cadence; 20s deadline absorbs scheduling).
   boolean swept = false;
   long deadline = System.currentTimeMillis() + 20000;
   while (System.currentTimeMillis() < deadline) {
    for (WirelessDiagnostics.ConnectionView v : snapshot().connections) {
     if (v.sessionId == idle.sessionId && "DISCONNECTED".equals(v.state)) swept = true;
    }
    if (swept) break;
    Thread.sleep(250);
   }
   check(swept, "sweeper: silent session swept to DISCONNECTED within 20s");
   int closeCode = idle.raw.awaitClose(3000);
   check(closeCode == 1001 || closeCode == -2,
    "sweeper: swept socket closed (GOING_AWAY or RST), got " + closeCode);
   boolean aliveActive = false;
   for (WirelessDiagnostics.ConnectionView v : snapshot().connections) {
    if (v.sessionId == alive.sessionId && "ACTIVE".equals(v.state)) aliveActive = true;
   }
   check(aliveActive, "sweeper: pinging session never swept (still ACTIVE)");
   check(failure.get() == null, "sweeper: pinger thread clean: " + failure.get());
   check(pongs.get() >= 4, "sweeper: pinging session answered pongs throughout (" + pongs.get() + ")");
   stopPing.set(true);
   pinger.join(5000);
   // Reclaim: the swept session's token restores the same slot.
   Raw c2 = new Raw("127.0.0.1", proxyPort, 5000);
   try {
    c2.handshake(proxyOrigin());
    c2.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
     + "\",\"reclaim\":\"" + idle.sessionToken + "\"}");
    String welcome = c2.readText(2000);
    check(welcome != null && welcome.contains("welcome"),
     "sweeper: reclaim after sweep yields welcome: " + welcome);
    Map<?, ?> msg = (Map<?, ?>) LayoutJson.parse(welcome);
    int slot2 = ((Double) msg.get("slot")).intValue();
    check(slot2 == idle.slot, "sweeper: reclaim restores the same slot");
    WirelessSlotTable.Slot s = manager.slotTable().snapshot(idle.slot);
    check(s.connected && s.lastSeq == -1,
     "sweeper: reclaimed slot connected with a reset sequence");
   } finally {
    c2.close();
   }
   System.out.println("LOAD-MEASURE sweeper_idle_swept=true sweeper_live_kept=true");
  } finally {
   alive.raw.close();
   idle.raw.close();
  }
  Thread.sleep(300); // let disconnects land before the next phase
 }

 // ---- manager-level deterministic churn (fake clock, no sockets) ----

 private static final class FakeClock implements WirelessRateLimiter.Clock {
  long now = 1_000_000L;

  @Override public long nowMs() {
   return now;
  }

  void advance(long ms) {
   now += ms;
  }
 }

 private static WirelessProtocol.LayoutIndex testIndex() {
  String json = "{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"t\",\"controls\":["
   + "{\"id\":\"move\",\"type\":\"stick\",\"role\":\"move\"},"
   + "{\"id\":\"btn-throw\",\"type\":\"button\",\"action\":\"Throw\"},"
   + "{\"id\":\"btn-confirm\",\"type\":\"button\",\"action\":\"Confirm\"}]}";
  return WirelessProtocol.LayoutIndex.of(LayoutFormat.parse(json));
 }

 private static WirelessProtocol.InputFrame testInput(long seq) {
  try {
   WirelessProtocol.Message m = WirelessProtocol.parseMessage(
    "{\"v\":1,\"type\":\"input\",\"seq\":" + seq
    + ",\"controls\":[{\"id\":\"move\",\"x\":0.5,\"y\":0.0},"
    + "{\"id\":\"btn-throw\",\"pressed\":true}]}");
   return m.input;
  } catch (WirelessProtocol.ProtocolException e) {
   throw new AssertionError("test input failed to parse: " + e.getMessage());
  }
 }

 private static final class Tracked {
  Object conn;
  int sessionId;
  int slot = -1;
  String sessionToken;
  String state = "?";
  long lastSeq = 0;
 }

 private static void checkManagerInvariants(WirelessSessionManager m,
   WirelessSessionManager.AssignmentAllocator alloc, WirelessSlotTable table) {
  WirelessDiagnostics.Snapshot s = m.snapshot(WirelessDiagnostics.ServerState.RUNNING,
   null, "127.0.0.1", 0, 0);
  Set<Integer> slots = new HashSet<>();
  int reserved = 0;
  for (WirelessDiagnostics.ConnectionView v : s.connections) {
   if (v.slot >= 0 && ("ACTIVE".equals(v.state) || "DISCONNECTED".equals(v.state))) {
    check(slots.add(v.slot), "manager-churn: no double-assigned slot " + v.slot);
    reserved++;
    WirelessSlotTable.Slot snap = table.snapshot(v.slot);
    check(snap.connected == "ACTIVE".equals(v.state),
     "manager-churn: slot " + v.slot + " connected flag matches " + v.state);
   }
  }
  check(alloc.usedSlots() == reserved,
   "manager-churn: allocator reservations (" + alloc.usedSlots()
   + ") match bound sessions (" + reserved + ")");
 }

 /** Phase 6 (manager): 300 seeded mixed operations against one
  * manager under a fake clock, asserting slot/binding invariants
  * after every step, plus a 4-thread concurrent smoke run. */
 static void phaseManagerChurn() throws Exception {
  FakeClock clock = new FakeClock();
  WirelessSessionManager.AssignmentAllocator alloc =
   new WirelessSessionManager.AssignmentAllocator(new Assignments(), new JoinGate(), () -> false);
  WirelessSlotTable table = new WirelessSlotTable();
  WirelessSessionManager m = new WirelessSessionManager(alloc, table, clock,
   100000.0, 100000.0);
  WirelessProtocol.LayoutIndex index = testIndex();
  String party = m.startParty();
  Random rnd = new Random(42);
  List<Tracked> tracked = new ArrayList<>();
  int deniedFull = 0;
  int reclaims = 0;
  for (int step = 0; step < MANAGER_CHURN_OPS; step++) {
   int roll = rnd.nextInt(100);
   if (roll < 40 || tracked.isEmpty()) {
    // New hello.
    Tracked t = new Tracked();
    t.conn = new Object();
    WirelessProtocol.Hello h = new WirelessProtocol.Hello();
    h.token = party;
    h.name = "churn";
    WirelessSessionManager.HelloResult r = m.onHello(t.conn, h);
    if (r.kind == WirelessSessionManager.HelloResult.Kind.WAITING) {
     t.sessionId = r.sessionId;
     t.state = "PENDING";
     tracked.add(t);
    } else {
     check(r.kind == WirelessSessionManager.HelloResult.Kind.DENIED
      && "Party is full".equals(r.reason),
      "manager-churn: unexpected hello denial: " + r.kind + "/" + r.reason);
     deniedFull++;
    }
   } else if (roll < 60) {
    // Approve a random pending session.
    List<Tracked> pend = new ArrayList<>();
    for (Tracked t : tracked) if ("PENDING".equals(t.state)) pend.add(t);
    if (!pend.isEmpty()) {
     Tracked t = pend.get(rnd.nextInt(pend.size()));
     WirelessSessionManager.ApproveResult r = m.approve(t.sessionId);
     if (r.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED) {
      t.slot = r.slot;
      t.sessionToken = r.sessionToken;
      t.state = "ACTIVE";
     } else {
      check(r.kind == WirelessSessionManager.ApproveResult.Kind.REJECTED_FULL,
       "manager-churn: unexpected approve outcome: " + r.kind);
      t.state = "ENDED";
     }
    }
   } else if (roll < 75) {
    // Input on a random active session.
    List<Tracked> act = new ArrayList<>();
    for (Tracked t : tracked) if ("ACTIVE".equals(t.state)) act.add(t);
    if (!act.isEmpty()) {
     Tracked t = act.get(rnd.nextInt(act.size()));
     t.lastSeq++;
     WirelessSessionManager.InputResult r = m.onInput(t.conn, testInput(t.lastSeq), index);
     check(r.kind != WirelessSessionManager.InputResult.Kind.UNKNOWN_SESSION,
      "manager-churn: input on an active session is never unknown");
    }
   } else if (roll < 85) {
    // Disconnect a random active session.
    List<Tracked> act = new ArrayList<>();
    for (Tracked t : tracked) if ("ACTIVE".equals(t.state)) act.add(t);
    if (!act.isEmpty()) {
     Tracked t = act.get(rnd.nextInt(act.size()));
     m.onDisconnect(t.conn);
     t.state = "DISCONNECTED";
    }
   } else if (roll < 90) {
    // Reclaim a random disconnected session (sweep first so the
    // window is enforced: expiry is a sweep action).
    m.sweep();
    reconcile(m, tracked);
    List<Tracked> disc = new ArrayList<>();
    for (Tracked t : tracked) if ("DISCONNECTED".equals(t.state)) disc.add(t);
    if (!disc.isEmpty()) {
     Tracked t = disc.get(rnd.nextInt(disc.size()));
     Object conn2 = new Object();
     WirelessProtocol.Hello h = new WirelessProtocol.Hello();
     h.token = party;
     h.reclaim = t.sessionToken;
     WirelessSessionManager.HelloResult r = m.onHello(conn2, h);
     check(r.kind == WirelessSessionManager.HelloResult.Kind.WELCOMED,
      "manager-churn: reclaim inside the window welcomes: " + r.kind);
     check(r.slot == t.slot, "manager-churn: reclaim restores the same slot");
     t.conn = conn2;
     t.state = "ACTIVE";
     reclaims++;
    }
   } else {
    // Advance time and sweep; reconcile tracking from the snapshot.
    clock.advance(rnd.nextInt(30001));
    m.sweep();
    reconcile(m, tracked);
   }
   // Light invariant every step; full invariant every 25 steps.
   WirelessDiagnostics.Snapshot s = m.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "127.0.0.1", 0, 0);
   Set<Integer> slots = new HashSet<>();
   for (WirelessDiagnostics.ConnectionView v : s.connections) {
    if (v.slot >= 0 && ("ACTIVE".equals(v.state) || "DISCONNECTED".equals(v.state))) {
     check(slots.add(v.slot), "manager-churn step " + step + ": slot " + v.slot + " double-bound");
    }
   }
   if (step % 25 == 0) checkManagerInvariants(m, alloc, table);
   tracked.removeIf(t -> "ENDED".equals(t.state));
  }
  checkManagerInvariants(m, alloc, table);
  // endParty clears even churned state: reservations, sessions, table.
  m.endParty();
  check(m.snapshot(WirelessDiagnostics.ServerState.OFF, null, null, 0, 0)
   .connections.isEmpty(), "manager-churn: endParty clears every session");
  check(alloc.usedSlots() == 0, "manager-churn: endParty frees every slot");
  for (int slot = 0; slot < Assignments.LIMIT; slot++) {
   WirelessSlotTable.Slot s = table.snapshot(slot);
   check(!s.connected && s.lastSeq == -1 && !s.pendingCancel,
    "manager-churn: slot " + slot + " fully released by endParty");
  }
  // Ordering probe + slot reuse run on a FRESH manager: the churned
  // manager legitimately holds identity reservations for the 120s
  // reclaim window, so a fresh identity there would be REJECTED_FULL
  // by design. The probe asserts deterministic ordering, not churn.
  WirelessSessionManager.AssignmentAllocator allocP =
   new WirelessSessionManager.AssignmentAllocator(new Assignments(), new JoinGate(), () -> false);
  WirelessSlotTable tableP = new WirelessSlotTable();
  FakeClock clockP = new FakeClock();
  WirelessSessionManager mp = new WirelessSessionManager(
   allocP, tableP, clockP, 100000.0, 100000.0);
  String partyP = mp.startParty();
  // Ordering probe, deterministic: seqs 5,3,4,5,6 apply 5 and 6 only.
  {
   Object conn = new Object();
   WirelessProtocol.Hello h = new WirelessProtocol.Hello();
   h.token = partyP;
   WirelessSessionManager.HelloResult w = mp.onHello(conn, h);
   check(w.kind == WirelessSessionManager.HelloResult.Kind.WAITING,
    "ordering: probe hello waits");
   WirelessSessionManager.ApproveResult a = mp.approve(w.sessionId);
   check(a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED,
    "ordering: probe approved");
   clockP.advance(1000); // refill the fresh input limiter
   int applied = 0;
   for (long seq : new long[]{5, 3, 4, 5, 6}) {
    WirelessSessionManager.InputResult r = mp.onInput(conn, testInput(seq), index);
    if (r.kind == WirelessSessionManager.InputResult.Kind.APPLIED) applied++;
    else check(r.kind == WirelessSessionManager.InputResult.Kind.STALE,
     "ordering: non-applied frame is STALE, got " + r.kind);
   }
   check(applied == 2, "ordering: exactly seqs 5 and 6 apply, got " + applied);
   check(tableP.snapshot(a.slot).lastSeq == 6, "ordering: lastSeq ends at 6, no rewind");
   mp.remove(a.sessionId);
  }
  // Freed slots are reusable: fill all 12, release all, fill again.
  {
   List<Integer> ids = new ArrayList<>();
   for (int i = 0; i < Assignments.LIMIT; i++) {
    Object conn = new Object();
    WirelessProtocol.Hello h = new WirelessProtocol.Hello();
    h.token = partyP;
    WirelessSessionManager.HelloResult w = mp.onHello(conn, h);
    check(w.kind == WirelessSessionManager.HelloResult.Kind.WAITING, "reuse: hello " + i + " waits");
    WirelessSessionManager.ApproveResult a = mp.approve(w.sessionId);
    check(a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED,
     "reuse: approve " + i + " welcomes");
    ids.add(a.sessionId);
   }
   check(allocP.usedSlots() == Assignments.LIMIT, "reuse: all 12 slots bound");
   for (int id : ids) check(mp.remove(id), "reuse: host remove succeeds");
   check(allocP.usedSlots() == 0, "reuse: all slots freed after remove");
   for (int i = 0; i < Assignments.LIMIT; i++) {
    Object conn = new Object();
    WirelessProtocol.Hello h = new WirelessProtocol.Hello();
    h.token = partyP;
    WirelessSessionManager.HelloResult w = mp.onHello(conn, h);
    WirelessSessionManager.ApproveResult a = mp.approve(w.sessionId);
    check(a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED,
     "reuse: refill approve " + i + " welcomes");
   }
   mp.endParty();
   check(allocP.usedSlots() == 0, "reuse: endParty frees the refilled slots");
  }
  // Concurrent smoke: 4 threads, mixed ops, one shared manager.
  {
   WirelessSessionManager.AssignmentAllocator alloc2 =
    new WirelessSessionManager.AssignmentAllocator(new Assignments(), new JoinGate(), () -> false);
   WirelessSlotTable table2 = new WirelessSlotTable();
   WirelessSessionManager m2 = new WirelessSessionManager(alloc2, table2,
    System::currentTimeMillis, 100000.0, 100000.0);
   String party2 = m2.startParty();
   AtomicReference<Throwable> failure = new AtomicReference<>();
   CountDownLatch done = new CountDownLatch(4);
   for (int t = 0; t < 4; t++) {
    Thread th = new Thread(() -> {
     try {
      Random r = new Random(1000 + Thread.currentThread().getId());
      for (int i = 0; i < 40; i++) {
       Object conn = new Object();
       WirelessProtocol.Hello h = new WirelessProtocol.Hello();
       h.token = party2;
       WirelessSessionManager.HelloResult w = m2.onHello(conn, h);
       if (w.kind == WirelessSessionManager.HelloResult.Kind.WAITING) {
        WirelessSessionManager.ApproveResult a = m2.approve(w.sessionId);
        if (a.kind == WirelessSessionManager.ApproveResult.Kind.WELCOMED) {
         m2.onInput(conn, testInput(1), index);
         if (r.nextBoolean()) m2.onDisconnect(conn);
         else m2.remove(w.sessionId);
        }
       }
       if (r.nextInt(10) == 0) m2.sweep();
      }
     } catch (Throwable e) {
      failure.compareAndSet(null, e);
     } finally {
      done.countDown();
     }
    });
    th.setDaemon(true);
    th.start();
   }
   check(done.await(30, java.util.concurrent.TimeUnit.SECONDS),
    "manager-churn: concurrent threads finish");
   check(failure.get() == null, "manager-churn: concurrent smoke clean: " + failure.get());
   checkManagerInvariants(m2, alloc2, table2);
   m2.endParty();
  }
  System.out.println("LOAD-MEASURE manager_churn_ops=" + MANAGER_CHURN_OPS
   + " denied_full=" + deniedFull + " reclaims=" + reclaims);
 }

 /** Rebuild tracked states from a fresh snapshot after a sweep:
  * sessions absent from the snapshot ended; the rest report their
  * live state and slot. */
 private static void reconcile(WirelessSessionManager m, List<Tracked> tracked) {
  WirelessDiagnostics.Snapshot s = m.snapshot(WirelessDiagnostics.ServerState.RUNNING,
   null, "127.0.0.1", 0, 0);
  Map<Integer, WirelessDiagnostics.ConnectionView> byId = new HashMap<>();
  for (WirelessDiagnostics.ConnectionView v : s.connections) byId.put(v.sessionId, v);
  for (Tracked t : tracked) {
   WirelessDiagnostics.ConnectionView v = byId.get(t.sessionId);
   if (v == null) {
    t.state = "ENDED";
   } else {
    t.state = v.state;
    t.slot = v.slot;
   }
  }
 }

 /** Phase 7: the PRODUCTION global connection limiter on a second
  * server (30/min sustained, burst 30). 40 rapid direct connections:
  * the 30-burst stays open and the rest are rejected (the bound
  * admits refill tokens at the documented 30/min rate, so a slow
  * machine cannot flake the test), and the rejected counter matches
  * the observed rejections exactly. Direct backend connections
  * bypass the proxy cap so the limiter is what is measured. */
 static void phaseProductionLimiter() throws Exception {
  WirelessProtocol.LayoutIndex index = WirelessProtocol.LayoutIndex.of(layout);
  Map<String, byte[]> assets = new LinkedHashMap<>();
  assets.put(WirelessProxy.PATH_PAGE, "<html>load</html>".getBytes(StandardCharsets.UTF_8));
  Map<String, String> types = new LinkedHashMap<>();
  types.put(WirelessProxy.PATH_PAGE, "text/html; charset=utf-8");
  WirelessSessionManager prodManager = new WirelessSessionManager(
   new WirelessSessionManager.AssignmentAllocator(new Assignments(), new JoinGate(), () -> false),
   new WirelessSlotTable(), System::currentTimeMillis);
  RamenPartyServer prod = new RamenPartyServer(InetAddress.getByName("127.0.0.1"), 0,
   prodManager, index, assets, types);
  prod.start();
  try {
   int backend = prod.backendPort();
   check(backend > 0, "limiter: production server backend up");
   List<Raw> conns = new ArrayList<>();
   int handshakeFailed = 0;
   long connectStartMs = System.currentTimeMillis();
   try {
    for (int i = 0; i < 40; i++) {
     Raw c = new Raw("127.0.0.1", backend, 3000);
     try {
      c.handshake(null);
      conns.add(c);
     } catch (IOException e) {
      // The server closed before/during the handshake: a rejection.
      handshakeFailed++;
      c.close();
     }
    }
    long connectLoopMs = System.currentTimeMillis() - connectStartMs;
    Thread.sleep(500); // let onOpen/close decisions land
    int open = 0;
    int closed = 0;
    for (Raw c : conns) {
     int code = c.awaitClose(300);
     if (code == -1) open++;
     else {
      closed++;
      check(code == 1008 || code == -2,
       "limiter: rejected connection closes with POLICY_VALIDATION or RST, got " + code);
     }
    }
    int rejected = closed + handshakeFailed;
    // The limiter refills 1 token per 2000ms (30/min). The connect
    // loop is expected to take well under 2s on loopback, so exactly
    // 30 stay open; the bound below admits one refill token per full
    // 2s of loop time plus one of scheduling slack, so a slow machine
    // cannot flake the test while a broken limiter still fails it.
    int maxOpen = 30 + (int) (connectLoopMs / 2000) + 1;
    System.out.println("LOAD-MEASURE limiter_open=" + open + " limiter_rejected=" + rejected
     + " limiter_handshake_failed=" + handshakeFailed
     + " limiter_connect_loop_ms=" + connectLoopMs + " limiter_max_open=" + maxOpen);
    check(open >= 30, "limiter: at least the 30-burst stays open, got " + open);
    check(open <= maxOpen,
     "limiter: open connections " + open + " exceed burst+refill bound " + maxOpen);
    check(open + rejected == 40, "limiter: open + rejected account for all 40");
    WirelessDiagnostics.Snapshot s = prodManager.snapshot(
     WirelessDiagnostics.ServerState.RUNNING, null, "127.0.0.1", 0, 0);
    check(s.connectionsRejected == rejected,
     "limiter: rejected counter reads " + rejected + ", got " + s.connectionsRejected);
   } finally {
    for (Raw c : conns) c.close();
   }
  } finally {
   prod.stop();
  }
 }
}
