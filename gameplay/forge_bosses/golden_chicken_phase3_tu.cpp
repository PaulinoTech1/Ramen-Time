// Forge boss asset TU: golden_chicken_phase3. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/golden_chicken_phase3_model.h"
#include "gameplay/forge_bosses/golden_chicken_phase3_anim.h"
namespace ramen::forge_bosses {
bool pose_golden_chicken_phase3(int clip,float seconds,Model& out) { out=forge::poseGoldenChickenPhase3(clip,seconds); return !out.parts.empty(); }
int clipCount_golden_chicken_phase3() { return forge::kGoldenChickenPhase3ClipCount; }
int findClip_golden_chicken_phase3(const char* id) { return forge::findGoldenChickenPhase3Clip(id); }
} // namespace ramen::forge_bosses
