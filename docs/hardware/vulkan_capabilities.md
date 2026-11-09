# Pixel Vulkan capabilities and first geometry test

Ordinary-app query: loader **1.4.0**, physical device **1.4.317**.
Vendor ID 0x1010, device ID 1896223250. Device/driver UUIDs and pipeline cache
UUID are collected in the private raw report. **High confidence** in this
driver's reported values and the exercised paths, not in untested extensions.

| Feature | Classification | Evidence |
|---|---|---|
| Vulkan render pass, shader pipeline, triangle draw | Verified and functional | Offscreen center/corner pixel check and onscreen screenshot |
| GPU timestamp queries | Verified and functional | 64-bit results, 26.041666 ns timestamp period |
| FIFO presentation | Verified and functional | 300 submissions, no suboptimal event in final smoke run |
| VK_GOOGLE_display_timing | Verified and functional | 298 actual presentation records |
| FP16 / shader int8 | Advertised but not tested | Vulkan 1.2 feature query |
| Descriptor indexing / buffer device address / indirect count | Advertised but not tested | Promoted Vulkan 1.2 fields |
| Timeline semaphores | Advertised but not tested | Vulkan 1.2 query; prototype uses binary semaphores/fences |
| Dynamic rendering / synchronization2 | Advertised but not tested | Vulkan 1.3 query |
| Dynamic rendering local read | Advertised but not tested | Vulkan 1.4 feature query |
| Pipeline/primitive/attachment fragment shading rate | Advertised but not tested | KHR feature query; no VRS render path enabled |
| EXT subpass merge feedback | Advertised but not tested | Feature true; no merged render passes demonstrated |
| ASTC 4x4 / 6x6 / 8x8 | Advertised but not tested | Optimal-tiling sampled-image format bit set; no texture uploaded yet |
| Lazily allocated memory | Advertised but not tested | Memory type has DEVICE_LOCAL + LAZILY_ALLOCATED |
| Sparse binding / multi-draw indirect | Advertised but not tested | Core feature query |
| Pipeline statistics query | Unsupported by the current driver | Core feature false |
| EXT memory budget | Unsupported by the current driver | Extension absent; do not fabricate heap budgets |

Ray tracing is excluded by the user's revised scope. No RT path, fallback
ray marcher or RT benchmark is required or enabled in this slice.

The probe reports all base and Vulkan 1.1/1.2/1.3/1.4 boolean fields applicable
to this device. The Vulkan11 aggregate query structure is used only on API
1.2+, where that aggregate is available. It enumerates 161 device extensions
and tests 298 named format enums; 186 have nonzero reported format flags.
The raw report preserves limits, memory types and queue properties.
The JSON includes per-field classifications and supported format records.

Examples of reported limits: maximum 2D image dimension 32768; compute shared
memory 32768 bytes; workgroup invocation limit 1024; workgroup axes
1024/1024/64; maximum bound descriptor sets 32. UINT32_MAX descriptor or
allocation limits are raw API limits, not a recommendation to allocate that
many resources. The two device-local heaps share the phone's memory system;
they are not dedicated VRAM or additive app memory entitlements.

Promotion matters: an extension string is not required for promoted core
functionality. Feature bits must still be queried and enabled when creating
the logical device. See [Khronos feature queries](https://docs.vulkan.org/spec/latest/chapters/features.html)
and [core version support](https://docs.vulkan.org/guide/latest/versions.html).

## Measured smoke results, not optimization gains

Final source capture 2026-11-09 10:03 UTC. Shaders are compiled to SPIR-V offline
and validated with `spirv-val`; pipeline creation occurs before frame samples.
The offscreen test renders 120 frames at 1920 x 864 into RGBA8, clear/store,
one render in flight, then verifies center color and black corner.
The first ten GPU samples are marked warmup and excluded from summaries.

| Metric | Offscreen draw | Onscreen draw |
|---|---:|---:|
| GPU samples after warmup | 110 | 290 |
| Median timestamp span ms | 0.403 | 0.825 |
| P95 ms | 0.826 | 1.085 |
| P99 ms | 1.439 | 1.217 |
| Maximum ms | 1.568 | 1.765 |

Onscreen timestamps can include waiting at the acquire semaphore before the
color-output stage. They are not isolated shader execution times. The GPU
and presentation interval metrics must not be summed.

Final onscreen test: 2404 x 1080, requested 60 Hz, FIFO, five driver-returned
swapchain images, one render in flight, 300 submissions. Presentation
statistics use 297 consecutive-ID intervals from 298 returned records:

| Presentation metric | Value |
|---|---:|
| Average FPS | 59.99 |
| Median interval ms | 16.668 |
| P95 ms | 16.935 |
| P99 ms | 17.278 |
| Maximum ms | 17.466 |
| 1% low FPS | 57.66 |
| Intervals above 25 ms | 0% |

P95/P99 use nearest rank. 1% low is 1000 divided by the mean of the slowest
ceil(1%) intervals. Missing IDs are excluded and counted separately; none
occurred. Final presentation records may be unavailable before teardown.
The first development run had a 33.35 ms interval; the final run does not
erase that observation. There is no controlled A/B improvement claim.

Confidence: **High** that triangle rendering and timestamp/presentation
collection work on this build; **Low** that this predicts gameplay or
sustained performance. No 5/15/30/60-minute representative Vulkan test,
energy measurement, bandwidth counter or GPU utilization measurement was run.
Thermal status 0 over five seconds is not proof of thermal stability.

## Limitations and observed corrections

The initial onscreen image was rotated because it used the current surface
pre-transform without transforming geometry. The correctness prototype now
requests identity where supported, with compositor orientation handling.
A future pre-rotation optimization needs its own visual and timing checks.
The final screenshot was inspected and the image is consistently oriented.

Surface loss cancels/aborts this bounded test; reopen the lab to recreate.
This is a diagnostic prototype, not a production resize/recovery renderer.
No Vulkan validation layers are exposed to the app (`instance_layers=[]`);
runtime validation was **not run**. Native compilation and SPIR-V validation
do not substitute for Vulkan validation or memory sanitizers.

Background cancellation was exercised on the final build: Home stopped the
loop after 76 submissions rather than completing 300. The laboratory process
was then force-stopped. This is one lifecycle case, not exhaustive recovery
or a native memory leak test.
