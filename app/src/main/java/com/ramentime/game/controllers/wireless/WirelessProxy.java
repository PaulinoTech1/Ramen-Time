package com.ramentime.game.controllers.wireless;

import java.io.BufferedInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.RejectedExecutionException;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;

/** Front acceptor/proxy: owns the public port (ruling mitigation C).
 * Java SE only (java.net/java.io), Android-free. Blocking I/O on a
 * bounded thread pool; the proxy never accumulates payload bytes.
 *
 * <p>Responsibilities:
 * <ul>
 * <li>Peek at the request head: route WebSocket upgrades to the
 * library backend, serve the fixed bundled HTTP assets, reject
 * everything else.</li>
 * <li>Cap handshake bytes at {@link #MAX_HEAD_BYTES}. The library
 * accumulates tmpHandshakeBytes without a bound (second growth vector,
 * verified); no head larger than the cap ever reaches it.</li>
 * <li>Scan every client-to-server frame header and TERMINATE any
 * connection sending a non-fin frame. Phone messages are under 1KB
 * and never need fragmentation, so the library's unchecked
 * reassembly path is unreachable through this proxy.</li>
 * <li>Enforce client masking at the same scan point (the library
 * tolerates unmasked frames; RFC 6455 section 5.1 says fail them).</li>
 * <li>Enforce Origin == http://&lt;bound host&gt;:&lt;port&gt; on
 * upgrades, so only the served page can open a socket.</li>
 * </ul>
 *
 * <p>The backend (Java-WebSocket) binds 127.0.0.1 on an ephemeral port
 * and is reachable only through this proxy on the device. The proxy
 * forwards upgrade heads verbatim and frame bytes verbatim (header +
 * payload), so the library sees a normal WebSocket handshake and
 * well-formed frames.
 *
 * <p>Resource bounds: at most {@link #MAX_CONNECTIONS} proxied
 * WebSocket connections, at most {@link #MAX_TRACKED} tracked sockets,
 * a 64-thread pool with a bounded queue (overflow connections are
 * closed, never queued without bound), a 5s head-read timeout, and an
 * 8KB pump buffer. The proxy holds no per-connection state beyond the
 * two pump threads and the sockets themselves.
 *
 * <p>HTTP serving: the allowlist is a fixed map of path to bytes,
 * injected at construction from the app's bundled assets. There is no
 * filesystem access, no directory listing, no path resolution: a
 * request either names an allowlisted path exactly (after query
 * stripping) or gets a 404. See docs/wireless/http-serving.md. */
public final class WirelessProxy {
 /** Public port for the phone-facing server. Unprivileged, arbitrary,
  * chosen to avoid common service ports. */
 public static final int PUBLIC_PORT = 28763;
 /** Maximum request-head bytes (request line + headers). Larger heads
  * get 431 and the connection closes. */
 public static final int MAX_HEAD_BYTES = 8192;
 /** Maximum proxied WebSocket connections. 12 players plus headroom
  * for reconnects and pending approvals. */
 public static final int MAX_CONNECTIONS = 24;
 /** Maximum tracked sockets (running + queued handlers). */
 public static final int MAX_TRACKED = 96;
 /** Pump chunk size; also the per-read bound, so payload is never
  * accumulated. */
 public static final int PUMP_BUFFER = 8192;
 /** Per-frame payload cap enforced by the scanner. Phone messages are
  * under 1KB; 1MB is generous headroom that still bounds proxy work
  * against a declared-length flood. The library's 4KB cap fires first
  * on any frame that reaches it. */
 public static final long PROXY_MAX_FRAME_PAYLOAD = 1L << 20;
 /** Head-read timeout (ms). Slow heads die; the acceptor never stalls
  * on one connection. */
 public static final int HEAD_TIMEOUT_MS = 5000;
 /** Backend connect timeout (ms). */
 public static final int BACKEND_TIMEOUT_MS = 2000;

 /** Allowlisted asset paths. The root path serves the controller page;
  * the QR URL is "/?token=...", so the query is stripped before the
  * allowlist check. */
 public static final String PATH_PAGE = "/";
 public static final String PATH_JS = "/controller.js";
 public static final String PATH_CSS = "/controller.css";
 public static final String PATH_LAYOUT = "/layout.json";

