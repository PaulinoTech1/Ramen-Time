# Wireless frame proof (Milestone B acceptance gate)

`WirelessFrameProof.java` re-proves the 5-point acceptance criteria
against the SHIPPED configuration: the real `RamenPartyServer` (front
proxy + `BoundedDraft` + 4 KB caps), driven by raw-socket clients
exactly as a hostile peer would.

One deliberate deviation: the global new-connection limit is raised
(burst 100000, 100000/min) because the proof's thousands of
attack/churn connections would otherwise exhaust the production burst
(30) and measure the limiter instead of the frame caps. The
production default is pinned by `WirelessSessionChecks`; raising the
limit makes the responsiveness criterion stricter (churn is uncapped),
not weaker.

## Criteria

- (a) No unbounded memory growth from fragmented messages.
- (b) Limits enforced BEFORE excessive allocation (threshold probe:
  4000 bytes survive, 4100 close with 1009).
- (c) Over-limit connections terminated (1009, both paths).
- (d) Malformed frames cannot crash the server (liveness after every
  case, via both the proxy and the direct backend).
- (e) Other controllers stay responsive during malicious traffic
  (ping/pong p95 under 1 s, zero timeouts, while a reconnect-churn
  attacker and a ping flood run).

Plus the ruling's proxy proofs (non-fin termination with violation
counters, handshake cap 431, masking enforcement 1002), the HTTP
demonstration (all four QR assets byte-identical, QR URL serves the
page), the `copyInstance()` override pin, and a full authenticated
session (hello, approval, welcome, input landing in the slot table,
disconnect, reclaim).

## Two endpoints

- PROXY (public port): the shipped path. Non-fin senders must die on
  the first frame, before the library sees them.
- DIRECT (loopback backend port): bypasses the proxy and proves
  mitigation A independently. If `BoundedDraft.copyInstance()` ever
  regressed to a plain `Draft_6455`, the direct flood would grow
  without bound and fail (a)/(b). The per-connection-copy property is
  proven by behavior, not inspection.

## Prior result (stock 1.6.0)

The same harness shape against stock `Draft_6455` (2026-11-15):
4/5 pass, (a)/(b) FAIL. 3001 frames / 12.3 MB sent, heap +12,533,776
bytes, never terminated; a scale flood held ~523 MB. Upstream report
#1508 confirmed for 1.6.0. The original stock harness is preserved
outside the repo at `~/workspace/wireless-frame-proof/` with its log
at `~/workspace/wireless-frame-proof.log`.

## Running

On a PC with the JDK + Android SDK (the same toolchain as the compile
gate), from the repo root:

```
tools\wireless-frame-proof\run-proof.cmd
```

Exit 0 means every criterion passed. Any failure exits 1 and must
STOP the milestone: do not ship, do not downgrade criteria.

The harness prefers the REAL bundled assets (it walks up from the
working directory for `app/src/main/assets/controller/`) and falls
back to synthetic assets with a printed note when they are not found.
Always run from the repo root so the real assets are proven.

## The Log stub

`stub/android/util/Log.java` is a test-only `android.util.Log`
implementation. The `android.jar` stubs throw when called, so the
harness runs with this printing stub FIRST on the classpath. It covers
exactly the signatures `RamenPartyServer` uses. It is compiled only by
`run-proof.cmd` into `.tools` and must NEVER reach the APK classpath.
