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
- **Correction (P3 audit, 2026-11-15):** the 2026-11-11 emulator above was Boss's own session, not a muse-build AVD. The P3 read-only audit (see `docs/validation/emulator-automation.md`) found NO muse-build AVD on either PC, NO emulator package on the home PC's muse-build SDK, and a working emulator 37.2.13.0 + API 37 x86_64 image + usable WHPX in the work PC's dalex SDK. P3 creates a dedicated QA AVD (`ramen_qa_api37`) under muse-build's own AVD home; the old `sdk_gphone16k_x86_64` session is not reused.
- **Amendment (P3 demo, 2026-11-15):** the API 37 image above is the playstore (user) build and CANNOT authorize adb headless, so the `ramen_qa_api37` AVD is a dead end. The working QA AVD is `ramen_qa_api36` on the installed `google_apis` API 36 userdebug image (muse-build SDK); the smoke demo passed 9/9 phases on it. The game does NOT run via ARM translation on this emulator: GameActivity cannot load its arm64-only native library on x86_64, so Tier 2 proves launcher/lifecycle only. See `docs/validation/emulator-automation.md`.

### Home PC SSH (2026-11-11 ~02:42 EST)
- ps5killer joined tailnet (100.73.67.109), SSH verified as muse-build. Setup saga documented in MEMORY.md (wedged Windows Update, MSI route, dual OpenSSH 9.5/10.4, manual firewall rule, UTF-16 authorized_keys, muse-build ownership, .PS5KILLER profile path).

### Conversation-trap fix build OOM (2026-11-11)
- Parallel cmake build OOM-killed on this VM (6 GB). Workaround: `-j 2` for targeted builds. Full build-and-test.sh is the gate (190/190, checksum 2629; re-baselined from 2626 on 2026-11-13, Boss-approved).
