# Display Performance

Status: NOT_STARTED as a display measurement program. This file is a
status stub written at DM-01. It records the measurement limits the
audit found; it contains no display performance claim, because no
display performance measurement exists.

## What DM-01 established

- No presented-frame, GPU-time, or thermal backend exists anywhere.
  `gameplay/profiler.h` reports GPU rendering, thermal, and TPU as
  UNAVAILABLE, and they are never filled with fabricated zeros.
  Memory is JVM used heap only, not RSS, native, or GPU.
- `FrameTiming.java` measures callback intervals and JNI submission
  spans in bounded 600-element windows. Its class doc states it is
  not GPU completion or display-present timing.
- The 30 FPS sustained target is unverified on every display. The
  only device numbers are the 2026-11-07 smoke test: 10 retained
  600-callback windows, callback 59.97-60.01 Hz, callback interval p50
  16.6-16.7 ms, JNI submission p50 about 15.2 ms. Those are callback
  cadence and submission wall time, not presented FPS, and they say
  nothing about a monitor or a receiver.
- Rendering is direct at the surface size (`glViewport` plus aspect)
  by default. The internal render-resolution knob now exists (D10):
  `gameplay/display_scaling.h` (Performance 720p, Balanced 1080p,
  Automatic = Balanced) with an FBO present pass that runs only when
  the target is smaller than the window and fails closed to direct
  rendering. Host-tested (`tests/display_scaling_tests.cpp`, 13
  checks). On the Pixel surface Balanced is a no-op; Performance
  renders at 1731x720. No device frame-time measurement exists yet.
- Host microbenchmarks (Ryzen 9 5900X, Windows) exist in
  `docs/performance.md` and are state-only measurements, not Android
  game throughput or FPS. They cannot establish a Pixel advantage.

## What measurement requires

- Per display scenario: build commit, APK hash, device model,
  Android version, display mode, window dimensions, render
  resolution, display refresh rate, render target, player count,
  controller count, stream enabled, encoder, stream resolution,
  stream bitrate, network type, frame time P50/P95/P99, memory usage,
  thermal status, stream dropped frames, measured latency.
- Record UNAVAILABLE when a metric cannot be measured. Never report
  rendering callback frequency as presented FPS.
- Benchmark scenarios: market exploration, Golden Chicken Phase 2 and
  Phase 3, a regional boss, a four-player encounter, rain,
  Technocopia, world map, cinematic sequence.
- Casting must not make the local game unusable. Overload behavior is
  defined in the directive (reduce bitrate, then resolution, then
  capture frequency, notify the player, offer to stop casting) and is
  implemented in DM-15, not asserted here.

## Milestones

DM-06 adds the render-scale knob. DM-15 profiles wired output and
wireless streaming independently, on the device, per scenario. This
file is filled in with measured numbers only after DM-15 runs. Until
then, every entry is UNAVAILABLE or BLOCKED.
