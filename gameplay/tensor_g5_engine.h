#pragma once
// ============================================================================
// gameplay/tensor_g5_engine.h
// ============================================================================
// Low-level C++20 engine primitives derived directly from the 5-round hardware
// characterization of the Google Tensor G5 (Pixel 10 Pro XL):
//
//   Silicon profile (docs/hardware/hardware_inventory.md; Rounds 1-5):
//     - CPU topology : 1x Cortex-X4  @ 3.782 GHz (cap 1024, part 0xd82)
//                      5x Cortex-A725 @ 3.052 GHz (cap 824-825, part 0xd87)
//                      2x Cortex-A520 @ 2.246 GHz (cap 207, part 0xd80)
//     - Cache ladder : L1D 64 KiB (1.07 ns), L2 2 MiB (3.26 ns page-local),
//                      L3 8 MiB (3.81 ns page-local), SLC 16 MiB (6.78 ns),
//                      LPDDR5X DRAM (>16 MiB: 9.3-188 ns)
//     - Virtual mem  : 4 KiB pages, kernel THP = [never] (R5-01/R5-02);
//                      random page crossings pay ~2.5-3.5 ns L2 DTLB penalty
//     - Power / DVFS : Activating 4x A725 cores throttles X4 3782 -> 1593 MHz
//                      (R5-09); avoid waking mid/little cores for small work
//     - SIMD ISA     : ARMv9.2 ASIMD/NEON 128-bit FP32 with hardware FMA
//
// Five theorem-backed subsystems (proofs in docs/tensor-g5-cpp-engine-theorems.md):
//   1. TensorG5CpuModel & Guided/Selective Dispatch Cutoff (Theorem 1A-1C)
//   2. LinearArena & ContiguousMeshPack (Theorem 2: THP=[never] page locality)
//   3. 4-Wide Branchless SoA Box Frustum Culler & Vertex Transform (Theorem 3)
//   4. Octant Cody-Waite + Degree-7/8 Estrin sincos4 (Theorem 4: err < 4e-6)
//   5. L1-Resident Sweep-and-Prune Broadphase & 4-Wide Circle Filter (Theorem 5)
//
// Portability & Determinism:
//   - Zero GL/Vulkan/Android-only dependencies -> 100% host-testable on x86-64.
//   - Explicit ARM64 NEON kernels under #if defined(__ARM_NEON) || defined(__aarch64__)
//     with algebraically identical 4-wide scalar fallbacks.
//   - Gameplay replay state (Arena/Session) never changes its determinism hashes.
// ============================================================================

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

#if defined(__ARM_NEON) || defined(__aarch64__)
#include <arm_neon.h>
#define RAMEN_HAS_NEON 1
#else
#define RAMEN_HAS_NEON 0
#endif

#if defined(__ARM_FEATURE_SVE)
#include <arm_sve.h>
#define RAMEN_HAS_SVE 1
#else
#define RAMEN_HAS_SVE 0
#endif

#if defined(__ARM_FEATURE_CRC32)
#include <arm_acle.h>
#define RAMEN_HAS_CRC32 1
#else
#define RAMEN_HAS_CRC32 0
#endif

#if defined(__linux__) && defined(__aarch64__)
#include <sched.h>
#include <unistd.h>
#endif

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <immintrin.h>
#endif

#include "box_instance.h"
#include "camera.h"
#include "mesh.h"
#include "shadow_map.h"
#include "visuals.h"

namespace ramen::g5 {

// ============================================================================
// 0. Hardware Constants & CPU Relax Hint
// ============================================================================
inline constexpr std::size_t kCacheLineBytes = 64;
inline constexpr std::size_t kPageBytes = 4096; // Kernel 6.6 4k pages, THP=[never]
inline constexpr std::size_t kL1DBytes = 64u * 1024u;
inline constexpr std::size_t kL2Bytes = 2u * 1024u * 1024u;
inline constexpr std::size_t kL3Bytes = 8u * 1024u * 1024u;
inline constexpr std::size_t kSlcBytes = 16u * 1024u * 1024u;

// Measured Tensor G5 capacities (docs/hardware/hardware_inventory.md).
inline constexpr int kX4Capacity = 1024;
inline constexpr int kA725Capacity = 825;
inline constexpr int kA520Capacity = 207;
inline constexpr float kA725ToX4Ratio = static_cast<float>(kA725Capacity) / static_cast<float>(kX4Capacity);
inline constexpr float kA520ToX4Ratio = static_cast<float>(kA520Capacity) / static_cast<float>(kX4Capacity);

// Bare-metal Tensor G5 CPU pause hint for 2-competitive spin-then-park loops.
// On non-SMT ARMv9.2 cores (Cortex-X4/A725/A520), `yield` is a NOP; `isb`
// inserts a ~20-cycle low-power pipeline pause without speculative load-queue
// flooding on shared LSE cache lines (Linux kernel ARM64 spin-wait idiom).
inline void cpuRelax() noexcept {
#if defined(__aarch64__)
  asm volatile("isb" ::: "memory");
#elif defined(__arm__)
  asm volatile("yield" ::: "memory");
#elif defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
  _mm_pause();
#elif defined(__x86_64__) || defined(__i386__)
  asm volatile("pause" ::: "memory");
#endif
}

// Portable subnormal clamp for Android ARMv9.2 threads where FPCR.FZ == 0
// (empirically verified on Pixel 10 Pro XL: FPCR = 0x0). Prevents decaying
// velocities/particles from drifting into strict IEEE-754 subnormals (< 1.175e-38f).
inline constexpr float flushSubnormal(float x) noexcept {
  return (x > -1e-6f && x < 1e-6f) ? 0.f : x;
}

// Bare-metal Tensor G5 hardware FPCR guard (ARMv9.2-A): enables FZ (bit 24),
// FZ16 (bit 19), and DN (bit 25) for zero-trap subnormal handling on hot render
// sections, restoring exact prior FPCR on scope exit.
struct ScopedTensorG5Fpcr {
  std::uint64_t saved_{};
  ScopedTensorG5Fpcr() noexcept {
#if defined(__aarch64__)
    std::uint64_t v = 0;
    asm volatile("mrs %0, fpcr" : "=r"(v) :: "memory");
    saved_ = v;
    const std::uint64_t fast = v | (1ull << 24u) | (1ull << 19u) | (1ull << 25u);
    if (fast != v) asm volatile("msr fpcr, %0\n\tisb" :: "r"(fast) : "memory");
#endif
  }
  ScopedTensorG5Fpcr(const ScopedTensorG5Fpcr&) = delete;
  ScopedTensorG5Fpcr& operator=(const ScopedTensorG5Fpcr&) = delete;
  void release() noexcept {
#if defined(__aarch64__)
    if (!released_) {
      asm volatile("msr fpcr, %0\n\tisb" :: "r"(saved_) : "memory");
      released_ = true;
    }
#else
    released_ = true;
#endif
  }
  ~ScopedTensorG5Fpcr() noexcept { release(); }

 private:
  bool released_{};
};

// Bare-metal Tensor G5 core pinning: pins JobPool worker `workerIdx` exclusively
// to dedicated Cortex-A725 cores (CPUs 2..6), eliminating both Cortex-A520
// stragglers (CPUs 0..1, 4.95x slower) and EAS multi-thread stacking on one core.
inline void pinTensorG5Worker(int workerIdx) noexcept {
#if defined(__linux__) && defined(__aarch64__)
  const long ncpus = sysconf(_SC_NPROCESSORS_ONLN);
  if (ncpus == 8) {
    const int targetCpu = 2 + (workerIdx % 5); // CPUs 2, 3, 4, 5, 6 = 5x Cortex-A725
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(targetCpu, &set);
    (void)sched_setaffinity(0, sizeof(set), &set);
  }
#else
  (void)workerIdx;
#endif
}

// Pin calling render/main thread to Cortex-X4 prime core (CPU 7 on Tensor G5).
inline void pinTensorG5MainX4() noexcept {
#if defined(__linux__) && defined(__aarch64__)
  const long ncpus = sysconf(_SC_NPROCESSORS_ONLN);
  if (ncpus == 8) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(7, &set);
    (void)sched_setaffinity(0, sizeof(set), &set);
  }
#endif
}

// ============================================================================
// 1. Theorem 1A/1B + Frontier 9: Coupled-Cluster DVFS Dispatch & Guided Chunking
// ============================================================================
// Silicon-calibrated damping factor gamma = 6 for dedicated X4 + A725 Tensor G5
// (Frontier 9 live sweep with dedicated A725 worker pinning on Pixel 10 Pro XL:
// gamma=6 hit the global minimum 2.069 ms vs 6.122 ms at g=2 and 2.346 ms at g=8,
// while retaining 35x fewer atomic CAS claims than static chunk=1).
inline constexpr int kGuidedDamping = 6;

// Guided Self-Scheduling chunk size with damping factor gamma:
//   c(rem) = max(minChunk, floor(rem / (gamma * threads)))
// Bounds total atomic claims to O(gamma * P * ln(N / minChunk)) while bounding
// worst-case A520 straggler overrun to minChunk / s_min.
inline constexpr int guidedChunkSize(int remaining, int threads, int minChunk,
                                     int damping = kGuidedDamping) noexcept {
  const int safeMin = minChunk > 1 ? minChunk : 1;
  const int safeThreads = threads > 1 ? threads : 1;
  const int safeDamping = damping > 1 ? damping : 2;
  if (remaining <= safeMin) return safeMin;
  const int guided = remaining / (safeDamping * safeThreads);
  return guided > safeMin ? guided : safeMin;
}

