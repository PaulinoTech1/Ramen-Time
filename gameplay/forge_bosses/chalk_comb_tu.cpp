// Forge boss asset TU: chalk_comb. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/chalk_comb_model.h"
#include "gameplay/forge_bosses/chalk_comb_anim.h"
namespace ramen::forge_bosses {
bool pose_chalk_comb(int clip,float seconds,Model& out) { out=forge::poseChalkComb(clip,seconds); return !out.parts.empty(); }
int clipCount_chalk_comb() { return forge::kChalkCombClipCount; }
int findClip_chalk_comb(const char* id) { return forge::findChalkCombClip(id); }
} // namespace ramen::forge_bosses
