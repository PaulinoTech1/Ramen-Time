// Forge boss asset TU: chashu_emperor. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/chashu_emperor_model.h"
#include "gameplay/forge_bosses/chashu_emperor_anim.h"
namespace ramen::forge_bosses {
bool pose_chashu_emperor(int clip,float seconds,Model& out) { out=forge::poseChashuEmperor(clip,seconds); return !out.parts.empty(); }
int clipCount_chashu_emperor() { return forge::kChashuEmperorClipCount; }
int findClip_chashu_emperor(const char* id) { return forge::findChashuEmperorClip(id); }
} // namespace ramen::forge_bosses