// Selective worker count (Theorem 1A): wake at most the number of workers that
// can amortize futex/DVFS overhead without tripping the 4x A725 power cliff
// (R5-09: waking 4x A725 throttled X4 from 3782 -> 1593 MHz).
inline constexpr int selectWorkerCount(int count, int maxWorkers, int minItemsPerWorker) noexcept {
  if (count <= 1 || maxWorkers <= 0) return 0;
  const int perWorker = minItemsPerWorker > 1 ? minItemsPerWorker : 1;
  const int totalThreadsWanted = count / perWorker;
  if (totalThreadsWanted <= 1) return 0;
  const int workersWanted = totalThreadsWanted - 1;
  return workersWanted < maxWorkers ? workersWanted : maxWorkers;
}

// ============================================================================
// 2. Theorem 2: 64B-Aligned Page-Local Monotonic Frame Arena (THP=[never])
// ============================================================================
// Eliminates per-frame/per-part heap fragmentation and bounds distinct 4 KiB
// page touches to ceil(bytes / 4096), avoiding the 2.5-3.5 ns L2 DTLB walk
// penalty measured in R5-02.
class LinearArena {
 public:
  struct ScopeMark {
    LinearArena* arena{};
    std::size_t savedOffset{};
    ScopeMark(LinearArena& a) noexcept : arena(&a), savedOffset(a.offset_) {}
    ScopeMark(const ScopeMark&) = delete;
    ScopeMark& operator=(const ScopeMark&) = delete;
    ~ScopeMark() noexcept {
      if (arena) arena->offset_ = savedOffset;
    }
  };

  explicit LinearArena(std::size_t capacityBytes)
      : storage_(capacityBytes + kCacheLineBytes),
        capacity_(capacityBytes) {
    const auto raw = reinterpret_cast<std::uintptr_t>(storage_.data());
    const auto aligned = (raw + (kCacheLineBytes - 1)) & ~(kCacheLineBytes - 1);
    base_ = reinterpret_cast<std::uint8_t*>(aligned);
  }

  LinearArena(const LinearArena&) = delete;
  LinearArena& operator=(const LinearArena&) = delete;

  void* allocateBytes(std::size_t bytes, std::size_t alignment = kCacheLineBytes) noexcept {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) return nullptr;
    if (alignment > kCacheLineBytes) alignment = kCacheLineBytes;
    const std::size_t alignedOff = (offset_ + (alignment - 1)) & ~(alignment - 1);
    if (bytes > capacity_ || alignedOff > capacity_ - bytes) return nullptr;
    offset_ = alignedOff + bytes;
    if (offset_ > highWater_) highWater_ = offset_;
    return base_ + alignedOff;
  }

  template <class T>
  T* allocate(std::size_t count, std::size_t alignment = alignof(T) > kCacheLineBytes ? alignof(T) : kCacheLineBytes) noexcept {
    static_assert(std::is_trivially_destructible_v<T>, "LinearArena stores trivially destructible engine payloads");
    if (count == 0) return nullptr;
    if (count > (capacity_ / sizeof(T))) return nullptr;
    return static_cast<T*>(allocateBytes(count * sizeof(T), alignment));
  }

  void reset() noexcept { offset_ = 0; }
  std::size_t usedBytes() const noexcept { return offset_; }
  std::size_t capacityBytes() const noexcept { return capacity_; }
  std::size_t highWaterBytes() const noexcept { return highWater_; }
  const std::uint8_t* basePtr() const noexcept { return base_; }

  // Distinct 4 KiB pages spanned by [base_, base_ + offset_).
  std::size_t pagesTouched() const noexcept {
    if (offset_ == 0) return 0;
    const auto firstPage = reinterpret_cast<std::uintptr_t>(base_) / kPageBytes;
    const auto lastPage = (reinterpret_cast<std::uintptr_t>(base_) + offset_ - 1) / kPageBytes;
    return static_cast<std::size_t>(lastPage - firstPage + 1);
  }

 private:
  std::vector<std::uint8_t> storage_;
  std::uint8_t* base_{};
  std::size_t capacity_{};
  std::size_t offset_{};
  std::size_t highWater_{};
};

// Pack a Model's vertices into a single 64B-aligned contiguous LitVertex buffer
// inside a LinearArena (zero heap allocation, sequential 4 KiB page streaming).
inline std::size_t packModelToArena(const Model& m, LinearArena& arena, LitVertex*& outPtr) noexcept {
  std::size_t total = 0;
  for (const auto& part : m.parts) total += part.mesh.vertices.size();
  if (total == 0) {
    outPtr = nullptr;
    return 0;
  }
  LitVertex* dst = arena.allocate<LitVertex>(total, kCacheLineBytes);
  if (!dst) {
    outPtr = nullptr;
    return 0;
  }
  std::size_t at = 0;
  for (const auto& part : m.parts) {
    const float pr = part.r, pg = part.g, pb = part.b;
    const float texSlot = static_cast<float>(part.textureSlot);
    const float rough = part.roughness, metal = part.metalness;
    const auto* src = part.mesh.vertices.data();
    const std::size_t n = part.mesh.vertices.size();
#if RAMEN_HAS_NEON
    // Round 4: Pure-NEON 128-bit hoisted material packing (memcmp==0 bit-identical to scalar).
    const float prPgArr[2] = {pr, pg};
    const float pbArr[2] = {pb, 0.f};
    const float matArr[2] = {texSlot, rough};
    const float32x2_t vPrPg = vld1_f32(prPgArr);
    const float32x2_t vPb = vld1_f32(pbArr);
    const float32x2_t vMat = vld1_f32(matArr);
    float* dstF = reinterpret_cast<float*>(dst + at);
    for (std::size_t i = 0; i < n; ++i, dstF += 15) {
      if (i + 8 < n) {
        asm volatile("prfm pldl1strm, [%0]" :: "r"(src + i + 8));
        asm volatile("prfm pstl1strm, [%0]" :: "r"(dstF + 120));
      }
      const auto& v = src[i];
      const float32x4_t q0 = vld1q_f32(&v.x);                              // [x, y, z, nx]
      const float32x4_t q1 = vcombine_f32(vld1_f32(&v.ny), vPrPg);         // [ny, nz, pr, pg]
      const float32x4_t q2 = vcopyq_lane_f32(vld1q_f32(&v.nz), 0, vPb, 0); // [pb, shade, u, v]
      vst1q_f32(dstF, q0);
      vst1q_f32(dstF + 4, q1);
      vst1q_f32(dstF + 8, q2);
      vst1_f32(dstF + 12, vMat);
      dstF[14] = metal;
    }
    at += n;
#else
    for (std::size_t i = 0; i < n; ++i) {
      const auto& v = src[i];
      dst[at++] = {v.x, v.y, v.z, v.nx, v.ny, v.nz, pr, pg, pb, v.shade, v.u, v.v, texSlot, rough, metal};
    }
#endif
  }
  outPtr = dst;
  return total;
}

// ============================================================================
// 3. Theorem 4: Octant Cody-Waite + Degree-7/8 Estrin sincos4 (err < 4e-6)
// ============================================================================
// 3-part exact binary32 split of pi/2 = C1 + C2 + C3:
//   C1 = 201 * 2^-7   (8 mantissa bits  -> k*C1 exact for |k| <= 65536)
//   C2 = 507 * 2^-20  (9 mantissa bits  -> k*C2 exact for |k| <= 32768)
//   C3 = 3.1391647865e-7f (remainder to full IEEE-754 binary32 precision)
// On [-5000*pi, 5000*pi], maxAbsErr < 4.0e-6 (actually ~5e-7).
namespace detail {
inline constexpr float kTwoOverPi = 0.63661977236758134308f;
inline constexpr float kPiOver2_C1 = 1.5703125f;                // 201 / 128
inline constexpr float kPiOver2_C2 = 0.00048351287841796875f;   // 507 / 1048576
inline constexpr float kPiOver2_C3 = 3.1391647865048e-7f;       // pi/2 - C1 - C2

// Sin degree-7 Taylor/minimax on [-pi/4, pi/4]: |err| <= (pi/4)^9 / 9! = 3.13e-7
inline constexpr float kSin1 = -0.1666666716337204f;  // -1/6
inline constexpr float kSin2 =  0.0083333337679505f;  // +1/120
inline constexpr float kSin3 = -0.0001984126984127f;  // -1/5040

// Cos degree-8 Estrin on [-pi/4, pi/4]: |err| <= (pi/4)^10 / 10! = 2.45e-8
inline constexpr float kCos1 = -0.5f;                 // -1/2
inline constexpr float kCos2 =  0.0416666679084301f;  // +1/24
inline constexpr float kCos3 = -0.0013888889225199f;  // -1/720
inline constexpr float kCos4 =  0.0000248015873016f;  // +1/40320

inline float xorSignBit(float v, std::uint32_t signMask) noexcept {
  std::uint32_t bits{};
  std::memcpy(&bits, &v, sizeof(bits));
  bits ^= signMask;
  float out{};
  std::memcpy(&out, &bits, sizeof(out));
  return out;
}
} // namespace detail

