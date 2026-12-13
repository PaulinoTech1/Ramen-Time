#pragma once
// RT-11 (B): lossless index building for static triangle lists.
//
// The static caches store unindexed triangle lists of 32-byte CompactLitVertex.
// buildStaticIndex() finds vertices whose 32 bytes are identical and stores each
// distinct vertex once, with a 32-bit index per original vertex. Expanding the
// indices reproduces the original list byte for byte, so the triangles, their
// order and every attribute are unchanged: no quantization is added here.
// Used only behind debug.ramen.indexed_static (default OFF).
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace ramen {

struct StaticIndexKey {
  std::uint64_t w[4]{};
  bool operator==(const StaticIndexKey& o) const {
    return w[0] == o.w[0] && w[1] == o.w[1] && w[2] == o.w[2] && w[3] == o.w[3];
  }
};
struct StaticIndexKeyHash {
  std::size_t operator()(const StaticIndexKey& k) const noexcept {
    std::uint64_t h = 1469598103934665603ull;
    for (std::uint64_t x : k.w) { h ^= x; h *= 1099511628211ull; }
    return static_cast<std::size_t>(h);
  }
};

// vertexBytes must be 32. uniqueOut receives the distinct vertices in order of
// first appearance; indicesOut receives one index per input vertex.
template <class V>
void buildStaticIndex(const std::vector<V>& in, std::vector<V>& uniqueOut, std::vector<std::uint32_t>& indicesOut) {
  static_assert(sizeof(V) == 32, "static index key assumes 32-byte vertices");
  uniqueOut.clear();
  indicesOut.clear();
  indicesOut.reserve(in.size());
  std::unordered_map<StaticIndexKey, std::uint32_t, StaticIndexKeyHash> seen;
  seen.reserve(in.size());
  for (const V& v : in) {
    StaticIndexKey k;
    std::memcpy(k.w, &v, 32);
    auto it = seen.find(k);
    if (it != seen.end() && std::memcmp(&uniqueOut[it->second], &v, 32) == 0) {
      indicesOut.push_back(it->second);
      continue;
    }
    const auto id = static_cast<std::uint32_t>(uniqueOut.size());
    uniqueOut.push_back(v);
    if (it == seen.end()) seen.emplace(k, id);
    indicesOut.push_back(id);
  }
}

// True when expanding indices gives exactly the input bytes.
template <class V>
bool staticIndexLossless(const std::vector<V>& in, const std::vector<V>& unique, const std::vector<std::uint32_t>& indices) {
  if (indices.size() != in.size()) return false;
  for (std::size_t i = 0; i < in.size(); ++i) {
    if (indices[i] >= unique.size()) return false;
    if (std::memcmp(&in[i], &unique[indices[i]], sizeof(V)) != 0) return false;
  }
  return true;
}

}  // namespace ramen
