// ============================================================================
// app/src/main/cpp/renderer_v5/vk_renderer_v5.cpp
// ============================================================================
// Production Vulkan 1.1+ Renderer V5 implementation for Ramen Time.
// Compiles cleanly under Ramen Time's strict Android NDK r29 flags:
//   --target=aarch64-linux-android29 -std=c++20 -O2 -Wall -Wextra -Werror
// ============================================================================

#include "app/src/main/cpp/renderer_v5/vk_renderer_v5.h"
#include "app/src/main/cpp/vk_pipeline_cache.h"
#include "v5_spv.h"

#include <android/log.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_android.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cinttypes>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <unordered_map>
#include <unistd.h>
#include <utility>
#include <vector>

#include "gameplay/procedural_textures.h"

namespace ramen::v5 {
namespace {

std::atomic<uint32_t> nextProfileSwapchainId{1};
constexpr uint32_t kMinMeshletsForIndirectDraw = 4;

template <typename T>
T vkInit(VkStructureType st) {
  T v{};
  v.sType = st;
  return v;
}

void vkCheck(VkResult r, const char* op) {
  if (r != VK_SUCCESS) {
    throw std::runtime_error(std::string("VkRendererV5 ") + op + " failed: VkResult=" + std::to_string(r));
  }
}

uint32_t findMemoryType(const VkPhysicalDeviceMemoryProperties& mp, uint32_t bits,
                        VkMemoryPropertyFlags req) {
  for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
    if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & req) == req) return i;
  }
  if (req & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT)
    return findMemoryType(mp, bits, req & ~VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT);
  throw std::runtime_error("VkRendererV5: no matching Vulkan memory type");
}

struct alignas(16) FrameUboGpu {
  float cam[4]{};            // panX, panZ, tiltY, tiltZ
  float projection[4]{};     // offsetY, invHalfW, invHalfH, invDepthDiv
  float boundsMin[4]{};      // xyz, w = indoor
  float boundsExt[4]{};      // xyz, w = shadowOn
  float actorPose[4]{};      // x, z, bob, breath
  float actorFacingBar[4]{}; // fx, fz, shadowNormalOffset, shadowMode
  float bars[4]{1.f, 1.f, 1.f, 0.f}; // health, charge, revive, shadowPass
  float bossA[4]{};
  float bossB[4]{};
  float bossC[4]{};
  float bossFlame[6][4]{};
  float shadowMatrix[16]{};
  float biasParams[4]{ramen::kShadowBiasBase, ramen::kShadowBiasSlope,
                      ramen::kShadowBiasTanCap, ramen::kShadowFloor};
  uint32_t dynShadowMask[4]{0u, 0u, 0u, 0u};
  float clipRot[4]{1.0f, 0.0f, 0.0f, 1.0f}; // logical->framebuffer clip rotation
};

struct alignas(16) BoxPushGpu {
  float cam[4]{};
  float projection[4]{};
  float viewDir[4]{};
  float shadowMatrix[16]{};
  float clipRot[4]{1.0f, 0.0f, 0.0f, 1.0f};
};

struct DrawBatch {
  uint32_t firstIndex{};
  uint32_t indexCount{};
  int32_t vertexOffset{};
  FrameUboGpu ubo{};
  bool resident{false}; // Batch B: indices/vertices live in the resident buffers
  uint32_t slot{0xFFFFFFFFu}; // Batch E: resident slot for meshlet culling
  uint32_t meshletFirst{0}, meshletCount{0}; // Batch E: slice in the meshlet SSBO
};

struct ResidentSlot {
  uint64_t revision{0};
  uint32_t vOff{0}, iOff{0}, vCount{0}, iCount{0};
  Aabb3 bounds{};
  bool valid{false};
  std::vector<MeshletDesc> meshlets{}; // Batch E: local-space cull records
};

struct CullPushGpu {
  float frustumMinMaxXZ[4]{};
  float orthoViewDir[4]{};
};
static_assert(sizeof(CullPushGpu) == 32);
struct ContactPushGpu {
  float cam[4]{};
  float projection[4]{};
  float clipRot[4]{1.0f, 0.0f, 0.0f, 1.0f};
};

} // namespace

struct VkRendererV5::Impl {
  // Batch D arena sizing: resident districts + R1 hall layers + NPC
  // slots + boss share this arena; 262k verts forced per-frame
  // fallback under sustained residency. 512k verts / 1M indices
  // (~14 MB mapped) keeps the resident set resident; overflow still
  // fails closed to per-frame model() draws.
  static constexpr uint32_t kMaxVerts = 524288u;
  static constexpr uint32_t kMaxIndices = 1048576u;
  static constexpr uint32_t kMaxBoxes = 4096u;
  static constexpr uint32_t kMaxUboSlots = 1024u;
  static constexpr uint32_t kMaxDrawBatches = kMaxUboSlots / 2;
  static constexpr uint32_t kShadowRes = static_cast<uint32_t>(ramen::kShadowMapSize);

  RendererV5Switches sw{};
  VkRendererV5Stats st{};

  ANativeWindow* window{};
  VkInstance instance{};
  VkPhysicalDevice physical{};
  VkDevice device{};
  VkSurfaceKHR surface{};
  VkQueue queue{};
  uint32_t queueFamily{};