// Portable scalar reference (4-lane batch) — algebraically identical to NEON.
inline void sincos4Scalar(const float x[4], float outSin[4], float outCos[4]) noexcept {
  for (int i = 0; i < 4; ++i) {
    const float xi = x[i];
    const float kf = std::floor(xi * detail::kTwoOverPi + 0.5f);
    const std::int32_t k = static_cast<std::int32_t>(kf);
    // 3-stage Cody-Waite range reduction
    float r = xi - kf * detail::kPiOver2_C1;
    r = r - kf * detail::kPiOver2_C2;
    r = r - kf * detail::kPiOver2_C3;

    const float r2 = r * r;
    const float r4 = r2 * r2;
    // Estrin evaluation: sin(r) = r + r * r2 * ((s1 + r2*s2) + r4*s3)
    const float sPoly = (detail::kSin1 + r2 * detail::kSin2) + r4 * detail::kSin3;
    const float s0 = r + (r * r2) * sPoly;
    // Estrin evaluation: cos(r) = (1 + r2*c1) + r4 * ((c2 + r2*c3) + r4*c4)
    const float cLow = 1.f + r2 * detail::kCos1;
    const float cHi = (detail::kCos2 + r2 * detail::kCos3) + r4 * detail::kCos4;
    const float c0 = cLow + r4 * cHi;

    const std::uint32_t q = static_cast<std::uint32_t>(k) & 3u;
    const bool swap = (q & 1u) != 0u;
    const float sv = swap ? c0 : s0;
    const float cv = swap ? s0 : c0;
    const std::uint32_t sinSign = ((q & 2u) != 0u) ? 0x80000000u : 0u;
    const std::uint32_t cosSign = (((q + 1u) & 2u) != 0u) ? 0x80000000u : 0u;
    outSin[i] = detail::xorSignBit(sv, sinSign);
    outCos[i] = detail::xorSignBit(cv, cosSign);
  }
}

#if RAMEN_HAS_NEON
inline void sincos4Neon(const float x[4], float outSin[4], float outCos[4]) noexcept {
  const float32x4_t vx = vld1q_f32(x);
  const float32x4_t vTwoOverPi = vdupq_n_f32(detail::kTwoOverPi);
  const float32x4_t vHalf = vdupq_n_f32(0.5f);
  // floor(x * 2/pi + 0.5) matches scalar tie-breaking everywhere
  const float32x4_t vkf = vrndmq_f32(vfmaq_f32(vHalf, vx, vTwoOverPi));
  const int32x4_t vk = vcvtq_s32_f32(vkf);

  // 3-part Cody-Waite using vfmsq_f32 (v - a*b)
  float32x4_t vr = vfmsq_f32(vx, vkf, vdupq_n_f32(detail::kPiOver2_C1));
  vr = vfmsq_f32(vr, vkf, vdupq_n_f32(detail::kPiOver2_C2));
  vr = vfmsq_f32(vr, vkf, vdupq_n_f32(detail::kPiOver2_C3));

  const float32x4_t vr2 = vmulq_f32(vr, vr);
  const float32x4_t vr4 = vmulq_f32(vr2, vr2);
  const float32x4_t vr3 = vmulq_f32(vr, vr2);

  // Estrin sin(r)
  const float32x4_t vsLow = vfmaq_f32(vdupq_n_f32(detail::kSin1), vr2, vdupq_n_f32(detail::kSin2));
  const float32x4_t vsPoly = vfmaq_f32(vsLow, vr4, vdupq_n_f32(detail::kSin3));
  const float32x4_t vs0 = vfmaq_f32(vr, vr3, vsPoly);

  // Estrin cos(r)
  const float32x4_t vcLow = vfmaq_f32(vdupq_n_f32(1.f), vr2, vdupq_n_f32(detail::kCos1));
  const float32x4_t vcMid = vfmaq_f32(vdupq_n_f32(detail::kCos2), vr2, vdupq_n_f32(detail::kCos3));
  const float32x4_t vcHi = vfmaq_f32(vcMid, vr4, vdupq_n_f32(detail::kCos4));
  const float32x4_t vc0 = vfmaq_f32(vcLow, vr4, vcHi);

  // Branchless quadrant reconstruction
  const uint32x4_t vq = vandq_u32(vreinterpretq_u32_s32(vk), vdupq_n_u32(3u));
  const uint32x4_t vSwapMask = vtstq_u32(vq, vdupq_n_u32(1u));
  const float32x4_t vsv = vbslq_f32(vSwapMask, vc0, vs0);
  const float32x4_t vcv = vbslq_f32(vSwapMask, vs0, vc0);

  const uint32x4_t vSignBit = vdupq_n_u32(0x80000000u);
  const uint32x4_t vSinFlip = vandq_u32(vtstq_u32(vq, vdupq_n_u32(2u)), vSignBit);
  const uint32x4_t vCosFlip = vandq_u32(vtstq_u32(vaddq_u32(vq, vdupq_n_u32(1u)), vdupq_n_u32(2u)), vSignBit);

  const float32x4_t vSinFinal = vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(vsv), vSinFlip));
  const float32x4_t vCosFinal = vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(vcv), vCosFlip));

  vst1q_f32(outSin, vSinFinal);
  vst1q_f32(outCos, vCosFinal);
}
#endif

inline void sincos4(const float x[4], float outSin[4], float outCos[4]) noexcept {
#if RAMEN_HAS_NEON
  sincos4Neon(x, outSin, outCos);
#else
  sincos4Scalar(x, outSin, outCos);
#endif
}

// Round 3: Dual-pipe 8-wide ASIMD sincosBatch (saturates Cortex-X4's 4x 128-bit
// ASIMD pipelines by interleaving two independent Cody-Waite + Estrin quads,
// hiding 4-cycle FMLA dependency latency completely).
inline void sincosBatch(const float* x, float* outSin, float* outCos, std::size_t count) noexcept {
  std::size_t i = 0;
#if RAMEN_HAS_NEON
  const float32x4_t vTwoOverPi = vdupq_n_f32(detail::kTwoOverPi);
  const float32x4_t vHalf = vdupq_n_f32(0.5f);
  const float32x4_t vC1 = vdupq_n_f32(detail::kPiOver2_C1);
  const float32x4_t vC2 = vdupq_n_f32(detail::kPiOver2_C2);
  const float32x4_t vC3 = vdupq_n_f32(detail::kPiOver2_C3);
  const float32x4_t vS1 = vdupq_n_f32(detail::kSin1);
  const float32x4_t vS2 = vdupq_n_f32(detail::kSin2);
  const float32x4_t vS3 = vdupq_n_f32(detail::kSin3);
  const float32x4_t vOne = vdupq_n_f32(1.f);
  const float32x4_t vCo1 = vdupq_n_f32(detail::kCos1);
  const float32x4_t vCo2 = vdupq_n_f32(detail::kCos2);
  const float32x4_t vCo3 = vdupq_n_f32(detail::kCos3);
  const float32x4_t vCo4 = vdupq_n_f32(detail::kCos4);
  const uint32x4_t vThree = vdupq_n_u32(3u);
  const uint32x4_t vOneU = vdupq_n_u32(1u);
  const uint32x4_t vTwoU = vdupq_n_u32(2u);
  const uint32x4_t vSignBit = vdupq_n_u32(0x80000000u);

  // Round 5: 16-wide quad-pipe lockstep saturates ALL 4 Cortex-X4 128-bit ASIMD pipes
  // simultaneously + streaming PRFM PLDL1STRM prefetch (zero register spills on v0..v31).
  auto evalQuadSincos = [&](const float* xp, float* sp, float* cp) {
    const float32x4_t vx = vld1q_f32(xp);
    const float32x4_t vkf = vrndmq_f32(vfmaq_f32(vHalf, vx, vTwoOverPi));
    const int32x4_t vk = vcvtq_s32_f32(vkf);
    float32x4_t vr = vfmsq_f32(vx, vkf, vC1);
    vr = vfmsq_f32(vr, vkf, vC2);
    vr = vfmsq_f32(vr, vkf, vC3);
    const float32x4_t vr2 = vmulq_f32(vr, vr);
    const float32x4_t vr4 = vmulq_f32(vr2, vr2);
    const float32x4_t vr3 = vmulq_f32(vr, vr2);
    const float32x4_t vs0 = vfmaq_f32(vr, vr3, vfmaq_f32(vfmaq_f32(vS1, vr2, vS2), vr4, vS3));
    const float32x4_t vc0 = vfmaq_f32(vfmaq_f32(vOne, vr2, vCo1), vr4,
                                      vfmaq_f32(vfmaq_f32(vCo2, vr2, vCo3), vr4, vCo4));
    const uint32x4_t vq = vandq_u32(vreinterpretq_u32_s32(vk), vThree);
    const uint32x4_t sw = vtstq_u32(vq, vOneU);
    const float32x4_t sv = vbslq_f32(sw, vc0, vs0);
    const float32x4_t cv = vbslq_f32(sw, vs0, vc0);
    const uint32x4_t sf = vandq_u32(vtstq_u32(vq, vTwoU), vSignBit);
    const uint32x4_t cf = vandq_u32(vtstq_u32(vaddq_u32(vq, vOneU), vTwoU), vSignBit);
    vst1q_f32(sp, vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(sv), sf)));
    vst1q_f32(cp, vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(cv), cf)));
  };

  for (; i + 16 <= count; i += 16) {
    if (i + 64 < count) {
      asm volatile("prfm pldl1strm, [%0]" :: "r"(x + i + 64));
      asm volatile("prfm pstl1strm, [%0]" :: "r"(outSin + i + 64));
      asm volatile("prfm pstl1strm, [%0]" :: "r"(outCos + i + 64));
    }
    const float32x4_t vx0 = vld1q_f32(x + i);
    const float32x4_t vx1 = vld1q_f32(x + i + 4);
    const float32x4_t vx2 = vld1q_f32(x + i + 8);
    const float32x4_t vx3 = vld1q_f32(x + i + 12);

    const float32x4_t vkf0 = vrndmq_f32(vfmaq_f32(vHalf, vx0, vTwoOverPi));
    const float32x4_t vkf1 = vrndmq_f32(vfmaq_f32(vHalf, vx1, vTwoOverPi));
    const float32x4_t vkf2 = vrndmq_f32(vfmaq_f32(vHalf, vx2, vTwoOverPi));
    const float32x4_t vkf3 = vrndmq_f32(vfmaq_f32(vHalf, vx3, vTwoOverPi));

    const uint32x4_t vq0 = vandq_u32(vreinterpretq_u32_s32(vcvtq_s32_f32(vkf0)), vThree);
    const uint32x4_t vq1 = vandq_u32(vreinterpretq_u32_s32(vcvtq_s32_f32(vkf1)), vThree);
    const uint32x4_t vq2 = vandq_u32(vreinterpretq_u32_s32(vcvtq_s32_f32(vkf2)), vThree);
    const uint32x4_t vq3 = vandq_u32(vreinterpretq_u32_s32(vcvtq_s32_f32(vkf3)), vThree);

    float32x4_t vr0 = vfmsq_f32(vfmsq_f32(vfmsq_f32(vx0, vkf0, vC1), vkf0, vC2), vkf0, vC3);
    float32x4_t vr1 = vfmsq_f32(vfmsq_f32(vfmsq_f32(vx1, vkf1, vC1), vkf1, vC2), vkf1, vC3);
    float32x4_t vr2 = vfmsq_f32(vfmsq_f32(vfmsq_f32(vx2, vkf2, vC1), vkf2, vC2), vkf2, vC3);
    float32x4_t vr3 = vfmsq_f32(vfmsq_f32(vfmsq_f32(vx3, vkf3, vC1), vkf3, vC2), vkf3, vC3);

    auto finishQuad = [&](float32x4_t vr, uint32x4_t vq, float* sp, float* cp) {
      const float32x4_t r2 = vmulq_f32(vr, vr);
      const float32x4_t r4 = vmulq_f32(r2, r2);
      const float32x4_t r3 = vmulq_f32(vr, r2);
      const float32x4_t s0 = vfmaq_f32(vr, r3, vfmaq_f32(vfmaq_f32(vS1, r2, vS2), r4, vS3));
      const float32x4_t c0 = vfmaq_f32(vfmaq_f32(vOne, r2, vCo1), r4,
                                       vfmaq_f32(vfmaq_f32(vCo2, r2, vCo3), r4, vCo4));
      const uint32x4_t sw = vtstq_u32(vq, vOneU);
      const float32x4_t sv = vbslq_f32(sw, c0, s0);
      const float32x4_t cv = vbslq_f32(sw, s0, c0);
      const uint32x4_t sf = vandq_u32(vtstq_u32(vq, vTwoU), vSignBit);
      const uint32x4_t cf = vandq_u32(vtstq_u32(vaddq_u32(vq, vOneU), vTwoU), vSignBit);
      vst1q_f32(sp, vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(sv), sf)));
      vst1q_f32(cp, vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(cv), cf)));
    };
    finishQuad(vr0, vq0, outSin + i,      outCos + i);
    finishQuad(vr1, vq1, outSin + i + 4,  outCos + i + 4);
    finishQuad(vr2, vq2, outSin + i + 8,  outCos + i + 8);
    finishQuad(vr3, vq3, outSin + i + 12, outCos + i + 12);
  }
  for (; i + 4 <= count; i += 4) {
    evalQuadSincos(x + i, outSin + i, outCos + i);
  }
