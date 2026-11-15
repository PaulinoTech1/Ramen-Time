#pragma once
// The seam between the engine's upscale pass and whatever computes the
// model's correction. Milestone 1 ships only NullBackend; the TPU backend
// (LiteRT, ahead-of-time compiled for Tensor G5) implements this interface.
#include "gameplay/upscale/frame_bundle.h"
#include <cstdint>
#include <span>
namespace ramen::upscale {
class Backend {
public:
 virtual ~Backend()=default;
 // True only when a model can run on the accelerator. Never true for a CPU fallback.
 virtual bool ready() const=0;
 // Loaded models in preference order.
 virtual std::span<const Manifest> models() const=0;
 // Starts work on this frame. Must not block the GL thread.
 virtual void submit(const FrameBundle& bundle,int modelIndex)=0;
 // True and sets correctionTexture only if the result for exactly this
 // frameIndex is available now. A result for any other frame is discarded.
 virtual bool collect(std::uint64_t frameIndex,std::uint32_t& correctionTexture)=0;
};
class NullBackend final : public Backend {
public:
 bool ready() const override { return false; }
 std::span<const Manifest> models() const override { return {}; }
 void submit(const FrameBundle&,int) override {}
 bool collect(std::uint64_t,std::uint32_t&) override { return false; }
};
}
