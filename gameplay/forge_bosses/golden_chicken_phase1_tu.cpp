// Forge boss asset TU: golden_chicken_phase1. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/golden_chicken_phase1_model.h"
#include "gameplay/forge_bosses/golden_chicken_phase1_anim.h"
namespace ramen::forge_bosses {
bool pose_golden_chicken_phase1(int clip,float seconds,Model& out) { out=forge::poseGoldenChickenPhase1(clip,seconds); return !out.parts.empty(); }
int clipCount_golden_chicken_phase1() { return forge::kGoldenChickenPhase1ClipCount; }
int findClip_golden_chicken_phase1(const char* id) { return forge::findGoldenChickenPhase1Clip(id); }
} // namespace ramen::forge_bosses