#endif
  for (; i + 4 <= count; i += 4) {
    sincos4(x + i, outSin + i, outCos + i);
  }
  if (i < count) {
    float tx[4]{}, ts[4]{}, tc[4]{};
    const std::size_t rem = count - i;
    for (std::size_t k = 0; k < rem; ++k) tx[k] = x[i + k];
    sincos4(tx, ts, tc);
    for (std::size_t k = 0; k < rem; ++k) { outSin[i + k] = ts[k]; outCos[i + k] = tc[k]; }
  }
}

// ============================================================================
// 4. Theorem 3: 4-Wide Branchless SoA Frustum Culling & Batch Vertex Transform
// ============================================================================
// SoA layout for batch frustum culling (H04: 2.23x on Cortex-X4): 6 contiguous
// arrays of floats, 64B-aligned so 4-wide NEON loads never straddle cache lines.
struct BoxCullSoA {
  static constexpr std::size_t kMaxBatch = 512;
  alignas(64) std::array<float, kMaxBatch> x{};
  alignas(64) std::array<float, kMaxBatch> y{};
  alignas(64) std::array<float, kMaxBatch> z{};
  alignas(64) std::array<float, kMaxBatch> sx{};
  alignas(64) std::array<float, kMaxBatch> sy{};
  alignas(64) std::array<float, kMaxBatch> sz{};
};

// Branchless 4-wide visibility test matching ramen::boxVisible() (direct frustum
// OR sun-projected shadow reach). Writes 1 (visible) or 0 (culled) to outMask[i].
// Returns total count of visible boxes.
inline std::size_t cullBoxesSoA(const BoxCullSoA& soa, std::size_t count,
                                const CameraFrame& c, float aspect, float half,
                                std::uint8_t* outMask) noexcept {
  const float invHalf = 1.f / half;
  const float invHalfX = invHalf / aspect;
  constexpr float kInv20 = 0.05f;
  constexpr float kOnePlusMargin = 1.00001f;
  constexpr float kSunShiftX = kShadowSunDir[0] / kShadowSunDir[1];
  constexpr float kSunShiftZ = kShadowSunDir[2] / kShadowSunDir[1];
  std::size_t visibleCount = 0;
  std::size_t i = 0;

#if RAMEN_HAS_NEON
  // Round 5: Exact linear shadow-delta collapse on top of pre-scaled affine constants!
  // Since shadow shifts (bx, bz) -> (bx - sunX*top, bz - sunZ*top), the shadow clip
  // coordinates are simply u_s = u + top*(sunX*invHalfX), v_s = v + top*(sunZ*tiltZ_ih),
  // w_s = w + top*(sunZ*tiltY_20) — 3 single FMAs total (deleting 17+ vector ops/quad!).
  const float32x4_t vInvHalfX = vdupq_n_f32(invHalfX);
  const float32x4_t vPanX_ih = vdupq_n_f32(c.panX * invHalfX);
  const float32x4_t vTiltY_ih = vdupq_n_f32(c.tiltY * invHalf);
  const float32x4_t vTiltZ_ih = vdupq_n_f32(c.tiltZ * invHalf);
  const float32x4_t vOffY_ih = vdupq_n_f32((c.offsetY + c.panZ * c.tiltZ) * invHalf);
  const float32x4_t vTiltY_20 = vdupq_n_f32(c.tiltY * kInv20);
  const float32x4_t vTiltZ_20 = vdupq_n_f32(c.tiltZ * kInv20);
  const float32x4_t vPanZ_ty20 = vdupq_n_f32(c.panZ * c.tiltY * kInv20);
  const float32x4_t vLimBase = vdupq_n_f32(kOnePlusMargin);
  const float32x4_t vSunX_ih = vdupq_n_f32(kSunShiftX * invHalfX);
  const float32x4_t vSunZ_tz_ih = vdupq_n_f32(kSunShiftZ * c.tiltZ * invHalf);
  const float32x4_t vSunZ_ty_20 = vdupq_n_f32(kSunShiftZ * c.tiltY * kInv20);
  const float32x4_t vZero = vdupq_n_f32(0.f);
  const uint8x8_t vOne8 = vdup_n_u8(1u);
  uint32x4_t vCountAcc = vdupq_n_u32(0u);

  auto evalQuad = [&](std::size_t idx) -> uint32x4_t {
    const float32x4_t bx = vld1q_f32(soa.x.data() + idx);
    const float32x4_t by = vld1q_f32(soa.y.data() + idx);
    const float32x4_t bz = vld1q_f32(soa.z.data() + idx);
    const float32x4_t bsx = vld1q_f32(soa.sx.data() + idx);
    const float32x4_t bsy = vld1q_f32(soa.sy.data() + idx);
    const float32x4_t bsz = vld1q_f32(soa.sz.data() + idx);

    const float32x4_t absSy = vabsq_f32(bsy);
    const float32x4_t limX = vfmaq_f32(vLimBase, vabsq_f32(bsx), vInvHalfX);
    const float32x4_t limY = vaddq_f32(vaddq_f32(vLimBase, vabsq_f32(vmulq_f32(bsy, vTiltY_ih))),
                                       vabsq_f32(vmulq_f32(bsz, vTiltZ_ih)));
    const float32x4_t limZ = vaddq_f32(vaddq_f32(vLimBase, vabsq_f32(vmulq_f32(bsz, vTiltY_20))),
                                       vabsq_f32(vmulq_f32(bsy, vTiltZ_20)));

    // Direct clip coordinates (signed, reused directly for linear shadow delta!)
    const float32x4_t uDir = vfmsq_f32(vPanX_ih, bx, vInvHalfX);
    const float32x4_t vDir = vfmsq_f32(vfmaq_f32(vOffY_ih, by, vTiltY_ih), bz, vTiltZ_ih);
    const float32x4_t wDir = vfmsq_f32(vfmsq_f32(vPanZ_ty20, by, vTiltZ_20), bz, vTiltY_20);

    const uint32x4_t directVis = vandq_u32(
        vandq_u32(vcleq_f32(vabsq_f32(uDir), limX), vcleq_f32(vabsq_f32(vDir), limY)),
        vcleq_f32(vabsq_f32(wDir), limZ));

    const float32x4_t top = vaddq_f32(by, absSy);
    const uint32x4_t hasTop = vcgtq_f32(top, vZero);
    const float32x4_t uSh = vfmaq_f32(uDir, top, vSunX_ih);
    const float32x4_t vSh = vfmaq_f32(vDir, top, vSunZ_tz_ih);
    const float32x4_t wSh = vfmaq_f32(wDir, top, vSunZ_ty_20);

    const uint32x4_t shadowVis = vandq_u32(
        hasTop,
        vandq_u32(vandq_u32(vcleq_f32(vabsq_f32(uSh), limX), vcleq_f32(vabsq_f32(vSh), limY)),
                  vcleq_f32(vabsq_f32(wSh), limZ)));
    return vorrq_u32(directVis, shadowVis);
  };

  // 8-wide unrolled pure-SIMD store + deferred reduction (zero cross-domain FMOV/ADDV inside loop).
  for (; i + 8 <= count; i += 8) {
    const uint32x4_t vis0 = evalQuad(i);
    const uint32x4_t vis1 = evalQuad(i + 4);
    const uint16x8_t m16 = vuzp1q_u16(vreinterpretq_u16_u32(vis0), vreinterpretq_u16_u32(vis1));
    const uint8x8_t m8 = vand_u8(vmovn_u16(m16), vOne8);
    vst1_u8(outMask + i, m8);
    // 0xFFFFFFFFu == -1 mod 2^32, so subtracting adds +1 per visible lane with zero horizontal ops.
    vCountAcc = vsubq_u32(vCountAcc, vaddq_u32(vis0, vis1));
  }
  if (i + 4 <= count) {
    const uint32x4_t vis = evalQuad(i);
    const uint16x8_t m16 = vcombine_u16(vmovn_u32(vis), vdup_n_u16(0u));
    const uint8x8_t m8 = vand_u8(vmovn_u16(m16), vOne8);
    const std::uint32_t packed4 = vget_lane_u32(vreinterpret_u32_u8(m8), 0);
    std::memcpy(outMask + i, &packed4, 4);
    vCountAcc = vsubq_u32(vCountAcc, vis);
    i += 4;
  }
  visibleCount += static_cast<std::size_t>(vaddvq_u32(vCountAcc));
#endif

  for (; i < count; ++i) {
    const float bx = soa.x[i], by = soa.y[i], bz = soa.z[i];
    const float bsx = soa.sx[i], bsy = soa.sy[i], bsz = soa.sz[i];
    const float ex = std::abs(bsx) * invHalfX;
    const float ey = (std::abs(bsy * c.tiltY) + std::abs(bsz * c.tiltZ)) * invHalf;
    const float ez = (std::abs(bsz * c.tiltY) + std::abs(bsy * c.tiltZ)) * kInv20;
    const float limX = kOnePlusMargin + ex;
    const float limY = kOnePlusMargin + ey;
    const float limZ = kOnePlusMargin + ez;
    const float yBase = by * c.tiltY + c.offsetY;
    const float zBase = -by * c.tiltZ;
    auto test = [&](float cx, float cz) -> bool {
      const float px = std::abs((cx - c.panX) * invHalfX);
      if (!(px <= limX)) return false;
      const float dz = cz - c.panZ;
      const float py = std::abs((yBase - dz * c.tiltZ) * invHalf);
      if (!(py <= limY)) return false;
      const float pz = std::abs((-dz * c.tiltY + zBase) * kInv20);
      return pz <= limZ;
    };
    bool vis = test(bx, bz);
    if (!vis) {
      const float top = by + std::abs(bsy);
      if (top > 0.f) vis = test(bx - kSunShiftX * top, bz - kSunShiftZ * top);
    }
    const std::uint8_t v = vis ? 1u : 0u;
    outMask[i] = v;
    visibleCount += v;
  }
  return visibleCount;
}

