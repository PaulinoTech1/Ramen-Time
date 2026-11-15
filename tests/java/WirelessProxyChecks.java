package com.ramentime.game.controllers.wireless;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** JVM checks for the front proxy (ruling mitigation C): fixed asset
 * serving with strict limits, WebSocket upgrade routing with the
 * Origin check, and the frame scanner that terminates non-fin
 * senders, unmasked frames, and protocol violations. The backend is a
 * stub socket that records exactly what the proxy forwards, so every
 * assertion is byte-exact. No Java-WebSocket classes are involved. */
public final class WirelessProxyChecks {
 private static int checks;

 private static void check(boolean ok, String why) {
  ++checks;
  if (!ok) throw new AssertionError(why);
 }

 private static final byte[] PAGE = "<html>page</html>".getBytes(StandardCharsets.UTF_8);
 private static final byte[] JS = "console.log(1);".getBytes(StandardCharsets.UTF_8);
 private static final byte[] CSS = "body{}".getBytes(StandardCharsets.UTF_8);
 private static final byte[] LAYOUT = "{\"format\":\"ramen-layout\"}".getBytes(StandardCharsets.UTF_8);

 /** Stub backend: accepts connections, records every byte per
  * connection, and can send canned bytes back. */
 private static final class StubBackend {
  final ServerSocket ss;
  final List<Record> records = new ArrayList<>();
  final List<Socket> sockets = new ArrayList<>();
  volatile boolean running = true;
  byte[] cannedReply;

  static final class Record {
   final ByteArrayOutputStream bytes = new ByteArrayOutputStream();
   Socket socket;
  }

  StubBackend() throws IOException {
   ss = new ServerSocket(0, 50, InetAddress.getByName("127.0.0.1"));
  }

  int port() {
   return ss.getLocalPort();
  }

  void start() {
   Thread t = new Thread(() -> {
    while (running) {
     try {
      Socket s = ss.accept();
      s.setSoTimeout(10000);
      Record r = new Record();
      r.socket = s;
      synchronized (records) {
       records.add(r);
      }
      synchronized (sockets) {
       sockets.add(s);
      }
      Thread reader = new Thread(() -> drain(s, r));
      reader.setDaemon(true);
      reader.start();
     } catch (IOException e) {
      if (running) throw new RuntimeException(e);
      return;
     }
    }
   });
   t.setDaemon(true);
   t.start();
  }

  private void drain(Socket s, Record r) {
   try {
    InputStream in = s.getInputStream();
    if (cannedReply != null) {
     // Wait briefly for the head, then reply (upgrade handshake echo).
     Thread.sleep(50);
     s.getOutputStream().write(cannedReply);
     s.getOutputStream().flush();
    }
    byte[] buf = new byte[8192];
    int read;
    while ((read = in.read(buf)) >= 0) {
     synchronized (r.bytes) {
      r.bytes.write(buf, 0, read);
     }
    }
   } catch (IOException | InterruptedException e) {
    // Socket closed or timed out: the record keeps what arrived.
   }
  }

  void stop() throws IOException {
   running = false;
   ss.close();
   synchronized (sockets) {
    for (Socket s : sockets) try {
     s.close();
    } catch (IOException ignored) {
    }
   }
  }

  int recordCount() {
   synchronized (records) {
    return records.size();
   }
  }

  Record record(int i) {
   synchronized (records) {
    return records.get(i);
   }
  }

  int recordSize(int i) {
   Record r = record(i);
   synchronized (r.bytes) {
    return r.bytes.size();
   }
  }

  byte[] recordBytes(int i) {
   Record r = record(i);
   synchronized (r.bytes) {
    return r.bytes.toByteArray();
   }
  }

  /** Wait until record i holds at least n bytes (or the timeout). */
  boolean awaitBytes(int i, int n, long timeoutMs) throws InterruptedException {
   long deadline = System.currentTimeMillis() + timeoutMs;
   while (System.currentTimeMillis() < deadline) {
    if (recordCount() > i && recordSize(i) >= n) return true;
    Thread.sleep(10);
   }
   return recordCount() > i && recordSize(i) >= n;
  }