 private final ServerSocket serverSocket;
 private final InetAddress bindAddress;
 private final int publicPort;
 private final int backendPort;
 private final Map<String, byte[]> assets;
 private final Map<String, String> contentTypes;
 private final String expectedOrigin;
 private final ExecutorService pool;
 private final Set<Socket> live = Collections.synchronizedSet(new HashSet<Socket>());
 private final AtomicInteger wsConnections = new AtomicInteger(0);
 private final AtomicLong violationsFragmentation = new AtomicLong(0);
 private final AtomicLong violationsUnmasked = new AtomicLong(0);
 private final AtomicLong violationsProtocol = new AtomicLong(0);
 private final AtomicLong upgradesForwarded = new AtomicLong(0);
 private final AtomicLong assetsServed = new AtomicLong(0);
 private final AtomicLong connectionsClosedAtCap = new AtomicLong(0);
 private volatile boolean running = true;
 private Thread acceptorThread;

 /** @param bindAddress the Wi-Fi interface address to listen on (never
  *   the wildcard; the caller resolves it via WifiAddress)
  * @param publicPort the phone-facing port (usually PUBLIC_PORT)
  * @param backendPort the loopback port the library backend listens on
  * @param assets allowlisted path to exact response bytes
  * @param contentTypes allowlisted path to Content-Type */
 public WirelessProxy(InetAddress bindAddress, int publicPort, int backendPort,
   Map<String, byte[]> assets, Map<String, String> contentTypes) throws IOException {
  if (bindAddress == null || assets == null || contentTypes == null) {
   throw new IllegalArgumentException("proxy needs bind address, assets, content types");
  }
  this.bindAddress = bindAddress;
  this.backendPort = backendPort;
  this.assets = new HashMap<>(assets);
  this.contentTypes = new HashMap<>(contentTypes);
  this.serverSocket = new ServerSocket(publicPort, 50, bindAddress);
  // The real port: callers may pass 0 for an ephemeral port (tests).
  // The Origin check is built from the bound port, never the request.
  this.publicPort = serverSocket.getLocalPort();
  this.expectedOrigin = "http://" + bindAddress.getHostAddress() + ":" + this.publicPort;
  this.pool = new ThreadPoolExecutor(64, 64, 0L, TimeUnit.MILLISECONDS,
   new ArrayBlockingQueue<Runnable>(32),
   r -> {
    Thread t = new Thread(r, "wireless-proxy-worker");
    t.setDaemon(true);
    return t;
   },
   (r, e) -> {
    // Bounded queue overflow: the handler closes its own socket via
    // the rejected task's close hook (ConnectionHandler implements
    // the close on rejection through its socket field).
    if (r instanceof ConnectionHandler) ((ConnectionHandler) r).closeOnReject();
   });
 }

 /** Start accepting connections. */
 public synchronized void start() {
  if (acceptorThread != null) return;
  acceptorThread = new Thread(this::acceptLoop, "wireless-proxy-acceptor");
  acceptorThread.setDaemon(true);
  acceptorThread.start();
 }

 /** Stop: close the acceptor, every tracked socket, and the pool.
  * In-flight pumps unblock on the socket closes. */
 public void stop() {
  running = false;
  try {
   serverSocket.close();
  } catch (IOException ignored) {
  }
  List<Socket> copy;
  synchronized (live) {
   copy = new ArrayList<>(live);
  }
  for (Socket s : copy) closeQuietly(s);
  pool.shutdownNow();
  try {
   pool.awaitTermination(2, TimeUnit.SECONDS);
  } catch (InterruptedException e) {
   Thread.currentThread().interrupt();
  }
 }

 public int publicPort() {
  return publicPort;
 }

 public int wsConnections() {
  return wsConnections.get();
 }

 public long violationsFragmentation() {
  return violationsFragmentation.get();
 }

 public long violationsUnmasked() {
  return violationsUnmasked.get();
 }

 public long violationsProtocol() {
  return violationsProtocol.get();
 }

 public long upgradesForwarded() {
  return upgradesForwarded.get();
 }

 public long assetsServed() {
  return assetsServed.get();
 }

 public long connectionsClosedAtCap() {
  return connectionsClosedAtCap.get();
 }

