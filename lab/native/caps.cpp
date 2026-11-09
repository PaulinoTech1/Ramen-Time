#include "json.h"
#include "probe.h"
#include <algorithm>
#include <asm/hwcap.h>
#include <cstring>
#include <stdexcept>
#include <sys/auxv.h>
#include <unistd.h>
#include <vulkan/vulkan_core.h>
namespace lab {
void check(VkResult r, const char *op) {
  if (r != VK_SUCCESS)
    throw std::runtime_error(std::string(op) + ": VkResult " + std::to_string(r));
}
std::string version(uint32_t v) {
  return std::to_string(VK_API_VERSION_MAJOR(v)) + "." + std::to_string(VK_API_VERSION_MINOR(v)) +
         "." + std::to_string(VK_API_VERSION_PATCH(v));
}
std::string capabilities() {
  VkInstance instance = VK_NULL_HANDLE;
  try {
    uint32_t loader = VK_API_VERSION_1_0;
    auto enumerate = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
        vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceVersion"));
    if (enumerate)
      check(enumerate(&loader), "instance version");
    if (loader < VK_API_VERSION_1_1)
      throw std::runtime_error("Probe requires Vulkan 1.1");
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "Ramen Hardware Lab";
    app.apiVersion = std::min(loader, VK_API_VERSION_1_4);
    VkInstanceCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.pApplicationInfo = &app;
    check(vkCreateInstance(&ci, nullptr, &instance), "create instance");
    uint32_t count = 0;
    check(vkEnumeratePhysicalDevices(instance, &count, nullptr), "device count");
    std::vector<VkPhysicalDevice> devices(count);
    check(vkEnumeratePhysicalDevices(instance, &count, devices.data()), "devices");
    Json root;
    root.num("schema", 1);
    root.num("uid", getuid());
    root.str("loader_api", version(loader));
    root.str("query_scope", "ordinary process; advertised features are not execution tests");
    uint32_t layersCount = 0;
    check(vkEnumerateInstanceLayerProperties(&layersCount, nullptr), "layer count");
    std::vector<VkLayerProperties> layers(layersCount);
    check(vkEnumerateInstanceLayerProperties(&layersCount, layers.data()), "layers");
    std::vector<std::string> layerNames;
    for (const auto &layer : layers)
      layerNames.push_back(quote(layer.layerName));
    root.raw("instance_layers", array(layerNames));
    Json cpu;
    cpu.num("hwcap", getauxval(AT_HWCAP));
    cpu.num("hwcap2", getauxval(AT_HWCAP2));
    cpu.flag("asimd", getauxval(AT_HWCAP) & HWCAP_ASIMD);
    cpu.flag("fp", getauxval(AT_HWCAP) & HWCAP_FP);
    root.raw("cpu_elf_auxv", cpu.done());
    std::vector<std::string> results;
    for (auto pd : devices) {
      VkPhysicalDeviceProperties p{};
      vkGetPhysicalDeviceProperties(pd, &p);
      Json d;
      d.str("name", p.deviceName);
      d.str("api", version(p.apiVersion));
      d.num("api_raw", p.apiVersion);
      d.num("driver_raw", p.driverVersion);
      d.num("vendor_id", p.vendorID);
      d.num("device_id", p.deviceID);
      d.str("pipeline_cache_uuid", hex(p.pipelineCacheUUID, VK_UUID_SIZE));
      VkPhysicalDeviceIDProperties ids{};
      ids.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
      VkPhysicalDeviceSubgroupProperties subgroup{};
      subgroup.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;
      VkPhysicalDeviceProperties2 props{};
      props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
      props.pNext = &ids;
      ids.pNext = &subgroup;
      vkGetPhysicalDeviceProperties2(pd, &props);
      d.str("device_uuid", hex(ids.deviceUUID, VK_UUID_SIZE));
      d.str("driver_uuid", hex(ids.driverUUID, VK_UUID_SIZE));
      if (p.apiVersion >= VK_API_VERSION_1_2) {
        VkPhysicalDeviceVulkan12Properties pr{};
        pr.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES;
        props.pNext = &pr;
        vkGetPhysicalDeviceProperties2(pd, &props);
        d.str("driver_name", pr.driverName);
        d.str("driver_info", pr.driverInfo);
        d.num("driver_id", pr.driverID);
        d.num("max_timeline_semaphore_difference", pr.maxTimelineSemaphoreValueDifference);
        VkPhysicalDeviceMaintenance3Properties m{};
        m.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_3_PROPERTIES;
        props.pNext = &m;
        vkGetPhysicalDeviceProperties2(pd, &props);
        d.num("max_allocation_bytes", m.maxMemoryAllocationSize);
        d.num("max_per_set_descriptors", m.maxPerSetDescriptors);
      }
      Json sg;
      sg.num("size", subgroup.subgroupSize);
      sg.num("stages", subgroup.supportedStages);
      sg.num("operations", subgroup.supportedOperations);
      sg.flag("quad_all_stages", subgroup.quadOperationsInAllStages);
      d.raw("subgroup", sg.done());
      Json limits;
#include "limits.inc"
      d.raw("limits", limits.done());
      uint32_t ec = 0;
      check(vkEnumerateDeviceExtensionProperties(pd, nullptr, &ec, nullptr), "extension count");
      std::vector<VkExtensionProperties> extensions(ec);
      check(vkEnumerateDeviceExtensionProperties(pd, nullptr, &ec, extensions.data()),
            "extensions");
      std::vector<std::string> ex;
      for (const auto &e : extensions)
        ex.push_back(quote(e.extensionName));
      d.raw("extensions", array(ex));
      auto has = [&](const char *name) {
        return std::any_of(extensions.begin(), extensions.end(),
                           [&](const auto &e) { return std::strcmp(e.extensionName, name) == 0; });
      };
      Json features;
#include "features.inc"
      if (has(VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME)) {
        VkPhysicalDeviceFragmentShadingRateFeaturesKHR f{};
        f.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR;
        VkPhysicalDeviceFeatures2 query{};
        query.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        query.pNext = &f;
        vkGetPhysicalDeviceFeatures2(pd, &query);
        Json j;
        j.flag("pipeline", f.pipelineFragmentShadingRate);
        j.flag("primitive", f.primitiveFragmentShadingRate);
        j.flag("attachment", f.attachmentFragmentShadingRate);
        features.raw("fragment_shading_rate", j.done());
        VkPhysicalDeviceFragmentShadingRatePropertiesKHR pr{};
        pr.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_PROPERTIES_KHR;
        props.pNext = &pr;
        vkGetPhysicalDeviceProperties2(pd, &props);
        Json r;
        r.num("min_texel_width", pr.minFragmentShadingRateAttachmentTexelSize.width);
        r.num("min_texel_height", pr.minFragmentShadingRateAttachmentTexelSize.height);
        r.num("max_fragment_width", pr.maxFragmentSize.width);
        r.num("max_fragment_height", pr.maxFragmentSize.height);
        d.raw("shading_rate_properties", r.done());
      }
      if (has(VK_EXT_SUBPASS_MERGE_FEEDBACK_EXTENSION_NAME)) {
        VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT f{};
        f.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBPASS_MERGE_FEEDBACK_FEATURES_EXT;
        VkPhysicalDeviceFeatures2 query{};
        query.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        query.pNext = &f;
        vkGetPhysicalDeviceFeatures2(pd, &query);
        features.flag("subpass_merge_feedback", f.subpassMergeFeedback);
      }
      d.raw("features", features.done());
      VkPhysicalDeviceMemoryProperties mem{};
      vkGetPhysicalDeviceMemoryProperties(pd, &mem);
      std::vector<std::string> heaps, types;
      for (uint32_t i = 0; i < mem.memoryHeapCount; ++i) {
        Json h;
        h.num("bytes", mem.memoryHeaps[i].size);
        h.num("flags", mem.memoryHeaps[i].flags);
        heaps.push_back(h.done());
      }
      for (uint32_t i = 0; i < mem.memoryTypeCount; ++i) {
        Json t;
        t.num("heap", mem.memoryTypes[i].heapIndex);
        t.num("flags", mem.memoryTypes[i].propertyFlags);
        types.push_back(t.done());
      }
      d.raw("memory_heaps", array(heaps));
      d.raw("memory_types", array(types));
      if (has(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME)) {
        VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
        budget.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
        VkPhysicalDeviceMemoryProperties2 mp{};
        mp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
        mp.pNext = &budget;
        vkGetPhysicalDeviceMemoryProperties2(pd, &mp);
        std::vector<std::string> budgets;
        for (uint32_t i = 0; i < mp.memoryProperties.memoryHeapCount; ++i) {
          Json j;
          j.num("budget_bytes", budget.heapBudget[i]);
          j.num("usage_bytes", budget.heapUsage[i]);
          budgets.push_back(j.done());
        }
        d.raw("memory_budget_snapshot", array(budgets));
      }
      uint32_t qc = 0;
      vkGetPhysicalDeviceQueueFamilyProperties(pd, &qc, nullptr);
      std::vector<VkQueueFamilyProperties> qs(qc);
      vkGetPhysicalDeviceQueueFamilyProperties(pd, &qc, qs.data());
      std::vector<std::string> queues;
      for (const auto &q : qs) {
        Json j;
        j.num("flags", q.queueFlags);
        j.num("count", q.queueCount);
        j.num("timestamp_bits", q.timestampValidBits);
        queues.push_back(j.done());
      }
      d.raw("queues", array(queues));
      struct Format {
        VkFormat id;
        const char *name;
      };
      const Format formats[] = {
#include "formats.inc"
      };
      std::vector<std::string> fs;
      for (const auto &f : formats) {
        VkFormatProperties fp{};
        vkGetPhysicalDeviceFormatProperties(pd, f.id, &fp);
        if (!(fp.linearTilingFeatures | fp.optimalTilingFeatures | fp.bufferFeatures))
          continue;
        Json j;
        j.str("name", f.name);
        j.num("id", f.id);
        j.num("linear", fp.linearTilingFeatures);
        j.num("optimal", fp.optimalTilingFeatures);
        j.num("buffer", fp.bufferFeatures);
        fs.push_back(j.done());
      }
      d.raw("formats_nonzero", array(fs));
      results.push_back(d.done());
    }
    root.raw("devices", array(results));
    vkDestroyInstance(instance, nullptr);
    return root.done();
  } catch (const std::exception &e) {
    if (instance)
      vkDestroyInstance(instance, nullptr);
    Json j;
    j.str("error", e.what());
    return j.done();
  }
}
} // namespace lab