  boolean awaitRecords(int n, long timeoutMs) throws InterruptedException {
   long deadline = System.currentTimeMillis() + timeoutMs;
   while (System.currentTimeMillis() < deadline) {
    if (recordCount() >= n) return true;
    Thread.sleep(10);
   }
   return recordCount() >= n;
  }
 }

 private static WirelessProxy proxy(StubBackend backend) throws IOException {
  Map<String, byte[]> assets = new HashMap<>();
  assets.put(WirelessProxy.PATH_PAGE, PAGE);
  assets.put(WirelessProxy.PATH_JS, JS);
  assets.put(WirelessProxy.PATH_CSS, CSS);
  assets.put(WirelessProxy.PATH_LAYOUT, LAYOUT);
  Map<String, String> types = new HashMap<>();
  types.put(WirelessProxy.PATH_PAGE, "text/html; charset=utf-8");
  types.put(WirelessProxy.PATH_JS, "text/javascript; charset=utf-8");
  types.put(WirelessProxy.PATH_CSS, "text/css; charset=utf-8");
  types.put(WirelessProxy.PATH_LAYOUT, "application/json; charset=utf-8");
  WirelessProxy p = new WirelessProxy(InetAddress.getByName("127.0.0.1"), 0,
   backend.port(), assets, types);
  p.start();
  return p;
 }

 private static String upgradeHead(int port, String origin, boolean withKey,
   String connectionValue) {
  StringBuilder h = new StringBuilder();
  h.append("GET / HTTP/1.1\r\n");
  h.append("Host: 127.0.0.1:").append(port).append("\r\n");
  h.append("Upgrade: websocket\r\n");
  h.append("Connection: ").append(connectionValue).append("\r\n");
  if (withKey) h.append("Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n");
  h.append("Sec-WebSocket-Version: 13\r\n");
  if (origin != null) h.append("Origin: ").append(origin).append("\r\n");
  h.append("\r\n");
  return h.toString();
 }

 private static String originFor(int port) {
  return "http://127.0.0.1:" + port;
 }

 /** Read a full HTTP response (Connection: close) from a socket. */
 private static byte[] readAll(Socket s, int timeoutMs) throws IOException {
  s.setSoTimeout(timeoutMs);
  InputStream in = s.getInputStream();
  ByteArrayOutputStream out = new ByteArrayOutputStream();
  byte[] buf = new byte[8192];
  int read;
  try {
   while ((read = in.read(buf)) >= 0) out.write(buf, 0, read);
  } catch (java.net.SocketTimeoutException e) {
   // Treat a timeout as end-of-response for these checks.
  }
  return out.toByteArray();
 }

 private static int statusOf(byte[] response) {
  String text = new String(response, StandardCharsets.ISO_8859_1);
  int lineEnd = text.indexOf("\r\n");
  check(lineEnd > 0, "response has a status line");
  String[] parts = text.substring(0, lineEnd).split(" ");
  check(parts.length >= 2, "status line has a code");
  return Integer.parseInt(parts[1]);
 }

 private static byte[] bodyOf(byte[] response) {
  String text = new String(response, StandardCharsets.ISO_8859_1);
  int split = text.indexOf("\r\n\r\n");
  check(split >= 0, "response has a head/body split");
  byte[] body = new byte[response.length - (split + 4)];
  System.arraycopy(response, split + 4, body, 0, body.length);
  return body;
 }

 private static boolean headerHas(byte[] response, String header) {
  String text = new String(response, StandardCharsets.ISO_8859_1);
  int split = text.indexOf("\r\n\r\n");
  String head = text.substring(0, split).toLowerCase(java.util.Locale.ROOT);
  return head.contains(header.toLowerCase(java.util.Locale.ROOT));
 }

 private static byte[] httpGet(WirelessProxy p, String request) throws IOException {
  Socket s = new Socket("127.0.0.1", p.publicPort());
  try {
   s.getOutputStream().write(request.getBytes(StandardCharsets.ISO_8859_1));
   s.getOutputStream().flush();
   return readAll(s, 3000);
  } finally {
   s.close();
  }
 }

