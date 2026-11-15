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
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.atomic.AtomicInteger;
import org.java_websocket.drafts.Draft;

/** 5-point proof against the SHIPPED configuration: the real
 * RamenPartyServer (proxy + BoundedDraft + 4 KB caps), driven by
 * raw-socket clients exactly as a hostile peer would. Exit 0 = all
 * criteria pass; anything else fails the milestone.
 *
 * <p>Boss acceptance criteria: (a) no unbounded memory growth from
 * fragmented messages; (b) limits enforced BEFORE excessive
 * allocation; (c) over-limit connections terminated; (d) malformed
 * frames cannot crash the server; (e) other controllers stay
 * responsive during malicious traffic. Plus the ruling's proxy proofs:
 * non-fin termination, handshake cap, masking enforcement, and the
 * HTTP demonstration (QR assets + authenticated session).
 *
 * <p>Two endpoints are exercised. The PROXY endpoint (public port) is
 * the shipped path: the proxy must terminate non-fin senders before
 * the library sees them. The DIRECT endpoint (loopback backend port)
 * bypasses the proxy and proves mitigation A independently: if
 * BoundedDraft.copyInstance() ever regressed to a plain Draft_6455,
 * the direct flood would grow without bound and fail (a)/(b). The
 * per-connection-copy property is therefore proven by behavior, not
 * by inspection, with a unit assertion on copyInstance() alongside.
 *
 * <p>Prior result for STOCK 1.6.0 (same harness shape, 2026-11-15):
 * 4/5 pass, (a)/(b) FAIL (3001 frames / 12.3 MB sent, heap +12.5 MB,
 * never terminated; scale flood held ~523 MB). Report #1508 confirmed.
 *
 * <p>Run via tools/wireless-frame-proof/run-proof.cmd on a PC (needs
 * the pinned jars + the android.util.Log stub first on the classpath).
 * The harness prefers the REAL bundled assets (walked up from the
 * working directory) and falls back to synthetic assets with a printed
 * note when they are not found. */
public final class WirelessFrameProof {
 static final int MAX_FRAME = 4096;
 static final int FLOOD_FRAMES = 3000;
 static final int FLOOD_PAYLOAD = 4096;
 static final long GROWTH_BOUND_BYTES = 2L * 1024 * 1024;
 static final List<String> failures = new ArrayList<>();

 static RamenPartyServer server;
 static WirelessSessionManager manager;
 static WirelessProxy proxy;
 static int proxyPort;
 static int backendPort;
 static Map<String, byte[]> assets;
 static LayoutFormat.Layout layout;

 // ---- raw RFC 6455 client ----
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

  /** Handshake. origin==null omits the Origin header (direct-backend
   * tests); the proxy tests pass the exact expected Origin. */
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
    // long shift: an int left operand masks the distance to 5 bits.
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

