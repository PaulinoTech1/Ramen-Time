#pragma once
// ============================================================================
// app/src/main/cpp/renderer_v5/switches_v5.h
// ============================================================================
// Runtime A/B optimization switches following Ramen Time's render_switches.h
// contract: every optimization keeps its legacy fallback and can be toggled
// via `adb shell setprop debug.ramen.<name> 0|1` with zero rebuild.
// ============================================================================

#include "app/src/main/cpp/render_switches.h"

namespace ramen::v5 {

struct RendererV5Switches {
  bool splitStream{true};        // debug.ramen.v5_split_stream (8B+16B vs 60B LitVertex, R5-09)
  bool box3Face{true};           // debug.ramen.v5_box_3face (3-face puller + backface cull, R5-03)
  bool groutRangeReduced{true};  // debug.ramen.v5_grout_ranged (range-reduced grout I(x), R5-08)
  bool shadowCvxBias{true};      // debug.ramen.v5_shadow_cvx (NaN-safe vertex-hoisted CVX, R5-07/08)
  bool shadowNormalOffset{false};// debug.ramen.v5_shadow_normal_offset (0.000% terminator acne, R5-07)
  bool cpuVrsMap{true};          // debug.ramen.v5_cpu_vrs (CPU-stamped 1,827B attachment VRS, R5-05)
  bool dirtyAgeRing{true};       // debug.ramen.v5_dirty_age_ring (out-of-order safe dirty ring, R5-08)
  bool specSphGauss{false};      // debug.ramen.v5_spec_sphgauss (OFF by default per R5-06: native pow wins!)
  bool meshletCull{true};        // debug.ramen.v5_meshlet_cull (compute cull + indirect draws, direct-draw fallback)
  bool vulkanBackend{false};     // debug.ramen.vulkan_backend (0 = GLES, the default; 1 = opt in to Vulkan, still in research: docs/research/vulkan-backend-status.md; chosen once at surface creation)

  static RendererV5Switches loadFromProps() {
    RendererV5Switches s;
    s.splitStream        = ramen::rendererSwitch("v5_split_stream", true);
    s.box3Face           = ramen::rendererSwitch("v5_box_3face", true);
    s.groutRangeReduced  = ramen::rendererSwitch("v5_grout_ranged", true);
    s.shadowCvxBias      = ramen::rendererSwitch("v5_shadow_cvx", true);
    s.shadowNormalOffset = ramen::rendererSwitch("v5_shadow_normal_offset", false);
    s.cpuVrsMap          = ramen::rendererSwitch("v5_cpu_vrs", true);
    s.dirtyAgeRing       = ramen::rendererSwitch("v5_dirty_age_ring", true);
    s.specSphGauss       = ramen::rendererSwitch("v5_spec_sphgauss", false);
    s.meshletCull        = ramen::rendererSwitch("v5_meshlet_cull", true);
    s.vulkanBackend      = ramen::rendererSwitch("vulkan_backend", false);
    return s;
  }
};

} // namespace ramen::v5