  VkPhysicalDeviceProperties props{};
  VkPhysicalDeviceSubgroupProperties sgProps = vkInit<VkPhysicalDeviceSubgroupProperties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES);
  VkPhysicalDeviceFragmentShadingRatePropertiesKHR vrsProps = vkInit<VkPhysicalDeviceFragmentShadingRatePropertiesKHR>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_PROPERTIES_KHR);
  VkPhysicalDeviceMemoryProperties memProps{};
  bool hasVrs{false};
  bool hasAttachVrs{false};
  bool hasImgCompCtrl{false};
  PFN_vkCmdSetFragmentShadingRateKHR pfnSetVrs{};

  VkSwapchainKHR swapchain{};
  VkExtent2D extent{};
  VkExtent2D logicalExtent{}; // window size in logical orientation (VRS resample)
  float clipRot[4]{1.0f, 0.0f, 0.0f, 1.0f};
  uint32_t lastReqW{0}, lastReqH{0};
  VkFormat surfaceFormat{VK_FORMAT_R8G8B8A8_UNORM};
  std::vector<VkImage> swapImages;
  std::vector<VkImageView> swapViews;
  std::vector<VkFramebuffer> swapFbs;
  std::vector<VkSemaphore> renderDone;
  VkSemaphore imageAvail{};
  VkFence inFlight{};
  uint32_t acquiredIndex{0};
  bool frameActive{false};

  VkCommandPool cmdPool{};
  VkCommandBuffer cmd{};
  VkQueryPool qPool{};
  uint32_t timestampBits{};
  PFN_vkGetPastPresentationTimingGOOGLE getPastPresentationTiming{};
  uint32_t profileSwapchainId{};
  uint32_t nextProfileFrameId{1};
  bool profilingFrame{};
  bool clockProbeAttempted{};
  int gpuClockFd{-1};
  struct ProfileFrame {
    uint32_t id{};
    uint64_t submitClockHz{};
    VkResult presentResult{VK_NOT_READY};
    uint32_t cullGroups{};
    uint32_t dynamicPacks{};
    double dynamicPackMs{};
  } pendingProfile;
  uint32_t dynamicPacks{};
  double dynamicPackMs{};

  VkRenderPass shadowPass{};
  VkRenderPass mainPass{};
  VkFramebuffer shadowFb{};
  // Batch E: upscale scene target + VRS attachment + meshlet cull + contact blend
  VkRenderPass scenePass{};
  VkImage sceneImg{}; VkDeviceMemory sceneMem{}; VkImageView sceneView{};
  VkFramebuffer sceneFb{};
  VkExtent2D renderExtent{};
  int upscaleMode{0};
  bool swapchainDirty{false};
  bool deviceLost{false};
  VkImage vrsImg{}; VkDeviceMemory vrsMem{}; VkImageView vrsView{};
  VkExtent2D vrsExtent{}; VkExtent2D vrsTexel{16, 16};
  VkBuffer vrsStageBuf{}; VkDeviceMemory vrsStageMem{}; uint8_t* vrsStageMap{};
  bool vrsActive{false};
  PFN_vkCreateRenderPass2KHR pfnCreateRenderPass2{};
  PFN_vkCmdDrawIndexedIndirectCountKHR pfnDrawIndirectCount{};
  static constexpr uint32_t kMaxMeshlets = 16384u;
  // Each draw can add one partially filled group.
  static constexpr uint32_t kMaxCullGroups = kMaxMeshlets / kMeshletCullGroupSize + kMaxDrawBatches;
  VkBuffer meshletBuf{}, cullGroupBuf{}, colorCmdBuf{}, counterBuf{};
  VkDeviceMemory meshletMem{}, cullGroupMem{}, colorCmdMem{}, counterMem{};
  MeshletDesc* meshletMap{};
  MeshletCullGroup* cullGroupMap{};
  uint32_t* counterMap{};
  VkDescriptorSetLayout meshletDsl{}; VkDescriptorSet meshletSet{};
  VkPipelineLayout meshletLayout{}; VkPipeline meshletPipe{};
  bool meshletReady{false};
  bool multiDrawIndirect{false};
  uint32_t meshletDispatches{0};
  static constexpr uint32_t kMaxContactVerts = 8192u;
  VkBuffer contactBuf{}; VkDeviceMemory contactMem{}; ContactDiscVert* contactMap{};
  VkPipelineLayout contactLayout{}; VkPipeline contactPipe{};
  std::vector<ContactDiscVert> contactVerts;

  // Transient lazily-allocated main depth + D16 shadow map + 1x1 fallback textures
  VkImage mainDepth{}, shadowImg{}, whiteImg{};
  VkDeviceMemory mainDepthMem{}, shadowMem{}, whiteMem{};
  VkImageView mainDepthView{}, shadowView{}, whiteView{};
  // Batch B atlas/logo (bindings 1/2; whiteImg until uploaded)
  VkImage atlasImg{}, logoImg{};
  VkDeviceMemory atlasMem{}, logoMem{};
  VkImageView atlasView{}, logoView{};
  bool hasAtlas{false}, hasLogo{false};
  VkSampler linearSampler{}, nearestSampler{};

  // Unified host-visible coherent buffers for split-stream + 3-face boxes + UBO ring
  VkBuffer posBuf{}, attrBuf{}, idxBuf{}, boxBuf{}, uboBuf{};
  VkDeviceMemory posMem{}, attrMem{}, idxMem{}, boxMem{}, uboMem{};
  PosVertex8* posMap{};
  AttrVertex16* attrMap{};
  uint16_t* idxMap{};
  BoxRecordPre32* boxMap{};
  uint8_t* uboMap{};
  uint32_t uboStride{256u};
  // Batch B resident arena: packed once per (slot, revision), drawn by range
  VkBuffer resPosBuf{}, resAttrBuf{}, resIdxBuf{};
  VkDeviceMemory resPosMem{}, resAttrMem{}, resIdxMem{};
  PosVertex8* resPosMap{};
  AttrVertex16* resAttrMap{};
  uint16_t* resIdxMap{};
  uint32_t resVertCursor{0}, resIdxCursor{0};
  std::unordered_map<uint32_t, ResidentSlot> residentSlots;
  uint32_t residentUploads{0}, residentResets{0}, contactShadowCount{0};

  VkDescriptorPool descPool{};
  VkDescriptorSetLayout litDsl{}, boxDsl{};
  VkDescriptorSet litSet{}, boxSet{};
  VkPipelineLayout litLayout{}, boxLayout{};
  static constexpr const char* kPipelineCachePath = "/data/data/com.ramentime.game/cache/vk_v5_pipeline.cache";
  VkPipelineCache pipelineCache{};
  VkPipeline litColorPipe{}, litShadowPipe{}, boxColorPipe{}, boxShadowPipe{};

  // Per-frame state
  FrameUboGpu curUbo{};
  ramen::CameraFrame curCam{};
  float curAspect{1.0f}, curHalf{6.4f};
  bool curIndoor{false}, curShadowOn{false};
  uint32_t vertCursor{0}, idxCursor{0}, boxCursor{0};
  std::vector<DrawBatch> batches;
  AgeTrackedDirtyTileRing dirtyRing{};
  VrsTileMap vrsMap{};
  DynamicShadowMask64 dynMask{};

  ~Impl() { release(); }

  void createBuf(VkDeviceSize sz, VkBufferUsageFlags usage, VkBuffer& b, VkDeviceMemory& m, void** mapped) {
    VkBufferCreateInfo ci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, nullptr, 0, sz, usage,
                          VK_SHARING_MODE_EXCLUSIVE, 0, nullptr};
    vkCheck(vkCreateBuffer(device, &ci, nullptr, &b), "vkCreateBuffer");
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(device, b, &req);
    const VkMemoryPropertyFlags memoryFlags = mapped
        ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    const uint32_t mt = findMemoryType(memProps, req.memoryTypeBits, memoryFlags);
    VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, req.size, mt};
    vkCheck(vkAllocateMemory(device, &mai, nullptr, &m), "vkAllocateMemory");
    vkCheck(vkBindBufferMemory(device, b, m, 0), "vkBindBufferMemory");
    if (mapped) vkCheck(vkMapMemory(device, m, 0, sz, 0, mapped), "vkMapMemory");
  }

  void createImg(uint32_t w, uint32_t h, VkFormat fmt, VkImageUsageFlags usage,
                 VkMemoryPropertyFlags memFlags, VkImageAspectFlags aspect,
                 VkImage& img, VkDeviceMemory& mem, VkImageView& view,
                 uint32_t mipLevels = 1) {
    VkImageCompressionControlEXT compCtrl{VK_STRUCTURE_TYPE_IMAGE_COMPRESSION_CONTROL_EXT, nullptr,
                                          VK_IMAGE_COMPRESSION_DEFAULT_EXT, 0, nullptr};
    VkImageCreateInfo ci = vkInit<VkImageCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
    if (hasImgCompCtrl && (aspect & VK_IMAGE_ASPECT_COLOR_BIT) &&
        !(usage & VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR)) ci.pNext = &compCtrl;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = fmt;
    ci.extent = {w, h, 1};
    ci.mipLevels = mipLevels;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = usage;
    vkCheck(vkCreateImage(device, &ci, nullptr, &img), "vkCreateImage");
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(device, img, &req);
    const uint32_t mt = findMemoryType(memProps, req.memoryTypeBits, memFlags);
    VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, req.size, mt};
    vkCheck(vkAllocateMemory(device, &mai, nullptr, &mem), "vkAllocateImageMemory");
    vkCheck(vkBindImageMemory(device, img, mem, 0), "vkBindImageMemory");
    VkImageViewCreateInfo vci = vkInit<VkImageViewCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
    vci.image = img;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = fmt;
    vci.subresourceRange = {aspect, 0, mipLevels, 0, 1};
    vkCheck(vkCreateImageView(device, &vci, nullptr, &view), "vkCreateImageView");
  }

  VkShaderModule makeMod(const uint32_t* words, size_t count) const {
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, nullptr, 0,
                                count * sizeof(uint32_t), words};
    VkShaderModule m{};
    vkCheck(vkCreateShaderModule(device, &ci, nullptr, &m), "vkCreateShaderModule");
    return m;
  }

  void readProfileFrame() {
    if (!pendingProfile.id) return;
    st.lastGpuMs = -1.0;
    uint64_t ticks[2]{};
    if (qPool && vkGetQueryPoolResults(device, qPool, 0, 2, sizeof(ticks), ticks,
                                      sizeof(ticks[0]), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
      // Unsigned subtraction handles 64-bit wrap. Mask shorter counters.
      uint64_t elapsed = ticks[1] - ticks[0];
      if (timestampBits < 64) elapsed &= (uint64_t{1} << timestampBits) - 1;
      if (elapsed) st.lastGpuMs = static_cast<double>(elapsed) * props.limits.timestampPeriod / 1e6;
    }
    __android_log_print(ANDROID_LOG_INFO, "RamenVkFrame",
                        "event=gpu swapchain=%u frame=%u gpu_ms=%.6f submit_clock_hz=%" PRIu64
                        " present_result=%d cull_groups=%u dynamic_packs=%u dynamic_pack_ms=%.6f",
                        profileSwapchainId, pendingProfile.id, st.lastGpuMs,
                        pendingProfile.submitClockHz, int(pendingProfile.presentResult), pendingProfile.cullGroups,
                        pendingProfile.dynamicPacks, pendingProfile.dynamicPackMs);
    pendingProfile = {};
  }

  void readPresentationTimes() {
    if (!getPastPresentationTiming || !swapchain || !profileSwapchainId) return;
    std::array<VkPastPresentationTimingGOOGLE, 64> times{};
    uint32_t count = static_cast<uint32_t>(times.size());
    const VkResult r = getPastPresentationTiming(device, swapchain, &count, times.data());
    if (r != VK_SUCCESS && r != VK_INCOMPLETE) return;
    for (uint32_t i = 0; i < count; ++i) {
      const auto& time = times[i];
      if (!time.presentID || !time.actualPresentTime) continue;
      __android_log_print(ANDROID_LOG_INFO, "RamenVkFrame",
                          "event=present swapchain=%u frame=%u actual_present_ns=%" PRIu64,
                          profileSwapchainId, time.presentID, time.actualPresentTime);
    }
  }

  uint64_t sampleGpuClock() const {
    if (gpuClockFd < 0) return 0;
    char value[32]{};
    if (pread(gpuClockFd, value, sizeof(value) - 1, 0) <= 0) return 0;
    return std::strtoull(value, nullptr, 10);
  }

  void releaseSwapchain() {
    if (!device) return;
    for (auto fb : swapFbs) if (fb) vkDestroyFramebuffer(device, fb, nullptr);
    swapFbs.clear();
    for (auto v : swapViews) if (v) vkDestroyImageView(device, v, nullptr);
    swapViews.clear();
    for (auto s : renderDone) if (s) vkDestroySemaphore(device, s, nullptr);
    renderDone.clear();
    if (sceneFb) vkDestroyFramebuffer(device, sceneFb, nullptr); sceneFb = {};
    if (sceneView) vkDestroyImageView(device, sceneView, nullptr); sceneView = {};
    if (sceneImg) vkDestroyImage(device, sceneImg, nullptr); sceneImg = {};
    if (sceneMem) vkFreeMemory(device, sceneMem, nullptr); sceneMem = {};
    if (vrsView) vkDestroyImageView(device, vrsView, nullptr); vrsView = {};
    if (vrsImg) vkDestroyImage(device, vrsImg, nullptr); vrsImg = {};
    if (vrsMem) vkFreeMemory(device, vrsMem, nullptr); vrsMem = {};
    if (vrsStageBuf) vkDestroyBuffer(device, vrsStageBuf, nullptr); vrsStageBuf = {};
    if (vrsStageMem) vkFreeMemory(device, vrsStageMem, nullptr); vrsStageMem = {}; vrsStageMap = {};
    if (mainDepthView) vkDestroyImageView(device, mainDepthView, nullptr); mainDepthView = {};
    if (mainDepth) vkDestroyImage(device, mainDepth, nullptr); mainDepth = {};
    if (mainDepthMem) vkFreeMemory(device, mainDepthMem, nullptr); mainDepthMem = {};
    if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr); swapchain = {};
    swapImages.clear();
    profileSwapchainId = 0;
    nextProfileFrameId = 1;
  }

  void release() {
    if (gpuClockFd >= 0) { close(gpuClockFd); gpuClockFd = -1; }
    if (device) {
      vkDeviceWaitIdle(device);
      releaseSwapchain();
      auto killPipe = [&](VkPipeline& p) { if (p) vkDestroyPipeline(device, p, nullptr); p = {}; };
      killPipe(litColorPipe); killPipe(litShadowPipe); killPipe(boxColorPipe); killPipe(boxShadowPipe);
      killPipe(meshletPipe); killPipe(contactPipe);
      if (meshletLayout) vkDestroyPipelineLayout(device, meshletLayout, nullptr); meshletLayout = {};
      if (contactLayout) vkDestroyPipelineLayout(device, contactLayout, nullptr); contactLayout = {};
      if (meshletDsl) vkDestroyDescriptorSetLayout(device, meshletDsl, nullptr); meshletDsl = {};
      if (scenePass) vkDestroyRenderPass(device, scenePass, nullptr); scenePass = {};
      if (litLayout) vkDestroyPipelineLayout(device, litLayout, nullptr); litLayout = {};
      if (boxLayout) vkDestroyPipelineLayout(device, boxLayout, nullptr); boxLayout = {};
      if (descPool) vkDestroyDescriptorPool(device, descPool, nullptr); descPool = {};
      if (litDsl) vkDestroyDescriptorSetLayout(device, litDsl, nullptr); litDsl = {};
      if (boxDsl) vkDestroyDescriptorSetLayout(device, boxDsl, nullptr); boxDsl = {};
      if (shadowFb) vkDestroyFramebuffer(device, shadowFb, nullptr); shadowFb = {};
      if (shadowPass) vkDestroyRenderPass(device, shadowPass, nullptr); shadowPass = {};
      if (mainPass) vkDestroyRenderPass(device, mainPass, nullptr); mainPass = {};
      if (linearSampler) vkDestroySampler(device, linearSampler, nullptr); linearSampler = {};
      if (nearestSampler) vkDestroySampler(device, nearestSampler, nullptr); nearestSampler = {};
      auto killImg = [&](VkImage& i, VkDeviceMemory& m, VkImageView& v) {
        if (v) vkDestroyImageView(device, v, nullptr); v = {};
        if (i) vkDestroyImage(device, i, nullptr); i = {};
        if (m) vkFreeMemory(device, m, nullptr); m = {};
      };
      killImg(shadowImg, shadowMem, shadowView);
      killImg(whiteImg, whiteMem, whiteView);
      killImg(atlasImg, atlasMem, atlasView);
      killImg(logoImg, logoMem, logoView);
      auto killBuf = [&](VkBuffer& b, VkDeviceMemory& m) {
        if (b) vkDestroyBuffer(device, b, nullptr); b = {};
        if (m) vkFreeMemory(device, m, nullptr); m = {};
      };
      killBuf(posBuf, posMem); killBuf(attrBuf, attrMem); killBuf(idxBuf, idxMem);
      killBuf(boxBuf, boxMem); killBuf(uboBuf, uboMem);
      killBuf(resPosBuf, resPosMem); killBuf(resAttrBuf, resAttrMem); killBuf(resIdxBuf, resIdxMem);
      killBuf(meshletBuf, meshletMem); killBuf(cullGroupBuf, cullGroupMem);
      killBuf(colorCmdBuf, colorCmdMem);
      killBuf(counterBuf, counterMem); killBuf(contactBuf, contactMem);
      killBuf(vrsStageBuf, vrsStageMem);
      if (qPool) vkDestroyQueryPool(device, qPool, nullptr); qPool = {};
      if (cmdPool) vkDestroyCommandPool(device, cmdPool, nullptr); cmdPool = {};
      if (imageAvail) vkDestroySemaphore(device, imageAvail, nullptr); imageAvail = {};
      if (inFlight) vkDestroyFence(device, inFlight, nullptr); inFlight = {};
      ramen::saveAndDestroyPipelineCache(device, pipelineCache, kPipelineCachePath);
      vkDestroyDevice(device, nullptr); device = {};
    }
    if (surface) vkDestroySurfaceKHR(instance, surface, nullptr); surface = {};
    if (instance) vkDestroyInstance(instance, nullptr); instance = {};
    if (window) ANativeWindow_release(window); window = {};
  }

  // Batch B: staging upload into binding 1 (atlas) or 2 (logo). One-time
  // command on the graphics queue, waited idle; uploads happen at init or
  // surface-created, never mid-frame. Returns false on any failure and
  // leaves the previous texture (or white fallback) bound.
  bool uploadTexture(const uint8_t* rgba, int w, int h, bool logo) {
    if (!device || !rgba || w < 1 || h < 1 || w > 4096 || h > 4096) return false;
    if (logo && (w > 1024 || h > 1024 || (w & (w - 1)) != 0 || (h & (h - 1)) != 0)) return false;
    VkBuffer stageBuf{}; VkDeviceMemory stageMem{}; void* stageMap{};
    VkImage img{}; VkDeviceMemory mem{}; VkImageView view{};
    VkCommandBuffer up{};
    try {
      const VkDeviceSize bytes = static_cast<VkDeviceSize>(w) * static_cast<VkDeviceSize>(h) * 4u;
      createBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, stageBuf, stageMem, &stageMap);
      std::memcpy(stageMap, rgba, static_cast<size_t>(bytes));
      // Batch E: full mip chain when the format supports blit generation;
      // single level otherwise (fail-closed, same sampled result).
      VkFormatProperties fmtProps{};
      vkGetPhysicalDeviceFormatProperties(physical, VK_FORMAT_R8G8B8A8_UNORM, &fmtProps);
      const bool canBlit = (fmtProps.optimalTilingFeatures &
                            (VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT |
                             VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) ==
                           (VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT |
                            VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
      const uint32_t mips = canBlit ? mipLevelsFor(w, h) : 1u;
      createImg(static_cast<uint32_t>(w), static_cast<uint32_t>(h), VK_FORMAT_R8G8B8A8_UNORM,
                VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                    (mips > 1 ? static_cast<VkImageUsageFlags>(VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                              : VkImageUsageFlags{0}),
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_IMAGE_ASPECT_COLOR_BIT, img, mem, view, mips);
      VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr,
                                       cmdPool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
      vkCheck(vkAllocateCommandBuffers(device, &cbai, &up), "allocUploadCmd");
      VkCommandBufferBeginInfo bi = vkInit<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
      bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
      vkCheck(vkBeginCommandBuffer(up, &bi), "beginUploadCmd");
      auto barrier = [&](VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dst,
                         VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage) {
        VkImageMemoryBarrier b = vkInit<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
        b.oldLayout = from; b.newLayout = to;
        b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, 0, 1};
        b.srcAccessMask = src; b.dstAccessMask = dst;
        vkCmdPipelineBarrier(up, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &b);
      };
      barrier(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
              VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
      VkBufferImageCopy region{};
      region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
      region.imageExtent = {static_cast<uint32_t>(w), static_cast<uint32_t>(h), 1};
      vkCmdCopyBufferToImage(up, stageBuf, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
      if (mips > 1) {
        // Generate the chain level by level (linear blit, matching the
        // sampler), then transition every level to shader-read.
        int32_t mw = w, mh = h;
        for (uint32_t lvl = 1; lvl < mips; ++lvl) {
          VkImageMemoryBarrier b = vkInit<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
          b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
          b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
          b.image = img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, lvl - 1, 1, 0, 1};
          b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
          vkCmdPipelineBarrier(up, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                               0, 0, nullptr, 0, nullptr, 1, &b);
          const int32_t nw = std::max(1, mw / 2), nh = std::max(1, mh / 2);
          VkImageBlit blit{};
          blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, lvl - 1, 0, 1};
          blit.srcOffsets[1] = {mw, mh, 1};
          blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, lvl, 0, 1};
          blit.dstOffsets[1] = {nw, nh, 1};
          vkCmdBlitImage(up, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
          mw = nw; mh = nh;
        }
        VkImageMemoryBarrier b = vkInit<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
        b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mips - 1, 0, 1};
        b.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(up, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                             0, 0, nullptr, 0, nullptr, 1, &b);
        b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, mips - 1, 1, 0, 1};
        b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(up, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                             0, 0, nullptr, 0, nullptr, 1, &b);
      } else {
        barrier(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
      }
      vkCheck(vkEndCommandBuffer(up), "endUploadCmd");
      VkSubmitInfo si = vkInit<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
      si.commandBufferCount = 1; si.pCommandBuffers = &up;
      vkCheck(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE), "submitUpload");
      vkCheck(vkQueueWaitIdle(queue), "uploadWaitIdle");
    } catch (...) {
      if (up) vkFreeCommandBuffers(device, cmdPool, 1, &up);
      if (view) vkDestroyImageView(device, view, nullptr);
      if (img) vkDestroyImage(device, img, nullptr);
      if (mem) vkFreeMemory(device, mem, nullptr);
      if (stageBuf) vkDestroyBuffer(device, stageBuf, nullptr);
      if (stageMem) vkFreeMemory(device, stageMem, nullptr);
      return false;
    }
    vkFreeCommandBuffers(device, cmdPool, 1, &up);
    vkDestroyBuffer(device, stageBuf, nullptr);
    vkFreeMemory(device, stageMem, nullptr);
    // Swap in the new texture (queue is idle, so destroying the old is safe).
    VkImage& oldImg = logo ? logoImg : atlasImg;
    VkDeviceMemory& oldMem = logo ? logoMem : atlasMem;
    VkImageView& oldView = logo ? logoView : atlasView;
    if (oldView) vkDestroyImageView(device, oldView, nullptr);
    if (oldImg) vkDestroyImage(device, oldImg, nullptr);
    if (oldMem) vkFreeMemory(device, oldMem, nullptr);
    oldImg = img; oldMem = mem; oldView = view;
    VkDescriptorImageInfo info{linearSampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, litSet,
                               logo ? 2u : 1u, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                               &info, nullptr, nullptr};
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    return true;
  }

  void createSwapchain(uint32_t reqW, uint32_t reqH) {
    vkCheck(vkDeviceWaitIdle(device), "swapchain waitIdle");
    readProfileFrame();
    readPresentationTimes();
    releaseSwapchain();
    VkSurfaceCapabilitiesKHR caps{};
    vkCheck(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps), "surfaceCaps");
    extent = (caps.currentExtent.width != UINT32_MAX) ? caps.currentExtent : VkExtent2D{reqW, reqH};
    // Surface pre-transform (device defect 2026-12-04): claiming the
    // surface rotation as pre-applied while rendering upright logical
    // content presented the scene rotated 90 degrees. Choose IDENTITY
    // when the extent already matches the logical window (compositor
    // rotates like GLES); when the fixed extent is the swapped logical
    // size the swapchain lives in natural orientation, so keep the
    // surface transform and rotate clip coordinates by its inverse.
    const SurfaceTransformChoice tfChoice = chooseSurfaceTransform(
        caps.supportedTransforms, caps.currentTransform,
        caps.currentExtent.width != UINT32_MAX, caps.currentExtent.width,
        caps.currentExtent.height, reqW, reqH);
    clipRot[0] = tfChoice.clipRotation.m00; clipRot[1] = tfChoice.clipRotation.m01;
    clipRot[2] = tfChoice.clipRotation.m10; clipRot[3] = tfChoice.clipRotation.m11;
    logicalExtent = tfChoice.naturalExtent ? VkExtent2D{extent.height, extent.width} : extent;
    __android_log_print(ANDROID_LOG_INFO, "RamenV5",
                        "swapchain req=%ux%u capsExtent=%ux%u extent=%ux%u currentTransform=%u supported=%u preTransform=%u natural=%d",
                        reqW, reqH, caps.currentExtent.width, caps.currentExtent.height,
                        extent.width, extent.height, caps.currentTransform,
                        caps.supportedTransforms, tfChoice.preTransform, int(tfChoice.naturalExtent));
    uint32_t imgCount = std::max(3u, caps.minImageCount);
    if (caps.maxImageCount > 0) imgCount = std::min(imgCount, caps.maxImageCount);

    VkSwapchainCreateInfoKHR sci = vkInit<VkSwapchainCreateInfoKHR>(VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR);
    sci.surface = surface;
    sci.minImageCount = imgCount;
    sci.imageFormat = surfaceFormat;
    sci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    sci.imageExtent = extent;
    sci.imageArrayLayers = 1;
    const bool blitSupported = (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) != 0;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                     (blitSupported ? static_cast<VkImageUsageFlags>(VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                                    : VkImageUsageFlags{0});
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform = static_cast<VkSurfaceTransformFlagBitsKHR>(tfChoice.preTransform);
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sci.clipped = VK_TRUE;
    vkCheck(vkCreateSwapchainKHR(device, &sci, nullptr, &swapchain), "vkCreateSwapchainKHR");

    uint32_t n = 0;
    vkCheck(vkGetSwapchainImagesKHR(device, swapchain, &n, nullptr), "getSwapImagesN");
    swapImages.resize(n);
    vkCheck(vkGetSwapchainImagesKHR(device, swapchain, &n, swapImages.data()), "getSwapImages");

    // Batch E upscale: GpuOnly renders at half resolution into the scene
    // target and blits linear to the swapchain (the GLES base filter).
    // Off and GpuPlusModel render native: Vulkan has no model backend,
    // matching GLES internalSize with backendReady=false.
    const bool upscale = upscaleMode == 1 && blitSupported;
    renderExtent = upscale ? VkExtent2D{std::max(1u, (extent.width + 1u) / 2u),
                                        std::max(1u, (extent.height + 1u) / 2u)}
                           : extent;
    st.upscaleActive = upscale;

    // Transient lazily-allocated main depth (0 DRAM bandwidth on PowerVR TBDR!)
    createImg(renderExtent.width, renderExtent.height, VK_FORMAT_D16_UNORM,
              VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT,
              VK_IMAGE_ASPECT_DEPTH_BIT, mainDepth, mainDepthMem, mainDepthView);

    if (vrsActive) {
      vrsExtent = {(renderExtent.width + vrsTexel.width - 1u) / vrsTexel.width,
                   (renderExtent.height + vrsTexel.height - 1u) / vrsTexel.height};
      createImg(vrsExtent.width, vrsExtent.height, VK_FORMAT_R8_UINT,
                VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_IMAGE_ASPECT_COLOR_BIT, vrsImg, vrsMem, vrsView);
      createBuf(static_cast<VkDeviceSize>(vrsExtent.width) * vrsExtent.height,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT, vrsStageBuf, vrsStageMem,
                reinterpret_cast<void**>(&vrsStageMap));
    }

    if (upscale) {
      createImg(renderExtent.width, renderExtent.height, surfaceFormat,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
                sceneImg, sceneMem, sceneView);
      VkImageView atts[3] = {sceneView, mainDepthView, vrsView};
      VkFramebufferCreateInfo fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, nullptr, 0, scenePass,
                                   vrsActive ? 3u : 2u, atts, renderExtent.width, renderExtent.height, 1};
      vkCheck(vkCreateFramebuffer(device, &fbci, nullptr, &sceneFb), "sceneFb");
    }

    swapViews.resize(n);
    swapFbs.resize(n);
    renderDone.resize(n);
    for (uint32_t i = 0; i < n; ++i) {
      VkImageViewCreateInfo vci = vkInit<VkImageViewCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
      vci.image = swapImages[i];
      vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
      vci.format = surfaceFormat;
      vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      vkCheck(vkCreateImageView(device, &vci, nullptr, &swapViews[i]), "swapView");
      VkImageView atts[3] = {swapViews[i], mainDepthView, vrsView};
      VkFramebufferCreateInfo fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, nullptr, 0, mainPass,
                                   vrsActive ? 3u : 2u, atts, renderExtent.width, renderExtent.height, 1};
      vkCheck(vkCreateFramebuffer(device, &fbci, nullptr, &swapFbs[i]), "swapFb");
      VkSemaphoreCreateInfo smci = vkInit<VkSemaphoreCreateInfo>(VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO);
      vkCheck(vkCreateSemaphore(device, &smci, nullptr, &renderDone[i]), "renderDoneSem");
    }
    swapchainDirty = false;
    dirtyRing.reset();
  }

  void initDevice(ANativeWindow* w) {
    sw = RendererV5Switches::loadFromProps();
    window = w;
    ANativeWindow_acquire(window);

    const char* instExts[2] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO, nullptr, "RamenTimeV5", 1, "RamenV5", 1, VK_API_VERSION_1_1};
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, nullptr, 0, &ai, 0, nullptr, 2, instExts};
    vkCheck(vkCreateInstance(&ici, nullptr, &instance), "vkCreateInstance");

    VkAndroidSurfaceCreateInfoKHR asci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR, nullptr, 0, window};
    vkCheck(vkCreateAndroidSurfaceKHR(instance, &asci, nullptr, &surface), "vkCreateAndroidSurfaceKHR");

    uint32_t nGpu = 0;
    vkCheck(vkEnumeratePhysicalDevices(instance, &nGpu, nullptr), "enumPhysN");
    std::vector<VkPhysicalDevice> gpus(nGpu);
    vkCheck(vkEnumeratePhysicalDevices(instance, &nGpu, gpus.data()), "enumPhys");
    physical = gpus[0];

    uint32_t ec = 0;
    vkCheck(vkEnumerateDeviceExtensionProperties(physical, nullptr, &ec, nullptr), "enumExtsN");
    std::vector<VkExtensionProperties> exts(ec);
    vkCheck(vkEnumerateDeviceExtensionProperties(physical, nullptr, &ec, exts.data()), "enumExts");
    bool hasRenderPass2 = false, hasIndirectCount = false, hasDisplayTiming = false;
    for (const auto& e : exts) {
      if (std::strcmp(e.extensionName, VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME) == 0) hasVrs = true;
      if (std::strcmp(e.extensionName, VK_EXT_IMAGE_COMPRESSION_CONTROL_EXTENSION_NAME) == 0) hasImgCompCtrl = true;
      if (std::strcmp(e.extensionName, VK_KHR_CREATE_RENDERPASS_2_EXTENSION_NAME) == 0) hasRenderPass2 = true;
      if (std::strcmp(e.extensionName, VK_KHR_DRAW_INDIRECT_COUNT_EXTENSION_NAME) == 0) hasIndirectCount = true;
      if (std::strcmp(e.extensionName, VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME) == 0) hasDisplayTiming = true;
    }

    VkPhysicalDeviceProperties2 p2 = vkInit<VkPhysicalDeviceProperties2>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2);
    p2.pNext = &sgProps;
    if (hasVrs) sgProps.pNext = &vrsProps;
    vkGetPhysicalDeviceProperties2(physical, &p2);
    props = p2.properties;
    vkGetPhysicalDeviceMemoryProperties(physical, &memProps);

    VkPhysicalDeviceFeatures2 f2 = vkInit<VkPhysicalDeviceFeatures2>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2);
    VkPhysicalDeviceFragmentShadingRateFeaturesKHR vrsQ = vkInit<VkPhysicalDeviceFragmentShadingRateFeaturesKHR>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR);
    VkPhysicalDeviceImageCompressionControlFeaturesEXT compQ = vkInit<VkPhysicalDeviceImageCompressionControlFeaturesEXT>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_FEATURES_EXT);
    void** tail = &f2.pNext;
    if (hasVrs) { *tail = &vrsQ; tail = &vrsQ.pNext; }
    if (hasImgCompCtrl) { *tail = &compQ; tail = &compQ.pNext; }
    vkGetPhysicalDeviceFeatures2(physical, &f2);
    hasAttachVrs = hasVrs && (vrsQ.attachmentFragmentShadingRate == VK_TRUE);
    if (hasImgCompCtrl && !compQ.imageCompressionControl) hasImgCompCtrl = false;

    st.subgroupSize = sgProps.subgroupSize;
    st.hasAttachVrs = hasAttachVrs;
    st.hasImgCompCtrl = hasImgCompCtrl;
    st.vrsTileW = vrsProps.minFragmentShadingRateAttachmentTexelSize.width;
    st.vrsTileH = vrsProps.minFragmentShadingRateAttachmentTexelSize.height;

    uint32_t qc = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &qc, nullptr);
    std::vector<VkQueueFamilyProperties> qfs(qc);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &qc, qfs.data());
    for (uint32_t i = 0; i < qc; ++i) {
      VkBool32 sup = VK_FALSE;
      vkGetPhysicalDeviceSurfaceSupportKHR(physical, i, surface, &sup);
      if (sup && (qfs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) { queueFamily = i; break; }
    }
    timestampBits = qfs[queueFamily].timestampValidBits;

    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, nullptr, 0, queueFamily, 1, &prio};
    std::vector<const char*> devExts = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    if (hasRenderPass2) devExts.push_back(VK_KHR_CREATE_RENDERPASS_2_EXTENSION_NAME);
    if (hasIndirectCount) devExts.push_back(VK_KHR_DRAW_INDIRECT_COUNT_EXTENSION_NAME);
    if (hasDisplayTiming) devExts.push_back(VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME);
    VkPhysicalDeviceFragmentShadingRateFeaturesKHR vrsEn = vkInit<VkPhysicalDeviceFragmentShadingRateFeaturesKHR>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR);
    VkPhysicalDeviceImageCompressionControlFeaturesEXT compEn = vkInit<VkPhysicalDeviceImageCompressionControlFeaturesEXT>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_FEATURES_EXT);
    void* dNext = nullptr;
    if (hasVrs) {
      devExts.push_back(VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME);
      vrsEn.pipelineFragmentShadingRate = vrsQ.pipelineFragmentShadingRate;
      vrsEn.attachmentFragmentShadingRate = vrsQ.attachmentFragmentShadingRate;
      vrsEn.pNext = dNext; dNext = &vrsEn;
    }
    if (hasImgCompCtrl) {
      devExts.push_back(VK_EXT_IMAGE_COMPRESSION_CONTROL_EXTENSION_NAME);
      compEn.imageCompressionControl = VK_TRUE;
      compEn.pNext = dNext; dNext = &compEn;
    }
    VkPhysicalDeviceFeatures coreFeats{};
    vkGetPhysicalDeviceFeatures(physical, &coreFeats);
    multiDrawIndirect = coreFeats.multiDrawIndirect == VK_TRUE;
    VkPhysicalDeviceFeatures enabledFeats{};
    enabledFeats.multiDrawIndirect = multiDrawIndirect ? VK_TRUE : VK_FALSE;
    VkDeviceCreateInfo dci = vkInit<VkDeviceCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO);
    dci.pNext = dNext;
    dci.pEnabledFeatures = &enabledFeats;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = static_cast<uint32_t>(devExts.size());
    dci.ppEnabledExtensionNames = devExts.data();
    vkCheck(vkCreateDevice(physical, &dci, nullptr, &device), "vkCreateDevice");
    vkGetDeviceQueue(device, queueFamily, 0, &queue);
    if (hasDisplayTiming) {
      getPastPresentationTiming = reinterpret_cast<PFN_vkGetPastPresentationTimingGOOGLE>(
          vkGetDeviceProcAddr(device, "vkGetPastPresentationTimingGOOGLE"));
    }
    if (hasVrs) {
      pfnSetVrs = reinterpret_cast<PFN_vkCmdSetFragmentShadingRateKHR>(
          vkGetDeviceProcAddr(device, "vkCmdSetFragmentShadingRateKHR"));
    }
    if (hasRenderPass2) {
      pfnCreateRenderPass2 = reinterpret_cast<PFN_vkCreateRenderPass2KHR>(
          vkGetDeviceProcAddr(device, "vkCreateRenderPass2KHR"));
    }
    if (hasIndirectCount) {
      pfnDrawIndirectCount = reinterpret_cast<PFN_vkCmdDrawIndexedIndirectCountKHR>(
          vkGetDeviceProcAddr(device, "vkCmdDrawIndexedIndirectCountKHR"));
    }
    // Batch E: attachment VRS binds only when the full chain exists
    // (feature + renderpass2 + switch). Otherwise rendering stays at
    // 1x1 shading rate and remains correct.
    vrsActive = hasAttachVrs && sw.cpuVrsMap && pfnCreateRenderPass2 != nullptr;
    if (vrsActive) {
      vrsTexel = {std::max(1u, vrsProps.minFragmentShadingRateAttachmentTexelSize.width),
                  std::max(1u, vrsProps.minFragmentShadingRateAttachmentTexelSize.height)};
    }

    VkCommandPoolCreateInfo cpci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr,
                                 VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, queueFamily};
    vkCheck(vkCreateCommandPool(device, &cpci, nullptr, &cmdPool), "cmdPool");
    VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr,
                                     cmdPool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
    vkCheck(vkAllocateCommandBuffers(device, &cbai, &cmd), "allocCmd");
    VkSemaphoreCreateInfo smci = vkInit<VkSemaphoreCreateInfo>(VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO);
    vkCheck(vkCreateSemaphore(device, &smci, nullptr, &imageAvail), "imageAvail");
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, VK_FENCE_CREATE_SIGNALED_BIT};
    vkCheck(vkCreateFence(device, &fci, nullptr, &inFlight), "inFlight");

    // RenderPasses (D16 shadow + Color/Transient-Depth main)
    {
      VkAttachmentDescription att{0, VK_FORMAT_D16_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR,
                                  VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
                                  VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
      VkAttachmentReference ref{0, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
      VkSubpassDescription sp{}; sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sp.pDepthStencilAttachment = &ref;
      VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, nullptr, 0, 1, &att, 1, &sp, 0, nullptr};
      vkCheck(vkCreateRenderPass(device, &rpci, nullptr, &shadowPass), "shadowPass");
    }
    {
      // Batch E: one pass shape for swapchain and upscale scene targets.
      // The scene variant differs only in the color final layout (blit
      // source instead of present), which keeps pipelines compatible.
      auto makeMainPass = [&](VkImageLayout colorFinal, VkRenderPass& out, const char* what) {
        if (vrsActive) {
          VkAttachmentDescription2 atts[3]{};
          atts[0] = vkInit<VkAttachmentDescription2>(VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2);
          atts[0].format = surfaceFormat; atts[0].samples = VK_SAMPLE_COUNT_1_BIT;
          atts[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; atts[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
          atts[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; atts[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          atts[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; atts[0].finalLayout = colorFinal;
          atts[1] = vkInit<VkAttachmentDescription2>(VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2);
          atts[1].format = VK_FORMAT_D16_UNORM; atts[1].samples = VK_SAMPLE_COUNT_1_BIT;
          atts[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; atts[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          atts[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; atts[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          atts[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; atts[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
          atts[2] = vkInit<VkAttachmentDescription2>(VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2);
          atts[2].format = VK_FORMAT_R8_UINT; atts[2].samples = VK_SAMPLE_COUNT_1_BIT;
          atts[2].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; atts[2].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          atts[2].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; atts[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
          atts[2].initialLayout = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
          atts[2].finalLayout = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
          VkAttachmentReference2 cRef = vkInit<VkAttachmentReference2>(VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2);
          cRef.attachment = 0; cRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
          VkAttachmentReference2 dRef = vkInit<VkAttachmentReference2>(VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2);
          dRef.attachment = 1; dRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
          VkAttachmentReference2 vRef = vkInit<VkAttachmentReference2>(VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2);
          vRef.attachment = 2; vRef.layout = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
          VkFragmentShadingRateAttachmentInfoKHR vrsAtt = vkInit<VkFragmentShadingRateAttachmentInfoKHR>(VK_STRUCTURE_TYPE_FRAGMENT_SHADING_RATE_ATTACHMENT_INFO_KHR);
          vrsAtt.pFragmentShadingRateAttachment = &vRef;
          vrsAtt.shadingRateAttachmentTexelSize = vrsTexel;
          VkSubpassDescription2 sp = vkInit<VkSubpassDescription2>(VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2);
          sp.pNext = &vrsAtt;
          sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
          sp.colorAttachmentCount = 1; sp.pColorAttachments = &cRef; sp.pDepthStencilAttachment = &dRef;
          VkRenderPassCreateInfo2 rpci = vkInit<VkRenderPassCreateInfo2>(VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2);
          rpci.attachmentCount = 3; rpci.pAttachments = atts;
          rpci.subpassCount = 1; rpci.pSubpasses = &sp;
          vkCheck(pfnCreateRenderPass2(device, &rpci, nullptr, &out), what);
        } else {
          VkAttachmentDescription atts[2]{
              {0, surfaceFormat, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE,
               VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
               VK_IMAGE_LAYOUT_UNDEFINED, colorFinal},
              {0, VK_FORMAT_D16_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE,
               VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
               VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL}
          };
          VkAttachmentReference cRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
          VkAttachmentReference dRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
          VkSubpassDescription sp{}; sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
          sp.colorAttachmentCount = 1; sp.pColorAttachments = &cRef; sp.pDepthStencilAttachment = &dRef;
          VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, nullptr, 0, 2, atts, 1, &sp, 0, nullptr};
          vkCheck(vkCreateRenderPass(device, &rpci, nullptr, &out), what);
        }
      };
      makeMainPass(VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, mainPass, "mainPass");
      makeMainPass(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scenePass, "scenePass");
    }

    createImg(kShadowRes, kShadowRes, VK_FORMAT_D16_UNORM,
              VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_IMAGE_ASPECT_DEPTH_BIT,
              shadowImg, shadowMem, shadowView);
    VkFramebufferCreateInfo sfbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, nullptr, 0, shadowPass, 1, &shadowView,
                                  kShadowRes, kShadowRes, 1};
    vkCheck(vkCreateFramebuffer(device, &sfbci, nullptr, &shadowFb), "shadowFb");

    createImg(1, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_IMAGE_ASPECT_COLOR_BIT, whiteImg, whiteMem, whiteView);

    VkSamplerCreateInfo lsci = vkInit<VkSamplerCreateInfo>(VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO);
    lsci.magFilter = VK_FILTER_LINEAR; lsci.minFilter = VK_FILTER_LINEAR;
    lsci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; lsci.maxLod = VK_LOD_CLAMP_NONE;
    vkCheck(vkCreateSampler(device, &lsci, nullptr, &linearSampler), "linearSampler");
    VkSamplerCreateInfo nsci = vkInit<VkSamplerCreateInfo>(VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO);
    nsci.magFilter = VK_FILTER_NEAREST; nsci.minFilter = VK_FILTER_NEAREST;
    vkCheck(vkCreateSampler(device, &nsci, nullptr, &nearestSampler), "nearestSampler");

    // Buffers
    const uint32_t align = std::max<uint32_t>(16u, static_cast<uint32_t>(props.limits.minUniformBufferOffsetAlignment));
    uboStride = static_cast<uint32_t>((sizeof(FrameUboGpu) + align - 1u) & ~(align - 1u));
    createBuf(kMaxVerts * sizeof(PosVertex8), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, posBuf, posMem, reinterpret_cast<void**>(&posMap));
    createBuf(kMaxVerts * sizeof(AttrVertex16), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, attrBuf, attrMem, reinterpret_cast<void**>(&attrMap));
    createBuf(kMaxIndices * sizeof(uint16_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, idxBuf, idxMem, reinterpret_cast<void**>(&idxMap));
    createBuf(kMaxBoxes * sizeof(BoxRecordPre32), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, boxBuf, boxMem, reinterpret_cast<void**>(&boxMap));
    createBuf(static_cast<VkDeviceSize>(kMaxUboSlots) * uboStride, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, uboBuf, uboMem, reinterpret_cast<void**>(&uboMap));
    createBuf(kMaxVerts * sizeof(PosVertex8), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, resPosBuf, resPosMem, reinterpret_cast<void**>(&resPosMap));
    createBuf(kMaxVerts * sizeof(AttrVertex16), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, resAttrBuf, resAttrMem, reinterpret_cast<void**>(&resAttrMap));
    createBuf(kMaxIndices * sizeof(uint16_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, resIdxBuf, resIdxMem, reinterpret_cast<void**>(&resIdxMap));

    // Descriptors & Layouts
    VkDescriptorSetLayoutBinding litBinds[4] = {
        {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo ldci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, nullptr, 0, 4, litBinds};
    vkCheck(vkCreateDescriptorSetLayout(device, &ldci, nullptr, &litDsl), "litDsl");
    VkPipelineLayoutCreateInfo lplci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, nullptr, 0, 1, &litDsl, 0, nullptr};
    vkCheck(vkCreatePipelineLayout(device, &lplci, nullptr, &litLayout), "litLayout");

    VkDescriptorSetLayoutBinding boxBinds[2] = {
        {0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr},
        {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo bdci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, nullptr, 0, 2, boxBinds};
    vkCheck(vkCreateDescriptorSetLayout(device, &bdci, nullptr, &boxDsl), "boxDsl");
    VkPushConstantRange bpcr{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(BoxPushGpu)};
    VkPipelineLayoutCreateInfo bplci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, nullptr, 0, 1, &boxDsl, 1, &bpcr};
    vkCheck(vkCreatePipelineLayout(device, &bplci, nullptr, &boxLayout), "boxLayout");

    VkDescriptorPoolSize poolSz[] = {
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1},
        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 5},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4}
    };
    VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, nullptr, 0, 3, 3, poolSz};
    vkCheck(vkCreateDescriptorPool(device, &dpci, nullptr, &descPool), "descPool");
    VkDescriptorSetLayout dsls[2] = {litDsl, boxDsl};
    VkDescriptorSet sets[2]{};
    VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, nullptr, descPool, 2, dsls};
    vkCheck(vkAllocateDescriptorSets(device, &dsai, sets), "allocSets");
    litSet = sets[0]; boxSet = sets[1];

    VkDescriptorBufferInfo uboInfo{uboBuf, 0, sizeof(FrameUboGpu)};
    VkDescriptorBufferInfo boxInfo{boxBuf, 0, kMaxBoxes * sizeof(BoxRecordPre32)};
    VkDescriptorImageInfo whiteInfo{linearSampler, whiteView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo shdInfo{nearestSampler, shadowView, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet writes[6] = {
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, litSet, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, nullptr, &uboInfo, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, litSet, 1, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &whiteInfo, nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, litSet, 2, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &whiteInfo, nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, litSet, 3, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &shdInfo, nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, boxSet, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &boxInfo, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, boxSet, 1, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &shdInfo, nullptr, nullptr}
    };
    vkUpdateDescriptorSets(device, 6, writes, 0, nullptr);

    // Pipelines from offline SPIR-V (v5_spv.h)
    VkShaderModule mLitV = makeMod(v5_lit_split_vert, sizeof(v5_lit_split_vert) / 4);
    VkShaderModule mLitF = makeMod(v5_lit_split_frag, sizeof(v5_lit_split_frag) / 4);
    VkShaderModule mBoxV = makeMod(v5_box_3face_vert, sizeof(v5_box_3face_vert) / 4);
    VkShaderModule mBoxF = makeMod(v5_box_3face_frag, sizeof(v5_box_3face_frag) / 4);

    auto mkPipe = [&](VkShaderModule vs, VkShaderModule fs, VkPipelineLayout layout, VkRenderPass rp,
                      bool splitAttrs, bool depthOnly, bool cullBack) {
      VkPipelineShaderStageCreateInfo stg[2]{
          {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
          {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}
      };
      VkVertexInputBindingDescription vbd[2] = {
          {0, sizeof(PosVertex8), VK_VERTEX_INPUT_RATE_VERTEX},
          {1, sizeof(AttrVertex16), VK_VERTEX_INPUT_RATE_VERTEX}
      };
      VkVertexInputAttributeDescription vad[6] = {
          {0, 0, VK_FORMAT_R16G16B16A16_UNORM, 0},
          {1, 0, VK_FORMAT_R8G8_UINT, 6},
          {2, 1, VK_FORMAT_R8G8_SNORM, 0},
          {3, 1, VK_FORMAT_R8G8B8A8_UNORM, 2},
          {4, 1, VK_FORMAT_R16G16_SFLOAT, 6},
          {5, 1, VK_FORMAT_R8G8B8A8_UNORM, 10}
      };
      VkPipelineVertexInputStateCreateInfo vi = vkInit<VkPipelineVertexInputStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO);
      if (splitAttrs) {
        vi.vertexBindingDescriptionCount = 2; vi.pVertexBindingDescriptions = vbd;
        vi.vertexAttributeDescriptionCount = 6; vi.pVertexAttributeDescriptions = vad;
      }
      VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, nullptr, 0,
                                                VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_FALSE};
      VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, nullptr, 0, 1, nullptr, 1, nullptr};
      VkDynamicState dyns[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
      VkPipelineDynamicStateCreateInfo dsci{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, nullptr, 0, 2, dyns};
      VkPipelineRasterizationStateCreateInfo rs = vkInit<VkPipelineRasterizationStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO);
      rs.lineWidth = 1.0f;
      // R5-03 proved backface culling with the harness clip convention.
      // The in-game box shader negates clip Y (logicalClip.y =
      // -projected.y), which flips winding: the emitted top/front
      // faces have negative signed area in framebuffer coordinates,
      // i.e. counter-clockwise front faces. Pairing them with
      // CLOCKWISE culled every box face on device (2026-12-04:
      // district ground, guide bar, and marks missing while lit
      // models, drawn with cull NONE, rendered).
      rs.cullMode = cullBack ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE;
      rs.frontFace = cullBack ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
      VkPipelineMultisampleStateCreateInfo ms = vkInit<VkPipelineMultisampleStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO);
      ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
      VkPipelineDepthStencilStateCreateInfo dss = vkInit<VkPipelineDepthStencilStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO);
      dss.depthTestEnable = VK_TRUE; dss.depthWriteEnable = VK_TRUE; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
      VkPipelineColorBlendAttachmentState cba{}; cba.colorWriteMask = 0xF;
      VkPipelineColorBlendStateCreateInfo cb = vkInit<VkPipelineColorBlendStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO);
      cb.attachmentCount = depthOnly ? 0u : 1u; cb.pAttachments = depthOnly ? nullptr : &cba;
      VkGraphicsPipelineCreateInfo gpci = vkInit<VkGraphicsPipelineCreateInfo>(VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO);
      gpci.stageCount = depthOnly ? 1u : 2u; gpci.pStages = stg;
      gpci.pVertexInputState = &vi; gpci.pInputAssemblyState = &ia; gpci.pViewportState = &vps;
      gpci.pRasterizationState = &rs; gpci.pMultisampleState = &ms; gpci.pDepthStencilState = &dss;
      gpci.pColorBlendState = &cb; gpci.pDynamicState = &dsci; gpci.layout = layout; gpci.renderPass = rp;
      VkPipeline outP{};
      vkCheck(vkCreateGraphicsPipelines(device, pipelineCache, 1, &gpci, nullptr, &outP), "createPipeline");
      return outP;
    };

    if (!pipelineCache) pipelineCache = ramen::loadPipelineCache(device, kPipelineCachePath);
    litColorPipe  = mkPipe(mLitV, mLitF, litLayout, mainPass, true, false, false);
    litShadowPipe = mkPipe(mLitV, mLitF, litLayout, shadowPass, true, true, false);
    boxColorPipe  = mkPipe(mBoxV, mBoxF, boxLayout, mainPass, false, false, true);
    boxShadowPipe = mkPipe(mBoxV, mBoxF, boxLayout, shadowPass, false, true, true);

    vkDestroyShaderModule(device, mLitV, nullptr);
    vkDestroyShaderModule(device, mLitF, nullptr);
    vkDestroyShaderModule(device, mBoxV, nullptr);
    vkDestroyShaderModule(device, mBoxF, nullptr);

    // ---- Batch E: meshlet cull compute (fail-closed to direct draws) ----
    const VkSubgroupFeatureFlags cullFeatures = VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_BALLOT_BIT;
    const bool canCullMeshlets = sw.meshletCull && multiDrawIndirect && pfnDrawIndirectCount &&
        (qfs[queueFamily].queueFlags & VK_QUEUE_COMPUTE_BIT) &&
        (sgProps.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) &&
        (sgProps.supportedOperations & cullFeatures) == cullFeatures &&
        props.limits.maxComputeWorkGroupInvocations >= kMeshletCullGroupSize &&
        props.limits.maxComputeWorkGroupSize[0] >= kMeshletCullGroupSize;
    if (canCullMeshlets) try {
      const VkDeviceSize meshletBytes = sizeof(MeshletDesc) * kMaxMeshlets;
      const VkDeviceSize groupBytes = sizeof(MeshletCullGroup) * kMaxCullGroups;
      const VkDeviceSize cmdBytes = sizeof(VkDrawIndexedIndirectCommand) * kMaxMeshlets;
      const VkDeviceSize counterBytes = sizeof(uint32_t) * kMaxDrawBatches;
      createBuf(meshletBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, meshletBuf, meshletMem,
                reinterpret_cast<void**>(&meshletMap));
      createBuf(groupBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, cullGroupBuf, cullGroupMem,
                reinterpret_cast<void**>(&cullGroupMap));
      createBuf(cmdBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
                colorCmdBuf, colorCmdMem, nullptr);
      createBuf(counterBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
                counterBuf, counterMem, reinterpret_cast<void**>(&counterMap));
      VkDescriptorSetLayoutBinding mb[4]{};
      for (uint32_t i = 0; i < 4; ++i) {
        mb[i].binding = i;
        mb[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        mb[i].descriptorCount = 1; mb[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
      }
      VkDescriptorSetLayoutCreateInfo mdlci = vkInit<VkDescriptorSetLayoutCreateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO);
      mdlci.bindingCount = 4; mdlci.pBindings = mb;
      vkCheck(vkCreateDescriptorSetLayout(device, &mdlci, nullptr, &meshletDsl), "meshletDsl");
      VkDescriptorSetAllocateInfo mdai = vkInit<VkDescriptorSetAllocateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO);
      mdai.descriptorPool = descPool; mdai.descriptorSetCount = 1; mdai.pSetLayouts = &meshletDsl;
      vkCheck(vkAllocateDescriptorSets(device, &mdai, &meshletSet), "meshletSet");
      VkDescriptorBufferInfo mInfos[4] = {
          {meshletBuf, 0, meshletBytes}, {cullGroupBuf, 0, groupBytes},
          {colorCmdBuf, 0, cmdBytes}, {counterBuf, 0, counterBytes}};
      VkWriteDescriptorSet mw[4]{};
      for (uint32_t i = 0; i < 4; ++i) {
        mw[i] = vkInit<VkWriteDescriptorSet>(VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET);
        mw[i].dstSet = meshletSet; mw[i].dstBinding = i; mw[i].descriptorCount = 1;
        mw[i].descriptorType = mb[i].descriptorType; mw[i].pBufferInfo = &mInfos[i];
      }
      vkUpdateDescriptorSets(device, 4, mw, 0, nullptr);
      VkPushConstantRange mpc{VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(CullPushGpu)};
      VkPipelineLayoutCreateInfo mplci = vkInit<VkPipelineLayoutCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO);
      mplci.setLayoutCount = 1; mplci.pSetLayouts = &meshletDsl;
      mplci.pushConstantRangeCount = 1; mplci.pPushConstantRanges = &mpc;
      vkCheck(vkCreatePipelineLayout(device, &mplci, nullptr, &meshletLayout), "meshletLayout");
      VkShaderModule cmod = makeMod(v5_meshlet_cull_comp, sizeof(v5_meshlet_cull_comp) / 4);
      VkPipelineShaderStageCreateInfo cs = vkInit<VkPipelineShaderStageCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO);
      cs.stage = VK_SHADER_STAGE_COMPUTE_BIT; cs.module = cmod; cs.pName = "main";
      VkComputePipelineCreateInfo cpci = vkInit<VkComputePipelineCreateInfo>(VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO);
      cpci.stage = cs; cpci.layout = meshletLayout;
      const VkResult cpr = vkCreateComputePipelines(device, pipelineCache, 1, &cpci, nullptr, &meshletPipe);
      vkDestroyShaderModule(device, cmod, nullptr);
      meshletReady = cpr == VK_SUCCESS;
    } catch (...) {
      meshletReady = false; // direct draws remain the path
    }

    // Contact blend pipeline activates only with real SPIR-V (the PC gate
    // regenerates v5_spv.h via tools/v5_shaders.py; until then the
    // two-ring model path draws).
    if (sizeof(v5_contact_vert) > 64u && sizeof(v5_contact_frag) > 64u) {
      try {
        createBuf(sizeof(ContactDiscVert) * kMaxContactVerts, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                  contactBuf, contactMem, reinterpret_cast<void**>(&contactMap));
        VkPushConstantRange cpc{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ContactPushGpu)};
        VkPipelineLayoutCreateInfo cplci = vkInit<VkPipelineLayoutCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO);
        cplci.pushConstantRangeCount = 1; cplci.pPushConstantRanges = &cpc;
        vkCheck(vkCreatePipelineLayout(device, &cplci, nullptr, &contactLayout), "contactLayout");
        VkShaderModule cv = makeMod(v5_contact_vert, sizeof(v5_contact_vert) / 4);
        VkShaderModule cf = makeMod(v5_contact_frag, sizeof(v5_contact_frag) / 4);
        VkPipelineShaderStageCreateInfo cstages[2]{};
        cstages[0] = vkInit<VkPipelineShaderStageCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO);
        cstages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; cstages[0].module = cv; cstages[0].pName = "main";
        cstages[1] = vkInit<VkPipelineShaderStageCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO);
        cstages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; cstages[1].module = cf; cstages[1].pName = "main";
        VkVertexInputBindingDescription cvb{0, sizeof(ContactDiscVert), VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription cva{0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0};
        VkPipelineVertexInputStateCreateInfo cvis = vkInit<VkPipelineVertexInputStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO);
        cvis.vertexBindingDescriptionCount = 1; cvis.pVertexBindingDescriptions = &cvb;
        cvis.vertexAttributeDescriptionCount = 1; cvis.pVertexAttributeDescriptions = &cva;
        VkPipelineInputAssemblyStateCreateInfo cias = vkInit<VkPipelineInputAssemblyStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO);
        cias.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo cvps = vkInit<VkPipelineViewportStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO);
        cvps.viewportCount = 1; cvps.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo crs = vkInit<VkPipelineRasterizationStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO);
        crs.polygonMode = VK_POLYGON_MODE_FILL; crs.cullMode = VK_CULL_MODE_NONE; crs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; crs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo cms = vkInit<VkPipelineMultisampleStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO);
        cms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo cds = vkInit<VkPipelineDepthStencilStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO);
        cds.depthTestEnable = VK_TRUE; cds.depthWriteEnable = VK_FALSE; cds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState cba{};
        cba.blendEnable = VK_TRUE;
        cba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; cba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        cba.colorBlendOp = VK_BLEND_OP_ADD;
        cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        cba.alphaBlendOp = VK_BLEND_OP_ADD; cba.colorWriteMask = 0xF;
        VkPipelineColorBlendStateCreateInfo cbs = vkInit<VkPipelineColorBlendStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO);
        cbs.attachmentCount = 1; cbs.pAttachments = &cba;
        VkDynamicState cdyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo cdys = vkInit<VkPipelineDynamicStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO);
        cdys.dynamicStateCount = 2; cdys.pDynamicStates = cdyn;
        VkGraphicsPipelineCreateInfo cpci = vkInit<VkGraphicsPipelineCreateInfo>(VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO);
        cpci.stageCount = 2; cpci.pStages = cstages; cpci.pVertexInputState = &cvis;
        cpci.pInputAssemblyState = &cias; cpci.pViewportState = &cvps; cpci.pRasterizationState = &crs;
        cpci.pMultisampleState = &cms; cpci.pDepthStencilState = &cds; cpci.pColorBlendState = &cbs;
        cpci.pDynamicState = &cdys; cpci.layout = contactLayout; cpci.renderPass = mainPass; cpci.subpass = 0;
        const VkResult cpr = vkCreateGraphicsPipelines(device, pipelineCache, 1, &cpci, nullptr, &contactPipe);
        vkDestroyShaderModule(device, cv, nullptr); vkDestroyShaderModule(device, cf, nullptr);
        if (cpr != VK_SUCCESS) contactPipe = {};
      } catch (...) {
        contactPipe = {};
      }
    }

    // Batch B: procedural albedo atlas, same generator the GLES path uses.
    // A failed upload leaves hasAtlas false and every part renders flat.
    {
      const auto atlas = ramen::buildAlbedoAtlas();
      hasAtlas = uploadTexture(atlas.rgba.data(), atlas.width, atlas.height, false);
    }

    __android_log_print(ANDROID_LOG_INFO, "RamenV5",
                        "Initialized VkRendererV5 on %s (sg=%u attachVrs=%d imgCompCtrl=%d atlas=%d)",
                        props.deviceName, st.subgroupSize, int(hasAttachVrs), int(hasImgCompCtrl), int(hasAtlas));
  }
};