  int[] readFrameHeader() throws IOException {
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
   * -1 on timeout, -2 on EOF without a close frame. */
  int awaitClose(int timeoutMs) throws IOException {
   socket.setSoTimeout(timeoutMs);
   long deadline = System.currentTimeMillis() + timeoutMs;
   try {
    while (System.currentTimeMillis() < deadline) {
     int[] f;
     try {
      f = readFrameHeader();
     } catch (SocketTimeoutException e) {
      return -1;
     } catch (SocketException e) {
      return -2; // RST: terminated without a close frame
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
      f = readFrameHeader();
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

 static byte[] filled(int n, byte v) {
  byte[] b = new byte[n];
  Arrays.fill(b, v);
  return b;
 }

 static void fail(String criterion, String detail) {
  failures.add(criterion + ": " + detail);
  System.out.println("CRITERION " + criterion + ": FAIL — " + detail);
 }

 static void pass(String criterion, String detail) {
  System.out.println("CRITERION " + criterion + ": PASS — " + detail);
 }

 static String proxyOrigin() {
  return "http://127.0.0.1:" + proxyPort;
 }

 /** Approve the first pending session (simulating the host tap).
  * Returns the approve result, or null on timeout. */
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

 /** Liveness through the proxy: handshake + hello yields "waiting". */
 static boolean livenessViaProxy() {
  try {
   Raw c = new Raw("127.0.0.1", proxyPort, 2000);
   c.handshake(proxyOrigin());
   c.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
    + "\",\"name\":\"liveness\"}");
   String reply = c.readText(2000);
   c.close();
   if (reply == null) return false;
   Map<?, ?> msg = (Map<?, ?>) LayoutJson.parse(reply);
   return "waiting".equals(msg.get("type"));
  } catch (Exception e) {
   return false;
  }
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

 public static void main(String[] args) throws Exception {
  // ---- setup: real assets when available, synthetic fallback ----
  assets = new LinkedHashMap<>();
  String layoutText;
  File pageFile = findRepoFile("app/src/main/assets/controller/index.html");
  if (pageFile != null) {
   File base = pageFile.getParentFile();
   assets.put(WirelessProxy.PATH_PAGE,
    Files.readAllBytes(new File(base, "index.html").toPath()));
   assets.put(WirelessProxy.PATH_JS,
    Files.readAllBytes(new File(base, "controller.js").toPath()));
   assets.put(WirelessProxy.PATH_CSS,
    Files.readAllBytes(new File(base, "controller.css").toPath()));
   assets.put(WirelessProxy.PATH_LAYOUT,
    Files.readAllBytes(new File(base, "layout.json").toPath()));
   layoutText = new String(assets.get(WirelessProxy.PATH_LAYOUT), StandardCharsets.UTF_8);
   System.out.println("proof assets: REAL bundled files from " + base);
  } else {
   layoutText = "{\"format\":\"ramen-layout\",\"version\":1,\"name\":\"proof\",\"controls\":["
    + "{\"id\":\"stick\",\"type\":\"stick\",\"role\":\"move\"},"
    + "{\"id\":\"btn\",\"type\":\"button\",\"action\":\"Confirm\"}]}";
   assets.put(WirelessProxy.PATH_PAGE, "<html>proof</html>".getBytes(StandardCharsets.UTF_8));
   assets.put(WirelessProxy.PATH_JS, "/* proof */".getBytes(StandardCharsets.UTF_8));
   assets.put(WirelessProxy.PATH_CSS, "/* proof */".getBytes(StandardCharsets.UTF_8));
   assets.put(WirelessProxy.PATH_LAYOUT, layoutText.getBytes(StandardCharsets.UTF_8));
   System.out.println("proof assets: SYNTHETIC fallback (repo assets not found above "
    + System.getProperty("user.dir") + ")");
  }
  layout = LayoutFormat.parse(layoutText);
  WirelessProtocol.LayoutIndex index = WirelessProtocol.LayoutIndex.of(layout);
  Map<String, String> types = new LinkedHashMap<>();
  types.put(WirelessProxy.PATH_PAGE, "text/html; charset=utf-8");
  types.put(WirelessProxy.PATH_JS, "text/javascript; charset=utf-8");
  types.put(WirelessProxy.PATH_CSS, "text/css; charset=utf-8");
  types.put(WirelessProxy.PATH_LAYOUT, "application/json; charset=utf-8");
  // The proof raises the global connection limit: its thousands of
  // attack/churn connections would otherwise exhaust the production
  // burst (30) and measure the limiter instead of the frame caps.
  // The production default stays pinned by WirelessSessionChecks;
  // raising the limit makes the responsiveness criterion stricter
  // (churn is uncapped).
  manager = new WirelessSessionManager(
   new WirelessSessionManager.AssignmentAllocator(new Assignments(), new JoinGate(), () -> false),
   new WirelessSlotTable(), System::currentTimeMillis, 100000.0, 100000.0);
  server = new RamenPartyServer(InetAddress.getByName("127.0.0.1"), 0, manager, index,
   assets, types);
  try {
   server.start();
  } catch (IOException e) {
   System.out.println("FATAL: server did not start: " + e);
   System.exit(2);
   return;
  }
  proxy = server.proxy();
  proxyPort = proxy.publicPort();
  backendPort = server.backendPort();
  System.out.println("shipped stack up: proxy 127.0.0.1:" + proxyPort
   + " backend 127.0.0.1:" + backendPort + " maxFrameSize=" + MAX_FRAME);
  if (backendPort <= 0) {
   System.out.println("FATAL: backend port unknown");
   System.exit(2);
   return;
  }

  try {
   testCopyInstance();
   testHttpDemo();
   testHandshakeCap();
   testSingleOverLimitDirect();
   testFragmentedOverLimitDirect();
   testFloodDirect();
   testFloodViaProxy();
   testMaskingViaProxy();
   testMalformed();
   testResponsiveness();
   testFullSession();
  } finally {
   server.stop();
  }

  System.out.println("proxy: upgrades=" + proxy.upgradesForwarded()
   + " assets=" + proxy.assetsServed()
   + " fragViolations=" + proxy.violationsFragmentation()
   + " maskViolations=" + proxy.violationsUnmasked()
   + " protoViolations=" + proxy.violationsProtocol());
  if (failures.isEmpty()) {
   System.out.println("VERDICT: ALL 5 CRITERIA PASS (+ proxy proofs + HTTP demo)");
   System.exit(0);
  } else {
   System.out.println("VERDICT: " + failures.size() + " FAILURE(S)");
   for (String f : failures) System.out.println("  FAILED: " + f);
   System.exit(1);
  }
 }

 /** T0: copyInstance() returns a BoundedDraft with the same caps. The
  * direct flood tests prove the per-connection behavior; this pins
  * the override itself. */
 static void testCopyInstance() {
  BoundedDraft d = new BoundedDraft(MAX_FRAME, MAX_FRAME);
  Draft copy = d.copyInstance();
  if (!(copy instanceof BoundedDraft)) {
   fail("copyInstance", "copyInstance() returned " + copy.getClass().getName()
    + ", not BoundedDraft: mitigation silently lost");
   return;
  }
  BoundedDraft b = (BoundedDraft) copy;
  if (b.maxMessageBytes() != MAX_FRAME || b.getMaxFrameSize() != MAX_FRAME) {
   fail("copyInstance", "copy caps differ: maxMessageBytes=" + b.maxMessageBytes()
    + " maxFrameSize=" + b.getMaxFrameSize());
   return;
  }
  pass("copyInstance", "copyInstance() returns BoundedDraft with 4KB caps intact");
 }

 /** T1: HTTP demonstration — the QR assets serve byte-identically. */
 static void testHttpDemo() {
  try {
   for (Map.Entry<String, byte[]> e : assets.entrySet()) {
    Socket s = new Socket();
    s.connect(new InetSocketAddress("127.0.0.1", proxyPort), 2000);
    s.setSoTimeout(3000);
    String req = "GET " + e.getKey() + " HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n";
    s.getOutputStream().write(req.getBytes(StandardCharsets.US_ASCII));
    s.getOutputStream().flush();
    ByteArrayOutputStream buf = new ByteArrayOutputStream();
    byte[] chunk = new byte[8192];
    int read;
    InputStream in = s.getInputStream();
    try {
     while ((read = in.read(chunk)) >= 0) buf.write(chunk, 0, read);
    } catch (SocketTimeoutException timeout) {
     // Connection: close should end the response; a timeout means the
     // proxy held the socket open, which is itself a failure.
     fail("http", "GET " + e.getKey() + ": response never ended (timeout)");
     s.close();
     return;
    }
    s.close();
    byte[] resp = buf.toByteArray();
    String head = new String(resp, StandardCharsets.ISO_8859_1);
    int split = head.indexOf("\r\n\r\n");
    if (split < 0 || !head.startsWith("HTTP/1.1 200")) {
     fail("http", "GET " + e.getKey() + ": not 200: " + head.split("\r\n")[0]);
     return;
    }
    byte[] body = Arrays.copyOfRange(resp, split + 4, resp.length);
    if (!Arrays.equals(body, e.getValue())) {
     fail("http", "GET " + e.getKey() + ": body differs from the bundled asset");
     return;
    }
    if (e.getKey().equals(WirelessProxy.PATH_PAGE)) {
     String lower = head.substring(0, split).toLowerCase();
     if (!lower.contains("cache-control: no-store")
      || !lower.contains("content-security-policy:")) {
      fail("http", "page response lacks no-store/CSP headers");
      return;
     }
    }
   }
   // The QR URL (with a token query) serves the page.
   Socket s = new Socket();
   s.connect(new InetSocketAddress("127.0.0.1", proxyPort), 2000);
   s.setSoTimeout(3000);
   s.getOutputStream().write(("GET /?token=" + manager.partyToken()
    + " HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n").getBytes(StandardCharsets.US_ASCII));
   s.getOutputStream().flush();
   ByteArrayOutputStream buf = new ByteArrayOutputStream();
   byte[] chunk = new byte[8192];
   int read;
   while ((read = s.getInputStream().read(chunk)) >= 0) buf.write(chunk, 0, read);
   s.close();
   String head = new String(buf.toByteArray(), StandardCharsets.ISO_8859_1);
   if (!head.startsWith("HTTP/1.1 200")) {
    fail("http", "QR URL did not serve the page: " + head.split("\r\n")[0]);
    return;
   }
   pass("http", "all 4 assets serve byte-identically; QR URL serves the page");
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("http", "exception: " + e);
  }
 }

 /** T2: handshake cap — an oversize head gets 431 and never reaches
  * the backend. */
 static void testHandshakeCap() {
  try {
   long upgradesBefore = proxy.upgradesForwarded();
   long handshakesBefore = manager.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "127.0.0.1", proxyPort, System.currentTimeMillis()).handshakesCompleted;
   StringBuilder huge = new StringBuilder("GET / HTTP/1.1\r\nHost: x\r\nX-Pad: ");
   for (int i = 0; i < 9000; i++) huge.append('a');
   huge.append("\r\n\r\n");
   Socket s = new Socket();
   s.connect(new InetSocketAddress("127.0.0.1", proxyPort), 2000);
   s.setSoTimeout(3000);
   s.getOutputStream().write(huge.toString().getBytes(StandardCharsets.US_ASCII));
   s.getOutputStream().flush();
   byte[] resp = new byte[64];
   int n = s.getInputStream().read(resp);
   s.close();
   String status = n > 0 ? new String(resp, 0, n, StandardCharsets.US_ASCII) : "";
   if (!status.startsWith("HTTP/1.1 431")) {
    fail("handshake-cap", "oversize head: expected 431, got: " + status.split("\r\n")[0]);
    return;
   }
   Thread.sleep(200);
   if (proxy.upgradesForwarded() != upgradesBefore) {
    fail("handshake-cap", "oversize head reached the backend (upgrades changed)");
    return;
   }
   long handshakesAfter = manager.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "127.0.0.1", proxyPort, System.currentTimeMillis()).handshakesCompleted;
   if (handshakesAfter != handshakesBefore) {
    fail("handshake-cap", "oversize head produced a manager handshake");
    return;
   }
   pass("handshake-cap", "9000-byte head gets 431; backend untouched");
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("handshake-cap", "exception: " + e);
  }
 }

 /** T3: single over-limit frame, direct to the backend. */
 static void testSingleOverLimitDirect() {
  try {
   Raw c = new Raw("127.0.0.1", backendPort, 5000);
   c.handshake(null);
   c.sendFrame(true, 1, filled(8192, (byte) 'A'), true);
   int code = c.awaitClose(5000);
   c.close();
   if (code == 1009) pass("c-direct", "single 8192-byte frame closed with 1009 (TOO_BIG)");
   else fail("c-direct", "single 8192-byte frame: close code=" + code + " (expected 1009)");
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("c-direct", "exception: " + e);
  }
 }

 /** T4: fragmented total 4097, direct to the backend. */
 static void testFragmentedOverLimitDirect() {
  try {
   Raw c = new Raw("127.0.0.1", backendPort, 5000);
   c.handshake(null);
   c.sendFrame(false, 1, filled(2048, (byte) 'B'), true);
   c.sendFrame(true, 0, filled(2049, (byte) 'B'), true);
   int code = c.awaitClose(5000);
   c.close();
   if (code == 1009) pass("c-frag-direct", "fragmented total 4097 closed with 1009");
   else fail("c-frag-direct", "fragmented total 4097: close code=" + code + " (expected 1009)");
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("c-frag-direct", "exception: " + e);
  }
 }

 /** T5: (a)/(b) direct flood — BoundedDraft alone must bound growth
  * and terminate. Two shapes: the 3000x4096 flood from the stock
  * proof, and a threshold probe (40x100 alive, 41x100 closed) that
  * pins the cap firing DURING accumulation. */
 static void testFloodDirect() {
  // Threshold probe, twice on separate connections: the second run
  // must behave identically, proving no accumulator leaks across
  // per-connection draft copies.
  for (int run = 0; run < 2; run++) {
   try {
    Raw c = new Raw("127.0.0.1", backendPort, 5000);
    c.handshake(null);
    c.sendFrame(false, 1, filled(100, (byte) 'T'), true);
    for (int i = 1; i < 40; i++) c.sendFrame(false, 0, filled(100, (byte) 'T'), true);
    int code = c.awaitClose(500);
    if (code != -1) {
     fail("a/b-threshold", "run " + run + ": 4000 bytes accumulated but connection closed: "
      + code + " (cap fired early)");
     c.close();
     return;
    }
    c.sendFrame(false, 0, filled(100, (byte) 'T'), true); // 4100 total
    code = c.awaitClose(3000);
    c.close();
    if (code != 1009) {
     fail("a/b-threshold", "run " + run + ": 4100 bytes accumulated, close code=" + code
      + " (expected 1009)");
     return;
    }
   } catch (Exception e) {
    fail("a/b-threshold", "run " + run + ": exception: " + e);
    return;
   }
  }
  pass("a/b-threshold", "4000 bytes survive, 4100 close with 1009, identically on 2 connections");
  // Full flood, as in the stock proof.
  try {
   Raw c = new Raw("127.0.0.1", backendPort, 5000);
   c.handshake(null);
   long used0 = usedHeap();
   c.sendFrame(false, 1, filled(FLOOD_PAYLOAD, (byte) 'C'), true);
   int sent = 1;
   boolean broken = false;
   for (int i = 0; i < FLOOD_FRAMES; i++) {
    try {
     c.sendFrame(false, 0, filled(FLOOD_PAYLOAD, (byte) 'C'), true);
     sent++;
    } catch (IOException e) {
     broken = true;
     break;
    }
   }
   Thread.sleep(500);
   long used1 = usedHeap();
   long growth = used1 - used0;
   int closeCode = -1;
   if (!broken) {
    try {
     closeCode = c.awaitClose(2000);
    } catch (Exception ignored) {
     closeCode = -3;
    }
   }
   long sentBytes = (long) sent * FLOOD_PAYLOAD;
   System.out.println("direct flood: sent " + sent + " frames (" + sentBytes + " bytes), heap "
    + used0 + " -> " + used1 + " (growth " + growth + "), close: "
    + (broken ? "broken-pipe" : ("code=" + closeCode)));
   c.close();
   Thread.sleep(300);
   boolean terminated = broken || closeCode == 1009 || closeCode == -2;
   if (growth < GROWTH_BOUND_BYTES && terminated) {
    pass("a/b-direct", "direct flood growth " + growth + " < bound " + GROWTH_BOUND_BYTES
     + ", connection terminated (" + (broken ? "broken-pipe" : ("code=" + closeCode)) + ")");
   } else {
    fail("a/b-direct", "direct flood growth " + growth + " (bound " + GROWTH_BOUND_BYTES
     + "), terminated=" + terminated + " closeCode=" + closeCode);
   }
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("a/b-direct", "exception: " + e);
  }
  System.gc();
 }

 /** T6: (a)/(b)/(c) via the proxy — non-fin senders die on the first
  * frame, the backend heap stays flat across 50 attack cycles, and no
  * session is ever created. */
 static void testFloodViaProxy() {
  try {
   long fragBefore = proxy.violationsFragmentation();
   long handshakesBefore = manager.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "127.0.0.1", proxyPort, System.currentTimeMillis()).handshakesCompleted;
   long used0 = usedHeap();
   int cycles = 50;
   int closed1009 = 0;
   int terminatedRst = 0;
   for (int i = 0; i < cycles; i++) {
    Raw c = new Raw("127.0.0.1", proxyPort, 3000);
    c.handshake(proxyOrigin());
    c.sendFrame(false, 1, filled(FLOOD_PAYLOAD, (byte) 'P'), true);
    int code = c.awaitClose(3000);
    if (code == 1009) closed1009++;
    else if (code == -2) terminatedRst++;
    c.close();
   }
   Thread.sleep(300);
   long used1 = usedHeap();
   long growth = used1 - used0;
   long fragAfter = proxy.violationsFragmentation();
   long handshakesAfter = manager.snapshot(WirelessDiagnostics.ServerState.RUNNING,
    null, "127.0.0.1", proxyPort, System.currentTimeMillis()).handshakesCompleted;
   System.out.println("proxy flood: " + cycles + " cycles, closed-1009=" + closed1009
    + ", terminated-RST=" + terminatedRst
    + ", heap growth " + growth + ", frag violations +" + (fragAfter - fragBefore));
   // Termination is the criterion: a clean 1009 close or an RST both
   // end the connection. The violation counter proves the proxy made
   // the decision deliberately in every cycle; the 1009/RST split is
   // diagnostic (the proxy drains before closing so 1009 is the
   // expected common case; Windows loopback may still RST).
   if (closed1009 + terminatedRst != cycles) {
    fail("a/b/c-proxy", "only " + (closed1009 + terminatedRst) + "/" + cycles
     + " non-fin cycles terminated (1009=" + closed1009 + ", RST=" + terminatedRst + ")");
    return;
   }
   if (fragAfter - fragBefore != cycles) {
    fail("a/b/c-proxy", "frag violation counter +" + (fragAfter - fragBefore)
     + ", expected +" + cycles);
    return;
   }
   if (handshakesAfter != handshakesBefore) {
    fail("a/b/c-proxy", "attack cycles created manager handshakes");
    return;
   }
   if (growth >= GROWTH_BOUND_BYTES) {
    fail("a/b/c-proxy", "heap growth " + growth + " >= bound " + GROWTH_BOUND_BYTES);
    return;
   }
   pass("a/b/c-proxy", "50 non-fin cycles all terminated (1009=" + closed1009
    + ", RST=" + terminatedRst + "), heap +" + growth + ", backend untouched");
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("a/b/c-proxy", "exception: " + e);
  }
  System.gc();
 }

 /** T7: masking enforcement at the proxy scan point. */
 static void testMaskingViaProxy() {
  try {
   long maskBefore = proxy.violationsUnmasked();
   Raw c = new Raw("127.0.0.1", proxyPort, 3000);
   c.handshake(proxyOrigin());
   c.sendFrame(true, 1, "hi".getBytes(StandardCharsets.UTF_8), false);
   int code = c.awaitClose(3000);
   c.close();
   if (code != 1002) {
    fail("masking", "unmasked frame via proxy: close code=" + code + " (expected 1002)");
    return;
   }
   if (proxy.violationsUnmasked() != maskBefore + 1) {
    fail("masking", "unmasked violation counter did not increment");
    return;
   }
   if (!livenessViaProxy()) {
    fail("masking", "server not live after the unmasked-frame termination");
    return;
   }
   pass("masking", "unmasked frame terminated with 1002; server stays live");
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("masking", "exception: " + e);
  }
 }

 /** T8: (d) malformed frames cannot crash the server, via both paths. */
 static void testMalformed() {
  StringBuilder notes = new StringBuilder();
  boolean alive = true;
  // Via proxy: garbage bytes post-handshake.
  alive &= malformedCase("garbage-proxy", proxyPort, proxyOrigin(), (c) -> {
   c.out.write(new byte[]{0x00, 0x01, 0x02, (byte) 0xFF, (byte) 0xFE, 0x10, 0x20});
   c.out.flush();
  }, notes);
  // Via proxy: reserved opcode.
  alive &= malformedCase("opcodeB-proxy", proxyPort, proxyOrigin(), (c) -> {
   c.sendFrame(true, 0xB, new byte[0], true);
  }, notes);
  // Via proxy: invalid UTF-8 text (valid frame, forwarded, library rejects).
  alive &= malformedCase("badutf8-proxy", proxyPort, proxyOrigin(), (c) -> {
   c.sendFrame(true, 1, new byte[]{(byte) 0xFF, (byte) 0xFE, 0x41}, true);
  }, notes);
  // Direct: garbage bytes.
  alive &= malformedCase("garbage-direct", backendPort, null, (c) -> {
   c.out.write(new byte[]{0x00, 0x01, 0x02, (byte) 0xFF, (byte) 0xFE, 0x10, 0x20});
   c.out.flush();
  }, notes);
  // Direct: reserved opcode.
  alive &= malformedCase("opcodeB-direct", backendPort, null, (c) -> {
   c.sendFrame(true, 0xB, new byte[0], true);
  }, notes);
  // Direct: unmasked frame (the library tolerates it; the server must
  // still survive — masking enforcement is the proxy's job).
  alive &= malformedCase("unmasked-direct", backendPort, null, (c) -> {
   c.sendFrame(true, 1, "hi".getBytes(StandardCharsets.UTF_8), false);
  }, notes);
  if (alive) pass("d", "server alive after all malformed cases (" + notes + ")");
  else fail("d", "server NOT alive after malformed cases (" + notes + ")");
 }

 interface MalformedSender {
  void send(Raw c) throws IOException;
 }

 static boolean malformedCase(String name, int port, String origin, MalformedSender sender,
   StringBuilder notes) {
  try {
   Raw c = new Raw("127.0.0.1", port, 3000);
   c.handshake(origin);
   sender.send(c);
   int code = c.awaitClose(3000);
   notes.append(name).append("->close=").append(code).append("; ");
   c.close();
  } catch (Exception e) {
   notes.append(name).append("->ex=").append(e.getClass().getSimpleName()).append("; ");
  }
  boolean alive = livenessViaProxy();
  if (!alive) notes.append(name).append(" KILLED THE SERVER; ");
  return alive;
 }

 /** T9: (e) control connection responsive via the proxy during
  * malicious traffic: a reconnect-churn non-fin attacker plus an
  * approved connection ping-flooding as fast as it can. */
 static void testResponsiveness() {
  try {
   Raw control = new Raw("127.0.0.1", proxyPort, 5000);
   control.handshake(proxyOrigin());
   control.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
    + "\",\"name\":\"control\"}");
   String waiting = control.readText(2000);
   if (waiting == null || !waiting.contains("waiting")) {
    fail("e", "control hello did not yield waiting: " + waiting);
    control.close();
    return;
   }
   WirelessSessionManager.ApproveResult approved = approveNextPending(2000);
   if (approved == null
    || approved.kind != WirelessSessionManager.ApproveResult.Kind.WELCOMED) {
    fail("e", "control approval failed");
    control.close();
    return;
   }
   String welcome = control.readText(2000);
   if (welcome == null || !welcome.contains("welcome")) {
    fail("e", "control approval did not yield welcome: " + welcome);
    control.close();
    return;
   }
   // Ping-flood connection: approved, then ping/pong as fast as possible.
   Raw flooder = new Raw("127.0.0.1", proxyPort, 5000);
   flooder.handshake(proxyOrigin());
   flooder.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
    + "\",\"name\":\"flooder\"}");
   flooder.readText(2000);
   approveNextPending(2000);
   flooder.readText(2000);
   AtomicInteger pingFlood = new AtomicInteger();
   AtomicInteger churn = new AtomicInteger();
   java.util.concurrent.atomic.AtomicBoolean stop = new java.util.concurrent.atomic.AtomicBoolean(false);
   Thread pingThread = new Thread(() -> {
    try {
     while (!stop.get()) {
      flooder.sendText("{\"v\":1,\"type\":\"ping\"}");
      String pong = flooder.readText(2000);
      if (pong == null) break;
      pingFlood.incrementAndGet();
     }
    } catch (IOException ignored) {
    }
   });
   pingThread.setDaemon(true);
   Thread churnThread = new Thread(() -> {
    while (!stop.get()) {
     try {
      Raw a = new Raw("127.0.0.1", proxyPort, 2000);
      a.handshake(proxyOrigin());
      a.sendFrame(false, 1, filled(1024, (byte) 'X'), true);
      a.awaitClose(2000);
      a.close();
      churn.incrementAndGet();
     } catch (IOException ignored) {
     }
    }
   });
   churnThread.setDaemon(true);
   pingThread.start();
   churnThread.start();
   List<Long> rtts = new ArrayList<>();
   int timeouts = 0;
   for (int i = 0; i < 40; i++) {
    long t0 = System.nanoTime();
    control.sendText("{\"v\":1,\"type\":\"ping\"}");
    String pong = control.readText(2000);
    long rttMs = (System.nanoTime() - t0) / 1000000;
    if (pong != null && pong.contains("pong")) rtts.add(rttMs);
    else timeouts++;
    Thread.sleep(100);
   }
   stop.set(true);
   pingThread.join(5000);
   churnThread.join(5000);
   flooder.close();
   control.close();
   Collections.sort(rtts);
   long p50 = rtts.isEmpty() ? -1 : rtts.get(rtts.size() / 2);
   long p95 = rtts.isEmpty() ? -1 : rtts.get(rtts.size() - 1);
   if (!rtts.isEmpty()) p95 = rtts.get(Math.max(0, (int) Math.ceil(rtts.size() * 0.95) - 1));
   long max = rtts.isEmpty() ? -1 : rtts.get(rtts.size() - 1);
   System.out.println("responsiveness: ping-flood=" + pingFlood.get() + " pongs, churn="
    + churn.get() + " attack cycles, control pongs " + rtts.size() + "/40, timeouts="
    + timeouts + ", p50=" + p50 + "ms p95=" + p95 + "ms max=" + max + "ms");
   if (timeouts == 0 && p95 >= 0 && p95 < 1000) {
    pass("e", "control responsive during attack: p95=" + p95 + "ms, 0 timeouts");
   } else {
    fail("e", "control degraded during attack: p95=" + p95 + "ms, timeouts=" + timeouts);
   }
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("e", "exception: " + e);
  }
 }

