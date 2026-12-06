// Forge boss asset TU: rail_conductor. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/rail_conductor_model.h"
#include "gameplay/forge_bosses/rail_conductor_anim.h"
namespace ramen::forge_bosses {
bool pose_rail_conductor(int clip,float seconds,Model& out) { out=forge::poseRailConductor(clip,seconds); return !out.parts.empty(); }
int clipCount_rail_conductor() { return forge::kRailConductorClipCount; }
int findClip_rail_conductor(const char* id) { return forge::findRailConductorClip(id); }
} // namespace ramen::forge_bosses
