#pragma once
// Anti-flicker policy for the upscaler model. Alternating frame by frame
// between the model's output and the GPU upscale looks worse than either, so
// once the model misses its deadline too often within a window it is switched
// off for a cool-down and then retried. Pure state machine, fixed storage.
#include <array>
#include <cstddef>
#include <cstdint>
namespace ramen::upscale {
// Placeholder values until the on-device benchmark measures the TPU.
struct MissPolicyConfig { int window=120; int missThreshold=12; int cooldownFrames=600; };
enum class FrameResult : std::uint8_t { Hit, Miss, NotAttempted };
class MissPolicy {
public:
 static constexpr int kMaxWindow=1024;
 explicit MissPolicy(MissPolicyConfig config={}) : config_(config) {
  if(config_.window<1 || config_.missThreshold<1 || config_.missThreshold>config_.window || config_.cooldownFrames<0) config_=MissPolicyConfig{};
  if(config_.window>kMaxWindow) config_.window=kMaxWindow;
  if(config_.missThreshold>config_.window) config_.missThreshold=config_.window;
 }
 bool modelEnabled() const { return cooldown_==0; }
 // Call exactly once per presented frame.
 void frame(FrameResult result) {
  if(cooldown_>0) { --cooldown_; return; }
  if(result==FrameResult::NotAttempted) return;
  const bool miss=result==FrameResult::Miss;
  if(miss) ++misses_;
  if(filled_==config_.window) { if(ring_[static_cast<std::size_t>(next_)]) --windowMisses_; } else ++filled_;
  ring_[static_cast<std::size_t>(next_)]=miss; next_=(next_+1)%config_.window;
  if(miss && ++windowMisses_>=config_.missThreshold) { ++cooldowns_; clearWindow(); cooldown_=config_.cooldownFrames; }
 }
 std::uint64_t misses() const { return misses_; }
 std::uint64_t cooldowns() const { return cooldowns_; }
 int cooldownRemaining() const { return cooldown_; }
 // Clears the window and any cool-down; lifetime counters are kept.
 void reset() { clearWindow(); cooldown_=0; }
private:
 void clearWindow() { ring_.fill(false); next_=0; filled_=0; windowMisses_=0; }
 MissPolicyConfig config_;
 std::array<bool,kMaxWindow> ring_{};
 int next_{},filled_{},windowMisses_{},cooldown_{};
 std::uint64_t misses_{},cooldowns_{};
};
}
