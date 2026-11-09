# Driver and measurement limitations

Classifications describe the current stock firmware/driver, not permanent
silicon limits. Re-run the probe after OTA or driver changes.

| Area | Classification | Consequence |
|---|---|---|
| Pipeline statistics queries | Unsupported by the current driver | Do not rely on query counters for triangles/invocations |
| VK_EXT_memory_budget | Unsupported by the current driver | No driver heap budget/usage claim; use app allocation accounting and process/system pressure |
| GPU bandwidth/utilization counters | Unknown pending investigation | None collected; do not estimate them from frame time |
| Cache sysfs hierarchy | Unknown pending investigation | Unavailable to ordinary app; do not presume root would fix it |
| Validation layer | Unknown pending investigation | No layer enumerated; must package/configure a compatible development layer before claiming validation |
| TPU runtime/model | Unknown pending investigation | Model access gated; initialization and operator placement untested |
| Privileged driver/clock/thermal controls | Inaccessible without privileged access; outside project policy | No root, kernel, bootloader or thermal bypass permitted |
| Ray tracing | Removed from scope by user | No implementation or acceleration claim |

The GPU exposes VRS, local read and merge-feedback queries, but this slice
has not enabled them. A reported bit is not evidence of subpass merging,
bandwidth savings, shader precision quality or performance per watt.

The installed NDK's older header set could not describe all 1.4 features;
the lab uses pinned current Khronos headers. This is a build-time declaration
gap, not a device driver failure.

Earlier ADB CPU sysfs shell collection failed because of command quoting.
It is not evidence of denied CPU access. The app now reads each path directly
and records success/error separately. ADB display size alone showed only the
lower current resolution; Android's supported modes supplied the full panel
mode list. Shell and ordinary-app evidence are kept separate.

No AGI/PowerVR profiler compatibility has been established. No GPU memory
sanitizer, CPU sampling trace, hostile-input campaign or long-duration leak
test ran. No improvement, thermal stability, battery-life or Delta Force
fidelity claim is supported by the triangle smoke tests.
