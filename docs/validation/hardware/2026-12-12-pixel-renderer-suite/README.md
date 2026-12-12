# Pixel 10 Pro XL renderer suite

December 12, 2026. RT_2 (`com.ramentime.game`), version `0.1.89-2ef3894e-vkrenderer`, from merge commit `2ef3894e1acdf510727f5ea7818c33aadd92634b`. The installed ARM64 APK matched SHA-256 `4164fecb5d71ea67dd63bae277b24b5119765bf19faa0a9040aa942efdaf0d7c`.

**All 14,510 recorded presentation intervals were below 25 ms.** Direct indexed draws used less Vulkan GPU time than meshlet culling in the tested Market Hall and Golden Chicken fixtures. GLES remains the reference for the comparison.

## Workloads and controls

- Scene 4 is the fixed four-player Market Hall graphics fixture. Scene 8 is the scripted four-player Golden Chicken fight fixture. Both used graphics mode 2 and the graphics-probe overlay.
- The Pixel ran foreground, awake, unplugged, and at thermal status 0. The Android brightness setting stayed at 16. The graphics captures targeted 20 seconds each. The three fight power captures targeted 30 seconds each.
- The graphics runs used GLES, Vulkan direct draws, and Vulkan with meshlet culling. The Hall culling pair was repeated in reverse order. Background audio played during the graphics captures and was paused for all three power captures.
- GLES timings come from the largest p99 across its 120-frame EGL presentation windows. Vulkan timings use the pooled consecutive FIFO presentation intervals, with GPU timestamp samples filtered by the observed submit clock when comparing culling paths.

## Presentation

| Fixture | Run | Present intervals | Present p99 (ms) | Max (ms) | Over 25 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| Market Hall | GLES | 1,190 | 16.810 | 17.253 | 0 |
| Market Hall | Vulkan direct | 1,201 | 16.741 | 16.853 | 0 |
| Market Hall | Vulkan culling | 1,201 | 16.763 | 17.213 | 0 |
| Market Hall | Vulkan direct, repeat | 712 | 16.762 | 16.904 | 0 |
| Market Hall | Vulkan culling, repeat | 1,201 | 16.755 | 16.842 | 0 |
| Golden Chicken | GLES | 1,190 | 17.013 | 17.059 | 0 |
| Golden Chicken | Vulkan direct | 1,200 | 16.749 | 16.995 | 0 |
| Golden Chicken | Vulkan culling | 1,200 | 16.746 | 16.873 | 0 |
| Golden Chicken | GLES, power capture | 1,785 | 16.805 | 16.941 | 0 |
| Golden Chicken | Vulkan direct, power capture | 1,816 | 16.730 | 16.896 | 0 |
| Golden Chicken | Vulkan culling, power capture | 1,814 | 16.738 | 16.920 | 0 |

## Vulkan meshlet culling

Median GPU time uses frames with a 396 MHz submit-clock sample.

| Fixture | Direct indexed draws | Meshlet culling |
| --- | ---: | ---: |
| Market Hall | 1.580 ms | 1.788 ms |
| Market Hall, reverse order | 1.619 ms | 1.697 ms |
| Golden Chicken | 1.623 ms | 1.747 ms |
| Golden Chicken, power capture | 1.630 ms | 1.762 ms |

The repeat direct capture was shorter and had 366 GPU samples at 396 MHz. The culling repeat had 1,203 samples at that clock. The first Hall [direct](screenshots/scene4-vk-direct.png) and [culling](screenshots/scene4-vk-cull.png) screenshots were pixel-identical. The [GLES Hall screenshot](screenshots/scene4-gles.png) differs from both.

## Fight power

These are duration-weighted averages from the Pixel's [Perfetto on-device power rail counters](https://perfetto.dev/docs/data-sources/battery-counters#odpm). `VSYS_PWR_VBATT` covers the whole device. Each arm provides one roughly 30-second capture.

| Renderer | GPU rail `S2S_VDD_GPU` | Battery rail `VSYS_PWR_VBATT` |
| --- | ---: | ---: |
| GLES | 58.432 mW | 1,188.243 mW |
| Vulkan direct | 70.462 mW | 1,481.853 mW |
| Vulkan culling | 71.059 mW | 1,510.041 mW |

GLES drew less power in this configured fixture. GLES rendered at 1869 × 900 and the Vulkan swapchain was 2243 × 1080. The screenshots differ, and the two backends produce different profiling and wireless logging workloads. This comparison is specific to those configurations.

## Work still open

1. Test larger scenes and wider visibility changes to find where the GPU work saved by meshlet culling exceeds the compute and indirect-draw overhead on the PowerVR.
2. Match render resolution, scene details, and profiling overhead before comparing energy per presented frame. Repeat the unplugged runs in alternating order and add a sustained thermal soak.
3. Break down Vulkan render-thread time into geometry preparation, command recording, fence waits, image acquisition, and presentation. Run the foreground GPU step-load ramp separately from these fixed-workload probes.

## Evidence

- [Frame and GPU results](suite-summary.json).
- [Compressed frame logs, backend launch logs, and pre/post device checks](frame-captures.zip).
- [Screenshots for all runs](screenshots/).
- [Power rail CSV](power-rails.csv) and [Perfetto SQL query](power-rails.sql).
- Perfetto traces for [GLES](traces/scene8-gles-power.pftrace), [Vulkan direct](traces/scene8-vk-direct-power.pftrace), and [Vulkan culling](traces/scene8-vk-cull-power.pftrace).