VkRendererV5::VkRendererV5() : p(std::make_unique<Impl>()) {}
VkRendererV5::~VkRendererV5() = default;

void VkRendererV5::initialize(ANativeWindow* window) { p->initDevice(window); }

void VkRendererV5::begin(int width, int height, bool profileFrame) {
  const uint32_t w = static_cast<uint32_t>(std::max(1, width));
  const uint32_t h = static_cast<uint32_t>(std::max(1, height));
  // Batch E device-lost: a lost device is terminal for this renderer;
  // throwing latches the native fallback to GLES (no crash path).
  if (p->deviceLost) throw std::runtime_error("vulkan device lost");
  if (!p->swapchain || p->swapchainDirty || p->lastReqW != w || p->lastReqH != h) {
    p->createSwapchain(w, h);
    p->lastReqW = w; p->lastReqH = h;
  }
  const VkResult waitR = vkWaitForFences(p->device, 1, &p->inFlight, VK_TRUE, UINT64_MAX);
  if (waitR == VK_ERROR_DEVICE_LOST) { p->deviceLost = true; p->st.deviceLost = true; }
  vkCheck(waitR, "waitFence");
  p->readProfileFrame();
  if (profileFrame || p->profilingFrame) p->readPresentationTimes();
  VkResult acq = vkAcquireNextImageKHR(p->device, p->swapchain, UINT64_MAX, p->imageAvail,
                                       VK_NULL_HANDLE, &p->acquiredIndex);
  if (acq == VK_ERROR_OUT_OF_DATE_KHR) {
    p->createSwapchain(w, h);
    p->lastReqW = w; p->lastReqH = h;
    acq = vkAcquireNextImageKHR(p->device, p->swapchain, UINT64_MAX, p->imageAvail,
                                VK_NULL_HANDLE, &p->acquiredIndex);
  }
  // SUBOPTIMAL is expected permanently when preTransform (IDENTITY) differs
  // from the surface currentTransform; the image is still usable and the
  // compositor performs the rotation, so it must not force recreation.
  // Only OUT_OF_DATE (handled above) recreates.
  if (acq != VK_SUCCESS && acq != VK_SUBOPTIMAL_KHR) {
    if (acq == VK_ERROR_DEVICE_LOST) { p->deviceLost = true; p->st.deviceLost = true; }
    vkCheck(acq, "acquireNextImage");
  }
  vkCheck(vkResetFences(p->device, 1, &p->inFlight), "resetFence");
  // A pause in profiling must not look like a long interval between consecutive frames.
  if (!profileFrame && p->profilingFrame) ++p->nextProfileFrameId;
  p->profilingFrame = profileFrame;
  p->dynamicPacks = 0;
  p->dynamicPackMs = 0.0;
  if (profileFrame && !p->profileSwapchainId) {
    p->profileSwapchainId = nextProfileSwapchainId.fetch_add(1, std::memory_order_relaxed);
    if (!p->qPool && p->timestampBits) {
      VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, nullptr, 0, VK_QUERY_TYPE_TIMESTAMP, 2, 0};
      const VkResult r = vkCreateQueryPool(p->device, &info, nullptr, &p->qPool);
      if (r != VK_SUCCESS) {
        if (r == VK_ERROR_DEVICE_LOST) vkCheck(r, "profile query pool");
        p->qPool = VK_NULL_HANDLE;
        p->timestampBits = 0;
      }
    }
    if (!p->clockProbeAttempted) {
      p->clockProbeAttempted = true;
      p->gpuClockFd = open("/sys/class/devfreq/34f00000.gpu0/cur_freq", O_RDONLY | O_CLOEXEC);
    }
    __android_log_print(ANDROID_LOG_INFO, "RamenVkFrame",
                        "event=setup swapchain=%u mode=FIFO timestamp_bits=%u display_timing=%d clock_open=%d",
                        p->profileSwapchainId, p->timestampBits, int(p->getPastPresentationTiming != nullptr),
                        int(p->gpuClockFd >= 0));
  }
  p->vertCursor = 0; p->idxCursor = 0; p->boxCursor = 0;
  p->batches.clear();
  p->contactVerts.clear();
  p->vrsMap.clear(p->sw.cpuVrsMap ? kVrs2x2 : kVrs1x1);
  p->dynMask.clear();
  p->frameActive = true;
}