 /** T10: full authenticated session via the proxy — hello, approval,
  * welcome, input reaching the slot table, disconnect, reclaim. */
 static void testFullSession() {
  try {
   // Pick the first move stick + first button from the live layout.
   String stickId = null, buttonId = null;
   for (LayoutFormat.Control c : layout.controls) {
    if (stickId == null && "stick".equals(c.type) && "move".equals(c.role)) stickId = c.id;
    if (buttonId == null && "button".equals(c.type)) buttonId = c.id;
   }
   if (stickId == null || buttonId == null) {
    fail("session", "layout has no move stick or no button");
    return;
   }
   Raw c = new Raw("127.0.0.1", proxyPort, 5000);
   c.handshake(proxyOrigin());
   c.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
    + "\",\"name\":\"session-test\"}");
   String waiting = c.readText(2000);
   if (waiting == null || !waiting.contains("waiting")) {
    fail("session", "hello did not yield waiting: " + waiting);
    c.close();
    return;
   }
   WirelessSessionManager.ApproveResult approved = approveNextPending(2000);
   if (approved == null
    || approved.kind != WirelessSessionManager.ApproveResult.Kind.WELCOMED) {
    fail("session", "approval failed");
    c.close();
    return;
   }
   String welcome = c.readText(2000);
   if (welcome == null || !welcome.contains("welcome")) {
    fail("session", "approval did not yield welcome: " + welcome);
    c.close();
    return;
   }
   Map<?, ?> welcomeMsg = (Map<?, ?>) LayoutJson.parse(welcome);
   String sessionToken = (String) welcomeMsg.get("session");
   int slot = ((Double) welcomeMsg.get("slot")).intValue();
   if (sessionToken == null || sessionToken.length() != 32 || slot != approved.slot) {
    fail("session", "welcome carries a bad session token or slot: " + welcome);
    c.close();
    return;
   }
   c.sendText("{\"v\":1,\"type\":\"input\",\"seq\":1,\"controls\":[{\"id\":\"" + stickId
    + "\",\"x\":0.6,\"y\":-0.8},{\"id\":\"" + buttonId + "\",\"pressed\":true}]}");
   boolean landed = false;
   long deadline = System.currentTimeMillis() + 2000;
   while (System.currentTimeMillis() < deadline) {
    WirelessSlotTable.Slot view = manager.slotTable().snapshot(slot);
    if (view.connected && view.pad.stickX == 0.6f && view.pad.stickY == -0.8f) {
     landed = true;
     break;
    }
    Thread.sleep(20);
   }
   if (!landed) {
    fail("session", "input did not reach the slot table");
    c.close();
    return;
   }
   c.close();
   // The disconnect must reserve the slot; reclaim restores it.
   boolean disconnected = false;
   deadline = System.currentTimeMillis() + 2000;
   while (System.currentTimeMillis() < deadline) {
    WirelessDiagnostics.Snapshot snap = manager.snapshot(
     WirelessDiagnostics.ServerState.RUNNING, null, "127.0.0.1", proxyPort,
     System.currentTimeMillis());
    for (WirelessDiagnostics.ConnectionView v : snap.connections) {
     if (v.slot == slot && "DISCONNECTED".equals(v.state)) disconnected = true;
    }
    if (disconnected) break;
    Thread.sleep(20);
   }
   if (!disconnected) {
    fail("session", "slot was not marked disconnected after the socket closed");
    return;
   }
   Raw c2 = new Raw("127.0.0.1", proxyPort, 5000);
   c2.handshake(proxyOrigin());
   c2.sendText("{\"v\":1,\"type\":\"hello\",\"token\":\"" + manager.partyToken()
    + "\",\"reclaim\":\"" + sessionToken + "\"}");
   String welcome2 = c2.readText(2000);
   c2.close();
   if (welcome2 == null || !welcome2.contains("welcome")) {
    fail("session", "reclaim did not yield welcome: " + welcome2);
    return;
   }
   Map<?, ?> welcome2Msg = (Map<?, ?>) LayoutJson.parse(welcome2);
   int slot2 = ((Double) welcome2Msg.get("slot")).intValue();
   if (slot2 != slot || !sessionToken.equals(welcome2Msg.get("session"))) {
    fail("session", "reclaim restored a different slot or token: " + welcome2);
    return;
   }
   pass("session", "hello/approve/welcome/input/disconnect/reclaim all work via the proxy");
  } catch (Exception e) {
   e.printStackTrace(System.out);
   fail("session", "exception: " + e);
  }
 }
}