 private void acceptLoop() {
  while (running) {
   Socket client;
   try {
    client = serverSocket.accept();
   } catch (IOException e) {
    if (running) {
     // Transient accept error: keep serving.
     continue;
    }
    return;
   }
   if (live.size() >= MAX_TRACKED) {
    connectionsClosedAtCap.incrementAndGet();
    closeQuietly(client);
    continue;
   }
   live.add(client);
   try {
    pool.execute(new ConnectionHandler(client));
   } catch (RejectedExecutionException e) {
    // Pool saturated and queue full: close, do not queue unboundedly.
    connectionsClosedAtCap.incrementAndGet();
    live.remove(client);
    closeQuietly(client);
   }
  }
 }

 private static void closeQuietly(Socket s) {
  if (s == null) return;
  try {
   s.close();
  } catch (IOException ignored) {
  }
 }

 /** One accepted connection: read the head, decide upgrade vs asset vs
  * reject, then either serve the asset or pump frames. */
 private final class ConnectionHandler implements Runnable {
  private final Socket client;
  private volatile boolean rejected = false;

  ConnectionHandler(Socket client) {
   this.client = client;
  }

  void closeOnReject() {
   rejected = true;
   live.remove(client);
   closeQuietly(client);
  }

  @Override
  public void run() {
   if (rejected) return;
   try {
    client.setSoTimeout(HEAD_TIMEOUT_MS);
    BufferedInputStream in = new BufferedInputStream(client.getInputStream(), PUMP_BUFFER);
    OutputStream out = client.getOutputStream();
    byte[] head = readHead(in);
    if (head == null) {
     return; // EOF or timeout before a complete head: close silently.
    }
    if (head.length >= MAX_HEAD_BYTES) {
     sendFixed(out, 431, "Request Header Fields Too Large", "text/plain", "head too large");
     return;
    }
    Head parsed = Head.parse(head);
    if (parsed == null) {
     sendFixed(out, 400, "Bad Request", "text/plain", "malformed request");
     return;
    }
    if (parsed.isUpgrade()) {
     handleUpgrade(in, out, parsed, head);
    } else {
     handleHttp(out, parsed);
    }
   } catch (SocketTimeoutException e) {
    // Slow head: close silently.
   } catch (IOException e) {
    // Socket error during the head: close silently.
   } finally {
    // For upgrades, the pumps own the socket lifetime; the handler
    // removes it from tracking only when the pumps take over via
    // takeOver(). For HTTP, the socket closes here.
    if (!takenOver) {
     live.remove(client);
     closeQuietly(client);
    }
   }
  }

  private boolean takenOver = false;

  private void handleUpgrade(BufferedInputStream in, OutputStream out, Head parsed, byte[] head)
    throws IOException {
   String origin = parsed.header("origin");
   if (origin == null || !origin.equals(expectedOrigin)) {
    violationsProtocol.incrementAndGet();
    sendFixed(out, 403, "Forbidden", "text/plain", "origin not allowed");
    return;
   }
   if (wsConnections.get() >= MAX_CONNECTIONS) {
    connectionsClosedAtCap.incrementAndGet();
    sendFixed(out, 503, "Service Unavailable", "text/plain", "party full");
    return;
   }
   Socket backend;
   try {
    backend = new Socket();
    backend.connect(new java.net.InetSocketAddress("127.0.0.1", backendPort), BACKEND_TIMEOUT_MS);
   } catch (IOException e) {
    sendFixed(out, 502, "Bad Gateway", "text/plain", "backend unavailable");
    return;
   }
   live.add(backend);
   PumpPair pair = new PumpPair(client, backend);
   boolean counted = false;
   try {
    // Forward the head verbatim; the library parses the handshake.
    OutputStream backendOut = backend.getOutputStream();
    backendOut.write(head);
    backendOut.flush();
    client.setSoTimeout(0);
    wsConnections.incrementAndGet();
    counted = true;
    upgradesForwarded.incrementAndGet();
    takenOver = true;
    pool.execute(pair.clientToBackend(in, backendOut));
    pool.execute(pair.backendToClient(backend.getInputStream(), out));
   } catch (IOException | RejectedExecutionException e) {
    // The pumps never took over (or only one did): roll back. When a
    // pump is already running, closeBoth unblocks it via the socket
    // closes; the second closeBoth call is a no-op.
    if (counted) {
     pair.closeBoth();
     takenOver = true;
    } else {
     live.remove(backend);
     closeQuietly(backend);
     // takenOver stays false: the handler's finally closes the client.
    }
   }
  }