void VkRendererV5::camera(const ramen::CameraFrame& c, float aspect, float halfHeight, bool indoor) {
  p->curCam = c;
  p->curAspect = std::max(0.1f, aspect);
  p->curHalf = std::max(0.1f, halfHeight);
  p->curIndoor = indoor;
  p->curUbo.cam[0] = c.panX; p->curUbo.cam[1] = c.panZ;
  p->curUbo.cam[2] = c.tiltY; p->curUbo.cam[3] = c.tiltZ;
  p->curUbo.projection[0] = c.offsetY;
  p->curUbo.projection[1] = 1.0f / (p->curHalf * p->curAspect);
  p->curUbo.projection[2] = 1.0f / p->curHalf;
  p->curUbo.projection[3] = 1.0f / 26.0f;
  p->curUbo.boundsMin[3] = indoor ? 1.0f : 0.0f;
  p->curUbo.dynShadowMask[2] = p->hasAtlas ? 1u : 0u; // texturesOn
  p->curUbo.dynShadowMask[3] = p->hasLogo ? 1u : 0u;  // logoOn
  std::memcpy(p->curUbo.clipRot, p->clipRot, sizeof(p->clipRot));
  p->dirtyRing.beginFrame(c.panX, c.panZ, halfHeight);
}

void VkRendererV5::setShadow(const ramen::ShadowMatrix& m, bool enabled) {
  p->curShadowOn = enabled;
  std::memcpy(p->curUbo.shadowMatrix, m.m, sizeof(m.m));
  p->curUbo.boundsExt[3] = enabled ? 1.0f : 0.0f;
  p->curUbo.actorFacingBar[2] = p->sw.shadowNormalOffset ? 0.0045f : 0.0f;
}

