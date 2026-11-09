# Connected Pixel hardware inventory

Captured 2026-11-09 from the stock phone. **High confidence** for reported
identity and successful API calls; this is not performance acceptance.
Machine-readable selected results: [capabilities](../../config/pixel10proxl_capabilities.json).
Raw reports, screenshots, full identifiers and device logs stay in ignored
`docs/evidence/hw/`.

| Item | Observation | Classification / limit |
|---|---|---|
| Device / SoC | Pixel 10 Pro XL / Tensor G5 | Verified through Android Build and ADB |
| Android | 17, API 37, security patch 2026-10-05 | Verified reported OS |
| Build | `google/mustang/mustang:17/CP3A.261005.005/16271449:user/release-keys` | Verified reported build |
| Kernel | 6.6.127-android15-8-g91d825611104-ab16252310-4k | Verified reported kernel |
| Boot state | verified boot green; flash locked 1; vbmeta locked | Verified reported state; no attestation or firmware audit |
| GPU | PowerVR D-Series DXT-48-1536 MC1 | Verified Vulkan physical-device identity |
| Driver | PowerVR D-Series Vulkan Driver, `25.3@6908880` | Verified driver property; raw version 6908880 is vendor encoded |
| System memory | 15,819,546,624 bytes reported to Android | Verified total, not an app entitlement; LPDDR type unverified |
| Display | 1344 x 2992 and 1080 x 2404, each at 60/120 Hz | Verified Android modes; active mode ID in JSON |
| Current swapchain | 2404 x 1080 | Verified prototype; independent 1920 x 864 offscreen test |
| Storage | Files installed and read on internal storage | Functional file I/O; UFS revision/throughput unknown |

## CPU

All eight CPUs are online. `/proc/cpuinfo` reports ARM implementer 0x41:
CPU0-1 part 0xd80; CPU2-6 part 0xd87; CPU7 part 0xd82. This verifies a
2/5/1 grouping. Model-name mapping to the proposed Cortex variants is not
required by the implementation and is not used to choose thread affinity.

| CPUs | Reported maximum kHz | Capacity |
|---|---:|---:|
| 0-1 | 2,246,000 | 207 |
| 2-4 | 3,052,000 | 824 |
| 5-6 | 3,052,000 | 825 |
| 7 | 3,782,000 | 1024 |

`scaling_cur_freq` snapshots are retained; they are policy/kernel reports,
not measured silicon frequencies. Kernel feature flags and ELF auxiliary
vector advertise FP and ASIMD/NEON. No SIMD optimization has been benchmarked.
Cache sysfs paths were unavailable to this app. Scheduler migration,
per-core utilization and thermal frequency reduction remain unknown.
No affinity, governor, clock or thermal-control changes were made.

## Ordinary-app platform services

PowerManager thermal status and rate-limited headroom calls returned data;
listener events are recorded. Status was NONE (0) around the short tests.
Performance Hint service lookup succeeded, but no hint session or performance
benefit is claimed. Java heap class was 256 MiB. Available RAM was only a
point-in-time snapshot, not a safe streaming/model budget.

## Environment and reproducibility

SDK platform android-37.0, build-tools 36.0.0, NDK 29.0.14206865,
Android Studio JBR, Java source target 17, C++20 with warnings as errors.
Vulkan headers are separately pinned to Khronos 1.4.368; see
[provenance](../../lab/vendor/source.md). Java is used for this small lab to
reuse the installed SDK toolchain without adding a Kotlin/Gradle dependency.

The separate permission-free diagnostic package is `com.ramentime.hw`.
Existing game `com.ramentime.controllers` remains version 0.1.7, code 7,
with unchanged installation/update timestamps in the pre/post check.
The diagnostic has no save access and no Internet permission.

Ambient temperature and case presence are unknown. The phone was charging,
automatic brightness was enabled, brightness setting 6 (not calibrated nits).
No fixed performance mode was requested. These conditions preclude power
or sustained thermal conclusions.

Build and collect with an explicit device selection:

```powershell
powershell -NoProfile -File tools/build-hw.ps1
python tools/hw-probe.py --serial <adb-device-serial>
python tools/hw-report.py
python -m unittest discover -s tests -p hw_test.py
```

Build outputs: `.tools/hw/hw.apk` and `.tools/hw/rt-caps`. The CLI runs as
ADB shell UID 2000; the installed app runs as its ordinary application UID.
Both query the driver. These identities must not be conflated.
Build commands and dependency versions are repeatable; byte-identical signed
APKs across machines have not been established.
