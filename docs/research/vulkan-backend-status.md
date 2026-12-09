# Vulkan backend: status and open research (2026-12-09)

**Decision (owner, 2026-12-09): OpenGL ES stays the shipping renderer for the Dec 30 playable path.** Vulkan ships in the APK but is opt-in: `adb shell setprop debug.ramen.vulkan_backend 1`, then relaunch. Leaving it unset or `0` uses OpenGL ES.

## What works
- Vulkan draws every game scene on the Pixel 10 Pro XL (PowerVR D-Series DXT-48-1536): the Market hall, the Boss Suite, the Susano fight, and a campaign district with NPCs, trees, shadows and rain. It held 60 fps with no dropped or janky frames on the external HDMI monitor.
- Background and resume keep the same process on Vulkan.
- **Fallbacks:**
  - Vulkan init failure, device lost, or a frame exception switches to OpenGL ES (existing native latch).
  - A driver crash that kills the process within the first 30 s of a Vulkan session makes the next launch of that app version use OpenGL ES (`RenderBackendGuard`). Harness force-stops count as crashes, so clear the record between automated runs: `adb shell run-as com.ramentime.game rm shared_prefs/renderer.xml`.
- **Fixed:** the ring fast paths in `drawRegionalFight` and `drawDomainShow` crashed (SIGSEGV) every Vulkan regional fight (`6466354`).

## Why it is not the default yet
Evidence: `docs/validation/hardware/2026-12-09-vulkan-primary/REPORT.md`.

1. **CPU cost about 2–2.5× OpenGL ES.**
   - Game process: 68% vs 30% of a core in the fight; 50% vs 24% walking.
   - All of the difference is on the render thread (RamenRender 41–79% vs GLThread 11–21%).
   - Native frame submit p50: 13.5 ms vs 2.5 ms. That leaves about 2–3 ms of headroom in a 16.7 ms frame.
   - The scheduler clocks the prime core to about 1.8 GHz, against about 0.75 GHz under OpenGL ES.
   - The GPU is not the limit: about 400 MHz of 1094 MHz on both backends.
2. **Missing surface detail.** Brick courses and stone texture on buildings and plinths render as flat colour under Vulkan (compare `vk-campaign-030s.png` with `gl-campaign-030s.png`).
3. **Wider frame-time tail.** Fight frame interval p95/max was 21.9/33.8 ms under Vulkan, against 17.5/20.9 ms under OpenGL ES.

## Research to do, in order
1. **Profile RamenRender under Vulkan** (simpleperf or Perfetto CPU sampling, Susano fight, about 60 s). Find out whether the 13.5 ms is CPU work or blocking: `vkWaitForFences`, `vkAcquireNextImageKHR`, or `vkQueuePresentKHR` busy-waiting in the driver. Likely suspects:
   - `box()` → `vkBox` submits per box, where OpenGL ES uses an instanced batch (`gpuBoxes`). Since `6466354`, ring draws also go per box under Vulkan (32 boxes per ring).
   - Per-frame descriptor or buffer updates.
   - Fence waits for the previous frame (no frames in flight).
2. **Instanced box path for Vulkan.** A batched equivalent of `GpuBoxes` (one instance buffer and one draw per frame) would remove the per-box cost, and the ring lambdas could use it again.
3. **Grout / brick detail.** Port the range-reduced grout term (`v5_grout_ranged`, R5-08) into the Vulkan lit shader, or find out why it doesn't apply.
4. **Re-run the A/B** with the same harness (`docs/validation/hardware/2026-12-09-vulkan-primary/hwtest.py all 300`). Switch the default only when Vulkan's CPU use is at or below OpenGL ES's and the screenshots match.