void VkRendererV5::setActorPose(float x, float z, float bob, float breath, float fx, float fz,
                                float barHealth, float barCharge, float barRevive) {
  p->curUbo.actorPose[0] = x; p->curUbo.actorPose[1] = z;
  p->curUbo.actorPose[2] = bob; p->curUbo.actorPose[3] = breath;
  p->curUbo.actorFacingBar[0] = fx; p->curUbo.actorFacingBar[1] = fz;
  p->curUbo.bars[0] = barHealth; p->curUbo.bars[1] = barCharge; p->curUbo.bars[2] = barRevive;
}

void VkRendererV5::setBossPose(const ramen::BossPose& bp) {
  std::memcpy(p->curUbo.bossA, bp.a.data(), 16);
  std::memcpy(p->curUbo.bossB, bp.b.data(), 16);
  std::memcpy(p->curUbo.bossC, bp.c.data(), 16);
  for (int f = 0; f < 6; ++f) {
    p->curUbo.bossFlame[f][0] = bp.flame[f * 3 + 0];
    p->curUbo.bossFlame[f][1] = bp.flame[f * 3 + 1];
    p->curUbo.bossFlame[f][2] = bp.flame[f * 3 + 2];
    p->curUbo.bossFlame[f][3] = 0.0f;
  }
}

