# HTTP serving: the front proxy (Milestone B)

The phone needs the controller page before it can open a WebSocket,
and the WebSocket library needs a guard in front of it. One component
does both: `WirelessProxy`, a front acceptor/proxy that owns the
public port (28763). This document describes the serving approach, as
the milestone requires. The wire protocol itself is `protocol-v1.md`.

## 1. What the proxy is

A plain Java SE acceptor (java.net/java.io only, Android-free,
blocking I/O on a bounded thread pool). It binds the Wi-Fi interface
address resolved by `WifiAddress`, never the wildcard. The
Java-WebSocket backend binds 127.0.0.1 on an ephemeral port and is
reachable only through the proxy on the device. No other process on
the LAN can reach the backend directly.

```
phone ──TCP──> proxy :28763 ──?──> decision
                                      ├─ WebSocket upgrade ──> backend 127.0.0.1:ephemeral
                                      ├─ allowlisted asset ──> fixed bytes, close
                                      └─ anything else ──> 4xx, close
```

## 2. Request handling

Every connection follows the same path:

1. Read the request head (request line + headers, up to and including
   `\r\n\r\n`) with a 5-second timeout and an 8 KB cap. A head that
   reaches 8 KB without a terminator gets 431 and the connection
   closes. The cap exists because the library accumulates handshake
   bytes without a bound (verified second growth vector); no head
   larger than the cap ever reaches it.
2. Parse the request line and headers (header names case-insensitive).
   A malformed head gets 400.
3. If the head is a WebSocket upgrade (Upgrade: websocket, Connection
   containing the Upgrade token, Sec-WebSocket-Key present), route to
   section 3. Otherwise, serve HTTP per section 4.

The head is read byte-by-byte from a single buffered stream, so no
bytes past the head are consumed from the stream: the same buffered
stream keeps any over-read bytes for the frame scanner. Upgrade heads
are forwarded to the backend VERBATIM, byte for byte.

## 3. Upgrade routing

Before the backend sees anything, the proxy checks:

- Origin must equal `http://<bound host>:<port>` exactly. Missing or
  mismatched Origin gets 403. The page is served from the same
  host:port, so a browser's Origin always matches; anything else is
  not the served page.
- The proxied-connection cap (24) must not be exceeded. Over the cap,
  the upgrade gets 503. The cap is 12 players plus headroom for
  reconnects and pending approvals.

Then the proxy opens a loopback connection to the backend, forwards
the head verbatim, and starts two pumps: backend-to-client (raw copy,
no scanning: the server is trusted and its frames are well-formed by
construction) and client-to-backend (the frame scanner, section 5).
Either pump exiting closes both sockets. The proxy holds no
per-connection state beyond the two pump threads and the sockets.

## 4. Asset serving: a fixed map, no filesystem

The proxy serves exactly four paths from an injected
path-to-bytes map, built once at party start from the app's bundled
assets (`app/src/main/assets/controller/`):

| Path | Content | Content-Type |
|---|---|---|
| `/` | `index.html` | text/html; charset=utf-8 |
| `/controller.js` | `controller.js` | text/javascript; charset=utf-8 |
| `/controller.css` | `controller.css` | text/css; charset=utf-8 |
| `/layout.json` | `layout.json` | application/json; charset=utf-8 |

Rules, all enforced before any bytes are served:

- GET only. Any other method gets 405.
- The query string is stripped before matching: the QR URL is
  `/?token=...`, and it must serve the page.
