// Forge boss asset TU: susano_stage1. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/susano_stage1_model.h"
#include "gameplay/forge_bosses/susano_stage1_anim.h"
namespace ramen::forge_bosses {
bool pose_susano_stage1(int clip,float seconds,Model& out) { out=forge::poseSusanoStage1(clip,seconds); return !out.parts.empty(); }
int clipCount_susano_stage1() { return forge::kSusanoStage1ClipCount; }
int findClip_susano_stage1(const char* id) { return forge::findSusanoStage1Clip(id); }
} // namespace ramen::forge_bosses