void VkRendererV5::model(const ramen::Model& m, TagSource tagSource, bool playerLiving,
                         bool animeLayout, int bossPhase) {
  if (!p->frameActive || p->batches.size() >= Impl::kMaxUboSlots / 2) return; // upper half stages shadow UBOs
  using Clock = std::chrono::steady_clock;
  const auto packStart = p->profilingFrame ? Clock::now() : Clock::time_point{};
  const SplitMesh sm = packIndexedModelSplitStream(m, tagSource, playerLiving, animeLayout, bossPhase);
  if (p->profilingFrame) {
    ++p->dynamicPacks;
    p->dynamicPackMs += std::chrono::duration<double, std::milli>(Clock::now() - packStart).count();
  }
  if (sm.pos.empty() || sm.indices.empty()) return;
  if (p->vertCursor + sm.pos.size() > Impl::kMaxVerts ||
      p->idxCursor + sm.indices.size() > Impl::kMaxIndices) return;

  const uint32_t vBase = p->vertCursor;
  const uint32_t iBase = p->idxCursor;
  std::memcpy(p->posMap + vBase, sm.pos.data(), sm.pos.size() * sizeof(PosVertex8));
  std::memcpy(p->attrMap + vBase, sm.attr.data(), sm.attr.size() * sizeof(AttrVertex16));
  std::memcpy(p->idxMap + iBase, sm.indices.data(), sm.indices.size() * sizeof(uint16_t));
  p->vertCursor += static_cast<uint32_t>(sm.pos.size());
  p->idxCursor += static_cast<uint32_t>(sm.indices.size());

  DrawBatch b{};
  b.firstIndex = iBase;
  b.indexCount = static_cast<uint32_t>(sm.indices.size());
  b.vertexOffset = static_cast<int32_t>(vBase);
  b.ubo = p->curUbo;
  const Vec3 ext = sm.bounds.extent();
  b.ubo.boundsMin[0] = sm.bounds.minP.x; b.ubo.boundsMin[1] = sm.bounds.minP.y; b.ubo.boundsMin[2] = sm.bounds.minP.z;
  b.ubo.boundsExt[0] = ext.x; b.ubo.boundsExt[1] = ext.y; b.ubo.boundsExt[2] = ext.z;
  p->batches.push_back(b);
}