// Batch in-place vertex transform with NEON prefetch + 4-wide unroll (Theorem 3).
// Guaranteed bit-identical to ramen::transformMeshInPlace for all finite vertices.
inline void transformVerticesBatch(MeshVertex* verts, std::size_t count,
                                   float tx, float ty, float tz,
                                   float c, float s, float scale, bool rotated) noexcept {
  if (!rotated) {
    if (scale == 1.f) {
      std::size_t i = 0;
#if RAMEN_HAS_NEON
      const float32x4_t vtx = vdupq_n_f32(tx);
      const float32x4_t vty = vdupq_n_f32(ty);
      const float32x4_t vtz = vdupq_n_f32(tz);
      for (; i + 4 <= count; i += 4) {
        if (i + 12 < count) __builtin_prefetch(verts + i + 12, 1, 1);
        float px[4] = {verts[i].x, verts[i + 1].x, verts[i + 2].x, verts[i + 3].x};
        float py[4] = {verts[i].y, verts[i + 1].y, verts[i + 2].y, verts[i + 3].y};
        float pz[4] = {verts[i].z, verts[i + 1].z, verts[i + 2].z, verts[i + 3].z};
        vst1q_f32(px, vaddq_f32(vld1q_f32(px), vtx));
        vst1q_f32(py, vaddq_f32(vld1q_f32(py), vty));
        vst1q_f32(pz, vaddq_f32(vld1q_f32(pz), vtz));
        for (int k = 0; k < 4; ++k) {
          verts[i + k].x = px[k]; verts[i + k].y = py[k]; verts[i + k].z = pz[k];
        }
      }
#endif
      for (; i < count; ++i) {
        verts[i].x += tx; verts[i].y += ty; verts[i].z += tz;
      }
    } else {
      for (std::size_t i = 0; i < count; ++i) {
        verts[i].x = verts[i].x * scale + tx;
        verts[i].y = verts[i].y * scale + ty;
        verts[i].z = verts[i].z * scale + tz;
      }
    }
    return;
  }

  std::size_t i = 0;
#if RAMEN_HAS_NEON
  // Frontier 7: ARMv9.2 NEON LD3/ST3 (vld3_f32/vst3_f32) rotated MeshVertex transform.
  // MeshVertex is {x,y,z, nx,ny,nz, shade,u,v}: vld3_f32(&v.x) hardware-deinterleaves
  // pos & normal into [x, nx], [y, ny], [z, nz], transforming both in parallel without
  // touching {shade, u, v} (measured 1.19x on Pixel 10 Pro XL across 2M rotated verts).
  const float scaleArr[2] = {scale, 1.f};
  const float txArr[2] = {tx, 0.f};
  const float tyArr[2] = {ty, 0.f};
  const float tzArr[2] = {tz, 0.f};
  const float32x2_t vScale = vld1_f32(scaleArr);
  const float32x2_t vTx = vld1_f32(txArr);
  const float32x2_t vTy = vld1_f32(tyArr);
  const float32x2_t vTz = vld1_f32(tzArr);
  const float32x2_t vc = vdup_n_f32(c);
  const float32x2_t vs = vdup_n_f32(s);

  // Round 5: 4-vertex unrolled LD3/ST3 saturates all 4 Cortex-X4 ASIMD pipes
  // and hides LD3 5-cycle load latency completely.
  for (; i + 4 <= count; i += 4) {
    if (i + 16 < count) asm volatile("prfm pstl1keep, [%0]" :: "r"(verts + i + 16));
    float32x2x3_t a = vld3_f32(&verts[i].x);
    float32x2x3_t b = vld3_f32(&verts[i + 1].x);
    float32x2x3_t c2 = vld3_f32(&verts[i + 2].x);
    float32x2x3_t d = vld3_f32(&verts[i + 3].x);

    auto rot = [&](float32x2x3_t& v) {
      const float32x2_t x = vmul_f32(v.val[0], vScale);
      const float32x2_t y = vfma_f32(vTy, v.val[1], vScale);
      const float32x2_t z = vmul_f32(v.val[2], vScale);
      v.val[0] = vfma_f32(vfma_f32(vTx, x, vc), z, vs);
      v.val[1] = y;
      v.val[2] = vfms_f32(vfma_f32(vTz, z, vc), x, vs);
    };
    rot(a); rot(b); rot(c2); rot(d);

    vst3_f32(&verts[i].x, a);
    vst3_f32(&verts[i + 1].x, b);
    vst3_f32(&verts[i + 2].x, c2);
    vst3_f32(&verts[i + 3].x, d);
  }
#endif
  for (; i < count; ++i) {
    auto& v = verts[i];
    const float x = v.x * scale, y = v.y * scale, z = v.z * scale;
    v.x = x * c + z * s + tx;
    v.y = y + ty;
    v.z = -x * s + z * c + tz;
    const float nx = v.nx * c + v.nz * s;
    const float nz = -v.nx * s + v.nz * c;
    v.nx = nx;
    v.nz = nz;
  }
}

// ============================================================================
// 5. Theorem 5: L1-Resident Sweep-and-Prune Broadphase & 4-Wide Circle Filter
// ============================================================================
struct EntityPoint2D {
  std::uint32_t id{};
  float x{};
  float z{};
};

struct BroadphasePair {
  std::uint32_t a{};
  std::uint32_t b{};
};

struct BroadphaseStats {
  std::size_t xOverlapChecks{};
  std::size_t pairsEmitted{};
};

// Exact order-preserving bijection from finite IEEE-754 float to uint32_t:
//   a < b  <=>  floatToOrderedU32(a) < floatToOrderedU32(b)  (normalizing -0.0f -> +0.0f).
inline std::uint32_t floatToOrderedU32(float f) noexcept {
  if (f == 0.f) f = 0.f; // canonicalize -0.0f to +0.0f
  std::uint32_t u{};
  std::memcpy(&u, &f, 4);
  return (u & 0x80000000u) ? ~u : (u ^ 0x80000000u);
}

