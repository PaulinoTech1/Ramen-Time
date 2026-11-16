# Wireless protocol load harness (Validation P7, host-side)

Sustained-load proof for the shipped Ramen Party wireless stack
(proxy + BoundedDraft + session manager + slot table), driven over
loopback by raw-socket clients. The harness is
`tests/java/WirelessLoadChecks.java`, run by
`tests/run-wireless-checks.cmd` after the protocol/session/proxy/
integration checks. It compiles the `android.util.Log` stub and
`RamenPartyServer` exactly as the Milestone B proof harness does.

## Relation to the 5-point proof

The proof (`tools/wireless-frame-proof/`) covered single attacks and
short bursts: one over-limit frame, one fragmented total, one 3000-
frame flood, 50 sequential non-fin cycles, one malformed sweep, and a
40-ping responsiveness check. It did not cover sustained load or
churn. This harness extends coverage to exactly that; it does not
re-prove the single-attack criteria. Where a behavior is asserted in
both (e.g. non-fin termination codes), the harness asserts it under
concurrency and repetition, which the proof did not.

## What runs where

Everything runs on loopback (127.0.0.1) on the host JVM. No device,
no Wi-Fi, no network beyond loopback. The run environment is the
PS5Killer JVM checks (JBR, pinned jars from the verified `.tools`
cache). Measured numbers below are HOST numbers with the environment
stated; they are never phone/Wi-Fi performance and never latency
claims. The physical portion (12 real phones, real Wi-Fi, hotspot
client cap, input-to-display and RTT p95) remains device-owed and is
tracked in the P10 backlog (`docs/validation/device-backlog.json`).

Two server instances run, sequentially:

- **Server A** (phases 1-5): the shipped stack with the global
  connection limit RAISED (burst 100000, as in the proof harness),
  so the churn phases measure the stack and not the production
  limiter. The production default stays pinned by
  `WirelessSessionChecks` and is asserted on the wire by phase 7.
- **Server B** (phase 7): the shipped stack with PRODUCTION defaults
  (burst 30, 30/min), proving the limiter engages on real
  connections.

## Phases and limits asserted

| Phase | Scenario | Limit / invariant asserted |
|---|---|---|
| 1. Churn | 300 connect/handshake/hello/disconnect cycles via the proxy | Proxy connections drain to 0; no sessions linger; slot table pristine; server live after; handshake count == 300 |
| 2. Proxy cap | 24 held upgrades, then a 25th | 25th gets HTTP 503; cap counter +1 exactly; count drains to 0 on close |
| 3. Flood | 12 approved clients, input as fast as possible for 3 s, with per-client reader threads draining error replies | Distinct slots; per-client applied <= burst 30 + 120/s refill + slack; drops > 0 (limiter engaged); error replies received; stale/duplicate seqs never apply or rewind; heap growth < 2 MB |
| 4. Abuse | 8 concurrent abusive clients (alternating non-fin / unmasked frames) for a fixed 2 s window + an approved control connection pinging every 50 ms | Every cycle terminates (1009 / 1002 / RST); frag/unmasked counter deltas match the observed kind counts exactly; control 0 timeouts, >= 20 pongs, p95 < 1000 ms; heap growth < 2 MB |
| 5. Sweeper | One session pings every 2 s; one goes silent; reclaim after sweep | Pinging session never swept; silent session DISCONNECTED within 20 s with its socket closed (1001/RST); reclaim restores the same slot with a reset sequence |
| 6. Manager churn | 300 seeded mixed ops (hello/approve/input/disconnect/reclaim/sweep) under a fake clock, + a 4-thread concurrent smoke run | No double-assigned slot; allocator reservations match bound sessions; slot connected flags match session states; ordering probe (5,3,4,5,6 applies 5,6 only); freed slots reusable (fill 12, release, refill 12); endParty clears everything |
| 7. Production limiter | 40 rapid direct backend connections on server B | Burst stays open, the rest rejected (bound admits refill at 30/min); rejected counter matches exactly |

