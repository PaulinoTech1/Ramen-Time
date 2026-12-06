// Forge boss asset TU: glassbeak. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/glassbeak_model.h"
#include "gameplay/forge_bosses/glassbeak_anim.h"
namespace ramen::forge_bosses {
bool pose_glassbeak(int clip,float seconds,Model& out) { out=forge::poseGlassbeak(clip,seconds); return !out.parts.empty(); }
int clipCount_glassbeak() { return forge::kGlassbeakClipCount; }
int findClip_glassbeak(const char* id) { return forge::findGlassbeakClip(id); }
} // namespace ramen::forge_bosses