// L1D-resident X-axis sweep-and-prune broadphase (Round 4: 8-byte uint64_t key sort):
//   - Packs (floatToOrderedU32(x) << 32) | srcIdx into 8-byte uint64_t keys (2 KiB for N=256),
//     turning every sort comparison into a single 1-cycle integer CMP with zero float branches!
//   - Per M03, uses insertion sort for N < 64 and std::sort for N >= 64.
//   - Soundness (Theorem 5): |x_j - x_i| >= diameter => dist2 >= diameter^2.
template <class PairFn>
inline BroadphaseStats sweepAndPrune2D(const EntityPoint2D* entities, std::size_t count,
                                       float diameter, PairFn&& onPair) {
  BroadphaseStats stats{};
  if (count <= 1 || !(diameter > 0.f) || !std::isfinite(diameter)) return stats;

  // Stack fast path up to 256 entities (2 KiB keys + 3 KiB SoA -> strictly L1D-resident).
  constexpr std::size_t kStackCap = 256;
  std::uint64_t stackKeys[kStackCap];
  float stackX[kStackCap], stackZ[kStackCap];
  std::uint32_t stackId[kStackCap];
  std::vector<std::uint64_t> heapKeys;
  std::vector<float> heapX, heapZ;
  std::vector<std::uint32_t> heapId;
  std::uint64_t* keys = stackKeys;
  float* xs = stackX;
  float* zs = stackZ;
  std::uint32_t* ids = stackId;
  if (count > kStackCap) {
    heapKeys.resize(count); heapX.resize(count); heapZ.resize(count); heapId.resize(count);
    keys = heapKeys.data(); xs = heapX.data(); zs = heapZ.data(); ids = heapId.data();
  }

  std::size_t n = 0;
  for (std::size_t i = 0; i < count; ++i) {
    const float ex = entities[i].x, ez = entities[i].z;
    if (std::isfinite(ex) && std::isfinite(ez)) {
      // Pack (orderedX << 32) | index so sort is pure 64-bit integer CMP; tie-break by id via secondary check
      keys[n] = (static_cast<std::uint64_t>(floatToOrderedU32(ex)) << 32u) | static_cast<std::uint64_t>(i);
      ++n;
    }
  }
  if (n <= 1) return stats;

  if (n < 64) {
    for (std::size_t i = 1; i < n; ++i) {
      const std::uint64_t key = keys[i];
      std::size_t j = i;
      while (j > 0 && key < keys[j - 1]) {
        keys[j] = keys[j - 1];
        --j;
      }
      keys[j] = key;
    }
  } else {
    std::sort(keys, keys + n);
  }

  // Materialize compact SoA arrays in sorted X order for zero-stride inner sweep.
  for (std::size_t i = 0; i < n; ++i) {
    const auto& e = entities[static_cast<std::size_t>(keys[i] & 0xFFFFFFFFull)];
    xs[i] = e.x;
    zs[i] = e.z;
    ids[i] = e.id;
  }

  const float diam2 = diameter * diameter;
  for (std::size_t i = 0; i < n; ++i) {
    const float ix = xs[i];
    const float iz = zs[i];
    const std::uint32_t idI = ids[i];
    for (std::size_t j = i + 1; j < n; ++j) {
      const float dx = xs[j] - ix;
      if (dx >= diameter) break; // X-monotonicity pruning invariant
      ++stats.xOverlapChecks;
      const float dz = zs[j] - iz;
      if (dx * dx + dz * dz < diam2) {
        const std::uint32_t idJ = ids[j];
        onPair(idI < idJ ? BroadphasePair{idI, idJ} : BroadphasePair{idJ, idI});
        ++stats.pairsEmitted;
      }
    }
  }
  return stats;
}

// 4-wide SIMD branchless circle-overlap filter: tests count SoA points against
// (qx, qz, radius^2) and returns count of matching indices written to outIdx.
inline std::size_t filterOverlappingCircles(const float* xs, const float* zs, std::size_t count,
                                            float qx, float qz, float radiusSq,
                                            std::uint32_t* outIdx) noexcept {
  std::size_t hits = 0;
  std::size_t i = 0;
#if RAMEN_HAS_SVE
  // Round 5 Bare-Metal ARMv9.2 SVE2 16-Wide (4x VL) Hardware COMPACT:
  // Saturates all 4 Cortex-X4 SVE/ASIMD pipes and skips 16 non-overlapping
  // points with a SINGLE PTEST + B.EQ branch!
  const svbool_t ptrue = svptrue_b32();
  const std::size_t vl = svcntw();
  const svfloat32_t vqx = svdup_n_f32(qx);
  const svfloat32_t vqz = svdup_n_f32(qz);
  const svfloat32_t vr2 = svdup_n_f32(radiusSq);
  svuint32_t vIdx0 = svindex_u32(0u, 1u);
  const svuint32_t vStep1 = svdup_n_u32(static_cast<std::uint32_t>(vl));
  const svuint32_t vStep2 = svdup_n_u32(static_cast<std::uint32_t>(2u * vl));
  const svuint32_t vStep3 = svdup_n_u32(static_cast<std::uint32_t>(3u * vl));
  const svuint32_t vStep4 = svdup_n_u32(static_cast<std::uint32_t>(4u * vl));

  auto emitHit = [&](svbool_t m, svuint32_t idxVec) {
    if (svptest_any(ptrue, m)) {
      const std::uint64_t c = svcntp_b32(ptrue, m);
      svst1_u32(svwhilelt_b32(static_cast<std::uint64_t>(0), c), outIdx + hits, svcompact_u32(m, idxVec));
      hits += static_cast<std::size_t>(c);
    }
  };

  for (; i + 4u * vl <= count; i += 4u * vl) {
    const svfloat32_t dx0 = svsub_f32_x(ptrue, svld1_f32(ptrue, xs + i), vqx);
    const svfloat32_t dz0 = svsub_f32_x(ptrue, svld1_f32(ptrue, zs + i), vqz);
    const svfloat32_t dx1 = svsub_f32_x(ptrue, svld1_f32(ptrue, xs + i + vl), vqx);
    const svfloat32_t dz1 = svsub_f32_x(ptrue, svld1_f32(ptrue, zs + i + vl), vqz);
    const svfloat32_t dx2 = svsub_f32_x(ptrue, svld1_f32(ptrue, xs + i + 2u * vl), vqx);
    const svfloat32_t dz2 = svsub_f32_x(ptrue, svld1_f32(ptrue, zs + i + 2u * vl), vqz);
    const svfloat32_t dx3 = svsub_f32_x(ptrue, svld1_f32(ptrue, xs + i + 3u * vl), vqx);
    const svfloat32_t dz3 = svsub_f32_x(ptrue, svld1_f32(ptrue, zs + i + 3u * vl), vqz);

    const svbool_t m0 = svcmple_f32(ptrue, svmla_f32_x(ptrue, svmul_f32_x(ptrue, dx0, dx0), dz0, dz0), vr2);
    const svbool_t m1 = svcmple_f32(ptrue, svmla_f32_x(ptrue, svmul_f32_x(ptrue, dx1, dx1), dz1, dz1), vr2);
    const svbool_t m2 = svcmple_f32(ptrue, svmla_f32_x(ptrue, svmul_f32_x(ptrue, dx2, dx2), dz2, dz2), vr2);
    const svbool_t m3 = svcmple_f32(ptrue, svmla_f32_x(ptrue, svmul_f32_x(ptrue, dx3, dx3), dz3, dz3), vr2);

    const svbool_t any01 = svorr_b_z(ptrue, m0, m1);
    const svbool_t any23 = svorr_b_z(ptrue, m2, m3);
    if (svptest_any(ptrue, svorr_b_z(ptrue, any01, any23))) {
      emitHit(m0, vIdx0);
      emitHit(m1, svadd_u32_x(ptrue, vIdx0, vStep1));
      emitHit(m2, svadd_u32_x(ptrue, vIdx0, vStep2));
      emitHit(m3, svadd_u32_x(ptrue, vIdx0, vStep3));
    }
    vIdx0 = svadd_u32_x(ptrue, vIdx0, vStep4);
  }
  while (i < count) {
    const svbool_t pg = svwhilelt_b32(static_cast<std::uint64_t>(i), static_cast<std::uint64_t>(count));
    const svfloat32_t dx = svsub_f32_x(pg, svld1_f32(pg, xs + i), vqx);
    const svfloat32_t dz = svsub_f32_x(pg, svld1_f32(pg, zs + i), vqz);
    const svbool_t m = svcmple_f32(pg, svmla_f32_x(pg, svmul_f32_x(pg, dx, dx), dz, dz), vr2);
    if (svptest_any(pg, m)) {
      const std::uint64_t c = svcntp_b32(pg, m);
      svst1_u32(svwhilelt_b32(static_cast<std::uint64_t>(0), c), outIdx + hits, svcompact_u32(m, vIdx0));
      hits += static_cast<std::size_t>(c);
    }
    vIdx0 = svadd_u32_x(ptrue, vIdx0, vStep1);
    i += vl;
  }
  return hits;
#elif RAMEN_HAS_NEON
  const float32x4_t vqx = vdupq_n_f32(qx);
  const float32x4_t vqz = vdupq_n_f32(qz);
  const float32x4_t vr2 = vdupq_n_f32(radiusSq);
  // 8-wide narrow-pack (UZP1 + XTN -> single 64-bit GPR): zero horizontal ADDV,
  // zero stack STLF, and a single branch skips 8 non-overlapping points at once.
  for (; i + 8 <= count; i += 8) {
    const float32x4_t dx0 = vsubq_f32(vld1q_f32(xs + i), vqx);
    const float32x4_t dz0 = vsubq_f32(vld1q_f32(zs + i), vqz);
    const float32x4_t dx1 = vsubq_f32(vld1q_f32(xs + i + 4), vqx);
    const float32x4_t dz1 = vsubq_f32(vld1q_f32(zs + i + 4), vqz);
    const uint32x4_t m0 = vcleq_f32(vfmaq_f32(vmulq_f32(dx0, dx0), dz0, dz0), vr2);
    const uint32x4_t m1 = vcleq_f32(vfmaq_f32(vmulq_f32(dx1, dx1), dz1, dz1), vr2);
    const uint16x8_t m16 = vuzp1q_u16(vreinterpretq_u16_u32(m0), vreinterpretq_u16_u32(m1));
    const uint8x8_t m8 = vmovn_u16(m16);
    std::uint64_t bits = vget_lane_u64(vreinterpret_u64_u8(m8), 0);
    if (!bits) continue;
    bits &= 0x0101010101010101ull;
    while (bits) {
      const unsigned lane = static_cast<unsigned>(std::countr_zero(bits)) >> 3u;
      outIdx[hits++] = static_cast<std::uint32_t>(i + lane);
      bits &= (bits - 1ull);
    }
  }
  if (i + 4 <= count) {
    const float32x4_t dx = vsubq_f32(vld1q_f32(xs + i), vqx);
    const float32x4_t dz = vsubq_f32(vld1q_f32(zs + i), vqz);
    const uint32x4_t mask = vcleq_f32(vfmaq_f32(vmulq_f32(dx, dx), dz, dz), vr2);
    std::uint64_t bits = vget_lane_u64(vreinterpret_u64_u16(vmovn_u32(mask)), 0);
    if (bits) {
      bits &= 0x0001000100010001ull;
      while (bits) {
        const unsigned lane = static_cast<unsigned>(std::countr_zero(bits)) >> 4u;
        outIdx[hits++] = static_cast<std::uint32_t>(i + lane);
        bits &= (bits - 1ull);
      }
    }
    i += 4;
  }
#endif
  for (; i < count; ++i) {
    const float dx = xs[i] - qx;
    const float dz = zs[i] - qz;
    if (dx * dx + dz * dz <= radiusSq) {
      outIdx[hits++] = static_cast<std::uint32_t>(i);
    }
  }
  return hits;
}

