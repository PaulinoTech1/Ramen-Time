# Pixel Hardware Test & Performance Report (2026-12-15)

- **Device**: `Pixel_10_Pro_XL` (`mustang`, Android 17, `user/release-keys`)
- **Renderer**: `PowerVR D-Series DXT-48-1536`
- **Tested packages**:
  - Initial installed build: `com.ramentime.game` `0.1.113-party-scenes` (`versionCode=113`)
  - Patched & installed build: `com.ramentime.game` `0.1.114-party-scenes` (`versionCode=114`)

## 1. Findings

1. **Ramen Party `SecurityException` on `0.1.113-party-scenes`**:
   - Starting **Ramen Party** (`ControllerActivity` → **Extras & Arcade** → **RAMEN PARTY** → **Start Party**, then granting `ACCESS_LOCAL_NETWORK`) crashed in `RamenPartyService.onStartCommand` (`RamenPartyService.java:60-61`) because `FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE` on `targetSdk=37` requires a prerequisite permission such as `CHANGE_NETWORK_STATE` or `CHANGE_WIFI_STATE`.
   - Added `<uses-permission android:name="android.permission.CHANGE_NETWORK_STATE"/>` to `app/src/main/AndroidManifest.xml`, built `:app:assembleDebug`, and installed `0.1.114-party-scenes`.
2. **Emulated controller path limits on non-rooted Pixel**:
   - `/dev/uhid` is `crw-rw---- 1 uhid uhid` (not accessible from `adb` shell) and `adb shell input keyevent` injects virtual keyboard events that `Controllers` ignores.
   - Host check `tests\run-virtual-gamepad.cmd` failed to compile (16 errors: missing `PadLabels` and `HapticPatterns` in its `javac` source list).
3. **Boss Suite UI overlap observation**:
   - On the Boss Suite loadout screen, the bottom touch bar (`Left`, `Up`, `Down`, `Right`, `Pick Up Eggs`, `Interact`, `Dodge / Back`, ...) overlaps the bottom lines (`Start fight` and the control hint line).

## 2. Heavy Scene Performance (30s Active Continue-Game Run)

Workload: `Continue game` in `Worcester Public Market` with `RAIN 100%` / `Ground wetness 100%`, NPCs, counter/menu transitions, movement, and scooter/interact actions (`bossState=2`, `players=1`).

### `RamenPerf` (3 × 600-frame windows)
| Window | `callbackHz` | `callback_ms` (p50 / p95 / p99 / max) | `JNI_submission_ms` (p50 / p95 / p99) | `java_pre_ms` p50 | `java_post_ms` p50 | `alloc_bytes_per_frame` | `gc_count` |
|---|---|---|---|---|---|---|---|
| 1 | 59.81 | 16.649 / 17.670 / 25.075 / 48.005 | 1.884 / 5.850 / 16.895 | 0.044 | 0.087 | unsampled | unsampled |
| 2 | 59.98 | 16.677 / 17.383 / 18.649 / 27.885 | 1.865 / 3.160 / 5.151 | 0.036 | 0.080 | 15531 | 1 |
| 3 | 59.89 | 16.668 / 17.587 / 20.083 / 32.345 | 1.439 / 2.759 / 5.067 | 0.035 | 0.075 | 9059 | 1 |

### Android Frame Stats (`dumpsys gfxinfo com.ramentime.game`)
- `Total frames rendered: 1549`
- `Janky frames: 6 (0.39%)`
- Frame percentiles: `50th: 6ms`, `90th: 8ms`, `95th: 8ms`, `99th: 11ms`

### Memory & Thermals
- `dumpsys meminfo com.ramentime.game`: `TOTAL PSS: 224,053 KB` (`RSS: 363,716 KB`) → `TOTAL PSS: 243,294 KB` (`RSS: 384,212 KB`)
- `dumpsys thermalservice`: `VIRTUAL-SKIN` `31.59°C` → `31.95°C` (`mStatus=0`), `BIG` CPU `40.0°C` → `41.0°C` (`mStatus=0`)
- Zero `AndroidRuntime:E` or `libc:F` crashes during gameplay and Boss Suite runs.
