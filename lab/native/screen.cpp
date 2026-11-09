#include "json.h"
#include "triangle.h"
#include <android/native_window_jni.h>
#include <atomic>
#include <chrono>
#include <cstring>
#include <jni.h>
#include <set>
#include <thread>
#include <vulkan/vulkan_android.h>
namespace lab {
namespace {
std::atomic<bool> cancelled{false};
struct Screen {
  ANativeWindow *window{};
  VkInstance instance{};
  VkSurfaceKHR surface{};
  VkDevice device{};
  VkSwapchainKHR chain{};
  VkRenderPass pass{};
  VkPipelineLayout layout{};
  VkPipeline pipeline{};
  VkCommandPool pool{};
  VkQueryPool query{};
  VkFence fence{};
  VkSemaphore acquired{};
  std::vector<VkImageView> views;
  std::vector<VkFramebuffer> buffers;
  std::vector<VkSemaphore> ready;
  ~Screen() {
    if (device) {
      vkDeviceWaitIdle(device);
      if (fence)
        vkDestroyFence(device, fence, nullptr);
      if (acquired)
        vkDestroySemaphore(device, acquired, nullptr);
      for (auto s : ready)
        vkDestroySemaphore(device, s, nullptr);
      if (query)
        vkDestroyQueryPool(device, query, nullptr);
      if (pool)
        vkDestroyCommandPool(device, pool, nullptr);
      if (pipeline)
        vkDestroyPipeline(device, pipeline, nullptr);
      if (layout)
        vkDestroyPipelineLayout(device, layout, nullptr);
      for (auto b : buffers)
        vkDestroyFramebuffer(device, b, nullptr);
      if (pass)
        vkDestroyRenderPass(device, pass, nullptr);
      for (auto v : views)
        vkDestroyImageView(device, v, nullptr);
      if (chain)
        vkDestroySwapchainKHR(device, chain, nullptr);
      vkDestroyDevice(device, nullptr);
    }
    if (surface)
      vkDestroySurfaceKHR(instance, surface, nullptr);
    if (instance)
      vkDestroyInstance(instance, nullptr);
    if (window)
      ANativeWindow_release(window);
  }
};
std::string screen(JNIEnv *env, jobject surface, unsigned frames) {
  try {
    Screen r;
    r.window = ANativeWindow_fromSurface(env, surface);
    if (!r.window)
      throw std::runtime_error("Surface unavailable");
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.apiVersion = VK_API_VERSION_1_1;
    app.pApplicationName = "Ramen Vulkan presentation";
    const char *instanceExt[] = {VK_KHR_SURFACE_EXTENSION_NAME,
                                 VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
    VkInstanceCreateInfo ic{};
    ic.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ic.pApplicationInfo = &app;
    ic.enabledExtensionCount = 2;
    ic.ppEnabledExtensionNames = instanceExt;
    vkcheck(vkCreateInstance(&ic, nullptr, &r.instance), "instance");
    VkAndroidSurfaceCreateInfoKHR asc{};
    asc.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
    asc.window = r.window;
    vkcheck(vkCreateAndroidSurfaceKHR(r.instance, &asc, nullptr, &r.surface), "surface");
    uint32_t count = 0;
    vkcheck(vkEnumeratePhysicalDevices(r.instance, &count, nullptr), "devices");
    if (!count)
      throw std::runtime_error("No device");
    std::vector<VkPhysicalDevice> pds(count);
    vkcheck(vkEnumeratePhysicalDevices(r.instance, &count, pds.data()), "devices");
    auto pd = pds[0];
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(pd, &props);
    uint32_t nq = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, nullptr);
    std::vector<VkQueueFamilyProperties> queues(nq);
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, queues.data());
    uint32_t family = nq;
    for (uint32_t i = 0; i < nq; ++i) {
      VkBool32 present = 0;
      vkcheck(vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, r.surface, &present),
              "presentation support");
      if (present && (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
          queues[i].timestampValidBits) {
        family = i;
        break;
      }
    }
    if (family == nq)
      throw std::runtime_error("No timestamp graphics/presentation queue");
    uint32_t ne = 0;
    vkcheck(vkEnumerateDeviceExtensionProperties(pd, nullptr, &ne, nullptr), "extensions");
    std::vector<VkExtensionProperties> ex(ne);
    vkcheck(vkEnumerateDeviceExtensionProperties(pd, nullptr, &ne, ex.data()), "extensions");
    bool timing = false;
    for (const auto &e : ex)
      if (std::strcmp(e.extensionName, VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME) == 0)
        timing = true;
    std::vector<const char *> enabled{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    if (timing)
      enabled.push_back(VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME);
    float priority = 1;
    VkDeviceQueueCreateInfo qci{};
    qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = family;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;
    VkDeviceCreateInfo dc{};
    dc.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dc.queueCreateInfoCount = 1;
    dc.pQueueCreateInfos = &qci;
    dc.enabledExtensionCount = static_cast<uint32_t>(enabled.size());
    dc.ppEnabledExtensionNames = enabled.data();
    vkcheck(vkCreateDevice(pd, &dc, nullptr, &r.device), "device");
    VkQueue queue{};
    vkGetDeviceQueue(r.device, family, 0, &queue);
    auto past = reinterpret_cast<PFN_vkGetPastPresentationTimingGOOGLE>(
        vkGetDeviceProcAddr(r.device, "vkGetPastPresentationTimingGOOGLE"));
    if (timing && !past)
      throw std::runtime_error("Display timing function missing");
    VkSurfaceCapabilitiesKHR caps{};
    vkcheck(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, r.surface, &caps),
            "surface capabilities");
    uint32_t nf = 0;
    vkcheck(vkGetPhysicalDeviceSurfaceFormatsKHR(pd, r.surface, &nf, nullptr), "formats");
    if (!nf)
      throw std::runtime_error("No surface formats");
    std::vector<VkSurfaceFormatKHR> formats(nf);
    vkcheck(vkGetPhysicalDeviceSurfaceFormatsKHR(pd, r.surface, &nf, formats.data()), "formats");
    auto format = formats[0];
    for (auto f : formats)
      if (f.format == VK_FORMAT_R8G8B8A8_UNORM && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        format = f;
    auto size = caps.currentExtent;
    if (size.width == UINT32_MAX) {
      size.width = std::clamp(uint32_t(ANativeWindow_getWidth(r.window)), caps.minImageExtent.width,
                              caps.maxImageExtent.width);
      size.height = std::clamp(uint32_t(ANativeWindow_getHeight(r.window)),
                               caps.minImageExtent.height, caps.maxImageExtent.height);
    }
    if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))
      throw std::runtime_error("Surface cannot be color attachment");
    VkSwapchainCreateInfoKHR sc{};
    sc.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sc.surface = r.surface;
    sc.minImageCount = std::max(2u, caps.minImageCount);
    if (caps.maxImageCount)
      sc.minImageCount = std::min(sc.minImageCount, caps.maxImageCount);
    sc.imageFormat = format.format;
    sc.imageColorSpace = format.colorSpace;
    sc.imageExtent = size;
    sc.imageArrayLayers = 1;
    sc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sc.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sc.preTransform = caps.currentTransform;
    sc.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sc.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sc.clipped = VK_TRUE;
    if (!(caps.supportedCompositeAlpha & sc.compositeAlpha)) {
      for (auto a : {VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
                     VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR})
        if (caps.supportedCompositeAlpha & a) {
          sc.compositeAlpha = a;
          break;
        }
    }
    // Prefer compositor-handled orientation for this correctness prototype.
    // A measured pre-rotation optimization belongs in the later renderer.
    if (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)
      sc.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    vkcheck(vkCreateSwapchainKHR(r.device, &sc, nullptr, &r.chain), "swapchain");
    uint32_t ni = 0;
    vkcheck(vkGetSwapchainImagesKHR(r.device, r.chain, &ni, nullptr), "image count");
    std::vector<VkImage> images(ni);
    vkcheck(vkGetSwapchainImagesKHR(r.device, r.chain, &ni, images.data()), "images");
    VkAttachmentDescription attachment{};
    attachment.format = format.format;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &ref;
    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo pc{};
    pc.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    pc.attachmentCount = 1;
    pc.pAttachments = &attachment;
    pc.subpassCount = 1;
    pc.pSubpasses = &sub;
    pc.dependencyCount = 1;
    pc.pDependencies = &dep;
    vkcheck(vkCreateRenderPass(r.device, &pc, nullptr, &r.pass), "render pass");
    VkSemaphoreCreateInfo sem{};
    sem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    vkcheck(vkCreateSemaphore(r.device, &sem, nullptr, &r.acquired), "acquire semaphore");
    for (auto image : images) {
      VkImageViewCreateInfo vi{};
      vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
      vi.image = image;
      vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
      vi.format = format.format;
      vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      VkImageView v{};
      vkcheck(vkCreateImageView(r.device, &vi, nullptr, &v), "view");
      r.views.push_back(v);
      VkFramebufferCreateInfo fb{};
      fb.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
      fb.renderPass = r.pass;
      fb.attachmentCount = 1;
      fb.pAttachments = &r.views.back();
      fb.width = size.width;
      fb.height = size.height;
      fb.layers = 1;
      VkFramebuffer b{};
      vkcheck(vkCreateFramebuffer(r.device, &fb, nullptr, &b), "framebuffer");
      r.buffers.push_back(b);
      VkSemaphore s{};
      vkcheck(vkCreateSemaphore(r.device, &sem, nullptr, &s), "present semaphore");
      r.ready.push_back(s);
    }
    VkPipelineLayoutCreateInfo lc{};
    lc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    vkcheck(vkCreatePipelineLayout(r.device, &lc, nullptr, &r.layout), "layout");
    r.pipeline = makeTriangle(r.device, r.pass, r.layout, size.width, size.height);
    VkCommandPoolCreateInfo cpc{};
    cpc.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpc.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpc.queueFamilyIndex = family;
    vkcheck(vkCreateCommandPool(r.device, &cpc, nullptr, &r.pool), "pool");
    VkCommandBufferAllocateInfo ca{};
    ca.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ca.commandPool = r.pool;
    ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ca.commandBufferCount = 1;
    VkCommandBuffer cmd{};
    vkcheck(vkAllocateCommandBuffers(r.device, &ca, &cmd), "command buffer");
    VkQueryPoolCreateInfo qp{};
    qp.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    qp.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qp.queryCount = 2;
    vkcheck(vkCreateQueryPool(r.device, &qp, nullptr, &r.query), "query pool");
    VkFenceCreateInfo fi{};
    fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    vkcheck(vkCreateFence(r.device, &fi, nullptr, &r.fence), "fence");
    std::vector<std::string> samples, presented;
    std::set<uint32_t> seen;
    auto collectPast = [&]() {
      if (!timing)
        return;
      uint32_t n = 0;
      vkcheck(past(r.device, r.chain, &n, nullptr), "timing count");
      if (!n)
        return;
      std::vector<VkPastPresentationTimingGOOGLE> pts(n);
      auto res = past(r.device, r.chain, &n, pts.data());
      if (res != VK_SUCCESS && res != VK_INCOMPLETE)
        vkcheck(res, "past timing");
      for (uint32_t i = 0; i < n; ++i)
        if (seen.insert(pts[i].presentID).second) {
          Json j;
          j.num("id", pts[i].presentID);
          j.num("actual_ns", pts[i].actualPresentTime);
          j.num("earliest_ns", pts[i].earliestPresentTime);
          j.num("margin_ns", pts[i].presentMargin);
          presented.push_back(j.done());
        }
    };
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto deadline = start;
    unsigned submitted = 0;
    unsigned suboptimal = 0;
    for (unsigned frame = 0; frame < frames && !cancelled; ++frame) {
      std::this_thread::sleep_until(deadline);
      const auto now = Clock::now();
      deadline = std::max(deadline + std::chrono::nanoseconds(16666667), now);
      uint32_t index = 0;
      auto acquire = vkAcquireNextImageKHR(r.device, r.chain, 1000000000ULL, r.acquired,
                                           VK_NULL_HANDLE, &index);
      if (acquire == VK_SUBOPTIMAL_KHR)
        ++suboptimal;
      else
        vkcheck(acquire, "acquire");
      vkcheck(vkResetCommandBuffer(cmd, 0), "reset command");
      VkCommandBufferBeginInfo begin{};
      begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
      vkcheck(vkBeginCommandBuffer(cmd, &begin), "begin command");
      vkCmdResetQueryPool(cmd, r.query, 0, 2);
      vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, r.query, 0);
      VkClearValue clear{};
      clear.color.float32[0] = 0.02f;
      clear.color.float32[1] = 0.03f;
      clear.color.float32[2] = 0.06f;
      clear.color.float32[3] = 1;
      VkRenderPassBeginInfo rb{};
      rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
      rb.renderPass = r.pass;
      rb.framebuffer = r.buffers[index];
      rb.renderArea = {{0, 0}, size};
      rb.clearValueCount = 1;
      rb.pClearValues = &clear;
      vkCmdBeginRenderPass(cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
      vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r.pipeline);
      vkCmdDraw(cmd, 3, 1, 0, 0);
      vkCmdEndRenderPass(cmd);
      vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, r.query, 1);
      vkcheck(vkEndCommandBuffer(cmd), "end command");
      VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
      VkSubmitInfo si{};
      si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
      si.waitSemaphoreCount = 1;
      si.pWaitSemaphores = &r.acquired;
      si.pWaitDstStageMask = &waitStage;
      si.commandBufferCount = 1;
      si.pCommandBuffers = &cmd;
      si.signalSemaphoreCount = 1;
      si.pSignalSemaphores = &r.ready[index];
      vkcheck(vkQueueSubmit(queue, 1, &si, r.fence), "submit");
      VkPresentTimeGOOGLE time{frame + 1, 0};
      VkPresentTimesInfoGOOGLE times{};
      times.sType = VK_STRUCTURE_TYPE_PRESENT_TIMES_INFO_GOOGLE;
      times.swapchainCount = 1;
      times.pTimes = &time;
      VkPresentInfoKHR pi{};
      pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
      pi.pNext = timing ? &times : nullptr;
      pi.waitSemaphoreCount = 1;
      pi.pWaitSemaphores = &r.ready[index];
      pi.swapchainCount = 1;
      pi.pSwapchains = &r.chain;
      pi.pImageIndices = &index;
      auto res = vkQueuePresentKHR(queue, &pi);
      if (res == VK_SUBOPTIMAL_KHR)
        ++suboptimal;
      else
        vkcheck(res, "present");
      ++submitted;
      vkcheck(vkWaitForFences(r.device, 1, &r.fence, VK_TRUE, 5000000000ULL), "render fence");
      uint64_t ticks[2]{};
      vkcheck(vkGetQueryPoolResults(r.device, r.query, 0, 2, sizeof(ticks), ticks, sizeof(uint64_t),
                                    VK_QUERY_RESULT_64_BIT),
              "query");
      const auto bits = queues[family].timestampValidBits;
      const auto mask = bits == 64 ? UINT64_MAX : ((1ULL << bits) - 1);
      Json sample;
      sample.num("id", frame + 1);
      sample.num("gpu_ms",
                 double((ticks[1] - ticks[0]) & mask) * props.limits.timestampPeriod / 1e6);
      sample.num("cpu_frame_start_ns",
                 std::chrono::duration_cast<std::chrono::nanoseconds>(now - start).count());
      sample.flag("warmup", frame < 10);
      samples.push_back(sample.done());
      vkcheck(vkResetFences(r.device, 1, &r.fence), "reset fence");
      collectPast();
    }
    vkcheck(vkDeviceWaitIdle(r.device), "drain");
    collectPast();
    Json j;
    j.str("workload", "onscreen interpolated triangle; FIFO; target 60; absolute CPU pacing; one "
                      "render in flight");
    j.num("width", size.width);
    j.num("height", size.height);
    j.num("swapchain_images", ni);
    j.num("pre_transform", sc.preTransform);
    j.num("surface_current_transform", caps.currentTransform);
    j.num("submitted", submitted);
    j.num("suboptimal_events", suboptimal);
    j.flag("cancelled", cancelled);
    j.flag("google_display_timing_enabled", timing);
    j.raw("gpu_samples", array(samples));
    j.raw("presentation_records", array(presented));
    j.str(
        "limitations",
        "Five-second correctness/presentation smoke test. Not a sustained gameplay benchmark. No "
        "Swappy integration, motion, streaming, or TPU load. Final presentation records may arrive "
        "after collection ends. Surface loss aborts this bounded test; reopen to recreate.");
    return j.done();
  } catch (const std::exception &e) {
    Json j;
    j.str("error", e.what());
    return j.done();
  }
}
} // namespace
} // namespace lab
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_hw_LabActivity_present(JNIEnv *env, jclass,
                                                                               jobject surface,
                                                                               jint frames) {
  if (frames < 1 || frames > 600)
    return env->NewStringUTF("{\"error\":\"frames outside 1..600\"}");
  return env->NewStringUTF(lab::screen(env, surface, static_cast<unsigned>(frames)).c_str());
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_hw_LabActivity_cancelPresent(JNIEnv *,
                                                                                  jclass) {
  lab::cancelled = true;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_hw_LabActivity_resetPresent(JNIEnv *, jclass) {
  lab::cancelled = false;
}