 /** Build one client frame. Masking uses the fixed key {1,2,3,4}. */
 private static byte[] frame(boolean fin, int opcode, boolean masked, byte[] payload) {
  ByteArrayOutputStream out = new ByteArrayOutputStream();
  out.write((fin ? 0x80 : 0x00) | opcode);
  int len = payload.length;
  int b1 = masked ? 0x80 : 0x00;
  if (len < 126) {
   out.write(b1 | len);
  } else if (len <= 0xFFFF) {
   out.write(b1 | 126);
   out.write((len >> 8) & 0xFF);
   out.write(len & 0xFF);
  } else {
   out.write(b1 | 127);
   // long shift: an int left operand masks the distance to 5 bits
   // (56 becomes 24), which silently corrupts the length.
   long llen = len;
   for (int i = 7; i >= 0; i--) out.write((int) ((llen >> (8L * i)) & 0xFF));
  }
  byte[] mask = {1, 2, 3, 4};
  if (masked) {
   out.write(mask, 0, 4);
   for (int i = 0; i < len; i++) out.write(payload[i] ^ mask[i % 4]);
  } else {
   out.write(payload, 0, len);
  }
  return out.toByteArray();
 }

 /** Read one server close frame; returns the status code, or -1. */
 private static int readCloseCode(Socket s, int timeoutMs) throws IOException {
  s.setSoTimeout(timeoutMs);
  InputStream in = s.getInputStream();
  int b0 = in.read();
  if (b0 < 0) return -1;
  int b1 = in.read();
  if (b1 < 0) return -1;
  check((b0 & 0x0F) == 0x8, "violation reply is a close frame, got opcode " + (b0 & 0x0F));
  check((b1 & 0x80) == 0, "server close frame is unmasked");
  int len = b1 & 0x7F;
  check(len >= 2, "close frame carries a status code");
  byte[] payload = new byte[len];
  int got = 0;
  while (got < len) {
   int r = in.read(payload, got, len - got);
   if (r < 0) break;
   got += r;
  }
  return ((payload[0] & 0xFF) << 8) | (payload[1] & 0xFF);
 }