  private void handleHttp(OutputStream out, Head parsed) throws IOException {
   if (!"GET".equals(parsed.method)) {
    sendFixed(out, 405, "Method Not Allowed", "text/plain", "GET only");
    return;
   }
   String contentLength = parsed.header("content-length");
   if (contentLength != null) {
    try {
     if (Long.parseLong(contentLength.trim()) > 0) {
      sendFixed(out, 400, "Bad Request", "text/plain", "GET with body rejected");
      return;
     }
    } catch (NumberFormatException e) {
     sendFixed(out, 400, "Bad Request", "text/plain", "bad Content-Length");
     return;
    }
   }
   if (parsed.header("transfer-encoding") != null) {
    sendFixed(out, 400, "Bad Request", "text/plain", "chunked request rejected");
    return;
   }
   String path = parsed.path;
   int q = path.indexOf('?');
   if (q >= 0) path = path.substring(0, q);
   if (path.indexOf('%') >= 0 || path.indexOf('\\') >= 0 || path.contains("..")) {
    sendFixed(out, 400, "Bad Request", "text/plain", "bad path");
    return;
   }
   byte[] body = assets.get(path);
   if (body == null) {
    sendFixed(out, 404, "Not Found", "text/plain", "not found");
    return;
   }
   String type = contentTypes.get(path);
   if (type == null) type = "application/octet-stream";
   String headers = "HTTP/1.1 200 OK\r\n"
    + "Content-Type: " + type + "\r\n"
    + "Content-Length: " + body.length + "\r\n"
    + "Cache-Control: no-store\r\n"
    + "X-Content-Type-Options: nosniff\r\n"
    + "Content-Security-Policy: default-src 'none'; script-src 'self'; style-src 'self'; connect-src ws: wss:\r\n"
    + "Connection: close\r\n\r\n";
   out.write(headers.getBytes(StandardCharsets.US_ASCII));
   out.write(body);
   out.flush();
   assetsServed.incrementAndGet();
  }
 }

 /** Read the request head (up to and including \r\n\r\n) byte by byte
  * from the buffered stream, so no bytes past the head are consumed
  * from the stream's perspective: the same BufferedInputStream keeps
  * any over-read bytes for the frame scanner. Returns null on EOF or
  * timeout; returns a MAX_HEAD_BYTES-length array when the head
  * exceeds the cap (caller sends 431). */
 private byte[] readHead(BufferedInputStream in) throws IOException {
  byte[] buf = new byte[MAX_HEAD_BYTES];
  int count = 0;
  int match = 0; // matched bytes of \r\n\r\n
  byte[] terminator = {'\r', '\n', '\r', '\n'};
  while (count < MAX_HEAD_BYTES) {
   int b = in.read();
   if (b < 0) return null;
   buf[count++] = (byte) b;
   if (b == (terminator[match] & 0xFF)) {
    match++;
    if (match == 4) {
     byte[] head = new byte[count];
     System.arraycopy(buf, 0, head, 0, count);
     return head;
    }
   } else {
    // Restart matching: the current byte may itself be '\r'.
    match = (b == '\r') ? 1 : 0;
   }
  }
  return buf; // cap reached without a terminator
 }

 /** Parsed request head: method, path, and case-insensitive headers. */
 private static final class Head {
  String method;
  String path;
  final Map<String, String> headers = new HashMap<>();

  String header(String name) {
   return headers.get(name);
  }

  boolean isUpgrade() {
   String upgrade = header("upgrade");
   String connection = header("connection");
   String key = header("sec-websocket-key");
   if (upgrade == null || key == null || key.trim().isEmpty() || connection == null) return false;
   if (!"websocket".equalsIgnoreCase(upgrade.trim())) return false;
   for (String token : connection.split(",")) {
    if ("upgrade".equalsIgnoreCase(token.trim())) return true;
   }
   return false;
  }

