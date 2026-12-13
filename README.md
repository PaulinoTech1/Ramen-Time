# Ramen Time

Current Pixel update: **0.1.7** - counter ordering/input repair. See [counter fixes](docs/counter.md), [graphics](docs/gfx.md) and [repository reconciliation](docs/fixes.md). Older prototype descriptions below are historical.

Tensor G5 hardware lab: a separate diagnostic app and instrumented Vulkan triangle now run on the Pixel. [Measured capabilities and next steps](docs/hardware/progress.md). Ray tracing is excluded. TPU execution and sustained open-world performance remain unverified; this lab does not replace the installed game.

Offline-first native ARM64 Android cooperative RPG set in fictional Worcester, Massachusetts, where every commercial storefront sells ramen. Target: Google Pixel10 Pro XL. Two wired DualSense controllers have owner-confirmed independent movement; four software slots are retained.

The current prototype has a walkable outside/inside Public Market opening, guided four-ajitama single-bowl order, chicken arrival with240 batched decorative eggs, pooled throwable ammunition and three boss phases. Food/hunger, narratives, cats, weather and a small two-area exploration loop are implemented. Indoor environments ignore weather.

The latest development pass adds recorded defeat/victory, a six-sauce shop, independent loadouts for rematches, outcome-triggered saving and a staged ordinary-chicken departure. It is packaged for a later owner playtest; it is not hardware accepted or a complete game. Domain Expansion remains locked.

Join with configured Confirm/Cross. Options continues from the lobby. Left stick moves, right stick aims, R1 throws, R2 charges, Circle dodges, Square collects. After a fight: Square opens the counter; L1 there opens soy sauces. [Progression and exact tuning](docs/progression.md).

## Build

Watch changes on a physical Pixel with the [live preview workflow](docs/pixel-preview.md).

Testing on another PC (just Visual Studio 2022 + one command, `tools\run-host-gate.cmd`): [docs/testing-on-another-pc.md](docs/testing-on-another-pc.md).

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
powershell -File tools/build-controller-diagnostics.ps1 -IncludeNative
cmd /c tests\run-progression.cmd
```

Output: `.tools/diagnostics/controller-diagnostics-debug.apk`, package `com.ramentime.controllers`. Installed toolchain pins: SDK37, build-tools36.0.0, NDK29.0.14206865, Java target17, C++20/OpenGL ES3. Full Gradle/CMake configurations are included, but this restricted session cannot reproduce the historical Gradle passes because of cache permission/offline resolution failures. No compiler check was bypassed. [Build details](docs/build.md).

[Opening flow](docs/opening_sequence.md) | [Architecture](docs/architecture.md) | [Status](docs/development_status.md) | [Handoff](docs/agent_handoff.md) | [Known issues](docs/known_issues.md)

Host native and JVM checks run on the development workstation; they are tests, not a separate desktop game. No accounts/analytics/runtime cloud requirement. Only Android VIBRATE permission. Standard rumble was owner-confirmed earlier; advanced DualSense haptics/adaptive triggers are not established. Original blockout art, not an accurate building reconstruction. The Kuru Kuru name and logo are used with the specific permission of the workers and the owner; this game is a dedication to them. Private game, never sold, never on Google Play.

Source control excludes SDK paths, keys, caches, generated binaries/APKs and private device diagnostics. Bundled music retains its CC0 notices and source/license records in app/src/main/assets/music. No new dependency or runtime permission in this pass.
