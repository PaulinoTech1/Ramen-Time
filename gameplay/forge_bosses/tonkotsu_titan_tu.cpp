// Forge boss asset TU: tonkotsu_titan. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/tonkotsu_titan_model.h"
#include "gameplay/forge_bosses/tonkotsu_titan_anim.h"
namespace ramen::forge_bosses {
bool pose_tonkotsu_titan(int clip,float seconds,Model& out) { out=forge::poseTonkotsuTitan(clip,seconds); return !out.parts.empty(); }
int clipCount_tonkotsu_titan() { return forge::kTonkotsuTitanClipCount; }
int findClip_tonkotsu_titan(const char* id) { return forge::findTonkotsuTitanClip(id); }
} // namespace ramen::forge_bosses
