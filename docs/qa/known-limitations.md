# Quality Fortress: Known Limitations

What host testing cannot prove, stated plainly so no report over-claims.

- **No device evidence.** No Pixel is attached to this VM, no adb, no APK
  build (no JDK/Android SDK/NDK). All device results are
  BLOCKED_DEVICE_UNAVAILABLE. Android lifecycle, GL context loss, thermal
  throttling, battery, haptics per controller, touch targets, and sustained
  FPS are unmeasured.
- **No presented FPS.** FrameTiming and Profiler measure callback intervals
  and CPU wall scopes. A 60 Hz callback does not prove 60 presented frames.
- **Host sim time is not device time.** PERF-04 host percentiles describe
  this VM's CPU only. They say nothing about Tensor G5 frame pacing.
- **Synthetic fixtures are not reachability.** A test that initializes a
  boss at Stage 5, or grants 14 seals by construction, proves the mechanic
  works from that state. It does not prove a player can reach it. Campaign
  reachability (11 regional bosses) is still open work.
- **Concurrency is sampled, not proven.** Sanitizer runs (ASan/UBSan/TSan)
  are not wired into the host build yet. One clean run does not prove a race
  is absent. The thread-ownership audit in architecture.md is the current
  evidence.
- **Soak coverage is thin.** No 30-minute thermal soak, no 500-cycle
  traversal soak, no extended memory-leak soak has run. profile_bench is a
  short deterministic microbenchmark, not a soak.
- **Accessibility is partial.** Host checks cover text content and the pause
  selection marker. Color-vision simulation, reduced motion on device,
  photosensitivity review, and QTE assistance are unaudited.
- **Folklore notes are staged, not in-game.** The Fourteen Seals research
  briefs live outside the repo until the tree frees; in-game notes must be
  verified against sources before shipping.