void VkRendererV5::box(const ramen::BoxInstance& b, float yawRad) {
  if (!p->frameActive || p->boxCursor >= Impl::kMaxBoxes) return;
  if (!ramen::boxVisible(b, p->curCam, p->curAspect, p->curHalf)) return;
  p->boxMap[p->boxCursor++] = packBoxInstance(b, yawRad);
}

void VkRendererV5::markDynamicScreenRect(int px0, int py0, int px1, int py1) {
  p->dirtyRing.markDirtyPixelRect(px0, py0, px1, py1);
  p->vrsMap.stampFinePixelRect(px0, py0, px1, py1);
}

void VkRendererV5::end() {
  if (!p->frameActive) return;
  p->frameActive = false;

  // Stage dynamic UBOs for all split-stream batches (color slots first,
  // shadow slots after: same UBO with bars.w = 1, the vertex shadow mode)
  for (size_t i = 0; i < p->batches.size(); ++i) {
    std::memcpy(p->uboMap + i * p->uboStride, &p->batches[i].ubo, sizeof(FrameUboGpu));
    FrameUboGpu shd = p->batches[i].ubo;
    shd.bars[3] = 1.0f;
    std::memcpy(p->uboMap + (p->batches.size() + i) * p->uboStride, &shd, sizeof(FrameUboGpu));
  }

  // Each eligible draw owns an indirect-command slice and a counter. All groups
  // run in one dispatch, using centers translated from local to world space here.
  uint32_t cullGroupCount = 0;
  if (p->meshletReady) {
    const uint32_t maxGroups = std::min(Impl::kMaxCullGroups, p->props.limits.maxComputeWorkGroupCount[0]);
    const std::span groups(p->cullGroupMap, maxGroups);
    uint32_t cursor = 0;
    for (uint32_t drawIndex = 0; drawIndex < p->batches.size(); ++drawIndex) {
      auto& b = p->batches[drawIndex];
      if (!b.resident || b.slot == 0xFFFFFFFFu) continue;
      auto it = p->residentSlots.find(b.slot);
      if (it == p->residentSlots.end() || !it->second.valid) continue;
      const ResidentSlot& rs = it->second;
      const uint32_t n = static_cast<uint32_t>(rs.meshlets.size());
      if (n < kMinMeshletsForIndirectDraw || n > p->props.limits.maxDrawIndirectCount || n > Impl::kMaxMeshlets - cursor) continue;
      const uint32_t added = appendMeshletCullGroups(groups.subspan(cullGroupCount), cursor, n, drawIndex);
      if (!added) continue;
      cullGroupCount += added;
      // begin() waited for the previous submission. These coherent host writes
      // are visible at queue submit, so no GPU buffer fills are needed.
      p->counterMap[drawIndex] = 0;
      for (uint32_t i = 0; i < n; ++i) {
        MeshletDesc md = rs.meshlets[i];
        md.center[0] += b.ubo.actorPose[0];
        md.center[2] += b.ubo.actorPose[1];
        md.firstIndex += rs.iOff;
        md.vertexOffset += rs.vOff;
        p->meshletMap[cursor + i] = md;
      }
      b.meshletFirst = cursor;
      b.meshletCount = n;
      cursor += n;
    }
  }

  VkCommandBufferBeginInfo bi = vkInit<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
  vkCheck(vkBeginCommandBuffer(p->cmd, &bi), "beginCmd");
  const bool measureGpu = p->profilingFrame && p->qPool;
  if (measureGpu) {
    vkCmdResetQueryPool(p->cmd, p->qPool, 0, 2);
    vkCmdWriteTimestamp(p->cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, p->qPool, 0);
  }

  BoxPushGpu bpc{};
  std::memcpy(bpc.cam, p->curUbo.cam, 16);
  std::memcpy(bpc.projection, p->curUbo.projection, 16);
  bpc.viewDir[0] = 0.0f; bpc.viewDir[1] = p->curCam.tiltZ; bpc.viewDir[2] = p->curCam.tiltY;
  std::memcpy(bpc.shadowMatrix, p->curUbo.shadowMatrix, 64);
  std::memcpy(bpc.clipRot, p->clipRot, sizeof(p->clipRot));

  // Batch E: VRS attachment upload (CPU-stamped map resampled to texels).
  if (p->vrsActive && p->vrsStageMap) {
    for (uint32_t ty = 0; ty < p->vrsExtent.height; ++ty) {
      for (uint32_t tx = 0; tx < p->vrsExtent.width; ++tx) {
        // Texel center in framebuffer clip, mapped back to logical
        // surface pixels through the transpose of the clip rotation
        // (orthogonal), so CPU-stamped rates land on the right texels
        // under a rotated swapchain too.
        const float fx = 2.0f * (static_cast<float>(tx * p->vrsTexel.width + p->vrsTexel.width / 2u) /
                                 static_cast<float>(std::max(1u, p->renderExtent.width))) - 1.0f;
        const float fy = 2.0f * (static_cast<float>(ty * p->vrsTexel.height + p->vrsTexel.height / 2u) /
                                 static_cast<float>(std::max(1u, p->renderExtent.height))) - 1.0f;
        const float lx = p->clipRot[0] * fx + p->clipRot[2] * fy;
        const float ly = p->clipRot[1] * fx + p->clipRot[3] * fy;
        const int px = static_cast<int>((lx * 0.5f + 0.5f) * static_cast<float>(std::max(1u, p->logicalExtent.width)));
        const int py = static_cast<int>((ly * 0.5f + 0.5f) * static_cast<float>(std::max(1u, p->logicalExtent.height)));
        p->vrsStageMap[ty * p->vrsExtent.width + tx] = vrsRateAtPixel(p->vrsMap, px, py);
      }
    }
    VkImageMemoryBarrier vb = vkInit<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    vb.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; vb.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    vb.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; vb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    vb.image = p->vrsImg; vb.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vb.srcAccessMask = 0; vb.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &vb);
    VkBufferImageCopy bic{};
    bic.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    bic.imageExtent = {p->vrsExtent.width, p->vrsExtent.height, 1};
    vkCmdCopyBufferToImage(p->cmd, p->vrsStageBuf, p->vrsImg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bic);
    vb.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    vb.newLayout = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
    vb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vb.dstAccessMask = VK_ACCESS_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR;
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR,
                         0, 0, nullptr, 0, nullptr, 1, &vb);
  }

  // Color meshlet culling shares one dispatch and one dependency for indirect reads.
  if (cullGroupCount) {
    const float halfW = p->curHalf * p->curAspect;
    const float halfZ = p->curHalf / std::max(0.2f, p->curCam.tiltZ) + 4.0f;
    CullPushGpu cull{};
    cull.frustumMinMaxXZ[0] = p->curCam.panX - halfW;
    cull.frustumMinMaxXZ[1] = p->curCam.panX + halfW;
    cull.frustumMinMaxXZ[2] = p->curCam.panZ - halfZ;
    cull.frustumMinMaxXZ[3] = p->curCam.panZ + halfZ;
    cull.orthoViewDir[1] = p->curCam.tiltZ; cull.orthoViewDir[2] = p->curCam.tiltY;
    vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_COMPUTE, p->meshletPipe);
    vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_COMPUTE, p->meshletLayout, 0, 1,
                            &p->meshletSet, 0, nullptr);
    vkCmdPushConstants(p->cmd, p->meshletLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(CullPushGpu), &cull);
    vkCmdDispatch(p->cmd, cullGroupCount, 1, 1);
    ++p->meshletDispatches;
    VkMemoryBarrier cb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr,
                       VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_INDIRECT_COMMAND_READ_BIT};
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT,
                         0, 1, &cb, 0, nullptr, 0, nullptr);
  }

  // Pass 1: 1024x1024 D16_UNORM Shadow Pass
  if (p->curShadowOn) {
    VkClearValue clr{}; clr.depthStencil = {1.0f, 0};
    VkRenderPassBeginInfo rpbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, nullptr, p->shadowPass, p->shadowFb,
                               {{0, 0}, {Impl::kShadowRes, Impl::kShadowRes}}, 1, &clr};
    vkCmdBeginRenderPass(p->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vp{0, 0, static_cast<float>(Impl::kShadowRes), static_cast<float>(Impl::kShadowRes), 0, 1};
    VkRect2D sc{{0, 0}, {Impl::kShadowRes, Impl::kShadowRes}};
    vkCmdSetViewport(p->cmd, 0, 1, &vp);
    vkCmdSetScissor(p->cmd, 0, 1, &sc);
    if (p->boxCursor > 0 && p->sw.box3Face) {
      bpc.viewDir[3] = 1.0f;
      vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->boxShadowPipe);
      vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->boxLayout, 0, 1, &p->boxSet, 0, nullptr);
      vkCmdPushConstants(p->cmd, p->boxLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(BoxPushGpu), &bpc);
      vkCmdDraw(p->cmd, p->boxCursor * 18u, 1, 0, 0);
    }
    if (!p->batches.empty()) {
      vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->litShadowPipe);
      int boundRes = -1;
      for (size_t i = 0; i < p->batches.size(); ++i) {
        const int res = p->batches[i].resident ? 1 : 0;
        if (res != boundRes) {
          VkBuffer vbs[2] = {res ? p->resPosBuf : p->posBuf, res ? p->resAttrBuf : p->attrBuf};
          VkDeviceSize offs[2] = {0, 0};
          vkCmdBindVertexBuffers(p->cmd, 0, 2, vbs, offs);
          vkCmdBindIndexBuffer(p->cmd, res ? p->resIdxBuf : p->idxBuf, 0, VK_INDEX_TYPE_UINT16);
          boundRes = res;
        }
        uint32_t dynOff = static_cast<uint32_t>(p->batches.size() + i) * p->uboStride;
        vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->litLayout, 0, 1, &p->litSet, 1, &dynOff);
        vkCmdDrawIndexed(p->cmd, p->batches[i].indexCount, 1, p->batches[i].firstIndex, p->batches[i].vertexOffset, 0);
      }
    }
    vkCmdEndRenderPass(p->cmd);

    VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr,
                       VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT};
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                         VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
  }

  // Pass 2: Main Color + Transient Depth Pass (scene target when upscaling)
  const bool upscale = p->st.upscaleActive && p->sceneFb;
  VkClearValue clrs[3]{};
  clrs[0].color = {{0.06f, 0.07f, 0.09f, 1.0f}};
  clrs[1].depthStencil = {1.0f, 0};
  clrs[2].color = {{0, 0, 0, 0}};
  VkRenderPassBeginInfo mrp{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, nullptr,
                            upscale ? p->scenePass : p->mainPass,
                            upscale ? p->sceneFb : p->swapFbs[p->acquiredIndex],
                            {{0, 0}, p->renderExtent}, p->vrsActive ? 3u : 2u, clrs};
  vkCmdBeginRenderPass(p->cmd, &mrp, VK_SUBPASS_CONTENTS_INLINE);
  VkViewport vp{0, 0, static_cast<float>(p->renderExtent.width), static_cast<float>(p->renderExtent.height), 0, 1};
  VkRect2D sc{{0, 0}, p->renderExtent};
  vkCmdSetViewport(p->cmd, 0, 1, &vp);
  vkCmdSetScissor(p->cmd, 0, 1, &sc);
  if (p->vrsActive && p->pfnSetVrs) {
    // Attachment rate replaces the pipeline rate (CPU-stamped map wins).
    const VkExtent2D one{1, 1};
    const VkFragmentShadingRateCombinerOpKHR combiners[2] = {
        VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR,
        VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR};
    p->pfnSetVrs(p->cmd, &one, combiners);
  }

  if (p->boxCursor > 0 && p->sw.box3Face) {
    bpc.viewDir[3] = 0.0f;
    vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->boxColorPipe);
    vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->boxLayout, 0, 1, &p->boxSet, 0, nullptr);
    vkCmdPushConstants(p->cmd, p->boxLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(BoxPushGpu), &bpc);
    vkCmdDraw(p->cmd, p->boxCursor * 18u, 1, 0, 0);
  }

  if (!p->batches.empty()) {
    vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->litColorPipe);
    int boundRes = -1;
    for (size_t i = 0; i < p->batches.size(); ++i) {
      const int res = p->batches[i].resident ? 1 : 0;
      if (res != boundRes) {
        VkBuffer vbs[2] = {res ? p->resPosBuf : p->posBuf, res ? p->resAttrBuf : p->attrBuf};
        VkDeviceSize offs[2] = {0, 0};
        vkCmdBindVertexBuffers(p->cmd, 0, 2, vbs, offs);
        vkCmdBindIndexBuffer(p->cmd, res ? p->resIdxBuf : p->idxBuf, 0, VK_INDEX_TYPE_UINT16);
        boundRes = res;
      }
      uint32_t dynOff = static_cast<uint32_t>(i) * p->uboStride;
      vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->litLayout, 0, 1, &p->litSet, 1, &dynOff);
      if (p->batches[i].meshletCount > 0 && p->meshletReady) {
        constexpr uint32_t commandStride = sizeof(VkDrawIndexedIndirectCommand);
        p->pfnDrawIndirectCount(p->cmd, p->colorCmdBuf, p->batches[i].meshletFirst * commandStride,
                                p->counterBuf, i * sizeof(uint32_t), p->batches[i].meshletCount, commandStride);
      } else {
        vkCmdDrawIndexed(p->cmd, p->batches[i].indexCount, 1, p->batches[i].firstIndex, p->batches[i].vertexOffset, 0);
      }
    }
  }

  // Batch E: contact-shadow discs blend over the lit scene.
  if (p->contactPipe && !p->contactVerts.empty()) {
    const uint32_t n = std::min<uint32_t>(static_cast<uint32_t>(p->contactVerts.size()), Impl::kMaxContactVerts);
    std::memcpy(p->contactMap, p->contactVerts.data(), n * sizeof(ContactDiscVert));
    ContactPushGpu cpc{};
    std::memcpy(cpc.cam, p->curUbo.cam, 16);
    std::memcpy(cpc.projection, p->curUbo.projection, 16);
    std::memcpy(cpc.clipRot, p->clipRot, sizeof(p->clipRot));
    vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->contactPipe);
    vkCmdPushConstants(p->cmd, p->contactLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ContactPushGpu), &cpc);
    VkBuffer cvb = p->contactBuf; VkDeviceSize coff = 0;
    vkCmdBindVertexBuffers(p->cmd, 0, 1, &cvb, &coff);
    vkCmdDraw(p->cmd, n, 1, 0, 0);
  }

  vkCmdEndRenderPass(p->cmd);

  // Batch E upscale present: linear blit scene -> swapchain (the GLES
  // base filter), then transition to present layout.
  if (upscale) {
    VkImageMemoryBarrier cb = vkInit<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    cb.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; cb.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    cb.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; cb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    cb.image = p->sceneImg;
    cb.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    cb.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; cb.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &cb);
    VkImageMemoryBarrier sb = vkInit<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    sb.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; sb.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    sb.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; sb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    sb.image = p->swapImages[p->acquiredIndex];
    sb.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    sb.srcAccessMask = 0; sb.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &sb);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.srcOffsets[1] = {static_cast<int32_t>(p->renderExtent.width), static_cast<int32_t>(p->renderExtent.height), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.dstOffsets[1] = {static_cast<int32_t>(p->extent.width), static_cast<int32_t>(p->extent.height), 1};
    vkCmdBlitImage(p->cmd, p->sceneImg, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   p->swapImages[p->acquiredIndex], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   1, &blit, VK_FILTER_LINEAR);
    sb.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; sb.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    sb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; sb.dstAccessMask = 0;
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &sb);
  }
  if (measureGpu) vkCmdWriteTimestamp(p->cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, p->qPool, 1);
  vkCheck(vkEndCommandBuffer(p->cmd), "endCmd");

  VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si = vkInit<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
  si.waitSemaphoreCount = 1; si.pWaitSemaphores = &p->imageAvail; si.pWaitDstStageMask = &waitStage;
  si.commandBufferCount = 1; si.pCommandBuffers = &p->cmd;
  si.signalSemaphoreCount = 1; si.pSignalSemaphores = &p->renderDone[p->acquiredIndex];
  const uint32_t profileFrameId = p->profilingFrame ? p->nextProfileFrameId++ : 0;
  const uint64_t submitClockHz = profileFrameId ? p->sampleGpuClock() : 0;
  const VkResult subR = vkQueueSubmit(p->queue, 1, &si, p->inFlight);
  if (subR == VK_ERROR_DEVICE_LOST) { p->deviceLost = true; p->st.deviceLost = true; }
  vkCheck(subR, "queueSubmit");

  VkPresentInfoKHR pi = vkInit<VkPresentInfoKHR>(VK_STRUCTURE_TYPE_PRESENT_INFO_KHR);
  pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &p->renderDone[p->acquiredIndex];
  pi.swapchainCount = 1; pi.pSwapchains = &p->swapchain; pi.pImageIndices = &p->acquiredIndex;
  const VkPresentTimeGOOGLE time{profileFrameId, 0}; // Associate timing without imposing a desired deadline.
  const VkPresentTimesInfoGOOGLE times{VK_STRUCTURE_TYPE_PRESENT_TIMES_INFO_GOOGLE, nullptr, 1, &time};
  if (profileFrameId && p->getPastPresentationTiming) pi.pNext = &times;
  const VkResult presR = vkQueuePresentKHR(p->queue, &pi);
  if (profileFrameId) p->pendingProfile = {profileFrameId, submitClockHz, presR, cullGroupCount,
                                         p->dynamicPacks, p->dynamicPackMs};
  if (presR == VK_ERROR_DEVICE_LOST) { p->deviceLost = true; p->st.deviceLost = true; }
  else if (presR == VK_ERROR_OUT_OF_DATE_KHR) p->swapchainDirty = true;
  // SUBOPTIMAL present: same permanent IDENTITY-vs-ROTATE case as acquire;
  // usable image, no recreation.

  p->dirtyRing.commitImagePainted(p->acquiredIndex);
  p->st.residentUploads = p->residentUploads;
  p->st.residentResets = p->residentResets;
  p->st.contactShadows = p->contactShadowCount;
  p->st.hasAtlas = p->hasAtlas;
  p->st.hasLogo = p->hasLogo;
  p->st.boxesDrawn = p->boxCursor;
  p->st.splitVertices = p->vertCursor;
  p->st.splitIndices = p->idxCursor;
  p->st.vrsReductionFrac = p->vrsMap.fragmentReductionFraction();
}

