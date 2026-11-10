# Main into the Pixel codebase

## Scope and preservation

Prepared on home PC `PS5KILLER`. The original checkout at `C:\Users\PS5Killer\StudioProjects\Ramen time` is preserved, including its uncommitted work. The merge checkout is `.tools/merge-pixel` beneath that directory. Backup branch `backup/pixel-before-main-261109`, commit `b93ea7f`, preserves the source before merging.

Merge parents are Pixel `cfbe49fd4f710867744b6373e0eeb62936e5cda4` and main `10db7c0fcc95c662f564a78d1af42d588d391b82`. Read `merge-cfbe49fd.md` before merging. Main already contains all non-lab Pixel work; this is a real history merge, not a renderer replay. The automatic merge matched main outside `lab/`, so its prior hand resolutions were retained. Git transport was unavailable; the authenticated GitHub connection supplied commit/tree/blob objects, verified against their Git hashes. The reconstructed local repository passed `git fsck`.

The entire `lab/` directory is excluded, including vendor remnants already present on main. Two tracked Python bytecode files from main are also excluded; source scripts remain. No source or history was discarded from the original checkout or the backup branch.

## Build corrections

Main's `:app` still declared `com.ramentime.game`, version 1. The build now uses the installed game's `com.ramentime.controllers` identity, code 14 / version `0.1.14`; diagnostic build declarations are aligned. Debug signing requires an explicitly supplied **existing** key, using `RAMEN_DEBUG_KEYSTORE` or `-PramenDebugKeystore=...`. Missing configuration/key fails rather than generating a replacement.

The default CMake/Ninja Gradle attempt was cancelled after stalling in the compiler probe under this restricted Windows session. An explicit `-PramenDirectNative=true` fallback runs the existing pinned NDK compilation script as Gradle's `buildPixelNative` prerequisite. It compiles the merged `native.cpp` and headers with C++20, O2, warnings as errors, stack protection, GLES/EGL, RELRO/NOW and 16 KiB segment alignment. Gradle then assembles and signs the actual APK. The ordinary CMake path remains the default and requires rechecking outside the restricted session.

Reproduce the successful Android build from the merge checkout with the Android SDK/JBR configured and the existing key supplied:

```powershell
$env:RAMEN_DEBUG_KEYSTORE = '<existing Pixel debug keystore>'
.\gradlew.bat :app:assembleDebug -PramenDirectNative=true --offline --no-daemon
```

The build used an existing Gradle 9.6.0 distribution and a workspace copy of cached dependencies. No dependency download, paid service, trial, new signing key, installation, uninstallation, storage clearing or GitHub write occurred.

## Verified artifact

- `:app:assembleDebug -PramenDirectNative=true`: BUILD SUCCESSFUL.
- APK: `app/build/outputs/apk/debug/app-debug.apk`; review copy: original checkout's `artifacts/rt-main-0.1.14.apk`.
- SHA-256: `0a6f83d38218a6bd55d043dc565cc76680eeac9c5cdda18864e9915d19115c35`.
- Package `com.ramentime.controllers`, version code 14 / name 0.1.14.
- Signing certificate SHA-256 `ebe76e91ca99647793f663b253658de7399541daeba5191f3013d5a0a963732a`, matching v0.1.13's original signer.
- 188 GameActivity JNI declarations found in the packaged ARM64 library.
- APK signature, 16 KiB ZIP alignment, and two exact uncompressed music assets passed verification.
- Required GLES resources, `setGraphicsMode` / `renderFallback`, 14 regional boss definitions, Fourteen Seals integration/campaign tests, cooking/customer/debate/restaurant/festival/competition/late-night systems and Geno's full title/boast-correction canon are present.

Java/Kotlin/SDK tools emitted deprecation and JVM native-access warnings; these were not suppressed. Physical gameplay, save migration on the phone, rendering correctness and performance remain untested for this merged APK because installation was explicitly withheld.

## Host gate

`bash tools/build-and-test.sh --clean` could not start: Git Bash failed to create its signal pipe (Win32 error 5); WSL access was also denied. The full clean Windows CMake/CTest equivalent uses Visual Studio 2022, x64 Release, UTF-8 and C++ exception semantics, with single-process MSBuild because parallel workers also stalled in the restricted session. No tests were removed or relaxed.

Final host result: **141/141 CTest suites passed, zero failed; `HOST_BENCH_CHECKSUM=2576`; Windows equivalent: ALL GREEN.** This is Windows host evidence, not a claim that the Bash command ran or that the merged game has been verified on the Pixel.

Raw local logs are kept outside source in `.tools/merge-input` in the original checkout: `host-final.log`, `android.log` (failed default attempt), `android-direct.log` (successful fallback), and `jni.json`.

The Windows equivalent, from a Visual Studio x64 developer shell with CMake on PATH:

```powershell
cmake -S . -B build-host -G "Visual Studio 17 2022" -A x64 "-DCMAKE_CXX_FLAGS=/utf-8 /EHsc"
cmake --build build-host --config Release --parallel 1 -- /nr:false
ctest --test-dir build-host -C Release -j4 --output-on-failure
.\build-host\Release\profile_bench.exe
```
