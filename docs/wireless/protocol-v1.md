# Wireless controller protocol v1 (Milestone B)

The phone-to-host wire protocol for wireless controllers. The host is
the Pixel running the game; the phone is any browser that scanned the
QR code. Transport is WebSocket on the LAN, behind the front proxy
(see `http-serving.md`). This document is the contract: the page, the
server, and the tests all implement exactly this, nothing more.

## 1. Messages

Every message is one JSON object, UTF-8 text, at most 4096 bytes. The
parser is strict: unknown fields are rejected, duplicate keys are
rejected, trailing data is rejected, non-finite numbers are rejected.
`v` must be the number 1. A message that fails framing (bad JSON,
wrong version, unknown type, oversize) is a FATAL violation: the
connection drops. A message that is well-framed but semantically
wrong (unknown control id, out-of-range value, wrong value shape) is
NON-FATAL: that message drops, the connection stays.

### Client to server

`hello` — the first message on every connection. Exactly one per
connection; a second hello drops the connection.

```json
{"v":1,"type":"hello","token":"<32 lowercase hex>","reclaim":"<32 lowercase hex>","name":"Phone-ab12"}
```

`token` (required) is the party token from the QR URL. `reclaim`
(optional) is the session token from a previous welcome, presented to
re-bind a disconnected slot. `name` (optional, 1-24 characters, no control characters)
is the display name the host sees. Tokens are 128-bit random values,
hex-encoded lowercase; anything else is fatal.

`input` — full-state input. `seq` starts at 1, increases by 1 per
message, and restarts at 1 after a reclaim. The server accepts any
`seq` greater than the last applied (gaps are fine: the network may
reorder nothing, but the page may skip a resend); `seq` at or below
the last applied is stale and ignored. `controls` is an array of one
entry per control, each with the exact shape for its control type
(section 3). Duplicate ids in one frame are rejected. An empty array
is a valid heartbeat-shaped frame.

```json
{"v":1,"type":"input","seq":42,"controls":[{"id":"stick-left","x":0.5,"y":-0.25},{"id":"confirm-btn","pressed":true}]}
```

`ping` — heartbeat. `{"v":1,"type":"ping"}`. The page sends one every
5 seconds. `bye` — clean leave. `{"v":1,"type":"bye"}`.

### Server to client

`waiting` — the hello was accepted; the host has not approved yet.
`{"v":1,"type":"waiting"}` (a `reason` string may be present when the
join is deferred by an active fight).

`welcome` — the host approved (or a reclaim succeeded).
`{"v":1,"type":"welcome","session":"<32 hex>","slot":0}`. `session` is
the session token: the page keeps it in memory only (never
localStorage, never a cookie) and presents it as `reclaim` on
reconnect. `slot` is the 0-based player slot.

`denied` — pairing refused. `{"v":1,"type":"denied","reason":"..."}`.
The connection closes after this message. The reason is the exact
diagnostics string `Controller pairing denied` for auth failures.

`error` — one message was dropped; the connection stays.
`{"v":1,"type":"error","reason":"..."}`.

`pong` — heartbeat reply. `{"v":1,"type":"pong"}`.

## 2. Session state machine

```
hello (party token OK) --> PENDING --host approve--> ACTIVE
PENDING --host reject / 60s expiry--> ENDED
PENDING --host approve during a fight--> DEFERRED --fight ends--> ACTIVE
ACTIVE --socket close / 10s idle--> DISCONNECTED --reclaim--> ACTIVE
DISCONNECTED --120s without reclaim--> ENDED (slot released)
```

Rules:

- The party token authenticates to the PARTY only. It never grants a
  slot. Every join needs a host approve (or a valid reclaim of a
  session the host already approved).
- A slot is bound at approval, through Assignments + JoinGate, against
  the same 12-slot cap as physical controllers. The 13th approval is
  rejected. Disconnect never frees the slot; only expiry, host
  removal, or End Party releases it.
- A session token reclaims exactly one DISCONNECTED session. It never
  migrates to a second live connection, and it never reclaims an
  ACTIVE session.
- At most 12 sessions may await approval. A 13th pending hello is
  denied.
- End Party ends every session, releases every slot, and clears every
  token. Nothing lingers: no listener, no socket, no token, no
  pending approval.