bool VkRendererV5::residentModel(uint32_t slot, uint64_t revision, const ramen::Model& m,
                                 TagSource tagSource, bool playerLiving, bool animeLayout, int bossPhase) {
  if (!p->device) return false;
  auto it = p->residentSlots.find(slot);
  if (it != p->residentSlots.end() && it->second.valid && it->second.revision == revision) return true;
  SplitMesh sm = packIndexedModelSplitStream(m, tagSource, playerLiving, animeLayout, bossPhase);
  if (sm.pos.empty() || sm.indices.empty()) return false;
  if (sm.pos.size() > Impl::kMaxVerts || sm.indices.size() > Impl::kMaxIndices) return false;
  if (p->resVertCursor + sm.pos.size() > Impl::kMaxVerts ||
      p->resIdxCursor + sm.indices.size() > Impl::kMaxIndices) {
    // Batch C: never reset mid-frame. Batches already queued this frame
    // hold arena offsets; overwriting them would corrupt those draws.
    // Fail the upload instead; every caller falls back to a per-frame
    // model() draw, and the reset happens on a later non-frame call.
    if (p->frameActive) return false;
    // Arena full: reset and let callers re-upload on their next draw.
    p->residentSlots.clear();
    p->resVertCursor = 0;
    p->resIdxCursor = 0;
    ++p->residentResets;
  }
  if (p->meshletReady && sm.indices.size() / 3 > (kMinMeshletsForIndirectDraw - 1) * kMaxTrisPerMeshlet) {
    buildSplitMeshMeshlets(sm);
  }
  ResidentSlot rs{};
  rs.revision = revision;
  rs.vOff = p->resVertCursor;
  rs.iOff = p->resIdxCursor;
  rs.vCount = static_cast<uint32_t>(sm.pos.size());
  rs.iCount = static_cast<uint32_t>(sm.indices.size());
  rs.bounds = sm.bounds;
  rs.valid = true;
  rs.meshlets = std::move(sm.meshlets);
  std::memcpy(p->resPosMap + rs.vOff, sm.pos.data(), sm.pos.size() * sizeof(PosVertex8));
  std::memcpy(p->resAttrMap + rs.vOff, sm.attr.data(), sm.attr.size() * sizeof(AttrVertex16));
  std::memcpy(p->resIdxMap + rs.iOff, sm.indices.data(), sm.indices.size() * sizeof(uint16_t));
  p->resVertCursor += rs.vCount;
  p->resIdxCursor += rs.iCount;
  p->residentSlots[slot] = std::move(rs);
  ++p->residentUploads;
  return true;
}

bool VkRendererV5::residentCurrent(uint32_t slot, uint64_t revision) const {
  auto it = p->residentSlots.find(slot);
  return it != p->residentSlots.end() && it->second.valid && it->second.revision == revision;
}

void VkRendererV5::drawResident(uint32_t slot, bool allowMeshletCull) {
  if (!p->frameActive || p->batches.size() >= Impl::kMaxUboSlots / 2) return;
  auto it = p->residentSlots.find(slot);
  if (it == p->residentSlots.end() || !it->second.valid) return;
  const ResidentSlot& rs = it->second;
  DrawBatch b{};
  b.firstIndex = rs.iOff;
  b.indexCount = rs.iCount;
  b.vertexOffset = static_cast<int32_t>(rs.vOff);
  b.ubo = p->curUbo;
  const Vec3 ext = rs.bounds.extent();
  b.ubo.boundsMin[0] = rs.bounds.minP.x; b.ubo.boundsMin[1] = rs.bounds.minP.y; b.ubo.boundsMin[2] = rs.bounds.minP.z;
  b.ubo.boundsExt[0] = ext.x; b.ubo.boundsExt[1] = ext.y; b.ubo.boundsExt[2] = ext.z;
  b.resident = true;
  if (allowMeshletCull) b.slot = slot;
  p->batches.push_back(b);
}

void VkRendererV5::contactShadow(float x, float z, float rx, float rz, float opacity) {
  if (!p->frameActive) return;
  if (p->contactPipe) {
    // Batch E blend path: world-space disc verts, drawn after the lit pass.
    const auto verts = buildContactDiscVerts(x, z, rx, rz, opacity);
    p->contactVerts.insert(p->contactVerts.end(), verts.begin(), verts.end());
    ++p->contactShadowCount;
    return;
  }
  // Static-world tags (0) ride the actor-pose offset in the vertex shader;
  // zero the pose for this batch so the disc stays where it was placed.
  const float savedPose[4] = {p->curUbo.actorPose[0], p->curUbo.actorPose[1],
                              p->curUbo.actorPose[2], p->curUbo.actorPose[3]};
  p->curUbo.actorPose[0] = p->curUbo.actorPose[1] = p->curUbo.actorPose[2] = p->curUbo.actorPose[3] = 0.0f;
  model(buildContactShadowModel(x, z, rx, rz, opacity), TagSource::StaticWorld);
  p->curUbo.actorPose[0] = savedPose[0]; p->curUbo.actorPose[1] = savedPose[1];
  p->curUbo.actorPose[2] = savedPose[2]; p->curUbo.actorPose[3] = savedPose[3];
  ++p->contactShadowCount;
}

bool VkRendererV5::uploadAtlas(const uint8_t* rgba, int w, int h) {
  p->hasAtlas = p->uploadTexture(rgba, w, h, false);
  return p->hasAtlas;
}

bool VkRendererV5::uploadLogo(const uint8_t* rgba, int w, int h) {
  p->hasLogo = p->uploadTexture(rgba, w, h, true);
  return p->hasLogo;
}

std::string VkRendererV5::deviceName() const { return p->props.deviceName; }
RendererV5Switches VkRendererV5::switches() const { return p->sw; }
void VkRendererV5::setUpscaleMode(int mode) {
  if (mode < 0 || mode > 2 || p->upscaleMode == mode) return;
  p->upscaleMode = mode;
  p->swapchainDirty = true; // render extent changes; recreate next begin
}

VkRendererV5Stats VkRendererV5::stats() const {
  p->st.deviceLost = p->deviceLost;
  p->st.meshletDispatches = p->meshletDispatches;
  return p->st;
}

} // namespace ramen::v5
