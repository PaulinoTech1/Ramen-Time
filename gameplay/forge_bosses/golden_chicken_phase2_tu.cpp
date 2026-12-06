// Forge boss asset TU: golden_chicken_phase2. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/golden_chicken_phase2_model.h"
#include "gameplay/forge_bosses/golden_chicken_phase2_anim.h"
namespace ramen::forge_bosses {
bool pose_golden_chicken_phase2(int clip,float seconds,Model& out) { out=forge::poseGoldenChickenPhase2(clip,seconds); return !out.parts.empty(); }
int clipCount_golden_chicken_phase2() { return forge::kGoldenChickenPhase2ClipCount; }
int findClip_golden_chicken_phase2(const char* id) { return forge::findGoldenChickenPhase2Clip(id); }
} // namespace ramen::forge_bosses
