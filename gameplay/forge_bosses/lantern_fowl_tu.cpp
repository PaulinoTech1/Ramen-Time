// Forge boss asset TU: lantern_fowl. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/lantern_fowl_model.h"
#include "gameplay/forge_bosses/lantern_fowl_anim.h"
namespace ramen::forge_bosses {
bool pose_lantern_fowl(int clip,float seconds,Model& out) { out=forge::poseLanternFowl(clip,seconds); return !out.parts.empty(); }
int clipCount_lantern_fowl() { return forge::kLanternFowlClipCount; }
int findClip_lantern_fowl(const char* id) { return forge::findLanternFowlClip(id); }
} // namespace ramen::forge_bosses
