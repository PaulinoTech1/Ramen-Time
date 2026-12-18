#pragma once
#include <vulkan/vulkan_core.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace ramen {

inline VkPipelineCache loadPipelineCache(VkDevice device, const char* path) {
  if (!device) return VK_NULL_HANDLE;
  static constexpr size_t kMaxCacheBytes = 64u * 1024u * 1024u;
  std::vector<uint8_t> data;
  if (path && *path) {
    FILE* fp = std::fopen(path, "rb");
    if (fp) {
      if (std::fseek(fp, 0, SEEK_END) == 0) {
        const long size = std::ftell(fp);
        if (size > 0 && static_cast<size_t>(size) <= kMaxCacheBytes && std::fseek(fp, 0, SEEK_SET) == 0) {
          data.resize(static_cast<size_t>(size));
          if (std::fread(data.data(), 1, data.size(), fp) != data.size()) {
            data.clear();
          }
        }
      }
      std::fclose(fp);
    }
  }
  VkPipelineCacheCreateInfo ci{};
  ci.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
  if (!data.empty()) {
    ci.initialDataSize = data.size();
    ci.pInitialData = data.data();
  }
  VkPipelineCache cache = VK_NULL_HANDLE;
  if (vkCreatePipelineCache(device, &ci, nullptr, &cache) == VK_SUCCESS) {
    return cache;
  }
  if (!data.empty()) {
    VkPipelineCacheCreateInfo empty{};
    empty.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
    if (vkCreatePipelineCache(device, &empty, nullptr, &cache) == VK_SUCCESS) {
      return cache;
    }
  }
  return VK_NULL_HANDLE;
}

inline void saveAndDestroyPipelineCache(VkDevice device, VkPipelineCache& cache, const char* path) {
  if (!device || cache == VK_NULL_HANDLE) return;
  static constexpr size_t kMaxCacheBytes = 64u * 1024u * 1024u;
  if (path && *path) {
    size_t dataSize = 0;
    if (vkGetPipelineCacheData(device, cache, &dataSize, nullptr) == VK_SUCCESS &&
        dataSize > 0 && dataSize <= kMaxCacheBytes) {
      std::vector<uint8_t> data(dataSize);
      if (vkGetPipelineCacheData(device, cache, &dataSize, data.data()) == VK_SUCCESS && dataSize > 0) {
        const std::string tmpPath = std::string(path) + ".tmp";
        FILE* fp = std::fopen(tmpPath.c_str(), "wb");
        if (fp) {
          const size_t written = std::fwrite(data.data(), 1, dataSize, fp);
          const int closed = std::fclose(fp);
          if (written == dataSize && closed == 0) {
            std::rename(tmpPath.c_str(), path);
          } else {
            std::remove(tmpPath.c_str());
          }
        }
      }
    }
  }
  vkDestroyPipelineCache(device, cache, nullptr);
  cache = VK_NULL_HANDLE;
}

}  // namespace ramen