 public static void main(String[] args) throws Exception {
  // ---- diagnostics strings are pinned exactly (Boss-specified) ----
  check(WirelessDiagnostics.PERMISSION_REQUIRED.equals("Local network permission required"),
   "permission string is exact");
  check(WirelessDiagnostics.BIND_FAILED.equals("Controller server failed to start"),
   "bind-failure string is exact");
  check(WirelessDiagnostics.CLIENT_ISOLATION.equals("Devices may be isolated by Wi-Fi configuration"),
   "isolation string is exact");
  check(WirelessDiagnostics.NO_NETWORK.equals("Connect to Wi-Fi"), "no-network string is exact");
  check(WirelessDiagnostics.PAIRING_DENIED.equals("Controller pairing denied"),
   "pairing-denied string is exact");
  check(WirelessDiagnostics.TIMEOUT.equals("Network connectivity problem, after permission is verified"),
   "timeout string is exact");

  // ---- HTTP asset serving ----
  {
   StubBackend backend = new StubBackend();
   backend.start();
   WirelessProxy p = proxy(backend);
   try {
    byte[] r = httpGet(p, "GET / HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 200, "GET / is 200");
    check(java.util.Arrays.equals(bodyOf(r), PAGE), "GET / serves the page bytes");
    check(headerHas(r, "content-type: text/html"), "page has an HTML content type");
    check(headerHas(r, "cache-control: no-store"), "page is no-store");
    check(headerHas(r, "x-content-type-options: nosniff"), "page has nosniff");
    check(headerHas(r, "content-security-policy:"), "page has a CSP");
    r = httpGet(p, "GET /?token=0123456789abcdef0123456789abcdef HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 200, "GET /?token=... is 200 (query stripped)");
    check(java.util.Arrays.equals(bodyOf(r), PAGE), "QR URL serves the page bytes");
    r = httpGet(p, "GET /controller.js HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 200 && java.util.Arrays.equals(bodyOf(r), JS), "GET /controller.js serves JS");
    check(headerHas(r, "content-type: text/javascript"), "JS has a JS content type");
    r = httpGet(p, "GET /controller.css HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 200 && java.util.Arrays.equals(bodyOf(r), CSS), "GET /controller.css serves CSS");
    r = httpGet(p, "GET /layout.json HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 200 && java.util.Arrays.equals(bodyOf(r), LAYOUT), "GET /layout.json serves the layout");
    r = httpGet(p, "GET /nope HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 404, "unknown path is 404");
    r = httpGet(p, "GET /../secret HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 400, "dot-dot path is 400");
    r = httpGet(p, "GET /%2e%2e/secret HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 400, "percent-encoded path is 400");
    r = httpGet(p, "GET /foo\\bar HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 400, "backslash path is 400");
    r = httpGet(p, "POST / HTTP/1.1\r\nHost: x\r\nContent-Length: 0\r\n\r\n");
    check(statusOf(r) == 405, "POST is 405");
    r = httpGet(p, "DELETE / HTTP/1.1\r\nHost: x\r\n\r\n");
    check(statusOf(r) == 405, "DELETE is 405");
    r = httpGet(p, "GET / HTTP/1.1\r\nHost: x\r\nContent-Length: 5\r\n\r\nhello");
    check(statusOf(r) == 400, "GET with a body is 400");
    r = httpGet(p, "GET / HTTP/1.1\r\nHost: x\r\nTransfer-Encoding: chunked\r\n\r\n");
    check(statusOf(r) == 400, "chunked request is 400");
    r = httpGet(p, "GARBAGE\r\n\r\n");
    check(statusOf(r) == 400, "malformed request line is 400");
    check(backend.recordCount() == 0, "no HTTP request reaches the backend");
    check(p.assetsServed() == 5, "assetsServed counts the 5 successful serves, got " + p.assetsServed());
   } finally {
    p.stop();
    backend.stop();
   }
  }

  // ---- handshake cap ----
  {
   StubBackend backend = new StubBackend();
   backend.start();
   WirelessProxy p = proxy(backend);
   try {
    // 9000 bytes of header with no terminator: 431.
    StringBuilder huge = new StringBuilder("GET / HTTP/1.1\r\nHost: x\r\nX-Pad: ");
    for (int i = 0; i < 9000; i++) huge.append('a');
    huge.append("\r\n\r\n");
    byte[] r = httpGet(p, huge.toString());
    check(statusOf(r) == 431, "oversize head is 431");
    // A head just under the cap with a terminator is accepted.
    StringBuilder ok = new StringBuilder("GET / HTTP/1.1\r\nHost: x\r\nX-Pad: ");
    for (int i = 0; i < 7000; i++) ok.append('b');
    ok.append("\r\n\r\n");
    r = httpGet(p, ok.toString());
    check(statusOf(r) == 200, "head under the cap is accepted");
    check(backend.recordCount() == 0, "capped head never reaches the backend");
   } finally {
    p.stop();
    backend.stop();
   }
  }

  // ---- upgrade routing + Origin ----
  {
   StubBackend backend = new StubBackend();
   backend.start();
   WirelessProxy p = proxy(backend);
   try {
    // Valid upgrade: head forwarded verbatim.
    String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
    Socket s = new Socket("127.0.0.1", p.publicPort());
    s.getOutputStream().write(head.getBytes(StandardCharsets.ISO_8859_1));
    s.getOutputStream().flush();
    check(backend.awaitRecords(1, 3000), "backend sees the upgrade connection");
    check(backend.awaitBytes(0, head.length(), 3000), "backend receives the head");
    check(java.util.Arrays.equals(backend.recordBytes(0),
     head.getBytes(StandardCharsets.ISO_8859_1)), "head forwarded verbatim");
    check(p.upgradesForwarded() == 1, "upgradesForwarded counts 1");
    s.close();
    // Wrong origin: 403, backend sees nothing new.
    byte[] r = httpGet(p, upgradeHead(p.publicPort(), "http://evil.example:9999", true, "Upgrade"));
    check(statusOf(r) == 403, "wrong Origin is 403");
    // Missing origin: 403.
    r = httpGet(p, upgradeHead(p.publicPort(), null, true, "Upgrade"));
    check(statusOf(r) == 403, "missing Origin is 403");
    // Missing key: not an upgrade; falls through to HTTP.
    r = httpGet(p, upgradeHead(p.publicPort(), originFor(p.publicPort()), false, "Upgrade"));
    check(statusOf(r) == 200, "upgrade without a key falls through to the page");
    // Connection token list: "keep-alive, Upgrade" still upgrades.
    String head2 = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "keep-alive, Upgrade");
    Socket s2 = new Socket("127.0.0.1", p.publicPort());
    s2.getOutputStream().write(head2.getBytes(StandardCharsets.ISO_8859_1));
    s2.getOutputStream().flush();
    check(backend.awaitRecords(2, 3000), "Connection token list upgrades");
    s2.close();
    check(p.upgradesForwarded() == 2, "upgradesForwarded counts 2");
   } finally {
    p.stop();
    backend.stop();
   }
  }

  // ---- frame scanner: valid frames pass verbatim ----
  {
   StubBackend backend = new StubBackend();
   backend.start();
   WirelessProxy p = proxy(backend);
   try {
    String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
    Socket s = new Socket("127.0.0.1", p.publicPort());
    s.setSoTimeout(3000);
    OutputStream out = s.getOutputStream();
    out.write(head.getBytes(StandardCharsets.ISO_8859_1));
    out.flush();
    check(backend.awaitRecords(1, 3000), "scanner test: backend connected");
    byte[] text = frame(true, 0x1, true, "hello".getBytes(StandardCharsets.UTF_8));
    byte[] binary = frame(true, 0x2, true, new byte[]{1, 2, 3, 4, 5});
    byte[] ping = frame(true, 0x9, true, "p".getBytes(StandardCharsets.UTF_8));
    byte[] pong = frame(true, 0xA, true, new byte[0]);
    out.write(text);
    out.write(binary);
    out.write(ping);
    out.write(pong);
    out.flush();
    int expect = head.length() + text.length + binary.length + ping.length + pong.length;
    check(backend.awaitBytes(0, expect, 3000), "valid frames reach the backend");
    byte[] got = backend.recordBytes(0);
    check(got.length == expect, "backend got exactly the head + 4 frames");
    // Byte-compare the frame region.
    byte[] frames = new byte[expect - head.length()];
    System.arraycopy(got, head.length(), frames, 0, frames.length);
    ByteArrayOutputStream want = new ByteArrayOutputStream();
    want.write(text);
    want.write(binary);
    want.write(ping);
    want.write(pong);
    check(java.util.Arrays.equals(frames, want.toByteArray()), "frames forwarded byte-verbatim");
    // Extended lengths: 200 bytes (126) and 70000 bytes (127).
    byte[] big200 = new byte[200];
    for (int i = 0; i < 200; i++) big200[i] = (byte) i;
    byte[] f200 = frame(true, 0x2, true, big200);
    byte[] big70k = new byte[70000];
    for (int i = 0; i < 70000; i++) big70k[i] = (byte) (i * 7);
    byte[] f70k = frame(true, 0x2, true, big70k);
    out.write(f200);
    out.write(f70k);
    out.flush();
    int expect2 = expect + f200.length + f70k.length;
    check(backend.awaitBytes(0, expect2, 5000), "extended-length frames reach the backend (got "
     + backend.recordSize(0) + "/" + expect2 + ", frag=" + p.violationsFragmentation()
     + " unmasked=" + p.violationsUnmasked() + " proto=" + p.violationsProtocol() + ")");
    check(backend.recordSize(0) == expect2, "extended-length frames forwarded whole");
    check(p.violationsFragmentation() == 0 && p.violationsUnmasked() == 0
     && p.violationsProtocol() == 0, "no violations for valid traffic");
    s.close();
   } finally {
    p.stop();
    backend.stop();
   }
  }

  // ---- frame scanner: violations terminate ----
  {
   // Each case runs against a fresh proxy+backend so counters are exact.
   Object[][] cases = {
    // name, frame bytes, expected close code, counter
    {"non-fin text", frame(false, 0x1, true, "frag".getBytes(StandardCharsets.UTF_8)), 1009, "frag"},
    {"continuation", frame(true, 0x0, true, "cont".getBytes(StandardCharsets.UTF_8)), 1009, "frag"},
    {"non-fin binary", frame(false, 0x2, true, new byte[]{1}), 1009, "frag"},
    {"unmasked text", frame(true, 0x1, false, "hi".getBytes(StandardCharsets.UTF_8)), 1002, "mask"},
    {"unmasked ping", frame(true, 0x9, false, new byte[0]), 1002, "mask"},
    {"reserved opcode 3", frame(true, 0x3, true, new byte[0]), 1002, "proto"},
    {"reserved opcode 11", frame(true, 0xB, true, new byte[0]), 1002, "proto"},
    {"fragmented ping", frame(false, 0x9, true, new byte[0]), 1002, "proto"},
   };
   for (Object[] c : cases) {
    String name = (String) c[0];
    byte[] bad = (byte[]) c[1];
    int wantCode = (Integer) c[2];
    String counter = (String) c[3];
    StubBackend backend = new StubBackend();
    backend.start();
    WirelessProxy p = proxy(backend);
    try {
     String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
     Socket s = new Socket("127.0.0.1", p.publicPort());
     OutputStream out = s.getOutputStream();
     out.write(head.getBytes(StandardCharsets.ISO_8859_1));
     out.flush();
     check(backend.awaitRecords(1, 3000), name + ": backend connected");
     check(backend.awaitBytes(0, head.length(), 3000), name + ": head forwarded");
     out.write(bad);
     out.flush();
     int code = readCloseCode(s, 3000);
     check(code == wantCode, name + ": close code " + wantCode + ", got " + code);
     // The connection is closed: EOF follows the close frame.
     s.setSoTimeout(2000);
     check(s.getInputStream().read() == -1, name + ": socket closed after the close frame");
     // The backend got the head and nothing more.
     Thread.sleep(200);
     check(backend.recordSize(0) == head.length(),
      name + ": backend received only the head, got " + backend.recordSize(0) + " bytes");
     if (counter.equals("frag")) check(p.violationsFragmentation() == 1, name + ": frag counter");
     else if (counter.equals("mask")) check(p.violationsUnmasked() == 1, name + ": mask counter");
     else check(p.violationsProtocol() == 1, name + ": protocol counter");
     s.close();
    } finally {
     p.stop();
     backend.stop();
    }
   }
   // RSV bit set.
   {
    StubBackend backend = new StubBackend();
    backend.start();
    WirelessProxy p = proxy(backend);
    try {
     String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
     Socket s = new Socket("127.0.0.1", p.publicPort());
     OutputStream out = s.getOutputStream();
     out.write(head.getBytes(StandardCharsets.ISO_8859_1));
     out.flush();
     check(backend.awaitRecords(1, 3000), "rsv: backend connected");
     byte[] rsv = frame(true, 0x1, true, "x".getBytes(StandardCharsets.UTF_8));
     rsv[0] |= 0x40; // RSV1
     out.write(rsv);
     out.flush();
     check(readCloseCode(s, 3000) == 1002, "rsv: close 1002");
     check(p.violationsProtocol() == 1, "rsv: protocol counter");
     s.close();
    } finally {
     p.stop();
     backend.stop();
    }
   }
   // Control frame with a 126-length header.
   {
    StubBackend backend = new StubBackend();
    backend.start();
    WirelessProxy p = proxy(backend);
    try {
     String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
     Socket s = new Socket("127.0.0.1", p.publicPort());
     OutputStream out = s.getOutputStream();
     out.write(head.getBytes(StandardCharsets.ISO_8859_1));
     out.flush();
     check(backend.awaitRecords(1, 3000), "big-control: backend connected");
     ByteArrayOutputStream bad = new ByteArrayOutputStream();
     bad.write(0x89); // FIN + PING
     bad.write(0x80 | 126); // masked, extended length
     bad.write(0);
     bad.write(126); // 126 bytes: over the 125 control cap
     bad.write(new byte[]{1, 2, 3, 4});
     out.write(bad.toByteArray());
     out.flush();
     check(readCloseCode(s, 3000) == 1002, "big-control: close 1002");
     check(p.violationsProtocol() == 1, "big-control: protocol counter");
     s.close();
    } finally {
     p.stop();
     backend.stop();
    }
   }
   // Declared payload over the 1MB proxy cap: terminated without
   // reading the payload.
   {
    StubBackend backend = new StubBackend();
    backend.start();
    WirelessProxy p = proxy(backend);
    try {
     String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
     Socket s = new Socket("127.0.0.1", p.publicPort());
     OutputStream out = s.getOutputStream();
     out.write(head.getBytes(StandardCharsets.ISO_8859_1));
     out.flush();
     check(backend.awaitRecords(1, 3000), "huge-frame: backend connected");
     ByteArrayOutputStream bad = new ByteArrayOutputStream();
     bad.write(0x82); // FIN + BINARY
     bad.write(0x80 | 127); // masked, 64-bit length
     long huge = 2L << 20;
     for (int i = 7; i >= 0; i--) bad.write((int) ((huge >> (8L * i)) & 0xFF));
     bad.write(new byte[]{1, 2, 3, 4});
     out.write(bad.toByteArray());
     out.flush();
     check(readCloseCode(s, 3000) == 1009, "huge-frame: close 1009");
     Thread.sleep(200);
     check(backend.recordSize(0) == head.length(), "huge-frame: backend got only the head");
     s.close();
    } finally {
     p.stop();
     backend.stop();
    }
   }
  }

  // ---- backend-to-client pump ----
  {
   StubBackend backend = new StubBackend();
   backend.cannedReply = "HTTP/1.1 101 Switching Protocols\r\n\r\n".getBytes(StandardCharsets.ISO_8859_1);
   backend.start();
   WirelessProxy p = proxy(backend);
   try {
    String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
    Socket s = new Socket("127.0.0.1", p.publicPort());
    s.setSoTimeout(3000);
    s.getOutputStream().write(head.getBytes(StandardCharsets.ISO_8859_1));
    s.getOutputStream().flush();
    byte[] reply = new byte[backend.cannedReply.length];
    int got = 0;
    InputStream in = s.getInputStream();
    while (got < reply.length) {
     int r = in.read(reply, got, reply.length - got);
     if (r < 0) break;
     got += r;
    }
    check(got == reply.length && java.util.Arrays.equals(reply, backend.cannedReply),
     "backend bytes reach the client verbatim");
    s.close();
   } finally {
    p.stop();
    backend.stop();
   }
  }

  // ---- connection cap: 24 proxied, 25th gets 503 ----
  {
   StubBackend backend = new StubBackend();
   backend.start();
   WirelessProxy p = proxy(backend);
   List<Socket> held = new ArrayList<>();
   try {
    String head = upgradeHead(p.publicPort(), originFor(p.publicPort()), true, "Upgrade");
    for (int i = 0; i < WirelessProxy.MAX_CONNECTIONS; i++) {
     Socket s = new Socket("127.0.0.1", p.publicPort());
     s.getOutputStream().write(head.getBytes(StandardCharsets.ISO_8859_1));
     s.getOutputStream().flush();
     held.add(s);
    }
    check(backend.awaitRecords(WirelessProxy.MAX_CONNECTIONS, 5000),
     "cap: all 24 upgrades reach the backend");
    long capDeadline = System.currentTimeMillis() + 5000;
    while (p.wsConnections() < WirelessProxy.MAX_CONNECTIONS
     && System.currentTimeMillis() < capDeadline) Thread.sleep(20);
    check(p.wsConnections() == WirelessProxy.MAX_CONNECTIONS,
     "cap: 24 proxied connections counted, got " + p.wsConnections());
    byte[] r = httpGet(p, head);
    check(statusOf(r) == 503, "cap: 25th upgrade is 503");
    check(p.connectionsClosedAtCap() == 1, "cap: rejection counted");
    for (Socket s : held) s.close();
    held.clear();
    // After the closes drain, a new upgrade works again.
    long deadline = System.currentTimeMillis() + 5000;
    while (p.wsConnections() > 0 && System.currentTimeMillis() < deadline) Thread.sleep(20);
    check(p.wsConnections() == 0, "cap: count drains to 0 after closes");
    Socket s = new Socket("127.0.0.1", p.publicPort());
    s.getOutputStream().write(head.getBytes(StandardCharsets.ISO_8859_1));
    s.getOutputStream().flush();
    check(backend.awaitRecords(WirelessProxy.MAX_CONNECTIONS + 1, 3000),
     "cap: upgrade works again after the drain");
    s.close();
   } finally {
    for (Socket s : held) try {
     s.close();
    } catch (IOException ignored) {
    }
    p.stop();
    backend.stop();
   }
  }

  // ---- WifiAddress selection (pure function over snapshots) ----
  {
   WifiAddress.Iface wlan = new WifiAddress.Iface();
   wlan.name = "wlan0";
   wlan.up = true;
   wlan.addresses.add(InetAddress.getByName("192.168.1.5"));
   WifiAddress.Iface eth = new WifiAddress.Iface();
   eth.name = "eth0";
   eth.up = true;
   eth.addresses.add(InetAddress.getByName("10.0.0.7"));
   WifiAddress.Iface cell = new WifiAddress.Iface();
   cell.name = "rmnet0";
   cell.up = true;
   cell.addresses.add(InetAddress.getByName("100.64.0.9"));
   WifiAddress.Iface down = new WifiAddress.Iface();
   down.name = "wlan1";
   down.up = false;
   down.addresses.add(InetAddress.getByName("192.168.2.5"));
   WifiAddress.Iface loop = new WifiAddress.Iface();
   loop.name = "lo";
   loop.up = true;
   loop.loopback = true;
   loop.addresses.add(InetAddress.getByName("127.0.0.1"));
   WifiAddress.Iface v6only = new WifiAddress.Iface();
   v6only.name = "wlan2";
   v6only.up = true;
   v6only.addresses.add(InetAddress.getByName("fe80::1"));
   List<WifiAddress.Iface> all = new ArrayList<>();
   all.add(cell);
   all.add(down);
   all.add(loop);
   all.add(eth);
   all.add(v6only);
   all.add(wlan);
   check(WifiAddress.select(all).getHostAddress().equals("192.168.1.5"),
    "wlan address wins over eth/cellular/down/loopback/IPv6-only");
   List<WifiAddress.Iface> noWlan = new ArrayList<>();
   noWlan.add(cell);
   noWlan.add(eth);
   check(WifiAddress.select(noWlan).getHostAddress().equals("10.0.0.7"),
    "eth is the fallback when no wlan qualifies");
   List<WifiAddress.Iface> cellOnly = new ArrayList<>();
   cellOnly.add(cell);
   check(WifiAddress.select(cellOnly) == null, "cellular-only yields no bind address");
   List<WifiAddress.Iface> downOnly = new ArrayList<>();
   downOnly.add(down);
   check(WifiAddress.select(downOnly) == null, "down interface yields no bind address");
   List<WifiAddress.Iface> v6Only = new ArrayList<>();
   v6Only.add(v6only);
   check(WifiAddress.select(v6Only) == null, "IPv6-only yields no bind address");
   check(WifiAddress.select(new ArrayList<WifiAddress.Iface>()) == null,
    "empty interface list yields no bind address");
  }

  // ---- stop closes the acceptor ----
  {
   StubBackend backend = new StubBackend();
   backend.start();
   WirelessProxy p = proxy(backend);
   int port = p.publicPort();
   p.stop();
   boolean refused = false;
   try {
    new Socket("127.0.0.1", port).close();
   } catch (IOException e) {
    refused = true;
   }
   check(refused, "stop closes the listening socket");
   backend.stop();
  }

  System.out.println("WirelessProxyChecks: " + checks + " checks passed");
 }
}
