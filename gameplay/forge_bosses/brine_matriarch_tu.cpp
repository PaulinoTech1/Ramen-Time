// Forge boss asset TU: brine_matriarch. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/brine_matriarch_model.h"
#include "gameplay/forge_bosses/brine_matriarch_anim.h"
namespace ramen::forge_bosses {
bool pose_brine_matriarch(int clip,float seconds,Model& out) { out=forge::poseBrineMatriarch(clip,seconds); return !out.parts.empty(); }
int clipCount_brine_matriarch() { return forge::kBrineMatriarchClipCount; }
int findClip_brine_matriarch(const char* id) { return forge::findBrineMatriarchClip(id); }
} // namespace ramen::forge_bosses
