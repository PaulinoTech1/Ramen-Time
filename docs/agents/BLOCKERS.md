# BLOCKERS.md — Muse / Grok Bot, Ramen Time

**Last updated:** 2026-11-11 ~06:50 EST

## Open

### Work PC unreachable
- **paulinopower1 (100.89.136.8):** SSH fails ("proxy closed during CONNECT", 4 attempts by IP; MagicDNS name timed out during banner exchange). Likely powered off or in deep sleep ~05:00 EST. Cannot wake remotely. This was the preferred emulator/build host (full SDK, staged build, Gradle toolchain). **Impact:** no work-PC builds or emulator. **Workaround:** home PC is the current device host; host tests run on this VM.

### 25-NPC coordinator quiet
- Coordinator `a36c8476` RUNNING but last activity ~1.5 hours ago, raw status `pending_init`. May be inside a long tool call or stuck. No integrated tree yet. **Impact:** Day 4 NPC performance work may be delayed. **Workaround:** monitor; inspect its log and re-dispatch if still quiet.

### Seamless coordinator partial errors
- Coordinator `c6e31e3b` running; 4 of 6 workers errored, 1 running, 1 completed. **Impact:** seamless-world integrated tree may be incomplete. **Workaround:** await the coordinator's final report; re-dispatch failed workers if needed.

### Emulator is generic profile, not Pixel 10 Pro XL
- Home PC emulator (emulator-5554) is model `sdk_gphone16k_x86_64`, SDK 37, ABI x86_64. It is a generic SDK phone profile, not a Pixel 10 Pro XL profile. **Impact:** functional testing only; no Pixel-specific behavior, performance, or thermal validation. **Workaround:** real Pixel on Sundays for performance validation.

### Full regression outcome pending
- Full regression running in background (proc_e4c5d8cfb90f, log `~/workspace/ramen-regression-2026-11-11-0643.log`). Two earlier attempts were interrupted by runtime restarts with no confirmed result. **Impact:** conversation-trap fix push is gated on this result. **Workaround:** log is now in `~/workspace/` (persistent) so it survives restarts.

## Resolved

### Emulator available (2026-11-11 ~06:13 EST)
- Boss has an emulator running on the home PC (emulator-5554). The earlier blocker (work PC unreachable, home PC no SDK for muse-build) is moot: Boss's emulator is already running and accessible via the Temp platform-tools adb on the home PC.

### Home PC SSH (2026-11-11 ~02:42 EST)
- ps5killer joined tailnet (100.73.67.109), SSH verified as muse-build. Setup saga documented in MEMORY.md.

### Pixel unwakeable episode (2026-11-11 06:02 EST)
- Pixel was attached but could not be woken remotely (screen OFF, Dozing, focus NotificationShade; wake sent twice + power once, no effect; game not running). Boss confirmed the real Pixel is on and the emulator is running; re-check at 06:12 EST showed the Pixel connected and Awake. No action needed.
