# Display Testing

Status: NOT_STARTED as a display test program. This file is a status
stub written at DM-01. It records the test matrix from the directive
and the reason every entry is currently BLOCKED. A missing device is
never reported as a passing test.

## Test matrix (from the directive)

| Test | Configuration | Objective | Status after DM-01 |
|---|---|---|---|
| DISP-01 | Phone only | Verify baseline | BLOCKED (no new device run; last phone numbers are the 2026-11-07 smoke test, which is callback cadence, not presented FPS) |
| DISP-02 | Connected monitor, windowed | Verify resize and layout | BLOCKED (no monitor) |
| DISP-03 | Connected monitor, maximized | Verify gameplay | BLOCKED (no monitor) |
| DISP-04 | External display disconnect | Verify recovery | BLOCKED (no monitor) |
| DISP-05 | Two DualSense controllers | Verify player identity | BLOCKED (needs monitor plus two controllers) |
| DISP-06 | Phone with wireless casting | Verify streamed gameplay | BLOCKED (no receiver; no casting code) |
| DISP-07 | Casting with game audio | Verify audio sync | BLOCKED (no casting code; no audio capture path) |
| DISP-08 | Casting with weak Wi-Fi | Verify graceful degradation | BLOCKED (no casting code) |
| DISP-09 | Receiver disconnect | Verify cleanup | BLOCKED (no receiver) |
| DISP-10 | Casting during boss fight | Verify performance | BLOCKED (no casting code) |
| DISP-11 | Casting during cinematic | Verify synchronization | BLOCKED (no casting code) |
| DISP-12 | Casting during save | Verify data integrity | BLOCKED (no casting code) |
| DISP-13 | Phone lock during casting | Verify platform lifecycle handling | BLOCKED (no casting code) |
| DISP-14 | Desktop resize during casting | Verify capture resizing | BLOCKED (no casting code) |
| DISP-15 | Long gameplay session | Verify sustained performance | BLOCKED (no sustained session measured on any display) |

## Failure scenarios (from the directive)

Monitor disconnection during combat, receiver loss, Wi-Fi loss, app
backgrounded, capture permission revoked, activity recreated,
controller disconnected during casting. Each has an expected outcome
defined in the directive (local gameplay continues, no corruption, no
unbounded queue growth, no silent casting resume without valid
authorization, only the affected player loses input). None has been
executed; all are BLOCKED for the same reasons as the matrix above.

## Security tests (from the directive)

Unauthorized receiver connection, expired pairing token, reused
token, wrong receiver, receiver disconnection, session cancellation,
network-interface changes, attempted access from an unauthorized
client, malformed signaling messages, oversized incoming messages.
All BLOCKED: no casting session exists to attack yet.

## What DM-01 verified instead

DM-01 verified by code reading that the fixed timestep cannot produce
a catch-up burst after a resize stall, that the projection is
aspect-fair by construction, that the session restore path is
comprehensive (with the live-regional-fight hole, D4), and that the GL
resources are rebuilt on surface creation. Those are code facts, not
test results. They do not mark any DISP test passing.

## Milestones

DM-02 through DM-07 produce the wired-display tests (DISP-01..05).
DM-08 through DM-14 produce the casting tests (DISP-06..14). DM-15
and DM-16 produce the performance and stress results (DISP-15 and the
failure scenarios). This file is filled in with run results, build
commits, APK hashes, and measured values as each milestone lands.