Threading: the library runs one selector thread plus a decoder-worker
pool, so callbacks are concurrent across connections. All session
state lives behind the session manager's monitor; the server sends
replies after manager calls return, never under the lock.

## 3. Control resolution

Input resolves through the active layout (the same `layout.json`
bytes the page renders, parsed once by the E validator). Each control
id maps to one control; the wire shape must match the control type
exactly:

| Type | Wire shape | Resolves to |
|---|---|---|
| stick | `{"id","x","y"}`, x/y in [-1, 1] | move role: stickX/stickY; aim role: aimX/aimY |
| button | `{"id","pressed"}` | MappingProfile action, same order as physical buttons |
| dpad | `{"id","x","y"}`, x/y in {-1, 0, 1} | hatX/hatY; diagonals off keeps horizontal |
| trigger | `{"id","value"}`, value in [0, 1] | left: triggerL; right: triggerR |

Unknown ids, hidden controls, wrong shapes, and out-of-range values
are non-fatal rejections of that message. Later entries in one frame
overwrite earlier ones for the same axis. Dead zones and stick curves
are CLIENT-side (the layout names them; the page applies them); the
server validates ranges only.

Resolved input lands in the per-slot table as the exact 11-float
publish() stride (x, z, aimX, aimZ, fire, connected, dodge, charge,
cancel, interact, guard) plus the collect bitmask bit. One-shot slots
(fire/dodge/collect) are set-only from the producer; the frame copy
clears them, mirroring the physical path exactly. Disconnect zeroes
the pad and actions and raises one cancel pulse.

## 4. Rate limits

- Per connection: input at 120/second sustained, burst 30. Over the
  burst, messages are dropped with an `error` reply; the connection
  stays.
- Global: 30 new connections per minute. Over the limit, the
  connection closes with code 1008.
- Hello: exactly one per connection. A second hello drops the
  connection.
- Message size: 4096 bytes, enforced before parsing completes (the
  length check runs on the raw string). Reassembled-message size:
  4096 bytes, enforced by BoundedDraft before the frame enters the
  reassembly buffer (see section 6).
- The proxy caps proxied WebSocket connections at 24 and tracked
  sockets at 96 (see `http-serving.md`).

## 5. Security properties (audit section 6.8, day-one musts)

- Tokens are 128-bit SecureRandom, hex-encoded. The QR URL carries
  the party token. LAN HTTP IS NOT CONFIDENTIAL: anyone on the
  network can read the page, the token, and the traffic. The
  controls that bound a leaked token are host approval (a token
  alone never joins) and the party lifetime (End Party invalidates
  everything). This is stated, not hidden.
- Host approval is required for every slot. Token to slot to
  connection binding is exact: a session token reclaims one slot,
  and input is accepted only from the connection bound to that
  session.
- Origin must match `http://<bound host>:<port>` exactly, enforced
  by the proxy before the upgrade reaches the library. Only the
  served page can open a socket.
- The server binds the Wi-Fi interface address, never the wildcard.
  Cellular, loopback, down, and IPv6-only interfaces are never
  selected.
- The protocol is input-only: no native commands, no save access,
  no admin operations exist in the message set, and the server has
  no path to the sim except the slot table Milestone D wires in.
- No persistent identifiers: the phone name is random per page
  load, the session token lives in page memory only, and the slot
  identity is a random session-scoped value that is never a
  credential and never leaves the host process.
- Version rejection: any `v` other than 1 is fatal. Finite floats:
  non-finite numbers are rejected by the strict JSON parser before
  resolution.

## 6. Transport hardening (Boss ruling: mitigations C + A, both)

Java-WebSocket 1.6.0 has a confirmed unbounded-growth defect
(upstream report #1508, reproduced by the Milestone B proof harness
against stock 1.6.0: 3001 fragments grew the heap 12.5 MB without
termination; a scale flood held ~523 MB). Middle CONTINUOUS
fragments append to the reassembly buffer with no size check; the
check runs only on the first and final fragments. The library also
accumulates handshake bytes without a bound, and tolerates unmasked
client frames. Both mitigations ship together:

