# DEVICE_RESULTS.md — Operation Seven-Day Autonomous Development

Android device evidence. Classify each target as physical or emulator. Do not report emulator measurements as physical Pixel performance.

## Targets

- **Physical Pixel 10 Pro XL (Boss's personal phone):** Serial 58270DLCQ004Q8. Connected via Wi-Fi adb to home PC (ps5killer, 100.73.67.109). Apps: `com.ramentime.controllers` v0.1.26 (Boss's original, home-key signed, untouched, label "Ramen Time"); `com.ramentime.game` v0.1.20 (NPC-detail build, muse-build signed, label RT_2). Sunday playtests are Boss's hand. Do not require it for routine development.
- **Emulator (Pixel 10 Pro XL profile):** BLOCKED. See BLOCKERS.md. No AVD created yet.

## Device evidence

- (No device runs yet this week. Add screenshots, logcat excerpts, and results here.)

## 2026-11-11 ~07:56 EST — Android toolchain verification (home PC)
- Android Studio installed at C:\Program Files\Android\Android Studio (jbr/ present, java.exe verified).
- adb (standalone platform-tools in muse-build Temp) sees both devices: Pixel 58270DLCQ004Q8 (Wi-Fi adb) and emulator-5554.
- Emulator classification (verified earlier): generic sdk_gphone16k_x86_64, SDK 37 (Android 17), x86_64 ABI, NOT a Pixel 10 Pro XL profile. Weekday functional testing only.
- Pixel classification: physical Pixel 10 Pro XL, real device. Sunday playtests are Boss's.
- Gradle build BLOCKED from muse-build account on home PC: SDK lives under C:\Users\PS5Killer\AppData\Local\Android\Sdk, muse-build cannot read PS5Killer's folders (Access denied, same limitation as work PC dalex). Work PC (full SDK, staged build, Gradle) remains the build host when reachable; currently unreachable (powered off / deep sleep).