Limits asserted, with sources: proxy cap 24 (`WirelessProxy.
MAX_CONNECTIONS`); per-connection input 120/s sustained, burst 30
(`WirelessSessionManager.INPUT_RATE_PER_SEC` / `INPUT_BURST`); global
connections 30/min sustained, burst 30 (`GLOBAL_CONNECT_PER_MIN`);
4 KB frame/message caps (`RamenPartyServer.MAX_FRAME_SIZE` /
`MAX_MESSAGE_BYTES`, `BoundedDraft`); idle timeout 10 s, pending
expiry 60 s, reclaim window 120 s (`IDLE_TIMEOUT_MS` /
`PENDING_EXPIRY_MS` / `RECLAIM_WINDOW_MS`); 12-slot cap
(`Assignments.LIMIT`); termination codes 1009 (fragmentation /
too-big), 1002 (protocol / unmasked), 1008 (policy / rate-limited),
1001 (going away / swept).

## Measured results (PS5Killer host run)

Run 2026-11-15, PS5Killer, JBR 25.0.4, Windows 11, 24 CPUs,
loopback only, base 4cf99287 + this harness. All five wireless check
classes green (121 + 196 + 197 + 77 + 3470 checks). Numbers vary
slightly run to run; the churn rate measured 468-540/sec and the
flood applied rate 1454-1474/sec across the iteration runs.

- Churn: 300 cycles in 582 ms, 515.5 cycles/sec; proxy drained to 0,
  no sessions lingered, all 12 slots pristine, handshake count +300.
- Proxy cap: 24 held, 25th rejected with HTTP 503, cap counter +1.
- Flood: 12 clients, 3.06 s: 240,194 offered, 5,240 applied
  (1,474.0/sec), 234,954 dropped, 234,954 error replies received;
  per-client applied within burst 30 + 120/s refill + slack; stale
  re-sends applied nothing and rewound nothing; heap +363,720 bytes.
- Abuse: 5,919 cycles in 2 s (8 threads): 2,959 closed 1009, 2,960
  closed 1002, 0 RST, 0 unterminated; counters matched the observed
  kind counts exactly; control 39 pongs, 0 timeouts, p95 1 ms;
  heap +69,536 bytes.
- Sweeper: silent session swept to DISCONNECTED with its socket
  closed within 20 s; pinging session stayed ACTIVE throughout;
  reclaim restored the same slot with a reset sequence.
- Manager churn: 300 seeded mixed ops, invariants held every step
  (no double-assigned slot, allocator == bound sessions, slot flags
  match states); 4 sessions denied-full, 20 reclaims; ordering probe
  applied exactly seqs 5 and 6; 12-slot fill/release/refill clean.
- Production limiter: 30 stayed open, 10 rejected, counter == 10
  (connect loop 33 ms, no refill token involved).
- Heap: +1,702,784 bytes total across the whole run (bound 4 MB).

## What this does NOT prove

- Nothing about real phones, real Wi-Fi, or the hotspot: signal,
  interference, client isolation, and the hotspot client cap are
  environmental and device-owed.
- Nothing about latency: loopback ping RTTs are not input-to-display
  latency and not Wi-Fi RTT. The p95 bound in phase 4 is a
  responsiveness smoke bound (the server answers under attack), not
  a latency target.
- Nothing about the 5-point proof's single-attack criteria beyond
  what is restated above; the proof harness remains the acceptance
  gate for those.
- Nothing about GameActivity wiring: the slot table is written and
  read by the harness only; Milestone D wires it into `publish()`.
  Until then the game plays identically with the wireless code
  present.
- Nothing about the known crash-audit candidate
  (`ConcurrentModificationException` in `RamenPartyServer.
  connectionFor()` on host Approve/Reject/Remove taps): the harness
  phases are sequential, so approvals never race connection churn,
  and the candidate is neither reproduced nor fixed here. It remains
  a Boss decision (fix-now vs logcat-first); see
  `~/workspace/ramen-party-crash-audit.md` on the coordinator
  machine and the DECISIONS.md entry for the audit.

## How to run

```cmd
tests\run-wireless-checks.cmd
```

Exit 0 with `WirelessLoadChecks: N checks passed` plus `LOAD-MEASURE`
lines. Any failure throws `AssertionError` with the phase and the
violated invariant. The harness takes under 3 minutes; the sweeper
phase accounts for most of it (wall-clock idle timeout).