- (C) PROXY NO-FRAGMENTATION GUARD (primary): the front proxy owns
  the public port, caps handshake bytes at 8 KB, scans every frame
  header, and TERMINATES any connection sending a non-fin frame
  (close 1009), an unmasked frame (close 1002), a reserved opcode,
  a fragmented control frame, or a control payload over 125 bytes.
  Phone messages are under 1 KB and never need fragmentation, so
  the library's unchecked path is unreachable through the proxy.
  See `http-serving.md` for the full proxy design.
- (A) BOUNDED DRAFT (defense-in-depth): `BoundedDraft` subclasses
  `Draft_6455` and enforces a 4096-byte accumulated-message cap
  BEFORE delegating to the library's reassembly, so an over-cap
  frame never enters the buffer. It overrides `copyInstance()` to
  return a `BoundedDraft`: the base implementation returns a plain
  `Draft_6455`, which would silently drop the mitigation on every
  per-connection copy (verified fragility). The 5-point proof
  exercises this path directly against the loopback backend,
  bypassing the proxy, so the defense-in-depth is proven
  independently of the proxy.

The 5-point proof (tools/wireless-frame-proof/) re-runs against the
SHIPPED configuration (proxy + BoundedDraft + 4 KB caps) and must
pass all five: (a) no unbounded growth from fragmented messages,
(b) limits enforced before excessive allocation, (c) over-limit
connections terminated, (d) malformed frames cannot crash the
server, (e) other controllers stay responsive during malicious
traffic. Plus: proxy non-fin termination, handshake cap, masking
enforcement.

## 7. Dependencies and the slf4j decision

Pinned versions, verified by SHA-1 at fetch time
(`tools/fetch-wireless-jars.ps1`) and pinned in `app/build.gradle.kts`:

| Artifact | Version | Bytes | SHA-1 |
|---|---|---|---|
| org.java-websocket:Java-WebSocket | 1.6.0 | 140,686 | 52d7f6dc1b06607d4d12e438c840c25f1a0bb854 |
| io.nayuki:qrcodegen | 1.8.0 | 38,132 | f30b3bd825bfe374f53b8f02e19f4896af3aa909 |
| org.slf4j:slf4j-api | 2.0.13 | 68,605 | 80229737f704b121a318bba5d5deacbcf395bc77 |

True jar cost: 247,423 bytes before web assets. Java-WebSocket is
NOT zero-dependency: slf4j-api is a compile-scope dependency, and it
is pinned explicitly so no transitive drift is possible.

slf4j BINDING DECISION (documented NOP): no binding ships. The
library logs through slf4j to the NOP fallback and is silent. No
observability is lost: `RamenPartyServer` logs every connection
lifecycle event via `android.util.Log` directly (open, close, hello
outcome, approval, violation counts, errors). Tokens are never
logged. If a future milestone wants library-internal logs, it adds a
binding deliberately; until then, silence from the library is the
chosen behavior, not an accident.

## 8. Diagnostics

The host UI and the page share these exact strings
(`WirelessDiagnostics` constants; pinned by tests):

| Condition | String |
|---|---|
| Permission denied | `Local network permission required` |
| Server cannot bind | `Controller server failed to start` |
| Client isolation suspected | `Devices may be isolated by Wi-Fi configuration` |
| No active network | `Connect to Wi-Fi` |
| Authentication rejected | `Controller pairing denied` |
| Connection timed out | `Network connectivity problem, after permission is verified` |

Permission-denied and unreachable are distinguished explicitly: a
missing grant fails as a silent TCP timeout on the phone, which is
indistinguishable from a dead network without the host-side
permission state. The isolation string is a HEURISTIC (server
running 30+ seconds with zero completed handshakes), documented as
such wherever it appears: the game detects the symptom, never the
network cause.

## 9. Milestone B / D boundary

Milestone B owns protocol, auth, pairing, and the slot table. It
does NOT wire the slot table into `GameActivity.publish()`: with the
party off, behavior is unchanged, and with the party on, inputs
accumulate in the table and go nowhere yet. Milestone D opens the
GameActivity seam and wires the table in, swaps the manager's
private Assignments instance for the shared one (one-line injection;
unified cross-domain capacity accounting lands there), and wires the
real fight-active signal for JoinGate deferral. The fight-deferral
logic is implemented and tested in B; the signal is unwired (always
false) until D.
