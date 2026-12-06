// Forge boss asset TU: kettle_warden. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/kettle_warden_model.h"
#include "gameplay/forge_bosses/kettle_warden_anim.h"
namespace ramen::forge_bosses {
bool pose_kettle_warden(int clip,float seconds,Model& out) { out=forge::poseKettleWarden(clip,seconds); return !out.parts.empty(); }
int clipCount_kettle_warden() { return forge::kKettleWardenClipCount; }
int findClip_kettle_warden(const char* id) { return forge::findKettleWardenClip(id); }
} // namespace ramen::forge_bosses
