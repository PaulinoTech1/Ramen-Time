// Forge boss asset TU: susano_stage3. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/susano_stage3_model.h"
#include "gameplay/forge_bosses/susano_stage3_anim.h"
namespace ramen::forge_bosses {
bool pose_susano_stage3(int clip,float seconds,Model& out) { out=forge::poseSusanoStage3(clip,seconds); return !out.parts.empty(); }
int clipCount_susano_stage3() { return forge::kSusanoStage3ClipCount; }
int findClip_susano_stage3(const char* id) { return forge::findSusanoStage3Clip(id); }
} // namespace ramen::forge_bosses
