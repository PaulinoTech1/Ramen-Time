#pragma once
// ============================================================================
// app/src/main/cpp/renderer_v5/vk_renderer_v5.h
// ============================================================================
// Drop-in Vulkan 1.1+ Renderer V5 for Ramen Time (Pixel 10 Pro XL / PowerVR DXT).
// Mirrors ramen::VkGame's lifecycle & gameplay types while integrating every
// hardware-validated Round 1-5 upgrade behind debug.ramen.v5_* runtime switches.
// ============================================================================

#include <android/native_window.h>
#include <cstdint>
#include <memory>
#include <string>

#include "app/src/main/cpp/renderer_v5/switches_v5.h"
#include "gameplay/box_instance.h"
#include "gameplay/camera.h"
#include "gameplay/renderer_v5_types.h"
#include "gameplay/shadow_map.h"
#include "gameplay/visuals.h"

namespace ramen::v5 {

struct VkRendererV5Stats {
  uint32_t subgroupSize{0};
  bool hasAttachVrs{false};
  bool hasImgCompCtrl{false};
  uint32_t vrsTileW{0};
  uint32_t vrsTileH{0};
  uint32_t boxesDrawn{0};
  uint32_t splitVertices{0};
  uint32_t splitIndices{0};
  double vrsReductionFrac{0.0};
  double lastGpuMs{-1.0};
};

class VkRendererV5 {
  struct Impl;
  std::unique_ptr<Impl> p;

 public:
  VkRendererV5();
  ~VkRendererV5();
  VkRendererV5(const VkRendererV5&) = delete;
  VkRendererV5& operator=(const VkRendererV5&) = delete;

  void initialize(ANativeWindow* window);
  void begin(int width, int height);
  void camera(const ramen::CameraFrame& camera, float aspect, float halfHeight, bool indoor);
  void setShadow(const ramen::ShadowMatrix& matrix, bool enabled);
  void setActorPose(float x, float z, float bob, float breath, float fx, float fz,
                    float barHealth = 1.0f, float barCharge = 1.0f, float barRevive = 1.0f);
  void setBossPose(const ramen::BossPose& pose);
  void model(const ramen::Model& model,
             TagSource tagSource = TagSource::StaticWorld,
             bool playerLiving = true,
             bool animeLayout = false,
             int bossPhase = 1);
  void box(const ramen::BoxInstance& b, float yawRad = 0.0f);
  void markDynamicScreenRect(int px0, int py0, int px1, int py1);
  void end();

  std::string deviceName() const;
  RendererV5Switches switches() const;
  VkRendererV5Stats stats() const;
};

} // namespace ramen::v5
