# BLOCKERS.md — Operation Seven-Day Autonomous Development

Obstacles and tested workarounds. Update when a blocker is resolved or a new one appears.

## Open

### 25-NPC coordinator quiet (possible Level 1/2)
- Coordinator `a36c8476` RUNNING but last activity ~1.5 hours ago, raw status `pending_init`. May be inside a long tool call or stuck. No integrated tree yet. Monitor; if still quiet, inspect its log and re-dispatch if needed.

### Pixel keep-alive cron (informational)
- Pixel is Boss's personal phone. Keep-alive cron runs every 15 min (taps, wakes, verifies timeout). Must be removed at 8 AM EST or when Boss returns, and screen_off_timeout restored to 1800000. Do not require the Pixel for routine development.

## Resolved

### Emulator available (2026-11-11 ~06:13 EST)
- Boss has an emulator running on the home PC (emulator-5554). Model `sdk_gphone16k_x86_64` (generic x86_64 SDK phone, NOT a Pixel 10 Pro XL profile), SDK 37 (Android 17), ABI x86_64. Usable for weekday functional testing (dialog, navigation, UI). Game is ARM64, so it runs via translation on x86_64. Not a Pixel 10 Pro XL profile, so do not report emulator results as Pixel-specific. The work PC is still unreachable; the home PC emulator is the weekday test target.
- Original blocker (work PC unreachable, home PC no SDK for muse-build) is moot: Boss's emulator is already running and accessible via the Temp platform-tools adb on the home PC.

### Home PC SSH (2026-11-11 ~02:42 EST)
- ps5killer joined tailnet (100.73.67.109), SSH verified as muse-build. Setup saga documented in MEMORY.md (wedged Windows Update, MSI route, dual OpenSSH 9.5/10.4, manual firewall rule, UTF-16 authorized_keys, muse-build ownership, .PS5KILLER profile path).

### Conversation-trap fix build OOM (2026-11-11)
- Parallel cmake build OOM-killed on this VM (6 GB). Workaround: `-j 2` for targeted builds. Full build-and-test.sh is the gate (190/190, checksum 2629; re-baselined from 2626 on 2026-11-13, Boss-approved).
