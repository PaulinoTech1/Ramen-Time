#include "json.h"
#include "probe.h"
#include "triangle.h"
#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <vector>
#include <vulkan/vulkan_core.h>
namespace lab {
namespace {
void ok(VkResult r, const char *op) {
  if (r != VK_SUCCESS)
    throw std::runtime_error(std::string(op) + ": VkResult " + std::to_string(r));
}
struct Run {
  VkInstance instance{};
  VkDevice device{};
  VkImage image{};
  VkDeviceMemory imageMem{}, hostMem{};
  VkBuffer readback{};
  VkImageView view{};
  VkRenderPass pass{};
  VkFramebuffer fb{};
  VkPipelineLayout layout{};
  VkPipeline pipeline{};
  VkCommandPool pool{};
  VkQueryPool queries{};
  VkFence fence{};
  ~Run() {
    if (device) {
      vkDeviceWaitIdle(device);
      if (fence)
        vkDestroyFence(device, fence, nullptr);
      if (pool)
        vkDestroyCommandPool(device, pool, nullptr);
      if (queries)
        vkDestroyQueryPool(device, queries, nullptr);
      if (pipeline)
        vkDestroyPipeline(device, pipeline, nullptr);
      if (layout)
        vkDestroyPipelineLayout(device, layout, nullptr);
      if (fb)
        vkDestroyFramebuffer(device, fb, nullptr);
      if (pass)
        vkDestroyRenderPass(device, pass, nullptr);
      if (view)
        vkDestroyImageView(device, view, nullptr);
      if (image)
        vkDestroyImage(device, image, nullptr);
      if (imageMem)
        vkFreeMemory(device, imageMem, nullptr);
      if (readback)
        vkDestroyBuffer(device, readback, nullptr);
      if (hostMem)
        vkFreeMemory(device, hostMem, nullptr);
      vkDestroyDevice(device, nullptr);
    }
    if (instance)
      vkDestroyInstance(instance, nullptr);
  }
};
uint32_t memoryType(const VkPhysicalDeviceMemoryProperties &m, uint32_t allowed,
                    VkMemoryPropertyFlags required) {
  for (uint32_t i = 0; i < m.memoryTypeCount; ++i)
    if ((allowed & (1u << i)) && (m.memoryTypes[i].propertyFlags & required) == required)
      return i;
  throw std::runtime_error("No compatible memory type");
}
double ms(std::chrono::steady_clock::duration d) {
  return std::chrono::duration<double, std::milli>(d).count();
}
} // namespace
std::string benchmark(unsigned frames) {
  try {
    if (!frames || frames > 600)
      throw std::runtime_error("frames outside 1..600");
    Run r;
    constexpr uint32_t width = 1920, height = 864;
    VkApplicationInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    ai.apiVersion = VK_API_VERSION_1_1;
    ai.pApplicationName = "Ramen Vulkan smoke";
    VkInstanceCreateInfo ic{};
    ic.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ic.pApplicationInfo = &ai;
    ok(vkCreateInstance(&ic, nullptr, &r.instance), "instance");
    uint32_t count = 0;
    ok(vkEnumeratePhysicalDevices(r.instance, &count, nullptr), "device count");
    if (!count)
      throw std::runtime_error("No physical device");
    std::vector<VkPhysicalDevice> pds(count);
    ok(vkEnumeratePhysicalDevices(r.instance, &count, pds.data()), "devices");
    auto pd = pds[0];
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(pd, &props);
    uint32_t nq = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, nullptr);
    std::vector<VkQueueFamilyProperties> qs(nq);
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qs.data());
    uint32_t family = nq;
    for (uint32_t i = 0; i < nq; ++i)
      if ((qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && qs[i].timestampValidBits) {
        family = i;
        break;
      }
    if (family == nq)
      throw std::runtime_error("No graphics queue with timestamps");
    float priority = 1;
    VkDeviceQueueCreateInfo qc{};
    qc.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qc.queueFamilyIndex = family;
    qc.queueCount = 1;
    qc.pQueuePriorities = &priority;
    VkDeviceCreateInfo dc{};
    dc.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dc.queueCreateInfoCount = 1;
    dc.pQueueCreateInfos = &qc;
    ok(vkCreateDevice(pd, &dc, nullptr, &r.device), "device");
    VkQueue queue{};
    vkGetDeviceQueue(r.device, family, 0, &queue);
    VkPhysicalDeviceMemoryProperties mem{};
    vkGetPhysicalDeviceMemoryProperties(pd, &mem);
    VkImageCreateInfo ii{};
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {width, height, 1};
    ii.mipLevels = 1;
    ii.arrayLayers = 1;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    ii.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ok(vkCreateImage(r.device, &ii, nullptr, &r.image), "image");
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(r.device, r.image, &req);
    VkMemoryAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex =
        memoryType(mem, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    ok(vkAllocateMemory(r.device, &alloc, nullptr, &r.imageMem), "image memory");
    ok(vkBindImageMemory(r.device, r.image, r.imageMem, 0), "bind image");
    VkImageViewCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vi.image = r.image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = ii.format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    ok(vkCreateImageView(r.device, &vi, nullptr, &r.view), "view");
    VkBufferCreateInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bi.size = 8;
    bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ok(vkCreateBuffer(r.device, &bi, nullptr, &r.readback), "readback");
    vkGetBufferMemoryRequirements(r.device, r.readback, &req);
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex =
        memoryType(mem, req.memoryTypeBits,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    ok(vkAllocateMemory(r.device, &alloc, nullptr, &r.hostMem), "host memory");
    ok(vkBindBufferMemory(r.device, r.readback, r.hostMem, 0), "bind buffer");
    VkAttachmentDescription ad{};
    ad.format = ii.format;
    ad.samples = VK_SAMPLE_COUNT_1_BIT;
    ad.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    ad.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    VkAttachmentReference ar{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &ar;
    VkSubpassDependency deps[2]{};
    deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    deps[0].dstSubpass = 0;
    deps[0].srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    deps[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[1].srcSubpass = 0;
    deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    deps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[1].dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
    deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[1].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    VkRenderPassCreateInfo rp{};
    rp.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rp.attachmentCount = 1;
    rp.pAttachments = &ad;
    rp.subpassCount = 1;
    rp.pSubpasses = &sub;
    rp.dependencyCount = 2;
    rp.pDependencies = deps;
    ok(vkCreateRenderPass(r.device, &rp, nullptr, &r.pass), "render pass");
    VkFramebufferCreateInfo fc{};
    fc.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fc.renderPass = r.pass;
    fc.attachmentCount = 1;
    fc.pAttachments = &r.view;
    fc.width = width;
    fc.height = height;
    fc.layers = 1;
    ok(vkCreateFramebuffer(r.device, &fc, nullptr, &r.fb), "framebuffer");
    VkPipelineLayoutCreateInfo lc{};
    lc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    ok(vkCreatePipelineLayout(r.device, &lc, nullptr, &r.layout), "layout");
    const auto compileStart = std::chrono::steady_clock::now();
    r.pipeline = makeTriangle(r.device, r.pass, r.layout, width, height);
    double pipelineMs = ms(std::chrono::steady_clock::now() - compileStart);
    VkCommandPoolCreateInfo cp{};
    cp.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cp.queueFamilyIndex = family;
    cp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    ok(vkCreateCommandPool(r.device, &cp, nullptr, &r.pool), "command pool");
    VkCommandBufferAllocateInfo ca{};
    ca.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ca.commandPool = r.pool;
    ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ca.commandBufferCount = 1;
    VkCommandBuffer cmd{};
    ok(vkAllocateCommandBuffers(r.device, &ca, &cmd), "command buffer");
    VkQueryPoolCreateInfo qp{};
    qp.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    qp.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qp.queryCount = 2;
    ok(vkCreateQueryPool(r.device, &qp, nullptr, &r.queries), "query pool");
    VkFenceCreateInfo fi{};
    fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    ok(vkCreateFence(r.device, &fi, nullptr, &r.fence), "fence");
    std::vector<std::string> samples;
    const auto start = std::chrono::steady_clock::now();
    for (unsigned n = 0; n < frames; ++n) {
      ok(vkResetCommandBuffer(cmd, 0), "reset command");
      VkCommandBufferBeginInfo begin{};
      begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
      ok(vkBeginCommandBuffer(cmd, &begin), "begin command");
      vkCmdResetQueryPool(cmd, r.queries, 0, 2);
      vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, r.queries, 0);
      VkClearValue clear{};
      clear.color.float32[3] = 1;
      VkRenderPassBeginInfo rb{};
      rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
      rb.renderPass = r.pass;
      rb.framebuffer = r.fb;
      rb.renderArea = {{0, 0}, {width, height}};
      rb.clearValueCount = 1;
      rb.pClearValues = &clear;
      vkCmdBeginRenderPass(cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r.pipeline);
      vkCmdDraw(cmd, 3, 1, 0, 0);
      vkCmdEndRenderPass(cmd);
      vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, r.queries, 1);
      if (n + 1 == frames) {
        VkBufferImageCopy copies[2]{};
        for (auto &c : copies) {
          c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
          c.imageExtent = {1, 1, 1};
        }
        copies[0].imageOffset = {int32_t(width / 2), int32_t(height / 2), 0};
        copies[1].bufferOffset = 4;
        vkCmdCopyImageToBuffer(cmd, r.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r.readback, 2,
                               copies);
        VkBufferMemoryBarrier b{};
        b.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        b.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.buffer = r.readback;
        b.size = VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 0,
                             nullptr, 1, &b, 0, nullptr);
      }
      ok(vkEndCommandBuffer(cmd), "end command");
      VkSubmitInfo submit{};
      submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
      submit.commandBufferCount = 1;
      submit.pCommandBuffers = &cmd;
      ok(vkQueueSubmit(queue, 1, &submit, r.fence), "submit");
      ok(vkWaitForFences(r.device, 1, &r.fence, VK_TRUE, 5000000000ULL), "wait fence");
      uint64_t timestamps[2]{};
      ok(vkGetQueryPoolResults(r.device, r.queries, 0, 2, sizeof(timestamps), timestamps,
                               sizeof(uint64_t), VK_QUERY_RESULT_64_BIT),
         "timestamps");
      const uint32_t bits = qs[family].timestampValidBits;
      const uint64_t mask = bits == 64 ? UINT64_MAX : ((1ULL << bits) - 1);
      const auto delta = (timestamps[1] - timestamps[0]) & mask;
      Json sample;
      sample.num("index", n);
      sample.num("gpu_ms", double(delta) * props.limits.timestampPeriod / 1e6);
      sample.flag("warmup", n < 10);
      samples.push_back(sample.done());
      ok(vkResetFences(r.device, 1, &r.fence), "reset fence");
    }
    void *mapped = nullptr;
    ok(vkMapMemory(r.device, r.hostMem, 0, VK_WHOLE_SIZE, 0, &mapped), "map");
    auto *pixels = static_cast<uint8_t *>(mapped);
    const bool verified = pixels[0] > 10 && pixels[1] > 10 && pixels[2] > 10 && pixels[3] == 255 &&
                          pixels[4] == 0 && pixels[5] == 0 && pixels[6] == 0 && pixels[7] == 255;
    std::string pixelHex = hex(pixels, 8);
    vkUnmapMemory(r.device, r.hostMem);
    if (!verified)
      throw std::runtime_error("Triangle readback validation failed: " + pixelHex);
    Json result;
    result.num("schema", 1);
    result.str("workload",
               "offscreen interpolated triangle; clear/store RGBA8; one frame in flight");
    result.str("gpu_name", props.deviceName);
    result.num("width", width);
    result.num("height", height);
    result.num("frames", frames);
    result.num("wall_ms", ms(std::chrono::steady_clock::now() - start));
    result.num("pipeline_create_ms", pipelineMs);
    result.num("timestamp_period_ns", props.limits.timestampPeriod);
    result.num("timestamp_bits", qs[family].timestampValidBits);
    result.flag("readback_verified", verified);
    result.str("center_corner_rgba_hex", pixelHex);
    result.raw("gpu_samples", array(samples));
    result.raw("presented_frame_intervals_ms", "null");
    result.str("limitations",
               "Offscreen correctness smoke test, not gameplay, display pacing, sustained thermal "
               "evidence, or an optimization comparison. Pipeline creation outside sample loop; "
               "final readback outside timestamp range.");
    return result.done();
  } catch (const std::exception &e) {
    Json j;
    j.str("error", e.what());
    return j.done();
  }
}
} // namespace lab
