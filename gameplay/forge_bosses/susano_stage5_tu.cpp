// Forge boss asset TU: susano_stage5. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/susano_stage5_model.h"
#include "gameplay/forge_bosses/susano_stage5_anim.h"
namespace ramen::forge_bosses {
bool pose_susano_stage5(int clip,float seconds,Model& out) { out=forge::poseSusanoStage5(clip,seconds); return !out.parts.empty(); }
int clipCount_susano_stage5() { return forge::kSusanoStage5ClipCount; }
int findClip_susano_stage5(const char* id) { return forge::findSusanoStage5Clip(id); }
} // namespace ramen::forge_bosses