- Paths containing `%`, `\`, or `..` get 400. There is no path
  resolution, no directory listing, no filesystem access of any kind:
  a request either names an allowlisted path exactly or gets a 404.
  The proxy cannot serve anything outside the four bundled assets,
  because it never touches the filesystem.
- A GET with `Content-Length > 0` or `Transfer-Encoding` gets 400.
  Request bodies are not read, ever.
- Responses carry `Content-Length`, `Cache-Control: no-store`,
  `X-Content-Type-Options: nosniff`, a Content Security Policy
  (`default-src 'none'; script-src 'self'; style-src 'self';
  connect-src ws: wss:`), and `Connection: close`. The connection
  closes after one response. No keep-alive, no pipelining, no
  chunked responses.

The served `layout.json` is the SAME bytes the server parses for its
layout index: one source for the page's rendering and the server's
resolution, so the page can never render a control the server
rejects, or vice versa.

## 5. The frame scanner (mitigation C)

The client-to-backend pump reads one frame at a time: a 2-byte base
header, the extended length (0/2/8 bytes), the 4-byte mask key, then
exactly the declared payload in 8 KB chunks. The header is validated
BEFORE anything is forwarded; the payload is never accumulated (the
pump holds one 8 KB chunk at a time). A violation sends a close frame
to the client (server close frames are unmasked) and closes both
sockets:

| Violation | Close code | Reason |
|---|---|---|
| CONTINUATION opcode (0x0) | 1009 | fragmentation not allowed |
| Non-fin data frame (fin=0, opcode 1/2) | 1009 | fragmentation not allowed |
| Unmasked client frame | 1002 | unmasked client frame |
| Reserved opcode (0x3-0x7, 0xB-0xF) | 1002 | protocol error |
| RSV bits set | 1002 | protocol error |
| Fragmented control frame | 1002 | fragmented control frame |
| Control payload over 125 bytes | 1002 | control payload too large |
| Declared payload over 1 MB | 1009 | frame too large |

Phone messages are under 1 KB and never need fragmentation, so
legitimate traffic never trips the scanner. The 1 MB proxy payload
cap bounds proxy work against a declared-length flood; the library's
4 KB frame cap fires first on any frame that reaches it.

Valid frames (fin set, masked, known opcode, control payloads within
125 bytes) are forwarded byte-verbatim: the exact header bytes as
received, then the exact payload bytes. The library sees a normal
WebSocket stream.

## 6. Resource bounds

| Bound | Value | Enforcement |
|---|---|---|
| Request head | 8 KB | 431 + close |
| Head read time | 5 s | silent close |
| Proxied WebSocket connections | 24 | 503 + close |
| Tracked sockets (running + queued) | 96 | immediate close |
| Worker threads | 64, bounded queue of 32 | overflow closes the socket, never queues unboundedly |
| Pump chunk | 8 KB | payload never accumulated |
| Frame payload (proxy) | 1 MB | 1009 + close |
| Backend connect time | 2 s | 502 + close |

The pool is fixed at 64 threads: 24 connections need 48 pump
threads, leaving headroom for short-lived HTTP handlers. A
slowloris-style head flood stalls only its own handler thread (5 s
timeout) and cannot exhaust the pool past the tracked-socket cap.

## 7. What the proxy does NOT do

- It does not parse WebSocket payloads, JSON, or application
  messages. That is the backend's job, behind the scanner.
- It does not authenticate. The party token lives in the hello
  message, which the backend validates after the handshake.
- It does not log request contents. Violation counters (fragmentation,
  unmasked, protocol, upgrades forwarded, assets served, cap
  rejections) are exposed for diagnostics and tests; no addresses,
  tokens, or payloads are recorded.
- It does not serve the game, the lobby, or any other app surface.
  Four paths, fixed bytes, nothing else.

## 8. Demonstration

The HTTP demonstration (phone scans QR, receives page + JS + CSS,
then establishes an authenticated session) is exercised end to end
by the 5-point proof harness (`tools/wireless-frame-proof/`): it
fetches all four assets over plain HTTP through the proxy, asserts
their bytes and headers, then completes a WebSocket handshake with
the correct Origin, sends a hello with the party token, and receives
a welcome. The proxy checks (`WirelessProxyChecks`) pin the
allowlist, the caps, the Origin rule, and every scanner violation
against a stub backend with byte-exact assertions. Device evidence
(real phone, real QR scan, iPhone Safari) is owed and listed in the
DECISIONS entry.