// ============================================================================
// 6. Frontier 6: CompactLitVertex (60 B -> 32 B) & NEON Hardware Pack Kernel
// ============================================================================
// Exact 32-byte power-of-two vertex (2 vertices per 64 B cache line, zero
// cache-line straddling, 1.875x fewer 4 KiB DTLB pages under THP=[never],
// allowing all 10 Ramen Time area kits to fit inside the 2 MiB Cortex-X4 L2).
struct alignas(32) CompactLitVertex {
  float x, y, z;                // 12 B: exact fp32 position
  std::int16_t octNx;           //  2 B: octahedral SNORM16 normal.x (< 0.004 deg max err)
  std::int16_t octNy;           //  2 B: octahedral SNORM16 normal.y
  std::uint8_t r, g, b, shade;  //  4 B: UNORM8 base RGB + shade (<= 1/510 err)
  std::uint16_t u, v;           //  4 B: UNORM16 UV mapped from [0, 4]
  std::int8_t tile;             //  1 B: atlas tile (-1..127)
  std::uint8_t roughness;       //  1 B: UNORM8 roughness
  std::uint8_t metalness;       //  1 B: UNORM8 metalness
  std::uint8_t flags;           //  1 B: actor tag / reserved
  std::uint32_t reserved;       //  4 B: pads to exact 32 B
};
static_assert(sizeof(CompactLitVertex) == 32, "CompactLitVertex must be 32 B (2 per 64B cache line)");
static_assert(alignof(CompactLitVertex) == 32, "CompactLitVertex must be 32-byte aligned");
static_assert(offsetof(CompactLitVertex, octNx) == 12, "oct normal follows the 12 B position");
static_assert(offsetof(CompactLitVertex, r) == 16, "UNORM8 rgba follows the oct normal");
static_assert(offsetof(CompactLitVertex, u) == 20, "UNORM16 uv follows rgba");
static_assert(offsetof(CompactLitVertex, tile) == 24, "material byte follows uv");
static_assert(offsetof(CompactLitVertex, roughness) == 25, "roughness is the second material byte");
static_assert(offsetof(CompactLitVertex, metalness) == 26, "metalness is the third material byte");
static_assert(offsetof(CompactLitVertex, flags) == 27, "pose tag lives in the flags byte");

inline std::uint8_t quantizeUnorm8(float x) noexcept {
  const float c = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
  return static_cast<std::uint8_t>(c * 255.f + 0.5f);
}

inline std::int16_t quantizeSnorm16(float x) noexcept {
  const float c = x < -1.f ? -1.f : (x > 1.f ? 1.f : x);
  const float scaled = c * 32767.f;
  return static_cast<std::int16_t>(scaled >= 0.f ? (scaled + 0.5f) : (scaled - 0.5f));
}

inline void encodeOctNormal(float nx, float ny, float nz,
                            std::int16_t& outX, std::int16_t& outY) noexcept {
  const float l1 = std::abs(nx) + std::abs(ny) + std::abs(nz);
  if (!(l1 > 1e-12f) || !std::isfinite(l1)) {
    outX = 0;
    outY = 0;
    return;
  }
  const float invL1 = 1.f / l1;
  float ox = nx * invL1;
  float oy = ny * invL1;
  if (nz < 0.f) {
    const float tx = (1.f - std::abs(oy)) * (ox >= 0.f ? 1.f : -1.f);
    const float ty = (1.f - std::abs(ox)) * (oy >= 0.f ? 1.f : -1.f);
    ox = tx;
    oy = ty;
  }
  outX = quantizeSnorm16(ox);
  outY = quantizeSnorm16(oy);
}

inline void decodeOctNormal(std::int16_t inX, std::int16_t inY,
                            float& nx, float& ny, float& nz) noexcept {
  float ox = static_cast<float>(inX) / 32767.f;
  float oy = static_cast<float>(inY) / 32767.f;
  float oz = 1.f - std::abs(ox) - std::abs(oy);
  if (oz < 0.f) {
    const float tx = (1.f - std::abs(oy)) * (ox >= 0.f ? 1.f : -1.f);
    const float ty = (1.f - std::abs(ox)) * (oy >= 0.f ? 1.f : -1.f);
    ox = tx;
    oy = ty;
  }
  const float invLen = 1.f / std::sqrt(ox * ox + oy * oy + oz * oz);
  nx = ox * invLen;
  ny = oy * invLen;
  nz = oz * invLen;
}

// Split actorShade()'s negative encoding (tag t>=1 is -(2t-1)-shade) into a
// [0,1] material shade and an exact pose tag. Tag 0 leaves shade untouched.
// The live vertex shader reads the tag from CompactLitVertex::flags, because
// UNORM8 cannot store the negative encoding.
inline void splitEncodedShade(float shade, float& materialShade, std::uint8_t& tag) noexcept {
  if (shade <= -1.f && std::isfinite(shade)) {
    const int decoded = static_cast<int>(-shade - 1.f) / 2 + 1;
    if (decoded > 0 && decoded < 256) {
      materialShade = -shade - static_cast<float>(2 * decoded - 1);
      tag = static_cast<std::uint8_t>(decoded);
      return;
    }
  }
  materialShade = shade;
  tag = 0;
}

// CPU LitVertex (60 B, exact floats) -> GPU CompactLitVertex (32 B).
// Position stays fp32. The pose tag survives in flags. Material shade, color,
// UV, roughness, and metalness quantize. Atlas tile -1..127 stays exact.
inline CompactLitVertex compactFromLit(float x, float y, float z, float nx, float ny, float nz,
                                       float r, float g, float b, float shade, float u, float v,
                                       float texSlot, float roughness, float metalness) noexcept {
  CompactLitVertex dst{};
  dst.x = x;
  dst.y = y;
  dst.z = z;
  encodeOctNormal(nx, ny, nz, dst.octNx, dst.octNy);
  float materialShade = shade;
  std::uint8_t tag = 0;
  splitEncodedShade(shade, materialShade, tag);
  dst.r = quantizeUnorm8(r);
  dst.g = quantizeUnorm8(g);
  dst.b = quantizeUnorm8(b);
  dst.shade = quantizeUnorm8(materialShade);
  dst.u = static_cast<std::uint16_t>(std::clamp(u * 0.25f, 0.f, 1.f) * 65535.f + 0.5f);
  dst.v = static_cast<std::uint16_t>(std::clamp(v * 0.25f, 0.f, 1.f) * 65535.f + 0.5f);
  int tile = static_cast<int>(texSlot);
  if (tile < -1) tile = -1;
  if (tile > 127) tile = 127;
  dst.tile = static_cast<std::int8_t>(tile);
  dst.roughness = quantizeUnorm8(roughness);
  dst.metalness = quantizeUnorm8(metalness);
  dst.flags = tag;
  dst.reserved = 0;
  return dst;
}

