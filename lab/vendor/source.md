# Vulkan header provenance

Upstream: https://github.com/KhronosGroup/Vulkan-Headers

Commit: `88487f687f3100ebe1d3559a8a34d971ee85b977` (Vulkan-Docs 1.4.368).

Only the core, platform, Android and required video headers are vendored.
The installed NDK r29 headers lack the Vulkan 1.4 query structures needed
for the connected driver. Headers provide declarations, not GPU features.
All production device capabilities must still be queried at runtime.

These files retain their original copyright and dual Apache-2.0 OR MIT
SPDX notices. This copy is distributed under the MIT option; full text
is in [MIT.txt](MIT.txt). `LICENSE.md` is the upstream licensing summary.

`tools/gen-vk.py` regenerates named feature, limit and format probe fields.
