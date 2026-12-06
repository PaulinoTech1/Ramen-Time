// Forge boss asset TU: orchard_hen. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/orchard_hen_model.h"
#include "gameplay/forge_bosses/orchard_hen_anim.h"
namespace ramen::forge_bosses {
bool pose_orchard_hen(int clip,float seconds,Model& out) { out=forge::poseOrchardHen(clip,seconds); return !out.parts.empty(); }
int clipCount_orchard_hen() { return forge::kOrchardHenClipCount; }
int findClip_orchard_hen(const char* id) { return forge::findOrchardHenClip(id); }
} // namespace ramen::forge_bosses
