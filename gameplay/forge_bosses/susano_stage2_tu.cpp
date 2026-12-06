// Forge boss asset TU: susano_stage2. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/susano_stage2_model.h"
#include "gameplay/forge_bosses/susano_stage2_anim.h"
namespace ramen::forge_bosses {
bool pose_susano_stage2(int clip,float seconds,Model& out) { out=forge::poseSusanoStage2(clip,seconds); return !out.parts.empty(); }
int clipCount_susano_stage2() { return forge::kSusanoStage2ClipCount; }
int findClip_susano_stage2(const char* id) { return forge::findSusanoStage2Clip(id); }
} // namespace ramen::forge_bosses
