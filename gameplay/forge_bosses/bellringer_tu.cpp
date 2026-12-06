// Forge boss asset TU: bellringer. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/bellringer_model.h"
#include "gameplay/forge_bosses/bellringer_anim.h"
namespace ramen::forge_bosses {
bool pose_bellringer(int clip,float seconds,Model& out) { out=forge::poseBellringer(clip,seconds); return !out.parts.empty(); }
int clipCount_bellringer() { return forge::kBellringerClipCount; }
int findClip_bellringer(const char* id) { return forge::findBellringerClip(id); }
} // namespace ramen::forge_bosses
