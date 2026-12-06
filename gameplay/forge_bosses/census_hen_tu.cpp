// Forge boss asset TU: census_hen. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/census_hen_model.h"
#include "gameplay/forge_bosses/census_hen_anim.h"
namespace ramen::forge_bosses {
bool pose_census_hen(int clip,float seconds,Model& out) { out=forge::poseCensusHen(clip,seconds); return !out.parts.empty(); }
int clipCount_census_hen() { return forge::kCensusHenClipCount; }
int findClip_census_hen(const char* id) { return forge::findCensusHenClip(id); }
} // namespace ramen::forge_bosses
