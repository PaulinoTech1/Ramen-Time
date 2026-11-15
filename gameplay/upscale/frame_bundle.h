#pragma once
// The frame bundle the engine hands the upscaler each frame, the debug modes,
// and the rules that pick a model and an internal resolution. Pure logic: no
// GL, JNI, Android or ML dependency. Texture names are opaque integers here.
#include "gameplay/upscale/manifest.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
namespace ramen::upscale {
enum class Mode : std::uint8_t { Off, GpuOnly, GpuPlusModel };
struct Size { int width{},height{}; friend bool operator==(const Size&,const Size&)=default; };
struct FrameBundle {
 std::uint32_t filled{};                          // slotBit() of every slot the engine has filled
 std::array<std::uint32_t,kSlotCount> textures{}; // GL texture names, 0 where unfilled
 std::uint64_t frameIndex{};
 Size internal{},output{};
 float jitterX{},jitterY{};
};
// True when the engine has filled every slot the model reads.
inline bool bundleSatisfies(std::uint32_t filled,const Manifest& m) { return (m.inputMask&~filled)==0; }
// First model whose output size equals the surface and whose inputs are all
// filled; -1 if none. List order is the preference order: do not sort it.
inline int selectModel(std::span<const Manifest> models,Size surface,std::uint32_t filled) {
 for(std::size_t i=0;i<models.size();i++) {
  const auto& m=models[i];
  if(m.outputWidth==surface.width && m.outputHeight==surface.height && bundleSatisfies(filled,m)) return static_cast<int>(i);
 }
 return -1;
}
// Resolution the scene is rendered at. Never smaller than 1x1.
inline Size internalSize(Mode mode,Size surface,const Manifest* matched,bool backendReady) {
 const Size safe{std::max(1,surface.width),std::max(1,surface.height)};
 if(surface.width<1 || surface.height<1) return {1,1};
 const Size model=matched?Size{std::max(1,matched->inputWidth),std::max(1,matched->inputHeight)}:safe;
 switch(mode) {
  case Mode::GpuOnly: return matched?model:Size{(safe.width+1)/2,(safe.height+1)/2};
  case Mode::GpuPlusModel: return matched&&backendReady?model:safe;
  case Mode::Off: break;
 }
 return safe;
}
}