  static Head parse(byte[] headBytes) {
   String text = new String(headBytes, StandardCharsets.ISO_8859_1);
   String[] lines = text.split("\r\n");
   if (lines.length == 0) return null;
   String[] requestLine = lines[0].split(" ");
   if (requestLine.length != 3) return null;
   Head h = new Head();
   h.method = requestLine[0];
   h.path = requestLine[1];
   // requestLine[2] is the HTTP version; any version is accepted.
   for (int i = 1; i < lines.length; i++) {
    if (lines[i].isEmpty()) break;
    int colon = lines[i].indexOf(':');
    if (colon <= 0) return null;
    String name = lines[i].substring(0, colon).trim().toLowerCase(java.util.Locale.ROOT);
    String value = lines[i].substring(colon + 1).trim();
    h.headers.put(name, value);
   }
   return h;
  }
 }

 private void sendFixed(OutputStream out, int status, String reason, String type, String body)
   throws IOException {
  byte[] bytes = body.getBytes(StandardCharsets.US_ASCII);
  String headers = "HTTP/1.1 " + status + " " + reason + "\r\n"
   + "Content-Type: " + type + "\r\n"
   + "Content-Length: " + bytes.length + "\r\n"
   + "Connection: close\r\n\r\n";
  out.write(headers.getBytes(StandardCharsets.US_ASCII));
  out.write(bytes);
  out.flush();
 }

 /** The two pumps for one proxied WebSocket connection. Either pump
  * exiting closes both sockets (idempotently) and releases the
  * connection slot. */
 private final class PumpPair {
  private final Socket client;
  private final Socket backend;
  private boolean closed = false;

  PumpPair(Socket client, Socket backend) {
   this.client = client;
   this.backend = backend;
  }

  private synchronized void closeBoth() {
   if (closed) return;
   closed = true;
   wsConnections.decrementAndGet();
   live.remove(client);
   live.remove(backend);
   closeQuietly(client);
   closeQuietly(backend);
  }

  /** Client to backend: scan every frame header, forward verbatim,
   * terminate on any violation. */
  Runnable clientToBackend(BufferedInputStream in, OutputStream backendOut) {
   return () -> {
    try {
     OutputStream clientOut = client.getOutputStream();
     byte[] chunk = new byte[PUMP_BUFFER];
     while (running) {
      int b0 = in.read();
      if (b0 < 0) return; // clean close at a frame boundary
      int b1 = in.read();
      if (b1 < 0) return; // EOF mid-header: abrupt close
      boolean fin = (b0 & 0x80) != 0;
      int rsv = b0 & 0x70;
      int opcode = b0 & 0x0F;
      boolean masked = (b1 & 0x80) != 0;
      int len7 = b1 & 0x7F;
      boolean isControl = opcode == 0x8 || opcode == 0x9 || opcode == 0xA;
      // Parse the full header (extended length + mask) before
      // validating: on a violation the rest of the frame is drained
      // before the close frame is sent, so the peer sees the reason
      // instead of an RST (a close with unread data resets the
      // connection on Windows loopback and the close frame is lost).
      long payloadLen = len7;
      byte[] extBytes = new byte[0];
      if (len7 == 126) {
       extBytes = readExact(in, 2);
       if (extBytes == null) return;
       payloadLen = ((extBytes[0] & 0xFFL) << 8) | (extBytes[1] & 0xFFL);
      } else if (len7 == 127) {
       extBytes = readExact(in, 8);
       if (extBytes == null) return;
       long v = 0;
       for (int i = 0; i < 8; i++) v = (v << 8) | (extBytes[i] & 0xFFL);
       if (v < 0) {
        violationsProtocol.incrementAndGet();
        sendClose(clientOut, 1002, "negative payload length");
        return;
       }
       payloadLen = v;
      }
      byte[] mask = null;
      if (masked) {
       mask = readExact(in, 4);
       if (mask == null) return;
      }
      // Validate everything before forwarding anything.
      int violationCode = 0;
      String violationReason = null;
      AtomicLong violationCounter = null;
      if (rsv != 0 || isReserved(opcode)) {
       violationCode = 1002;
       violationReason = "protocol error";
       violationCounter = violationsProtocol;
      } else if (!masked) {
       violationCode = 1002;
       violationReason = "unmasked client frame";
       violationCounter = violationsUnmasked;
      } else if (opcode == 0x0) {
       violationCode = 1009;
       violationReason = "fragmentation not allowed";
       violationCounter = violationsFragmentation;
      } else if (!fin) {
       if (isControl) {
        violationCode = 1002;
        violationReason = "fragmented control frame";
        violationCounter = violationsProtocol;
       } else {
        violationCode = 1009;
        violationReason = "fragmentation not allowed";
        violationCounter = violationsFragmentation;
       }
      } else if (isControl && payloadLen > 125) {
       violationCode = 1002;
       violationReason = "control payload too large";
       violationCounter = violationsProtocol;
      } else if (payloadLen > PROXY_MAX_FRAME_PAYLOAD) {
       violationCode = 1009;
       violationReason = "frame too large";
       violationCounter = violationsProtocol;
      }
      if (violationCounter != null) {
       violationCounter.incrementAndGet();
       // Best-effort drain of the declared payload (skipped for the
       // over-cap branch: never read unbounded garbage). A slow or
       // lying client stalls the drain at most 1s.
       if (payloadLen <= PROXY_MAX_FRAME_PAYLOAD) drainPayload(in, payloadLen, chunk);
       sendClose(clientOut, violationCode, violationReason);
       return;
      }
      // Forward the header verbatim.
      backendOut.write(b0);
      backendOut.write(b1);
      backendOut.write(extBytes);
      backendOut.write(mask);
      // Pump exactly the declared payload, in bounded chunks.
      long remaining = payloadLen;
      while (remaining > 0) {
       int want = (int) Math.min(chunk.length, remaining);
       int read = in.read(chunk, 0, want);
       if (read < 0) return; // EOF mid-payload
       backendOut.write(chunk, 0, read);
       remaining -= read;
      }
      backendOut.flush();
     }
    } catch (IOException e) {
     // Socket error: the connection is dead; closeBoth handles it.
    } finally {
     closeBoth();
    }
   };
  }

