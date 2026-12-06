// Forge boss asset TU: susano_stage4. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/susano_stage4_model.h"
#include "gameplay/forge_bosses/susano_stage4_anim.h"
namespace ramen::forge_bosses {
bool pose_susano_stage4(int clip,float seconds,Model& out) { out=forge::poseSusanoStage4(clip,seconds); return !out.parts.empty(); }
int clipCount_susano_stage4() { return forge::kSusanoStage4ClipCount; }
int findClip_susano_stage4(const char* id) { return forge::findSusanoStage4Clip(id); }
} // namespace ramen::forge_bosses