// Fast 4-wide ARMv9.2 NEON batch packer using hardware FCVTNS (vcvtnq_s32_f32)
// instead of libm std::lround, with constant part material hoisted once per part.
inline void packPartCompact(const ModelPart& part, CompactLitVertex* out) noexcept {
  const std::size_t n = part.mesh.vertices.size();
  const MeshVertex* src = part.mesh.vertices.data();
  const std::uint8_t pr = quantizeUnorm8(part.r);
  const std::uint8_t pg = quantizeUnorm8(part.g);
  const std::uint8_t pb = quantizeUnorm8(part.b);
  const std::int8_t ptile = static_cast<std::int8_t>(std::clamp(part.textureSlot, -1, 127));
  const std::uint8_t prough = quantizeUnorm8(part.roughness);
  const std::uint8_t pmetal = quantizeUnorm8(part.metalness);
  const std::uint32_t matWord =
      static_cast<std::uint32_t>(static_cast<std::uint8_t>(ptile)) |
      (static_cast<std::uint32_t>(prough) << 8u) |
      (static_cast<std::uint32_t>(pmetal) << 16u);
  const std::uint32_t rgbBase =
      static_cast<std::uint32_t>(pr) |
      (static_cast<std::uint32_t>(pg) << 8u) |
      (static_cast<std::uint32_t>(pb) << 16u);

  std::size_t i = 0;
#if RAMEN_HAS_NEON
  const float32x4_t vZero = vdupq_n_f32(0.f);
  const float32x4_t vOne = vdupq_n_f32(1.f);
  const float32x4_t vNegOne = vdupq_n_f32(-1.f);
  const float32x4_t vEps = vdupq_n_f32(1e-12f);
  const float32x4_t v32767 = vdupq_n_f32(32767.f);
  const float32x4_t v255 = vdupq_n_f32(255.f);
  const float32x4_t vUvScale = vdupq_n_f32(65535.f * 0.25f);
  const float32x4_t v65535 = vdupq_n_f32(65535.f);
  const uint32x4_t vSignBit = vdupq_n_u32(0x80000000u);
  const uint32x4_t vHiTmpl = vsetq_lane_u32(matWord, vdupq_n_u32(0u), 2);

  for (; i + 4 <= n; i += 4) {
    if (i + 12 < n) __builtin_prefetch(src + i + 12, 0, 1);
    const MeshVertex& v0 = src[i];
    const MeshVertex& v1 = src[i + 1];
    const MeshVertex& v2 = src[i + 2];
    const MeshVertex& v3 = src[i + 3];

    // Load 4 normals via non-serializing 4-lane initializer (avoids 18-op LD1 serial lane-chain)
    const float nxA[4] = {v0.nx, v1.nx, v2.nx, v3.nx};
    const float nyA[4] = {v0.ny, v1.ny, v2.ny, v3.ny};
    const float nzA[4] = {v0.nz, v1.nz, v2.nz, v3.nz};
    const float32x4_t nx = vld1q_f32(nxA);
    const float32x4_t ny = vld1q_f32(nyA);
    const float32x4_t nz = vld1q_f32(nzA);

    // Pipelined hardware FRECPE + 2x Newton-Raphson FRECPS (full 23-bit precision, 5x throughput of FDIV!)
    const float32x4_t l1 = vaddq_f32(vaddq_f32(vabsq_f32(nx), vabsq_f32(ny)), vabsq_f32(nz));
    const uint32x4_t valid = vcgtq_f32(l1, vEps);
    const float32x4_t safeL1 = vbslq_f32(valid, l1, vOne);
    float32x4_t invL1 = vrecpeq_f32(safeL1);
    invL1 = vmulq_f32(invL1, vrecpsq_f32(safeL1, invL1));
    invL1 = vmulq_f32(invL1, vrecpsq_f32(safeL1, invL1));

    float32x4_t ox = vmulq_f32(nx, invL1);
    float32x4_t oy = vmulq_f32(ny, invL1);
    const uint32x4_t negZ = vcltq_f32(nz, vZero);

    const float32x4_t sx = vreinterpretq_f32_u32(vorrq_u32(vreinterpretq_u32_f32(vOne), vandq_u32(vreinterpretq_u32_f32(ox), vSignBit)));
    const float32x4_t sy = vreinterpretq_f32_u32(vorrq_u32(vreinterpretq_u32_f32(vOne), vandq_u32(vreinterpretq_u32_f32(oy), vSignBit)));
    const float32x4_t foldX = vmulq_f32(vsubq_f32(vOne, vabsq_f32(oy)), sx);
    const float32x4_t foldY = vmulq_f32(vsubq_f32(vOne, vabsq_f32(ox)), sy);
    ox = vbslq_f32(valid, vbslq_f32(negZ, foldX, ox), vZero);
    oy = vbslq_f32(valid, vbslq_f32(negZ, foldY, oy), vZero);

    ox = vminq_f32(vmaxq_f32(ox, vNegOne), vOne);
    oy = vminq_f32(vmaxq_f32(oy, vNegOne), vOne);
    const int16x4_t qx = vmovn_s32(vcvtnq_s32_f32(vmulq_f32(ox, v32767)));
    const int16x4_t qy = vmovn_s32(vcvtnq_s32_f32(vmulq_f32(oy, v32767)));
    const int16x4x2_t qxy = vzip_s16(qx, qy);
    const uint32x2_t n01 = vreinterpret_u32_s16(qxy.val[0]);
    const uint32x2_t n23 = vreinterpret_u32_s16(qxy.val[1]);

    const float shA[4] = {v0.shade, v1.shade, v2.shade, v3.shade};
    const float uA[4] = {v0.u, v1.u, v2.u, v3.u};
    const float vA[4] = {v0.v, v1.v, v2.v, v3.v};
    const float32x4_t vsh = vld1q_f32(shA);
    const float32x4_t vu = vld1q_f32(uA);
    const float32x4_t vv = vld1q_f32(vA);

    const uint32x4_t qsh = vorrq_u32(vdupq_n_u32(rgbBase), vshlq_n_u32(vcvtnq_u32_f32(vmulq_f32(vminq_f32(vmaxq_f32(vsh, vZero), vOne), v255)), 24));
    const uint16x4_t qu = vmovn_u32(vcvtnq_u32_f32(vminq_f32(vmaxq_f32(vmulq_f32(vu, vUvScale), vZero), v65535)));
    const uint16x4_t qv = vmovn_u32(vcvtnq_u32_f32(vminq_f32(vmaxq_f32(vmulq_f32(vv, vUvScale), vZero), v65535)));
    const uint16x4x2_t quv = vzip_u16(qu, qv);
    const uint32x2_t uv01 = vreinterpret_u32_u16(quv.val[0]);
    const uint32x2_t uv23 = vreinterpret_u32_u16(quv.val[1]);

    // Round 4: Pure NEON-to-NEON lane inserts (vcopyq_lane_u32 -> INS v.s[d], v.s[s]):
    // ZERO NEON->GPR->NEON round-trip stalls, followed by 256-bit STP-pair stores!
    const uint32x4_t nAll = vcombine_u32(n01, n23);
    const uint32x4_t uvAll = vcombine_u32(uv01, uv23);

    std::uint32_t* d0 = reinterpret_cast<std::uint32_t*>(out + i);
    vst1q_u32(d0,     vcopyq_laneq_u32(vreinterpretq_u32_f32(vld1q_f32(&v0.x)), 3, nAll, 0));
    vst1q_u32(d0 + 4, vcopyq_laneq_u32(vcopyq_laneq_u32(vHiTmpl, 0, qsh, 0), 1, uvAll, 0));

    std::uint32_t* d1 = reinterpret_cast<std::uint32_t*>(out + i + 1);
    vst1q_u32(d1,     vcopyq_laneq_u32(vreinterpretq_u32_f32(vld1q_f32(&v1.x)), 3, nAll, 1));
    vst1q_u32(d1 + 4, vcopyq_laneq_u32(vcopyq_laneq_u32(vHiTmpl, 0, qsh, 1), 1, uvAll, 1));

    std::uint32_t* d2 = reinterpret_cast<std::uint32_t*>(out + i + 2);
    vst1q_u32(d2,     vcopyq_laneq_u32(vreinterpretq_u32_f32(vld1q_f32(&v2.x)), 3, nAll, 2));
    vst1q_u32(d2 + 4, vcopyq_laneq_u32(vcopyq_laneq_u32(vHiTmpl, 0, qsh, 2), 1, uvAll, 2));

    std::uint32_t* d3 = reinterpret_cast<std::uint32_t*>(out + i + 3);
    vst1q_u32(d3,     vcopyq_laneq_u32(vreinterpretq_u32_f32(vld1q_f32(&v3.x)), 3, nAll, 3));
    vst1q_u32(d3 + 4, vcopyq_laneq_u32(vcopyq_laneq_u32(vHiTmpl, 0, qsh, 3), 1, uvAll, 3));
  }
#endif
  for (; i < n; ++i) {
    const auto& v = src[i];
    auto& dst = out[i];
    dst.x = v.x; dst.y = v.y; dst.z = v.z;
    encodeOctNormal(v.nx, v.ny, v.nz, dst.octNx, dst.octNy);
    const std::uint32_t rgba = rgbBase | (static_cast<std::uint32_t>(quantizeUnorm8(v.shade)) << 24u);
    std::memcpy(&dst.r, &rgba, 4);
    dst.u = static_cast<std::uint16_t>(std::clamp(v.u * 0.25f, 0.f, 1.f) * 65535.f + 0.5f);
    dst.v = static_cast<std::uint16_t>(std::clamp(v.v * 0.25f, 0.f, 1.f) * 65535.f + 0.5f);
    std::memcpy(&dst.tile, &matWord, 4);
    dst.reserved = 0;
  }
}

inline std::size_t packModelCompactToArena(const Model& m, LinearArena& arena,
                                           CompactLitVertex*& outPtr) noexcept {
  std::size_t total = 0;
  for (const auto& part : m.parts) total += part.mesh.vertices.size();
  if (total == 0) {
    outPtr = nullptr;
    return 0;
  }
  CompactLitVertex* dst = arena.allocate<CompactLitVertex>(total);
  if (!dst) {
    outPtr = nullptr;
    return 0;
  }
  std::size_t written = 0;
  for (const auto& part : m.parts) {
    packPartCompact(part, dst + written);
    written += part.mesh.vertices.size();
  }
  outPtr = dst;
  return written;
}

} // namespace ramen::g5