  /** Backend to client: raw copy, no scanning. The server is trusted
   * and its frames are well-formed by construction. */
  Runnable backendToClient(InputStream backendIn, OutputStream clientOut) {
   return () -> {
    try {
     byte[] chunk = new byte[PUMP_BUFFER];
     int read;
     while (running && (read = backendIn.read(chunk)) >= 0) {
      clientOut.write(chunk, 0, read);
      clientOut.flush();
     }
    } catch (IOException e) {
     // Socket error: the connection is dead; closeBoth handles it.
    } finally {
     closeBoth();
    }
   };
  }

  /** Best-effort drain of a violating frame's declared payload, so
   * the close frame is delivered instead of an RST. Bounded by the
   * caller's cap check and a 1s socket timeout; any failure ends the
   * drain and the connection closes anyway. */
  private void drainPayload(BufferedInputStream in, long payloadLen, byte[] chunk) {
   try {
    client.setSoTimeout(1000);
   } catch (IOException ignored) {
    return;
   }
   try {
    long remaining = payloadLen;
    while (remaining > 0) {
     int want = (int) Math.min(chunk.length, remaining);
     int read = in.read(chunk, 0, want);
     if (read < 0) return;
     remaining -= read;
    }
   } catch (IOException ignored) {
    // Timeout or socket error: give up draining, close anyway.
   }
  }

  private boolean isReserved(int opcode) {
   return (opcode >= 0x3 && opcode <= 0x7) || (opcode >= 0xB && opcode <= 0xF);
  }

  /** Send a server close frame (unmasked) with a status code and a
   * short reason. Best effort: failures are ignored, the sockets
   * close either way. */
  private void sendClose(OutputStream clientOut, int code, String reason) {
   try {
    byte[] reasonBytes = reason.getBytes(StandardCharsets.UTF_8);
    byte[] payload = new byte[2 + reasonBytes.length];
    payload[0] = (byte) ((code >> 8) & 0xFF);
    payload[1] = (byte) (code & 0xFF);
    System.arraycopy(reasonBytes, 0, payload, 2, reasonBytes.length);
    clientOut.write(0x88); // FIN + CLOSE
    clientOut.write(payload.length);
    clientOut.write(payload);
    clientOut.flush();
   } catch (IOException ignored) {
   }
  }
 }

 /** Read exactly n bytes, or null on EOF. */
 private static byte[] readExact(InputStream in, int n) throws IOException {
  byte[] buf = new byte[n];
  int got = 0;
  while (got < n) {
   int read = in.read(buf, got, n - got);
   if (read < 0) return null;
   got += read;
  }
  return buf;
 }
}
